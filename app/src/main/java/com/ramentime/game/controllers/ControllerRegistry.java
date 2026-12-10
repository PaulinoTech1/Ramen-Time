package com.ramentime.game.controllers;

import java.util.*;

/** Observer-only registry of detected gamepad devices, bounded at 12.
 * Policy is Android-free: observations arrive as DeviceRecord snapshots built
 * at the Controllers boundary. The registry never assigns gameplay slots,
 * never calls Assignments, and never changes join, reclaim, release, or
 * disconnect behavior. Gameplay still routes only the 4 assigned slots into
 * the unchanged 44-float JNI packet. All methods run on the Activity main
 * thread, like the rest of Controllers; no synchronization is added. */
public final class ControllerRegistry {
 public static final int CAPACITY = 12;
 /** Reason recorded on a device that arrived while the registry was full. */
 public static final String REASON_FULL = "registry full";

 private final DeviceRecord[] records = new DeviceRecord[CAPACITY];
 private int size = 0;
 private final ArrayList<DeviceRecord> rejected = new ArrayList<>();

 public int size() { return size; }
 public boolean isFull() { return size >= CAPACITY; }

 /** Bounds-checked read: null for any index outside the registered set. */
 public DeviceRecord recordAt(int index) { return index < 0 || index >= size ? null : records[index]; }

 public DeviceRecord findByDeviceId(int deviceId) {
  for (int i = 0; i < size; i++) if (records[i].deviceId == deviceId) return records[i];
  return null;
 }

 /** First registered record with this identity, or null. Callers must not
  * assume uniqueness: identical devices share one identity string. */
 public DeviceRecord findByIdentity(String identity) {
  if (identity == null) return null;
  for (int i = 0; i < size; i++) if (identity.equals(records[i].identity)) return records[i];
  return null;
 }

 /** Devices seen on the last synchronize that the registry could not hold.
  * Each carries its unregisteredReason. Rebuilt on every synchronize. */
 public List<DeviceRecord> rejected() { return Collections.unmodifiableList(rejected); }

 /** Rejection reason for a device id seen on the last synchronize, or null
  * when the device was registered or was not seen. */
 public String rejectionReason(int deviceId) {
  for (DeviceRecord r : rejected) if (r.deviceId == deviceId) return r.unregisteredReason;
  return null;
 }

 /** Seats actually held: registered records plus rejected records whose
  * slot was set from Assignments at sync time (C1 seat rule, Boss
  * 2026-11-19: seats only for joined players). A joined device can sit
  * on the rejected list when later arrivals push it out of the 12-record
  * registry (V4b: Assignments are authoritative), so counting registered
  * records alone under-counts; the rejected list carries the same slot
  * field, and a fresh snapshot lists every live device in exactly one of
  * the two lists, so this is the exact occupancy at that snapshot. An
  * unjoined device has slot -1 in both lists and holds no seat. */
 public int joinedCount() {
  // Seats are slots, not records (controller depth 5): a carried-forward
  // stale record can duplicate a live slot, and counting records would
  // over-count seats and refuse a legitimate join while a seat is free.
  int seats = 0;
  for (int i = 0; i < size; i++) if (records[i].slot >= 0 && records[i].slot < CAPACITY) seats |= 1 << records[i].slot;
  for (DeviceRecord r : rejected) if (r.slot >= 0 && r.slot < CAPACITY) seats |= 1 << r.slot;
  return Integer.bitCount(seats);
 }

 /** Replace the registered set with the currently detected devices.
  * Matching order per observation: same Android device id with the same
  * identity (state carried over); then a reconnect under a new device id
  * with the same identity, reusing the stale record only when exactly one
  * stale record carries that identity, so identical devices never silently
  * alias; otherwise a fresh record. A device id reused by a different
  * physical device (identity changed) starts fresh: last-input time and
  * mapping profile reset. Duplicate device ids in one observation list are
  * malformed input: the first wins, later duplicates are skipped. Devices
  * beyond CAPACITY go on the rejected list with REASON_FULL and never
  * overwrite a registered slot; they become eligible on the next
  * synchronize after a disconnect frees capacity. Records absent from the
  * detected set are dropped, which is what frees the slot. */
 public void synchronize(List<DeviceRecord> detected) {
  if (detected == null) detected = Collections.emptyList();
  Set<Integer> present = new HashSet<>();
  for (DeviceRecord d : detected) if (d != null) present.add(d.deviceId);
  DeviceRecord[] next = new DeviceRecord[CAPACITY];
  int nextSize = 0;
  boolean[] consumed = new boolean[size];
  Set<Integer> seen = new HashSet<>();
  ArrayList<DeviceRecord> overflow = new ArrayList<>();
  for (DeviceRecord d : detected) {
   if (d == null || d.deviceId < 0 || !seen.add(d.deviceId)) continue; // negative id is the disconnected sentinel, never a device
   DeviceRecord carry = null;
   for (int i = 0; i < size; i++) {
    if (!consumed[i] && records[i].deviceId == d.deviceId) {
     consumed[i] = true;
     if (records[i].identity.equals(d.identity)) carry = records[i];
     break;
    }
   }
   if (carry == null) {
    int staleIndex = -1, staleCount = 0;
    for (int i = 0; i < size; i++) {
     if (!consumed[i] && !present.contains(records[i].deviceId) && records[i].identity.equals(d.identity)) { staleIndex = i; staleCount++; }
    }
    if (staleCount == 1) { consumed[staleIndex] = true; carry = records[staleIndex]; }
   }
   DeviceRecord kept = new DeviceRecord(d);
   if (carry != null) { kept.lastInputMillis = carry.lastInputMillis; kept.mappingProfile = carry.mappingProfile; }
   if (nextSize < CAPACITY) { kept.unregisteredReason = null; next[nextSize++] = kept; }
   else { kept.unregisteredReason = REASON_FULL; overflow.add(kept); }
  }
  System.arraycopy(next, 0, records, 0, nextSize);
  for (int i = nextSize; i < size; i++) records[i] = null;
  size = nextSize;
  rejected.clear();
  rejected.addAll(overflow);
  refreshAmbiguity();
 }

 /** Update the last-valid-input timestamp for a registered device. A no-op
  * for unregistered ids: registration happens on synchronize (enumeration),
  * never on input, so an input event can never grow the registry. */
 public void noteInput(int deviceId, long nowMillis) {
  DeviceRecord r = findByDeviceId(deviceId);
  if (r != null) r.lastInputMillis = nowMillis;
 }

 /** Flag every record whose identity appears more than once across the
  * registered set plus the rejected list. Ambiguity is recorded, never
  * resolved by guessing: assignment policy still uses the explicit
  * reclaim flow for ambiguous identities. */
 private void refreshAmbiguity() {
  Map<String, Integer> counts = new HashMap<>();
  for (int i = 0; i < size; i++) counts.merge(records[i].identity, 1, Integer::sum);
  for (DeviceRecord r : rejected) counts.merge(r.identity, 1, Integer::sum);
  for (int i = 0; i < size; i++) records[i].ambiguous = counts.get(records[i].identity) > 1;
  for (DeviceRecord r : rejected) r.ambiguous = counts.get(r.identity) > 1;
 }
}

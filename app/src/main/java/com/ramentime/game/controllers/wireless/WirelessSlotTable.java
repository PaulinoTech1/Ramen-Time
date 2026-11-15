package com.ramentime.game.controllers.wireless;

import com.ramentime.game.controllers.Assignments;
import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.NormalizedGamepad;
import java.util.Arrays;

/** Per-slot wireless input state, keyed by slot (never by Android device
 * id). Android-free and thread-safe: the server writes from decoder
 * workers, Milestone D's publish() wiring reads under inputLock.
 *
 * <p>This is the seam Milestone D wires into GameActivity.publish(): D
 * consults this table alongside the physical axes map, per slot. Until
 * D lands, the table is written by the session manager and read only by
 * tests and diagnostics; the game plays identically with it present.
 *
 * <p>Producer-side rule (mirrors GameActivity.dispatchKeyEvent exactly):
 * one-shot slots (fire/dodge/collect) are SET-ONLY from the producer;
 * only the frame copy clears them (via {@link #clearOneShots}). Held
 * slots (interact/charge/guard) are set/cleared by the producer from the
 * latest state. A press and release arriving within one frame interval
 * still registers the press, because the release never clears a
 * one-shot. The cancel pulse is set on disconnect and cleared by the
 * reader after one frame copy (mirroring slot 8, cleared always).
 *
 * <p>Stride layout (identical to GameActivity.publish(), 11 floats per
 * player plus the collect bitmask): x, z, aimX, aimZ, fire, connected,
 * dodge, charge, cancel, interact, guard. */
public final class WirelessSlotTable {
 /** One slot's wireless state. */
 public static final class Slot {
  public final NormalizedGamepad pad = new NormalizedGamepad();
  public final boolean[] actions = new boolean[MappingProfile.ACTIONS.length];
  public boolean connected = false;
  public boolean pendingFire = false;
  public boolean pendingDodge = false;
  public boolean pendingCollect = false;
  public boolean pendingCancel = false;
  public long lastSeq = -1;
  public long lastInputMs = 0;
 }

 private final Slot[] slots = new Slot[Assignments.LIMIT];

 public WirelessSlotTable() {
  for (int i = 0; i < slots.length; i++) slots[i] = new Slot();
 }

 private void checkSlot(int slot) {
  if (slot < 0 || slot >= Assignments.LIMIT) throw new IllegalArgumentException("slot out of range: " + slot);
 }

 /** Apply a resolved input frame to a slot. One-shot edges (rising)
  * set the pending flags; held states follow the latest frame. Stale
  * frames (seq at or below the last applied) are ignored. */
 public synchronized void applyInput(int slot, WirelessProtocol.InputState state, long nowMs) {
  checkSlot(slot);
  Slot s = slots[slot];
  if (state.seq <= s.lastSeq) return; // stale or duplicate: latest-state-wins, no rewind
  s.lastSeq = state.seq;
  s.lastInputMs = nowMs;
  boolean wasFire = s.actions[MappingProfile.indexOf("Throw")];
  boolean wasDodge = s.actions[MappingProfile.indexOf("Dodge")];
  boolean wasCollect = s.actions[MappingProfile.indexOf("Collect")];
  s.pad.stickX = state.pad.stickX;
  s.pad.stickY = state.pad.stickY;
  s.pad.aimX = state.pad.aimX;
  s.pad.aimY = state.pad.aimY;
  s.pad.hatX = state.pad.hatX;
  s.pad.hatY = state.pad.hatY;
  s.pad.triggerL = state.pad.triggerL;
  s.pad.triggerR = state.pad.triggerR;
  System.arraycopy(state.actions, 0, s.actions, 0, s.actions.length);
  s.connected = true;
  // Rising edges set one-shots. Falling edges never clear them.
  if (!wasFire && s.actions[MappingProfile.indexOf("Throw")]) s.pendingFire = true;
  if (!wasDodge && s.actions[MappingProfile.indexOf("Dodge")]) s.pendingDodge = true;
  if (!wasCollect && s.actions[MappingProfile.indexOf("Collect")]) s.pendingCollect = true;
 }

 /** Mark a slot connected: the stride's connected bit follows the
  * slot binding, not the first input frame (mirrors the physical
  * path, where a joined device is connected before it moves). Called
  * on every transition to ACTIVE: approve, drain, reclaim. */
 public synchronized void markConnected(int slot) {
  checkSlot(slot);
  slots[slot].connected = true;
 }

 /** Mark a slot disconnected: zero the pad and actions, raise the
  * cancel pulse, keep the sequence number (a reclaim continues the
  * same session's sequence space; the new connection restarts at 0,
  * so the sequence is reset by {@link #prepareReclaim} instead). */
 public synchronized void markDisconnected(int slot) {
  checkSlot(slot);
  Slot s = slots[slot];
  s.pad.stickX = 0;
  s.pad.stickY = 0;
  s.pad.aimX = 0;
  s.pad.aimY = 0;
  s.pad.hatX = 0;
  s.pad.hatY = 0;
  s.pad.triggerL = 0;
  s.pad.triggerR = 0;
  Arrays.fill(s.actions, false);
  s.connected = false;
  s.pendingFire = false;
  s.pendingDodge = false;
  s.pendingCollect = false;
  s.pendingCancel = true;
 }

 /** Prepare a slot for a reclaiming connection: the new connection
  * restarts its sequence at 0, so the last-applied sequence resets
  * and the cancel pulse is left for the reader to consume. */
 public synchronized void prepareReclaim(int slot) {
  checkSlot(slot);
  slots[slot].lastSeq = -1;
 }

 /** Write the 11-float publish() stride for a slot into {@code out}
  * (length 11) and return the collect bit for this slot. The reader
  * owns clearing: call {@link #clearOneShots} after the frame copy
  * (mirroring slots 4/6 cleared when steps &gt; 0) and
  * {@link #clearCancel} after consuming the cancel pulse. */
 public synchronized boolean writeStride(int slot, float[] out) {
  checkSlot(slot);
  if (out == null || out.length != 11) throw new IllegalArgumentException("stride needs float[11]");
  Slot s = slots[slot];
  out[0] = s.pad.stickX;
  out[1] = s.pad.stickY;
  out[2] = s.pad.aimX;
  out[3] = s.pad.aimY;
  out[4] = s.pendingFire ? 1 : 0;
  out[5] = s.connected ? 1 : 0;
  out[6] = s.pendingDodge ? 1 : 0;
  out[7] = s.actions[MappingProfile.indexOf("Charge")] ? 1 : 0;
  out[8] = s.pendingCancel ? 1 : 0;
  out[9] = s.actions[MappingProfile.indexOf("Confirm")] ? 1 : 0;
  out[10] = s.actions[MappingProfile.indexOf("Guard")] ? 1 : 0;
  return s.pendingCollect;
 }

 /** Clear the one-shot flags after the frame copy. Mirrors the
  * GameActivity frame copy clearing slots 4/6 when steps &gt; 0. */
 public synchronized void clearOneShots(int slot) {
  checkSlot(slot);
  Slot s = slots[slot];
  s.pendingFire = false;
  s.pendingDodge = false;
  s.pendingCollect = false;
 }

 /** Clear the cancel pulse after the reader consumed it. Mirrors slot
  * 8, cleared on every frame copy. */
 public synchronized void clearCancel(int slot) {
  checkSlot(slot);
  slots[slot].pendingCancel = false;
 }

 /** Snapshot one slot's state for diagnostics (a copy; safe to read
  * off the calling thread). */
 public synchronized Slot snapshot(int slot) {
  checkSlot(slot);
  Slot s = slots[slot];
  Slot copy = new Slot();
  copy.pad.stickX = s.pad.stickX;
  copy.pad.stickY = s.pad.stickY;
  copy.pad.aimX = s.pad.aimX;
  copy.pad.aimY = s.pad.aimY;
  copy.pad.hatX = s.pad.hatX;
  copy.pad.hatY = s.pad.hatY;
  copy.pad.triggerL = s.pad.triggerL;
  copy.pad.triggerR = s.pad.triggerR;
  System.arraycopy(s.actions, 0, copy.actions, 0, s.actions.length);
  copy.connected = s.connected;
  copy.pendingFire = s.pendingFire;
  copy.pendingDodge = s.pendingDodge;
  copy.pendingCollect = s.pendingCollect;
  copy.pendingCancel = s.pendingCancel;
  copy.lastSeq = s.lastSeq;
  copy.lastInputMs = s.lastInputMs;
  return copy;
 }

 /** Release a slot entirely (End Party / host release): disconnect
  * state plus sequence reset, so no stale input survives. */
 public synchronized void release(int slot) {
  markDisconnected(slot);
  slots[slot].lastSeq = -1;
  slots[slot].lastInputMs = 0;
  slots[slot].pendingCancel = false;
 }
}

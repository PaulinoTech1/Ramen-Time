package com.ramentime.game.controllers;

import java.util.*;

/** The join gate (Phase E, B-M3): decides whether a device may join, and
 * holds boss-deferred joins until a safe transition. Android-free; the
 * Controllers layer owns the instance and the fight-active signal.
 *
 * Verdict precedence: REJECTED_FULL beats DEFERRED_FIGHT (a registry-full
 * device is refused even outside a fight, and stays refused during one).
 * A device absent from BOTH registry lists is ALLOWED: callers must
 * synchronize the registry before evaluating (Controllers.key() calls
 * refresh() first, closing the A-E2 race where a 13th pad's Confirm
 * beats the listener refresh), so an unknown device at evaluate time is
 * one the live enumeration has not seen. This gate applies to NEW joins
 * only, never to reclaims (a reclaim re-attaches an already-counted
 * slot). The pending queue is keyed by device id with latest-identity-wins dedupe; drain() returns a copy and clears. */
public final class JoinGate {
 public enum Verdict { ALLOWED,REJECTED_FULL,DEFERRED_FIGHT }
 private final Map<Integer,String> pending=new LinkedHashMap<>();
 public Verdict evaluate(int deviceId,ControllerRegistry registry,boolean fightActive) {
  if(registry!=null && registry.rejectionReason(deviceId)!=null) return Verdict.REJECTED_FULL;
  if(fightActive) return Verdict.DEFERRED_FIGHT;
  return Verdict.ALLOWED;
 }
 public void defer(int deviceId,String identity) { pending.put(deviceId,identity); }
 public Map<Integer,String> drain() { Map<Integer,String> out=new LinkedHashMap<>(pending); pending.clear(); return out; }
 public int pendingCount() { return pending.size(); }
 public boolean isPending(int deviceId) { return pending.containsKey(deviceId); }
}

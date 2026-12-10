package com.ramentime.game.controllers;

import java.util.*;

/** The join gate (Phase E, B-M3): decides whether a device may join, and
 * holds boss-deferred joins until a safe transition. Android-free; the
 * Controllers layer owns the instance and the fight-active signal.
 *
 * Seat rule (C1, Boss 2026-11-19): seats only for joined players. A device
 * is REJECTED_FULL exactly when all 12 seats are held
 * (registry.joinedCount() >= CAPACITY), wherever the registry lists the
 * holders: a paired but unjoined controller holds no seat, so a 13th
 * detected device may still join while seats remain, even when it is the
 * registry-rejected one. The old rule (any rejection reason refuses the
 * join) counted the 12-record registry cap as seats and capped a run at
 * 11 virtual pads with an unjoined DualSense paired. Verdict precedence:
 * REJECTED_FULL beats DEFERRED_FIGHT (a device is refused even outside a
 * fight when every seat is held, and stays refused during one). A device
 * absent from BOTH registry lists is ALLOWED when seats remain: callers
 * must synchronize the registry before evaluating (Controllers.key()
 * calls refresh() first), so an unknown device at evaluate time is one
 * the live enumeration has not seen. This gate applies to NEW joins
 * only, never to reclaims (a reclaim re-attaches an already-counted
 * slot). Assignments.join() stays the authoritative backstop: it returns
 * -1 when all 12 identities are held, so a 13th distinct player can
 * never take a slot even from a stale snapshot. The pending queue is
 * keyed by device id with latest-identity-wins dedupe; drain() returns a
 * copy and clears. */
public final class JoinGate {
 public enum Verdict { ALLOWED,REJECTED_FULL,DEFERRED_FIGHT }
 private final Map<Integer,String> pending=new LinkedHashMap<>();
 public Verdict evaluate(int deviceId,ControllerRegistry registry,boolean fightActive) {
  if(registry!=null && registry.joinedCount()>=ControllerRegistry.CAPACITY) return Verdict.REJECTED_FULL;
  if(fightActive) return Verdict.DEFERRED_FIGHT;
  return Verdict.ALLOWED;
 }
 /** Queue a deferred join. Fail closed: no phantom device, no blank
  * identity, and never more pending joins than seats (12); re-deferring
  * a queued device updates its identity in place. */
 public boolean defer(int deviceId,String identity) {
  if(deviceId<0 || identity==null || identity.isBlank()) return false;
  if(!pending.containsKey(deviceId) && pending.size()>=ControllerRegistry.CAPACITY) return false;
  pending.put(deviceId,identity); return true;
 }
 public Map<Integer,String> drain() { Map<Integer,String> out=new LinkedHashMap<>(pending); pending.clear(); return out; }
 public int pendingCount() { return pending.size(); }
 public boolean isPending(int deviceId) { return pending.containsKey(deviceId); }
}

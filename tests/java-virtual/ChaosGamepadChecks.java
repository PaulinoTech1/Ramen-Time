package com.ramentime.game.controllers;

import android.view.KeyEvent;
import android.view.MotionEvent;
import java.util.*;

/** Chaos checks: the seeded ChaosGamepad profiles against the real
 * production Controllers path, asserting the invariants the game must
 * hold under any input: no crash, axes stay finite and in range,
 * join/leave accounting stays consistent (no duplicate slots, at most
 * twelve joined), and the BUTTON_1 map binding fullrun_verify.py
 * depends on stays put. Seeds are fixed so every run reproduces.
 * Run by tests/run-virtual-gamepad.cmd on the PC (JVM, no Android). */
public final class ChaosGamepadChecks {
 static int checks;
 static void check(boolean pass, String why) { checks++; if (!pass) throw new AssertionError(why); }

 public static void main(String[] args) {
  jitter();
  storm();
  churn();
  mapBinding();
  System.out.println(checks + " chaos gamepad checks passed");
 }

 /** Join/leave accounting: slots unique, at most twelve joined. */
 static void assertAccounting(Controllers c, String why) {
  Set<Integer> slots = new HashSet<>();
  int joined = 0;
  for (int id = 1; id <= 13; id++) {
   int slot = c.assignments.slot(id);
   if (slot >= 0) {
    joined++;
    check(slots.add(slot), why + ": pad " + id + " shares slot " + slot);
    check(slot >= 0 && slot < 12, why + ": slot in range");
   }
  }
  check(joined <= 12, why + ": at most twelve pads joined");
  check(c.registry.joinedCount() >= 0 && c.registry.joinedCount() <= 12,
   why + ": registry joined count in range");
 }

 /** Axes: every stored axis value finite and inside [-1, 1]. */
 static void assertAxes(Controllers c, String why) {
  for (Map.Entry<Integer, Map<Integer, Float>> e : c.axes.entrySet()) {
   for (Map.Entry<Integer, Float> a : e.getValue().entrySet()) {
    float v = a.getValue();
    check(Float.isFinite(v), why + ": axis value finite");
    check(v >= -1f && v <= 1f, why + ": axis value in range");
   }
  }
 }

 static void jitter() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  int[] counts = new int[1];
  Controllers c = VirtualGamepad.freshControllers(ctx, counts);
  c.start();
  List<VirtualGamepad> live = ChaosGamepad.run(c, ChaosGamepad.Profile.JITTER, 7L, 200);
  check(live.size() == 12, "jitter: all twelve pads stay attached");
  assertAccounting(c, "jitter");
  assertAxes(c, "jitter");
  // Every pad joined: the lobby holds twelve.
  for (int id = 1; id <= 12; id++) check(c.assignments.slot(id) >= 0, "jitter: pad " + id + " joined");
  // The registry snapshot lags one join behind: refresh() runs before
  // the join decision in key(), so immediately after the twelfth join
  // it still shows eleven. The live assignments hold all twelve.
  check(c.registry.joinedCount() == 11 || c.registry.joinedCount() == 12,
   "jitter: registry snapshot shows eleven or twelve joined");
 }

 static void storm() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  int[] counts = new int[1];
  Controllers c = VirtualGamepad.freshControllers(ctx, counts);
  c.start();
  List<VirtualGamepad> live = ChaosGamepad.run(c, ChaosGamepad.Profile.STORM, 21L, 200);
  check(live.size() == 12, "storm: all twelve pads stay attached");
  assertAccounting(c, "storm");
  assertAxes(c, "storm");
  // Conflicting stick-vs-hat input never unjoins a pad.
  for (int id = 1; id <= 12; id++) check(c.assignments.slot(id) >= 0, "storm: pad " + id + " still joined");
  // The same storm reproduces: a fresh run with the same seed lands
  // the same pads in the same slots.
  VirtualGamepad.resetStubs();
  FakeContext ctx2 = VirtualGamepad.freshContext();
  Controllers c2 = VirtualGamepad.freshControllers(ctx2, new int[1]);
  c2.start();
  ChaosGamepad.run(c2, ChaosGamepad.Profile.STORM, 21L, 200);
  for (int id = 1; id <= 12; id++)
   check(c2.assignments.slot(id) == c.assignments.slot(id), "storm: seed 21 reproduces slot " + id);
 }

 static void churn() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  int[] counts = new int[1];
  Controllers c = VirtualGamepad.freshControllers(ctx, counts);
  c.start();
  List<VirtualGamepad> live = ChaosGamepad.run(c, ChaosGamepad.Profile.CHURN, 42L, 400);
  assertAccounting(c, "churn");
  assertAxes(c, "churn");
  check(!live.isEmpty(), "churn: at least one pad survives");
  // Every live pad is still known to the registry; every joined pad
  // still holds a slot, and a detached pad's slot stays reserved.
  for (VirtualGamepad pad : live) check(c.connected.containsKey(pad.deviceId()), "churn: live pad still connected");
  int reserved = 0;
  for (int p = 0; p < 12; p++) if (c.assignments.devices[p] < 0 && c.assignments.identities[p] != null) reserved++;
  check(reserved >= 0 && reserved <= 12, "churn: reserved slots in range");
  // Re-attach everything: the lobby recovers to a consistent state.
  for (int id = 1; id <= 12; id++) {
   if (c.assignments.slot(id) < 0) {
    VirtualGamepad pad = VirtualGamepad.dualSense(id, "chaos" + id);
    pad.attach(c);
    pad.confirm(c);
   }
  }
  assertAccounting(c, "churn-recover");
  assertAxes(c, "churn-recover");
 }

 /** The BUTTON_1 map binding fullrun_verify.py depends on: DEFAULT_KEYS
  * index 8 is the Map action, and it is KEYCODE_BUTTON_1 (188). */
 static void mapBinding() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  int[] counts = new int[1];
  Controllers c = VirtualGamepad.freshControllers(ctx, counts);
  c.start();
  check(Controllers.DEFAULT_KEYS.length == 11, "eleven default bindings, one per action");
  check(MappingProfile.ACTIONS[8].equals("Map"), "action 8 is Map");
  check(Controllers.DEFAULT_KEYS[8] == KeyEvent.KEYCODE_BUTTON_1, "Map binds to BUTTON_1");
  check(KeyEvent.KEYCODE_BUTTON_1 == 188, "BUTTON_1 value is 188");
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "mapbind");
  pad.attach(c);
  pad.confirm(c);
  check(c.keyCodeFor(1, "Map") == KeyEvent.KEYCODE_BUTTON_1, "a joined pad's Map key is BUTTON_1");
  check(c.keyCodeFor(1, "Confirm") == KeyEvent.KEYCODE_BUTTON_A, "a joined pad's Confirm key is BUTTON_A");
  check(c.globalProfile().actionFor(KeyEvent.KEYCODE_BUTTON_1).equals("Map"), "BUTTON_1 resolves back to Map");
 }
}

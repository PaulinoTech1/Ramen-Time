package com.ramentime.game.controllers;

import android.os.Vibrator;
import android.util.Log;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import java.util.*;

/** Stage H-virtual Layer 1 checks: the real production Java path driven
 * by 12 simulated gamepads through the fake Android stubs. Every
 * expected value below is hand-computed from a direct read of the
 * production sources, never by re-calling the code under test.
 * Sections V0-V12 follow docs/stage-h-virtual-suite.md section 3.
 * Run by tests/run-virtual-gamepad.cmd on the PC (JVM, no Android). */
public final class VirtualGamepadChecks {
 static int checks;
 static void check(boolean pass, String why) { checks++; if (!pass) throw new AssertionError(why); }
 static void approx(float actual, float expected, String why) {
  checks++;
  if (!Float.isFinite(actual) || Math.abs(actual - expected) > 1e-5f) {
   throw new AssertionError(why + " (actual=" + actual + ", expected=" + expected + ")");
  }
 }
 static void approx(float actual, float expected) { approx(actual, expected, "check " + checks); }

 static Controllers started(FakeContext ctx, int[] counts) {
  Controllers c = VirtualGamepad.freshControllers(ctx, counts);
  c.start();
  return c;
 }

 public static void main(String[] args) {
  v0Constants();
  v1Enumeration();
  v2Join();
  v3DisconnectReclaim();
  v4Churn();
  v4bNoEviction();
  v5Motion();
  v6Binding();
  v7Calibration();
  v8Deferral();
  v9Ambiguity();
  v10VibratorCaps();
  v11SelectLobby();
  v12JniInputContract();
  v13JoinOnAnyButton();
  v14AmbiguityRecompute();
  v15ControllerSeats();
  v16ReclaimArm();
  System.out.println(checks + " virtual gamepad checks passed");
 }

 /** V0: stub fidelity. A drifted stub constant fails here, loudly. */
 static void v0Constants() {
  VirtualGamepad.resetStubs();
  check(MotionEvent.AXIS_X == NormalizedGamepad.AXIS_X, "AXIS_X mirror");
  check(MotionEvent.AXIS_Y == NormalizedGamepad.AXIS_Y, "AXIS_Y mirror");
  check(MotionEvent.AXIS_Z == NormalizedGamepad.AXIS_Z, "AXIS_Z mirror");
  check(MotionEvent.AXIS_RX == NormalizedGamepad.AXIS_RX, "AXIS_RX mirror");
  check(MotionEvent.AXIS_RY == NormalizedGamepad.AXIS_RY, "AXIS_RY mirror");
  check(MotionEvent.AXIS_RZ == NormalizedGamepad.AXIS_RZ, "AXIS_RZ mirror");
  check(MotionEvent.AXIS_HAT_X == NormalizedGamepad.AXIS_HAT_X, "AXIS_HAT_X mirror");
  check(MotionEvent.AXIS_HAT_Y == NormalizedGamepad.AXIS_HAT_Y, "AXIS_HAT_Y mirror");
  check(MotionEvent.AXIS_LTRIGGER == NormalizedGamepad.AXIS_LTRIGGER, "AXIS_LTRIGGER mirror");
  check(MotionEvent.AXIS_RTRIGGER == NormalizedGamepad.AXIS_RTRIGGER, "AXIS_RTRIGGER mirror");
  check(MotionEvent.AXIS_GAS == NormalizedGamepad.AXIS_GAS, "AXIS_GAS mirror");
  check(MotionEvent.AXIS_BRAKE == NormalizedGamepad.AXIS_BRAKE, "AXIS_BRAKE mirror");
  check(KeyEvent.KEYCODE_BUTTON_A == 96, "BUTTON_A value");
  check(KeyEvent.KEYCODE_BUTTON_B == 97, "BUTTON_B value");
  check(KeyEvent.KEYCODE_BUTTON_X == 99, "BUTTON_X value");
  check(KeyEvent.KEYCODE_BUTTON_Y == 100, "BUTTON_Y value");
  check(KeyEvent.KEYCODE_BUTTON_L1 == 102, "BUTTON_L1 value");
  check(KeyEvent.KEYCODE_BUTTON_R1 == 103, "BUTTON_R1 value");
  check(KeyEvent.KEYCODE_BUTTON_L2 == 104, "BUTTON_L2 value");
  check(KeyEvent.KEYCODE_BUTTON_R2 == 105, "BUTTON_R2 value");
  check(KeyEvent.KEYCODE_BUTTON_START == 108, "BUTTON_START value");
  check(KeyEvent.KEYCODE_BUTTON_1 == 188, "BUTTON_1 value");
  check(KeyEvent.KEYCODE_BUTTON_THUMBR == 107, "BUTTON_THUMBR value");
  int[] expected = {96, 97, 99, 100, 103, 102, 104, 108, 188, 105, 107}; // 107: R3 lock-on (d1bdb73)
  check(Arrays.equals(Controllers.DEFAULT_KEYS, expected), "DEFAULT_KEYS order");
  check(InputDevice.SOURCE_GAMEPAD == 0x401, "SOURCE_GAMEPAD value");
  check(InputDevice.SOURCE_JOYSTICK == 0x01000010, "SOURCE_JOYSTICK value");
  check(InputDevice.SOURCE_CLASS_JOYSTICK == 0x10, "SOURCE_CLASS_JOYSTICK value");
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = VirtualGamepad.freshControllers(ctx, new int[1]);
  check(c.globalProfile().binding("Confirm") == 96, "Confirm default");
  check(c.globalProfile().binding("Dodge") == 97, "Dodge default");
  check(c.globalProfile().binding("Collect") == 99, "Collect default");
  check(c.globalProfile().binding("Soy sauce") == 100, "Soy sauce default");
  check(c.globalProfile().binding("Throw") == 103, "Throw default");
  check(c.globalProfile().binding("Guard") == 102, "Guard default");
  check(c.globalProfile().binding("Explore") == 104, "Explore default");
  check(c.globalProfile().binding("Pause") == 108, "Pause default");
  check(c.globalProfile().binding("Map") == 188, "Map default");
  check(c.globalProfile().binding("Charge") == 105, "Charge default");
 }

 /** V1: enumeration, capacity, rejection, virtual-device exclusion. */
 static void v1Enumeration() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  int[] counts = {0};
  Controllers c = started(ctx, counts);
  check(counts[0] >= 1, "start() runs the changed callback");
  check(ctx.inputManager().testListeners().size() == 1, "start() registers the listener");
  check(c.registry.size() == 0 && c.registry.rejected().isEmpty(), "empty registry");
  ArrayList<VirtualGamepad> pads = new ArrayList<>();
  for (int i = 1; i <= 12; i++) {
   VirtualGamepad pad = VirtualGamepad.dualSense(i, "desc" + i);
   pads.add(pad);
   pad.attach(c);
   check(c.registry.size() == i, "registry grows to " + i);
  }
  check(c.registry.isFull() && c.registry.rejected().isEmpty(), "12 registered, none rejected");
  DeviceRecord one = c.registry.findByDeviceId(1);
  check(one != null && one.identity.equals("1356:3302:desc1"), "identity scheme");
  check(one.slot == -1 && one.hasVibrator && one.hasAmplitudeControl, "record caps");
  check(Arrays.equals(one.axes, new int[]{0, 1, 11, 14, 15, 16, 17, 18}), "record axes sorted");
  VirtualGamepad thirteenth = VirtualGamepad.dualSense(13, "desc13");
  thirteenth.attach(c);
  check(c.registry.size() == 12, "13th does not grow the registry");
  check(c.registry.rejected().size() == 1, "13th rejected");
  check(c.registry.rejected().get(0).deviceId == 13, "rejected id");
  check(ControllerRegistry.REASON_FULL.equals(c.registry.rejected().get(0).unregisteredReason), "rejected reason");
  check(ControllerRegistry.REASON_FULL.equals(c.registry.rejectionReason(13)), "rejectionReason");
  check(c.registry.findByDeviceId(13) == null, "rejected device not findable");
  for (int i = 14; i <= 20; i++) VirtualGamepad.dualSense(i, "desc" + i).attach(c);
  check(c.registry.rejected().size() == 8, "20 devices: 8 rejected");
  pads.get(4).detach(c); // id 5 leaves
  check(c.registry.size() == 12, "disconnect keeps the registry full from the queue");
  check(c.registry.findByDeviceId(13) != null, "rejected pad becomes eligible after a disconnect");
  check(c.registry.findByDeviceId(5) == null, "disconnected pad is gone");
  check(c.registry.rejected().size() == 7, "rejected list shrinks");
  for (int i = 1; i <= 20; i++) InputDevice.testDetach(i);
  c.onInputDeviceRemoved(1);
  check(c.registry.size() == 0 && c.registry.rejected().isEmpty(), "all detached empties the registry");
  VirtualGamepad ghost = VirtualGamepad.virtual(99, "ghost");
  ghost.attach(c);
  check(c.registry.size() == 0, "virtual device is not enumerated");
  check(!c.connected.containsKey(99), "virtual device is not connected");
  check(!ghost.press(c, KeyEvent.KEYCODE_BUTTON_A), "virtual device key ignored");
 }

 /** V2: join flow, 13th refusal, all-reserved, the A-E2 refresh-first path. */
 static void v2Join() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  ArrayList<VirtualGamepad> pads = new ArrayList<>();
  for (int i = 1; i <= 12; i++) {
   VirtualGamepad pad = VirtualGamepad.dualSense(i, "desc" + i);
   pads.add(pad);
   pad.attach(c);
   pad.confirm(c);
   check(c.assignments.slot(i) == i - 1, "pad " + i + " joins slot " + (i - 1));
   check(c.notice.equals("Player " + i + " joined"), "join notice");
  }
  VirtualGamepad extra = VirtualGamepad.dualSense(13, "desc13");
  extra.attach(c);
  extra.confirm(c);
  check(c.assignments.slot(13) < 0, "13th pad takes no slot");
  check(c.notice.contains("Registry full"), "13th notice");
  for (VirtualGamepad pad : pads) pad.detach(c);
  for (int p = 0; p < 12; p++) check(c.assignments.devices[p] < 0 && c.assignments.identities[p] != null, "slots reserved after detach");
  VirtualGamepad fresh = VirtualGamepad.dualSense(30, "fresh");
  fresh.attach(c);
  fresh.confirm(c);
  check(c.assignments.slot(30) < 0, "no free slot when all reserved");
  check(c.notice.contains("All twelve slots reserved"), "all-reserved notice");
  c.assignments.release(0);
  fresh.confirm(c);
  check(c.assignments.slot(30) == 0, "release frees the slot");

  // A-E2, seat rule (C1, Boss 2026-11-19): a 13th pad's Confirm beats
  // the listener refresh; key() refreshes first so the gate reads the
  // live seat count. With 12 attached but NONE joined, seats are free,
  // so the 13th JOINS even though the registry still rejects it from
  // its 12 records: the registry cap is bookkeeping, not seats.
  VirtualGamepad.resetStubs();
  FakeContext ctx2 = VirtualGamepad.freshContext();
  Controllers c2 = started(ctx2, new int[1]);
  for (int i = 1; i <= 12; i++) VirtualGamepad.dualSense(i, "desc" + i).attach(c2);
  VirtualGamepad late = VirtualGamepad.dualSense(13, "desc13");
  late.attachSilent();
  check(c2.registry.findByDeviceId(13) == null && c2.registry.rejectionReason(13) == null, "13th unseen before its Confirm");
  late.press(c2, KeyEvent.KEYCODE_BUTTON_A);
  check(c2.assignments.slot(13) == 0, "A-E2: 13th joins slot 0 while seats remain");
  check(c2.notice.equals("Player 1 joined"), "A-E2: join notice");
  check(ControllerRegistry.REASON_FULL.equals(c2.registry.rejectionReason(13)), "A-E2: registry still sees the rejection");
  // The join-branch refresh ran BEFORE the join, so the snapshot still
  // shows the new player unjoined; joinedCount() is exact at the last
  // synchronize, so the next listener sync must land first.
  c2.onInputDeviceAdded(13);
  check(c2.registry.joinedCount() == 1, "A-E2: one seat held");
  check(c2.connected.containsKey(13), "A-E2: key() records the device before refresh");
  late.release(c2, KeyEvent.KEYCODE_BUTTON_A);

  // A-E2 true-full variant: 12 joined, the 13th Confirm beats the
  // listener refresh, and the gate still refuses it as full from the
  // fresh snapshot (12 seats held), not from the rejection alone.
  VirtualGamepad.resetStubs();
  FakeContext ctx3 = VirtualGamepad.freshContext();
  Controllers c3 = started(ctx3, new int[1]);
  for (int i = 1; i <= 12; i++) {
   VirtualGamepad p = VirtualGamepad.dualSense(i, "full" + i);
   p.attach(c3);
   p.confirm(c3);
  }
  VirtualGamepad lateFull = VirtualGamepad.dualSense(13, "full13");
  lateFull.attachSilent();
  lateFull.press(c3, KeyEvent.KEYCODE_BUTTON_A);
  check(c3.assignments.slot(13) < 0, "A-E2 full: 13th takes no slot");
  check(c3.notice.contains("Registry full"), "A-E2 full: registry-full notice");
  check(c3.registry.joinedCount() == 12, "A-E2 full: twelve seats held");
 }

 /** V3: disconnect reservation, auto-rejoin, explicit reclaim, release. */
 static void v3DisconnectReclaim() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "descA");
  pad.attach(c);
  pad.confirm(c);
  check(c.assignments.slot(1) == 0, "pad joins slot 0");
  check(c.latest[0].contains("BUTTON_A"), "latest records the key");
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.6f));
  check(c.axes.containsKey(1), "motion stores axes");
  pad.detach(c);
  check(c.assignments.devices[0] < 0, "detach clears the device");
  check(c.assignments.identities[0].equals("1356:3302:descA"), "detach keeps the identity");
  check(c.latest[0].contains("Disconnected"), "detach label");
  check(!c.axes.containsKey(1), "detach drops the axes entry");
  VirtualGamepad same = VirtualGamepad.dualSense(7, "descA");
  same.attach(c);
  same.confirm(c);
  check(c.assignments.slot(7) == 0, "same identity re-joins its reserved slot");
  check(c.assignments.devices[0] == 7, "reserved slot takes the new device id");
  same.detach(c);
  c.reclaim = 0;
  VirtualGamepad other = VirtualGamepad.dualSense(8, "descB");
  other.attach(c);
  other.confirm(c);
  check(c.notice.contains("Reclaim rejected"), "identity mismatch rejects the reclaim");
  check(c.assignments.devices[0] < 0, "failed reclaim leaves the slot reserved");
  check(c.reclaim < 0, "reclaim flag resets after the attempt");
  c.reclaim = 0;
  VirtualGamepad back = VirtualGamepad.dualSense(9, "descA");
  back.attach(c);
  back.confirm(c);
  check(c.notice.contains("Slot reclaimed"), "matching identity reclaims");
  check(c.assignments.devices[0] == 9, "reclaim attaches the device");
  c.reclaim = 0;
  VirtualGamepad occupied = VirtualGamepad.dualSense(10, "descA");
  occupied.attach(c);
  occupied.confirm(c);
  // 67bbc573 (Controller depth 4): refresh() drops an arm whose slot is already occupied
  // ("stale arm never fires on a later pad"), so the pad joins a free slot instead.
  check(c.reclaim < 0, "occupied slot drops the stale reclaim arm");
  check(c.assignments.devices[0] == 9 && c.assignments.slot(10) == 1, "occupied slot keeps its pad; the newcomer joins the next slot");
  occupied.detach(c);
  c.assignments.release(1);
  c.assignments.release(0);
  check(c.assignments.identities[0] == null, "release clears the identity");
  VirtualGamepad newcomer = VirtualGamepad.dualSense(11, "descC");
  newcomer.attach(c);
  newcomer.confirm(c);
  check(c.assignments.slot(11) == 0, "released slot takes a new identity");
 }

 /** V4: 200-round deterministic churn; invariants hold after every round. */
 static void v4Churn() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  CharacterSelect select = new CharacterSelect();
  ArrayList<CharacterSelect.Entry> roster = new ArrayList<>();
  ArrayList<CharacterSelect.Template> templates = new ArrayList<>();
  for (int i = 1; i <= 12; i++) {
   roster.add(new CharacterSelect.Entry(100 + i, "P" + i, 1));
   templates.add(new CharacterSelect.Template(i - 1, "T" + i, ""));
  }
  select.setRoster(roster, templates);
  Random random = new Random(0xC0FFEE);
  Map<Integer, VirtualGamepad> live = new TreeMap<>();
  int nextId = 1;
  for (int round = 0; round < 200; round++) {
   int action = random.nextInt(5);
   if (action == 0 && live.size() < 16) {
    int id = nextId++;
    VirtualGamepad pad = random.nextBoolean() ? VirtualGamepad.dualSense(id, "churn" + id) : VirtualGamepad.xbox(id, "churn" + id);
    live.put(id, pad);
    pad.attach(c);
   } else if (action == 1 && !live.isEmpty()) {
    int id = pick(live, random);
    live.remove(id).detach(c);
   } else if (action == 2 && !live.isEmpty()) {
    VirtualGamepad pad = live.get(pick(live, random));
    int before = c.assignments.slot(pad.deviceId());
    pad.confirm(c);
    int slot = c.assignments.slot(pad.deviceId());
    if (before < 0 && slot >= 0) select.cycle(slot, slot, 1);
   } else if (action == 3 && !live.isEmpty()) {
    VirtualGamepad pad = live.get(pick(live, random));
    pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, random.nextFloat() * 2 - 1,
      MotionEvent.AXIS_Y, random.nextFloat() * 2 - 1));
   } else {
    int slot = random.nextInt(12);
    c.assignments.release(slot);
    select.clear(slot, CharacterSelect.HOST);
   }
   check(c.registry.size() <= 12, "churn round " + round + ": registry bounded");
   Set<Integer> seenDevices = new HashSet<>();
   for (int p = 0; p < 12; p++) {
    int dev = c.assignments.devices[p];
    if (dev >= 0) {
     check(seenDevices.add(dev), "churn round " + round + ": no shared device id");
     check(InputDevice.getDevice(dev) != null, "churn round " + round + ": assigned device is live");
    }
   }
   for (int i = 0; i < c.registry.size(); i++) {
    check(InputDevice.getDevice(c.registry.recordAt(i).deviceId) != null, "churn round " + round + ": registered device is live");
   }
   check(select.validate(), "churn round " + round + ": select invariant");
   String expected = c.assignments.identities[0] == null ? "Player 1: Press Confirm (X) to join" /* 40df3984 Confirm (X) default, pinned in LobbyRowsChecks */
     : c.assignments.devices[0] < 0 ? "Player 1: Reconnect your controller" : "Player 1: Ready";
   check(LobbyRows.slotLine(0, c.assignments.identities[0], c.assignments.devices[0]).equals(expected), "churn round " + round + ": lobby line matches state");
  }
  for (VirtualGamepad pad : new ArrayList<>(live.values())) pad.detach(c);
  check(c.registry.size() == 0, "churn end: registry empty");
  for (int p = 0; p < 12; p++) check(c.assignments.devices[p] < 0, "churn end: no live assignments");
 }
 static int pick(Map<Integer, VirtualGamepad> live, Random random) {
  ArrayList<Integer> ids = new ArrayList<>(live.keySet());
  return ids.get(random.nextInt(ids.size()));
 }

 /** V4b: a joined pad is never evicted when later pads push it out of
  * the observer-only registry. Assignments are authoritative. */
 static void v4bNoEviction() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad first = VirtualGamepad.dualSense(50, "first");
  first.attach(c);
  first.confirm(c);
  check(c.assignments.slot(50) == 0, "first pad joins");
  for (int i = 1; i <= 12; i++) VirtualGamepad.dualSense(i, "late" + i).attach(c);
  check(ControllerRegistry.REASON_FULL.equals(c.registry.rejectionReason(50)), "joined pad is registry-rejected by later arrivals");
  check(c.assignments.slot(50) == 0, "joined pad keeps its slot: no eviction");
  check(c.assignments.devices[0] == 50, "assignment untouched by the registry overflow");
 }

 /** V5: motion mapping, fallbacks, hats, dead zone, flat, NaN, profiles. */
 static void v5Motion() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "desc1");
  pad.attach(c);
  pad.confirm(c);
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.6f, MotionEvent.AXIS_Y, -1.0f,
    MotionEvent.AXIS_Z, 0.6f, MotionEvent.AXIS_RZ, -0.6f,
    MotionEvent.AXIS_HAT_X, 1.0f, MotionEvent.AXIS_HAT_Y, -1.0f,
    MotionEvent.AXIS_LTRIGGER, 0.7f, MotionEvent.AXIS_RTRIGGER, 0.0f));
  Map<Integer, Float> axes = c.axes.get(1);
  check(axes != null && axes.size() == 8, "canonical map has exactly 8 keys");
  approx(axes.get(MotionEvent.AXIS_X), 0.5f, "stick X: (0.6-0.2)/0.8");
  approx(axes.get(MotionEvent.AXIS_Y), -1.0f, "stick Y full");
  approx(axes.get(MotionEvent.AXIS_Z), 0.5f, "aim X");
  approx(axes.get(MotionEvent.AXIS_RZ), -0.5f, "aim Y");
  approx(axes.get(MotionEvent.AXIS_HAT_X), 1f, "hat X");
  approx(axes.get(MotionEvent.AXIS_HAT_Y), -1f, "hat Y");
  approx(axes.get(MotionEvent.AXIS_LTRIGGER), 0.7f, "trigger L");
  approx(axes.get(MotionEvent.AXIS_RTRIGGER), 0f, "trigger R");
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.2f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_X), 0f, "dead-zone boundary is zero");
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.21f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_X), 0.0125f, "just past the dead zone");
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, -0.2f, MotionEvent.AXIS_Y, 0.19f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_X), 0f, "negative dead-zone boundary");
  approx(c.axes.get(1).get(MotionEvent.AXIS_Y), 0f, "inside the dead zone");
  check(c.registry.findByDeviceId(1).lastInputMillis > 0, "motion stamps last input");

  // Flat widens the dead zone: flat 0.3 beats the 0.2 default.
  VirtualGamepad flatPad = VirtualGamepad.dualSense(2, "flat");
  flatPad.setFlat(MotionEvent.AXIS_X, 0.3f);
  flatPad.attach(c);
  flatPad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.3f));
  approx(c.axes.get(2).get(MotionEvent.AXIS_X), 0f, "flat boundary is zero");
  flatPad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.65f));
  approx(c.axes.get(2).get(MotionEvent.AXIS_X), 0.5f, "flat rescale: (0.65-0.3)/0.7");

  // Xbox fallbacks: RX/RY alias Z/RZ, BRAKE/GAS alias the triggers.
  VirtualGamepad xbox = VirtualGamepad.xbox(3, "xbox");
  xbox.attach(c);
  xbox.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.6f, MotionEvent.AXIS_RX, 0.6f,
    MotionEvent.AXIS_RY, -0.6f, MotionEvent.AXIS_BRAKE, 0.4f, MotionEvent.AXIS_GAS, 0.9f));
  Map<Integer, Float> xb = c.axes.get(3);
  check(xb.size() == 12, "fallback map has canonical + alias keys");
  approx(xb.get(MotionEvent.AXIS_Z), 0.5f, "RX feeds canonical Z");
  approx(xb.get(MotionEvent.AXIS_RX), 0.5f, "RX alias key");
  approx(xb.get(MotionEvent.AXIS_RZ), -0.5f, "RY feeds canonical RZ");
  approx(xb.get(MotionEvent.AXIS_RY), -0.5f, "RY alias key");
  approx(xb.get(MotionEvent.AXIS_LTRIGGER), 0.4f, "BRAKE feeds canonical LTRIGGER");
  approx(xb.get(MotionEvent.AXIS_BRAKE), 0.4f, "BRAKE alias key");
  approx(xb.get(MotionEvent.AXIS_RTRIGGER), 0.9f, "GAS feeds canonical RTRIGGER");
  approx(xb.get(MotionEvent.AXIS_GAS), 0.9f, "GAS alias key");

  // A pad declaring both: the primary wins, no alias key appears.
  VirtualGamepad both = VirtualGamepad.dualSense(4, "both");
  both.addAxis(MotionEvent.AXIS_RX, -1f, 1f, 0f).addAxis(MotionEvent.AXIS_BRAKE, 0f, 1f, 0f);
  both.attach(c);
  both.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_Z, 0.6f, MotionEvent.AXIS_RX, -0.6f,
    MotionEvent.AXIS_LTRIGGER, 0.8f, MotionEvent.AXIS_BRAKE, 0.2f));
  Map<Integer, Float> bo = c.axes.get(4);
  approx(bo.get(MotionEvent.AXIS_Z), 0.5f, "Z wins over RX");
  check(!bo.containsKey(MotionEvent.AXIS_RX), "no RX alias when Z is present");
  approx(bo.get(MotionEvent.AXIS_LTRIGGER), 0.8f, "LTRIGGER wins over BRAKE");
  check(!bo.containsKey(MotionEvent.AXIS_BRAKE), "no BRAKE alias when LTRIGGER is present");

  // Hat quantization at 0.5.
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_HAT_X, 0.5f, MotionEvent.AXIS_HAT_Y, 0.51f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_HAT_X), 0f, "hat at 0.5 is zero");
  approx(c.axes.get(1).get(MotionEvent.AXIS_HAT_Y), 1f, "hat past 0.5 is one");
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_HAT_X, -0.51f, MotionEvent.AXIS_HAT_Y, 0.4f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_HAT_X), -1f, "hat past -0.5 is minus one");
  approx(c.axes.get(1).get(MotionEvent.AXIS_HAT_Y), 0f, "hat inside the band is zero");

  // Non-finite values read as zero.
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, Float.NaN, MotionEvent.AXIS_Y, Float.POSITIVE_INFINITY));
  approx(c.axes.get(1).get(MotionEvent.AXIS_X), 0f, "NaN axis reads zero");
  approx(c.axes.get(1).get(MotionEvent.AXIS_Y), 0f, "infinite axis reads zero");

  // Per-device profile resolution: two pads, different dead zones, same frame.
  VirtualGamepad wide = VirtualGamepad.dualSense(5, "wide");
  wide.attach(c);
  c.profiles.profileFor(wide.identity()).deadZone = 0.5f;
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.6f));
  wide.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.6f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_X), 0.5f, "default pad maps with 0.2");
  approx(c.axes.get(5).get(MotionEvent.AXIS_X), 0.2f, "remapped pad maps with 0.5: (0.6-0.5)/0.5");

  // Motion from an unattached device is ignored; from a rejected
  // device it is stored (motion is registry-independent; only
  // joining is gated).
  check(!c.motion(new MotionEvent(77, InputDevice.SOURCE_JOYSTICK, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.6f))), "unattached motion ignored");
  check(!c.axes.containsKey(77), "unattached motion stores nothing");
  for (int i = 10; i <= 21; i++) VirtualGamepad.dualSense(i, "fill" + i).attach(c);
  VirtualGamepad rejected = VirtualGamepad.dualSense(22, "rejected");
  rejected.attach(c);
  check(ControllerRegistry.REASON_FULL.equals(c.registry.rejectionReason(22)), "22nd pad rejected");
  check(rejected.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.6f)), "rejected pad motion accepted");
  check(c.axes.containsKey(22), "rejected pad axes stored");

  // Wrong source: a gamepad-source event without joystick bits is ignored.
  check(!c.motion(new MotionEvent(1, InputDevice.SOURCE_GAMEPAD, VirtualGamepad.axisOf(MotionEvent.AXIS_X, -1f))), "non-joystick source ignored");
  approx(c.axes.get(1).get(MotionEvent.AXIS_X), 0.5f, "ignored event leaves axes unchanged");
 }

 /** V6: per-device binding, overlap, isolation, legacy keys, load repair. */
 static void v6Binding() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "bind1");
  pad.attach(c);
  pad.confirm(c);
  // 67bbc573 (fail-closed bindings): the D-pad is a menu button and cannot be bound;
  // the capture stays armed. The scenario binds BUTTON_2 / BUTTON_3 instead.
  c.binding = "Dodge";
  pad.press(c, KeyEvent.KEYCODE_DPAD_UP);
  check(c.notice.contains("cannot be bound") && "Dodge".equals(c.binding), "D-pad bind refused, capture stays armed");
  pad.press(c, 189 /* BUTTON_2 */);
  check(c.notice.equals("Bound Dodge to Button 2 on this controller"), "bind notice");
  check(c.profiles.resolve(pad.identity()).binding("Dodge") == 189 /* BUTTON_2 */, "pressing device profile bound");
  check(c.binding == null, "binding clears after the press");
  Map<String, ?> prefs = ctx.prefs().getAll();
  check(prefs.size() == 1, "exactly one pref key written");
  String key = "v2.profile." + pad.identity();
  check(prefs.containsKey(key), "single v2 key written");
  MappingProfile stored = MappingProfile.parse((String) prefs.get(key), Controllers.DEFAULT_KEYS);
  check(stored != null && stored.binding("Dodge") == 189 /* BUTTON_2 */, "stored profile carries the binding");
  for (String k : prefs.keySet()) {
   for (String action : MappingProfile.ACTIONS) check(!k.equals(action), "no legacy unversioned key written");
  }

  // Overlap: Dodge onto Confirm's key is rejected, binding unchanged.
  VirtualGamepad pad2 = VirtualGamepad.dualSense(2, "bind2");
  pad2.attach(c);
  pad2.confirm(c);
  c.binding = "Dodge";
  pad2.press(c, KeyEvent.KEYCODE_BUTTON_A);
  check(c.notice.contains("already bound"), "overlap notice");
  check(c.profiles.resolve(pad2.identity()).binding("Dodge") == 97, "overlap keeps the old binding");
  check(c.binding == null, "binding clears after a rejected press");

  // Per-device isolation.
  c.binding = "Dodge";
  pad2.press(c, 190 /* BUTTON_3 */);
  check(c.profiles.resolve(pad.identity()).binding("Dodge") == 189 /* BUTTON_2 */, "pad 1 binding untouched");
  check(c.profiles.resolve(pad2.identity()).binding("Dodge") == 190 /* BUTTON_3 */, "pad 2 binding independent");
  check(ctx.prefs().getAll().size() == 2, "one v2 key per device");

  // Load: legacy ints seed + repair the global profile; a malformed
  // v2 record drops to global; a valid v2 record resolves.
  VirtualGamepad.resetStubs();
  FakeContext ctx2 = VirtualGamepad.freshContext();
  MappingProfile good = new MappingProfile(Controllers.DEFAULT_KEYS);
  good.setRaw(1, 106);
  ctx2.prefs().edit()
    .putInt("Confirm", 99).putInt("Dodge", 99)
    .putString("v2.profile.1356:3302:bad", "garbage")
    .putString("v2.profile.1356:3302:good", good.serialize())
    .apply();
  Controllers c2 = VirtualGamepad.freshControllers(ctx2, new int[1]);
  check(c2.globalProfile().binding("Confirm") == 99, "legacy int seeds global");
  check(c2.globalProfile().binding("Dodge") == 97, "legacy duplicate repaired to default");
  check(c2.globalProfile().repaired, "repair flagged");
  check(c2.profiles.resolve("1356:3302:bad") == c2.globalProfile(), "malformed v2 drops to global");
  check(c2.profiles.resolve("1356:3302:good").binding("Dodge") == 106, "valid v2 resolves");

  // Unknown action: no crash, no write. (Unreachable from the UI,
  // which only offers valid actions; the notice text is not pinned.
  // profileFor creates the device profile eagerly before bind runs,
  // so the pinned fact is that no v2 key is written.)
  VirtualGamepad.resetStubs();
  FakeContext ctx3 = VirtualGamepad.freshContext();
  Controllers c3 = started(ctx3, new int[1]);
  VirtualGamepad pad3 = VirtualGamepad.dualSense(1, "bind3");
  pad3.attach(c3);
  c3.binding = "Nope";
  pad3.press(c3, KeyEvent.KEYCODE_BUTTON_A);
  check(c3.binding == null, "unknown action clears the binding");
  check(ctx3.prefs().getAll().isEmpty(), "unknown action writes no pref");
 }

 /** V7: calibration wizard driven by virtual-pad scripts, applied
  * through a real motion call. */
 static void v7Calibration() {
  VirtualGamepad.resetStubs();
  MappingProfile start = new MappingProfile(Controllers.DEFAULT_KEYS);
  CalibrationWizard wizard = new CalibrationWizard(start);
  check(wizard.step() == CalibrationWizard.Step.LEFT_STICK, "wizard starts at LEFT_STICK");
  check(!wizard.feedAxes(VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.1f, MotionEvent.AXIS_Z, 0.8f)), "two sticks at once rejected");
  check(wizard.status().contains("one stick at a time"), "ambiguity status");
  check(!wizard.next(), "no accepted samples yet");
  for (int i = 0; i < 4; i++) check(wizard.feedAxes(VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.1f, MotionEvent.AXIS_Y, 0.0f)), "left-stick sample accepted");
  check(wizard.next() && wizard.step() == CalibrationWizard.Step.RIGHT_STICK, "left stick completes");
  // Right stick via the RX/RY fallback (no Z/RZ keys present).
  for (int i = 0; i < 4; i++) check(wizard.feedAxes(VirtualGamepad.axisOf(MotionEvent.AXIS_RX, 0.2f, MotionEvent.AXIS_RY, -0.2f)), "right-stick RX/RY sample accepted");
  check(wizard.next() && wizard.step() == CalibrationWizard.Step.TRIGGERS, "right stick completes");
  // Triggers via the BRAKE/GAS fallback.
  for (int i = 0; i < 4; i++) check(wizard.feedAxes(VirtualGamepad.axisOf(MotionEvent.AXIS_BRAKE, 0.1f, MotionEvent.AXIS_GAS, 0.15f)), "trigger sample accepted");
  check(wizard.next() && wizard.step() == CalibrationWizard.Step.BUTTONS, "triggers complete");
  check(wizard.currentButtonAction().equals("Confirm"), "first button action");
  check(wizard.feedKey(96), "Confirm keeps its key");
  check(!wizard.feedKey(96), "overlap on Dodge rejected");
  check(wizard.currentButtonAction().equals("Dodge"), "stays on Dodge after rejection");
  check(wizard.feedKey(97), "Dodge keeps its key");
  check(wizard.skipButton(), "Collect skipped, keeps its binding");
  check(wizard.currentButtonAction().equals("Soy sauce"), "skip advances");
  // 67bbc573 (fail-closed bindings): only gamepad buttons bind (96-109 minus C/Z, BUTTON_1..16 = 188-203);
  // 204-207 are non-gamepad keys and are refused. These eight are bindable and not defaults.
  check(!wizard.feedKey(204), "non-gamepad key 204 refused");
  int[] rest = {200, 201, 202, 203, 192, 193, 194, 195};
  for (int code : rest) check(wizard.feedKey(code), "button bound to " + code);
  check(wizard.step() == CalibrationWizard.Step.DPAD, "buttons complete to DPAD");
  check(wizard.feedAxes(VirtualGamepad.axisOf(MotionEvent.AXIS_HAT_X, 1.0f)), "D-pad sample");
  check(wizard.dpadSeen(), "D-pad presence recorded");
  check(wizard.next() && wizard.step() == CalibrationWizard.Step.NEUTRAL, "D-pad completes");
  check(wizard.feedAxes(VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.5f)), "neutral sample");
  check(wizard.neutralWarned(), "off-center rest warns");
  check(wizard.next() && wizard.step() == CalibrationWizard.Step.DONE, "wizard completes");
  check(wizard.status().contains("not centered"), "neutral warning status");
  MappingProfile calibrated = wizard.result();
  check(calibrated != null, "result present at DONE");
  approx(calibrated.neutral[0], 0.1f, "left neutral X from samples");
  approx(calibrated.neutral[1], 0f, "left neutral Y from samples");
  approx(calibrated.neutral[2], 0.2f, "right neutral X from RX samples");
  approx(calibrated.neutral[3], -0.2f, "right neutral Y from RY samples");
  // 7d66c621 (dead-zone slider reach): the profile default is 0 (defer to the global slider), so
  // still samples calibrate to the wizard's own 0.05 minimum instead of the old 0.2 floor.
  approx(calibrated.deadZone, 0.05f, "still sticks calibrate to the 0.05 minimum");
  approx(calibrated.triggerDeadZone, 0.2f, "trigger floor: max sample + 0.05");
  check(calibrated.binding("Collect") == 99, "skipped action keeps its binding");
  check(calibrated.binding("Soy sauce") == 200, "bound action keeps its new key");
  check(start.binding("Soy sauce") == 100 && start.triggerDeadZone == 0f, "starting profile untouched: the wizard edits a copy");

  // Cancel discards everything.
  CalibrationWizard cancelled = new CalibrationWizard(start);
  cancelled.feedAxes(VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.9f));
  cancelled.cancel();
  check(cancelled.result() == null && !cancelled.next() && !cancelled.feedKey(96), "cancel discards");

  // The calibrated profile changes real mapping through Controllers.motion().
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "cal");
  pad.attach(c);
  c.profiles.setDeviceProfile(pad.identity(), calibrated);
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.1f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_X), 0f, "rest value maps to zero under calibration");
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, 0.7f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_X), 0.5f, "calibrated stick: (0.7-0.1-0.2)/0.8");
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_LTRIGGER, 0.15f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_LTRIGGER), 0f, "trigger below the calibrated floor is zero");
  pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_LTRIGGER, 0.6f));
  approx(c.axes.get(1).get(MotionEvent.AXIS_LTRIGGER), 0.5f, "trigger above the floor: (0.6-0.2)/0.8");
 }

 /** V8: boss-deferred joins, drain, precedence, re-queue, reclaim exemption. */
 static void v8Deferral() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  c.fightActive = true;
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "defer");
  pad.attach(c);
  pad.confirm(c);
  check(c.notice.contains("Join deferred"), "fight defers the join");
  check(c.joinGate.isPending(1), "deferred join is pending");
  check(c.assignments.slot(1) < 0, "deferred join takes no slot");
  c.drainDeferredJoins();
  check(c.joinGate.isPending(1), "fight still active: re-queued");
  check(c.assignments.slot(1) < 0, "re-queued join still takes no slot");
  c.fightActive = false;
  c.drainDeferredJoins();
  check(c.assignments.slot(1) == 0, "drain after the fight joins");
  check(c.joinGate.pendingCount() == 0, "drain empties the queue");

  // REJECTED_FULL beats DEFERRED_FIGHT, even during a fight.
  for (int i = 2; i <= 12; i++) {
   VirtualGamepad p = VirtualGamepad.dualSense(i, "fill" + i);
   p.attach(c);
   p.confirm(c);
  }
  check(c.assignments.slot(12) == 11, "eleven more join");
  c.fightActive = true;
  VirtualGamepad extra = VirtualGamepad.dualSense(13, "extra");
  extra.attach(c);
  extra.confirm(c);
  check(c.notice.contains("Registry full"), "registry-full beats deferral");
  check(!c.joinGate.isPending(13), "registry-full join is not queued");

  // A deferred join whose device disconnects is dropped on drain.
  VirtualGamepad.resetStubs();
  FakeContext ctx2 = VirtualGamepad.freshContext();
  Controllers c2 = started(ctx2, new int[1]);
  c2.fightActive = true;
  VirtualGamepad gone = VirtualGamepad.dualSense(1, "gone");
  gone.attach(c2);
  gone.confirm(c2);
  check(c2.joinGate.isPending(1), "deferred before disconnect");
  gone.detach(c2);
  c2.fightActive = false;
  c2.drainDeferredJoins();
  check(c2.joinGate.pendingCount() == 0, "disconnected deferred join dropped");
  check(c2.assignments.slot(1) < 0, "dropped join takes no slot");

  // Reclaims are never deferred.
  VirtualGamepad.resetStubs();
  FakeContext ctx3 = VirtualGamepad.freshContext();
  Controllers c3 = started(ctx3, new int[1]);
  VirtualGamepad kept = VirtualGamepad.dualSense(1, "kept");
  kept.attach(c3);
  kept.confirm(c3);
  kept.detach(c3);
  c3.fightActive = true;
  c3.reclaim = 0;
  VirtualGamepad back = VirtualGamepad.dualSense(2, "kept");
  back.attach(c3);
  back.confirm(c3);
  check(c3.assignments.slot(2) == 0, "reclaim joins during a fight");
 }

 /** V9: ambiguous identities never auto-reclaim WHILE a twin is
  * connected. POLICY CHANGE (D7, 2026-11-15): the Controllers set is no
  * longer sticky. Ambiguity is a live-enumeration property, recomputed
  * on every refresh like the registry flag, so a solo twin can
  * unique-restore again once the duplicate leaves. Fail-closed is
  * preserved: refresh() runs immediately before every join decision in
  * key(), so a twin still connected re-flags the identity before any
  * join is decided (the mid-test checks below still hold). */
 static void v9Ambiguity() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad twin1 = VirtualGamepad.dualSense(1, "twin");
  VirtualGamepad twin2 = VirtualGamepad.dualSense(2, "twin");
  twin1.attach(c);
  twin2.attach(c);
  String identity = twin1.identity();
  check(identity.equals(twin2.identity()), "twins share one identity");
  check(c.registry.findByDeviceId(1).ambiguous && c.registry.findByDeviceId(2).ambiguous, "registry flags both twins");
  check(c.ambiguous.contains(identity), "Controllers flags the identity");
  twin1.confirm(c);
  check(c.assignments.slot(1) == 0, "twin joins");
  twin1.detach(c);
  VirtualGamepad twin3 = VirtualGamepad.dualSense(3, "twin");
  twin3.attach(c);
  twin3.confirm(c);
  check(c.assignments.slot(3) == 1, "ambiguous identity takes a fresh slot, never the reserved one");
  check(c.assignments.devices[0] < 0, "reserved slot stays reserved");
  c.reclaim = 0;
  VirtualGamepad twin4 = VirtualGamepad.dualSense(4, "twin");
  twin4.attach(c);
  twin4.confirm(c);
  check(c.assignments.slot(4) == 0, "explicit reclaim still works for twins");
  twin2.detach(c);
  twin3.detach(c);
  twin4.detach(c);
  VirtualGamepad solo = VirtualGamepad.dualSense(5, "twin");
  solo.attach(c);
  check(!c.registry.findByDeviceId(5).ambiguous, "registry flag clears when one twin leaves");
  check(!c.ambiguous.contains(identity), "Controllers set clears when the duplicate leaves (D7: live-enumeration property, no longer sticky)");
 }

 /** V10: vibrator capability cache, failure retry, once-per-identity log,
  * change invalidation, prune. */
 static void v10VibratorCaps() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "caps");
  pad.attach(c);
  DeviceRecord rec = c.registry.findByDeviceId(1);
  check(rec.hasVibrator && rec.hasAmplitudeControl, "caps recorded");
  VirtualGamepad quiet = VirtualGamepad.noRumble(2, "quiet");
  quiet.attach(c);
  DeviceRecord rec2 = c.registry.findByDeviceId(2);
  check(!rec2.hasVibrator && !rec2.hasAmplitudeControl, "no-rumble pad records no caps");

  // Failed lookup: not cached, retried, logged once per identity with
  // vendor:product only, never the descriptor.
  VirtualGamepad failing = VirtualGamepad.dualSense(3, "descFail");
  failing.attachSilent();
  failing.inputDevice().testFailVibratorLookup = true;
  c.onInputDeviceAdded(3);
  check(!c.registry.findByDeviceId(3).hasVibrator, "failed lookup reads as no caps");
  check(Log.testWarnings().size() == 1, "one warning for the failed lookup");
  check(Log.testWarnings().get(0).contains("1356:3302"), "warning carries vendor:product");
  check(!Log.testWarnings().get(0).contains("descFail"), "warning never carries the descriptor");
  c.onInputDeviceAdded(3);
  check(Log.testWarnings().size() == 1, "no second warning while the lookup keeps failing");
  failing.inputDevice().testFailVibratorLookup = false;
  c.onInputDeviceAdded(3);
  check(c.registry.findByDeviceId(3).hasVibrator, "failed lookup retried on the next refresh");

  // Change invalidation: capability appearing later is seen.
  VirtualGamepad late = VirtualGamepad.noRumble(4, "late");
  late.attach(c);
  check(!c.registry.findByDeviceId(4).hasVibrator, "no caps at first enumeration");
  late.setVibrator(new Vibrator(true, true));
  late.change(c);
  check(c.registry.findByDeviceId(4).hasVibrator, "change invalidates the cached caps");

  // Prune: a reattached identity is looked up fresh.
  VirtualGamepad first = VirtualGamepad.dualSense(5, "prune");
  first.attach(c);
  check(c.registry.findByDeviceId(5).hasVibrator, "caps cached while attached");
  first.detach(c);
  VirtualGamepad second = VirtualGamepad.noRumble(6, "prune");
  second.attach(c);
  check(!c.registry.findByDeviceId(6).hasVibrator, "pruned caps are looked up fresh");
 }

 /** V11: character select + lobby rows driven from live controller state. */
 static void v11SelectLobby() {
  VirtualGamepad.resetStubs();
  CharacterSelect select = new CharacterSelect();
  ArrayList<CharacterSelect.Entry> roster = new ArrayList<>();
  ArrayList<CharacterSelect.Template> templates = new ArrayList<>();
  for (int i = 1; i <= 12; i++) {
   roster.add(new CharacterSelect.Entry(i, "P" + i, 1));
   templates.add(new CharacterSelect.Template(i - 1, "T" + i, ""));
  }
  select.setRoster(roster, templates);
  check(select.cycle(0, 0, 1) && select.profileAt(0) == 1, "slot 0 cycles to first entry");
  check(select.cycle(0, 0, 1) && select.profileAt(0) == 2, "slot 0 cycles to second entry");
  check(select.cycle(1, 1, 1) && select.profileAt(1) == 1, "slot 1 skips the taken entry");
  check(!select.cycle(0, 1, 1) && select.profileAt(0) == 2, "a pad cycles only its own slot");
  check(!select.select(1, 0, 3), "ownership rejects cross-slot select");
  check(!select.select(1, 1, 2), "duplicate prevention");
  check(select.select(1, 1, 3) && select.profileAt(1) == 3, "free entry selects");
  check(!select.setHost(2, 0), "a controller cannot name itself host");
  check(select.setHost(2, CharacterSelect.HOST), "host names the host profile");
  check(select.hostProfile() == 2, "explicit host wins");
  check(select.clear(0, CharacterSelect.HOST) && select.profileAt(0) == 0, "host clears a slot");
  check(select.hostProfile() == 3, "host falls back to the first bound slot");
  check(select.validate(), "select invariant holds");
  long[] bindings = select.bindings();
  check(bindings.length == 12 && bindings[1] == 3, "bindings snapshot");
  bindings[1] = 99;
  check(select.profileAt(1) == 3, "bindings is a copy");
  roster.removeIf(e -> e.id == 3);
  select.setRoster(roster, templates);
  check(select.profileAt(1) == 0, "roster drop clears the assignment");
  check(select.hostProfile() == 0, "no bound slot means no host");
  check(select.validate(), "select invariant holds after the drop");

  // Lobby rows from live assignments + registry state.
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad a = VirtualGamepad.dualSense(1, "lobbyA");
  VirtualGamepad b = VirtualGamepad.dualSense(2, "lobbyB");
  a.attach(c);
  b.attach(c);
  a.confirm(c);
  b.confirm(c);
  b.detach(c);
  check(LobbyRows.slotLine(0, c.assignments.identities[0], c.assignments.devices[0]).equals("Player 1: Ready"), "joined slot line");
  check(LobbyRows.slotLine(1, c.assignments.identities[1], c.assignments.devices[1]).equals("Player 2: Reconnect your controller"), "reserved slot line");
  check(LobbyRows.slotLine(2, c.assignments.identities[2], c.assignments.devices[2]).equals("Player 3: Press Confirm (X) to join"), "never-joined slot line" /* 40df3984 */);
  check(LobbyRows.inventoryHeader(13, 12, 12, 12).equals("Detected gamepads: 13 (registered: 12/12, maximum assigned: 12)"), "inventory header");
  DeviceRecord thirteenth;
  for (int i = 3; i <= 14; i++) VirtualGamepad.dualSense(i, "lobby" + i).attach(c);
  check(c.registry.rejected().size() == 1, "13 live devices reject one");
  thirteenth = c.registry.rejected().get(0);
  String line = LobbyRows.deviceLine(thirteenth.name, thirteenth.deviceId, thirteenth.vendorId,
    thirteenth.productId, false, thirteenth.unregisteredReason, thirteenth.ambiguous);
  check(line.contains("(unregistered: registry full)"), "rejected device line carries the reason");
  DeviceRecord registered = c.registry.findByDeviceId(1);
  String okLine = LobbyRows.deviceLine(registered.name, registered.deviceId, registered.vendorId,
    registered.productId, true, null, registered.ambiguous);
  check(!okLine.contains("unregistered") && !okLine.contains("ambiguous"), "clean device line has no suffix");
 }

 /** V12: the JNI-input contract from the Java side. publish() itself is
  * NOT executed here (see the design doc 2.3); this pins the exact
  * state publish() reads for a 12-pad frame. */
 static void v12JniInputContract() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  ArrayList<VirtualGamepad> pads = new ArrayList<>();
  for (int i = 1; i <= 12; i++) {
   VirtualGamepad pad = i % 2 == 0 ? VirtualGamepad.xbox(i, "jni" + i) : VirtualGamepad.dualSense(i, "jni" + i);
   pads.add(pad);
   pad.attach(c);
   pad.confirm(c);
  }
  int[] canonical = {MotionEvent.AXIS_X, MotionEvent.AXIS_Y, MotionEvent.AXIS_Z, MotionEvent.AXIS_RZ,
    MotionEvent.AXIS_HAT_X, MotionEvent.AXIS_HAT_Y, MotionEvent.AXIS_LTRIGGER, MotionEvent.AXIS_RTRIGGER};
  for (int p = 0; p < 12; p++) {
   float x = 0.3f + 0.05f * p;
   pads.get(p).motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, x, MotionEvent.AXIS_Y, -x,
     MotionEvent.AXIS_Z, x, MotionEvent.AXIS_RZ, -x, MotionEvent.AXIS_RX, x, MotionEvent.AXIS_RY, -x,
     MotionEvent.AXIS_HAT_X, 1.0f, MotionEvent.AXIS_LTRIGGER, 0.5f, MotionEvent.AXIS_RTRIGGER, 0.5f,
     MotionEvent.AXIS_BRAKE, 0.5f, MotionEvent.AXIS_GAS, 0.5f));
  }
  for (int p = 0; p < 12; p++) {
   int dev = c.assignments.devices[p];
   check(dev >= 0, "slot " + p + " connected: publish() reads pending flag 1");
   check(c.assignments.identities[p] != null, "slot " + p + " has an identity: presence bit set");
   Map<Integer, Float> axes = c.axes.get(dev);
   check(axes != null, "slot " + p + " has an axes map");
   for (int axis : canonical) {
    Float v = axes.get(axis);
    check(v != null, "slot " + p + " has canonical axis " + axis);
    check(Float.isFinite(v) && v >= -1f && v <= 1f, "slot " + p + " axis " + axis + " in range");
   }
  }
  pads.get(11).detach(c);
  check(c.assignments.devices[11] < 0, "detached slot reads disconnected");
  check(c.assignments.identities[11] != null, "detached slot keeps its presence bit (reserved)");
  check(!c.axes.containsKey(12), "detached slot axes dropped");
 }

 /** V13: join on any mapped action press (tutorial-entry fix,
  * 2026-11-15). An unassigned controller pressing Dodge (Circle) joins,
  * as does any mapped button; unmapped keys still do not join; an armed
  * reclaim still answers to Confirm only; JoinGate full/defer verdicts
  * still apply to non-Confirm joins. */
 static void v13JoinOnAnyButton() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "anybtn");
  pad.attach(c);
  pad.press(c, KeyEvent.KEYCODE_BUTTON_B);
  check(c.assignments.slot(1) == 0, "Dodge press joins slot 0");
  check(c.notice.equals("Player 1 joined"), "Dodge join notice");
  pad.release(c, KeyEvent.KEYCODE_BUTTON_B);

  VirtualGamepad pad2 = VirtualGamepad.dualSense(2, "anybtn2");
  pad2.attach(c);
  pad2.press(c, KeyEvent.KEYCODE_BUTTON_X);
  check(c.assignments.slot(2) == 1, "Collect press joins slot 1");
  pad2.release(c, KeyEvent.KEYCODE_BUTTON_X);

  // Unmapped keys never join.
  VirtualGamepad pad3 = VirtualGamepad.dualSense(3, "unmapped");
  pad3.attach(c);
  pad3.press(c, KeyEvent.KEYCODE_DPAD_UP);
  check(c.assignments.slot(3) < 0, "D-pad press takes no slot");
  pad3.release(c, KeyEvent.KEYCODE_DPAD_UP);

  // Reclaim stays Confirm-only: arm a reclaim, Dodge does nothing.
  pad.detach(c);
  check(c.assignments.devices[0] < 0 && c.assignments.identities[0] != null, "slot 0 reserved after detach");
  c.reclaim = 0;
  VirtualGamepad same = VirtualGamepad.dualSense(4, "anybtn");
  same.attach(c);
  same.press(c, KeyEvent.KEYCODE_BUTTON_B);
  check(c.assignments.slot(4) < 0, "Dodge does not reclaim");
  check(c.reclaim == 0, "reclaim stays armed after a Dodge press");
  same.release(c, KeyEvent.KEYCODE_BUTTON_B);
  same.press(c, KeyEvent.KEYCODE_BUTTON_A);
  check(c.assignments.slot(4) == 0, "Confirm reclaims the reserved slot");
  check(c.reclaim < 0, "reclaim disarmed after the Confirm press");
  same.release(c, KeyEvent.KEYCODE_BUTTON_A);

  // JoinGate verdicts still apply to non-Confirm joins: fill the
  // registry, then a Dodge press from a 13th pad is refused.
  VirtualGamepad.resetStubs();
  FakeContext ctx2 = VirtualGamepad.freshContext();
  Controllers c2 = started(ctx2, new int[1]);
  for (int i = 1; i <= 12; i++) {
   VirtualGamepad p = VirtualGamepad.dualSense(i, "fill" + i);
   p.attach(c2);
   p.confirm(c2);
  }
  VirtualGamepad extra = VirtualGamepad.dualSense(13, "extra13");
  extra.attach(c2);
  extra.press(c2, KeyEvent.KEYCODE_BUTTON_B);
  check(c2.assignments.slot(13) < 0, "13th Dodge press takes no slot");
  check(c2.notice.contains("Registry full"), "13th Dodge notice");
  check(!c2.joinGate.isPending(13), "registry-full Dodge join is not queued");

  // Fight deferral still applies to non-Confirm joins.
  VirtualGamepad.resetStubs();
  FakeContext ctx3 = VirtualGamepad.freshContext();
  Controllers c3 = started(ctx3, new int[1]);
  c3.fightActive = true;
  VirtualGamepad defer = VirtualGamepad.dualSense(1, "deferdodge");
  defer.attach(c3);
  defer.press(c3, KeyEvent.KEYCODE_BUTTON_B);
  check(c3.notice.contains("Join deferred"), "fight defers a Dodge join");
  check(c3.joinGate.isPending(1), "deferred Dodge join is pending");
  check(c3.assignments.slot(1) < 0, "deferred Dodge join takes no slot");
  c3.fightActive = false;
  c3.drainDeferredJoins();
  check(c3.assignments.slot(1) == 0, "drain after the fight joins the Dodge joiner");
 }

 /** V14: ambiguity recompute + unique-restore after departure (D7,
  * 2026-11-15). The ambiguous set recomputes from the live enumeration
  * on every refresh: it clears when the duplicate leaves, so a solo
  * twin unique-restores its reserved slot on Confirm without an
  * explicit reclaim; it re-flags when a twin returns, so a fresh slot
  * is still taken while a twin stays connected; explicit reclaim still
  * works under ambiguity. The pause-menu reclaim UI that arms this path
  * in game is not JVM-testable; device evidence is owed for it. */
 static void v14AmbiguityRecompute() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad twin1 = VirtualGamepad.dualSense(1, "twin");
  twin1.attach(c);
  twin1.confirm(c);
  check(c.assignments.slot(1) == 0, "first twin joins slot 0");
  String identity = twin1.identity();
  VirtualGamepad twin2 = VirtualGamepad.dualSense(2, "twin");
  twin2.attach(c);
  check(c.ambiguous.contains(identity), "twin sighting flags the identity");
  twin1.detach(c);
  check(c.assignments.devices[0] < 0 && c.assignments.identities[0] != null, "slot 0 reserved after detach");
  check(!c.ambiguous.contains(identity), "ambiguity clears when only one twin remains connected");
  twin2.detach(c);
  check(!c.ambiguous.contains(identity), "ambiguity stays clear when the last twin leaves");
  VirtualGamepad solo = VirtualGamepad.dualSense(3, "twin");
  solo.attach(c);
  check(!c.ambiguous.contains(identity), "solo twin is unambiguous on attach");
  solo.confirm(c);
  check(c.assignments.slot(3) == 0, "solo twin unique-restores the reserved slot after the duplicate leaves");
  VirtualGamepad twin4 = VirtualGamepad.dualSense(4, "twin");
  twin4.attach(c);
  check(c.ambiguous.contains(identity), "ambiguity re-flags when a twin returns");
  twin4.confirm(c);
  check(c.assignments.slot(4) == 1, "returning twin takes a fresh slot while the solo twin is connected");
  solo.detach(c);
  check(c.assignments.devices[0] < 0, "slot 0 reserved again after the solo twin leaves");
  VirtualGamepad twin5 = VirtualGamepad.dualSense(5, "twin");
  twin5.attach(c);
  check(c.ambiguous.contains(identity), "ambiguity re-flags when a second twin attaches");
  twin5.confirm(c);
  check(c.assignments.slot(5) == 2, "ambiguous identity takes a fresh slot while a twin stays connected");
  check(c.assignments.devices[0] < 0, "reserved slot stays reserved under ambiguity");
  c.reclaim = 0;
  VirtualGamepad twin6 = VirtualGamepad.dualSense(6, "twin");
  twin6.attach(c);
  twin6.confirm(c);
  check(c.assignments.slot(6) == 0, "explicit reclaim still works under ambiguity");
  check(c.reclaim < 0, "reclaim disarmed after the Confirm press");
 }

 /** V15: controller seats (C1, Boss 2026-11-19): seats only for joined
  * players. A paired but unjoined DualSense holds no seat, so 12
  * virtual pads join with it paired. The accepted tradeoff: once 12
  * pads hold seats, the DualSense's own join is the 13th and is
  * rejected as full. */
 static void v15ControllerSeats() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  VirtualGamepad dualsense = VirtualGamepad.dualSense(1, "dualsense");
  dualsense.attach(c);
  check(c.assignments.slot(1) < 0, "paired DualSense holds no seat");
  for (int i = 2; i <= 13; i++) {
   VirtualGamepad pad = VirtualGamepad.dualSense(i, "seat" + i);
   pad.attach(c);
   pad.confirm(c);
   check(c.assignments.slot(i) == i - 2, "pad " + i + " joins slot " + (i - 2));
  }
  check(c.registry.size() == 12 && c.registry.rejected().size() == 1, "13 detected devices, 12 registered");
  // Same snapshot rule as A-E2: the 12th join's refresh ran before the
  // join, so sync once more before reading the count.
  c.onInputDeviceAdded(13);
  check(c.registry.joinedCount() == 12, "twelve seats held");
  check(c.assignments.slot(13) == 11, "12th pad holds the last seat despite registry rejection");
  dualsense.confirm(c);
  check(c.assignments.slot(1) < 0, "DualSense takes no seat once 12 are held");
  check(c.notice.contains("Registry full"), "13th join refused as full");
  c.assignments.release(11);
  dualsense.confirm(c);
  check(c.assignments.slot(1) == 11, "release frees a seat for the DualSense");
 }

 /** V16: explicit reclaim arming (N-4, G-065). armReclaim arms only a reserved-disconnected slot; a stale arm attempt after the reclaim completed (the lobby's click following the answering key press) is a no-op, so the reclaim cannot re-arm itself. */
 static void v16ReclaimArm() {
  VirtualGamepad.resetStubs();
  FakeContext ctx = VirtualGamepad.freshContext();
  Controllers c = started(ctx, new int[1]);
  check(!c.armReclaim(5), "arming a never-reserved slot refuses");
  check(c.reclaim < 0, "refused arm leaves no reclaim armed");
  check(c.notice.contains("no reserved identity"), "refused arm reports the missing reservation");
  check(!c.armReclaim(-1) && !c.armReclaim(12), "out-of-range arms refuse");
  VirtualGamepad pad = VirtualGamepad.dualSense(1, "descA");
  pad.attach(c);
  pad.confirm(c);
  check(c.assignments.slot(1) == 0, "pad joins slot 0");
  check(!c.armReclaim(0), "arming a held slot refuses");
  check(c.reclaim < 0, "refused arm on a held slot leaves no reclaim armed");
  check(c.notice.contains("already held"), "refused arm reports the held slot");
  pad.detach(c);
  check(c.assignments.devices[0] < 0 && c.assignments.identities[0].equals("1356:3302:descA"), "detach reserves the identity");
  check(c.armReclaim(0), "arming a reserved-disconnected slot succeeds");
  check(c.reclaim == 0, "arm sets the reclaim slot");
  check(c.notice.contains("Awaiting explicit reclaim for P1"), "arm reports the awaited slot");
  VirtualGamepad back = VirtualGamepad.dualSense(9, "descA");
  back.attach(c);
  back.confirm(c);
  check(c.notice.contains("Slot reclaimed"), "matching identity reclaims after the arm");
  check(c.assignments.devices[0] == 9, "reclaim attaches the device");
  check(c.reclaim < 0, "a completed reclaim disarms");
  // N-4a: the lobby click that follows the answering key press re-arms through the same button; the guard makes it a no-op.
  check(!c.armReclaim(0), "a stale arm after a completed reclaim refuses");
  check(c.reclaim < 0, "the stale arm leaves no reclaim armed");
  check(c.assignments.devices[0] == 9, "the stale arm leaves the reclaimed slot held");
 }
}

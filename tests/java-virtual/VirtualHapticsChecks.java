package com.ramentime.game.controllers;

import android.os.Build;
import android.os.SystemClock;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.view.InputDevice;
import java.util.*;

/** Stage H-virtual Layer 1 haptics checks: AndroidFeedback driven
 * through stub Vibrators that record every request, plus the
 * GameActivity loop shape (HapticRouter.resolve per player). A
 * recorded waveform is a REQUEST, never felt output: real rumble
 * motors are physical Stage H. Sections H1-H6 follow
 * docs/stage-h-virtual-suite.md section 3. Run by
 * tests/run-virtual-gamepad.cmd on the PC (JVM, no Android). */
public final class VirtualHapticsChecks {
 static int checks;
 static void check(boolean pass, String why) { checks++; if (!pass) throw new AssertionError(why); }
 static void checkWave(VibrationEffect effect, long[] timings, int[] amplitudes, String why) {
  checks++;
  if (effect == null || !Arrays.equals(effect.testTimings(), timings)
    || !Arrays.equals(effect.testAmplitudes(), amplitudes) || effect.testRepeat() != -1) {
   throw new AssertionError(why + " (effect=" + describe(effect) + ")");
  }
 }
 static String describe(VibrationEffect effect) {
  if (effect == null) return "null";
  return Arrays.toString(effect.testTimings()) + "/" + Arrays.toString(effect.testAmplitudes())
    + "/repeat=" + effect.testRepeat();
 }

 /** 12 joined pads: even slots DualSense (amplitude control), odd
  * slots Xbox-style (no amplitude control). */
 static final class Harness {
  final FakeContext ctx;
  final Controllers controllers;
  final VirtualGamepad[] pads = new VirtualGamepad[12];

  Harness() {
   ctx = VirtualGamepad.freshContext();
   int[] counts = {0};
   controllers = VirtualGamepad.freshControllers(ctx, counts);
   controllers.start();
   for (int i = 0; i < 12; i++) {
    VirtualGamepad pad = i % 2 == 0
      ? VirtualGamepad.dualSense(i + 1, "hap" + i)
      : VirtualGamepad.xbox(i + 1, "hap" + i);
    pads[i] = pad;
    pad.attach(controllers);
    pad.confirm(controllers);
   }
  }
  AndroidFeedback feedback() { return controllers.feedback; }
  Vibrator vibrator(int p) { return pads[p].vibrator(); }
  void clearAll() { for (VirtualGamepad pad : pads) pad.vibrator().testClear(); }
  void playAt(int p, Feedback.Event event, long t) {
   SystemClock.testSetUptime(t);
   feedback().play(p, event);
  }
 }

 public static void main(String[] args) {
  h1Routing();
  h2Waveforms();
  h3CluckLoopShape();
  h4SlamWindow();
  h5Guards();
  h6Lifecycle();
  System.out.println(checks + " virtual haptics checks passed");
 }

 /** H1: 12 distinct vibrators, one event per player, no cross-talk. */
 static void h1Routing() {
  VirtualGamepad.resetStubs();
  Harness h = new Harness();
  Feedback.Event[] events = {Feedback.Event.Dodge, Feedback.Event.EggThrow, Feedback.Event.EggImpact,
    Feedback.Event.Revived, Feedback.Event.PlayerDamage, Feedback.Event.Cluck,
    Feedback.Event.PhoenixScream, Feedback.Event.PoisonPeck, Feedback.Event.PlayerThrown,
    Feedback.Event.TeleportArrival, Feedback.Event.ChargeReady, Feedback.Event.EggPickup};
  for (int p = 0; p < 12; p++) h.playAt(p, events[p], 1000L * (p + 1));
  for (int p = 0; p < 12; p++) {
   check(h.vibrator(p).testRecorded().size() == 1, "player " + p + " vibrator got exactly one request");
   check(h.vibrator(p).testRecorded().get(0).testRepeat() == -1, "player " + p + " waveform does not repeat");
  }
  int total = 0;
  for (int p = 0; p < 12; p++) total += h.vibrator(p).testRecorded().size();
  check(total == 12, "no dropped, extra, or cross-talk plays");
 }

 /** H2: waveform contents, scale formula, both amplitude paths,
  * reduced motion, per-player independence, min-1 clamps. */
 static void h2Waveforms() {
  VirtualGamepad.resetStubs();
  Harness h = new Harness();
  // Defaults: global 0.5, intensity 0.5 -> scale 0.25.
  h.playAt(0, Feedback.Event.Dodge, 1000);
  checkWave(h.vibrator(0).testRecorded().get(0), new long[]{25}, new int[]{18}, "Dodge amplitude pad: round(70*0.25)=18");
  h.playAt(0, Feedback.Event.GroundSlam, 2000);
  checkWave(h.vibrator(0).testRecorded().get(1), new long[]{75, 35, 150}, new int[]{64, 0, 50}, "GroundSlam amplitude pad: zeros stay zero");
  h.playAt(0, Feedback.Event.PoisonPeck, 3000);
  checkWave(h.vibrator(0).testRecorded().get(2), new long[]{90, 80, 40, 100, 40}, new int[]{58, 0, 20, 0, 20}, "PoisonPeck amplitude pad");
  h.playAt(0, Feedback.Event.Revived, 4000);
  checkWave(h.vibrator(0).testRecorded().get(3), new long[]{90, 80, 90, 80, 180}, new int[]{35, 0, 45, 0, 55}, "Revived amplitude pad");
  h.playAt(0, Feedback.Event.PlayerDamage, 5000);
  checkWave(h.vibrator(0).testRecorded().get(4), new long[]{140}, new int[]{58}, "PlayerDamage default waveform");
  check(h.feedback().result[0].equals("UNVERIFIED: request accepted; confirm physical output"), "success result string");

  // No amplitude control: amplitudes become DEFAULT_AMPLITUDE and
  // every timing scales, pauses included (8a75d116, haptics depth 4:
  // scaling only the pulses turned low intensity into mostly silence).
  h.playAt(1, Feedback.Event.Dodge, 6000);
  checkWave(h.vibrator(1).testRecorded().get(0), new long[]{6}, new int[]{-1}, "Dodge no-amplitude pad: timing round(25*0.25)=6");
  h.playAt(1, Feedback.Event.GroundSlam, 7000);
  checkWave(h.vibrator(1).testRecorded().get(1), new long[]{19, 9, 38}, new int[]{-1, 0, -1}, "GroundSlam no-amplitude pad: the pause scales too, round(35*0.25)=9, and stays silent");

  // Reduced motion applies the .4f factor: scale 0.5*0.5*0.4 = 0.1.
  h.feedback().reduced = true;
  h.playAt(0, Feedback.Event.Dodge, 8000);
  checkWave(h.vibrator(0).testRecorded().get(5), new long[]{25}, new int[]{7}, "reduced motion: round(70*0.1)=7");
  h.feedback().reduced = false;

  // Per-player independence under one global.
  h.feedback().intensity[0] = 1.0f;
  h.feedback().intensity[2] = 0.2f;
  h.playAt(0, Feedback.Event.Dodge, 9000);
  h.playAt(2, Feedback.Event.Dodge, 10000);
  checkWave(h.vibrator(0).testRecorded().get(6), new long[]{25}, new int[]{35}, "intensity 1.0: round(70*0.5)=35");
  checkWave(h.vibrator(2).testRecorded().get(0), new long[]{25}, new int[]{7}, "intensity 0.2: round(70*0.1)=7");
  h.feedback().intensity[0] = 0.5f;
  h.feedback().intensity[2] = 0.5f;

  // Min-1 clamps: a tiny scale never silences a nonzero entry.
  h.feedback().intensity[0] = 0.01f;
  h.playAt(0, Feedback.Event.Dodge, 11000);
  checkWave(h.vibrator(0).testRecorded().get(7), new long[]{25}, new int[]{1}, "amplitude clamps to min 1");
  h.feedback().intensity[1] = 0.01f;
  h.playAt(1, Feedback.Event.Dodge, 12000);
  checkWave(h.vibrator(1).testRecorded().get(2), new long[]{1}, new int[]{-1}, "timing clamps to min 1");

  // Stage B: the pickup gets its own light double-tap, distinct
  // from the single-blip Dodge/ChargeReady. Reset the intensity
  // the min-1 clamp left behind so the scale is the 0.25 default
  // again. A recorded waveform is a request, never felt output:
  // the real feel of the double-tap stays device-owed.
  h.feedback().intensity[0] = 0.5f;
  h.playAt(0, Feedback.Event.EggPickup, 13000);
  checkWave(h.vibrator(0).testRecorded().get(8), new long[]{25, 40, 25}, new int[]{18, 0, 18}, "EggPickup double-tap: round(70*0.25)=18, zeros stay zero");
  check(!Arrays.equals(h.vibrator(0).testRecorded().get(8).testTimings(), h.vibrator(0).testRecorded().get(0).testTimings()), "EggPickup timings differ from Dodge");
 }

 /** H3: the GameActivity loop shape: resolve per player, null skipped,
  * cluck sound-only, priority chain end to end. */
 static void h3CluckLoopShape() {
  VirtualGamepad.resetStubs();
  Harness h = new Harness();
  int[] words = {65536, 32 | 65536, 32768 | 32, 64, 0, 128, 1, 65536 | 32768, 32 | 64, 256, 512, 8192};
  Feedback.Event[] expected = {null, Feedback.Event.PlayerDamage, Feedback.Event.GroundSlam,
    Feedback.Event.Cluck, null, Feedback.Event.Revived, Feedback.Event.EggPickup,
    Feedback.Event.GroundSlam, Feedback.Event.Cluck, Feedback.Event.Revived,
    Feedback.Event.PhoenixScream, Feedback.Event.PlayerThrown};
  for (int p = 0; p < 12; p++) {
   Feedback.Event event = HapticRouter.resolve(words[p]);
   check(event == expected[p], "player " + p + " resolves word " + words[p]);
   SystemClock.testSetUptime(1000L * (p + 1));
   if (event != null) h.feedback().play(p, event);
  }
  for (int p = 0; p < 12; p++) {
   int want = expected[p] == null ? 0 : 1;
   check(h.vibrator(p).testRecorded().size() == want, "player " + p + " loop plays " + want);
  }
  check(h.vibrator(0).testRecorded().isEmpty(), "cluck-only word never vibrates");
  check(h.vibrator(1).testRecorded().size() == 1, "cluck combined with damage still vibrates once");
 }

 /** H4: the GroundSlam 260 ms suppression window, per player. */
 static void h4SlamWindow() {
  VirtualGamepad.resetStubs();
  Harness h = new Harness();
  h.playAt(0, Feedback.Event.GroundSlam, 1000);
  check(h.vibrator(0).testRecorded().size() == 1, "slam plays");
  h.playAt(0, Feedback.Event.Dodge, 1100);
  check(h.vibrator(0).testRecorded().size() == 1, "non-slam suppressed inside the window");
  h.playAt(0, Feedback.Event.GroundSlam, 1100);
  check(h.vibrator(0).testRecorded().size() == 2, "slam itself is exempt");
  h.playAt(0, Feedback.Event.Dodge, 1300);
  check(h.vibrator(0).testRecorded().size() == 2, "window extends from the second slam");
  h.playAt(0, Feedback.Event.Dodge, 1360);
  check(h.vibrator(0).testRecorded().size() == 3, "window boundary is exclusive: 1360 plays");
  h.playAt(1, Feedback.Event.Dodge, 1100);
  check(h.vibrator(1).testRecorded().size() == 1, "window is per-player");
  h.playAt(0, Feedback.Event.GroundSlam, 2000);
  check(h.vibrator(0).testRecorded().size() == 4, "third slam plays");
  h.feedback().stop(0);
  h.playAt(0, Feedback.Event.Dodge, 2100);
  check(h.vibrator(0).testRecorded().size() == 5, "stop clears the window");
 }

 /** H5: guards produce no vibrate call. */
 static void h5Guards() {
  VirtualGamepad.resetStubs();
  Harness h = new Harness();
  h.clearAll();
  h.feedback().play(-1, Feedback.Event.Dodge);
  h.feedback().play(12, Feedback.Event.Dodge);
  for (int p = 0; p < 12; p++) check(h.vibrator(p).testRecorded().isEmpty(), "out-of-range play " + p + " is a no-op");
  h.feedback().globallyEnabled = false;
  h.playAt(0, Feedback.Event.Dodge, 1000);
  check(h.vibrator(0).testRecorded().isEmpty(), "globally disabled plays nothing");
  h.feedback().globallyEnabled = true;
  h.feedback().enabled[3] = false;
  h.playAt(3, Feedback.Event.Dodge, 2000);
  check(h.vibrator(3).testRecorded().isEmpty(), "per-player disabled plays nothing");
  h.feedback().enabled[3] = true;
  h.feedback().global = 0f;
  h.playAt(0, Feedback.Event.Dodge, 3000);
  check(h.vibrator(0).testRecorded().isEmpty(), "zero global plays nothing");
  h.feedback().global = 0.5f;
  h.feedback().intensity[4] = 0f;
  h.playAt(4, Feedback.Event.Dodge, 4000);
  check(h.vibrator(4).testRecorded().isEmpty(), "zero intensity plays nothing");
  h.feedback().intensity[4] = 0.5f;
  h.controllers.assignments.release(5);
  h.playAt(5, Feedback.Event.Dodge, 5000);
  check(h.vibrator(5).testRecorded().isEmpty(), "unassigned slot plays nothing");
  check(h.feedback().result[5].equals("UNSUPPORTED: no accessible controller vibrator"), "unassigned slot reports unsupported");
  // Release frees the slot, not the registry seat: the old pad
  // must leave the enumeration or the 13th device is rejected.
  h.pads[5].detach(h.controllers);
  VirtualGamepad quiet = VirtualGamepad.noRumble(20, "quiet");
  quiet.attach(h.controllers);
  quiet.confirm(h.controllers);
  int slot = h.controllers.assignments.slot(20);
  check(slot == 5, "no-rumble pad takes the released slot");
  h.playAt(slot, Feedback.Event.Dodge, 6000);
  check(quiet.vibrator().testRecorded().isEmpty(), "no-rumble pad plays nothing");
  check(h.feedback().result[slot].equals("UNSUPPORTED: no accessible controller vibrator"), "no-rumble pad reports unsupported");
 }

 /** H6: stop/stopAll, change vs detach, supportsRumble, SDK<31 path,
  * exception path. */
 static void h6Lifecycle() {
  VirtualGamepad.resetStubs();
  Harness h = new Harness();
  h.clearAll();
  h.feedback().stop(2);
  check(h.vibrator(2).testCancels() == 1, "stop cancels that device");
  for (int p = 0; p < 12; p++) if (p != 2) check(h.vibrator(p).testCancels() == 0, "stop touches only its device");
  h.clearAll();
  h.feedback().stopAll();
  for (int p = 0; p < 12; p++) check(h.vibrator(p).testCancels() == 1, "stopAll cancels player " + p);
  h.clearAll();

  // Change (device present): the refresh path stops the slot.
  h.pads[0].change(h.controllers);
  check(h.vibrator(0).testCancels() == 1, "device change stops the slot");
  // Detach (device gone): there is no vibrator left to cancel. The
  // stop() call runs but finds no device; the slot disconnects.
  h.clearAll();
  h.pads[1].detach(h.controllers);
  check(h.vibrator(1).testCancels() == 0, "detach cannot cancel a vanished vibrator");
  check(h.controllers.assignments.devices[1] < 0, "detach disconnects the slot");

  check(h.feedback().supportsRumble(0), "rumble pad supports rumble");
  check(!h.feedback().supportsRumble(1), "disconnected slot does not");
  VirtualGamepad quiet = VirtualGamepad.noRumble(20, "quiet2");
  quiet.attach(h.controllers);
  quiet.confirm(h.controllers);
  check(!h.feedback().supportsRumble(h.controllers.assignments.slot(20)), "no-rumble pad does not support rumble");

  // SDK<31: the getVibrator path.
  Build.VERSION.SDK_INT = 30;
  check(h.feedback().supportsRumble(0), "SDK<31 path finds the vibrator");
  h.clearAll();
  h.playAt(0, Feedback.Event.Dodge, 1000);
  check(h.vibrator(0).testRecorded().size() == 1, "SDK<31 path plays");
  Build.VERSION.SDK_INT = 34;

  // Exception path: a throwing lookup reads as no rumble, and play
  // reports the failure instead of crashing.
  h.pads[3].inputDevice().testFailVibratorLookup = true;
  check(!h.feedback().supportsRumble(3), "throwing lookup reads as unsupported");
  h.playAt(3, Feedback.Event.Dodge, 2000);
  check(h.vibrator(3).testRecorded().isEmpty(), "throwing lookup plays nothing");
  check(h.feedback().result[3].equals("UNVERIFIED: RuntimeException"), "play reports the lookup failure");
  h.pads[3].inputDevice().testFailVibratorLookup = false;
  check(h.feedback().supportsRumble(3), "recovered lookup supports rumble again");
  check(InputDevice.getDevice(4) != null, "stub registry intact at the end");
 }
}

package com.ramentime.game.controllers;

import android.view.KeyEvent;
import android.view.MotionEvent;
import java.util.*;

/** Seeded chaos driver for the Stage H-virtual harness: an emulated
 * controller storm against the real production Controllers path, built
 * only on VirtualGamepad.attach/detach/change/press/release/motion
 * against the stub Controllers. It never touches game input handling;
 * the harness tests the game as-is.
 *
 * Profiles:
 * - JITTER: randomized hold timing and axis jitter only.
 * - STORM: bursty holds, simultaneous multi-pad input, conflicting
 *   directions across pads and stick-vs-hat.
 * - CHURN: random virtual-pad connect/disconnect, dropped and
 *   duplicated inputs.
 *
 * Seeded java.util.Random; the seed and profile print in the run
 * output so any run is reproducible from its seed alone. */
public final class ChaosGamepad {
 public enum Profile { JITTER, STORM, CHURN }

 private static final int[] BUTTONS = {
  KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_BUTTON_B,
  KeyEvent.KEYCODE_BUTTON_X, KeyEvent.KEYCODE_BUTTON_Y,
  KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1 };

 /** Drive one profile for {@code steps} ticks. Returns the pads that
  * are still attached at the end, in id order. */
 public static List<VirtualGamepad> run(Controllers c, Profile profile, long seed, int steps) {
  System.out.println("CHAOS profile=" + profile + " seed=" + seed + " steps=" + steps);
  Random rng = new Random(seed);
  List<VirtualGamepad> pads = new ArrayList<>();
  for (int i = 1; i <= 12; i++) pads.add(VirtualGamepad.dualSense(i, "chaos" + i));
  boolean[] attached = new boolean[12];
  for (VirtualGamepad pad : pads) {
   pad.attach(c);
   attached[pad.deviceId() - 1] = true;
  }
  if (profile == Profile.CHURN) {
   // CHURN starts from a half-connected lobby: only even pads join.
   for (int i = 0; i < 12; i += 2) pads.get(i).confirm(c);
  } else {
   for (VirtualGamepad pad : pads) pad.confirm(c);
  }
  for (int t = 0; t < steps; t++) {
   switch (profile) {
    case JITTER: jitterStep(c, pads, attached, rng); break;
    case STORM: stormStep(c, pads, attached, rng); break;
    case CHURN: churnStep(c, pads, attached, rng); break;
   }
  }
  List<VirtualGamepad> live = new ArrayList<>();
  for (int i = 0; i < 12; i++) if (attached[i]) live.add(pads.get(i));
  return live;
 }

 private static void jitterStep(Controllers c, List<VirtualGamepad> pads, boolean[] attached, Random rng) {
  for (int i = 0; i < 12; i++) {
   if (!attached[i]) continue;
   VirtualGamepad pad = pads.get(i);
   // Randomized hold timing: mostly a jittered stick, sometimes centred.
   float x = rng.nextFloat() * 0.6f - 0.3f;
   float y = rng.nextFloat() * 0.6f - 0.3f;
   if (rng.nextInt(5) == 0) x = 0f;
   if (rng.nextInt(5) == 0) y = 0f;
   pad.motion(c, VirtualGamepad.axisOf(MotionEvent.AXIS_X, x, MotionEvent.AXIS_Y, y));
   if (rng.nextInt(20) == 0) {
    pad.press(c, KeyEvent.KEYCODE_BUTTON_A);
    pad.release(c, KeyEvent.KEYCODE_BUTTON_A);
   }
  }
 }

 private static void stormStep(Controllers c, List<VirtualGamepad> pads, boolean[] attached, Random rng) {
  // Conflicting directions across pads: neighbours push opposite ways.
  for (int i = 0; i < 12; i++) {
   if (!attached[i]) continue;
   VirtualGamepad pad = pads.get(i);
   float sx = (i % 2 == 0) ? 1f : -1f;
   float sy = (i % 3 == 0) ? 1f : -1f;
   // Stick-vs-hat conflict: the stick says one way, the hat the other.
   pad.motion(c, VirtualGamepad.axisOf(
    MotionEvent.AXIS_X, sx, MotionEvent.AXIS_Y, sy,
    MotionEvent.AXIS_HAT_X, -sx, MotionEvent.AXIS_HAT_Y, -sy));
  }
  // Simultaneous multi-pad input: a burst of buttons across pads.
  int burst = 1 + rng.nextInt(4);
  for (int b = 0; b < burst; b++) {
   int i = rng.nextInt(12);
   if (!attached[i]) continue;
   int key = BUTTONS[rng.nextInt(BUTTONS.length)];
   pads.get(i).press(c, key);
   if (rng.nextInt(3) != 0) pads.get(i).release(c, key); // else: held into the next tick
  }
 }

 private static void churnStep(Controllers c, List<VirtualGamepad> pads, boolean[] attached, Random rng) {
  int roll = rng.nextInt(10);
  if (roll < 2) {
   // Connect/disconnect churn: drop a live pad or revive a dead one.
   int i = rng.nextInt(12);
   if (attached[i]) {
    pads.get(i).detach(c);
    attached[i] = false;
   } else {
    pads.get(i).attach(c);
    attached[i] = true;
    pads.get(i).confirm(c);
   }
  } else if (roll < 3) {
   // Capability change: rebuild a live pad in place.
   int i = rng.nextInt(12);
   if (attached[i]) pads.get(i).change(c);
  } else {
   // Dropped input (a tick with nothing sent) or a duplicated press.
   int i = rng.nextInt(12);
   if (!attached[i]) return;
   if (rng.nextInt(4) == 0) return; // dropped: no input this tick
   pads.get(i).press(c, KeyEvent.KEYCODE_BUTTON_A);
   if (rng.nextInt(2) == 0) pads.get(i).press(c, KeyEvent.KEYCODE_BUTTON_A); // duplicated
   pads.get(i).release(c, KeyEvent.KEYCODE_BUTTON_A);
   if (rng.nextInt(2) == 0) pads.get(i).release(c, KeyEvent.KEYCODE_BUTTON_A); // duplicated
   pads.get(i).motion(c, VirtualGamepad.axisOf(
    MotionEvent.AXIS_X, rng.nextFloat() * 2f - 1f,
    MotionEvent.AXIS_Y, rng.nextFloat() * 2f - 1f));
  }
 }
}

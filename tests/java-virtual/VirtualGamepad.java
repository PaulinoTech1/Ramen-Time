package com.ramentime.game.controllers;

import android.content.Context;
import android.content.SharedPreferences;
import android.hardware.input.InputManager;
import android.os.Build;
import android.os.SystemClock;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.util.Log;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import java.util.*;

/** Stub Context for the Stage H-virtual harness: one in-memory prefs
 * file and one InputManager. Package-private; the checks use it
 * through VirtualGamepad.freshControllers(). */
final class FakeContext extends Context {
 private final SharedPreferences prefs = new SharedPreferences();
 private final InputManager input = new InputManager();

 @Override @SuppressWarnings("unchecked")
 public <T> T getSystemService(Class<T> serviceClass) {
  if (serviceClass == InputManager.class) return (T) input;
  return null;
 }
 @Override public SharedPreferences getSharedPreferences(String name, int mode) { return prefs; }
 SharedPreferences prefs() { return prefs; }
 InputManager inputManager() { return input; }
}

/** A scriptable virtual gamepad for the Stage H-virtual harness. It
 * owns one virtual device's configuration (identity, axes, vibrator),
 * drives the stub InputDevice registry, and fires the listener
 * callbacks exactly as the framework would. Two pad models:
 * DualSense-style (Z/RZ aim, LTRIGGER/RTRIGGER) and Xbox-style
 * (RX/RY aim, BRAKE/GAS triggers). Configuration mutators apply on
 * the next attach/change; a capability change is delivered through
 * change(), which rebuilds the InputDevice and fires Changed. */
public final class VirtualGamepad {
 public static final int DUALSENSE_VENDOR = 0x54c;
 public static final int DUALSENSE_PRODUCT = 0xce6;
 public static final int XBOX_VENDOR = 0x45e;
 public static final int XBOX_PRODUCT = 0x2ea;

 /** One axis descriptor in the pad configuration. */
 private static final class AxisConfig {
  int axis; float min; float max; float flat;
  AxisConfig(int axis, float min, float max, float flat) {
   this.axis = axis; this.min = min; this.max = max; this.flat = flat;
  }
 }

 private final int id;
 private final String name;
 private final int vendorId;
 private final int productId;
 private final String descriptor;
 private final boolean virtual;
 private final ArrayList<AxisConfig> axes = new ArrayList<>();
 private Vibrator vibrator;
 private InputDevice built;

 private VirtualGamepad(int id, String name, int vendorId, int productId,
   String descriptor, boolean virtual) {
  this.id = id;
  this.name = name;
  this.vendorId = vendorId;
  this.productId = productId;
  this.descriptor = descriptor;
  this.virtual = virtual;
  this.vibrator = new Vibrator(true, true);
 }

 /** DualSense-style pad: Z/RZ aim, LTRIGGER/RTRIGGER, amplitude control. */
 public static VirtualGamepad dualSense(int id, String descriptor) {
  VirtualGamepad pad = new VirtualGamepad(id, "DualSense", DUALSENSE_VENDOR, DUALSENSE_PRODUCT, descriptor, false);
  pad.stickAxes();
  pad.addAxis(MotionEvent.AXIS_Z, -1f, 1f, 0f);
  pad.addAxis(MotionEvent.AXIS_RZ, -1f, 1f, 0f);
  pad.hatAxes();
  pad.addAxis(MotionEvent.AXIS_LTRIGGER, 0f, 1f, 0f);
  pad.addAxis(MotionEvent.AXIS_RTRIGGER, 0f, 1f, 0f);
  return pad;
 }

 /** Xbox-style pad: RX/RY aim, BRAKE/GAS triggers, no amplitude control. */
 public static VirtualGamepad xbox(int id, String descriptor) {
  VirtualGamepad pad = new VirtualGamepad(id, "Xbox Pad", XBOX_VENDOR, XBOX_PRODUCT, descriptor, false);
  pad.stickAxes();
  pad.addAxis(MotionEvent.AXIS_RX, -1f, 1f, 0f);
  pad.addAxis(MotionEvent.AXIS_RY, -1f, 1f, 0f);
  pad.hatAxes();
  pad.addAxis(MotionEvent.AXIS_BRAKE, 0f, 1f, 0f);
  pad.addAxis(MotionEvent.AXIS_GAS, 0f, 1f, 0f);
  pad.vibrator = new Vibrator(true, false);
  return pad;
 }

 /** Pad with no vibrator at all. */
 public static VirtualGamepad noRumble(int id, String descriptor) {
  VirtualGamepad pad = dualSense(id, descriptor);
  pad.vibrator = new Vibrator(false, false);
  return pad;
 }

 /** Virtual (software) device: production must ignore it. */
 public static VirtualGamepad virtual(int id, String descriptor) {
  VirtualGamepad pad = new VirtualGamepad(id, "Virtual Pad", DUALSENSE_VENDOR, DUALSENSE_PRODUCT, descriptor, true);
  pad.stickAxes();
  pad.addAxis(MotionEvent.AXIS_Z, -1f, 1f, 0f);
  pad.addAxis(MotionEvent.AXIS_RZ, -1f, 1f, 0f);
  pad.hatAxes();
  pad.addAxis(MotionEvent.AXIS_LTRIGGER, 0f, 1f, 0f);
  pad.addAxis(MotionEvent.AXIS_RTRIGGER, 0f, 1f, 0f);
  return pad;
 }

 private void stickAxes() {
  addAxis(MotionEvent.AXIS_X, -1f, 1f, 0f);
  addAxis(MotionEvent.AXIS_Y, -1f, 1f, 0f);
 }
 private void hatAxes() {
  addAxis(MotionEvent.AXIS_HAT_X, -1f, 1f, 0f);
  addAxis(MotionEvent.AXIS_HAT_Y, -1f, 1f, 0f);
 }

 public VirtualGamepad addAxis(int axis, float min, float max, float flat) {
  axes.add(new AxisConfig(axis, min, max, flat));
  return this;
 }
 /** Change the flat (dead-band) of a declared axis before attach. */
 public VirtualGamepad setFlat(int axis, float flat) {
  for (AxisConfig a : axes) if (a.axis == axis) a.flat = flat;
  return this;
 }
 /** Swap the vibrator (a capability change takes effect on change()). */
 public VirtualGamepad setVibrator(Vibrator v) { vibrator = v; return this; }

 public int deviceId() { return id; }
 public String identity() { return vendorId + ":" + productId + ":" + descriptor; }
 public Vibrator vibrator() { return vibrator; }
 /** The currently attached InputDevice, or null when detached. */
 public InputDevice inputDevice() { return built; }

 private InputDevice build() {
  ArrayList<InputDevice.MotionRange> ranges = new ArrayList<>();
  for (AxisConfig a : axes) {
   ranges.add(new InputDevice.MotionRange(a.axis, InputDevice.SOURCE_JOYSTICK, a.min, a.max, a.flat));
  }
  VibratorManager manager = new VibratorManager(new int[]{0}, new Vibrator[]{vibrator});
  return new InputDevice(id, name, vendorId, productId, descriptor,
    InputDevice.SOURCE_GAMEPAD | InputDevice.SOURCE_JOYSTICK,
    ranges, manager, vibrator, virtual);
 }

 /** Attach: register the device, then fire Added like the framework. */
 public void attach(Controllers controllers) {
  built = build();
  InputDevice.testAttach(built);
  controllers.onInputDeviceAdded(id);
 }
 /** Detach: unregister the device, then fire Removed like the framework. */
 public void detach(Controllers controllers) {
  InputDevice.testDetach(id);
  built = null;
  controllers.onInputDeviceRemoved(id);
 }
 /** Capability change: rebuild the device in place, fire Changed. */
 public void change(Controllers controllers) {
  built = build();
  InputDevice.testAttach(built);
  controllers.onInputDeviceChanged(id);
 }
 /** Attach to the registry WITHOUT firing Added: the A-E2 shape, where
  * a Confirm beats the listener refresh. */
 public void attachSilent() {
  built = build();
  InputDevice.testAttach(built);
 }

 /** Press a key (ACTION_DOWN, first press). Returns key()'s verdict. */
 public boolean press(Controllers controllers, int keyCode) {
  return controllers.key(new KeyEvent(id, KeyEvent.ACTION_DOWN, keyCode, 0, 0));
 }
 /** Release a key (ACTION_UP). Returns key()'s verdict. */
 public boolean release(Controllers controllers, int keyCode) {
  return controllers.key(new KeyEvent(id, KeyEvent.ACTION_UP, keyCode, 0, 0));
 }
 /** Press Confirm (the default binding) and release it. */
 public void confirm(Controllers controllers) {
  press(controllers, KeyEvent.KEYCODE_BUTTON_A);
  release(controllers, KeyEvent.KEYCODE_BUTTON_A);
 }
 /** Send one motion event with the given axis values. */
 public boolean motion(Controllers controllers, Map<Integer, Float> axisValues) {
  return controllers.motion(new MotionEvent(id, InputDevice.SOURCE_JOYSTICK, axisValues));
 }

 /** Fresh Controllers against a fresh stub Context. The changed
  * callback counts invocations into counts[0]. */
 public static Controllers freshControllers(FakeContext context, int[] counts) {
  return new Controllers(context, () -> counts[0]++);
 }
 public static FakeContext freshContext() { return new FakeContext(); }

 /** Reset all stub-global state between sections. */
 public static void resetStubs() {
  InputDevice.testReset();
  Log.testClear();
  SystemClock.testSetUptime(0);
  Build.VERSION.SDK_INT = 34;
 }

 /** Small map builder for axis values: axisOf(AXIS_X, 0.6f, AXIS_Y, -1f). */
 public static Map<Integer, Float> axisOf(Object... pairs) {
  Map<Integer, Float> m = new HashMap<>();
  for (int i = 0; i + 1 < pairs.length; i += 2) {
   m.put((Integer) pairs[i], (Float) pairs[i + 1]);
  }
  return m;
 }
}

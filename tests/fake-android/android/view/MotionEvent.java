package android.view;

import java.util.*;

/** Fake Android MotionEvent for the Stage H-virtual harness. Axis ids
 * are the REAL Android constants (stable since API 12), matching the
 * mirror constants in NormalizedGamepad. getAxisValue returns 0.0f for
 * an unreported axis, as the real implementation does. The test
 * constructor stands in for framework event delivery. Never shipped;
 * see android/content/Context.java. */
public class MotionEvent {
 public static final int AXIS_X = 0;
 public static final int AXIS_Y = 1;
 public static final int AXIS_Z = 11;
 public static final int AXIS_RX = 12;
 public static final int AXIS_RY = 13;
 public static final int AXIS_RZ = 14;
 public static final int AXIS_HAT_X = 15;
 public static final int AXIS_HAT_Y = 16;
 public static final int AXIS_LTRIGGER = 17;
 public static final int AXIS_RTRIGGER = 18;
 public static final int AXIS_GAS = 22;
 public static final int AXIS_BRAKE = 23;

 private final int deviceId;
 private final int source;
 private final Map<Integer, Float> axisValues;

 /** Stub-only constructor: build the event the harness wants delivered. */
 public MotionEvent(int deviceId, int source, Map<Integer, Float> axisValues) {
  this.deviceId = deviceId;
  this.source = source;
  this.axisValues = axisValues == null ? Collections.emptyMap() : new HashMap<>(axisValues);
 }

 public int getDeviceId() { return deviceId; }
 public boolean isFromSource(int source) { return (this.source & source) == source; }
 public float getAxisValue(int axis) {
  Float v = axisValues.get(axis);
  return v == null ? 0f : v;
 }
}

package android.view;

import android.os.Vibrator;
import android.os.VibratorManager;
import java.util.*;

/** Fake Android InputDevice for the Stage H-virtual harness. The static
 * registry is harness-driven: testAttach/testDetach/testReset stand in
 * for the kernel enumeration the framework would report. Constant
 * values and bit tests are the REAL Android semantics (stable since
 * API 12): supportsSource uses (sources & source) == source, and
 * getMotionRange matches (range source & query source) == query
 * source. Never shipped; see android/content/Context.java. */
public class InputDevice {
 public static final int SOURCE_GAMEPAD = 0x401;
 public static final int SOURCE_JOYSTICK = 0x01000010;
 public static final int SOURCE_CLASS_JOYSTICK = 0x10;
 public static final int SOURCE_MOUSE = 0x2002;
 public static final int KEYBOARD_TYPE_NONE = 0;
 public static final int KEYBOARD_TYPE_ALPHABETIC = 2;

 /** One motion-axis descriptor. */
 public static final class MotionRange {
  private final int axis;
  private final int source;
  private final float min;
  private final float max;
  private final float flat;

  public MotionRange(int axis, int source, float min, float max, float flat) {
   this.axis = axis;
   this.source = source;
   this.min = min;
   this.max = max;
   this.flat = flat;
  }

  public int getAxis() { return axis; }
  public int getSource() { return source; }
  public float getMin() { return min; }
  public float getMax() { return max; }
  public float getFlat() { return flat; }
 }

 private static final Map<Integer, InputDevice> DEVICES = new TreeMap<>();

 private final int id;
 private final String name;
 private final int vendorId;
 private final int productId;
 private final String descriptor;
 private final int sources;
 private final List<MotionRange> ranges;
 private final VibratorManager vibratorManager;
 private final Vibrator vibrator;
 private final boolean virtual;

 /** Stub-only: when true, the vibrator lookups throw, standing in for a
  * transient Binder failure. Production must treat it as "lookup
  * failed", never cache it, and log once per identity. */
 public boolean testFailVibratorLookup = false;

 public InputDevice(int id, String name, int vendorId, int productId, String descriptor,
   int sources, List<MotionRange> ranges, VibratorManager vibratorManager,
   Vibrator vibrator, boolean virtual) {
  this.id = id;
  this.name = name;
  this.vendorId = vendorId;
  this.productId = productId;
  this.descriptor = descriptor;
  this.sources = sources;
  this.ranges = ranges == null ? Collections.emptyList() : new ArrayList<>(ranges);
  this.vibratorManager = vibratorManager;
  this.vibrator = vibrator;
  this.virtual = virtual;
 }

 public static int[] getDeviceIds() {
  int[] ids = new int[DEVICES.size()];
  int i = 0;
  for (Integer id : DEVICES.keySet()) ids[i++] = id;
  return ids;
 }
 public static InputDevice getDevice(int id) { return DEVICES.get(id); }

 /** Stub-only: attach a device to the enumeration. */
 public static void testAttach(InputDevice device) { DEVICES.put(device.getId(), device); }
 /** Stub-only: detach a device from the enumeration. */
 public static void testDetach(int id) { DEVICES.remove(id); }
 /** Stub-only: empty the enumeration. */
 public static void testReset() { DEVICES.clear(); }

 public int getId() { return id; }
 public String getName() { return name; }
 public int getVendorId() { return vendorId; }
 public int getProductId() { return productId; }
 public String getDescriptor() { return descriptor; }
 public int getSources() { return sources; }
 public List<MotionRange> getMotionRanges() { return Collections.unmodifiableList(ranges); }
 public boolean supportsSource(int source) { return (sources & source) == source; }
 public int getKeyboardType() { return KEYBOARD_TYPE_NONE; }
 public boolean[] hasKeys(int... keyCodes) {
  boolean[] out = new boolean[keyCodes.length];
  java.util.Arrays.fill(out, true);
  return out;
 }
 public boolean isVirtual() { return virtual; }

 public MotionRange getMotionRange(int axis, int source) {
  for (MotionRange range : ranges) {
   if (range.getAxis() == axis && (range.getSource() & source) == source) return range;
  }
  return null;
 }

 @SuppressWarnings("deprecation")
 public Vibrator getVibrator() {
  if (testFailVibratorLookup) throw new RuntimeException("stub vibrator lookup failure");
  return vibrator;
 }
 public VibratorManager getVibratorManager() {
  if (testFailVibratorLookup) throw new RuntimeException("stub vibrator lookup failure");
  return vibratorManager;
 }
}

package android.view;

/** Fake Android KeyEvent for the Stage H-virtual harness. Keycode and
 * action values are the REAL Android constants. The test constructor
 * stands in for framework event delivery. Never shipped; see
 * android/content/Context.java. */
public class KeyEvent {
 public static final int ACTION_DOWN = 0;
 public static final int ACTION_UP = 1;

 public static final int KEYCODE_DPAD_UP = 19;
 public static final int KEYCODE_DPAD_DOWN = 20;
 public static final int KEYCODE_DPAD_LEFT = 21;
 public static final int KEYCODE_DPAD_RIGHT = 22;
 public static final int KEYCODE_BUTTON_A = 96;
 public static final int KEYCODE_BUTTON_B = 97;
 public static final int KEYCODE_BUTTON_X = 99;
 public static final int KEYCODE_BUTTON_Y = 100;
 public static final int KEYCODE_BUTTON_L1 = 102;
 public static final int KEYCODE_BUTTON_R1 = 103;
 public static final int KEYCODE_BUTTON_L2 = 104;
 public static final int KEYCODE_BUTTON_R2 = 105;
 public static final int KEYCODE_BUTTON_THUMBR = 107;
 public static final int KEYCODE_BUTTON_START = 108;
 public static final int KEYCODE_BUTTON_1 = 188;

 private final int deviceId;
 private final int action;
 private final int keyCode;
 private final int repeatCount;
 private final int scanCode;

 /** Stub-only constructor: build the event the harness wants delivered. */
 public KeyEvent(int deviceId, int action, int keyCode, int repeatCount, int scanCode) {
  this.deviceId = deviceId;
  this.action = action;
  this.keyCode = keyCode;
  this.repeatCount = repeatCount;
  this.scanCode = scanCode;
 }

 public int getDeviceId() { return deviceId; }
 public int getAction() { return action; }
 public int getKeyCode() { return keyCode; }
 public int getRepeatCount() { return repeatCount; }
 public int getScanCode() { return scanCode; }

 public static String keyCodeToString(int keyCode) {
  switch (keyCode) {
   case KEYCODE_DPAD_UP: return "KEYCODE_DPAD_UP";
   case KEYCODE_DPAD_DOWN: return "KEYCODE_DPAD_DOWN";
   case KEYCODE_DPAD_LEFT: return "KEYCODE_DPAD_LEFT";
   case KEYCODE_DPAD_RIGHT: return "KEYCODE_DPAD_RIGHT";
   case KEYCODE_BUTTON_A: return "KEYCODE_BUTTON_A";
   case KEYCODE_BUTTON_B: return "KEYCODE_BUTTON_B";
   case KEYCODE_BUTTON_X: return "KEYCODE_BUTTON_X";
   case KEYCODE_BUTTON_Y: return "KEYCODE_BUTTON_Y";
   case KEYCODE_BUTTON_L1: return "KEYCODE_BUTTON_L1";
   case KEYCODE_BUTTON_R1: return "KEYCODE_BUTTON_R1";
   case KEYCODE_BUTTON_L2: return "KEYCODE_BUTTON_L2";
   case KEYCODE_BUTTON_R2: return "KEYCODE_BUTTON_R2";
   case KEYCODE_BUTTON_START: return "KEYCODE_BUTTON_START";
   case KEYCODE_BUTTON_1: return "KEYCODE_BUTTON_1";
   default: return "KEYCODE_UNKNOWN";
  }
 }
}

package android.os;

/** Fake Android Build for the Stage H-virtual harness. SDK_INT is a
 * mutable stub field (default 34, Android 14) so both vibrator paths
 * are exercised: VibratorManager at 31+, getVibrator below. Production
 * reads it the same way it reads the real constant. Never shipped. */
public final class Build {
 private Build() {}
 public static final class VERSION {
  private VERSION() {}
  public static int SDK_INT = 34;
 }
}

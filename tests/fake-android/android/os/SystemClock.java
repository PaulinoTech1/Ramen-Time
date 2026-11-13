package android.os;

/** Fake Android SystemClock for the Stage H-virtual harness. The clock
 * is harness-controlled (default 0) so the GroundSlam suppression
 * window in AndroidFeedback is deterministic. Production reads it the
 * same way it reads the real clock. Never shipped. */
public final class SystemClock {
 private static long testUptime = 0;

 private SystemClock() {}
 public static long uptimeMillis() { return testUptime; }

 /** Stub-only: set the clock the harness wants production to see. */
 public static void testSetUptime(long value) { testUptime = value; }
}

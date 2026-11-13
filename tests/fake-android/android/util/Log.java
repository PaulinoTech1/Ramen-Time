package android.util;

import java.util.*;

/** Fake Android Log for the Stage H-virtual harness. Records warnings
 * so the checks can pin the once-per-identity vibrator-lookup log
 * (vendor:product only, never the descriptor). Never shipped. */
public final class Log {
 private static final ArrayList<String> warnings = new ArrayList<>();

 private Log() {}
 public static int w(String tag, String msg) {
  warnings.add(tag + ": " + msg);
  return 0;
 }

 /** Stub-only: the recorded warnings, in order. */
 public static List<String> testWarnings() { return new ArrayList<>(warnings); }
 /** Stub-only: clear the recorded warnings. */
 public static void testClear() { warnings.clear(); }
}

package android.util;

/** Test-only android.util.Log stub for the JVM proof harness. The
 * android.jar stubs throw ("Stub!") when called, so the harness runs
 * with this no-op-printed implementation FIRST on the classpath. It
 * covers exactly the signatures RamenPartyServer uses. NEVER put this
 * on the APK classpath: it exists only under tools/ and is compiled
 * only by run-proof.cmd into .tools. */
public final class Log {
 private Log() {}

 public static int v(String tag, String msg) {
  return println(tag, "V", msg);
 }

 public static int d(String tag, String msg) {
  return println(tag, "D", msg);
 }

 public static int i(String tag, String msg) {
  return println(tag, "I", msg);
 }

 public static int w(String tag, String msg) {
  return println(tag, "W", msg);
 }

 public static int e(String tag, String msg) {
  return println(tag, "E", msg);
 }

 public static int e(String tag, String msg, Throwable tr) {
  println(tag, "E", msg);
  if (tr != null) tr.printStackTrace(System.out);
  return 0;
 }

 private static int println(String tag, String level, String msg) {
  System.out.println("[log " + level + "/" + tag + "] " + msg);
  return 0;
 }
}

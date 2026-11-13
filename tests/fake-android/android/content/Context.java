package android.content;

/** Fake Android Context for the Stage H-virtual harness. Framework-shaped
 * stub: only the two methods production code calls. Never shipped: the
 * Gradle build compiles app/src only, and the harness runner compiles
 * this stub into .tools/. The real android.jar remains the API
 * type-correctness gate (tests/run-controllers-compile.cmd). */
public abstract class Context {
 public abstract <T> T getSystemService(Class<T> serviceClass);
 public abstract SharedPreferences getSharedPreferences(String name, int mode);
}

package android.content;

import java.util.*;

/** Fake Android SharedPreferences for the Stage H-virtual harness.
 * In-memory store. Fidelity note: apply() commits synchronously. That
 * is behaviorally indistinguishable here: production never re-reads a
 * pref it just wrote (the binding flow mutates the in-memory
 * ProfileStore directly; loadSettings reads only at construction).
 * Never shipped; see Context.java. */
public final class SharedPreferences {
 private final Map<String, Object> values = new LinkedHashMap<>();

 public interface Editor {
  Editor putFloat(String key, float value);
  Editor putBoolean(String key, boolean value);
  Editor putString(String key, String value);
  Editor putInt(String key, int value);
  Editor putLong(String key, long value);
  Editor remove(String key);
  Editor clear();
  void apply();
  boolean commit();
 }

 public Map<String, ?> getAll() { return new LinkedHashMap<>(values); }
 public float getFloat(String key, float defValue) {
  Object v = values.get(key);
  return v instanceof Float ? (Float) v : defValue;
 }
 public boolean getBoolean(String key, boolean defValue) {
  Object v = values.get(key);
  return v instanceof Boolean ? (Boolean) v : defValue;
 }
 public String getString(String key, String defValue) {
  Object v = values.get(key);
  return v instanceof String ? (String) v : defValue;
 }
 public int getInt(String key, int defValue) {
  Object v = values.get(key);
  return v instanceof Integer ? (Integer) v : defValue;
 }
 public long getLong(String key, long defValue) {
  Object v = values.get(key);
  return v instanceof Long ? (Long) v : defValue;
 }
 public boolean contains(String key) { return values.containsKey(key); }
 public Editor edit() { return new EditorImpl(); }

 private final class EditorImpl implements Editor {
  private final Map<String, Object> pending = new LinkedHashMap<>();
  private final Set<String> removals = new HashSet<>();
  private boolean clearAll = false;

  public Editor putFloat(String key, float value) { pending.put(key, value); return this; }
  public Editor putBoolean(String key, boolean value) { pending.put(key, value); return this; }
  public Editor putString(String key, String value) { pending.put(key, value); return this; }
  public Editor putInt(String key, int value) { pending.put(key, value); return this; }
  public Editor putLong(String key, long value) { pending.put(key, value); return this; }
  public Editor remove(String key) { removals.add(key); pending.remove(key); return this; }
  public Editor clear() { clearAll = true; pending.clear(); removals.clear(); return this; }
  public void apply() { commit(); }
  public boolean commit() {
   if (clearAll) values.clear();
   for (String key : removals) values.remove(key);
   values.putAll(pending);
   pending.clear();
   removals.clear();
   clearAll = false;
   return true;
  }
 }
}

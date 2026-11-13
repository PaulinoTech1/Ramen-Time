package android.os;

/** Fake Android VibratorManager for the Stage H-virtual harness. Holds
 * the virtual device's vibrators by id. Never shipped. */
public final class VibratorManager {
 private final int[] ids;
 private final Vibrator[] vibrators;

 public VibratorManager(int[] ids, Vibrator[] vibrators) {
  if (ids == null || vibrators == null || ids.length != vibrators.length) {
   throw new IllegalArgumentException("vibrator ids and vibrators must be non-null and equal length");
  }
  this.ids = ids.clone();
  this.vibrators = vibrators.clone();
 }

 public int[] getVibratorIds() { return ids.clone(); }
 public Vibrator getVibrator(int id) {
  for (int i = 0; i < ids.length; i++) if (ids[i] == id) return vibrators[i];
  return null;
 }
}

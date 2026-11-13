package android.os;

import java.util.*;

/** Fake Android Vibrator for the Stage H-virtual harness. Records every
 * vibrate()/cancel() call per virtual device so the checks can prove
 * per-device delivery with no cross-talk. No motor exists here: a
 * recorded waveform is a REQUEST, never felt output. Never shipped. */
public final class Vibrator {
 private final boolean hasVibrator;
 private final boolean hasAmplitudeControl;
 private final ArrayList<VibrationEffect> recorded = new ArrayList<>();
 private int cancels = 0;

 public Vibrator(boolean hasVibrator, boolean hasAmplitudeControl) {
  this.hasVibrator = hasVibrator;
  this.hasAmplitudeControl = hasAmplitudeControl;
 }

 public boolean hasVibrator() { return hasVibrator; }
 public boolean hasAmplitudeControl() { return hasAmplitudeControl; }
 public void cancel() { cancels++; }
 public void vibrate(VibrationEffect effect) { recorded.add(effect); }

 /** Stub-only: the recorded vibrate requests, in order. */
 public List<VibrationEffect> testRecorded() { return new ArrayList<>(recorded); }
 /** Stub-only: the number of cancel() calls. */
 public int testCancels() { return cancels; }
 /** Stub-only: clear the recorded requests and cancel count. */
 public void testClear() { recorded.clear(); cancels = 0; }
}

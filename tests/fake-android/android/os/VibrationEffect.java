package android.os;

/** Fake Android VibrationEffect for the Stage H-virtual harness. Records
 * the waveform so the checks can pin what AndroidFeedback requested.
 * The test* getters are stub-only affordances: the real class exposes
 * no waveform content. Never shipped. */
public final class VibrationEffect {
 public static final int DEFAULT_AMPLITUDE = -1;

 private final long[] timings;
 private final int[] amplitudes;
 private final int repeat;

 private VibrationEffect(long[] timings, int[] amplitudes, int repeat) {
  this.timings = timings;
  this.amplitudes = amplitudes;
  this.repeat = repeat;
 }

 public static VibrationEffect createWaveform(long[] timings, int[] amplitudes, int repeat) {
  if (timings == null || amplitudes == null || timings.length != amplitudes.length) {
   throw new IllegalArgumentException("waveform timings/amplitudes must be non-null and equal length");
  }
  return new VibrationEffect(timings.clone(), amplitudes.clone(), repeat);
 }

 /** Stub-only: the recorded timings. */
 public long[] testTimings() { return timings.clone(); }
 /** Stub-only: the recorded amplitudes. */
 public int[] testAmplitudes() { return amplitudes.clone(); }
 /** Stub-only: the recorded repeat index. */
 public int testRepeat() { return repeat; }
}

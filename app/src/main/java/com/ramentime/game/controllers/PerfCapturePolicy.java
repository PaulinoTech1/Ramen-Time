package com.ramentime.game.controllers;

/** Perf capture policy (finish plan T2, HW-1 report 2026-12-17).
 *
 * GameActivity logs a RamenPerf window (callbackHz, callback and JNI
 * percentiles, alloc bytes, GC count, bossState) every 600 timed
 * frames. The timing gate was "focused and not paused", and the
 * graphics probe always runs paused: it pumps frames with no
 * simulation steps. So `capture.sh probe` logged no windows and the
 * HW-1 fight soak could not judge DEC-6. The probe now times its
 * frames like a live session. Only the log changes: probe windows
 * never reach the opt-in telemetry store (fixture data, not play),
 * the profile HUD text stays off, and the scene is untouched. Pure
 * and Android-free so the PC checks can pin it. */
public final class PerfCapturePolicy {
 private PerfCapturePolicy() {}

 /** True when this frame is timed into the current RamenPerf
  * window. Losing focus or a real pause resets the window; the
  * probe's fixed pause does not, because the probe keeps drawing.
  * Also the gate that restarts the frame clock when drawing resumes,
  * so a refocused probe never times its unfocused gap as one frame. */
 public static boolean logWindows(boolean focused,boolean paused,boolean gfxProbe) { return focused && (!paused || gfxProbe); }

 /** True when a finished window may go to the telemetry store. */
 public static boolean storeTelemetry(boolean gfxProbe) { return !gfxProbe; }
}

package com.ramentime.game.controllers;
/** PC checks for the perf capture policy (finish plan T2). Pins: live
 * play times frames only while focused and unpaused, the graphics
 * probe times its paused frames so `capture.sh probe` logs RamenPerf,
 * a lost focus always resets, and probe windows never reach the
 * telemetry store. */
public final class PerfCaptureChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Live play: unchanged gate, focused and unpaused.
  check(PerfCapturePolicy.logWindows(true,false,false),"live unpaused frames are timed");
  check(!PerfCapturePolicy.logWindows(true,true,false),"a real pause resets the window");
  check(!PerfCapturePolicy.logWindows(false,false,false),"lost focus resets the window");
  check(!PerfCapturePolicy.logWindows(false,true,false),"lost focus while paused resets the window");
  // Graphics probe: always paused, still drawing, so still timed (T2).
  check(PerfCapturePolicy.logWindows(true,true,true),"probe frames are timed though the probe runs paused");
  check(PerfCapturePolicy.logWindows(true,false,true),"an unpaused probe is timed");
  check(!PerfCapturePolicy.logWindows(false,true,true),"a probe without focus resets the window");
  check(!PerfCapturePolicy.logWindows(false,false,true),"an unpaused probe without focus resets the window");
  // Telemetry: probe windows are fixture data, never stored.
  check(PerfCapturePolicy.storeTelemetry(false),"live windows may reach opt-in telemetry");
  check(!PerfCapturePolicy.storeTelemetry(true),"probe windows never reach telemetry");
  System.out.println("PerfCaptureChecks: "+checks+" checks passed");
 }
}

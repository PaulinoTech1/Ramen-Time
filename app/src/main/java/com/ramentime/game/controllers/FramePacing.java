package com.ramentime.game.controllers;
/** ADPF frame-pacing policy for the GL thread (pacing/GPU batch).
 * Why: probe scene 8 on the Pixel missed 68.5% of presented intervals
 * (p99 50 ms) with the GL thread on mid cores at 680-900 MHz, and fell
 * to 9.6% (p99 33 ms) when extra CPU load raised the clocks; G-071
 * cleared the GPU (14.7% busy, ~2.4 ms/frame), so the miss is CPU
 * clocking/placement, not GPU work. The fix is two sanctioned levers:
 * raise the GL thread to display priority, and give the system a
 * PerformanceHintManager deadline signal (target = frame period,
 * actual = measured frame() span, every frame). The TPU report's own
 * recommendation is to "place, or hint, latency-sensitive threads onto
 * fast, clocked-up cores, rather than to keep the TPU busy" -- so no
 * busy keep-alive thread is added; it would burn battery and fight the
 * thermal fallback.
 * Android-free: the activity supplies a Backend that owns the
 * android.os.PerformanceHintManager calls and the thread-priority call,
 * so this class compiles under plain javac (run-java-checks.cmd) and is
 * host-testable with a fake backend. Every backend call is guarded: a
 * throw disables pacing and the game continues exactly as before.
 * Threading: attach/report run on the GL thread (attach from
 * onSurfaceCreated, report from onDrawFrame); detach runs on the UI thread
 * from onDestroy, after the GL thread has stopped reporting, so no report
 * can race it in practice -- and a racing report is still bounded by the
 * fail-closed catch below. The fps argument is read
 * from RenderBudget, whose level is a plain int already read
 * cross-thread by renderTick; no new synchronization is introduced.
 * Known approximation: the reported actual duration is the frame()
 * wall span, which may include driver wait inside eglSwapBuffers. That
 * biases the report upward, i.e. toward more boost, which is the safe
 * direction for a missed-frame problem; the thermal fallback still caps
 * fps/height if the device heats. */
final class FramePacing {
 /** Android boundary. All methods run on the GL thread. The policy
  * closes any existing session before createSession; the backend only
  * creates. A backend method may no-op (e.g. no PerformanceHintManager
  * below API 31) but must never throw out of closeSession. */
 interface Backend {
  /** Raise the calling (GL) thread to display priority. */
  void setThreadPriority();
  /** Create the hint session for the given thread id and target. */
  void createSession(int threadId,long targetNanos);
  /** Move the session target; only called when the target changes. */
  void updateTarget(long targetNanos);
  /** Report one frame's actual CPU work duration, in nanoseconds. */
  void report(long actualNanos);
  /** Close the session, if any. */
  void closeSession();
 }
 /** Frame period for a target frame rate, in nanoseconds. */
 static long targetNanos(int fps) { return fps<=0?1_000_000_000L/60:1_000_000_000L/fps; }
 private final Backend backend;
 private boolean attached;
 private int sessionTid=-1;
 private long targetNanos=-1;
 FramePacing(Backend backend) { this.backend=backend; }
 /** GL-thread (re)start: raise priority, (re)create the session for
  * this thread id at the current fps target. */
 void attach(int threadId,int fps) {
  boolean wasAttached=attached;
  try {
   backend.setThreadPriority();
   if(attached) backend.closeSession();
   backend.createSession(threadId,targetNanos(fps));
   sessionTid=threadId; targetNanos=targetNanos(fps); attached=true;
  } catch(RuntimeException failure) {
   // A failed re-attach must not orphan the old session: close it so a
   // half-attached state never keeps reporting to a dead thread id.
   if(wasAttached) { try { backend.closeSession(); } catch(RuntimeException ignored) {} }
   attached=false; sessionTid=-1; targetNanos=-1;
  }
 }
 /** One frame of CPU work finished on the GL thread. The target moves
  * only when the fps cap moves (e.g. the thermal 60 -> 30 step). */
 void report(long actualNanos,int fps) {
  if(!attached) return;
  try {
   long want=targetNanos(fps);
   if(want!=targetNanos) { backend.updateTarget(want); targetNanos=want; }
   backend.report(actualNanos);
  } catch(RuntimeException failure) {
   try { backend.closeSession(); } catch(RuntimeException ignored) {}
   attached=false; sessionTid=-1; targetNanos=-1;
  }
 }
 /** Activity teardown (best effort; process death reclaims the session
  * anyway). Deliberately not called on pause: onSurfaceCreated is not
  * guaranteed on resume, and a session that stops reporting simply
  * stops boosting. */
 void detach() {
  if(!attached) return;
  attached=false; sessionTid=-1; targetNanos=-1;
  try { backend.closeSession(); } catch(RuntimeException ignored) {}
 }
}

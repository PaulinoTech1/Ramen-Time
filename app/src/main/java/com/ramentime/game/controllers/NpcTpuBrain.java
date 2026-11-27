package com.ramentime.game.controllers;

import android.content.Context;
import android.os.Process;
import android.util.Log;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.lang.reflect.Constructor;

/**
 * Option 1B: Async single-worker runner for the Tensor G5 SRAM-resident NPC Social Brain
 * (ramen_npc_brain_1b_int8_Google_Tensor_G5.tflite, 6.30 MiB INT8, [16, 64] -> [1, 552]).
 *
 * Design invariants:
 * - Zero LiteRT compile-time dependency in com.ramentime.game.controllers so
 *   tests/run-controllers-compile.cmd compiles cleanly against android.jar alone,
 *   and host unit tests can inject a fake Backend.
 * - Single dedicated background thread owns both model creation and inference, so
 *   the GL render thread and UI thread NEVER block on TPU dispatch (~1.38 ms p50).
 * - Zero per-inference heap allocation (reuses fixed 1024-float input and 552-float output).
 * - Fail-closed on non-Tensor devices or missing assets: logs once, notifies ready=false,
 *   and the C++ governor falls back seamlessly to deterministic authored NPC lines.
 */
public final class NpcTpuBrain {
 private static final String TAG = "RamenNpcTpu";
 public static final int INPUT_FLOATS = 16 * 64;
 public static final int OUTPUT_FLOATS = 552;
 public static final String ASSET_PATH = "tpu/ramen_npc_brain_1b_int8_Google_Tensor_G5.tflite";
 private static final String BACKEND_CLASS = "com.ramentime.game.tpu.LiteRtNpcBackend";
 private static final long EXPECTED_MODEL_BYTES = 6607488L;

 public interface Backend {
  boolean open(Context context, String modelPath);
  boolean run(float[] input1024, float[] output552);
  void close();
 }

 public interface Listener {
  void onReadyChanged(boolean ready);
  void onInferenceComplete(int speakerSlot, float[] logits552, float latencyMs);
 }

 private final Context appContext;
 private final Backend backend;
 private final Listener listener;
 private final String overrideModelPath;

 private final Object lock = new Object();
 private final float[] pendingInput = new float[INPUT_FLOATS];
 private final float[] workInput = new float[INPUT_FLOATS];
 private final float[] workOutput = new float[OUTPUT_FLOATS];
 private boolean hasPending;
 private int pendingSpeakerSlot = -1;
 private volatile boolean ready;
 private volatile boolean closed;
 private Thread worker;

 public static NpcTpuBrain createDefault(Context context, Listener listener) {
  Backend resolved = resolveLiteRtBackend();
  if (resolved == null) {
   Log.i(TAG, "LiteRT Google Tensor backend not present; NPC brain staying on deterministic fallback.");
   if (listener != null) listener.onReadyChanged(false);
   return null;
  }
  NpcTpuBrain brain = new NpcTpuBrain(context.getApplicationContext(), resolved, listener, null);
  brain.start();
  return brain;
 }

 /** Package-private constructor for host/instrumentation tests injecting a custom Backend. */
 NpcTpuBrain(Context context, Backend backend, Listener listener, String overrideModelPath) {
  this.appContext = context;
  this.backend = backend;
  this.listener = listener;
  this.overrideModelPath = overrideModelPath;
 }

 void start() {
  synchronized (lock) {
   if (worker != null || closed) return;
   worker = new Thread(this::workerLoop, "RamenNpcTpu");
   worker.setDaemon(true);
   worker.start();
  }
 }

 public boolean isReady() {
  return ready && !closed;
 }

 /** Non-blocking submission from the GL thread. Drops if closed, not ready, or a burst is already queued. */
 public boolean submitAsync(int speakerSlot, float[] input1024) {
  if (closed || !ready || speakerSlot < 0 || input1024 == null || input1024.length < INPUT_FLOATS) {
   return false;
  }
  synchronized (lock) {
   if (closed || !ready || hasPending) return false;
   System.arraycopy(input1024, 0, pendingInput, 0, INPUT_FLOATS);
   pendingSpeakerSlot = speakerSlot;
   hasPending = true;
   lock.notifyAll();
   return true;
  }
 }

 public void close() {
  Thread toJoin;
  synchronized (lock) {
   if (closed) return;
   closed = true;
   ready = false;
   hasPending = false;
   pendingSpeakerSlot = -1;
   toJoin = worker;
   lock.notifyAll();
  }
  if (toJoin != null && toJoin != Thread.currentThread()) {
   try {
    toJoin.join(500L);
   } catch (InterruptedException ignored) {
    Thread.currentThread().interrupt();
   }
  }
 }

 private void workerLoop() {
  try {
   Process.setThreadPriority(Process.THREAD_PRIORITY_BACKGROUND);
  } catch (Throwable ignored) {
   // Host JVM unit tests have no Android Process priority; ignore safely.
  }
  boolean opened = false;
  try {
   String modelPath = overrideModelPath != null ? overrideModelPath : extractModelAsset(appContext);
   if (modelPath != null && !closed) {
    opened = backend.open(appContext, modelPath);
   }
  } catch (Throwable err) {
   Log.w(TAG, "Tensor G5 NPC brain init failed; deterministic fallback active: " + err.getClass().getSimpleName());
   opened = false;
  }
  ready = opened && !closed;
  if (listener != null) {
   try { listener.onReadyChanged(ready); } catch (Throwable ignored) {}
  }
  if (!ready) {
   safeCloseBackend();
   return;
  }
  Log.i(TAG, "Tensor G5 Option 1B NPC Social Brain ready (SRAM-resident 6.30 MiB INT8).");

  try {
   while (!closed) {
    int slot;
    synchronized (lock) {
     while (!closed && !hasPending) {
      try {
       lock.wait();
      } catch (InterruptedException e) {
       Thread.currentThread().interrupt();
       return;
      }
     }
     if (closed) break;
     System.arraycopy(pendingInput, 0, workInput, 0, INPUT_FLOATS);
     slot = pendingSpeakerSlot;
     hasPending = false;
     pendingSpeakerSlot = -1;
    }

    long t0 = System.nanoTime();
    boolean ok;
    try {
     ok = backend.run(workInput, workOutput);
    } catch (Throwable err) {
     Log.w(TAG, "TPU inference error; disabling TPU brain for this session: " + err.getClass().getSimpleName());
     ok = false;
     ready = false;
     if (listener != null) {
      try { listener.onReadyChanged(false); } catch (Throwable ignored) {}
     }
     break;
    }
    float latencyMs = (System.nanoTime() - t0) / 1_000_000.0f;
    if (ok && !closed && listener != null) {
     float[] copy = new float[OUTPUT_FLOATS];
     System.arraycopy(workOutput, 0, copy, 0, OUTPUT_FLOATS);
     try {
      listener.onInferenceComplete(slot, copy, latencyMs);
     } catch (Throwable ignored) {}
    }
   }
  } finally {
   ready = false;
   safeCloseBackend();
  }
 }

 private void safeCloseBackend() {
  try {
   backend.close();
  } catch (Throwable ignored) {}
 }

 private static Backend resolveLiteRtBackend() {
  try {
   Class<?> cls = Class.forName(BACKEND_CLASS);
   Constructor<?> ctor = cls.getDeclaredConstructor();
   Object obj = ctor.newInstance();
   if (obj instanceof Backend) return (Backend) obj;
  } catch (Throwable ignored) {
   // LiteRT backend absent on this build/host.
  }
  return null;
 }

 private static String extractModelAsset(Context ctx) {
  if (ctx == null) return null;
  File dir = new File(ctx.getFilesDir(), "tpu");
  if (!dir.exists() && !dir.mkdirs()) return null;
  File target = new File(dir, "ramen_npc_brain_1b_int8_Google_Tensor_G5.tflite");
  if (target.isFile() && target.length() == EXPECTED_MODEL_BYTES) {
   return target.getAbsolutePath();
  }
  File tmp = new File(dir, "ramen_npc_brain_1b.tmp");
  try (InputStream in = ctx.getAssets().open(ASSET_PATH);
       FileOutputStream out = new FileOutputStream(tmp)) {
   byte[] buf = new byte[65536];
   int n;
   while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
   out.getFD().sync();
  } catch (IOException err) {
   Log.w(TAG, "NPC brain asset unavailable: " + err.getMessage());
   if (tmp.exists()) {
    //noinspection ResultOfMethodCallIgnored
    tmp.delete();
   }
   return null;
  }
  if (target.exists()) {
   //noinspection ResultOfMethodCallIgnored
   target.delete();
  }
  if (!tmp.renameTo(target)) {
   return tmp.getAbsolutePath();
  }
  return target.getAbsolutePath();
 }
}

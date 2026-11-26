package com.ramentime.game.tpu;

import android.content.Context;
import android.util.Log;
import com.google.ai.edge.litert.Accelerator;
import com.google.ai.edge.litert.BuiltinNpuAcceleratorProvider;
import com.google.ai.edge.litert.CompiledModel;
import com.google.ai.edge.litert.Environment;
import com.google.ai.edge.litert.NpuCompatibilityChecker;
import com.google.ai.edge.litert.TensorBuffer;
import com.ramentime.game.controllers.NpcTpuBrain;
import java.util.Collections;
import java.util.Map;

/**
 * Strongly-typed LiteRT 2.3.2 Google Tensor G5 (buenos_b0) NPU backend for Option 1B.
 *
 * Lives in com.ramentime.game.tpu (outside com.ramentime.game.controllers) so the
 * android.jar-only controllers compile gate has zero LiteRT dependency while the
 * Android APK links com.google.ai.edge.litert:litert:2.3.2 and
 * litert-npu-runtime-google-tensor:2.3.2 directly.
 */
public final class LiteRtNpcBackend implements NpcTpuBrain.Backend {
 private static final String TAG = "RamenNpcTpu";
 private static final String SIGNATURE = "serving_default";
 private static final String INPUT_NAME = "x";
 private static final String OUTPUT_NAME = "logits";

 private Environment env;
 private CompiledModel model;
 private TensorBuffer inputBuffer;
 private TensorBuffer outputBuffer;
 private Map<String, TensorBuffer> inputMap;
 private Map<String, TensorBuffer> outputMap;

 public LiteRtNpcBackend() {}

 @Override
 public boolean open(Context context, String modelPath) {
  close();
  try {
   BuiltinNpuAcceleratorProvider provider = new BuiltinNpuAcceleratorProvider(
       context, NpuCompatibilityChecker.Companion.getGoogleTensor());
   env = Environment.create(context, provider);
   if (!env.getAvailableAccelerators().contains(Accelerator.NPU)) {
    Log.i(TAG, "Google Tensor NPU not available on this device; falling back cleanly.");
    close();
    return false;
   }
   CompiledModel.Options options = new CompiledModel.Options(Accelerator.NPU, Accelerator.NONE);
   model = CompiledModel.create(modelPath, options, env);
   inputBuffer = model.createInputBuffer(INPUT_NAME, SIGNATURE);
   outputBuffer = model.createOutputBuffer(OUTPUT_NAME, SIGNATURE);
   inputMap = Collections.singletonMap(INPUT_NAME, inputBuffer);
   outputMap = Collections.singletonMap(OUTPUT_NAME, outputBuffer);
   return true;
  } catch (Throwable err) {
   Log.w(TAG, "Failed to open LiteRT Tensor NPU session: " + err.getClass().getSimpleName() + ": " + err.getMessage());
   close();
   return false;
  }
 }

 @Override
 public boolean run(float[] input1024, float[] output552) {
  if (model == null || inputBuffer == null || outputBuffer == null) return false;
  try {
   inputBuffer.writeFloat(input1024);
   model.run(inputMap, outputMap, SIGNATURE);
   float[] out = outputBuffer.readFloat();
   if (out == null || out.length < NpcTpuBrain.OUTPUT_FLOATS) return false;
   System.arraycopy(out, 0, output552, 0, NpcTpuBrain.OUTPUT_FLOATS);
   return true;
  } catch (Throwable err) {
   Log.w(TAG, "LiteRT NPU run failed: " + err.getClass().getSimpleName());
   return false;
  }
 }

 @Override
 public void close() {
  if (inputBuffer != null) { try { inputBuffer.close(); } catch (Throwable ignored) {} inputBuffer = null; }
  if (outputBuffer != null) { try { outputBuffer.close(); } catch (Throwable ignored) {} outputBuffer = null; }
  inputMap = null;
  outputMap = null;
  if (model != null) { try { model.close(); } catch (Throwable ignored) {} model = null; }
  if (env != null) { try { env.close(); } catch (Throwable ignored) {} env = null; }
 }
}

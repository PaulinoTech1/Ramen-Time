package com.ramentime.game.controllers;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import android.content.Context;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import org.junit.Test;

public final class NpcTpuBrainTest {
 @Test
 public void asyncWorkerRunsInferenceAndClosesCleanly() throws Exception {
  CountDownLatch readyLatch = new CountDownLatch(1);
  CountDownLatch resultLatch = new CountDownLatch(1);
  AtomicBoolean closedCalled = new AtomicBoolean(false);
  AtomicInteger gotSlot = new AtomicInteger(-1);
  float[] captured = new float[NpcTpuBrain.OUTPUT_FLOATS];

  NpcTpuBrain.Backend fake = new NpcTpuBrain.Backend() {
   @Override public boolean open(Context context, String modelPath) { return true; }
   @Override public boolean run(float[] input1024, float[] output552) {
    output552[0] = input1024[0] + 42.0f;
    output552[523] = 1.05f;
    return true;
   }
   @Override public void close() { closedCalled.set(true); }
  };

  NpcTpuBrain brain = new NpcTpuBrain(null, fake, new NpcTpuBrain.Listener() {
   @Override public void onReadyChanged(boolean ready) { if (ready) readyLatch.countDown(); }
   @Override public void onInferenceComplete(int speakerSlot, float[] logits552, float latencyMs) {
    gotSlot.set(speakerSlot);
    System.arraycopy(logits552, 0, captured, 0, NpcTpuBrain.OUTPUT_FLOATS);
    resultLatch.countDown();
   }
  }, "/fake/model.tflite");

  brain.start();
  assertTrue(readyLatch.await(2, TimeUnit.SECONDS));
  assertTrue(brain.isReady());

  float[] in = new float[NpcTpuBrain.INPUT_FLOATS];
  in[0] = 3.0f;
  assertTrue(brain.submitAsync(7, in));
  assertTrue(resultLatch.await(2, TimeUnit.SECONDS));
  assertEquals(7, gotSlot.get());
  assertEquals(45.0f, captured[0], 1e-4f);
  assertEquals(1.05f, captured[523], 1e-4f);

  brain.close();
  assertFalse(brain.isReady());
  assertTrue(closedCalled.get());
 }

 @Test
 public void failClosedWhenBackendOpenFails() throws Exception {
  CountDownLatch readyLatch = new CountDownLatch(1);
  AtomicBoolean readyVal = new AtomicBoolean(true);
  NpcTpuBrain.Backend broken = new NpcTpuBrain.Backend() {
   @Override public boolean open(Context context, String modelPath) { return false; }
   @Override public boolean run(float[] input1024, float[] output552) { return false; }
   @Override public void close() {}
  };
  NpcTpuBrain brain = new NpcTpuBrain(null, broken, new NpcTpuBrain.Listener() {
   @Override public void onReadyChanged(boolean ready) { readyVal.set(ready); readyLatch.countDown(); }
   @Override public void onInferenceComplete(int speakerSlot, float[] logits552, float latencyMs) {}
  }, "/fake/model.tflite");
  brain.start();
  assertTrue(readyLatch.await(2, TimeUnit.SECONDS));
  assertFalse(readyVal.get());
  assertFalse(brain.isReady());
  assertFalse(brain.submitAsync(0, new float[NpcTpuBrain.INPUT_FLOATS]));
  brain.close();
 }
}

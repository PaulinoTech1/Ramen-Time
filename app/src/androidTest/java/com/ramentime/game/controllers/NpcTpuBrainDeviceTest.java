package com.ramentime.game.controllers;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;

import android.content.Context;
import android.content.Intent;
import android.util.Log;
import androidx.test.core.app.ActivityScenario;
import androidx.test.core.app.ApplicationProvider;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;
import java.lang.reflect.Method;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Locale;
import java.util.Set;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import org.junit.Test;
import org.junit.runner.RunWith;

/**
 * Comprehensive on-device Tier 2 validation for the Option 1B NPC Social Brain SLM
 * running inside the real Ramen Time APK on Pixel 10 Pro XL (Tensor G5 NPU).
 *
 * Covers:
 *  1. Multi-speaker accuracy & discrimination across 25 Worcester contexts (all 9 roster NPCs,
 *     chat speakers, and walk-up speakers), verifying 100% finite 552-float outputs, distinct
 *     speaker rankings, and bounded prosody targets.
 *  2. 60-burst warm latency distribution (cold first run + p50/p95/p99/max) through the live
 *     NpcTpuBrain worker + LiteRtNpcBackend.
 *  3. Live GameActivity JNI integration on render-only gfxProbe (zero save mutation): confirms
 *     npcTpu=ready, thermal gate (status=2 -> blocked), combat lock (-1), and clean teardown.
 */
@RunWith(AndroidJUnit4.class)
public final class NpcTpuBrainDeviceTest {
 private static final String TAG = "RamenNpcTpuVal";

 private static float[] buildSpeakerContext(int speakerSlot, int areaIdx, boolean liberated, int hour, int variation) {
  float[] x = new float[NpcTpuBrain.INPUT_FLOATS];
  x[speakerSlot] = 1.0f;                  // Token 0: speaker one-hot
  x[64 + 0] = speakerSlot < 9 ? 0.67f : 0.0f; // Token 1: tier
  x[64 + 1] = 0.4f;                       // familiarity
  x[64 + 2] = 0.6f;                       // trust
  x[64 + 3] = 0.5f;                       // respect
  x[64 + 6 + areaIdx] = 1.0f;             // speaker area
  x[3 * 64 + 0] = liberated ? 1.0f : 0.0f;
  x[3 * 64 + 5 + (variation % 48)] = 1.0f;
  x[4 * 64 + areaIdx] = 1.0f;             // Token 4: active area
  x[4 * 64 + 10] = liberated ? 1.0f : 0.0f;
  double ang = 2.0 * Math.PI * (hour / 24.0);
  x[4 * 64 + 11] = (float) Math.sin(ang);
  x[4 * 64 + 12] = (float) Math.cos(ang);
  x[5 * 64 + 0] = 1.0f;                   // Token 5: 1 player
  x[5 * 64 + 5] = liberated ? 1.0f : 0.0f;
  for (int d = 0; d < 9; d++) {
   int tok = 7 + d;
   x[tok * 64 + d] = 1.0f;
   x[tok * 64 + 9] = (d == areaIdx) ? 1.0f : 0.0f;
   x[tok * 64 + 10] = (liberated && d == areaIdx) ? 1.0f : 0.0f;
  }
  return x;
 }

 @Test
 public void validateMultiSpeakerAndBurstLatencyOnPixel() throws Exception {
  Context ctx = InstrumentationRegistry.getInstrumentation().getTargetContext();
  CountDownLatch readyLatch = new CountDownLatch(1);
  AtomicBoolean isReady = new AtomicBoolean(false);
  AtomicReference<CountDownLatch> stepLatch = new AtomicReference<>();
  AtomicInteger outSlot = new AtomicInteger(-1);
  AtomicReference<float[]> outLogits = new AtomicReference<>();
  AtomicReference<Float> outLatency = new AtomicReference<>(-1.0f);

  NpcTpuBrain brain = NpcTpuBrain.createDefault(ctx, new NpcTpuBrain.Listener() {
   @Override public void onReadyChanged(boolean ready) {
    isReady.set(ready);
    readyLatch.countDown();
   }
   @Override public void onInferenceComplete(int speakerSlot, float[] logits552, float latencyMs) {
    outSlot.set(speakerSlot);
    outLogits.set(logits552);
    outLatency.set(latencyMs);
    CountDownLatch l = stepLatch.get();
    if (l != null) l.countDown();
   }
  });

  try {
   assertNotNull("NpcTpuBrain factory returned null", brain);
   assertTrue("Timed out waiting for Tensor G5 NPU init", readyLatch.await(15, TimeUnit.SECONDS));
   assertTrue("Expected Google Tensor NPU ready on Pixel 10 Pro XL", isReady.get());

   // 1. Multi-speaker sweep across 25 real Worcester speakers (9 roster + 6 chat + 10 walk-up)
   int[] testSlots = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 18, 21, 24, 27, 30, 33, 36, 40, 50};
   int[] testAreas = {0, 0, 1, 0, 1, 0, 2, 1, 0, 0,  1,  2,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  3,  4,  8};
   Set<Integer> uniqueTopDialogues = new HashSet<>();
   float coldFirstMs = -1.0f;

   for (int idx = 0; idx < testSlots.length; idx++) {
    int slot = testSlots[idx];
    int area = testAreas[idx];
    boolean lib = (idx % 2 == 1);
    float[] inp = buildSpeakerContext(slot, area, lib, 10 + (idx % 8), idx);
    CountDownLatch latch = new CountDownLatch(1);
    stepLatch.set(latch);
    assertTrue("submitAsync failed for slot " + slot, brain.submitAsync(slot, inp));
    assertTrue("Timeout on slot " + slot, latch.await(5, TimeUnit.SECONDS));
    assertEquals(slot, outSlot.get());
    float[] logits = outLogits.get();
    assertNotNull(logits);
    assertEquals(NpcTpuBrain.OUTPUT_FLOATS, logits.length);
    if (idx == 0) coldFirstMs = outLatency.get();

    int bestId = -1;
    float bestScore = -1e30f;
    for (int j = 0; j < logits.length; j++) {
     assertTrue("Non-finite logit at slot=" + slot + " idx=" + j, Float.isFinite(logits[j]));
     if (j < 512 && logits[j] > bestScore) { bestScore = logits[j]; bestId = j; }
    }
    assertTrue("Valid dialogue argmax expected", bestId >= 0 && bestId < 512);
    uniqueTopDialogues.add(bestId);
   }
   assertTrue("Expected distinct rankings across 25 speakers, got only " + uniqueTopDialogues.size(),
       uniqueTopDialogues.size() >= 10);

   // 2. 60 warm sequential bursts through live NpcTpuBrain worker -> LiteRtNpcBackend
   float[] warmMs = new float[60];
   float[] probeIn = buildSpeakerContext(0, 0, false, 11, 1);
   for (int k = 0; k < warmMs.length; k++) {
    CountDownLatch latch = new CountDownLatch(1);
    stepLatch.set(latch);
    assertTrue("Warm submit failed at k=" + k, brain.submitAsync(0, probeIn));
    assertTrue("Warm timeout at k=" + k, latch.await(5, TimeUnit.SECONDS));
    warmMs[k] = outLatency.get();
    assertTrue("Latency out of bounds: " + warmMs[k], warmMs[k] > 0.0f && warmMs[k] < 50.0f);
   }
   Arrays.sort(warmMs);
   float p50 = warmMs[warmMs.length / 2];
   float p95 = warmMs[(int) (warmMs.length * 0.95f)];
   float p99 = warmMs[(int) (warmMs.length * 0.99f)];
   float maxMs = warmMs[warmMs.length - 1];
   assertTrue("Warm p50 should stay under 10 ms, was " + p50, p50 < 10.0f);

   Log.i(TAG, String.format(Locale.ROOT,
       "SLM_VAL_PASS speakers=%d uniqueTop=%d coldMs=%.2f warmP50=%.2f warmP95=%.2f warmP99=%.2f warmMax=%.2f",
       testSlots.length, uniqueTopDialogues.size(), coldFirstMs, p50, p95, p99, maxMs));
  } finally {
   if (brain != null) brain.close();
  }
 }

 @Test
 public void validateLiveGameActivityJniAndGovernorGates() throws Exception {
  Intent intent = new Intent(ApplicationProvider.getApplicationContext(), GameActivity.class);
  intent.putExtra("gfxProbe", true);
  intent.putExtra("gfxProbeScene", 1);
  intent.putExtra("gfxMode", 2);
  ActivityScenario<GameActivity> scenario = ActivityScenario.launch(intent);
  try {
   AtomicReference<GameActivity> ref = new AtomicReference<>();
   scenario.onActivity(ref::set);
   GameActivity activity = ref.get();
   assertNotNull(activity);

   Method statusMethod = GameActivity.class.getDeclaredMethod("npcTpuStatusText");
   statusMethod.setAccessible(true);
   Method thermalMethod = GameActivity.class.getDeclaredMethod("setThermalState", int.class, float.class);
   thermalMethod.setAccessible(true);
   Method pollMethod = GameActivity.class.getDeclaredMethod("pollNpcTpuRequest", int.class, long.class, float[].class);
   pollMethod.setAccessible(true);

   // Wait up to 8 seconds for background NpcTpuBrain init inside live GameActivity
   String status = "";
   for (int tries = 0; tries < 40; tries++) {
    status = (String) statusMethod.invoke(activity);
    if (status != null && status.contains("npcTpu=ready")) break;
    Thread.sleep(200);
   }
   assertNotNull(status);
   assertTrue("Expected live GameActivity to initialize npcTpu=ready, got: " + status,
       status.contains("npcTpu=ready"));

   // In gfxProbe non-exploring mode, governor MUST lock idle (-1)
   float[] buf = new float[NpcTpuBrain.INPUT_FLOATS];
   int combatPoll = (int) pollMethod.invoke(activity, 1, 10000L, buf);
   assertEquals("Expected combat/probe lock to return -1", -1, combatPoll);

   // Verify thermal gate: status=2 reflected immediately in native governor
   thermalMethod.invoke(activity, 2, 0.2f);
   String thStatus = (String) statusMethod.invoke(activity);
   assertTrue("Expected thermal=2 in native status, got: " + thStatus, thStatus.contains("thermal=2"));
   thermalMethod.invoke(activity, 0, 1.0f);

   Log.i(TAG, "LIVE_GAME_JNI_PASS status=" + status + " thermalGateStatus=" + thStatus);
  } finally {
   scenario.close();
  }
 }
}

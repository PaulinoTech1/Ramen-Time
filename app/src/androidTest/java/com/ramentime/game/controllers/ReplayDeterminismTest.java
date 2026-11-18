package com.ramentime.game.controllers;

import android.content.Intent;
import android.util.Log;

import androidx.test.core.app.ActivityScenario;
import androidx.test.core.app.ApplicationProvider;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.Test;
import org.junit.runner.RunWith;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.lang.reflect.Method;
import java.util.concurrent.atomic.AtomicReference;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertTrue;

/**
 * Device replay determinism, scripted (the QA Lab "Replay determinism" row
 * without the menu). Launches GameActivity on the render-only probe (never
 * steps or saves campaign state), then runs the shipped golden replay twice
 * through the real libramentime.so via the same JNI entry the Lab uses
 * (qaRunReplayOnce: scratch Session, the player's save is never touched).
 *
 * Asserts both runs complete and agree. The checkpoint hashes are logged as
 * "RamenReplay hashes=..." so engine changes (compiler flags, GPU-side
 * drawing) can be compared against the previous build's hashes: identical
 * hashes mean the build plays the game identically.
 */
@RunWith(AndroidJUnit4.class)
public class ReplayDeterminismTest {

    private static String field(String line, String key) {
        for (String part : line.split(";")) if (part.startsWith(key + "=")) return part.substring(key.length() + 1);
        return "";
    }

    @Test
    public void goldenReplayRunsAgreeOnDevice() throws Exception {
        Intent intent = new Intent(ApplicationProvider.getApplicationContext(), GameActivity.class);
        intent.putExtra("gfxProbe", true);
        intent.putExtra("gfxProbeScene", 1);
        intent.putExtra("gfxMode", 2);
        ActivityScenario<GameActivity> scenario = ActivityScenario.launch(intent);
        try {
            AtomicReference<GameActivity> ref = new AtomicReference<>();
            scenario.onActivity(ref::set);
            GameActivity activity = ref.get();

            ByteArrayOutputStream body = new ByteArrayOutputStream();
            try (InputStream in = InstrumentationRegistry.getInstrumentation().getTargetContext()
                    .getAssets().open(QaLabPolicy.REPLAY_ASSET_PATH)) {
                byte[] buffer = new byte[8192]; int read;
                while ((read = in.read(buffer)) >= 0) body.write(buffer, 0, read);
            }
            String text = body.toString("UTF-8");

            Method run = GameActivity.class.getDeclaredMethod("qaRunReplayOnce", String.class);
            run.setAccessible(true);
            String run1 = (String) run.invoke(activity, text);
            String run2 = (String) run.invoke(activity, text);
            Log.i("RamenReplay", "run1 " + run1);
            Log.i("RamenReplay", "hashes=" + field(run1, "hashes"));
            // CPU benchmark of the simulation (frame timings cannot show CPU gains while the
            // game waits on the 60 Hz display): best and median of 15 timed replays.
            long[] ns = new long[15];
            for (int i = 0; i < ns.length; i++) {
                long t0 = System.nanoTime();
                String again = (String) run.invoke(activity, text);
                ns[i] = System.nanoTime() - t0;
                assertEquals("timed run " + i + " must agree", field(run1, "hashes"), field(again, "hashes"));
            }
            java.util.Arrays.sort(ns);
            Log.i("RamenReplay", String.format(java.util.Locale.ROOT, "bench replay600 best_ms=%.2f median_ms=%.2f", ns[0] / 1e6, ns[ns.length / 2] / 1e6));

            assertEquals("run 1 must complete: " + run1, "1", field(run1, "ok"));
            assertEquals("run 2 must complete: " + run2, "1", field(run2, "ok"));
            assertTrue("replay must produce checkpoints: " + run1, !field(run1, "hashes").isEmpty());
            assertEquals("the two runs must agree", field(run1, "hashes"), field(run2, "hashes"));
        } finally {
            scenario.close();
        }
    }
}

package com.ramentime.game.controllers;

import android.content.Intent;
import android.graphics.Bitmap;

import androidx.lifecycle.Lifecycle;
import androidx.test.core.app.ActivityScenario;
import androidx.test.core.app.ApplicationProvider;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.concurrent.atomic.AtomicBoolean;

import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;

/**
 * Tier 2 render/JNI smoke proof (P3). Launches GameActivity with the
 * gfxProbe extras (render-only probe scene: never steps or saves campaign
 * state) and asserts the activity reaches RESUMED and the compositor
 * produces frames. A native-library load failure, a JNI failure, or a
 * GLES setup failure crashes the activity and fails this test; it is
 * the in-process complement to the adb smoke script, which cannot start
 * GameActivity directly (it is not exported).
 *
 * <p>Runs on the emulator only, via connectedDebugAndroidTest against a
 * booted QA AVD. Proves Android integration, never Pixel performance,
 * thermals, TPU behavior, or feel.
 */
@RunWith(AndroidJUnit4.class)
public class SmokeLaunchTest {

    @Test
    public void probeSceneRendersFrames() throws Exception {
        Intent intent = new Intent(ApplicationProvider.getApplicationContext(), GameActivity.class);
        intent.putExtra("gfxProbe", true);
        intent.putExtra("gfxProbeScene", 1);
        intent.putExtra("gfxMode", 2);
        ActivityScenario<GameActivity> scenario = ActivityScenario.launch(intent);
        try {
            // Let the renderer produce frames (SwiftShader on the emulator
            // is slow; the wait is wall-clock only and asserts nothing
            // about frame rate).
            Thread.sleep(3000);
            AtomicBoolean finishing = new AtomicBoolean(true);
            scenario.onActivity(activity -> finishing.set(activity.isFinishing()));
            assertFalse("GameActivity must not be finishing after probe launch", finishing.get());
            assertTrue("GameActivity must reach RESUMED, was " + scenario.getState(),
                    scenario.getState().isAtLeast(Lifecycle.State.RESUMED));
            Bitmap shot = InstrumentationRegistry.getInstrumentation().getUiAutomation().takeScreenshot();
            assertNotNull("UiAutomation screenshot must exist (frames produced)", shot);
            assertTrue("Screenshot must have positive dimensions, was "
                    + shot.getWidth() + "x" + shot.getHeight(),
                    shot.getWidth() > 0 && shot.getHeight() > 0);
        } finally {
            scenario.close();
        }
    }
}

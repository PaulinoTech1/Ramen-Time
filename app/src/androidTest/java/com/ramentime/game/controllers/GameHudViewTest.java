package com.ramentime.game.controllers;

import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;

import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.Test;
import org.junit.runner.RunWith;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertSame;

@RunWith(AndroidJUnit4.class)
public class GameHudViewTest {
    @Test
    public void partyRowsReuseViewsAndResetReusedPresentation() {
        android.app.Instrumentation instrumentation = InstrumentationRegistry.getInstrumentation();
        instrumentation.runOnMainSync(() -> {
            GameHudView hud = new GameHudView(instrumentation.getTargetContext());
            hud.setText("GOLDEN CHICKEN HP 120\nP1 June | HP 0 | Eggs 2\nP2 Theo | HP 30 | Eggs 1");
            TextView first = findRow(hud, "P1 June");
            TextView second = findRow(hud, "P2 Theo");
            assertNotNull(first);
            assertNotNull(second);
            assertEquals(GlassTextStylePolicy.DOWN_ARGB, first.getCurrentTextColor());

            hud.setText("Worcester\nP2 Theo | HP 30 | Eggs 3");
            assertSame(first, findRow(hud, "P2 Theo"));
            assertEquals(GlassTextStylePolicy.CREAM_ARGB, first.getCurrentTextColor());
            assertEquals("P2 Theo\n30 HP   \u00b7   3 eggs", first.getText().toString());
            assertEquals(View.GONE, second.getVisibility());

            hud.setText("Worcester");
            assertNull(findRow(hud, "P2 Theo"));
            assertEquals(View.GONE, ((View) first.getParent()).getVisibility());

            hud.setText("GOLDEN CHICKEN HP 120\nP1 June | HP 25 | Eggs 2\nP3 Wren | HP 30 | Eggs 1");
            assertSame(second, findRow(hud, "P3 Wren"));
        });
    }

    private static TextView findRow(View view, String prefix) {
        if (view.getVisibility() != View.VISIBLE) return null;
        if (view instanceof TextView && ((TextView) view).getText().toString().startsWith(prefix)) {
            return (TextView) view;
        }
        if (view instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) view;
            for (int i = 0; i < group.getChildCount(); i++) {
                TextView found = findRow(group.getChildAt(i), prefix);
                if (found != null) return found;
            }
        }
        return null;
    }
}

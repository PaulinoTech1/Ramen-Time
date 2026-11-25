package com.ramentime.game.controllers;
import android.content.Context;
import android.widget.ScrollView;
/** The pause HUD's ScrollView (Large UI FAIL 1): the scrollbar must be woken while paused, and View.awakenScrollBars() is protected API — callable only from a ScrollView subclass, never from GameActivity (javac against android-37.0: "method awakenScrollBars in class View cannot be applied to given types"). This subclass exposes the one call GameActivity needs; everything else is the plain ScrollView. */
final class PauseScrollView extends ScrollView {
 PauseScrollView(Context context) { super(context); }
 /** Wakes the scrollbar: with the fade duration at zero (PauseScrollPolicy.scrollbarFading, set while paused) a woken bar stays visible. */
 void wakeScrollbar() { awakenScrollBars(); }
}

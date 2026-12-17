package com.ramentime.game.controllers;

/** One-tap lobby buttons in touch play (D20, 2026-12-17).
 *
 * Every lobby button is focusable in touch mode so the pad's hat
 * (AXIS_HAT_Y motion, which never leaves touch mode) can move focus.
 * Android's View.onTouchEvent spends the first tap on such a view on
 * taking focus and skips the click, so a touch player tapped every
 * lobby button twice (HW-1).
 *
 * The fix keeps the flag and moves focus one step earlier: when a
 * finger lifts inside an enabled, unfocused, focusable-in-touch-mode
 * view, the touch listener requests focus itself and lets the
 * framework run. The framework then finds the view already focused,
 * takes no focus, and clicks. A finger that slid off the view, a
 * disabled view, or any other motion is left to the framework as
 * before. Pure and Android-free so the PC checks can pin it. */
public final class TouchTapPolicy {
 private TouchTapPolicy() {}

 /** True when the touch listener should take focus before the
  * framework handles the lift, so the same tap also clicks. */
 public static boolean focusBeforeClick(boolean fingerUp,boolean enabled,boolean focused,boolean focusableInTouchMode,boolean insideView) {
  return fingerUp && enabled && !focused && focusableInTouchMode && insideView;
 }

 /** True when a lift at (x,y) in view coordinates lands on a view of
  * the given size. Edges count as inside on the near side only, the
  * same as the framework's own pointInView with zero slop. */
 public static boolean inside(float x,float y,int width,int height) {
  return x>=0f && y>=0f && x<width && y<height;
 }
}

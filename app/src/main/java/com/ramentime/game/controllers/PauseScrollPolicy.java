package com.ramentime.game.controllers;
/** Pure policy for pause-menu scrolling (Boss device finding 2026-11-15: in the open world the HUD got in the way when paused and not all options were visible; the scroll feature must stay readable to the player).
 *
 * <p>What was wrong, all in the Java HUD layer: the pause menu is text inside the same scrolling HUD card as the exploration guide, capped at the screen height minus an 88dp reserve for the bottom action bar. At Normal UI scale the paused content (title row, place, weather, up to nine entries, footer hints, save notices) measures about 365dp against a ~296dp panel in landscape, so the last entries sat below the fold. Entering pause never reset the scroll offset (only live fights scrolled to the top), moving the selection never scrolled the selected row into view (only the long character/quest panels scrolled, by fixed 64dp steps), and the ScrollView scrollbar faded out, so nothing showed the scroll position. The 88dp reserve was also wasted for controller players: the action bar is GONE whenever a controller is assigned.</p>
 *
 * <p>Rules, pinned by PauseScrollPolicyChecks; GameActivity wires them into showHud and GameHudView owns the row measurement:</p>
 * <ol>
 * <li>Entering pause, or switching pause panels, resets the scroll to the top (resetScroll), so a stale exploration offset never hides the menu head.</li>
 * <li>The scrollbar never fades while paused (scrollbarFading), so the scroll position stays readable for the whole pause.</li>
 * <li>The selected row scrolls into view with minimal movement whenever the paused text changes (revealScrollY): the D-pad selection can never hide below the fold. On the frame where the scroll resets (entering pause or switching panels), the reset wins and no reveal runs (shouldReveal): revealing on open scrolled panels down past their head (N-3, G-065), so reveal applies only to selection moves within a panel.</li>
 * <li>A selected row that wraps to several visual lines at Large UI scale reveals as a whole row (selectedRowLines): the reveal span runs from the row's first visual line to its last, so a wrapped entry never shows only its first line (N-1, G-065).</li>
 * <li>When paused with the action bar hidden (controller play), the panel uses the full window height minus margins (pausedHeightPx); when the bar is visible (touch play, where it carries the MENU: buttons), the old 88dp reserve stands. Unpaused heights are unchanged.</li>
 * </ol> */
final class PauseScrollPolicy {
 private PauseScrollPolicy() {}
 /** Vertical space reserved for the bottom action bar, in dp (the pre-existing showHud reserve). */
 static final int ACTION_BAR_RESERVE_DP=88;
 /** Minimum HUD height, in dp (the pre-existing showHud floor). */
 static final int MIN_HEIGHT_DP=100;
 /** Paused HUD height in pixels for a window of the given height: the full height minus the side margins when the action bar is hidden, the old 88dp reserve when it is visible. Never below the 100dp floor. */
 static int pausedHeightPx(int screenHeightPx,float density,int marginPx,boolean actionBarVisible) {
  int reserve=actionBarVisible?Math.round(ACTION_BAR_RESERVE_DP*density):marginPx*2;
  return Math.max(Math.round(MIN_HEIGHT_DP*density),screenHeightPx-reserve);
 }
 /** True when the scroll position must reset to the top: entering pause, or switching pause panels while paused. Leaving pause, and staying on one panel, keep the offset. */
 static boolean resetScroll(boolean wasPaused,boolean paused,int lastPanel,int panel) {
  return (!wasPaused && paused) || (paused && panel!=lastPanel);
 }
 /** True when the scrollbar may fade: everywhere except the pause menu, where the scroll position must stay readable. */
 static boolean scrollbarFading(boolean paused) { return !paused; }
 /** True when the selected row may be revealed on this frame: paused, the text changed, and the scroll was NOT just reset. On a reset frame (entering pause or switching panels) the reset to the top wins (N-3): revealing there scrolled the panel down past its head to a selection sitting lines below it. */
 static boolean shouldReveal(boolean paused,boolean hudChanged,boolean scrollReset) { return paused && hudChanged && !scrollReset; }
 /** Visual line range of the selected row (N-1): the first line from the row's start offset, the last line from its end offset. A row that wraps at Large UI scale spans several visual lines; the reveal must cover all of them, not just the first. lineForOffset is the layout's line lookup (Layout.getLineForOffset on device); the end offset is the row's last character (selectionEnd-1), so an end sitting on the row's newline still resolves to the row's last visual line, never the next row. */
 static int[] selectedRowLines(java.util.function.IntUnaryOperator lineForOffset,int selectionStart,int selectionEnd) {
  int first=lineForOffset.applyAsInt(selectionStart);
  int last=lineForOffset.applyAsInt(Math.max(selectionStart,selectionEnd-1));
  return new int[]{first,last};
 }
 /** Minimal-movement scroll offset that makes the span [top,bottom] (content coordinates) fully visible in a viewport of the given height at the given scroll offset, clamped to the content range. A span taller than the viewport aligns its top. The current offset is returned unchanged when the span is already fully visible. */
 static int revealScrollY(int top,int bottom,int viewportHeight,int scrollY,int contentHeight) {
  int maxScroll=Math.max(0,contentHeight-viewportHeight);
  int target=scrollY;
  if(bottom-top>=viewportHeight) target=top;
  else if(top<scrollY) target=top;
  else if(bottom>scrollY+viewportHeight) target=bottom-viewportHeight;
  return Math.max(0,Math.min(target,maxScroll));
 }
}

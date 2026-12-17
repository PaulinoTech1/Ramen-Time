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
 * <li>The scrollbar is woken while paused (scrollbarAwaken): setScrollbarFadingEnabled(false) only stops future fades, so a bar that already faded out before pause stays OFF until something awakens it; GameActivity calls awakenScrollBars() on every paused frame, and with the fade duration at zero the woken bar stays visible.</li>
 * <li>The footer hints are pinned below the scroll area (footerPinned, pausedContentHeightPx): the footer is chrome, not scrollable content. On open both the head (N-3) and the footer must be on glass, which is impossible inside one scrolling view when the content is taller than the viewport, so the footer lives in its own view below the ScrollView; the scroll area gives up exactly the footer's measured height, floored at the 100dp minimum, and the card's total footprint is unchanged.</li>
 * <li>The paused card is wide in landscape (pausedWidthPx): the old 360dp cap was a portrait-phone width and wasted the landscape window, wrapping the Next paragraph to most of the card at Large UI scale and pushing the menu list below the fold. The paused cap is 640dp, so the same paragraph wraps to about five lines and the first rows open above the fold. Combat keeps 360dp; unpaused keeps 420dp.</li>
 * </ol> */
final class PauseScrollPolicy {
 private PauseScrollPolicy() {}
 /** Vertical space reserved for the bottom action bar, in dp (the pre-existing showHud reserve). */
 static final int ACTION_BAR_RESERVE_DP=88;
 /** Minimum HUD height, in dp (the pre-existing showHud floor). */
 static final int MIN_HEIGHT_DP=100;
 /** Paused HUD height in pixels for a window of the given height: the full height minus the side margins when the action bar is hidden, the old 88dp reserve when it is visible. Never below the 100dp floor. */
 /** Bottom margin of the HUD card. Unpaused touch play (action bar visible) reserves the same 88dp as the paused panel, top margin included:
  * the wrap-content cards (Boss Suite select and loadout, fight results) used a 60dp margin, and the bar covered their bottom lines (D12).
  * Paused and controller play keep the plain margin; pausedHeightPx already reserves the bar when paused. */
 static int hudBottomMarginPx(boolean paused,boolean actionBarVisible,float density,int marginPx) {
  if(paused || !actionBarVisible) return marginPx;
  return Math.max(marginPx,Math.round(ACTION_BAR_RESERVE_DP*density)-marginPx);
 }
 static int pausedHeightPx(int screenHeightPx,float density,int marginPx,boolean actionBarVisible) {
  int reserve=actionBarVisible?Math.round(ACTION_BAR_RESERVE_DP*density):marginPx*2;
  return Math.max(Math.round(MIN_HEIGHT_DP*density),screenHeightPx-reserve);
 }
 /** Paused HUD width cap, in dp: the old 360dp cap was a portrait-phone width and wasted the landscape window. */
 static final int PAUSED_WIDTH_DP=640;
 /** Paused HUD width in pixels: the full width minus margins, capped at 640dp. At Pixel 10 Pro XL landscape (2404px, density 2.4375, 29px margins) this is 1560px, so the Next paragraph wraps to about five lines instead of seven and the first menu rows open above the fold; in portrait the screen width binds first. */
 static int pausedWidthPx(int screenWidthPx,float density,int marginPx) {
  return Math.min(screenWidthPx-marginPx*2,Math.round(PAUSED_WIDTH_DP*density));
 }
 /** True when the scrollbar must be woken: while paused. setScrollbarFadingEnabled(false) only stops future fades; a bar that already faded out before pause stays OFF until something awakens it, and with the fade duration at zero an awakened bar stays visible. */
 static boolean scrollbarAwaken(boolean paused) { return paused; }
 /** True when the footer hints are pinned below the scroll area: while paused. The footer is chrome, not scrollable content, so it lives outside the ScrollView and is always on glass. */
 static boolean footerPinned(boolean paused) { return paused; }
 /** Paused scroll-area height once the pinned footer takes its strip: the paused height minus the footer's measured height, never below the 100dp floor. The footer sits directly below the scroll area, so the card's total footprint is unchanged. */
 static int pausedContentHeightPx(int pausedHeightPx,int footerPx,float density) {
  return Math.max(Math.round(MIN_HEIGHT_DP*density),pausedHeightPx-footerPx);
 }
 /** True when the scroll position must reset to the top: entering pause, or switching pause panels while paused. Leaving pause, and staying on one panel, keep the offset. */
 static boolean resetScroll(boolean wasPaused,boolean paused,int lastPanel,int panel) {
  return (!wasPaused && paused) || (paused && panel!=lastPanel);
 }
 /** True when the scrollbar may fade: everywhere except the pause menu, where the scroll position must stay readable. */
 static boolean scrollbarFading(boolean paused) { return !paused; }
 /** True when the selected row may be revealed on this frame: paused, the text changed, and the scroll was NOT just reset. On a reset frame (entering pause or switching panels) the reset to the top wins (N-3): revealing there scrolled the panel down past its head to a selection sitting lines below it. */
 static boolean shouldReveal(boolean paused,boolean hudChanged,boolean scrollReset) { return paused && hudChanged && !scrollReset; }
 /** True when an unpaused menu cursor may be revealed on this frame (hardware finding F3, 2026-11-26): the panel carries a cursor span (HudText.selectionSpan) and the text changed. Counter and Miss Ramen order panels clipped before the cursor line at font scale 1.3 because reveal ran only while paused and the scroll stayed pinned to the top. Surfaces without a cursor span (live fights, plain dialogue) never reveal, so fight HUD behavior is unchanged. */
 static boolean shouldRevealMenu(boolean hasCursor,boolean hudChanged) { return hasCursor && hudChanged; }
 /** Menu panel width in pixels: cursor panels (counter, Miss Ramen order) take the same 640dp landscape cap as pause and live fights, so per-player cursor lines wrap less and the cursor stays on glass at font scale 1.3 and Large UI. Same math as pausedWidthPx. */
 static int menuWidthPx(int screenWidthPx,float density,int marginPx) { return menuWidthPx(screenWidthPx,density,marginPx,1f); }
 /** Font-scale-aware menu width (F3/D1 class): sp text grows with fontScale, so the dp cap scales with it (never below the 1.0 budget) to preserve chars per line at font scale 1.3 and Large UI. */
 static int menuWidthPx(int screenWidthPx,float density,int marginPx,float fontScale) { float scale=Math.max(1f,fontScale); return Math.min(screenWidthPx-marginPx*2,Math.round(PAUSED_WIDTH_DP*scale*density)); }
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

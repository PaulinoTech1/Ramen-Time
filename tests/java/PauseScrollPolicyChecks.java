package com.ramentime.game.controllers;
public final class PauseScrollPolicyChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Paused height: Pixel 10 Pro XL landscape, 1344px tall at density 3.5, 12dp margins (42px).
  check(PauseScrollPolicy.pausedHeightPx(1344,3.5f,42,true)==1036,"action bar visible keeps the old 88dp reserve");
  check(PauseScrollPolicy.pausedHeightPx(1344,3.5f,42,false)==1260,"action bar hidden uses the full height minus margins");
  check(PauseScrollPolicy.pausedHeightPx(1344,3.5f,42,false)-PauseScrollPolicy.pausedHeightPx(1344,3.5f,42,true)==224,"hiding the bar gains 224px of menu height in landscape");
  check(PauseScrollPolicy.pausedHeightPx(2992,3.5f,42,true)==2684,"portrait keeps the reserve when the bar is visible");
  check(PauseScrollPolicy.pausedHeightPx(2992,3.5f,42,false)==2908,"portrait uses the full height when the bar is hidden");
  check(PauseScrollPolicy.pausedHeightPx(200,2.0f,24,true)==200,"the 100dp floor holds with the bar visible on a tiny window");
  check(PauseScrollPolicy.pausedHeightPx(200,2.0f,24,false)==200,"the 100dp floor holds with the bar hidden on a tiny window");
  check(PauseScrollPolicy.pausedHeightPx(800,2.0f,24,false)==752,"a shorter window still gains the reserve when the bar is hidden");
  // Reset: entering pause and switching panels reset; leaving pause and staying put do not.
  check(PauseScrollPolicy.resetScroll(false,true,0,0),"entering pause resets the scroll");
  check(PauseScrollPolicy.resetScroll(false,true,2,0),"entering pause resets the scroll whatever the panel was");
  check(!PauseScrollPolicy.resetScroll(true,true,0,0),"staying on one paused panel keeps the offset");
  check(PauseScrollPolicy.resetScroll(true,true,0,2),"switching paused panels resets the scroll");
  check(PauseScrollPolicy.resetScroll(true,true,2,0),"returning to the menu list resets the scroll");
  check(!PauseScrollPolicy.resetScroll(true,false,0,0),"leaving pause does not reset");
  check(!PauseScrollPolicy.resetScroll(false,false,0,0),"staying unpaused does not reset");
  // Scrollbar fading: readable (no fade) while paused, fading elsewhere.
  check(!PauseScrollPolicy.scrollbarFading(true),"the scrollbar never fades while paused");
  check(PauseScrollPolicy.scrollbarFading(false),"the scrollbar fades as before when unpaused");
  // Reveal: minimal movement, clamped to the content range.
  check(PauseScrollPolicy.revealScrollY(100,150,300,0,1000)==0,"a visible row keeps the offset");
  check(PauseScrollPolicy.revealScrollY(350,380,300,0,1000)==80,"a row below the fold scrolls the minimum to show it");
  check(PauseScrollPolicy.revealScrollY(50,80,300,200,1000)==50,"a row above the fold scrolls up to its top");
  check(PauseScrollPolicy.revealScrollY(0,300,300,0,1000)==0,"a row exactly filling the viewport keeps the offset");
  check(PauseScrollPolicy.revealScrollY(200,500,300,200,1000)==200,"a row exactly at the edges keeps the offset");
  check(PauseScrollPolicy.revealScrollY(0,50,300,0,200)==0,"content shorter than the viewport never scrolls");
  check(PauseScrollPolicy.revealScrollY(400,800,300,0,1000)==400,"a row taller than the viewport aligns its top");
  check(PauseScrollPolicy.revealScrollY(750,1050,300,0,1000)==700,"a tall row near the end clamps to the last scroll position");
  check(PauseScrollPolicy.revealScrollY(0,50,300,-50,1000)==0,"a negative offset clamps to zero");
  check(PauseScrollPolicy.revealScrollY(950,980,300,900,1000)==700,"an offset past the end clamps to the last scroll position");
  check(PauseScrollPolicy.revealScrollY(680,710,300,0,1000)==410,"the last menu row scrolls into view from the top");
  // Reveal on open: the reset wins (N-3). A panel that opens must start at the top, never scrolled down to its selection.
  check(PauseScrollPolicy.shouldReveal(true,true,false),"a selection move within a panel reveals");
  check(!PauseScrollPolicy.shouldReveal(true,true,true),"entering pause or switching panels does not reveal on the reset frame");
  check(!PauseScrollPolicy.shouldReveal(true,false,false),"unchanged text does not reveal");
  check(!PauseScrollPolicy.shouldReveal(false,true,false),"unpaused text never reveals");
  // A wrapped selected row reveals whole (N-1): ten chars per visual line, so the row at offsets 20..44 spans lines 2..4.
  java.util.function.IntUnaryOperator tenPerLine=offset->offset/10;
  int[] wrapped=PauseScrollPolicy.selectedRowLines(tenPerLine,20,45);
  check(wrapped[0]==2 && wrapped[1]==4,"a row spanning three visual lines reports its first and last line");
  int[] single=PauseScrollPolicy.selectedRowLines(tenPerLine,20,25);
  check(single[0]==2 && single[1]==2,"a single-line row reports the same line twice");
  int[] newlineEnd=PauseScrollPolicy.selectedRowLines(tenPerLine,20,30);
  check(newlineEnd[0]==2 && newlineEnd[1]==2,"a row ending on its newline still ends on its own last line, not the next row");
  // The reveal policy moves the whole multi-line span into view: lines 2..4 (350..470) scroll the minimum to show the last line.
  check(PauseScrollPolicy.revealScrollY(350,470,300,0,1000)==170,"a wrapped row below the fold scrolls the minimum to show its last line");
  check(PauseScrollPolicy.revealScrollY(350,570,300,200,1000)==270,"a wrapped row straddling the fold scrolls the minimum to show its last line");
  // Paused width (Large UI FAIL 3, device run 2026-11-24: the list opened below the fold at font_scale 1.3): the old 360dp cap is a portrait-phone width in a 2404px landscape window. At the device geometry the text column grows 810px to 1492px, about 61 chars per line at Large, so the head above the first menu row is place 1 line + Next 5 lines + weather 1 + blanks 2 = 9 body lines, about 590px, plus the title row about 141px: the first row opens at about 731px against a 1022px viewport, with Resume, Character and Bowl Builder on glass. At the old width the same head is about 13 lines and Resume starts at about 994px, its bottom past the fold.
  check(PauseScrollPolicy.pausedWidthPx(2404,2.4375f,29)==1560,"Pixel 10 Pro XL landscape: the paused card caps at 640dp");
  check(PauseScrollPolicy.pausedWidthPx(1080,2.4375f,29)==1022,"portrait: the screen width binds before the 640dp cap");
  check(PauseScrollPolicy.pausedWidthPx(800,2.0f,24)==752,"a small window binds on the screen width");
  check(PauseScrollPolicy.pausedWidthPx(4000,3.0f,36)==1920,"a wide window binds on the 640dp cap");
  check(PauseScrollPolicy.pausedWidthPx(2404,2.4375f,29)-Math.round(360*2.4375f)==682,"landscape gains 682px of card width over the old 360dp cap");
  // Scrollbar wake (Large UI FAIL 1): the bar must be woken while paused, not merely unfaded. setScrollbarFadingEnabled(false) only stops future fades; a bar that already faded out before pause stays OFF until awakenScrollBars() runs, and with the fade duration at zero the woken bar stays visible.
  check(PauseScrollPolicy.scrollbarAwaken(true),"the scrollbar is woken while paused");
  check(!PauseScrollPolicy.scrollbarAwaken(false),"the scrollbar is not woken when unpaused");
  // Pinned footer (Large UI FAIL 2): the hints are chrome, not scrollable content, so they ride below the ScrollView and are always on glass while paused. The scroll area gives up exactly the footer's measured height (200px here stands for a three-line footer at Large; the exact value is measured on device each frame), so the card footprint is unchanged.
  check(PauseScrollPolicy.footerPinned(true),"the footer is pinned while paused");
  check(!PauseScrollPolicy.footerPinned(false),"the footer is not pinned when unpaused");
  check(PauseScrollPolicy.pausedContentHeightPx(1022,200,2.4375f)==822,"controller landscape: the scroll area gives up the footer strip");
  check(PauseScrollPolicy.pausedContentHeightPx(866,200,2.4375f)==666,"touch landscape: the 88dp reserve stands and the footer strip still comes off the scroll area");
  check(PauseScrollPolicy.pausedContentHeightPx(1022,0,2.4375f)==1022,"no footer means no strip");
  check(PauseScrollPolicy.pausedContentHeightPx(200,200,2.0f)==200,"the 100dp floor holds when the footer would eat the whole panel");
  check(PauseScrollPolicy.pausedContentHeightPx(1260,200,3.5f)==1060,"a taller paused panel gives up the same strip");
  check(PauseScrollPolicy.pausedContentHeightPx(1022,200,2.4375f)+200==1022,"scroll area plus footer equals the paused height: the card footprint is unchanged");
  // Menu reveal + width (hardware finding F3, 2026-11-26): unpaused cursor panels reveal their cursor on text change; surfaces without a cursor never do.
  check(PauseScrollPolicy.shouldRevealMenu(true,true),"a menu cursor reveals on text change");
  check(!PauseScrollPolicy.shouldRevealMenu(true,false),"unchanged menu text does not reveal");
  check(!PauseScrollPolicy.shouldRevealMenu(false,true),"a surface without a cursor never reveals");
  check(PauseScrollPolicy.menuWidthPx(2404,2.4375f,29)==1560,"menu panels take the 640dp landscape cap");
  check(PauseScrollPolicy.menuWidthPx(1080,2.4375f,29)==1022,"portrait menu width binds on the screen");
  check(PauseScrollPolicy.menuWidthPx(2404,2.4375f,29,1.3f)==2028,"fontScale 1.3 scales the menu width cap");
  check(PauseScrollPolicy.menuWidthPx(2404,2.4375f,29,0.85f)==1560,"fontScale below 1 never narrows the menu card");
  // D12 (Pixel perf report 2026-12-15): on the Boss Suite select and loadout screens the HUD is a wrap-content card (no live fight, not in the world),
  // and its old 60dp bottom margin let the touch action bar cover "Start fight" and the hint line. Unpaused touch play reserves the same 88dp as the paused panel.
  check(PauseScrollPolicy.hudBottomMarginPx(false,true,2.4375f,29)==186,"touch play, unpaused: the bottom margin clears the 88dp action bar (Pixel: 215-29)");
  check(29+PauseScrollPolicy.hudBottomMarginPx(false,true,2.4375f,29)==Math.round(PauseScrollPolicy.ACTION_BAR_RESERVE_DP*2.4375f),"top margin plus bottom margin equals the paused 88dp reserve");
  check(PauseScrollPolicy.hudBottomMarginPx(false,true,2.4375f,29)>Math.round(60*2.4375f),"more room than the old 60dp margin that let the bar cover the bottom lines");
  check(PauseScrollPolicy.hudBottomMarginPx(false,false,2.4375f,29)==29,"controller play (no action bar) keeps the plain margin");
  check(PauseScrollPolicy.hudBottomMarginPx(true,true,2.4375f,29)==29,"paused keeps the plain margin: pausedHeightPx already reserves the bar");
  check(PauseScrollPolicy.hudBottomMarginPx(false,true,1f,60)==60,"never less than the side margin");
  System.out.println("PauseScrollPolicyChecks: "+checks+" checks passed");
 }
}

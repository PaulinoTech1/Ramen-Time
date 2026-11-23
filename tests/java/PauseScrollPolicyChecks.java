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
  System.out.println("PauseScrollPolicyChecks: "+checks+" checks passed");
 }
}

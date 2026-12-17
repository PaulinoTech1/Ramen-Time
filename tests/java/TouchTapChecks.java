package com.ramentime.game.controllers;
/** PC checks for one-tap lobby buttons in touch play (D20,
 * 2026-12-17). Pins: a lift inside an unfocused touch-focusable
 * button takes focus first so the same tap clicks; already-focused,
 * disabled, slid-off, not-a-lift and plain (not touch-focusable)
 * cases are left to the framework. */
public final class TouchTapChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  check(TouchTapPolicy.focusBeforeClick(true,true,false,true,true),"first tap on an unfocused lobby button focuses then clicks");
  check(!TouchTapPolicy.focusBeforeClick(true,true,true,true,true),"focused button: the framework clicks on its own");
  check(!TouchTapPolicy.focusBeforeClick(false,true,false,true,true),"finger down or move: nothing yet");
  check(!TouchTapPolicy.focusBeforeClick(true,false,false,true,true),"disabled button: no focus, no click");
  check(!TouchTapPolicy.focusBeforeClick(true,true,false,true,false),"finger slid off: no focus steal");
  check(!TouchTapPolicy.focusBeforeClick(true,true,false,false,true),"plain button already clicks on the first tap");
  check(TouchTapPolicy.inside(0f,0f,200,56),"top-left corner is inside");
  check(TouchTapPolicy.inside(199.5f,55.5f,200,56),"just inside the far corner");
  check(!TouchTapPolicy.inside(200f,10f,200,56),"right edge is outside");
  check(!TouchTapPolicy.inside(10f,56f,200,56),"bottom edge is outside");
  check(!TouchTapPolicy.inside(-0.5f,10f,200,56),"left of the view is outside");
  check(!TouchTapPolicy.inside(10f,-1f,200,56),"above the view is outside");
  System.out.println("TouchTapChecks: "+checks+" checks passed");
 }
}

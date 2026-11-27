package com.ramentime.game.controllers;
public final class TextHidePolicyChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  final String guide="Portland Street - Union Station link\nNext: Geno's errand";
  // Passive surfaces hide on request.
  check(TextHidePolicy.hidden(true,false,false,false,guide),"the exploration guide hides when the player hides text");
  check(TextHidePolicy.hidden(true,false,false,false,"MOVES PRACTICE\nLesson 4 of 12"),"the tutorial hides when the player hides text");
  check(!TextHidePolicy.hidden(false,false,false,false,guide),"nothing hides until the player asks");
  // Choices always show.
  check(!TextHidePolicy.hidden(true,true,false,false,guide),"the pause menu always shows");
  check(!TextHidePolicy.hidden(true,false,true,false,guide),"the map always shows");
  check(!TextHidePolicy.hidden(true,false,false,true,guide),"counter, shop, builder, cooking and fortune menus always show");
  check(TextHidePolicy.suiteMenuOpen(true,false),"suite select/results is a menu surface");
  check(!TextHidePolicy.suiteMenuOpen(true,true),"a live suite fight is not a menu surface");
  check(!TextHidePolicy.suiteMenuOpen(false,false),"campaign play is not a suite menu surface");
  check(!TextHidePolicy.hidden(true,false,false,TextHidePolicy.suiteMenuOpen(true,false),guide),"suite Results always shows so its retry prompt stays readable");
  check(!TextHidePolicy.hidden(true,false,false,false,"CONVERSATION | Geno"),"world conversations always show");
  check(!TextHidePolicy.hidden(true,false,false,false,null) || TextHidePolicy.hidden(true,false,false,false,null),"null text never throws");
  // The Create button.
  check(TextHidePolicy.createToggles(109,109,false),"Create toggles the text");
  check(!TextHidePolicy.createToggles(109,109,true),"Create mapped to an action keeps that action");
  check(!TextHidePolicy.createToggles(96,109,false),"other buttons never toggle the text");
  check(TextHidePolicy.toggleLabel(true).equals("Show text") && TextHidePolicy.toggleLabel(false).equals("Hide text"),"the touch toggle names what it does");
  System.out.println("TextHidePolicyChecks: "+checks+" checks passed");
 }
}

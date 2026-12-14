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
  // Remediation (51998551 partial Sheet 4): hidden text is fully hidden, accessibility included.
  check(TextHidePolicy.accessibilityHidden(true,false,false,false,guide),"hidden passive text leaves the accessibility tree");
  check(!TextHidePolicy.accessibilityHidden(true,true,false,false,guide),"the pause menu restores accessibility");
  check(!TextHidePolicy.accessibilityHidden(true,false,true,false,guide),"the map restores accessibility");
  check(!TextHidePolicy.accessibilityHidden(true,false,false,true,guide),"choice menus restore accessibility");
  check(!TextHidePolicy.accessibilityHidden(false,false,false,false,guide),"shown text stays in the accessibility tree");
  check(!TextHidePolicy.hidden(true,false,false,false,null) || TextHidePolicy.hidden(true,false,false,false,null),"null text never throws");
  // The Create button.
  check(TextHidePolicy.createToggles(109,109,false),"Create toggles the text");
  check(!TextHidePolicy.createToggles(109,109,true),"Create mapped to an action keeps that action");
  check(!TextHidePolicy.createToggles(96,109,false),"other buttons never toggle the text");
  // The controller touchpad (Boss play-test 2026-12-13): hide reads the text aloud; show is silent.
  check(TextHidePolicy.touchpadHides(true,false,false),"touchpad can override forced gameplay cards");
  check(!TextHidePolicy.touchpadHides(true,true,false),"Pause stays accessible after a touchpad hide");
  check(!TextHidePolicy.touchpadHides(true,false,true),"Map stays visible after a touchpad hide");
  check(TextHidePolicy.touchpadReads(false),"the click that hides the text reads it aloud");
  check(!TextHidePolicy.touchpadReads(true),"the click that shows the text again stays silent");
  check(TextHidePolicy.padTouchpad(0x054C,true,false,false),"the DualSense touchpad is recognised");
  check(!TextHidePolicy.padTouchpad(0x054C,false,false,true),"the DualSense gamepad half is not the touchpad");
  check(!TextHidePolicy.padTouchpad(0x046D,false,true,false),"another vendor's mouse is not a controller touchpad");
  check(TextHidePolicy.padTouchpad(0x054C,true,true,true),"the Pixel groups the touchpad with the gamepad");
  check(TextHidePolicy.padTouchpad(0x054C,false,true,false),"older mouse-only DualSense touchpad is recognized");
  check(TextHidePolicy.touchpadClickCounts(-1,0) && TextHidePolicy.touchpadClickCounts(1000,1300),"a first or spaced click counts");
  check(!TextHidePolicy.touchpadClickCounts(1000,1100),"one physical click arriving twice counts once");
  check(TextHidePolicy.toggleLabel(true).equals("Show text") && TextHidePolicy.toggleLabel(false).equals("Hide text"),"the touch toggle names what it does");
  // Controller-only access (Boss device finding 2026-12-01: the hide-text button was not
  // accessible by the controller). Keycodes are opaque ints here: D-pad up 19, down 20,
  // Confirm (BUTTON_A) 96, Create (BUTTON_SELECT) 109.
  check(TextHidePolicy.offered(false,false,false,false,guide),"the toggle is offered over passive guide text");
  check(TextHidePolicy.offered(true,false,false,false,""),"the toggle stays offered while text is hidden, so it can be shown again");
  check(!TextHidePolicy.offered(false,false,false,false,""),"no toggle when there is no text to hide");
  check(!TextHidePolicy.offered(true,true,false,false,guide),"no toggle while paused: the menu always shows");
  check(!TextHidePolicy.offered(true,false,true,false,guide),"no toggle while the map is open");
  check(!TextHidePolicy.offered(true,false,false,true,guide),"no toggle over a choice menu");
  check(!TextHidePolicy.offered(true,false,false,false,"CONVERSATION | Geno"),"no toggle over a conversation");
  check(TextHidePolicy.focusKey(19,19,20,true) && TextHidePolicy.focusKey(20,19,20,true),"D-pad up/down focus the offered toggle");
  check(!TextHidePolicy.focusKey(19,19,20,false),"D-pad never focuses a toggle that is not offered");
  check(!TextHidePolicy.focusKey(96,19,20,true),"Confirm is not a focus key");
  check(TextHidePolicy.confirmActivates(true,true,96,96),"Confirm activates the focused, offered toggle");
  check(!TextHidePolicy.confirmActivates(false,true,96,96),"Confirm does not activate an unfocused toggle");
  check(!TextHidePolicy.confirmActivates(true,false,96,96),"Confirm does not activate a toggle whose offer ended");
  check(!TextHidePolicy.confirmActivates(true,true,97,96),"other buttons never activate the toggle");
  // The regression: Create bound to an action used to leave no controller path at all.
  check(!TextHidePolicy.createToggles(109,109,true) && TextHidePolicy.confirmActivates(true,true,96,96),"a pad with Create bound still reaches the toggle by D-pad focus plus Confirm");
  check(TextHidePolicy.focusLabel(false,true).equals("> Hide text") && TextHidePolicy.focusLabel(true,true).equals("> Show text"),"focus is carried by a text marker, not colour alone");
  check(TextHidePolicy.focusLabel(false,false).equals("Hide text"),"the unfocused label is unchanged");
  System.out.println("TextHidePolicyChecks: "+checks+" checks passed");
 }
}

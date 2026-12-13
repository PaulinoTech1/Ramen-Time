package com.ramentime.game.controllers;
public final class GateLockBannerChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Boss play-test 2026-12-13: a gate lock needs a clear announcement, not a line under the guide.
  final String tour="P1 (June) [LOCKED GATE] Stay on Southbridge Street until the tour is done. Finish the tour to open the gates.";
  final String guide="Worcester\nQuest: Finish the Miss Ramen tour.\nMISS RAMEN - inside diner #812\n"+tour;
  check(GateLockBanner.reasons(guide).equals("Stay on Southbridge Street until the tour is done. Finish the tour to open the gates."),"the reason drops the player label and marker");
  check(GateLockBanner.withoutLockLines(guide).equals("Worcester\nQuest: Finish the Miss Ramen tour.\nMISS RAMEN - inside diner #812"),"the card keeps every other line, in order");
  check(!GateLockBanner.withoutLockLines(guide).contains(GateLockBanner.MARKER),"the card never repeats the banner");
  // Several players at one shut gate collapse to one reason; different gates keep both.
  final String twoSame=tour+"\nP2 (Geno) [LOCKED GATE] Stay on Southbridge Street until the tour is done. Finish the tour to open the gates.";
  check(GateLockBanner.reasons(twoSame).split("\n").length==1,"identical reasons from two players collapse");
  final String twoGates="P1 (June) [LOCKED GATE] A boss guards the east gate.\nP3 (Kai) [LOCKED GATE] Defeat the Kettle Warden to open the west gate.";
  check(GateLockBanner.reasons(twoGates).equals("A boss guards the east gate.\nDefeat the Kettle Warden to open the west gate."),"different gates keep both reasons in first-seen order");
  // No lock, no banner; odd input never throws.
  check(GateLockBanner.reasons("Worcester\nNEAR GATE - Canal ahead.").isEmpty(),"an open gate raises no banner");
  check(GateLockBanner.withoutLockLines("Worcester\nguide").equals("Worcester\nguide"),"text without a lock is unchanged");
  check(GateLockBanner.reasons(null).isEmpty() && GateLockBanner.withoutLockLines(null)==null,"null text has no reasons");
  check(GateLockBanner.reasons("P1 [LOCKED GATE]   ").isEmpty(),"a marker with no reason raises no banner");
  // Visibility: walking the world only, and never over pause, the map, or hidden text.
  final String r=GateLockBanner.reasons(guide);
  check(GateLockBanner.shown(r,true,false,false,false),"the banner shows while walking");
  check(!GateLockBanner.shown(r,true,true,false,false),"pause owns the screen");
  check(!GateLockBanner.shown(r,true,false,true,false),"the map owns the screen");
  check(!GateLockBanner.shown(r,true,false,false,true),"hidden text hides the banner too");
  check(!GateLockBanner.shown(r,false,false,false,false),"outside the world there is no banner");
  check(!GateLockBanner.shown("",true,false,false,false),"no reason, no banner");
  // The sound: one GATE_LOCKED cue when the lock appears, re-armed when it clears.
  CueMixer.TextCueEdges edges=new CueMixer.TextCueEdges();
  check(edges.updateWorld(guide).contains(CueMixer.Kind.GATE_LOCKED),"reaching a locked gate sounds the lock cue");
  check(!edges.updateWorld(guide+"\nclock").contains(CueMixer.Kind.GATE_LOCKED),"standing at the gate does not re-cue");
  check(!edges.updateWorld("Worcester").contains(CueMixer.Kind.GATE_LOCKED),"walking away is silent");
  check(edges.updateWorld(guide).contains(CueMixer.Kind.GATE_LOCKED),"coming back cues again");
  check(!new CueMixer.TextCueEdges().updateWorld(guide,false).contains(CueMixer.Kind.GATE_LOCKED),"an inaudible update consumes nothing");
  check(CueMixer.synth(CueMixer.Kind.GATE_LOCKED,0,0).length>0,"the lock cue has a recipe");
  check(CueMixer.Kind.GATE_LOCKED.throttleMs==1500 && CueMixer.Kind.GATE_LOCKED.priority==2,"the lock cue is throttled gameplay feedback");
  // Touch chrome: a joined controller hides the touch buttons; controller focus can still show the text toggle.
  check(MenuControls.touchChromeShown(true,false),"touch play shows the touch buttons");
  check(!MenuControls.touchChromeShown(false,false),"a joined controller hides the touch buttons");
  check(MenuControls.touchChromeShown(false,true),"controller focus on the text toggle shows it");
  System.out.println("GateLockBannerChecks: "+checks+" checks passed");
 }
}

package com.ramentime.game.controllers;
/** PC checks for the Stage B pickup-cue decisions (Dynamic Combat
 * Evolution, Boss decision D4). The cue SOUNDS and their throttles
 * live in CuePlayer (Android-only, device-owed); this class pins
 * the decisions the frame loop feeds them, over the pre-step
 * snapshot inventory and the snapshot arena's cap and Domain flag.
 * Run by tests/run-java-checks.cmd. */
public final class PickupFeedbackPolicyChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Full cue: a collect edge at the cap, outside the Domain.
  check(PickupFeedbackPolicy.fullCue(true,24,24,false),"collect at the combat cap cues full");
  check(PickupFeedbackPolicy.fullCue(true,8,8,false),"collect at the regional cap cues full");
  check(PickupFeedbackPolicy.fullCue(true,25,24,false),"over the cap cues full");
  check(!PickupFeedbackPolicy.fullCue(true,23,24,false),"one below the combat cap does not cue full");
  check(!PickupFeedbackPolicy.fullCue(true,7,8,false),"one below the regional cap does not cue full");
  check(!PickupFeedbackPolicy.fullCue(false,24,24,false),"no collect edge cues nothing");
  check(!PickupFeedbackPolicy.fullCue(true,24,24,true),"the Domain suppresses the full cue");
  check(!PickupFeedbackPolicy.fullCue(true,0,24,false),"empty never cues full");
  // Empty cue: a throw edge with no egg, outside the Domain.
  check(PickupFeedbackPolicy.emptyCue(true,0,false),"throw with no egg cues empty");
  check(PickupFeedbackPolicy.emptyCue(true,-1,false),"negative eggs cue empty");
  check(!PickupFeedbackPolicy.emptyCue(true,1,false),"one egg does not cue empty");
  check(!PickupFeedbackPolicy.emptyCue(false,0,false),"no throw edge cues nothing");
  check(!PickupFeedbackPolicy.emptyCue(true,0,true),"the Domain suppresses the empty cue: throws are limitless there");
  // The two cues never fire together for one player: full needs
  // inventory>=cap>0, empty needs inventory<=0.
  for(int inv=-1;inv<=25;inv++) check(!(PickupFeedbackPolicy.fullCue(true,inv,24,false)&&PickupFeedbackPolicy.emptyCue(true,inv,false)),"full and empty are exclusive at "+inv);
  System.out.println("PickupFeedbackPolicyChecks: "+checks+" checks passed");
 }
}

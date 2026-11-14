package com.ramentime.game.controllers;

/** Per-player prompt label checks: targeted headers resolve to their
 * slot, untargeted headers resolve to none, and QTE actions map to
 * their MappingProfile actions. */
public final class PromptLabelsChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  check(PromptLabels.targetSlot("PHOENIX FLOWER - P3")==2,"a targeted header names slot 2");
  check(PromptLabels.targetSlot("PHOENIX FLOWER - P1")==0,"P1 names slot 0");
  check(PromptLabels.targetSlot("PHOENIX FLOWER - P12")==11,"P12 names slot 11");
  check(PromptLabels.targetSlot("P12")==11,"a bare P12 names slot 11");
  check(PromptLabels.targetSlot("P9!")==8,"a trailing bang does not hide the target");
  check(PromptLabels.targetSlot("P2 P5")==4,"the last P-number wins");
  check(PromptLabels.targetSlot("P0")==-1,"P0 names no slot");
  check(PromptLabels.targetSlot("P13")==-1,"P13 names no slot");
  check(PromptLabels.targetSlot("P123")==-1,"P123 names no slot");
  check(PromptLabels.targetSlot("PHASE II")==-1,"PHASE names no slot");
  check(PromptLabels.targetSlot("PLAYER 2")==-1,"PLAYER names no slot");
  check(PromptLabels.targetSlot("PHOENIX FLOWER - PHASE II")==-1,"a phase header names no slot");
  check(PromptLabels.targetSlot("XP12")==-1,"a P-number glued to a capital names no slot");
  check(PromptLabels.targetSlot("AP3")==-1,"a P-number glued to a letter names no slot");
  check(PromptLabels.targetSlot("BLACK HOLE")==-1,"a group header names no slot");
  check(PromptLabels.targetSlot(null)==-1,"a null header names no slot");
  check(PromptLabels.targetSlot("")==-1,"an empty header names no slot");
  check("Dodge".equals(PromptLabels.actionFor("DODGE!")),"DODGE! maps to Dodge");
  check("Confirm".equals(PromptLabels.actionFor("PRESS CONFIRM!")),"PRESS CONFIRM! maps to Confirm");
  check("Dodge".equals(PromptLabels.actionFor("MASH DODGE!")),"MASH DODGE! maps to Dodge");
  check("Charge".equals(PromptLabels.actionFor("HOLD, THEN RELEASE!")),"HOLD, THEN RELEASE! maps to Charge");
  check(PromptLabels.actionFor("DODGE LEFT!")==null,"DODGE LEFT! is a stick action with no button binding");
  check(PromptLabels.actionFor("DODGE RIGHT!")==null,"DODGE RIGHT! is a stick action with no button binding");
  check(PromptLabels.actionFor("HOLD THEN RELEASE!")==null,"the comma-less hold string is not a QTE action");
  check(PromptLabels.actionFor("BOGUS")==null,"an unknown action maps to nothing");
  check(PromptLabels.actionFor(null)==null,"a null action maps to nothing");
  // Feel Alive Batch E: the per-player status wraps into groups of 4
  // and the cue text shrinks so the 12-player status fits the cue.
  check("P1 DONE P2 WAIT".equals(PromptLabels.wrapStatus("P1 DONE P2 WAIT")),"two players stay on one line");
  check("P1 DONE P2 WAIT P3 OFF P4 DONE".equals(PromptLabels.wrapStatus("P1 DONE P2 WAIT P3 OFF P4 DONE")),"four players stay on one line");
  check("P1 DONE P2 WAIT P3 OFF P4 DONE\nP5 WAIT".equals(PromptLabels.wrapStatus("P1 DONE P2 WAIT P3 OFF P4 DONE P5 WAIT")),"five players wrap after the fourth");
  check("P1 DONE P2 DONE P3 DONE P4 DONE\nP5 DONE P6 DONE P7 DONE P8 DONE\nP9 DONE P10 DONE P11 DONE P12 DONE".equals(PromptLabels.wrapStatus("P1 DONE P2 DONE P3 DONE P4 DONE P5 DONE P6 DONE P7 DONE P8 DONE P9 DONE P10 DONE P11 DONE P12 DONE")),"twelve players wrap into three lines of four");
  check("P1 7/12 P2 3/12 P3 0/12 P4 12/12\nP5 1/12".equals(PromptLabels.wrapStatus("P1 7/12 P2 3/12 P3 0/12 P4 12/12 P5 1/12")),"mash counts wrap the same way");
  check("".equals(PromptLabels.wrapStatus(null)),"a null status wraps to empty");
  check("".equals(PromptLabels.wrapStatus("")),"an empty status wraps to empty");
  check("BOGUS".equals(PromptLabels.wrapStatus("BOGUS")),"a non-pair status is returned unchanged");
  check("P1".equals(PromptLabels.wrapStatus("P1")),"an odd token count is returned unchanged");
  check("P13 DONE".equals(PromptLabels.wrapStatus("P13 DONE")),"an out-of-range slot is returned unchanged");
  check("PX DONE".equals(PromptLabels.wrapStatus("PX DONE")),"a non-numeric label is returned unchanged");
  check("P1 DONE  P2 WAIT".equals(PromptLabels.wrapStatus("P1 DONE  P2 WAIT")),"a double space is returned unchanged, never mangled");
  check(PromptLabels.cueTextSizeSp("")==30f,"no status line keeps the 30sp cue");
  check(PromptLabels.cueTextSizeSp(null)==30f,"a null status keeps the 30sp cue");
  check(PromptLabels.cueTextSizeSp("P1 DONE P2 WAIT")==30f,"one status line keeps the 30sp cue");
  check(PromptLabels.cueTextSizeSp("P1 DONE P2 WAIT P3 OFF P4 DONE\nP5 WAIT")==24f,"two status lines shrink the cue to 24sp");
  check(PromptLabels.cueTextSizeSp("a\nb\nc")==20f,"three status lines shrink the cue to 20sp");
  check(PromptLabels.cueTextSizeSp("a\nb\nc\nd")==20f,"four status lines stay at the 20sp floor");
  System.out.println("PromptLabels checks="+checks+" PASS");
 }
}

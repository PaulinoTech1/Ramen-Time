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
  System.out.println("PromptLabels checks="+checks+" PASS");
 }
}

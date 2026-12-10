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
  check(PromptLabels.touchGesture("PRESS CONFIRM!").input==9,"touch Confirm sends Interact");
  check(PromptLabels.touchGesture("MASH DODGE!").input==6,"touch Mash sends Dodge");
  check(PromptLabels.touchGesture("DODGE LEFT!").value==-1,"touch left sends a negative axis");
  check(PromptLabels.touchGesture("DODGE RIGHT!").value==1,"touch right sends a positive axis");
  check(PromptLabels.touchGesture("HOLD, THEN RELEASE!").input==7,"touch Hold sends Charge");
  check(PromptLabels.touchGesture("BOGUS")==null,"unknown cues do not accept touch input");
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
  // Accessibility sweep 2 (2026-12-09): the QTE cue is the most
  // time-critical text in the game, so it follows the player's UI
  // Scale setting like the HUD does. Large enlarges cue text and
  // box together; Small shrinks both; Normal is unchanged.
  check(PromptLabels.uiScaleFactor(1)==1f,"Normal UI scale keeps the cue size");
  check(PromptLabels.uiScaleFactor(2)==1.25f,"Large UI scale grows the cue by the HUD ratio 20/16");
  check(PromptLabels.uiScaleFactor(0)==0.875f,"Small UI scale shrinks the cue by the HUD ratio 14/16");
  check(PromptLabels.uiScaleFactor(7)==1f,"an out-of-range UI scale reads as Normal, never a broken cue");
  check(PromptLabels.cueTextSizeSp("",2)==37.5f,"Large UI scale enlarges the one-line cue");
  check(PromptLabels.cueTextSizeSp("a\nb\nc",2)==25f,"Large UI scale lifts the three-line cue off the 20sp floor");
  check(PromptLabels.cueTextSizeSp("",0)==26.25f,"Small UI scale shrinks the one-line cue");
  check(PromptLabels.cueTextSizeSp("",1)==30f,"Normal UI scale keeps the 30sp cue");
  // QTE button glyphs (Boss playtest 2026-12-01: a visual representation of the button, not
  // just the word). Keycodes are Android KeyEvent values: BUTTON_A 96 (Cross), BUTTON_B 97
  // (Circle), BUTTON_Y 100 (Triangle), BUTTON_L1 102, BUTTON_R2 105, DPAD_UP 19.
  PromptLabels.Glyph dodge=PromptLabels.glyphFor("DODGE!",97,"Circle");
  check(dodge.shape==PromptLabels.GlyphShape.FACE_CIRCLE && dodge.symbol.equals("○") && dodge.label.equals("Circle") && dodge.instruction.equals("Press"),"default Dodge shows the Circle cap");
  PromptLabels.Glyph confirm=PromptLabels.glyphFor("PRESS CONFIRM!",96,"X");
  check(confirm.shape==PromptLabels.GlyphShape.FACE_CIRCLE && confirm.symbol.equals("×") && confirm.label.equals("X") && confirm.instruction.equals("Press"),"default Confirm shows the Cross cap");
  PromptLabels.Glyph left=PromptLabels.glyphFor("DODGE LEFT!",0,"");
  check(left.shape==PromptLabels.GlyphShape.STICK && left.symbol.equals("◀") && left.label.equals("Left stick") && left.instruction.equals("Move left"),"DirectionLeft shows the left stick arrow");
  PromptLabels.Glyph right=PromptLabels.glyphFor("DODGE RIGHT!",0,"");
  check(right.shape==PromptLabels.GlyphShape.STICK && right.symbol.equals("▶") && right.label.equals("Left stick") && right.instruction.equals("Move right"),"DirectionRight shows the right stick arrow");
  PromptLabels.Glyph hold=PromptLabels.glyphFor("HOLD, THEN RELEASE!",105,"R2");
  check(hold.shape==PromptLabels.GlyphShape.TRIGGER && hold.label.equals("R2") && hold.instruction.equals("Hold, then release") && hold.holdRelease,"default HoldRelease shows the R2 trigger with the hold-release mark");
  PromptLabels.Glyph remappedConfirm=PromptLabels.glyphFor("PRESS CONFIRM!",100,"Triangle");
  check(remappedConfirm.shape==PromptLabels.GlyphShape.FACE_CIRCLE && remappedConfirm.symbol.equals("△") && remappedConfirm.label.equals("Triangle"),"a remapped Confirm shows the Triangle cap, not Cross");
  PromptLabels.Glyph remappedDodge=PromptLabels.glyphFor("DODGE!",102,"L1");
  check(remappedDodge.shape==PromptLabels.GlyphShape.SHOULDER && remappedDodge.label.equals("L1"),"a remapped Dodge shows the L1 shoulder cap");
  PromptLabels.Glyph remappedHold=PromptLabels.glyphFor("HOLD, THEN RELEASE!",97,"Circle");
  check(remappedHold.shape==PromptLabels.GlyphShape.FACE_CIRCLE && remappedHold.symbol.equals("○") && remappedHold.holdRelease,"a remapped Charge keeps the hold-release mark on its new cap");
  PromptLabels.Glyph dpadConfirm=PromptLabels.glyphFor("PRESS CONFIRM!",19,"DPAD_UP");
  check(dpadConfirm.shape==PromptLabels.GlyphShape.DPAD && dpadConfirm.symbol.equals("▲"),"Confirm on the D-pad shows the D-pad cap");
  PromptLabels.Glyph mash=PromptLabels.glyphFor("MASH DODGE!",97,"Circle");
  check(mash.shape==PromptLabels.GlyphShape.FACE_CIRCLE && mash.instruction.equals("Mash") && mash.repeat==3,"Mash shows the Dodge cap with the repeat mark");
  check(confirm.text().equals("× X") && dodge.text().equals("○ Circle") && hold.text().equals("R2"),"glyph text carries symbol plus label, once for label-symbol caps");
  check(PromptLabels.glyphFor("BOGUS",96,"X")==null,"an unknown action has no glyph");
  check(PromptLabels.glyphFor(null,96,"X")==null,"a null action has no glyph");
  System.out.println("PromptLabels checks="+checks+" PASS");
 }
}

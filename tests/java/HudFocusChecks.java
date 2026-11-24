package com.ramentime.game.controllers;
/** Run directly on the host; verifies the single-surface focus policy
 * without Android mocks. Covers the map-replacement truth table, the
 * transient-prefix partition, the touch-hint gating, the Geno cue
 * suppression, and the disconnected-only opening line. The transient
 * prefixes mirror the native worldText JNI first lines; the native
 * text_focus suite pins those first lines and pins that the plain
 * guide never starts with one. */
public final class HudFocusChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Map replacement: only while exploring, unpaused, no live fight.
  check(HudFocus.mapReplacesBranch(false,false,true,true),"map replaces the guide while exploring");
  check(!HudFocus.mapReplacesBranch(true,false,true,true),"map does not replace the pause menu");
  check(!HudFocus.mapReplacesBranch(false,true,true,true),"map does not replace a live fight");
  check(!HudFocus.mapReplacesBranch(false,false,false,true),"map does not replace a modal or panel branch");
  check(!HudFocus.mapReplacesBranch(false,false,true,false),"closed map replaces nothing");
  check(!HudFocus.mapReplacesBranch(true,true,false,false),"all-suppressed combination replaces nothing");
  // Transient prefixes: all four world-branch transients.
  check(HudFocus.isTransientWorldText(HudFocus.GENO_LESSON_HEADER+"\nListen to Chef Geno."),"Geno lesson is transient");
  check(HudFocus.isTransientWorldText(HudFocus.GENO_LESSON_HEADER),"bare Geno title is transient");
  check(HudFocus.isTransientWorldText("CONVERSATION | Mara | #fff | started by P1\n[NEUTRAL] line"),"NPC chat is transient");
  check(HudFocus.isTransientWorldText("CONVERSATION"),"bare conversation title is transient");
  check(HudFocus.isTransientWorldText("TWO BOWLS, ONE WINTER | Canal District\nStory calendar: "),"winter arc one is transient");
  check(HudFocus.isTransientWorldText("TWO BOWLS, ANOTHER WINTER | Canal District\nStory calendar: "),"winter arc two is transient");
  check(HudFocus.isTransientWorldText("WORCESTER\nMarket\nNext: take the east gate."),"ambient banner is transient");
  check(!HudFocus.isTransientWorldText(""),"empty text is not transient");
  check(!HudFocus.isTransientWorldText(null),"null text is not transient");
  check(!HudFocus.isTransientWorldText("Next: Take the east gate to the Canal District."),"goal-first guide is plain");
  check(!HudFocus.isTransientWorldText("Day 2, 08:37\nStay together: the party travels as one."),"clock-first guide is plain");
  check(!HudFocus.isTransientWorldText("WALKING | Worcester Public Market\nLandmarks:"),"guide detail is plain");
  check(!HudFocus.isTransientWorldText("Stay together: the party travels as one."),"tether-first guide is plain");
  check(!HudFocus.isTransientWorldText("Press Square (Collect) to return to the Market."),"retreat-first guide is plain");
  check(!HudFocus.isTransientWorldText("WORCESTER"),"WORCESTER without the newline is not the ambient banner");
  check(!HudFocus.isTransientWorldText(HudFocus.GENO_LESSON_HEADER+"S"),"a longer title sharing the prefix is not the Geno branch");
  check(!HudFocus.isTransientWorldText("TWO BOWLS"),"winter title without the comma is not the winter branch");
  check(!HudFocus.isTransientWorldText("CONVERSATIONS"),"a longer word sharing the prefix is not the chat branch");
  check(!HudFocus.isTransientWorldText("x"+HudFocus.GENO_LESSON_HEADER),"transient prefix must lead the text");
  check(HudFocus.plainGuide("Next: take the gate."),"plainGuide is the negation for guide text");
  check(!HudFocus.plainGuide(HudFocus.GENO_LESSON_HEADER+"\nListen."),"plainGuide is the negation for transient text");
  check(HudFocus.plainGuide(null),"null text counts as plain (no transient owns it)");
  // Touch hints: plain guide only, every suppressor independently.
  check(HudFocus.touchHintsAllowed(false,false,true,true,false,"Next: take the gate."),"touch hints ride the plain guide");
  check(!HudFocus.touchHintsAllowed(true,false,true,true,false,"Next: take the gate."),"paused suppresses touch hints");
  check(!HudFocus.touchHintsAllowed(false,true,true,true,false,"Next: take the gate."),"live fight suppresses touch hints");
  check(!HudFocus.touchHintsAllowed(false,false,false,true,false,"Next: take the gate."),"controllers assigned suppresses touch hints");
  check(!HudFocus.touchHintsAllowed(false,false,true,false,false,"Next: take the gate."),"non-world branch suppresses touch hints");
  check(!HudFocus.touchHintsAllowed(false,false,true,true,true,"Next: take the gate."),"open map suppresses touch hints");
  check(!HudFocus.touchHintsAllowed(false,false,true,true,false,HudFocus.GENO_LESSON_HEADER+"\nListen."),"Geno lesson suppresses touch hints");
  check(!HudFocus.touchHintsAllowed(false,false,true,true,false,"CONVERSATION | Mara"),"NPC chat suppresses touch hints");
  check(!HudFocus.touchHintsAllowed(false,false,true,true,false,"TWO BOWLS, ONE WINTER | Canal"),"winter modal suppresses touch hints");
  check(!HudFocus.touchHintsAllowed(false,false,true,true,false,"WORCESTER\nMarket"),"ambient banner suppresses touch hints");
  // Geno lesson detection: exact first line only.
  check(HudFocus.isGenoLesson(HudFocus.GENO_LESSON_HEADER+"\nPRESS CONFIRM!"),"armed Geno prompt is a Geno lesson");
  check(HudFocus.isGenoLesson(HudFocus.GENO_LESSON_HEADER),"bare Geno title is a Geno lesson");
  check(!HudFocus.isGenoLesson(""),"empty display is not a Geno lesson");
  check(!HudFocus.isGenoLesson(null),"null display is not a Geno lesson");
  check(!HudFocus.isGenoLesson("PHOENIX FLOWER"),"transition title is not a Geno lesson");
  check(!HudFocus.isGenoLesson("THE GOLDEN CHICKEN\nPRESS CONFIRM!"),"fight prompt is not a Geno lesson");
  check(!HudFocus.isGenoLesson(HudFocus.GENO_LESSON_HEADER+"S\nPRESS CONFIRM!"),"longer title is not a Geno lesson");
  check(!HudFocus.isGenoLesson("\n"+HudFocus.GENO_LESSON_HEADER),"Geno title on the second line is not a Geno lesson");
  check(!HudFocus.isGenoLesson(HudFocus.GENO_LESSON_HEADER+" \nPRESS CONFIRM!"),"trailing space breaks the exact title match");
  // Cue gating: live prompt shows unless paused or Geno-owned.
  check(HudFocus.cueShown(false,true,"TITLE\nDODGE!"),"live prompt shows the cue");
  check(!HudFocus.cueShown(true,true,"TITLE\nDODGE!"),"paused hides the cue");
  check(!HudFocus.cueShown(false,false,"TITLE\nDODGE!"),"non-live display hides the cue");
  check(!HudFocus.cueShown(false,true,HudFocus.GENO_LESSON_HEADER+"\nPRESS CONFIRM!"),"Geno prompt hides the cue");
  check(HudFocus.cueShown(false,true,HudFocus.GENO_LESSON_HEADER+"S\nPRESS CONFIRM!"),"non-Geno title shows the cue");
  // Disconnected line: present + disconnected only, slot order, fight token form.
  check(HudFocus.disconnectedLine(0,new boolean[12]).equals(""),"no presence names nobody");
  check(HudFocus.disconnectedLine(4095,new boolean[]{true,true,true,true,true,true,true,true,true,true,true,true}).equals(""),"all connected names nobody");
  check(HudFocus.disconnectedLine(1,new boolean[12]).equals("P1 DISCONNECTED"),"lone disconnected player is named");
  check(HudFocus.disconnectedLine(5,new boolean[]{false,true,false,false,false,false,false,false,false,false,false,false}).equals("P1 DISCONNECTED · P3 DISCONNECTED"),"two disconnected players join in slot order");
  check(HudFocus.disconnectedLine(4095,new boolean[12]).equals("P1 DISCONNECTED · P2 DISCONNECTED · P3 DISCONNECTED · P4 DISCONNECTED · P5 DISCONNECTED · P6 DISCONNECTED · P7 DISCONNECTED · P8 DISCONNECTED · P9 DISCONNECTED · P10 DISCONNECTED · P11 DISCONNECTED · P12 DISCONNECTED"),"all twelve disconnected join in slot order");
  check(HudFocus.disconnectedLine(2,new boolean[12]).equals("P2 DISCONNECTED"),"absent players are skipped even when flagged disconnected");
  check(HudFocus.disconnectedLine(3,new boolean[]{true,false,true,true,true,true,true,true,true,true,true,true}).equals("P2 DISCONNECTED"),"connected players are skipped");
  check(HudFocus.disconnectedLine(4095,null).equals(""),"null flags name nobody");
  check(HudFocus.disconnectedLine(4096,new boolean[12]).equals(""),"bits above the roster are ignored");
  // World label (DEV-131): the world HUD appends the same disconnected
  // line the opening branch appends; with no disconnects it is exactly
  // the world content.
  check(HudFocus.worldLabel("Next: take the gate.",0,new boolean[12]).equals("Next: take the gate."),"world label is unchanged with no presence");
  check(HudFocus.worldLabel("Next: take the gate.",1,new boolean[]{true,true,true,true,true,true,true,true,true,true,true,true}).equals("Next: take the gate."),"world label is unchanged when the present player is connected");
  check(HudFocus.worldLabel("Next: take the gate.",1,new boolean[12]).equals("Next: take the gate.\nP1 DISCONNECTED"),"world label appends the token for a dropped player");
  check(HudFocus.worldLabel("Next: take the gate.",5,new boolean[]{false,true,false,false,false,false,false,false,false,false,false,false}).equals("Next: take the gate.\nP1 DISCONNECTED · P3 DISCONNECTED"),"world label joins two dropped players in slot order");
  check(HudFocus.worldLabel("Next: take the gate.",4095,null).equals("Next: take the gate."),"world label with null flags is unchanged");
  System.out.println("HudFocusChecks: "+checks+" checks passed");
 }
}

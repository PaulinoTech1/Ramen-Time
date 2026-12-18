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
  // Disconnected derivation (DEV-131): a reserved identity with no
  // device is disconnected. A touch-only P1 holds no identity, so
  // touch play alone never reads as a disconnect; a pad-joined slot
  // whose pad dropped stays disconnected while touch fallback
  // carries input. Reconnect, repeated disconnect, and release are
  // one state sequence with no bookkeeping to stick.
  check(!HudFocus.disconnected(null,-1),"touch-only slot is not disconnected");
  check(HudFocus.disconnected("pad",-1),"reserved slot with no device is disconnected");
  check(!HudFocus.disconnected("pad",7),"reserved slot with a device is connected");
  String[] ids=new String[12]; int[] devs=new int[12]; java.util.Arrays.fill(devs,-1);
  check(HudFocus.disconnectedLine(ids,devs).equals(""),"no reserved identities name nobody");
  ids[0]="pad0"; check(HudFocus.disconnectedLine(ids,devs).equals("P1 DISCONNECTED"),"lone dropped pad is named");
  devs[0]=7; check(HudFocus.disconnectedLine(ids,devs).equals(""),"reconnect clears the token");
  devs[0]=-1; check(HudFocus.disconnectedLine(ids,devs).equals("P1 DISCONNECTED"),"repeated disconnect names the slot again");
  ids[0]=null; check(HudFocus.disconnectedLine(ids,devs).equals(""),"released slot names nobody");
  ids[0]="pad0"; ids[2]="pad2"; devs[1]=9; ids[1]="pad1";
  check(HudFocus.disconnectedLine(ids,devs).equals("P1 DISCONNECTED · P3 DISCONNECTED"),"two dropped pads join in slot order, connected slot skipped");
  for(int i=0;i<12;i++) { ids[i]="pad"+i; devs[i]=-1; }
  check(HudFocus.disconnectedLine(ids,devs).equals("P1 DISCONNECTED · P2 DISCONNECTED · P3 DISCONNECTED · P4 DISCONNECTED · P5 DISCONNECTED · P6 DISCONNECTED · P7 DISCONNECTED · P8 DISCONNECTED · P9 DISCONNECTED · P10 DISCONNECTED · P11 DISCONNECTED · P12 DISCONNECTED"),"all twelve dropped pads join in slot order");
  check(HudFocus.disconnectedLine(null,devs).equals(""),"null identities name nobody");
  check(HudFocus.disconnectedLine(ids,null).equals(""),"null devices name nobody");
  check(HudFocus.disconnectedLine(new String[]{"pad"},new int[]{-1,5}).equals("P1 DISCONNECTED"),"short arrays name only their slots");
  // Placement (DEV-131 regression): the token is the first body line,
  // directly under the title, never after the guide detail where the
  // scrollable card folds it off glass.
  String guide="Next: take the gate.\nWALKING | Worcester Public Market\nLandmarks: Market Square.\nP1 June walking";
  check(HudFocus.withDisconnected(guide,new String[12],devs).equals(guide),"guide is unchanged with no disconnects");
  String[] solo=new String[12]; solo[0]="pad0";
  check(HudFocus.withDisconnected(guide,solo,devs).equals("Next: take the gate.\nP1 DISCONNECTED\nWALKING | Worcester Public Market\nLandmarks: Market Square.\nP1 June walking"),"token rides under the title, before the guide detail");
  check(HudFocus.withDisconnected("Next: take the gate.",solo,devs).equals("Next: take the gate.\nP1 DISCONNECTED"),"single-line text gains the token as its body");
  check(HudFocus.withDisconnected("",solo,devs).equals("\nP1 DISCONNECTED"),"empty text carries the token as its body");
  check(HudFocus.withDisconnected(null,solo,devs)==null,"null text stays null");
  devs[0]=3; check(HudFocus.withDisconnected(guide,solo,devs).equals(guide),"reconnected guide drops the token");
  // Refused RAMEN COUNTER reason (2026-12-18) rides under the title too.
  check(HudFocus.underTitle(guide,"Return to the Market first.").equals("Next: take the gate.\nReturn to the Market first.\nWALKING | Worcester Public Market\nLandmarks: Market Square.\nP1 June walking"),"refusal line rides under the title");
  check(HudFocus.underTitle(guide,"").equals(guide) && HudFocus.underTitle(guide,null).equals(guide),"no refusal leaves the guide unchanged");
  check(HudFocus.underTitle("[[XP_POPUP]]+25 XP[[/XP_POPUP]]\nNext: go.\nbody","Close the chat first.").equals("[[XP_POPUP]]+25 XP[[/XP_POPUP]]\nNext: go.\nClose the chat first.\nbody"),"refusal line skips the XP pop-up block");
  System.out.println("HudFocusChecks: "+checks+" checks passed");
 }
}

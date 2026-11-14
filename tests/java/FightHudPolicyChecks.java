package com.ramentime.game.controllers;
/** Run directly on the host; verifies the live-fight HUD policy without
 * Android mocks. Covers the QTE-prompt partition (the six live actions
 * are cued, never bodied; transition titles and outcomes stay in the
 * body), the 40% height cap arithmetic, and compact party rows. The
 * six live actions mirror QteSequence::promptText natively; the two
 * outcomes mirror voiceIsQtePromptLine's extra members. If either
 * native set changes shape, the native fight_hud suite fails loudly
 * rather than this probe drifting silently. */
public final class FightHudPolicyChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // isLiveQtePrompt: all six live actions, in every display shape.
  String[] actions={"PRESS CONFIRM!","DODGE!","DODGE LEFT!","DODGE RIGHT!","HOLD, THEN RELEASE!","MASH DODGE!"};
  for(String action:actions) {
   check(FightHudPolicy.isLiveQtePrompt("TITLE\n"+action),"live prompt: "+action);
   check(FightHudPolicy.isLiveQtePrompt("TITLE\n"+action+"\n1.0"),"live prompt with seconds: "+action);
   check(FightHudPolicy.isLiveQtePrompt("TITLE\n"+action+"\n1.0\nP1 WAIT P2 WAIT"),"live prompt with status: "+action);
   check(FightHudPolicy.isLiveQtePrompt("TITLE\n"+action+"\n"),"live prompt with trailing newline: "+action);
   check(FightHudPolicy.isLiveQtePrompt("THE RAIL CONDUCTOR CHECKS THE TIMETABLE\n"+action),"live prompt with a long title: "+action);
  }
  // Not live prompts: transition titles, outcomes, malformed text.
  check(!FightHudPolicy.isLiveQtePrompt("PHOENIX FLOWER"),"single-line transition title is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("POLTRIUMPH"),"single-line transition title is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\nSTRUCK!\n\nP1 HIT"),"STRUCK! outcome stays in the body");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\nDODGED!\n\nP1 SAFE"),"DODGED! outcome stays in the body");
  check(!FightHudPolicy.isLiveQtePrompt(""),"empty text is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt(null),"null text is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("\n"),"bare newline is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("DODGE!"),"action without a title line is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\n"),"empty action line is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\n\nP1 WAIT"),"empty action line with a status line is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\ndodge!"),"lowercase action is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\nDODGE! "), "trailing space breaks the exact action match");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\n DODGE!"),"leading space breaks the exact action match");
  check(!FightHudPolicy.isLiveQtePrompt("DODGE!\n1.0"),"action on the title line is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\n1.0\nDODGE!"),"action on the third line is not a live prompt");
  check(!FightHudPolicy.isLiveQtePrompt("TITLE\nPRESS CONFIRM"),"action without the bang is not a live prompt");
  // Cap arithmetic: 40% of the screen height, never below 1px.
  check(FightHudPolicy.COMBAT_CAP_FRACTION==0.40f,"the cap fraction is 40%");
  check(FightHudPolicy.combatCapPx(1080)==432,"1080px screen caps at 432px");
  check(FightHudPolicy.combatCapPx(443)==177,"443dp-tall landscape caps at 177dp");
  check(FightHudPolicy.combatCapPx(986)==394,"986dp-tall portrait caps at 394dp");
  check(FightHudPolicy.combatCapPx(0)==1,"zero height still yields a 1px cap");
  check(FightHudPolicy.combatCapPx(-50)==1,"negative height still yields a 1px cap");
  check(FightHudPolicy.combatCapPx(1)==1,"1px height yields a 1px cap");
  check(FightHudPolicy.combatCapPx(10)==4,"10px height caps at 4px");
  // Clamp: short content keeps its height, tall content is capped.
  check(FightHudPolicy.clampHeight(100,432)==100,"short content keeps its height");
  check(FightHudPolicy.clampHeight(500,432)==432,"tall content is capped");
  check(FightHudPolicy.clampHeight(432,432)==432,"content exactly at the cap is unchanged");
  check(FightHudPolicy.clampHeight(0,432)==0,"empty content measures zero");
  check(FightHudPolicy.clampHeight(-5,432)==0,"negative content clamps to zero");
  check(FightHudPolicy.clampHeight(100,0)==0,"zero cap yields zero height");
  // Compact rows: combat at every count, elsewhere only above four.
  for(int n=0;n<=12;n++) check(FightHudPolicy.compactRows(true,n),"combat rows are compact at "+n+" players");
  check(!FightHudPolicy.compactRows(false,0),"zero rows are roomy outside combat");
  check(!FightHudPolicy.compactRows(false,1),"one row is roomy outside combat");
  check(!FightHudPolicy.compactRows(false,4),"four rows are roomy outside combat");
  check(FightHudPolicy.compactRows(false,5),"five rows are compact outside combat");
  check(FightHudPolicy.compactRows(false,12),"twelve rows are compact outside combat");
  System.out.println("FightHudPolicyChecks: "+checks+" checks passed");
 }
}

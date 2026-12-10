package com.ramentime.game.controllers;
/** Run directly on the host; verifies the live-fight HUD policy without
 * Android mocks. Covers the QTE-prompt partition (the six live actions
 * are cued, never bodied; transition titles and outcomes stay in the
 * body), the 40% height cap arithmetic, compact party rows, the
 * composition priority order, the phase-count table, and the beats
 * skip token. The six live actions mirror QteSequence::promptText
 * natively; the two outcomes mirror voiceIsQtePromptLine's extra
 * members; the skip token mirrors transitionBeatDisplay. If any
 * native set changes shape, the native suites fail loudly rather
 * than this probe drifting silently: the phase_stage_display
 * suite pins the token, and the fight_hud suite pins the
 * actions/outcomes. */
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
  // Cap arithmetic: 30% of the screen height (Pixel cert D7 boss-fight
  // strip, down from 40%), never below 1px.
  check(FightHudPolicy.COMBAT_CAP_FRACTION==0.30f,"the cap fraction is 30%");
  check(FightHudPolicy.combatCapPx(1080)==324,"1080px screen caps at 324px");
  check(FightHudPolicy.combatCapPx(443)==133,"443dp-tall landscape caps at 133dp");
  check(FightHudPolicy.combatCapPx(986)==296,"986dp-tall portrait caps at 296dp");
  check(FightHudPolicy.combatCapPx(0)==1,"zero height still yields a 1px cap");
  check(FightHudPolicy.combatCapPx(-50)==1,"negative height still yields a 1px cap");
  check(FightHudPolicy.combatCapPx(1)==1,"1px height yields a 1px cap");
  check(FightHudPolicy.combatCapPx(10)==3,"10px height caps at 3px");
  // Clamp: short content keeps its height, tall content is capped.
  check(FightHudPolicy.clampHeight(100,432)==100,"short content keeps its height");
  check(FightHudPolicy.clampHeight(500,432)==432,"tall content is capped");
  check(FightHudPolicy.clampHeight(432,432)==432,"content exactly at the cap is unchanged");
  check(FightHudPolicy.clampHeight(0,432)==0,"empty content measures zero");
  check(FightHudPolicy.clampHeight(-5,432)==0,"negative content clamps to zero");
  check(FightHudPolicy.clampHeight(100,0)==0,"zero cap yields zero height");

  // Fight-HUD width (Boss directive 2026-11-26): the live-fight card
  // spreads to a 640dp cap so fight text wraps less and intrudes
  // less into the playable space; margins still bound narrow
  // windows. At the 13sp body size the 420dp card fits ~61 chars
  // per body line (400dp inner); the 640dp card fits ~94 (620dp
  // inner), so the 228-char twelve-player worst case drops from
  // four party lines to three and the 192-char typical case from
  // four to three, while one- and four-player lines stay one line.
  // Pixel cert D7 (2026-12-07): the boss-fight strip widens the cap to
  // 960dp (~143 chars per line), so the twelve-player worst case wraps
  // to two lines and the strip fits the lower 30% height cap.
  check(FightHudPolicy.COMBAT_WIDTH_DP==960,"the live-fight width cap is 960dp");
  check(FightHudPolicy.combatWidthPx(986,1f,12)==960,"a 986dp landscape window caps the fight card at 960dp");
  check(FightHudPolicy.combatWidthPx(2404,2.4375f,29)==2340,"a Pixel-density landscape window caps at 960dp in pixels");
  check(FightHudPolicy.combatWidthPx(500,1f,12)==476,"a narrow window is bounded by its margins");
  check(FightHudPolicy.combatWidthPx(420,1f,12)==396,"a 420dp window keeps the old inner width");
  check(FightHudPolicy.combatWidthPx(20,1f,12)==1,"a window narrower than its margins still yields 1px");
  check(FightHudPolicy.combatWidthPx(0,1f,12)==1,"zero width still yields 1px");
  check(FightHudPolicy.combatWidthPx(986,0f,12)==1,"zero density still yields 1px");
  check(FightHudPolicy.combatWidthPx(2404,2.4375f,29,1.3f)==2346,"fontScale 1.3 scales the fight width cap until the margins bound it");
  check(FightHudPolicy.combatWidthPx(2404,2.4375f,29,0.85f)==2340,"fontScale below 1 never narrows the fight card");
  check(FightHudPolicy.combatWidthPx(986,1f,12,1.3f)==962,"fontScale scaling still respects the screen margins");
  // Compact rows: combat at every count, elsewhere only above four.
  for(int n=0;n<=12;n++) check(FightHudPolicy.compactRows(true,n),"combat rows are compact at "+n+" players");
  check(!FightHudPolicy.compactRows(false,0),"zero rows are roomy outside combat");
  check(!FightHudPolicy.compactRows(false,1),"one row is roomy outside combat");
  check(!FightHudPolicy.compactRows(false,4),"four rows are roomy outside combat");
  check(FightHudPolicy.compactRows(false,5),"five rows are compact outside combat");
  check(FightHudPolicy.compactRows(false,12),"twelve rows are compact outside combat");
  // Compact party line (HUD reformat): one token per present player.
  check(FightHudPolicy.liveFightText(false,true,0),"live fight composes the compact line");
  check(FightHudPolicy.liveFightText(false,true,3),"other outcomes do not exclude the compact line");
  check(!FightHudPolicy.liveFightText(true,true,0),"paused composes no compact line");
  check(!FightHudPolicy.liveFightText(false,false,0),"inactive fight composes no compact line");
  check(!FightHudPolicy.liveFightText(false,true,1),"victory keeps the full rows");
  check(!FightHudPolicy.liveFightText(false,true,2),"defeat keeps the full rows");
  check(!FightHudPolicy.liveFightText(true,false,1),"paused inactive result keeps the full rows");
  check(FightHudPolicy.partyToken(0,100,12,false,0,24).equals("P1 100 E12/24"),"healthy token shows P-number, HP, and eggs");
  check(FightHudPolicy.partyToken(11,400,3,false,0,24).equals("P12 400 E3/24"),"twelfth slot labels P12");
  check(FightHudPolicy.partyToken(2,0,5,false,0,24).equals("P3 DOWN"),"zero HP reads DOWN");
  check(FightHudPolicy.partyToken(2,-4,5,false,0,24).equals("P3 DOWN"),"negative HP reads DOWN");
  check(FightHudPolicy.partyToken(4,87,9,true,0,24).equals("P5 DISCONNECTED"),"disconnected reads DISCONNECTED");
  check(FightHudPolicy.partyToken(4,0,9,true,0,24).equals("P5 DOWN"),"DOWN wins over DISCONNECTED");
  check(FightHudPolicy.partyToken(5,64,0,false,0,24).equals("P6 64 NO EGGS"),"zero eggs appends NO EGGS");
  check(FightHudPolicy.partyToken(5,64,-1,false,0,24).equals("P6 64 NO EGGS"),"negative eggs appends NO EGGS");
  check(FightHudPolicy.partyToken(5,64,1,false,0,24).equals("P6 64 E1/24"),"one egg shows its count");
  check(FightHudPolicy.partyToken(5,0,0,false,0,24).equals("P6 DOWN"),"down with zero eggs reads DOWN only");
  check(FightHudPolicy.partyToken(5,64,0,true,0,24).equals("P6 DISCONNECTED"),"disconnected hides the egg flag");
  check(FightHudPolicy.partyToken(0,1,0,false,0,24).equals("P1 1! NO EGGS"),"one HP shows its number with the low marker");
  // Stage B: fresh pickup deltas, the regional cap, defensive clamps.
  check(FightHudPolicy.partyToken(0,100,12,false,3,24).equals("P1 100 E12/24 +3"),"a fresh pickup appends its delta");
  check(FightHudPolicy.partyToken(0,100,24,false,1,24).equals("P1 100 E24/24 +1"),"a cap-clipped pickup shows the actual delta");
  check(FightHudPolicy.partyToken(0,100,6,false,1,8).equals("P1 100 E6/8 +1"),"the regional cap reads 8");
  check(FightHudPolicy.partyToken(0,100,8,false,0,8).equals("P1 100 E8/8"),"full regional eggs show the cap");
  check(FightHudPolicy.partyToken(0,100,12,false,0,8).equals("P1 100 E12"),"the 12-egg regional start above the cap shows no cap (device: E12/8)");
  check(FightHudPolicy.partyToken(0,100,9,false,0,8).equals("P1 100 E9"),"one above the cap still shows no cap");
  check(FightHudPolicy.partyToken(0,100,12,false,0,24).equals("P1 100 E12/24"),"a stale pickup shows no delta");
  check(FightHudPolicy.partyToken(0,100,12,false,-2,24).equals("P1 100 E12/24"),"a negative delta shows no delta");
  check(FightHudPolicy.partyToken(0,100,12,false,3,0).equals("P1 100 E12/1 +3"),"a zero cap clamps to one");
  check(FightHudPolicy.partyToken(2,0,5,false,3,24).equals("P3 DOWN"),"DOWN hides a stale delta");
  check(FightHudPolicy.partyToken(4,87,9,true,3,24).equals("P5 DISCONNECTED"),"DISCONNECTED hides a stale delta");
  // Join: slot order, separator, empty set, count bound.
  check(FightHudPolicy.partyLine(new String[0],0).equals(""),"no present players compose no line");
  check(FightHudPolicy.partyLine(new String[]{"P1 100"},1).equals("P1 100"),"one token stands alone");
  check(FightHudPolicy.partyLine(new String[]{"P1 100","P2 87","P3 DOWN"},3).equals("P1 100 · P2 87 · P3 DOWN"),"tokens join in slot order");
  check(FightHudPolicy.partyLine(new String[]{"P1 100","P2 87"},1).equals("P1 100"),"count bounds the join");
  check(FightHudPolicy.partyLine(new String[]{"P1 100"},5).equals("P1 100"),"count past the array stops at the array");
  // The composed line is body text, never a party row: GameHudView
  // bodies it (no row views, no party block) during live fights.
  String composed=FightHudPolicy.partyLine(new String[]{"P1 100","P2 87","P3 DOWN","P4 64 NO EGGS","P5 DISCONNECTED"},5);
  check(!HudText.partyLine(composed),"the compact line is not a party-row line");
  // Character budget: the longest token is a healthy player at the
  // cap with a fresh delta; the twelve-player worst case wraps to
  // four body lines at ~61 chars per line (13sp in 400dp: the
  // live-fight HUD widened from 360dp to 420dp for the 12-player
  // visual fix, device finding 2026-11-24 — at 340dp the worst case
  // wrapped to five lines and its fifth line, carrying P12's egg
  // count, fell below the 40% cap with the scroll pinned to the
  // top), the typical case to four, and the four-player line to
  // one. The twelve-player block is 161dp typical and worst-case,
  // still under the 177dp cap; a typical case plus a revive prompt
  // reaches the cap and scrolls, which is the cap's designed
  // behavior (the title and boss bar stay visible; the scroll pins
  // to top).
  check(FightHudPolicy.partyToken(11,400,24,false,3,24).length()==17,"the longest token is seventeen chars");
  String[] worst=new String[12]; for(int i=0;i<12;i++) worst[i]=FightHudPolicy.partyToken(i,400,24,false,3,24);
  check(FightHudPolicy.partyLine(worst,12).length()==228,"the twelve-player worst case is 228 chars");
  String[] typical=new String[12]; for(int i=0;i<12;i++) typical[i]=FightHudPolicy.partyToken(i,100,12,false,0,24);
  check(FightHudPolicy.partyLine(typical,12).length()==192,"the twelve-player typical case is 192 chars");
  String[] four=new String[4]; for(int i=0;i<4;i++) four[i]=FightHudPolicy.partyToken(i,100,12,false,0,24);
  check(FightHudPolicy.partyLine(four,4).length()==61,"the four-player line is 61 chars and fits one body line");
  // Boss Suite timer (Batch S1): ticks to M:SS.cc, truncated, the
  // shared core pin set plus the Java-only edges (599999 and the
  // negative clamp); native alone pins 1000000.
  check(FightHudPolicy.suiteTime(0).equals("0:00.00"),"zero ticks formats zero");
  check(FightHudPolicy.suiteTime(30).equals("0:00.50"),"thirty ticks formats half a second");
  check(FightHudPolicy.suiteTime(59).equals("0:00.98"),"fifty-nine ticks truncates to .98");
  check(FightHudPolicy.suiteTime(60).equals("0:01.00"),"sixty ticks formats one second");
  check(FightHudPolicy.suiteTime(90).equals("0:01.50"),"ninety ticks formats one and a half seconds");
  check(FightHudPolicy.suiteTime(3599).equals("0:59.98"),"3599 ticks truncates to 59.98");
  check(FightHudPolicy.suiteTime(3600).equals("1:00.00"),"3600 ticks formats one minute");
  check(FightHudPolicy.suiteTime(3661).equals("1:01.01"),"3661 ticks formats 1:01.01");
  check(FightHudPolicy.suiteTime(60000).equals("16:40.00"),"60000 ticks formats 16:40.00");
  check(FightHudPolicy.suiteTime(599999).equals("166:39.98"),"599999 ticks formats below the snapshot wrap boundary");
  check(FightHudPolicy.suiteTime(-1).equals("0:00.00"),"negative ticks clamp to zero");
  check(FightHudPolicy.suiteTime(-600).equals("0:00.00"),"large negative ticks clamp to zero");
  // Priority order (Batch P2, A10): boss, party, prompts, transient.
  // The order is the priority: the cap scrolls top-pinned, so the
  // transient section drops first and the boss section never drops.
  check(FightHudPolicy.composeFightHud("B\n","P\n","R\n","T\n").equals("B\nP\nR\nT\n"),"all four sections compose in priority order");
  check(FightHudPolicy.composeFightHud("B\n","","R\n","T\n").equals("B\nR\nT\n"),"an empty party section leaves no gap");
  check(FightHudPolicy.composeFightHud("B\n","P\n","","").equals("B\nP\n"),"empty trailing sections leave no gap");
  check(FightHudPolicy.composeFightHud("","","","").equals(""),"all empty sections compose empty");
  check(FightHudPolicy.composeFightHud(null,null,null,null).equals(""),"null sections compose empty");
  check(FightHudPolicy.composeFightHud("B\n",null,"R\n",null).equals("B\nR\n"),"null sections read as empty");
  String ordered=FightHudPolicy.composeFightHud("BOSS\n","PARTY\n","PROMPT\n","TRANSIENT\n");
  check(ordered.indexOf("BOSS")<ordered.indexOf("PARTY") && ordered.indexOf("PARTY")<ordered.indexOf("PROMPT") && ordered.indexOf("PROMPT")<ordered.indexOf("TRANSIENT"),"the boss line reads first and the transient line last");
  // Phase/stage table (Batch P2, A10): the single home the campaign
  // HUD reads. Totals mirror the encounter definitions, pinned
  // natively per boss; the names mirror the registry display names.
  check(FightHudPolicy.phaseLine(false,"",1).equals("Phase 1 of 3"),"the opening fight reads phase 1 of 3");
  check(FightHudPolicy.phaseLine(false,"",2).equals("Phase 2 of 3"),"the opening fight reads phase 2 of 3");
  check(FightHudPolicy.phaseLine(false,"",3).equals("Phase 3 of 3"),"the opening fight reads phase 3 of 3");
  check(FightHudPolicy.phaseLine(false,null,2).equals("Phase 2 of 3"),"the opening fight ignores the boss name");
  check(FightHudPolicy.phaseLine(true,"The Golden Chicken",1).equals("Phase 1 of 3"),"the Golden rematch reads phase 1 of 3");
  check(FightHudPolicy.phaseLine(true,"The Golden Chicken",2).equals("Phase 2 of 3"),"the Golden rematch reads phase 2 of 3");
  check(FightHudPolicy.phaseLine(true,"The Golden Chicken",3).equals("Phase 3 of 3"),"the Golden rematch reads phase 3 of 3");
  check(FightHudPolicy.phaseLine(true,"The Susano Chicken",1).equals("Stage 1 of 5"),"Susano reads stage 1 of 5");
  check(FightHudPolicy.phaseLine(true,"The Susano Chicken",3).equals("Stage 3 of 5"),"Susano reads stage 3 of 5");
  check(FightHudPolicy.phaseLine(true,"The Susano Chicken",5).equals("Stage 5 of 5"),"Susano reads stage 5 of 5");
  check(FightHudPolicy.phaseLine(true,"The Kettle Warden",0).equals(""),"a one-pool boss serves no phase line");
  check(FightHudPolicy.phaseLine(true,"The Kettle Warden",1).equals(""),"a one-pool boss serves no line even with a positive slot value");
  check(FightHudPolicy.phaseLine(true,"The Truffle Tyrant",0).equals(""),"a pig serves no phase line");
  check(FightHudPolicy.phaseLine(true,"Bogus",2).equals(""),"an unknown boss name serves no line");
  check(FightHudPolicy.phaseLine(true,null,2).equals(""),"a null boss name serves no line");
  check(FightHudPolicy.phaseLine(true,"The Golden Chicken",0).equals(""),"a zero slot value serves no line");
  check(FightHudPolicy.phaseLine(true,"The Golden Chicken",-1).equals(""),"a negative slot value serves no line");
  check(FightHudPolicy.phaseLine(true,"The Golden Chicken",4).equals("Phase 4 of 3"),"a value above the total reads raw, never clamped");
  check(FightHudPolicy.phaseLine(true,"The Susano Chicken",6).equals("Stage 6 of 5"),"a stage above the total reads raw, never clamped");
  check(!HudText.partyLine(FightHudPolicy.phaseLine(false,"",2)),"the phase line is body text, never a party row");
  check(!HudText.partyLine(FightHudPolicy.phaseLine(true,"The Susano Chicken",3)),"the stage line is body text, never a party row");
  // Beats skip token (Batch P2, A10): title plus token, never a live
  // prompt, never displayed raw. The token literal is shared with
  // transitionBeatDisplay; both sides pin it.
  check(FightHudPolicy.BEAT_SKIP_TOKEN.equals("SKIPPABLE"),"the skip token is SKIPPABLE");
  check(FightHudPolicy.isBeatSkipText("PHOENIX FLOWER\nSKIPPABLE"),"the P1 to P2 beats text carries the token");
  check(FightHudPolicy.isBeatSkipText("POLTRIUMPH\nSKIPPABLE"),"the P2 to P3 beats text carries the token");
  check(!FightHudPolicy.isBeatSkipText("PHOENIX FLOWER"),"a single-line title carries no token");
  check(!FightHudPolicy.isBeatSkipText("TITLE\nDODGE!"),"a live QTE prompt carries no token");
  check(!FightHudPolicy.isBeatSkipText("TITLE\nSTRUCK!"),"an outcome carries no token");
  check(!FightHudPolicy.isBeatSkipText(""),"empty text carries no token");
  check(!FightHudPolicy.isBeatSkipText(null),"null text carries no token");
  check(!FightHudPolicy.isBeatSkipText("TITLE\nskippable"),"a lowercase token does not match");
  check(!FightHudPolicy.isBeatSkipText("TITLE\nSKIPPABLE "), "a trailing space breaks the token match");
  check(!FightHudPolicy.isLiveQtePrompt("PHOENIX FLOWER\nSKIPPABLE"),"beats text is not a live QTE prompt, so the cue stays hidden");
  check(!FightHudPolicy.isLiveQtePrompt("POLTRIUMPH\nSKIPPABLE"),"beats text is not a live QTE prompt, so the cue stays hidden");
  check(FightHudPolicy.beatTitle("PHOENIX FLOWER\nSKIPPABLE").equals("PHOENIX FLOWER"),"the beats title strips the token");
  check(FightHudPolicy.beatTitle("POLTRIUMPH\nSKIPPABLE").equals("POLTRIUMPH"),"the beats title strips the token");
  check(FightHudPolicy.beatTitle("TITLE\nDODGE!").equals(""),"a non-beats text has no beats title");
  check(FightHudPolicy.beatTitle(null).equals(""),"null text has no beats title");
  check(FightHudPolicy.skipLine("L2").equals("Press L2 to skip"),"the skip line names the Explore binding");
  check(FightHudPolicy.skipLine("X").equals("Press X to skip"),"the skip line follows a remapped binding");
  check(!HudText.partyLine(FightHudPolicy.skipLine("L2")),"the skip line is body text, never a party row");
  // Fight readability pass 2 (2026-12-09): low HP reads by symbol in
  // the party line, matching the 3D diamond threshold (35 HP,
  // kPlayerHealthLowThreshold); boss status states the percent; the
  // enrage state is named in text where the mechanics have one.
  check(FightHudPolicy.partyToken(2,34,5,false,0,24).equals("P3 34! E5/24"),"34 HP carries the low marker");
  check(FightHudPolicy.partyToken(2,35,5,false,0,24).equals("P3 35 E5/24"),"35 HP is not low, no marker");
  check(FightHudPolicy.partyToken(2,20,0,false,0,24).equals("P3 20! NO EGGS"),"low marker rides the NO EGGS token");
  check(FightHudPolicy.companionToken("Theo",20).equals("Theo(NPC) 20!"),"companion low HP carries the marker");
  check(FightHudPolicy.companionToken("Theo",80).equals("Theo(NPC) 80"),"companion healthy HP is bare");
  check(FightHudPolicy.companionToken("Wren",0).equals("Wren(NPC) DOWN"),"companion down reads DOWN");
  check(FightHudPolicy.bossStatusText(null,600,600).equals("Boss     600 / 600 (100%)"),"full boss status states 100 percent");
  check(FightHudPolicy.bossStatusText(null,342,600).equals("Boss     342 / 600 (57%)"),"boss status states the percent");
  check(FightHudPolicy.bossStatusText("II",150,600).equals("Phase II     150 / 600 (25%)"),"phase boss status states the percent");
  check(FightHudPolicy.bossStatusText(null,1,600).equals("Boss     1 / 600 (1%)"),"a living boss never reads 0 percent");
  check(FightHudPolicy.bossStatusText(null,0,600).equals("Boss     0 / 600 (0%)"),"a defeated boss reads 0 percent");
  check(FightHudPolicy.enraged(false,"",150,600,1),"opening Golden enrages at a quarter HP");
  check(!FightHudPolicy.enraged(false,"",151,600,1),"opening Golden is calm above a quarter HP");
  check(FightHudPolicy.enraged(true,"The Golden Chicken",300,1200,2),"rematch Golden enrages at a quarter of the scaled pool");
  check(!FightHudPolicy.enraged(true,"Kettle Warden",100,600,1),"a regional boss at low HP is not labelled enraged");
  check(FightHudPolicy.enraged(true,"The Susano Chicken",400,600,5),"Susano stage 5 fights enraged");
  check(!FightHudPolicy.enraged(true,"The Susano Chicken",400,600,4),"Susano stage 4 is not enraged");
  check(!FightHudPolicy.enraged(false,"",0,600,1),"a defeated Golden is not enraged");
  System.out.println("FightHudPolicyChecks: "+checks+" checks passed");
 }
}

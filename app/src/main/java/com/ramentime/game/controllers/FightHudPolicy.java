package com.ramentime.game.controllers;
/** Pure policy for the live-fight HUD cap (fight-text fix, 2026-11-14).
 * Boss report: boss-fight text covered the arena, with massive text
 * dumps. The combat HUD block had no height bound: with a QTE prompt
 * duplicated in the body plus twelve party rows it could exceed the
 * full screen height. The fix is presentation-only: the arena, the
 * fight mechanics, the QTE cue, and the boss bar are untouched.
 *
 * Rules, pinned by FightHudPolicyChecks and tests/fight_hud_tests.cpp:
 * 1. A live fight caps the HUD block at 40% of the screen height
 *    (combatCapPx); content taller than the cap scrolls, with the
 *    scroll pinned to the top so the title and boss bar stay visible.
 *    Result screens and menus keep their old heights.
 * 2. A live QTE prompt is carried by the central cue alone: the HUD
 *    body suppresses it (isLiveQtePrompt), so the prompt is never
 *    shown twice. Phase-transition titles and QTE outcomes
 *    (STRUCK!/DODGED!) are not live prompts: they stay in the body,
 *    because the cue hides for them.
 * 3. Party rows use compact sizing in combat at every count
 *    (compactRows), not only above four players.
 * 4. The voice mirror needs no change: the QTE speakable was already
 *    title + command only (voiceQteText), the result speakable
 *    already matches the result text (voiceFightText), and the
 *    suppressed appends (map, save notices, touch hints) never spoke.
 *    The prompt partition is: the six live actions are spoken and
 *    cued but not bodied; the two outcomes are spoken and bodied but
 *    not cued. voiceIsQtePromptLine (native) names all eight; this
 *    class names the six live ones.
 * 5. HUD reformat (Boss directive 2026-11-14: the HUD must be smaller
 *    still; players do not need it to state every state): a live
 *    fight shows ONE compact party line (partyToken/partyLine) in the
 *    body instead of a row per player, so the party block is gone and
 *    the block lands well under the 40% cap at every count. Each
 *    present player gets one token: P-number plus HP, or DOWN, or
 *    DISCONNECTED, with NO EGGS only when the egg count is zero. What
 *    was dropped, and why: names (the lobby taught P-number to
 *    character, and the cue/outcomes already speak P-numbers); egg
 *    counts above zero (no decision changes between 12 and 9 eggs;
 *    zero means go pick up); pickup deltas (the 3D +N over the
 *    player's head already covers reload feedback); revive-progress
 *    percents (the helper knows they are helping; the downed
 *    player's DOWN plus the revive prompt carry the decision).
 *    Result screens keep the full rows (the fight is over; the
 *    arena is idle). The compact line is body text, never a party
 *    row: it carries no "| HP" / "| Eggs" shape, so GameHudView
 *    bodies it and the party block stays gone. */
final class FightHudPolicy {
 private FightHudPolicy() {}
 /** Fraction of the screen height a live-fight HUD block may cover. */
 static final float COMBAT_CAP_FRACTION=0.40f;
 /** The live-fight cap in pixels for a screen of the given height. */
 static int combatCapPx(int screenHeightPx) { return Math.max(1,Math.round(screenHeightPx*COMBAT_CAP_FRACTION)); }
 /** The HUD block height for composed content under the cap. */
 static int clampHeight(int contentPx,int capPx) { return Math.max(0,Math.min(contentPx,capPx)); }
 /** The separator between party tokens in the compact live-fight line. */
 static final String PARTY_SEPARATOR=" · ";
 /** True when the fight branch composes the compact party line: the
  * fight is live (not paused, boss fight active) and no result is
  * showing. The outcome exclusion mirrors the result replacement in
  * the branch (snapshot[125]: 1 victory, 2 defeat); it also covers
  * the transition frame if the cached fight flag has not flipped
  * yet. Result screens keep the full rows. */
 static boolean liveFightText(boolean paused,boolean fightActive,int outcome) { return !paused && fightActive && outcome!=1 && outcome!=2; }
 /** One player's token in the compact live-fight party line. DOWN (HP
  * at zero) wins over DISCONNECTED: a downed teammate is a revive
  * decision whether or not their input is live, and the arena
  * reports downed players as disconnected in the snapshot, so the
  * caller passes the input-array connected flag and this priority
  * keeps the two states from colliding. A living, connected player
  * shows HP, plus NO EGGS only when the egg count is zero. Slot is
  * 0-based; the label is P(slot+1). */
 static String partyToken(int slot,int hp,int eggs,boolean disconnected) {
  String who="P"+(slot+1);
  if(hp<=0) return who+" DOWN";
  if(disconnected) return who+" DISCONNECTED";
  return who+" "+Math.max(0,hp)+(eggs<=0?" NO EGGS":"");
 }
 /** The compact party line: the tokens of the present players in slot
  * order, joined with the party separator. An empty set composes to
  * the empty string, so the caller appends no line at all. */
 static String partyLine(String[] tokens,int count) {
  StringBuilder out=new StringBuilder();
  for(int i=0;i<count && i<tokens.length;i++) { if(out.length()>0) out.append(PARTY_SEPARATOR); out.append(tokens[i]); }
  return out.toString();
 }
 /** True when the cinematic text is a live QTE prompt: a second line
  * naming one of the six prompt actions. Single-line transition
  * titles, outcome lines, and malformed text are not live prompts. */
 static boolean isLiveQtePrompt(String cine) {
  if(cine==null) return false;
  String[] parts=cine.split("\n",-1);
  if(parts.length<2) return false;
  String action=parts[1];
  return action.equals("PRESS CONFIRM!") || action.equals("DODGE!") || action.equals("DODGE LEFT!") || action.equals("DODGE RIGHT!") || action.equals("HOLD, THEN RELEASE!") || action.equals("MASH DODGE!");
 }
 /** Compact party rows: in combat at every count, elsewhere only
  * when more than four rows crowd the panel. */
 static boolean compactRows(boolean combat,int partyCount) { return combat || partyCount>4; }
}

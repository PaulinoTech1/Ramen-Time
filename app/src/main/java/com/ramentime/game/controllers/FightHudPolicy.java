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
 *    class names the six live ones. */
final class FightHudPolicy {
 private FightHudPolicy() {}
 /** Fraction of the screen height a live-fight HUD block may cover. */
 static final float COMBAT_CAP_FRACTION=0.40f;
 /** The live-fight cap in pixels for a screen of the given height. */
 static int combatCapPx(int screenHeightPx) { return Math.max(1,Math.round(screenHeightPx*COMBAT_CAP_FRACTION)); }
 /** The HUD block height for composed content under the cap. */
 static int clampHeight(int contentPx,int capPx) { return Math.max(0,Math.min(contentPx,capPx)); }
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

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
 *    character, and the cue/outcomes already speak P-numbers);
 *    revive-progress percents (the helper knows they are helping; the
 *    downed player's DOWN plus the revive prompt carry the decision).
 *    Egg counts and pickup deltas were dropped too, on the stated
 *    premise that "the 3D +N over the player's head already covers
 *    reload feedback". That premise was FALSE (Stage A audit verdict
 *    4): no 3D pickup marker exists, and the +N text append runs only
 *    in the non-live-fight branch, so a live fight showed no pickup
 *    feedback at all. Dynamic Combat Evolution Stage B (Boss decision
 *    D4, 2026-11-15: repair pickup feedback on existing contracts)
 *    restores both to the token: a living player shows
 *    "E<eggs>/<cap>" plus " +<delta>" while a pickup is fresh, from
 *    the authoritative snapshot inventory and the existing
 *    pickupDelta JNI. The line grows (typical twelve-player case 108
 *    to 192 chars, four wrapped lines, 161dp: still under the 177dp
 *    cap; with a revive prompt it reaches the cap and scrolls, which
 *    is the cap's designed behavior). Result screens keep the full
 *    rows (the fight is over; the arena is idle). The compact line is
 *    body text, never a party row: it carries no "| HP" / "| Eggs"
 *    shape, so GameHudView bodies it and the party block stays gone.
 * 6. Fight HUD priority order (Batch P2, A10): there is no
 *    priority-order mechanism in the HUD; order IS composition
 *    order, and the 40% cap scrolls with the top pinned, so the
 *    LAST composed lines drop first when the cap binds. The fight
 *    branch composes in exactly this order, through composeFightHud:
 *    boss (name + state, then health), party line, prompts, then
 *    transient messages. The boss line never drops: it is first.
 *    Result screens keep their existing shape (the result header
 *    plus its tail is one boss-section unit; the retry line stays
 *    directly under the header where players learned to read it).
 * 7. Phase/stage readability (Batch P2, A10): the phase/stage
 *    number from snapshot slot 124 renders as TEXT ("Phase 2 of 3",
 *    "Stage 3 of 5"), never as a color change, reading the
 *    single-home phase-count table in phaseLine. The registry
 *    carries no phase/stage-count field, so this table is the one
 *    home the campaign HUD reads; the native phase/stage suite
 *    pins every boss's count against the encounter definitions
 *    (Golden 3 phases, Susano 5 stages, every other boss one pool,
 *    no line). The table keys regional fights on the registry
 *    display name (the only boss identity Java has); an unknown
 *    name serves no line rather than a wrong one. If the registry
 *    ever renames a boss, the line silently disappears: the table
 *    keys are pinned here and the registry names are pinned
 *    natively, so a rename breaks loudly on one side or the other.
 * 8. The cutscene skip line (Batch P2, A10): during the
 *    transition beats the native side serves the transition title
 *    plus the content-free skip token (transitionBeatDisplay); the
 *    fight branch shows the title in the transient section and one
 *    persistent skip line in the prompts section, naming the
 *    player's own Explore binding (skipLine). The token never
 *    matches a live QTE prompt, so the central cue stays hidden
 *    during the beats, and cineHud strips the token everywhere so
 *    it never displays raw. QTEs need no new line: the central cue
 *    already names the exact button per player.
 * 9. Fight-HUD width (Boss directive 2026-11-26): a live fight
 *    spreads the HUD card wider (combatWidthPx, 640dp cap) so the
 *    party line and fight text wrap less and the block occupies
 *    less vertical space over the arena. Fight HUD only: result
 *    screens, menus, pause, lobby, world, and tutorial surfaces
 *    keep their existing widths. The height cap and top-pinned
 *    scroll keep the boss line from ever dropping.
 * 10. Boss-fight strip (Pixel cert D7, 2026-12-07): owner directive
 *    "the hud in a boss fight should show the minimal information
 *    possible and be wider". The card widens to a 960dp cap (near
 *    full width on a landscape phone, a wide top strip on 1080p HDMI)
 *    and the height cap drops from 40% to 30%: at 960dp the 228-char
 *    twelve-player worst case wraps to two body lines, so boss,
 *    phase, party, and one prompt still fit and only transient lines
 *    scroll. */
final class FightHudPolicy {
 private FightHudPolicy() {}
 /** Fraction of the screen height a live-fight HUD block may cover. */
 static final float COMBAT_CAP_FRACTION=0.30f;
 /** The live-fight cap in pixels for a screen of the given height. */
 static int combatCapPx(int screenHeightPx) { return Math.max(1,Math.round(screenHeightPx*COMBAT_CAP_FRACTION)); }
 /** The HUD block height for composed content under the cap. */
 static int clampHeight(int contentPx,int capPx) { return Math.max(0,Math.min(contentPx,capPx)); }
 /** Width cap for the live-fight HUD card, in dp. Wider than the
  * 420dp unpaused card so live-fight text wraps less and the block
  * intrudes less into the playable space; screen margins still win
  * on narrow windows. */
 static final int COMBAT_WIDTH_DP=960;
 /** The live-fight HUD card width in pixels: the 960dp cap bounded
  * by the screen width minus both margins, never below 1px. */
 static int combatWidthPx(int screenWidthPx,float density,int marginPx) { return combatWidthPx(screenWidthPx,density,marginPx,1f); }
 /** Font-scale-aware width (D1 hypothesis, 2026-11-26): sp text grows with the system fontScale while a dp width cap does not, so at fontScale 1.3 the party line wrapped past the 40% height cap. Scaling the width cap by fontScale (never below the 1.0 budget) preserves the chars-per-line the dp budget assumed; screen margins still win. The 40% height cap is unchanged; D1 device retest remains owed. */
 static int combatWidthPx(int screenWidthPx,float density,int marginPx,float fontScale) { float scale=Math.max(1f,fontScale); return Math.max(1,Math.min(screenWidthPx-marginPx*2,Math.round(COMBAT_WIDTH_DP*scale*density))); }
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
  * shows HP plus the egg count against the arena cap ("E12/24"),
  * plus the fresh pickup delta (" +3") while one is fresh; zero eggs
  * reads NO EGGS with no count segment (the count is implied).
  * DOWN and DISCONNECTED hide the egg state: a downed player's eggs
  * carry no decision, and a disconnected player's snapshot is
  * stale. Slot is 0-based; the label is P(slot+1). The delta is the
  * existing pickupDelta JNI value (0 when stale); the cap is the
  * existing arena rule (24 combat, 8 regional) via the eggCap JNI;
  * a count above the cap (the 12-egg regional start) shows no cap.
  * Shape and text only, never color: the egg state is a number, the
  * empty state is a word, the pickup event is a "+N" suffix. */
 /** Low-HP threshold for the party-line marker, mirroring the 3D
  * diamond threshold (kPlayerHealthLowThreshold in gameplay/models.h):
  * below it the HP number carries a "!" so the state reads by symbol
  * in the text line exactly where the diamond reads by shape in the
  * arena. The two thresholds are one decision in two homes; change
  * both or neither. */
 static final int LOW_HP_THRESHOLD=35;
 /** HP as the party line states it: the number, plus "!" when low. */
 static String hpText(int hp) { return Math.max(0,hp)+(hp>0 && hp<LOW_HP_THRESHOLD?"!":""); }
 static String partyToken(int slot,int hp,int eggs,boolean disconnected,int pickupDelta,int eggCap) {
  String who="P"+(slot+1);
  if(hp<=0) return who+" DOWN";
  if(disconnected) return who+" DISCONNECTED";
  if(eggs<=0) return who+" "+hpText(hp)+" NO EGGS";
  // Session 0.1.51 finding 4: regional fights start at 12 eggs above
  // their 8-egg refill cap (both pinned: egg_guarantee, arena_lethality),
  // and "E12/8" read as a HUD bug. Above the cap the count stands alone;
  // the "/cap" returns once the piles can refill it.
  String token=who+" "+hpText(hp)+" E"+Math.max(0,eggs)+(eggCap>0 && eggs>eggCap?"":"/"+Math.max(1,eggCap));
  if(pickupDelta>0) token+=" +"+pickupDelta;
  return token;
 }
 /** A companion token in the compact party line: name, (NPC), HP or
  * DOWN, with the same low marker as a human token. Companions carry
  * no egg state in the line (their reloads are not a player decision). */
 static String companionToken(String name,int hp) { return name+"(NPC) "+(hp<=0?"DOWN":hpText(hp)); }
 /** The boss status line under the title: phase label, HP against the
  * pool maximum, and the percent remaining, so the fraction reads as
  * text and not only as bar length. A living boss never reads 0%: the
  * percent floors at 1 while HP is positive, and 0 means defeated. */
 static String bossStatusText(String phase,int hp,int maximum) {
  int max=Math.max(1,maximum); int cur=Math.max(0,hp);
  int percent=cur<=0?0:Math.max(1,(int)Math.round(100.0*cur/max));
  return (phase==null?"Boss":("Phase "+phase))+"     "+cur+" / "+max+" ("+percent+"%)";
 }
 /** True when the boss is mechanically enraged, so the HUD can name
  * the state in text instead of leaving it to body darkening: the
  * Golden Chicken (opening or rematch) enrages at a quarter of its
  * pool (GoldenChicken::syncPhaseToHealth), the Susano Chicken fights
  * enraged through stage 5. Regional bosses have no enrage state; low
  * HP alone never earns the label. A defeated boss is not enraged. */
 static boolean enraged(boolean regional,String bossName,int hp,int maximum,int slot124) {
  if(hp<=0) return false;
  if(regional && "The Susano Chicken".equals(bossName)) return slot124>=5;
  if(!regional || "The Golden Chicken".equals(bossName)) return maximum>0 && hp*4<=maximum;
  return false;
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
 /** The Boss Suite fight timer (Batch S1): arena ticks at 60 Hz to
  * M:SS.cc, truncated, never rounded up. The same format as the
  * native formatSuiteTime (gameplay/boss_suite.h), which formats
  * the latched result time; the two share a core pin set (0, 30,
  * 59, 60, 90, 3599, 3600, 3661, 60000), with language-specific
  * edges: Java alone pins 599999 and the negative clamp, native
  * alone pins 1000000. Negative inputs clamp to zero. The live
  * suffix rides the fight-branch first line after the HP number;
  * the timer hides with the text panel (fork default F2). */
 static String suiteTime(int ticks) {
  if(ticks<0) ticks=0;
  int totalSeconds=ticks/60;
  int minutes=totalSeconds/60;
  int seconds=totalSeconds%60;
  int centiseconds=(ticks%60)*100/60;
  StringBuilder out=new StringBuilder();
  out.append(minutes).append(':');
  if(seconds<10) out.append('0');
  out.append(seconds).append('.');
  if(centiseconds<10) out.append('0');
  out.append(centiseconds);
  return out.toString();
 }
 /** The fight HUD in priority order: boss, party, prompts, transient.
  * Each section is composed with its own trailing newlines, exactly
  * as the fight branch appended them before; this only fixes the
  * order, concatenating the non-empty sections. Null sections read
  * as empty. The order is the priority: the 40% cap scrolls with
  * the top pinned, so transient lines drop first and the boss line,
  * first, never drops. */
 static String composeFightHud(String boss,String party,String prompts,String transientText) {
  StringBuilder out=new StringBuilder();
  if(boss!=null) out.append(boss);
  if(party!=null) out.append(party);
  if(prompts!=null) out.append(prompts);
  if(transientText!=null) out.append(transientText);
  return out.toString();
 }
 /** The content-free skip token the native side serves on the second
  * line of the transition-beats display text. Shared literal with
  * transitionBeatDisplay: both sides pin it, so a change breaks
  * loudly instead of drifting. Never displayed; cineHud strips it. */
 static final String BEAT_SKIP_TOKEN="SKIPPABLE";
 /** True when the cinematic text is the transition-beats display: a
  * title line plus the skip token. Never true for a live QTE prompt,
  * an outcome, or a single-line title. */
 static boolean isBeatSkipText(String cine) {
  if(cine==null) return false;
  String[] parts=cine.split("\n",-1);
  return parts.length>=2 && parts[1].equals(BEAT_SKIP_TOKEN);
 }
 /** The transition title of beats display text: the first line. Empty
  * for anything that is not beats display text. */
 static String beatTitle(String cine) {
  if(!isBeatSkipText(cine)) return "";
  return cine.split("\n",-1)[0];
 }
 /** The persistent skip line for the prompts section, naming the
  * player's own Explore binding ("Press L2 to skip" by default).
  * The binding label comes from the caller (buttonLabel of the
  * Explore action), so a remapped controller reads its own button. */
 static String skipLine(String exploreLabel) { return "Press "+exploreLabel+" to skip"; }
 /** The phase/stage line for the boss section, from snapshot slot
  * 124 and the single-home phase-count table: "Phase N of 3" for
  * the Golden Chicken (opening or rematch), "Stage N of 5" for the
  * Susano Chicken, empty for every other boss (one pool, no line)
  * and for a non-positive slot value. The current value renders
  * raw: a value above the total would read "Phase 4 of 3", loud
  * and honest, rather than a clamped lie. Regional fights key on
  * the registry display name; the opening fight (regional false)
  * is always the Golden Chicken, so the name is ignored. */
 static String phaseLine(boolean regional,String bossName,int slot124) {
  if(slot124<1) return "";
  String kind; int total;
  if(!regional) { kind="Phase"; total=3; }
  else if("The Golden Chicken".equals(bossName)) { kind="Phase"; total=3; }
  else if("The Susano Chicken".equals(bossName)) { kind="Stage"; total=5; }
  else return "";
  return kind+" "+slot124+" of "+total;
 }
}

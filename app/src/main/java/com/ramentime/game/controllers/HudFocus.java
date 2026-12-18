package com.ramentime.game.controllers;
/** Single-surface focus policy (text-bombardment milestone, Boss
 * directive 2026-11-14: no point in the game bombards the player with
 * different texts). At any moment the player sees ONE focused text
 * surface; secondary text is suppressed or queued, never stacked
 * alongside. This class owns the pure predicates; GameActivity wires
 * them into showHud and the QTE cue. No game state, no authored text.
 *
 * <p>Rules: the world map replaces the exploration guide when open and
 * is suppressed under every other surface; save notices live on the
 * pause menu only; touch hints ride only the plain exploration guide,
 * never a transient panel or the map; the QTE cue hides for Geno
 * lessons (the guide carries the control line); the opening branch
 * shows disconnected players only, never a ready roster.</p>
 *
 * <p>The transient prefixes mirror the native worldText JNI branches
 * (Geno lesson, NPC chat, winter modal, ambient banner); the native
 * text_focus suite pins each first line and pins that the plain guide
 * never starts with one. If an authored first line changes shape, the
 * native suite fails loudly rather than this policy drifting.</p> */
final class HudFocus {
 /** The Geno lesson header, composed natively from the roster def
  * (H-F4): the lesson header carries Chef Geno's full title. This
  * matcher keys on the exact header string; if the native header
  * changes shape, the native suite fails loudly rather than this
  * policy drifting. The domain header never had a Java matcher and
  * gains none here. */
 static final String GENO_LESSON_HEADER="Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson";
 /** The map replaces the branch text only while exploring: the map is
  * the focus the player asked for. Under modals, panels, and fights
  * the branch owns the screen and the map stays hidden until the
  * player returns to exploration (mirrors the voice rule: the map
  * summary speaks only while exploring). */
 static boolean mapReplacesBranch(boolean paused,boolean liveFight,boolean inWorld,boolean mapOpen) {
  return !paused && !liveFight && inWorld && mapOpen;
 }
 /** A transient world-branch panel owns the focus: Geno's lesson, an
  * NPC conversation, the winter modal, or an ambient banner. The
  * plain exploration guide is everything else. */
 static boolean isTransientWorldText(String text) {
  if(text==null) return false;
  if(text.equals(GENO_LESSON_HEADER) || text.startsWith(GENO_LESSON_HEADER+"\n")) return true;
  if(text.equals("CONVERSATION") || text.startsWith("CONVERSATION | ")) return true;
  return text.startsWith("TWO BOWLS, ") || text.startsWith("WORCESTER\n");
 }
 static boolean plainGuide(String text) { return !isTransientWorldText(text); }
 /** Touch hints ride only the plain exploration guide: a transient
  * panel, the map, a modal, or a fight owns the focus instead. */
 static boolean touchHintsAllowed(boolean paused,boolean liveFight,boolean touchMode,boolean inWorld,boolean mapOpen,String text) {
  return !paused && !liveFight && touchMode && inWorld && !mapOpen && plainGuide(text);
 }
 /** The Geno lesson's cinematic display: first line the titled lesson
  * header (H-F4). No cinematic def title equals that header (pinned
  * natively), so the first line identifies the Geno branch exactly. */
 static boolean isGenoLesson(String cinematicDisplay) {
  if(cinematicDisplay==null) return false;
  int nl=cinematicDisplay.indexOf('\n');
  String first=nl<0?cinematicDisplay:cinematicDisplay.substring(0,nl);
  return first.equals(GENO_LESSON_HEADER);
 }
 /** The QTE cue shows for a live prompt unless the Geno lesson owns
  * the prompt: the guide carries the Geno control line, so the cue
  * would duplicate it. The live-prompt predicate stays with
  * FightHudPolicy (the cue/body partition authority). */
 static boolean cueShown(boolean paused,boolean liveQtePrompt,String cinematicDisplay) {
  return !paused && liveQtePrompt && !isGenoLesson(cinematicDisplay);
 }
 /** A slot is disconnected when its identity is reserved but no device
  * is assigned (the lobby's derivation: LobbyRows.slotStatus reads the
  * same state as "Reconnect your controller"). This is an assignment
  * fact, not an input fact: publish() reports a touch-driven P1 as
  * connected to the simulation, so the frame input flags cannot tell
  * a dropped pad from touch play. A touch-only P1 holds no reserved
  * identity and never reads as disconnected; a pad-joined P1 whose
  * pad dropped keeps the token while touch fallback carries input,
  * because the slot is still reserved. Reconnect, reclaim, and
  * release all clear the state at its source, so the token clears on
  * the next HUD refresh with no extra bookkeeping. */
 static boolean disconnected(String identity,int device) {
  return identity!=null && device<0;
 }
 /** The disconnected line: one token per disconnected slot in slot
  * order, "P3 DISCONNECTED · P7 DISCONNECTED". Connected and absent
  * slots state nothing (the lobby already taught assignments). The
  * token form matches the fight party line's DISCONNECTED token. */
 static String disconnectedLine(String[] identities,int[] devices) {
  if(identities==null || devices==null) return "";
  StringBuilder out=new StringBuilder();
  int slots=Math.min(Math.min(identities.length,devices.length),12);
  for(int p=0;p<slots;p++) {
   if(!disconnected(identities[p],devices[p])) continue;
   if(out.length()>0) out.append(" · ");
   out.append("P").append(p+1).append(" DISCONNECTED");
  }
  return out.toString();
 }
 /** The text with the disconnected line inserted directly under its
  * title line, so the token is the first body line and stays on glass
  * without scrolling (DEV-131: the line used to ride at the end of
  * the world guide, below the fold of the scrollable HUD card, so a
  * pad that dropped while walking showed touch controls and no
  * visible token). With no disconnects the text is unchanged. */
 static String withDisconnected(String text,String[] identities,int[] devices) {
  return underTitle(text,disconnectedLine(identities,devices));
 }
 /** Puts one line under the HUD's title line (after an XP pop-up block),
  *  where it reads first instead of below the fold. Empty line: text unchanged. */
 static String underTitle(String text,String line) {
  if(line==null || line.isEmpty() || text==null) return text;
  // XP pop-up marker block stays intact: the disconnected line rides
  // under the guide title after the block, never inside the card.
  int from=0;
  if(text.startsWith("[[XP_POPUP]]")) { int end=text.indexOf("[[/XP_POPUP]]"); if(end>=0) from=end+14; }
  int split=text.indexOf('\n',from);
  if(split<0) return text.isEmpty()?"\n"+line:text+"\n"+line;
  return text.substring(0,split+1)+line+"\n"+text.substring(split+1);
 }
}

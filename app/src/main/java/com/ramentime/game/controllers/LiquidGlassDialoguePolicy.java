package com.ramentime.game.controllers;
/** Liquid-glass dialogue presentation and priority queue policy.
 * Extends GlassTextStylePolicy into a dedicated floating speech surface with
 * tinted translucent fill, restrained warm edge highlight, speaker attribution,
 * brief speaker-change light response (disabled under reduced motion), cheap
 * no-blur composited fallback, and priority/repeat-suppression queueing so
 * ambient chatter never buries a dodge, QTE, or revive cue.
 * Pure JVM (no Android imports): contrast and priority rules are unit-tested
 * directly on the host. */
final class LiquidGlassDialoguePolicy {
 private LiquidGlassDialoguePolicy() {}
 /** Priority tiers (higher wins; lower never preempts an active higher cue). */
 static final int PRIORITY_AMBIENT_BANTER = 1;
 static final int PRIORITY_STORY_NPC      = 2;
 static final int PRIORITY_BOSS_DIALOGUE  = 3;
 static final int PRIORITY_COMBAT_CUE     = 4;
 /** Standard translucent liquid-glass fill: 83% deep indigo-charcoal.
  * Keeps opaque cream/gold text well above 4.5:1 even over bright snow (0xFFFFFF). */
 static final int DIALOGUE_FILL_ARGB          = 0xD4141822;
 /** High-contrast accessibility fill: 94% deep obsidian. */
 static final int DIALOGUE_HIGH_CONTRAST_ARGB = 0xF010131A;
 /** Restrained glass rim highlight: 66% warm parchment. */
 static final int DIALOGUE_RIM_ARGB           = 0xA8E8DFC8;
 /** Speaker attribution badge fill: 86% warm slate. */
 static final int SPEAKER_BADGE_ARGB          = 0xDB243044;
 /** Speaker badge text: warm gold. */
 static final int SPEAKER_TEXT_ARGB           = GlassTextStylePolicy.GOLD_ARGB;
 /** Dialogue body text: opaque warm cream. */
 static final int BODY_TEXT_ARGB              = GlassTextStylePolicy.CREAM_ARGB;
 static final int DIALOGUE_CORNER_DP          = 20;
 static final int DIALOGUE_STROKE_DP          = 1;
 static final int DIALOGUE_ELEVATION_DP       = 6;
 /** Brief light-shimmer pulse when the speaker changes (0 ms when reducedMotion is ON). */
 static final int SPEAKER_PULSE_MS            = 240;
 /** Repeat suppression window: identical ambient lines within this window are skipped. */
 static final long REPEAT_SUPPRESS_MS         = 4000L;
 static int activeFillArgb(boolean highContrast) {
  return highContrast ? DIALOGUE_HIGH_CONTRAST_ARGB : DIALOGUE_FILL_ARGB;
 }
 static int speakerPulseDurationMs(boolean reducedMotion) {
  return reducedMotion ? 0 : SPEAKER_PULSE_MS;
 }
 /** Cheap composited no-blur fallback is always available and defaults ON unless
  * a profiled device explicitly enables bounded blur. */
 static boolean useNoBlurFallback(boolean deviceSupportsBoundedBlur, boolean reducedMotion, boolean highContrast) {
  return !deviceSupportsBoundedBlur || reducedMotion || highContrast;
 }
 /** Worst-case WCAG contrast of dialogue text over black (0x000000) and snow white (0xFFFFFF). */
 static double worstDialogueContrast(int textArgb, boolean highContrast) {
  return GlassTextStylePolicy.worstFillContrast(textArgb, activeFillArgb(highContrast));
 }
 static double worstSpeakerBadgeContrast(boolean highContrast) {
  int fill = activeFillArgb(highContrast);
  int badgeOverBlack = GlassTextStylePolicy.compositeOver(SPEAKER_BADGE_ARGB, GlassTextStylePolicy.compositeOver(fill, 0x000000));
  int badgeOverWhite = GlassTextStylePolicy.compositeOver(SPEAKER_BADGE_ARGB, GlassTextStylePolicy.compositeOver(fill, 0xFFFFFF));
  return Math.min(
   GlassTextStylePolicy.contrast(SPEAKER_TEXT_ARGB & 0xffffff, badgeOverBlack),
   GlassTextStylePolicy.contrast(SPEAKER_TEXT_ARGB & 0xffffff, badgeOverWhite)
  );
 }
 /** Priority & repeat-suppression gate: decides whether an incoming dialogue line
  * may replace the currently visible line. */
 static boolean shouldDisplay(int incomingPriority, String incomingText, long nowMs,
                              int activePriority, String activeText, long activeUntilMs,
                              String lastText, long lastShownMs) {
  if (incomingText == null || incomingText.trim().isEmpty()) return false;
  // Never let a lower-priority line bury an active combat/dodge/revive/boss cue.
  if (nowMs < activeUntilMs && incomingPriority < activePriority) return false;
  // Suppress identical ambient/NPC repeats within the cooldown window.
  if (incomingPriority <= PRIORITY_STORY_NPC && incomingText.equals(lastText) && (nowMs - lastShownMs) < REPEAT_SUPPRESS_MS) {
   return false;
  }
  return true;
 }
 /** AAA Wave 2 Slice 6: Player-slot accent tint for tutorial target hit rim highlights. */
 static int targetHitAccentArgb(int playerSlot) {
  final int[] palette = {
   0xFF33ADEF, 0xFFFF852E, 0xFFB366E6, 0xFF4DD180,
   0xFFEBEBE0, 0xFF0D8C8C, 0xFFE62633, 0xFF1F6B47,
   0xFF9EDBFF, 0xFFE64D99, 0xFF8C6133, 0xFF99E640
  };
  if (playerSlot < 0 || playerSlot >= palette.length) return DIALOGUE_RIM_ARGB;
  return palette[playerSlot];
 }
}

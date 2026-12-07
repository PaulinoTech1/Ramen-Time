package com.ramentime.game.controllers;
/** Host JVM checks for LiquidGlassDialoguePolicy: verifies WCAG >= 4.5:1
 * contrast against worst-case bright snow (0xFFFFFF) and black (0x000000),
 * reduced-motion and no-blur fallbacks, and priority/repeat suppression. */
public final class LiquidGlassDialogueChecks {
 private static int checks;
 private static void check(boolean ok, String why) { ++checks; if (!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // WCAG >= 4.5:1 over worst-case bright snow arena (0xFFFFFF) and black (0x000000).
  check(LiquidGlassDialoguePolicy.worstDialogueContrast(LiquidGlassDialoguePolicy.BODY_TEXT_ARGB, false) >= 4.5,
        "standard liquid-glass body text meets WCAG 4.5:1 over snow white and black");
  check(LiquidGlassDialoguePolicy.worstDialogueContrast(LiquidGlassDialoguePolicy.BODY_TEXT_ARGB, true) >= 7.0,
        "high-contrast liquid-glass body text meets WCAG AAA 7.0:1");
  check(LiquidGlassDialoguePolicy.worstSpeakerBadgeContrast(false) >= 4.5,
        "speaker attribution badge meets WCAG 4.5:1 over snow white and black");
  // Reduced-motion & no-blur fallback behavior.
  check(LiquidGlassDialoguePolicy.speakerPulseDurationMs(false) == 240, "normal mode pulses 240ms on speaker change");
  check(LiquidGlassDialoguePolicy.speakerPulseDurationMs(true) == 0, "reduced motion disables speaker pulse");
  check(LiquidGlassDialoguePolicy.useNoBlurFallback(false, false, false), "no-blur fallback active when blur unsupported");
  check(LiquidGlassDialoguePolicy.useNoBlurFallback(true, true, false), "reduced motion forces no-blur fallback");
  check(LiquidGlassDialoguePolicy.useNoBlurFallback(true, false, true), "high contrast forces no-blur fallback");
  // Priority & repeat suppression: ambient NPC chatter never buries dodge/revive cues.
  check(!LiquidGlassDialoguePolicy.shouldDisplay(
   LiquidGlassDialoguePolicy.PRIORITY_AMBIENT_BANTER, "Mochi purrs!", 1000L,
   LiquidGlassDialoguePolicy.PRIORITY_COMBAT_CUE, "DODGE NOW!", 2500L, "", 0L),
   "ambient banter cannot preempt an active combat cue");
  check(LiquidGlassDialoguePolicy.shouldDisplay(
   LiquidGlassDialoguePolicy.PRIORITY_COMBAT_CUE, "HELP UP P2!", 1000L,
   LiquidGlassDialoguePolicy.PRIORITY_STORY_NPC, "Chef Nino: Try the flight!", 2500L, "", 0L),
   "combat revive cue preempts story NPC speech");
  check(!LiquidGlassDialoguePolicy.shouldDisplay(
   LiquidGlassDialoguePolicy.PRIORITY_AMBIENT_BANTER, "Mochi purrs!", 2000L,
   0, "", 0L, "Mochi purrs!", 1000L),
   "identical ambient line suppressed within 4s window");
  System.out.println("LiquidGlassDialogueChecks: " + checks + " checks passed");
 }
}

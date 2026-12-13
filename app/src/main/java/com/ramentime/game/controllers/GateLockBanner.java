package com.ramentime.game.controllers;
/** Pure policy for the locked-gate announcement (Boss play-test 2026-12-13: "when there is a gate
 * lock there needs to be a clear announcement"). The native guide already writes one
 * "[LOCKED GATE]" line per player standing at a shut gate, but that line sat at the bottom of the
 * exploration card, under the quest and place text, where it read like more guide prose.
 *
 * <p>The HUD now lifts those lines out of the card into a dedicated banner with a GATE LOCKED
 * title. The reason text is the native line with the player label and marker removed; identical
 * reasons from several players at once collapse to one. The card keeps every other line. The
 * banner's sound is the GATE_LOCKED text cue, which fires on the same marker.</p> */
final class GateLockBanner {
 private GateLockBanner() {}
 static final String MARKER="[LOCKED GATE]";
 static final String TITLE="GATE LOCKED";
 /** The distinct lock reasons in the text, one per line, in first-seen order; empty when no gate
  * is locked. Null text has no reasons. */
 static String reasons(String text) {
  if(text==null || text.indexOf(MARKER)<0) return "";
  StringBuilder out=new StringBuilder();
  java.util.LinkedHashSet<String> seen=new java.util.LinkedHashSet<>();
  for(String line:text.split("\n",-1)) {
   int at=line.indexOf(MARKER);
   if(at<0) continue;
   String reason=line.substring(at+MARKER.length()).trim();
   if(reason.isEmpty() || !seen.add(reason)) continue;
   if(out.length()>0) out.append('\n');
   out.append(reason);
  }
  return out.toString();
 }
 /** The card text with every locked-gate line removed; the banner carries them. Text with no
  * marker is returned unchanged. */
 static String withoutLockLines(String text) {
  if(text==null || text.indexOf(MARKER)<0) return text;
  StringBuilder out=new StringBuilder();
  for(String line:text.split("\n",-1)) {
   if(line.contains(MARKER)) continue;
   if(out.length()>0) out.append('\n');
   out.append(line);
  }
  return out.toString();
 }
 /** True when the banner shows this frame: a gate is locked, the player is walking the world, and
  * no pause, map, or hidden-text state owns the screen. */
 static boolean shown(String reasons,boolean inWorld,boolean paused,boolean mapOpen,boolean textHidden) {
  return reasons!=null && !reasons.isEmpty() && inWorld && !paused && !mapOpen && !textHidden;
 }
}

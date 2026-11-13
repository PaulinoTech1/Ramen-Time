package com.ramentime.game.controllers;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Per-player QTE/cinematic prompt labels (Phase F). A targeted prompt
 * names its player in the header ("PHOENIX FLOWER - P3"); the label
 * resolves through THAT slot's device mapping profile, never the
 * global profile. Untargeted (group) prompts have no player in the
 * header and keep the global resolution: the shared overlay shows one
 * label, and the global profile is every device's fallback. The
 * per-device labels for group prompts need per-player prompt UI, a
 * follow-up, not a silent wrong label. Android-free. */
final class PromptLabels {
 private static final Pattern TARGET=Pattern.compile("(?<![A-Z])P(1[0-2]|[1-9])(?![0-9])");
 private PromptLabels() {}
 /** The targeted slot (0-11) parsed from a prompt header, or -1 when
  * the header names no player. The LAST P-number wins; PHASE, PLAYER,
  * P0, and P13+ never match. */
 static int targetSlot(String header) {
  if(header==null || header.isEmpty()) return -1;
  Matcher m=TARGET.matcher(header);
  int found=-1;
  while(m.find()) { try { found=Integer.parseInt(m.group(1))-1; } catch(NumberFormatException ignored) { return -1; } }
  return found;
 }
 /** The MappingProfile action for a QTE action label, or null for
  * stick actions (DODGE LEFT/RIGHT), which have no button binding. */
 static String actionFor(String qteAction) {
  if(qteAction==null) return null;
  switch(qteAction) {
   case "DODGE!": return "Dodge";
   case "PRESS CONFIRM!": return "Confirm";
   case "MASH DODGE!": return "Dodge";
   case "HOLD, THEN RELEASE!": return "Charge";
   default: return null;
  }
 }
}

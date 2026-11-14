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
 /** Wrap a per-player QTE status line into groups of 4 players per
  * line so the 12-player status stays readable inside the fixed
  * 350x180dp cue (Feel Alive Batch E). The status is space-separated
  * "P<n> <state>" pairs (DONE/WAIT/OFF or mash counts); anything that
  * is not that shape is returned unchanged, never mangled. */
 static String wrapStatus(String status) {
  if(status==null || status.isEmpty()) return "";
  String[] tokens=status.split(" ");
  if(tokens.length%2!=0) return status;
  for(int i=0;i<tokens.length;i+=2) {
   String label=tokens[i];
   if(label.length()<2 || label.length()>3 || label.charAt(0)!='P') return status;
   try { int n=Integer.parseInt(label.substring(1)); if(n<1 || n>12) return status; }
   catch(NumberFormatException ignored) { return status; }
  }
  StringBuilder out=new StringBuilder();
  for(int i=0;i<tokens.length;i++) {
   if(i>0) out.append(i%8==0?'\n':' ');
   out.append(tokens[i]);
  }
  return out.toString();
 }
 /** The QTE cue text size for a wrapped status line: 30sp for one
  * status line (up to 4 players), 24sp for two (5-8), 20sp for three
  * (9-12). The cue keeps its 350x180dp size; the text shrinks so all
  * lines fit. */
 static float cueTextSizeSp(String wrappedStatus) {
  if(wrappedStatus==null || wrappedStatus.isEmpty()) return 30f;
  int lines=1;
  for(int i=0;i<wrappedStatus.length();i++) if(wrappedStatus.charAt(i)=='\n') lines++;
  return lines<=1?30f:lines==2?24f:20f;
 }
}

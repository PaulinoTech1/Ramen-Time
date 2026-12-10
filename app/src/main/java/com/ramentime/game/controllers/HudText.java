package com.ramentime.game.controllers;
import java.util.Locale;
/** Presentation only: no game state or authored dialogue changes. */
final class HudText {
 /** UI Scale derivation for every HUD text surface (accessibility
  * depth 3): base size at Normal times the scale factor. A broken
  * factor falls back to Normal so text can never vanish. */
 static float scaledSp(float baseSp,float scale) {
  return Float.isFinite(scale) && scale>0f ? baseSp*scale : baseSp;
 }
 // Text depth 2: the first line is the HUD title only when it is
 // title-length. A long head line (an objective sentence, a chat
 // header with dialogue) rendered at title size wraps over the
 // body at UI Scale Large; it belongs in the body at body size,
 // with a short label as the title. Nothing is truncated: the
 // full head line renders in the body.
 static boolean headInBody(String text) {
  return text.split("\n",2)[0].length()>72;
 }
 static String title(String text) {
  String first=text.split("\n",2)[0].replace("RAMEN TIME | ","").replaceAll(" HP \\d+","").replaceAll(" - PHASE I{1,3}","");
  if(headInBody(text)) {
   int colon=first.indexOf(':');
   if(colon>0 && colon<=24) return first.substring(0,colon);
   return "Details";
  }
  if(first.startsWith("PAUSED")) return "Paused";
  if(first.equals(first.toUpperCase(Locale.ROOT))) {
   StringBuilder out=new StringBuilder();
   for(String word:first.toLowerCase(Locale.ROOT).split(" ")) {
    if(out.length()>0) out.append(' ');
    if(!word.isEmpty()) out.append(Character.toUpperCase(word.charAt(0))).append(word.substring(1));
   }
   first=out.toString();
  }
  return first.replace(" - Phase ","  ·  Phase ").replace(" | ","  ·  ");
 }
 private static final java.util.regex.Pattern PARTY_LINE=java.util.regex.Pattern.compile("P(1[0-2]|[1-9]) .*\\| HP .*\\| Eggs .*");
 static boolean partyLine(String line) { return PARTY_LINE.matcher(line).matches(); }
 // Cursor span for scroll reveal (hardware finding F3, 2026-11-26): the
 // pause menus mark the selected row with a leading marker line; the
 // Miss Ramen order menu ends with a two-space cursor line; the Kuru
 // counter carries the cursor inline after the tray segment. Returns
 // {start,end} char offsets into text, or null when no cursor is
 // present (fight text, plain dialogue), so reveal and menu widening
 // never touch surfaces without a cursor. Priority: pause marker,
 // then the Miss cursor line, then the first counter cursor segment
 // (the pinned Selected hint names the acting player's action; the
 // reveal keeps the first cursor segment on glass).
 static int[] selectionSpan(String text) {
  java.util.regex.Matcher pause=java.util.regex.Pattern.compile("(?m)^› .+$").matcher(text);
  if(pause.find()) return new int[]{pause.start(),pause.end()};
  java.util.regex.Matcher miss=java.util.regex.Pattern.compile("(?m)^  > .+$").matcher(text);
  if(miss.find()) return new int[]{miss.start(),miss.end()};
  int seg=text.indexOf("| > ");
  if(seg>=0) { int end=text.indexOf('\n',seg); return new int[]{seg+2,end<0?text.length():end}; }
  int rendered=text.indexOf("·  > ");
  if(rendered>=0) { int end=text.indexOf('\n',rendered); return new int[]{rendered+3,end<0?text.length():end}; }
  if(text.contains("BOWL BUILDER")) { int b=text.indexOf(": > "); if(b>=0) { int end=text.indexOf('\n',b); return new int[]{b+2,end<0?text.length():end}; } }
  return null;
 }
 // Change-aware cursor span (F3): with several players on one panel,
 // the cursor that moved is the one to reveal. Returns the cursor
 // segment on the first line that differs from the previous text
 // when that line carries a marker; otherwise the plain span.
 static int[] changedSelectionSpan(String previous,String text) {
  if(previous!=null && !previous.isEmpty()) {
   String[] before=previous.split("\n",-1),after=text.split("\n",-1);
   int offset=0;
   for(int i=0;i<after.length;i++) {
    if(i>=before.length || !after[i].equals(before[i])) {
     int[] span=selectionSpan(after[i]);
     if(span==null && text.contains("BOWL BUILDER")) { int b=after[i].indexOf(": > "); if(b>=0) span=new int[]{b+2,after[i].length()}; }
     if(span!=null) return new int[]{offset+span[0],offset+span[1]};
     break;
    }
    offset+=after[i].length()+1;
   }
  }
  return selectionSpan(text);
 }
 // Selection styling eligibility (F2, hardware session 2026-11-28):
 // sub-panel rows carry a leading marker that GameHudView already
 // styles as a full row; the bare counter, Miss order, and Bowl
 // Builder cursors ride inline after a separator and got no styling,
 // so the selected action read as plain body text. The recorded
 // cursor span is style-eligible exactly when it is not one of those
 // leading-marker rows.
 static boolean styleSelectionSpan(String text,int[] span) {
  if(text==null || span==null || span.length<2 || span[0]<0 || span[1]<=span[0] || span[1]>text.length()) return false;
  return text.charAt(span[0])!='›';
 }
 // Default control labels (the DEFAULT_KEYS bindings): the one-argument
 // readable() renders exactly as before. Callers with live bindings
 // pass an action->label function (GameActivity's buttonLabel over the
 // global profile) so remapped controls read correctly (A18).
 static String defaultLabel(String action) {
  switch(action) {
   case "Confirm": return "X";
   case "Dodge": return "Circle";
   case "Collect": return "Square";
   case "Soy sauce": return "Triangle";
   case "Throw": return "R1";
   case "Guard": return "L1";
   case "Explore": return "L2";
   case "Pause": return "Start";
   case "Map": return "Button 1";
   case "Charge": return "R2";
   case "Retreat": return "Square"; // Collect outside the Market (C9-1 safe return)
   default: return action;
  }
 }
 /** The on-screen touch button for an action, or null when touch has no
  * button for it (Throw is "tap the right side" and keeps its authored
  * touch hint). A touch-only player was told "Press X to continue" and
  * "Press Circle for moves practice" while the buttons read Interact and
  * Dodge / Back (emulator touch pass 2026-12-09). Guard and Charge are
  * the fight and practice bar buttons; Explore and Soy sauce are the
  * Explore District and Soy Sauces action-bar buttons (touch audit
  * 2026-12-09: both rendered the controller label L2/Triangle). */
 static String touchLabel(String action) {
  switch(action) {
   case "Confirm": return "Interact";
   case "Dodge": return "Dodge / Back";
   case "Collect": return "Pick Up Eggs";
   case "Retreat": return "Return to Market";
   case "Map": return "World Map";
   case "Pause": return "Pause";
   case "Guard": return "Guard";
   case "Charge": return "Charge";
   case "Explore": return "Explore District";
   case "Soy sauce": return "Soy Sauces";
   default: return null;
  }
 }
 static String readable(String line) { return readable(line,HudText::defaultLabel); }
 static String readable(String line,java.util.function.Function<String,String> labels) {
  if(line.startsWith("KURU KURU RAMEN COUNTER")) return "Kuru Kuru Ramen\nPay with noodle tickets.";
  if(line.startsWith("COUNTER COOK: ")) return "Cook\n“"+line.substring("COUNTER COOK: ".length())+"”\n";
  if(line.startsWith("MENU: ")) {
   StringBuilder menu=new StringBuilder("Menu\n");
   for(String item:line.substring(6).split("\\|")) {
    java.util.regex.Matcher food=java.util.regex.Pattern.compile("(.+?) (\\d+)t \\+(\\d+)").matcher(item.trim());
    if(food.matches()) menu.append(food.group(1)).append(": ").append(food.group(2)).append(food.group(2).equals("1")?" ticket":" tickets").append(", +").append(food.group(3)).append(" fullness\n");
    else if(!item.trim().isEmpty()) menu.append(item.trim()).append('\n');
   }
   return menu.toString().trim();
  }
  // A18: button names render through the live bindings. Every
  // replacement is phrase-scoped: a bare "Square" would rename Kelley
  // Square, a bare "Cross" would rewrite "Cross-streets", and a bare
  // "Circle" would rewrite the Kelley flavor line. "Circle:" is safe
  // (colon-anchored, control contexts only); the Square phrases are
  // the exact authored control phrases. At default bindings every
  // replacement is a no-op except the pre-existing Cross rewrites.
  String confirm=labels.apply("Confirm"),dodge=labels.apply("Dodge"),collect=labels.apply("Collect"),soy=labels.apply("Soy sauce"),throwBtn=labels.apply("Throw"),explore=labels.apply("Explore"),guard=labels.apply("Guard"),map=labels.apply("Map"),pause=labels.apply("Pause"),charge=labels.apply("Charge");
  return line.replace("Cross/R1","Press "+confirm+" / "+throwBtn).replace("Cross to","Press "+confirm+" to").replace("Cross:","Press "+confirm+":").replace("Cross or","Press "+confirm+" or").replace("Circle:",dodge+":").replace("Square picks",collect+" picks").replace("Square or CANAL MOMENT",collect+" or CANAL MOMENT").replace("Square (or RAMEN COUNTER again):",collect+" (or RAMEN COUNTER again):").replace("Square / RAMEN COUNTER:",collect+" / RAMEN COUNTER:").replace("Square still observes",collect+" still observes").replace("Square: ramen counter",collect+": ramen counter").replace("Press Square to return to the Market","Press "+labels.apply("Retreat")+" to return to the Market").replace("Press X to","Press "+confirm+" to").replace("Triangle (Soy sauce binding)",soy+" (Soy sauce binding)").replace("L2: explore",explore+": explore").replaceAll(" #[0-9A-Fa-f]{6}","")
   .replace("{Confirm}",confirm).replace("{Dodge}",dodge).replace("{Collect}",collect).replace("{Soy sauce}",soy).replace("{Throw}",throwBtn).replace("{Guard}",guard).replace("{Explore}",explore).replace("{Map}",map).replace("{Pause}",pause).replace("{Charge}",charge)
   .replaceAll("\\[(SHOUT|EXCITED|WHISPER|LAUGH|THOUGHTFUL|NEUTRAL)\\] ?","")
   .replace(" | ","  ·  ").replaceAll("^>+ ?","› ");
 }
}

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
  return firstLine(text).length()>72;
 }
 // D9 (fight allocations): the HUD re-renders every changed line several times a second in a
 // fight, so the regexes below are compiled once and run only when their literal anchor is in
 // the text (a regex that cannot match returns its input unchanged; output is identical).
 /** text.split("\n",2)[0] without the split's list and array. */
 static String firstLine(String text) { int nl=text.indexOf('\n'); return nl<0?text:text.substring(0,nl); }
 private static String replaceAllIf(String text,String anchor,java.util.regex.Pattern pattern,String replacement) { return text.contains(anchor)?pattern.matcher(text).replaceAll(replacement):text; }
 private static final java.util.regex.Pattern TITLE_HP=java.util.regex.Pattern.compile(" HP \\d+"),TITLE_PHASE=java.util.regex.Pattern.compile(" - PHASE I{1,3}");
 static String title(String text) {
  String first=replaceAllIf(replaceAllIf(firstLine(text).replace("RAMEN TIME | ",""),"HP ",TITLE_HP,""),"PHASE I",TITLE_PHASE,"");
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
 static boolean partyLine(String line) { return line.startsWith("P") && line.contains("| Eggs ") && PARTY_LINE.matcher(line).matches(); } // D9: the anchors are necessary for a match, so most lines skip the matcher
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
 private static final java.util.regex.Pattern PAUSE_ROW=java.util.regex.Pattern.compile("(?m)^› .+$"),MISS_ROW=java.util.regex.Pattern.compile("(?m)^  > .+$");
 static int[] selectionSpan(String text) {
  java.util.regex.Matcher pause=text.contains("› ")?PAUSE_ROW.matcher(text):null;
  if(pause!=null && pause.find()) return new int[]{pause.start(),pause.end()};
  java.util.regex.Matcher miss=text.contains("  > ")?MISS_ROW.matcher(text):null;
  if(miss!=null && miss.find()) return new int[]{miss.start(),miss.end()};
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
   case "Lock on": return "R3";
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
 private static final String[] TOKEN_ACTIONS={"Confirm","Dodge","Collect","Soy sauce","Throw","Guard","Explore","Map","Pause","Charge","Retreat","Lock on"};
 // Button symbols (2026-12-14): every authored phrase that names a button
 // becomes an {Action} token, so the HUD can draw the pad's own button for
 // it. Runs before the A18/D16 phrase rules, longest phrase first. The
 // "Action (PlayStation label)" pairs collapse to the token alone: with a
 // drawn button beside it the old form read "Press Confirm (X)" and, where
 // a token sat next to its own label, "press X (X) to start lunch".
 private static final String[][] BUTTON_PHRASES={
  {"Press Square (Collect) to return to the Market","Press {Retreat} to return to the Market"},
  {"Press Square to return to the Market","Press {Retreat} to return to the Market"},
  {"anywhere else, Square returns you to the Market","anywhere else, {Retreat} returns you to the Market"},
  {"press it again there","press {Collect} again there"},
  {"then press Square again","then press {Collect} again"},
  {"Hold Guard (L1) + Confirm (X)","Hold {Guard} + {Confirm}"},
  {"hold Guard (L1) + Confirm","hold {Guard} + {Confirm}"},
  {"hold Guard + Confirm","hold {Guard} + {Confirm}"},
  {"Confirm or Circle:","{Confirm} or {Dodge}:"},
  {"Lid: Cross/R1","Lid: {Confirm} / {Throw}"},{"Ladle: Circle","Ladle: {Dodge}"},
  {"Collect: stop","{Collect}: stop"},
  {"Square picks them up, R1 throws, Circle dodges, hold R2 to charge, L1 guards","{Collect} picks them up, {Throw} throws, {Dodge} dodges, hold {Charge} to charge, {Guard} guards"},
  {"Square picks up eggs, R1 throws, Circle dodges, hold R2 to charge, L1 guards","{Collect} picks up eggs, {Throw} throws, {Dodge} dodges, hold {Charge} to charge, {Guard} guards"},
  {"Press R3 to","Press {Lock on} to"},{"R3 arms","{Lock on} arms"},{"[R3: ","[{Lock on}: "},
  {"Press Confirm","Press {Confirm}"},{"press Confirm","press {Confirm}"},{"Hold Confirm","Hold {Confirm}"},
  {"Press Collect","Press {Collect}"},{"Press Map","Press {Map}"},
  // Bare action words that name a button (playability 2026-12-18): shop
  // and menu footers, the monologue "or Dodge to walk away", the retreat
  // and scooter tips, and the Guard + Confirm rematch line printed the
  // word where every other prompt draws the pad's button.
  {"Square returns you to the Market","{Retreat} returns you to the Market"},
  {"press Dodge ({Dodge})","press {Dodge}"},
  {"Press Dodge","Press {Dodge}"},{"press Dodge","press {Dodge}"},
  {"or Dodge to ","or {Dodge} to "},
  {"Hold Guard + Confirm","Hold {Guard} + {Confirm}"},
  {"(Guard + Confirm cures poison)","({Guard} + {Confirm} cures poison)"},
  {"via Guard+Confirm sparring","via {Guard} + {Confirm} sparring"},
  {"Hold Guard and Dodge","Hold {Guard} and {Dodge}"},
  {"Dodge mounts your scooter","{Dodge} mounts your scooter"},
  {"Mount your scooter (Dodge)","Mount your scooter ({Dodge})"},
  {"Ride your scooter (Dodge outdoors)","Ride your scooter ({Dodge} outdoors)"},
  {"Owner Map/Dodge: close","Owner {Map} / {Dodge}: close"},
  {"open with Confirm.","open with {Confirm}."},
  {"Everyone present holds Confirm","Everyone present holds {Confirm}"},
  {"Hold L2 to aim","Hold {Explore} to aim"},
  {"press Collect to open the counter","press {Collect} to open the counter"},
  {". Square plays",". {Collect} plays"},
 };
 // "Confirm:" as a key hint ("Confirm: next | Circle: leave") at the start
 // of a line, after a hint separator, or after a sentence. "PRESS CONFIRM!"
 // (the QTE cue) is uppercase and never matches.
 private static final java.util.regex.Pattern CONFIRM_HINT=java.util.regex.Pattern.compile("(^|\\| |\\n|[.!?] )Confirm:");
 // "Dodge:" as a key hint after a sentence or a hint separator ("Confirm:
 // order. Dodge: leave the counter." / "next | Dodge: return to
 // Worcester"). Never at a line start: the pause panel lists bindings as
 // "Dodge: <button>" lines, which must keep the action word.
 private static final java.util.regex.Pattern DODGE_HINT=java.util.regex.Pattern.compile("(\\| |[.!?] )Dodge:");
 // A token followed by its own PlayStation label in parentheses.
 private static final java.util.regex.Pattern TOKEN_LABEL=java.util.regex.Pattern.compile("(\\{(?:Confirm|Dodge|Collect|Soy sauce|Throw|Guard|Explore|Map|Pause|Charge|Retreat|Lock on)\\}) \\((?:X|Cross|Circle|Square|Triangle|R1|R2|R3|L1|L2|L3|Options)\\)");
 // "Press Confirm (X)" names one button twice once X is a symbol; after a
 // press verb the bracketed label collapses into the token. A legend with
 // no verb ("Guard (L1), Charge (R2)") keeps the action word and gets the
 // symbol in its brackets (the legacy rules below).
 private static final java.util.regex.Pattern VERB_LABEL=java.util.regex.Pattern.compile("(?<![A-Za-z])(Press|press|Hold|hold|Tap|tap|\\+) (?:(Confirm|Guard|Dodge|Collect|Throw|Charge) \\((?:X|Cross|Circle|Square|R1|R2|L1)\\)|Square \\((Collect)\\))");
 static String buttonPhrases(String line) {
  String out=line;
  for(String[] rule:BUTTON_PHRASES) if(out.contains(rule[0])) out=out.replace(rule[0],rule[1]);
  // After the table, so its longer phrases (the Market retreat, the
  // Guard + Confirm combos) win.
  java.util.regex.Matcher verb=out.contains(" (")?VERB_LABEL.matcher(out):null;
  if(verb!=null && verb.find()) { StringBuffer b=new StringBuffer(); do verb.appendReplacement(b,verb.group(1)+" {"+(verb.group(2)!=null?verb.group(2):verb.group(3))+"}"); while(verb.find()); verb.appendTail(b); out=b.toString(); }
  out=replaceAllIf(out,"} (",TOKEN_LABEL,"$1");
  out=replaceAllIf(out,"Dodge:",DODGE_HINT,"$1{Dodge}:");
  return replaceAllIf(out,"Confirm:",CONFIRM_HINT,"$1{Confirm}:");
 }
 // One left-to-right pass: a resolved label is never scanned again, so a
 // label that happens to spell another token's text stays as it is.
 private static String resolveTokens(String text,java.util.function.Function<String,String> labels) {
  StringBuilder out=new StringBuilder(text.length()+16);
  int i=0;
  while(i<text.length()) {
   char c=text.charAt(i);
   if(c=='{') {
    int close=text.indexOf('}',i+1);
    if(close>i) {
     String name=text.substring(i+1,close);
     for(String action:TOKEN_ACTIONS) if(action.equals(name)) { out.append(labels.apply(action)); i=close+1; c=0; break; }
     if(c==0) continue;
    }
   }
   out.append(c); ++i;
  }
  return out.toString();
 }
 /** True when the opening's own text already names the press that moves it
  * on (the arrival footer, the moves-practice offer, an answer prompt). The
  * activity's generic "Press X or R1: continue" footer then stays off, so
  * the first screen never names the same button twice (2026-12-14). */
 static boolean openingNamesContinue(String opening) {
  if(opening==null) return false;
  return opening.contains("Press Confirm") || opening.contains("press Confirm") || opening.contains("{Confirm}");
 }
 static String readable(String line) { return readable(line,HudText::defaultLabel); }
 static String readable(String line,java.util.function.Function<String,String> labels) {
  if(line.startsWith("KURU KURU RAMEN COUNTER")) return "Kuru Kuru Ramen\nPay with noodle tickets.";
  if(line.startsWith("COUNTER COOK: ")) return "Cook\n“"+line.substring("COUNTER COOK: ".length())+"”\n";
  if(line.startsWith("MENU: ")) {
   StringBuilder menu=new StringBuilder("Menu\n");
   for(String item:line.substring(6).split("\\|")) {
    java.util.regex.Matcher food=MENU_FOOD.matcher(item.trim());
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
  // D16 (hardware 2026-12-11): every authored phrase first becomes an
  // {Action} token and the tokens resolve last, in one pass. Resolving
  // phrases straight to labels let a later phrase rule rewrite a label
  // an earlier rule had just inserted: on an Xbox or generic pad the
  // retreat line became "Press X to return..." (Collect is X there) and
  // the "Press X to" rule then turned it into "Press A to return...",
  // naming Confirm for a Collect action. "Action (PlayStation label)"
  // phrases ("Confirm (X)", "Square (Collect)") were never rewritten,
  // so non-Sony pads read PlayStation names there. The retreat line
  // with "(Collect)" names the Retreat button (touch: Return to Market),
  // and a label that repeats its action ("Guard (Guard)") collapses.
  String tokens=buttonPhrases(line).replace("Cross/R1","Press {Confirm} / {Throw}").replace("Cross to","Press {Confirm} to").replace("Cross:","Press {Confirm}:").replace("Cross or","Press {Confirm} or").replace("Circle:","{Dodge}:").replace("Square picks","{Collect} picks").replace("Square or CANAL MOMENT","{Collect} or CANAL MOMENT").replace("Square (or RAMEN COUNTER again):","{Collect} (or RAMEN COUNTER again):").replace("Square / RAMEN COUNTER:","{Collect} / RAMEN COUNTER:").replace("Square still observes","{Collect} still observes").replace("Square: ramen counter","{Collect}: ramen counter").replace("Press Square (Collect) to return to the Market","Press {Retreat} to return to the Market").replace("Press Square to return to the Market","Press {Retreat} to return to the Market").replace("Press X to","Press {Confirm} to").replace("Triangle (Soy sauce binding)","{Soy sauce} (Soy sauce binding)").replace("L2: explore","{Explore}: explore")
   .replace("Confirm (X)","Confirm ({Confirm})").replace("Square (Collect)","{Collect} (Collect)").replace("Collect (Square)","Collect ({Collect})").replace("Dodge (Circle)","Dodge ({Dodge})").replace("Guard (L1)","Guard ({Guard})").replace("Aim (L2)","Aim ({Explore})").replace("Throw (R1)","Throw ({Throw})").replace("Charge (R2)","Charge ({Charge})");
  tokens=replaceAllIf(tokens," #",HEX_TAG,"");
  String out=replaceAllIf(replaceAllIf(resolveTokens(tokens,labels)," (",REPEATED_LABEL,"$1"),"[",VOICE_TAG,"")
   .replace(" | ","  ·  ");
  return out.startsWith(">")?LEAD_CHEVRONS.matcher(out).replaceAll("› "):out;
 }
 private static final java.util.regex.Pattern MENU_FOOD=java.util.regex.Pattern.compile("(.+?) (\\d+)t \\+(\\d+)"),HEX_TAG=java.util.regex.Pattern.compile(" #[0-9A-Fa-f]{6}"),REPEATED_LABEL=java.util.regex.Pattern.compile("\\b(Confirm|Dodge|Collect|Guard|Throw|Charge) \\(\\1\\)"),VOICE_TAG=java.util.regex.Pattern.compile("\\[(SHOUT|EXCITED|WHISPER|LAUGH|THOUGHTFUL|NEUTRAL)\\] ?"),LEAD_CHEVRONS=java.util.regex.Pattern.compile("^>+ ?");
}

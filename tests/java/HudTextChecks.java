package com.ramentime.game.controllers;
/** Run directly on the host; verifies copy contracts without Android mocks. */
public final class HudTextChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  check(HudText.title("RAMEN TIME | PHOENIX FLOWER - PHASE II HP 234\nbody").equals("Phoenix Flower"),"boss title excludes technical status");
  check(HudText.partyLine("P1 June | HP 35 | Eggs 14"),"party readout is recognized");
  check(!HudText.partyLine("Do not feed human ramen to cats."),"dialogue cannot become a party card");
  check(HudText.readable("KURU KURU RAMEN COUNTER - prices in noodle tickets | Woostah, MA 01610 | 508-555-RAMN").equals("Kuru Kuru Ramen\nPay with noodle tickets."),"counter header reads as the Kuru Kuru shop name");
  check(HudText.readable("Do not feed human ramen to cats.").equals("Do not feed human ramen to cats."),"safety wording is preserved");
  check(HudText.readable("MENU: Ajitama 1t +8 | Shoyu Ramen 4t +35 |").equals("Menu\nAjitama: 1 ticket, +8 fullness\nShoyu Ramen: 4 tickets, +35 fullness"),"food prices and fullness are readable without changing values");
  check(HudText.readable("COUNTER COOK: Eat something.").contains("Eat something."),"authored cook dialogue is preserved");
  check(HudText.readable("> Buy Antidote").startsWith("\u203a "),"selected menu option keeps its selection marker");
  check(HudText.readable(">> UI Scale: Normal").equals("\u203a UI Scale: Normal"),"D11 fix: Settings double chevron renders as a single clean focus marker");
  check(HudText.title("RAMEN TIME | POLTRIUMPH - PHASE III HP 5").equals("Poltriumph"),"final boss title remains compact");
  check(HudText.readable("CONVERSATION | Mira #AABBCC [WHISPER] hello").equals("CONVERSATION  ·  Mira hello"),"presentation metadata is hidden, dialogue remains");
  check(HudText.readable("Cross/R1: continue.").startsWith("Press X"),"confirmation instruction uses Press X");
  check(HudText.readable("College of the Holy Cross").equals("College of the Holy Cross"),"button wording does not rename places");
  check(HudText.partyLine("P5 Noor | HP 40 | Eggs 3"),"party readout is recognized for slot 5");
  check(HudText.partyLine("P10 Reed | HP 40 | Eggs 3"),"party readout is recognized for slot 10");
  check(HudText.partyLine("P12 Lou | HP 40 | Eggs 3"),"party readout is recognized for slot 12");
  check(!HudText.partyLine("P0 June | HP 40 | Eggs 3"),"slot 0 is not a party readout");
  check(!HudText.partyLine("P13 X | HP 40 | Eggs 3"),"slot 13 is not a party readout");
  // A18: button names render through the live bindings; at default
  // bindings the output is unchanged; prose (place names, flavor
  // lines) is never rewritten, even under a remap.
  check(HudText.readable("Circle: leave.").equals("Circle: leave."),"default Dodge label is a no-op");
  check(HudText.readable("Square picks them up.").equals("Square picks them up."),"default Collect label is a no-op");
  check(HudText.readable("Press X to continue.").equals("Press X to continue."),"default Confirm label is a no-op");
  java.util.Map<String,String> remap=java.util.Map.of("Confirm","R3","Dodge","L3","Collect","R2","Soy sauce","Start","Throw","L1","Explore","Select");
  java.util.function.Function<String,String> labels=action->remap.getOrDefault(action,action);
  check(HudText.readable("Left stick up/down: choose | Cross/R1: decide | Circle: leave.",labels).equals("Left stick up/down: choose  \u00b7  Press R3 / L1: decide  \u00b7  L3: leave."),"remapped confirm/throw/dodge render");
  check(HudText.readable("Square picks them up. Fight!",labels).equals("R2 picks them up. Fight!"),"remapped Collect renders in the egg line");
  check(HudText.readable("Press X to continue.",labels).equals("Press R3 to continue."),"remapped Confirm renders in the arrival footer");
  check(HudText.readable("Triangle (Soy sauce binding) / EXPLORE DISTRICT: walk.",labels).equals("Start (Soy sauce binding) / EXPLORE DISTRICT: walk."),"remapped Soy renders");
  check(HudText.readable("Cross: retry | Square: ramen counter | L2: explore",labels).equals("Press R3: retry  \u00b7  R2: ramen counter  \u00b7  Select: explore"),"remapped result footer renders");
  check(HudText.readable("Dodge/Circle: mount or dismount your scooter.",labels).equals("Dodge/L3: mount or dismount your scooter."),"remapped Dodge renders after the action name");
  check(HudText.readable("Confirm or Circle: back to the counter.",labels).equals("R3 or L3: back to the counter."),"remapped Confirm and Dodge render as buttons in the choice line");
  check(HudText.readable("Square still observes customer afterward.",labels).equals("R2 still observes customer afterward."),"remapped Collect renders in the cat footer");
  check(HudText.readable("Square or CANAL MOMENT nearby: observe.",labels).equals("R2 or CANAL MOMENT nearby: observe."),"remapped Collect renders in the chat line");
  check(HudText.readable("Kelley Square - the square, the circle, the negotiations",labels).equals("Kelley Square - the square, the circle, the negotiations"),"place and flavor wording is never rewritten");
  check(HudText.readable("Cross-streets: Main Street joins Kelley Square to the Common.",labels).equals("Cross-streets: Main Street joins Kelley Square to the Common."),"cross-street wording is never rewritten");
  check(HudText.readable("Washington Square, Worcester, Massachusetts",labels).equals("Washington Square, Worcester, Massachusetts"),"Washington Square is never rewritten");
  check(HudText.readable("The Burnside Fountain stood in Central Square until 1969.",labels).equals("The Burnside Fountain stood in Central Square until 1969."),"Central Square is never rewritten");
  check(HudText.readable("College of the Holy Cross",labels).equals("College of the Holy Cross"),"Holy Cross is never rewritten under a remap");
  check(HudText.readable("Crossfire",labels).equals("Crossfire"),"a word starting with Cross is never rewritten");
  // Feel Alive Batch E: {Action} tokens (the moves tutorial) render
  // through the live bindings like every other control phrase.
  check(HudText.readable("Press {Throw} to throw an egg.").equals("Press R1 to throw an egg."),"the Throw token renders the default label");
  check(HudText.readable("{Confirm} {Dodge} {Collect} {Soy sauce} {Throw} {Guard} {Explore} {Map} {Pause} {Charge}").equals("X Circle Square Triangle R1 L1 L2 Button 1 Start R2"),"every action token renders its default label");
  check(HudText.readable("Press {Confirm} or {Dodge}.",labels).equals("Press R3 or L3."),"remapped Confirm/Dodge tokens render");
  check(HudText.readable("Hold {Guard} to brace. {Map} opens the map.",labels).equals("Hold Guard to brace. Map opens the map."),"unmapped actions render their own names");
  check(HudText.readable("{BOGUS} stays.").equals("{BOGUS} stays."),"an unknown brace token is never rewritten");
  check(HudText.readable("[SHOUT] Press {Confirm}!").equals("Press X!"),"a tone tag strips beside a token");
  check(HudText.readable("Lesson 1 of 12: Walk").equals("Lesson 1 of 12: Walk"),"tutorial lesson headings pass through unchanged");
  // F3 cursor spans (hardware session 2026-11-26): every cursor panel reports a span; fight and plain text report none.
  String miss="MISS RAMEN\nP1 June Fullness 39 PECKISH\n  > Order #812 - 4 tickets";
  int[] missSpan=HudText.selectionSpan(miss);
  check(missSpan!=null && miss.substring(missSpan[0],missSpan[1]).startsWith("  > Order #812"),"the Miss cursor line is the span");
  String counter="P1 June Fullness 39 PECKISH  ·  Tickets 0  ·  Tray 2/6: #812 x2  ·  > Eat #812 (have 2)";
  int[] counterSpan=HudText.selectionSpan(counter);
  check(counterSpan!=null && counter.substring(counterSpan[0],counterSpan[1]).startsWith("> Eat #812"),"the rendered counter cursor segment is the span");
  String builder="BOWL BUILDER\nP1 June  ·  Bowl: > Ceramic  ·  Slots 2";
  int[] builderSpan=HudText.selectionSpan(builder);
  check(builderSpan!=null && builder.substring(builderSpan[0],builderSpan[1]).startsWith("> Ceramic"),"the Bowl Builder cursor segment is the span");
  String choice="Story\n› Ask which special he is considering\n  Let him compare quietly";
  int[] choiceSpan=HudText.selectionSpan(choice);
  check(choiceSpan!=null && choice.substring(choiceSpan[0],choiceSpan[1]).startsWith("› Ask"),"the choice cursor row is the span");
  check(HudText.selectionSpan("P1 June  ·  HP 35  ·  Eggs 14")==null,"fight text has no cursor span");
  check(HudText.selectionSpan("Cole: Dry off inside for a minute.")==null,"plain dialogue has no cursor span");
  String before="BOWL BUILDER\nP1 June  ·  Bowl: > Ceramic\nP2 Theo  ·  Bowl: > Stone";
  String after="BOWL BUILDER\nP1 June  ·  Bowl: > Ceramic\nP2 Theo  ·  Bowl: > Iron";
  int[] changed=HudText.changedSelectionSpan(before,after);
  check(changed!=null && after.substring(changed[0],changed[1]).startsWith("> Iron"),"the reveal targets the cursor segment that changed");
  // F2 styling eligibility: inline cursor segments style like rows; leading-marker rows are already styled.
  check(HudText.styleSelectionSpan(counter,counterSpan),"the bare counter cursor segment is style-eligible");
  check(HudText.styleSelectionSpan(miss,missSpan),"the Miss cursor segment is style-eligible");
  check(HudText.styleSelectionSpan(builder,builderSpan),"the Bowl Builder cursor segment is style-eligible");
  check(!HudText.styleSelectionSpan(choice,choiceSpan),"a leading-marker row is already styled as a row");
  check(!HudText.styleSelectionSpan(counter,null),"no span means no styling");
  check(!HudText.styleSelectionSpan("plain",new int[]{0,99}),"an out-of-range span means no styling");
  // Touch-only button names (emulator touch pass 2026-12-09): the arrival
  // told a touch player "Press X" / "Press Circle" while the buttons read
  // Interact and Dodge / Back.
  java.util.function.Function<String,String> touch=a->{ String t=HudText.touchLabel(a); return t!=null?t:HudText.defaultLabel(a); };
  check("Interact".equals(HudText.touchLabel("Confirm")) && "Dodge / Back".equals(HudText.touchLabel("Dodge")) && "Pick Up Eggs".equals(HudText.touchLabel("Collect")),"touch names the on-screen Interact, Dodge / Back and Pick Up Eggs buttons");
  check(HudText.touchLabel("Throw")==null,"Throw has no button; it keeps the controller label and its authored tap hint");
  check("Explore District".equals(HudText.touchLabel("Explore")) && "Soy Sauces".equals(HudText.touchLabel("Soy sauce")),"touch names the on-screen Explore District and Soy Sauces buttons");
  check(HudText.readable("Press {Explore} to leave the market.",touch).equals("Press Explore District to leave the market."),"touch: the explore prompt names the Explore District button");
  check(HudText.readable("Page 1 of 3 - Press X to continue.",touch).equals("Page 1 of 3 - Press Interact to continue."),"touch: the arrival page prompt names Interact");
  check(HudText.readable("New here? Press {Dodge} for moves practice, or press {Confirm} to start lunch.",touch).equals("New here? Press Dodge / Back for moves practice, or press Interact to start lunch."),"touch: the moves-practice offer names the touch buttons");
  java.util.function.Function<String,String> sonyGlyph=action->PadLabels.visualLabel(PadLabels.Family.SONY,action.equals("Dodge")?97:96);
  check(HudText.readable("New here? Press {Dodge} for moves practice, or press {Confirm} to start lunch.",sonyGlyph)
   .equals("New here? Press ◯ for moves practice, or press ✕ to start lunch."),"Sony: the offer draws exactly one glyph per action");
  check(PadLabels.visualLabel(PadLabels.Family.XBOX,96).equals("A"),"Xbox: the visual button follows the attached pad");
  check(HudText.readable("A boss waits just inside. Press Square to return to the Market if you need to leave.",touch).contains("Press Return to Market to return to the Market"),"touch: the retreat names the Return to Market button");
  check(HudText.readable("A boss waits just inside. Press Square to return to the Market if you need to leave.").contains("Press Square to return to the Market"),"controller: the retreat keeps Square at default bindings");
  check(HudText.readable("Page 1 of 3 - Press X to continue.").equals("Page 1 of 3 - Press X to continue."),"controller: default bindings are unchanged");
  check(HudText.readable("Press Square to return to the Market",a->a.equals("Retreat")?"Triangle":HudText.defaultLabel(a)).equals("Press Triangle to return to the Market"),"a remapped Collect renames the retreat phrase");
  // D16 (hardware 2026-12-11, Xbox pad): the retreat line read "Press A
  // to return to the Market". The Retreat label (X on Xbox) was put in
  // first and the "Press X to" rule then rewrote it to Confirm's A.
  // Phrases now become tokens and resolve once at the end.
  java.util.function.Function<String,String> xbox=a->{ switch(a){ case "Confirm": return "A"; case "Dodge": return "B"; case "Collect": case "Retreat": return "X"; case "Soy sauce": return "Y"; case "Throw": return "RB"; case "Guard": return "LB"; case "Explore": return "LT"; case "Charge": return "RT"; default: return HudText.defaultLabel(a); } };
  java.util.function.Function<String,String> nintendo=a->{ switch(a){ case "Confirm": return "B"; case "Dodge": return "A"; case "Collect": case "Retreat": return "Y"; case "Soy sauce": return "X"; case "Throw": return "R"; case "Guard": return "L"; case "Explore": return "ZL"; case "Charge": return "ZR"; default: return HudText.defaultLabel(a); } };
  String retreat="A boss waits just inside. Press Square to return to the Market if you need to leave.";
  check(HudText.readable(retreat,xbox).contains("Press X to return to the Market"),"D16 Xbox: the retreat names Collect's X, not Confirm's A");
  check(HudText.readable(retreat,nintendo).contains("Press Y to return to the Market"),"D16 Nintendo: the retreat names Collect's Y");
  check(HudText.readable("Page 1 of 3 - Press X to continue.",xbox).equals("Page 1 of 3 - Press A to continue."),"Xbox: Press X to continue still names Confirm");
  check(HudText.readable("Page 1 of 3 - Press X to continue.",nintendo).equals("Page 1 of 3 - Press B to continue."),"Nintendo: Press X to continue names Confirm's B");
  check(HudText.readable("Cross/R1: decide",xbox).equals("Press A / RB: decide"),"Xbox: Cross/R1 still converts");
  check(HudText.readable("Confirm (X) to order. Square (Collect) picks up eggs.",xbox).equals("Confirm (A) to order. X (Collect) picks up eggs."),"Xbox: Action (PlayStation label) phrases name the pad's buttons");
  check(HudText.readable("Guard (L1), Explore/Aim (L2), Dodge (Circle), Throw (R1), Charge (R2), Collect (Square)",nintendo).equals("Guard (L), Explore/Aim (ZL), Dodge (A), Throw (R), Charge (ZR), Collect (Y)"),"Nintendo: every Action (label) phrase converts");
  check(HudText.readable("Confirm (X) to order. Square (Collect) picks up eggs.").equals("Confirm (X) to order. Square (Collect) picks up eggs."),"Sony: Action (label) phrases are unchanged");
  check(HudText.readable("Press {Collect} then {Confirm}",a->a.equals("Collect")?"{Confirm}":HudText.defaultLabel(a)).equals("Press {Confirm} then X"),"a resolved label is not resolved again");
  check(HudText.readable("A {Nonsense} token and a { brace").equals("A {Nonsense} token and a { brace"),"unknown tokens and stray braces pass through");
  check(HudText.readable("Press Square (Collect) to return to the Market.",touch).equals("Press Return to Market to return to the Market."),"touch: the (Collect) retreat line names the Return to Market button");
  check(HudText.readable("Press Square (Collect) to return to the Market.",xbox).equals("Press X to return to the Market."),"Xbox: the (Collect) retreat line names X");
  check(HudText.readable("hold Guard (L1) + Confirm",touch).equals("hold Guard + Interact"),"touch: the combo names both on-screen buttons (2026-12-14: Confirm is the Interact button)");
  // Text depth 2: a long head line is body text, not a title; the
  // title keeps only its short label and nothing is truncated.
  String longHead="Next: Return to the Worcester Public Market, step inside the Kuru Kuru Ramen Counter, and order again.\nWALKING | Portland Street";
  check(HudText.headInBody(longHead),"a long objective head renders in the body");
  check(HudText.title(longHead).equals("Next"),"a long objective head titles by its label");
  check(!HudText.headInBody("WALKING | Canal\nbody"),"a title-length head stays the title");
  check(HudText.title("WALKING | Canal\nbody").equals("WALKING  ·  Canal"),"a title-length head titles as before");
  check(HudText.title("A very long opening sentence with no label at all in it, running well past title length for sure.\nbody").equals("Details"),"an unlabeled long head titles as Details");
  // D9 (fight allocations): the HUD regexes are compiled once and skipped when their literal
  // anchor is absent. Each guarded rewrite still fires when present; expected values are the
  // pre-D9 outputs (an old-vs-new run over 23,000 authored and synthetic lines matched exactly).
  java.util.function.Function<String,String> named=action->action;
  check(HudText.readable("Hold Guard (L1) to block.",named).equals("Hold Guard to block."),"D9: a label repeating its action still collapses");
  check(HudText.readable("Press Confirm (X) to talk.").equals("Press X to talk."),"D9: a press verb with a bracketed label still becomes the token");
  check(HudText.readable("Mira #A1b2C3 waves.").equals("Mira waves."),"D9: a colour tag is still stripped");
  check(HudText.readable("[LAUGH] Ha! [SHOUT]").equals("Ha! "),"D9: voice tags are still stripped");
  check(HudText.readable("> > not leading").equals("\u203a > not leading"),"D9: only the leading chevron run becomes the marker");
  check(HudText.readable("Cook: [EXCITED]Go").equals("Cook: Go"),"D9: a tag with no trailing space is stripped");
  check(HudText.title("RAMEN TIME | RAIL CONDUCTOR HP 812 ENRAGED\nP1").equals("Rail Conductor Enraged"),"D9: the boss title still drops the HP number");
  check(HudText.partyLine("P2 Teddy | HP 0 | Eggs 9 +2 eggs") && !HudText.partyLine("P2 Teddy | HP 0") && !HudText.partyLine("Teddy P2 | HP 0 | Eggs 9"),"D9: the party-line anchors never reject a real row");
  check(java.util.Arrays.equals(HudText.selectionSpan("Pause line\n\u203a Resume\nQuit"),new int[]{11,19}),"D9: the pause marker row is still found");
  check(java.util.Arrays.equals(HudText.selectionSpan("Order\n  > Shoyu"),new int[]{6,15}),"D9: the Miss cursor row is still found");
  check(HudText.selectionSpan("Fight!\nP1 June HP 40")==null,"D9: fight text has no cursor");
  for(String s:new String[]{"","a","a\nb","\nb","a\n","a\nb\nc"}) check(HudText.firstLine(s).equals(s.split("\n",2)[0]),"D9: firstLine matches split for ["+s+"]");
  System.out.println("HUD text checks="+checks+" PASS");
 }
}

package com.ramentime.game.controllers;

import java.util.List;
import java.util.Map;
import java.util.function.Function;

/** Button symbols in prompts (2026-12-14). Host checks for the marker
 * format, and for readable() turning every authored button phrase into a
 * token so each prompt names its button once, as a symbol. Android-free. */
public final class ButtonGlyphsChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static int count(String text,String part) { int n=0; for(int i=text.indexOf(part);i>=0;i=text.indexOf(part,i+1)) n++; return n; }

 // Keycodes as Android numbers them (KeyEvent.KEYCODE_BUTTON_*).
 private static final int BUTTON_A=96,BUTTON_B=97,BUTTON_X=99,BUTTON_Y=100,BUTTON_L1=102,BUTTON_R1=103,BUTTON_L2=104,BUTTON_R2=105,BUTTON_START=108,BUTTON_THUMBR=107;

 public static void main(String[] args) {
  // 1. Marker runs round-trip and never leak into plain text.
  String a=ButtonGlyphs.mark(BUTTON_A,false,"A");
  check(!a.equals("A") && ButtonGlyphs.hasMarker(a),"a pad button becomes a marked run");
  check(ButtonGlyphs.plain("Press "+a+" to continue.").equals("Press A to continue."),"plain() keeps the label and drops the markers");
  List<ButtonGlyphs.Mark> marks=ButtonGlyphs.marks("Press "+a+" or "+ButtonGlyphs.mark(BUTTON_R1,false,"RB")+".");
  check(marks.size()==2,"two runs parse as two marks");
  check(marks.get(0).start==6 && marks.get(0).end==7 && marks.get(0).keyCode==BUTTON_A && !marks.get(0).shapes,"first mark covers the A label");
  check(marks.get(1).label.equals("RB") && marks.get(1).keyCode==BUTTON_R1,"second mark covers the RB label");
  String sony=ButtonGlyphs.mark(BUTTON_A,true,"X");
  check(ButtonGlyphs.marks(sony).get(0).shapes,"a Sony run asks for shapes");
  check(ButtonGlyphs.mark(BUTTON_A,false,"").isEmpty() && ButtonGlyphs.mark(BUTTON_A,false,null).isEmpty(),"an empty label stays empty");
  check(ButtonGlyphs.mark(-1,false,"Tap").equals("Tap") && ButtonGlyphs.mark(5000,false,"Tap").equals("Tap"),"an out-of-range keycode keeps plain text");
  check(ButtonGlyphs.plain(ButtonGlyphs.mark(BUTTON_A,false,a)).equals("A"),"marking a marked label never nests");
  String unterminated="Press "+ButtonGlyphs.OPEN+(char)(0xE100+BUTTON_A)+ButtonGlyphs.LETTERS+"A to go";
  check(ButtonGlyphs.plain(unterminated).equals("Press A to go"),"an unterminated run keeps its text and drops the marker chars");
  check(ButtonGlyphs.marks(unterminated).isEmpty(),"an unterminated run draws no symbol");
  check(ButtonGlyphs.plain("Press "+ButtonGlyphs.CLOSE+"X").equals("Press X"),"a stray CLOSE is dropped");
  check(ButtonGlyphs.plain("College of the Holy Cross").equals("College of the Holy Cross"),"text without markers is untouched");
  check(VoicePolicy.clean("Press "+a+" to continue.").equals("Press A to continue."),"voice reads the label, never the marker chars");

  // 2. An Xbox pad resolved through readable(): every button names itself
  //    once and no PlayStation word is left behind.
  Map<String,String> xbox=Map.ofEntries(Map.entry("Confirm",ButtonGlyphs.mark(BUTTON_A,false,"A")),Map.entry("Dodge",ButtonGlyphs.mark(BUTTON_B,false,"B")),
   Map.entry("Collect",ButtonGlyphs.mark(BUTTON_X,false,"X")),Map.entry("Retreat",ButtonGlyphs.mark(BUTTON_X,false,"X")),Map.entry("Soy sauce",ButtonGlyphs.mark(BUTTON_Y,false,"Y")),
   Map.entry("Throw",ButtonGlyphs.mark(BUTTON_R1,false,"RB")),Map.entry("Guard",ButtonGlyphs.mark(BUTTON_L1,false,"LB")),Map.entry("Explore",ButtonGlyphs.mark(BUTTON_L2,false,"LT")),
   Map.entry("Charge",ButtonGlyphs.mark(BUTTON_R2,false,"RT")),Map.entry("Pause",ButtonGlyphs.mark(BUTTON_START,false,"Menu")),Map.entry("Map",ButtonGlyphs.mark(BUTTON_START,false,"View")),
   Map.entry("Lock on",ButtonGlyphs.mark(BUTTON_THUMBR,false,"RS")));
  Function<String,String> pad=action->xbox.getOrDefault(action,action);
  // The user's report: the first screen said "press X" twice.
  String offer=HudText.readable("New here? Press {Dodge} for moves practice, or press {Confirm} to start lunch.",pad);
  check(ButtonGlyphs.plain(offer).equals("New here? Press B for moves practice, or press A to start lunch."),"the practice offer names each button once: "+ButtonGlyphs.plain(offer));
  check(ButtonGlyphs.marks(offer).size()==2,"the practice offer draws two symbols");
  String legacyOffer=HudText.readable("New here? Press {Dodge} (Circle) for moves practice, or press {Confirm} (X) to start lunch.",pad);
  check(ButtonGlyphs.plain(legacyOffer).equals(ButtonGlyphs.plain(offer)),"a token followed by its PlayStation label in brackets never prints the button twice");
  String arrival=ButtonGlyphs.plain(HudText.readable("Page 1 of 3. Press Confirm (X) to continue.",pad));
  check(arrival.equals("Page 1 of 3. Press A to continue."),"the arrival footer reads Press A once: "+arrival);
  String guide=ButtonGlyphs.plain(HudText.readable("Next: Press Confirm (X) to finish the arrival story.",pad));
  check(guide.equals("Next: Press A to finish the arrival story.") && count(guide,"A ")==1,"the world guide names Confirm once: "+guide);
  String brace=ButtonGlyphs.plain(HudText.readable("Hold Guard (L1) + Confirm (X) to brace.",pad));
  check(brace.equals("Hold LB + A to brace."),"guard combo reads as the pad's buttons: "+brace);
  String eggs=ButtonGlyphs.plain(HudText.readable("Square picks them up, R1 throws, Circle dodges, hold R2 to charge, L1 guards.",pad));
  check(eggs.equals("X picks them up, RB throws, B dodges, hold RT to charge, LB guards."),"egg controls read as the pad's buttons: "+eggs);
  String choose=ButtonGlyphs.plain(HudText.readable("Left stick up/down: choose | Cross/R1: decide | Circle: leave.",pad));
  check(!choose.contains("Cross") && !choose.contains("Circle") && choose.contains("A") && choose.contains("B: leave"),"choice footer drops PlayStation words: "+choose);
  String mount=ButtonGlyphs.plain(HudText.readable("Dodge/Circle: mount or dismount your scooter.",pad));
  check(mount.equals("Dodge/B: mount or dismount your scooter."),"scooter hint keeps its legend and names the button once: "+mount);
  String lockOn=ButtonGlyphs.plain(HudText.readable("Press R3 to lock on.",pad));
  check(lockOn.equals("Press RS to lock on."),"lock-on names the pad's stick click: "+lockOn);
  String retreat=ButtonGlyphs.plain(HudText.readable("Press Square (Collect) to return to the Market.",pad));
  check(retreat.equals("Press X to return to the Market."),"retreat line names Collect once: "+retreat);
  String legend=ButtonGlyphs.plain(HudText.readable("Antidote (L1+X), Charge (R2), Ladle = Dodge (Circle)",pad));
  check(legend.contains("Charge (RT)") && legend.contains("Dodge (B)") && !legend.contains("R2") && !legend.contains("Circle"),"a control legend keeps its action words with the pad's button in brackets: "+legend);
  String hint=ButtonGlyphs.plain(HudText.readable("Confirm: next | Circle: leave",pad));
  check(hint.startsWith("A: next"),"a Confirm key hint draws the button: "+hint);
  check(HudText.readable("PRESS CONFIRM!",pad).equals("PRESS CONFIRM!"),"the QTE cue word is left to the QTE glyph");
  check(HudText.readable("College of the Holy Cross, Kelley Square",pad).equals("College of the Holy Cross, Kelley Square"),"place names are never rewritten");

  // 3. Opening footer suppression: when the page already names its
  //    continue press, the generic footer stays off.
  check(HudText.openingNamesContinue("Page 1 of 3. Press Confirm (X) to continue."),"the arrival page names its continue press");
  check(HudText.openingNamesContinue("New here? Press {Dodge} for moves practice, or press {Confirm} to start lunch."),"the practice offer names its continue press");
  check(!HudText.openingNamesContinue("The rain has not stopped since Tuesday."),"a plain story page keeps the generic footer");
  check(!HudText.openingNamesContinue(null),"no opening text keeps the footer");

  System.out.println("ButtonGlyphsChecks: "+checks+" checks passed");
 }
}

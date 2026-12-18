package com.ramentime.game.controllers;
public final class MenuControlsChecks {
 private static String readSource(String relative) throws Exception {
  java.nio.file.Path dir=java.nio.file.Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  while(dir!=null && !java.nio.file.Files.exists(dir.resolve(relative))) dir=dir.getParent();
  if(dir==null) throw new AssertionError("repo root not found for "+relative);
  return new String(java.nio.file.Files.readAllBytes(dir.resolve(relative)),java.nio.charset.StandardCharsets.UTF_8).replace("\r\n","\n"); // a Windows autocrlf checkout must match the same "\n" anchors
 }
 public static void main(String[] args) throws Exception {
  int checks=0;
  for(float stick:new float[]{0,-1,1}) for(float hat:new float[]{0,-1,1}) {
   if(MenuControls.vertical(stick,hat,true,false)!=-1) throw new AssertionError("D-pad up"); ++checks;
   if(MenuControls.vertical(stick,hat,false,true)!=1) throw new AssertionError("D-pad down"); ++checks;
   float expected=hat!=0?hat:stick;
   if(MenuControls.vertical(stick,hat,false,false)!=expected) throw new AssertionError("hat/stick routing"); ++checks;
   if(MenuControls.horizontal(stick,hat,true,false)!=-1) throw new AssertionError("D-pad left"); ++checks;
   if(MenuControls.horizontal(stick,hat,false,true)!=1) throw new AssertionError("D-pad right"); ++checks;
   if(MenuControls.horizontal(stick,hat,false,false)!=expected) throw new AssertionError("horizontal hat/stick routing"); ++checks;
  }
  if(MenuControls.vertical(Float.NaN,Float.NaN,false,false)!=0) throw new AssertionError("invalid axis"); ++checks;
  if(MenuControls.horizontal(Float.NaN,Float.NaN,false,false)!=0) throw new AssertionError("invalid horizontal axis"); ++checks;
  if(MenuControls.actor(new int[]{-1,8,-1,-1})!=1) throw new AssertionError("connected actor"); ++checks;
  if(MenuControls.actor(new int[]{-1,-1,-1,-1})!=0) throw new AssertionError("touch fallback actor"); ++checks;
  if(!MenuControls.touchFallback(-1) || MenuControls.touchFallback(8)) throw new AssertionError("reserved identity is separate from connectivity"); ++checks;
  for(int panel=0;panel<=5;panel++) {
   if(MenuControls.counterTitle(panel,false).equals(MenuControls.counterTitle(panel,true))) throw new AssertionError("pause refresh must not be suppressed as identical counter text"); ++checks;
  }
  // Counter footer (2026-12-18): panel 1 already states its controls in
  // the native text, so no second footer and no stale "fight the chicken".
  if(!MenuControls.counterFooter(1,"Circle").isEmpty()) throw new AssertionError("panel 1 has no Java footer"); ++checks;
  for(int panel=0;panel<=5;panel++) if(MenuControls.counterFooter(panel,"Circle").contains("Golden Chicken")) throw new AssertionError("no counter footer tells the party to fight the chicken"); ++checks;
  for(int panel=2;panel<=4;panel++) if(!MenuControls.counterFooter(panel,"Circle").equals("D-pad / left stick: choose | Confirm: select | Circle or Back to counter: close this panel.")) throw new AssertionError("panels 2-4 keep their close line"); ++checks;
  if(!MenuControls.counterFooter(5,"Circle").equals("D-pad / left stick: choose | Confirm: continue")) throw new AssertionError("pending story modal keeps Confirm: continue"); ++checks;
  {
   String game=readSource("app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
   if(game.contains("Use Challenge the Golden Chicken again to fight.") || !game.contains("String counterFooter=MenuControls.counterFooter(counterPanel,glyphName(\"Dodge\"));")) throw new AssertionError("the counter HUD takes its footer from counterFooter"); ++checks;
   String restaurant=readSource("gameplay/restaurant.h");
   if(!restaurant.contains("Stick up/down: choose. Confirm: act. Dodge: leave the counter.")) throw new AssertionError("the native counter text still states its controls"); ++checks;
  }
  // Touch pause bar (touch audit 2026-12-09): pause panels other than the
  // journal had no touch Up/Select/Down/Back, so Settings and QA Lab rows
  // were unreachable by touch. The bar shows for a touch slot (including a
  // disconnected P1 in a hybrid party) except on the journal, which has
  // its own bar.
  for(int panel=0;panel<=5;panel++) {
   if(MenuControls.touchPauseBarShown(true,true,panel)!=(panel!=2)) throw new AssertionError("touch pause bar panel "+panel); ++checks;
   if(MenuControls.touchPauseBarShown(false,true,panel)) throw new AssertionError("touch pause bar unpaused"); ++checks;
   if(MenuControls.touchPauseBarShown(true,false,panel)) throw new AssertionError("touch pause bar without a touch slot"); ++checks;
  }
  // Antidote two-tap arm: one tap in the scrolling bar must not spend an
  // antidote; the controller path is a deliberate Guard+Confirm combo.
  if(MenuControls.antidoteTapArms(0,1000)!=true) throw new AssertionError("first antidote tap arms"); ++checks;
  if(MenuControls.antidoteTapArms(1000,3999)!=false) throw new AssertionError("second antidote tap inside the window uses"); ++checks;
  if(MenuControls.antidoteTapArms(1000,4001)!=true) throw new AssertionError("stale antidote arm re-arms instead of using"); ++checks;
  // Refused RAMEN COUNTER tap (2026-12-18): the reason stays up for four
  // seconds on every HUD, not one refresh, and never before it happened.
  if(!MenuControls.refusalFresh(1000,1000) || !MenuControls.refusalFresh(1000,4999)) throw new AssertionError("refusal shows for four seconds"); ++checks;
  if(MenuControls.refusalFresh(1000,5000) || MenuControls.refusalFresh(1000,999) || MenuControls.refusalFresh(0,10)) throw new AssertionError("stale, future or unset refusal hides"); ++checks;
  {
   String game=readSource("app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
   if(game.contains("counterWasRefused") || game.split("counterRefusalLine\\(\\)",-1).length!=5) throw new AssertionError("walking, counter and fight HUDs all read counterRefusalLine()"); ++checks;
   if(!game.contains("HudFocus.underTitle(HudFocus.withDisconnected(worldContent,")) throw new AssertionError("the walking HUD shows the refusal under its title"); ++checks;
   if(!game.contains("if(exploreReason.isEmpty()) exploreRefused=false;") || !game.contains("transientText.append(reason).append(\"\\n\"); else exploreRefused=false; }")) throw new AssertionError("an explore refusal clears once nothing refuses, so it never returns unasked"); ++checks;
  }
  // Touch depth pass 2: hybrid fallback is P1's slot, not "no pad anywhere".
  // Touch-only (nobody assigned) keeps touch; a disconnected reserved P1 in a
  // controller party keeps touch; an empty P1 beside assigned pads does not
  // summon touch bars until touch actually joins; a live P1 pad never does.
  if(!MenuControls.touchFallbackActive(new int[]{-1,-1},new String[]{null,null},false)) throw new AssertionError("touch-only party"); ++checks;
  if(!MenuControls.touchFallbackActive(new int[]{-1,8},new String[]{"pad-a","pad-b"},false)) throw new AssertionError("disconnected P1 hybrid"); ++checks;
  if(MenuControls.touchFallbackActive(new int[]{-1,8},new String[]{null,"pad-b"},false)) throw new AssertionError("empty P1 beside pads stays controller"); ++checks;
  if(!MenuControls.touchFallbackActive(new int[]{-1,8},new String[]{null,"pad-b"},true)) throw new AssertionError("touch joined P1 hybrid"); ++checks;
  if(MenuControls.touchFallbackActive(new int[]{7,8},new String[]{"pad-a","pad-b"},true)) throw new AssertionError("live P1 pad is controller primary"); ++checks;
  if(MenuControls.touchFallbackActive(new int[]{7,-1},new String[]{"pad-a",null},false)) throw new AssertionError("P2 empty does not summon P1 touch"); ++checks;
  // Surface taps never fire through pause, map, video, or lost focus.
  if(!MenuControls.surfaceTapAllowed(true,false,false,false)) throw new AssertionError("surface tap live"); ++checks;
  if(MenuControls.surfaceTapAllowed(false,false,false,false)) throw new AssertionError("surface tap unfocused"); ++checks;
  if(MenuControls.surfaceTapAllowed(true,true,false,false)) throw new AssertionError("surface tap paused"); ++checks;
  if(MenuControls.surfaceTapAllowed(true,false,true,false)) throw new AssertionError("surface tap map open"); ++checks;
  if(MenuControls.surfaceTapAllowed(true,false,false,true)) throw new AssertionError("surface tap video"); ++checks;
  // Consequential bar taps arm first, confirm inside the window only.
  if(MenuControls.confirmTap(0,1000)) throw new AssertionError("first tap arms only"); ++checks;
  if(!MenuControls.confirmTap(1000,3999)) throw new AssertionError("second tap inside window confirms"); ++checks;
  if(MenuControls.confirmTap(1000,4001)) throw new AssertionError("stale arm does not confirm"); ++checks;
  if(MenuControls.confirmTap(1000,1000)) throw new AssertionError("same instant is not a second tap"); ++checks;
  // Title focus must read by shape/text, never color alone
  // (menus refinement 2026-12-09): the focused label carries a
  // marker prefix, the unfocused label is the plain base text.
  if(!MenuControls.focusedLabel("Continue game",true).equals("> Continue game")) throw new AssertionError("focused title label carries a marker"); ++checks;
  if(!MenuControls.focusedLabel("Continue game",false).equals("Continue game")) throw new AssertionError("unfocused title label is plain"); ++checks;
  if(!MenuControls.focusedLabel("> Continue game",true).equals("> Continue game")) throw new AssertionError("focus marker never doubles"); ++checks;
  if(!MenuControls.focusedLabel("> Continue game",false).equals("Continue game")) throw new AssertionError("focus marker strips cleanly"); ++checks;
  // Touch depth pass 3: held move buttons survive a surface release.
  // The surface listener used to zero touchX/touchZ on release even
  // while a LEFT/UP/DOWN/RIGHT button was still held, stranding the
  // held direction until the button was pressed again.
  if(MenuControls.touchAxisX(1)!=-1 || MenuControls.touchAxisX(8)!=1 || MenuControls.touchAxisX(1|8)!=0 || MenuControls.touchAxisX(0)!=0) throw new AssertionError("touch axis X from held mask"); ++checks;
  if(MenuControls.touchAxisZ(2)!=-1 || MenuControls.touchAxisZ(4)!=1 || MenuControls.touchAxisZ(2|4)!=0 || MenuControls.touchAxisZ(0)!=0) throw new AssertionError("touch axis Z from held mask"); ++checks;
  // Menu/counter touch commands act only for a live touch slot: the
  // pause/journal/map branches already gated on touchSlotAvailable,
  // the menu branch did not, so a stale tap could confirm for the
  // first assigned pad in a controller party.
  if(!MenuControls.menuTouchAllowed(true,false,true)) throw new AssertionError("menu touch live slot"); ++checks;
  if(MenuControls.menuTouchAllowed(false,false,true)) throw new AssertionError("menu touch without a touch slot"); ++checks;
  if(MenuControls.menuTouchAllowed(true,true,true)) throw new AssertionError("menu touch paused"); ++checks;
  if(MenuControls.menuTouchAllowed(true,false,false)) throw new AssertionError("menu touch without a menu"); ++checks;
  // Surface drag moves only on a live world surface, never behind a
  // menu/counter/choice modal where the drag is meant for the panel.
  if(!MenuControls.surfaceMoveAllowed(true,false,false,false,false)) throw new AssertionError("surface move live"); ++checks;
  if(MenuControls.surfaceMoveAllowed(true,false,false,false,true)) throw new AssertionError("surface move behind a menu"); ++checks;
  if(MenuControls.surfaceMoveAllowed(true,true,false,false,false)) throw new AssertionError("surface move paused"); ++checks;
  // Touch depth pass 4: multi-pointer held state. Two fingers on one
  // held button are two pointers; lifting one keeps the hold, a
  // cancel ends the gesture, counts never go negative.
  int held=0;
  held=MenuControls.touchPointerCount(held,true,false,false);
  held=MenuControls.touchPointerCount(held,true,false,false);
  if(held!=2) throw new AssertionError("two pointers held"); ++checks;
  held=MenuControls.touchPointerCount(held,false,true,false);
  if(held!=1) throw new AssertionError("one lift keeps the hold"); ++checks;
  held=MenuControls.touchPointerCount(held,false,true,false);
  if(held!=0) throw new AssertionError("last lift clears"); ++checks;
  if(MenuControls.touchPointerCount(0,false,true,false)!=0) throw new AssertionError("count clamps at zero"); ++checks;
  if(MenuControls.touchPointerCount(3,false,false,true)!=0) throw new AssertionError("cancel ends the gesture"); ++checks;
  if(MenuControls.touchHeldMask(new int[]{1,0,2,0})!=(1|4)) throw new AssertionError("held mask from counts"); ++checks;
  if(MenuControls.touchHeldMask(null)!=0 || MenuControls.touchHeldMask(new int[]{0,0,0,0,9})!=0) throw new AssertionError("held mask bounds"); ++checks;
  // Touch depth pass 5: corrupt pointers fail closed. A corrupt
  // held count saturates instead of wrapping negative (which read
  // as released while a finger was down), a both-edges event
  // changes nothing, surface/aim axes read neutral on zero size
  // or non-finite coordinates, and pointer indices validate
  // against the event table before any getX/getPointerId.
  if(MenuControls.touchPointerCount(Integer.MAX_VALUE,true,false,false)!=16) throw new AssertionError("pointer count saturates"); ++checks;
  if(MenuControls.touchPointerCount(Integer.MIN_VALUE,false,true,false)!=0) throw new AssertionError("pointer count floor"); ++checks;
  if(MenuControls.touchPointerCount(1,true,true,false)!=1) throw new AssertionError("both-edges event holds"); ++checks;
  if(MenuControls.touchSurfaceAxis(50,100,.25f,6)!=1) throw new AssertionError("surface axis clamps"); ++checks;
  if(MenuControls.touchSurfaceAxis(25,100,.25f,6)!=0) throw new AssertionError("surface axis center"); ++checks;
  if(MenuControls.touchSurfaceAxis(0,0,.25f,6)!=0) throw new AssertionError("zero-size surface neutral"); ++checks;
  if(MenuControls.touchSurfaceAxis(Float.NaN,100,.25f,6)!=0) throw new AssertionError("NaN surface neutral"); ++checks;
  if(MenuControls.touchAimAxis(16,32)!=.5f) throw new AssertionError("aim axis half reach"); ++checks;
  if(MenuControls.touchAimAxis(10,0)!=0) throw new AssertionError("zero reach neutral"); ++checks;
  if(MenuControls.touchAimAxis(Float.POSITIVE_INFINITY,32)!=0) throw new AssertionError("infinite aim neutral"); ++checks;
  if(!MenuControls.touchPointerIndexValid(0,1) || MenuControls.touchPointerIndexValid(1,1) || MenuControls.touchPointerIndexValid(-1,2) || MenuControls.touchPointerIndexValid(0,0)) throw new AssertionError("pointer index bounds"); ++checks;
  // Applied wiring, house source-check style.
  String activity=readSource("app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  if(!activity.contains("MenuControls.menuTouchAllowed(touchSlotAvailable(),paused,menuActive())")) throw new AssertionError("menu touch handler gates on the touch slot"); ++checks;
  if(!activity.contains("MenuControls.surfaceMoveAllowed(focused,paused,mapOpen(),videoActive,menuActive())")) throw new AssertionError("surface drag gates on menu state"); ++checks;
  if(activity.contains("if(e.getPointerCount()<=1) touchX=touchZ=0;")) throw new AssertionError("surface release must not zero a held move button"); ++checks;
  if(!activity.contains("exitArmMs") || !activity.contains("MenuControls.confirmTap(exitArmMs,now)")) throw new AssertionError("touch exit arm expires like rest/lobby"); ++checks;
  if(!activity.contains("antidoteButton") || !activity.contains("antidoteArmedAtMs=0; if(antidoteButton!=null)")) throw new AssertionError("stale antidote arm label resets"); ++checks;
  String hud=readSource("app/src/main/java/com/ramentime/game/controllers/GameHudView.java");
  if(!hud.contains("scaleBar(pauseBar,11f)")) throw new AssertionError("UI Scale reaches the touch pause bar"); ++checks;
  if(!hud.contains("tintBar(pauseBar)")) throw new AssertionError("high contrast reaches the touch pause bar"); ++checks;
  // Touch depth pass 4 wiring: every touch gate reads the one
  // fallback derivation. An empty P1 beside assigned pads must not
  // summon touch through the surface, move/interact/collect/dodge,
  // practice, combat, or skip-arrival paths; the only devices[0]
  // read left is publish() presence for an already-joined touch P1.
  if(activity.contains("surfaceTapAllowed(focused,paused,mapOpen(),videoActive) && controllers.assignments.devices[0]<0")) throw new AssertionError("surface gate reads the fallback derivation"); ++checks;
  if(!activity.contains("surfaceTapAllowed(focused,paused,mapOpen(),videoActive) && touchSlotAvailable()")) throw new AssertionError("surface gate wired to touch slot"); ++checks;
  if(activity.contains("touchPlayer=controllers.assignments.devices[0]<0")) throw new AssertionError("dodge tap never clears touchPlayer"); ++checks;
  long deviceReads=activity.lines().filter(line->line.contains("controllers.assignments.devices[0]<0")||line.contains("controllers.assignments.devices[0]>=0")).count();
  if(deviceReads!=1) throw new AssertionError("only publish presence reads devices[0], found "+deviceReads); ++checks;
  if(!activity.contains("surfaceDragPointer") || !activity.contains("ACTION_POINTER_UP")) throw new AssertionError("surface drag tracks its pointer"); ++checks;
  if(!activity.contains("MenuControls.touchHeldMask(touchDirectionPointers)")) throw new AssertionError("move buttons count pointers"); ++checks;
  if(!activity.contains("touchGuardPointers") || !activity.contains("touchChargePointers") || !activity.contains("touchAimPointer")) throw new AssertionError("combat buttons count pointers"); ++checks;
  // Touch depth pass 5 wiring: practice and QTE holds count
  // pointers like every other held button (depth 4 missed them:
  // a second finger was ignored and the first lift cleared the
  // hold), the surface drag reads its own pointer on MOVE, and
  // the aim origin is the aiming finger's press point.
  if(!activity.contains("touchPracticePointers") || !activity.contains("touchCuePointers")) throw new AssertionError("practice and QTE holds count pointers"); ++checks;
  if(!activity.contains("e.findPointerIndex(surfaceDragPointer)")) throw new AssertionError("surface MOVE reads the drag pointer"); ++checks;
  if(!activity.contains("MenuControls.touchSurfaceAxis(x,v.getWidth(),.25f,6)")) throw new AssertionError("surface axis derivation wired"); ++checks;
  if(activity.contains("touchAimOriginX=event.getRawX();")) throw new AssertionError("aim origin is the aiming finger"); ++checks;
  if(!activity.contains("MenuControls.touchPointerIndexValid(event.getActionIndex(),event.getPointerCount())")) throw new AssertionError("aim pointer index validated"); ++checks;
  // Hardware test 2026-12-11: P1's held controller Confirm (interacting[0]) must survive HUD refreshes.
  if(MenuControls.clearTouchInteract(false,0)) throw new AssertionError("a pad's held Confirm is not a touch hold"); ++checks;
  if(!MenuControls.clearTouchInteract(false,1)) throw new AssertionError("a held touch INTERACT is dropped when a pad takes P1"); ++checks;
  if(MenuControls.clearTouchInteract(true,1)) throw new AssertionError("touch mode keeps its own INTERACT"); ++checks;
  if(activity.contains("|| interacting[0])) { touchDirectionMask=0;")) throw new AssertionError("HUD refresh must not key the reset on interacting[0]"); ++checks;
  if(!activity.contains("if(clearInteract) interacting[0]=false;")) throw new AssertionError("interacting[0] cleared only for a touch hold"); ++checks;
  // D18 (hardware 2026-12-11): the Continue slot dialog ignored gamepad A.
  {
   final int A=96,B=97,DEV=7,OTHER=8;
   MenuControls.DialogPad pad=new MenuControls.DialogPad();
   if(pad.key(DEV,A,false,0,true,false)!=MenuControls.DialogPad.CONSUME) throw new AssertionError("D18: the release of the press that opened the dialog is consumed"); ++checks;
   if(pad.key(DEV,A,true,0,true,false)!=MenuControls.DialogPad.CONSUME) throw new AssertionError("D18: a Confirm press is consumed"); ++checks;
   if(pad.key(DEV,A,true,3,true,false)!=MenuControls.DialogPad.CONSUME) throw new AssertionError("D18: auto-repeat is consumed"); ++checks;
   if(pad.key(DEV,A,false,0,true,false)!=MenuControls.DialogPad.ACTIVATE) throw new AssertionError("D18: Confirm press then release activates the selected row"); ++checks;
   if(pad.key(DEV,A,false,0,true,false)!=MenuControls.DialogPad.CONSUME) throw new AssertionError("D18: a second release without a press does nothing"); ++checks;
   pad.key(OTHER,A,true,0,true,false);
   if(pad.key(DEV,A,false,0,true,false)!=MenuControls.DialogPad.CONSUME) throw new AssertionError("D18: another pad's press does not arm this pad's release"); ++checks;
   if(pad.key(OTHER,A,false,0,true,false)!=MenuControls.DialogPad.ACTIVATE) throw new AssertionError("D18: the pad that pressed activates on its release"); ++checks;
   pad.key(DEV,B,true,0,false,true);
   if(pad.key(DEV,B,false,0,false,true)!=MenuControls.DialogPad.BACK) throw new AssertionError("D18: Back press then release cancels the dialog"); ++checks;
   if(pad.key(DEV,99,true,0,false,false)!=MenuControls.DialogPad.NONE || pad.key(DEV,20,false,0,false,false)!=MenuControls.DialogPad.NONE) throw new AssertionError("D18: other keys (D-pad, X) stay with the framework"); ++checks;
   String lobby=readSource("app/src/main/java/com/ramentime/game/controllers/ControllerActivity.java");
   if(lobby.split("hatNavigate\\(dialog\\);",-1).length!=2 || lobby.contains("hatNavigate(confirm);")) throw new AssertionError("D18: every lobby dialog goes through padDialog"); ++checks;
   if(!lobby.contains(".setTitle(newGame?\"New game: choose a save slot\":\"Continue: choose a save slot\")") || !lobby.contains("  dialog.show();\n  padDialog(dialog);\n }\n private void startArena()")) throw new AssertionError("D18: the save-slot dialog takes the pad's Confirm"); ++checks;
  }
  System.out.println(checks+" menu-control checks passed");
 }
}

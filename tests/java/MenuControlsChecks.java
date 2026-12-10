package com.ramentime.game.controllers;
public final class MenuControlsChecks {
 private static String readSource(String relative) throws Exception {
  java.nio.file.Path dir=java.nio.file.Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  while(dir!=null && !java.nio.file.Files.exists(dir.resolve(relative))) dir=dir.getParent();
  if(dir==null) throw new AssertionError("repo root not found for "+relative);
  return new String(java.nio.file.Files.readAllBytes(dir.resolve(relative)),java.nio.charset.StandardCharsets.UTF_8);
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
  System.out.println(checks+" menu-control checks passed");
 }
}

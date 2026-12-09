package com.ramentime.game.controllers;
public final class MenuControlsChecks {
 public static void main(String[] args) {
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
  // Title focus must read by shape/text, never color alone
  // (menus refinement 2026-12-09): the focused label carries a
  // marker prefix, the unfocused label is the plain base text.
  if(!MenuControls.focusedLabel("Continue game",true).equals("> Continue game")) throw new AssertionError("focused title label carries a marker"); ++checks;
  if(!MenuControls.focusedLabel("Continue game",false).equals("Continue game")) throw new AssertionError("unfocused title label is plain"); ++checks;
  if(!MenuControls.focusedLabel("> Continue game",true).equals("> Continue game")) throw new AssertionError("focus marker never doubles"); ++checks;
  if(!MenuControls.focusedLabel("> Continue game",false).equals("Continue game")) throw new AssertionError("focus marker strips cleanly"); ++checks;
  System.out.println(checks+" menu-control checks passed");
 }
}

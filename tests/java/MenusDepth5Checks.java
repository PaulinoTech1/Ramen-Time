package com.ramentime.game.controllers;
public final class MenusDepth5Checks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Joiner rule: the press that joins/reconnects/binds never
  // also drives the pause menu; joined slots act next press.
  check(!MenuControls.pausePressActs(-1,false),"joining press does not act on the menu");
  check(!MenuControls.pausePressActs(-1,true),"unassigned binding press does not act");
  check(!MenuControls.pausePressActs(0,true),"binding-capture press only binds");
  check(MenuControls.pausePressActs(0,false),"joined slot acts");
  check(MenuControls.pausePressActs(11,false),"last slot acts");
  // Settings ACTION rows launch on Confirm only, never D-pad.
  check(!PauseMenu.settingsAdjustActs(PauseMenu.SETTINGS_ACTION,1,false),"D-pad right never launches an action row");
  check(!PauseMenu.settingsAdjustActs(PauseMenu.SETTINGS_ACTION,-1,false),"D-pad left never launches an action row");
  check(PauseMenu.settingsAdjustActs(PauseMenu.SETTINGS_ACTION,1,true),"Confirm launches an action row");
  check(PauseMenu.settingsAdjustActs(PauseMenu.SETTINGS_CYCLE,-1,false),"cycle rows step backward on D-pad");
  check(PauseMenu.settingsAdjustActs(PauseMenu.SETTINGS_TOGGLE,1,false),"toggle rows flip on D-pad");
  check(!PauseMenu.settingsAdjustActs(PauseMenu.SETTINGS_NONE,1,true),"informational row never acts");
  for(int row=0;row<PauseMenu.SETTINGS_ROWS;row++) {
   int kind=PauseMenu.settingsAdjustKind(row);
   check(PauseMenu.settingsAdjustActs(kind,1,false)==(kind==PauseMenu.SETTINGS_CYCLE||kind==PauseMenu.SETTINGS_TOGGLE),"row "+row+" D-pad act matches kind");
  }
  // Corrupt panel cursors wrap/clamp inside the row count.
  check(PauseMenu.wrapCursor(0,1,4)==1,"cursor steps down");
  check(PauseMenu.wrapCursor(3,1,4)==0,"cursor wraps at the end");
  check(PauseMenu.wrapCursor(0,-1,4)==3,"cursor wraps at the start");
  check(PauseMenu.wrapCursor(-5,1,4)>=0&&PauseMenu.wrapCursor(-5,1,4)<4,"corrupt negative cursor wraps in range");
  check(PauseMenu.wrapCursor(99,-1,4)>=0&&PauseMenu.wrapCursor(99,-1,4)<4,"corrupt large cursor wraps in range");
  check(PauseMenu.wrapCursor(2,0,4)==2,"zero direction holds the cursor");
  check(PauseMenu.wrapCursor(2,1,0)==0,"empty panel cursor is zero");
  check(PauseMenu.clampCursor(-1,4)==0,"clamp floors corrupt cursor");
  check(PauseMenu.clampCursor(99,4)==3,"clamp caps corrupt cursor");
  check(PauseMenu.clampCursor(2,4)==2,"clamp keeps valid cursor");
  check(PauseMenu.clampCursor(2,0)==0,"clamp empty panel is zero");
  // Navigation model fail-closed edges.
  check(PauseMenu.move(0,0,PauseMenu.BASELINE)==0,"zero direction holds the selection");
  check(PauseMenu.move(99,0,PauseMenu.BASELINE)==0,"zero direction normalizes corrupt selection");
  int textMenu=PauseMenu.BASELINE|PauseMenu.TOGGLE_TEXT_BIT;
  check(PauseMenu.move(0,-1,textMenu)==PauseMenu.TOGGLE_TEXT,"D-pad up from Resume reaches the text toggle");
  check(!PauseMenu.visible(1<<10,PauseMenu.TOGGLE_TEXT),"the counter discovery flag does not control the text toggle");
  check(PauseMenu.entryLabel(99,false,"X").equals(""),"corrupt entry renders nothing");
  check(PauseMenu.entryLabel(-1,true,"X").equals(""),"negative entry renders nothing");
  check(MenuControls.focusedLabel(null,true).equals("> "),"null label keeps focus marker only");
  check(MenuControls.focusedLabel(null,false).equals(""),"null label renders empty");
  check(MenuControls.actor(null)==0,"null devices fall back to touch actor");
  check(MenuControls.actor(new int[0])==0,"empty devices fall back to touch actor");
  System.out.println("MenusDepth5Checks: "+checks+" checks");
 }
}

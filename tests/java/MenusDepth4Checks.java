package com.ramentime.game.controllers;
public final class MenusDepth4Checks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Rapid nav+confirm: a Confirm landing inside the nav throttle
  // window after a selection move must not activate the newly
  // shown row unread (another player's stick can scroll under a
  // host Confirm). A fresh press after the window activates.
  check(MenuControls.confirmAfterMove(-1,0),"no prior move confirms");
  check(!MenuControls.confirmAfterMove(1000,1000),"same-instant confirm after a move is held");
  check(!MenuControls.confirmAfterMove(1000,1099),"confirm inside 100 ms of a move is held");
  check(MenuControls.confirmAfterMove(1000,1100),"confirm at 100 ms after a move activates");
  check(MenuControls.confirmAfterMove(1000,5000),"late confirm activates");
  check(MenuControls.confirmAfterMove(1000,900),"a stale timestamp never strands Confirm");
  // Settings left/right: cycle rows step both ways, toggle rows
  // flip either way, action rows launch on Confirm only, the
  // informational Cast row never acts.
  for(int row:new int[]{0,1,8}) check(PauseMenu.settingsAdjustKind(row)==PauseMenu.SETTINGS_CYCLE,"row "+row+" cycles");
  for(int row:new int[]{2,3,4,5,7,9,10,13}) check(PauseMenu.settingsAdjustKind(row)==PauseMenu.SETTINGS_TOGGLE,"row "+row+" toggles");
  for(int row:new int[]{11,12}) check(PauseMenu.settingsAdjustKind(row)==PauseMenu.SETTINGS_ACTION,"row "+row+" is Confirm-only");
  check(PauseMenu.settingsAdjustKind(6)==PauseMenu.SETTINGS_NONE,"Cast row never acts");
  check(PauseMenu.settingsAdjustKind(-1)==PauseMenu.SETTINGS_NONE,"invalid row never acts");
  check(PauseMenu.settingsAdjustKind(PauseMenu.SETTINGS_ROWS)==PauseMenu.SETTINGS_NONE,"row past the end never acts");
  int kinds=0;
  for(int row=0;row<PauseMenu.SETTINGS_ROWS;row++) if(PauseMenu.settingsAdjustKind(row)!=PauseMenu.SETTINGS_NONE) kinds++;
  check(kinds==PauseMenu.SETTINGS_ROWS-1,"every settings row but Cast acts");
  check(PauseMenu.cycleValue(0,1,3)==1,"cycle steps forward");
  check(PauseMenu.cycleValue(2,1,3)==0,"cycle wraps forward");
  check(PauseMenu.cycleValue(0,-1,3)==2,"cycle steps backward");
  check(PauseMenu.cycleValue(1,-1,3)==0,"cycle backward without wrap");
  check(PauseMenu.cycleValue(0,0,3)==0,"zero direction holds the value");
  check(PauseMenu.cycleValue(5,1,3)==0,"out-of-range value normalizes into the cycle");
  check(PauseMenu.cycleValue(0,1,0)==0,"empty cycle holds zero");
  check(PauseMenu.cycleValue(0,1,-2)==0,"negative cycle holds zero");
  // Continue slot labels: an empty slot states there is nothing
  // to continue instead of closing the dialog silently on tap.
  check(LobbyRows.slotChoiceLabel("Slot 2 - Empty",false,false).equals("Slot 2 - Empty (nothing to continue)"),"empty continue slot says so");
  check(LobbyRows.slotChoiceLabel("Slot 2 - Empty",false,true).equals("Slot 2 - Empty"),"empty new-game slot reads plainly");
  check(LobbyRows.slotChoiceLabel("Slot 1 - Seals 3/14 - Day 2",true,false).equals("Slot 1 - Seals 3/14 - Day 2"),"occupied continue slot reads plainly");
  check(LobbyRows.slotChoiceLabel("Slot 1 - Seals 3/14 - Day 2",true,true).equals("Slot 1 - Seals 3/14 - Day 2"),"occupied new-game slot reads plainly");
  // Focus marker idempotence under label rewrites (checkbox rows
  // share the button derivation).
  check(MenuControls.focusedLabel("Crew companions",true).equals("> Crew companions"),"focused checkbox gains the marker");
  check(MenuControls.focusedLabel("> Crew companions",true).equals("> Crew companions"),"marker never stacks");
  check(MenuControls.focusedLabel("> Crew companions",false).equals("Crew companions"),"unfocus strips the marker");
  System.out.println("MenusDepth4Checks: "+checks+" checks");
 }
}

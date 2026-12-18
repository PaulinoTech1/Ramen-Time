package com.ramentime.game.controllers;
public final class MenusDepth4Checks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static String readSource(String relative) throws Exception {
  java.nio.file.Path dir=java.nio.file.Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  while(dir!=null && !java.nio.file.Files.exists(dir.resolve(relative))) dir=dir.getParent();
  if(dir==null) throw new AssertionError("repo root not found for "+relative);
  return new String(java.nio.file.Files.readAllBytes(dir.resolve(relative)),java.nio.charset.StandardCharsets.UTF_8).replace("\r\n","\n");
 }
 public static void main(String[] args) throws Exception {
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
  // D17: the slot dialog opens on a row the first Confirm can act on.
  check(LobbyRows.slotDialogDefaultRow(false,new boolean[]{false,true,true,false})==1,"Continue opens on the first saved slot");
  check(LobbyRows.slotDialogDefaultRow(true,new boolean[]{true,false,false,true})==1,"New game opens on the first empty slot");
  check(LobbyRows.slotDialogDefaultRow(true,new boolean[]{false,false,false,false})==0,"a fresh New game opens on slot 1");
  check(LobbyRows.slotDialogDefaultRow(true,new boolean[]{true,true,true,true})==-1,"New game with every slot full picks no save to erase");
  check(LobbyRows.slotDialogDefaultRow(false,new boolean[]{false,false,false,false})==-1,"Continue with no save picks no row");
  check(LobbyRows.slotDialogDefaultRow(false,null)==-1 && LobbyRows.slotDialogDefaultRow(true,new boolean[0])==-1,"no slots, no row");
  for(int mask=0;mask<16;mask++) for(int ng=0;ng<2;ng++) {
   boolean[] occ=new boolean[4]; for(int k=0;k<4;k++) occ[k]=(mask&(1<<k))!=0;
   int row=LobbyRows.slotDialogDefaultRow(ng==1,occ);
   if(ng==1) check(row<0 || !occ[row],"New game never opens on a saved slot");
   else check(row<0 || occ[row],"Continue never opens on an empty slot");
   check((row<0)==(ng==1?mask==15:mask==0),"a row is picked whenever one fits");
  }
  // D3 (cert 58eddb6): on a fresh campaign "New game" warned "Your saved campaign will be erased" and Continue
  // was offered with no save. The lobby asks LobbyRows, given whether any campaign save exists.
  check(!LobbyRows.continueShown(false),"D3: no save, no Continue button");
  check(LobbyRows.continueShown(true),"D3: a saved campaign shows Continue");
  check(LobbyRows.newGameLabel(false).equals("Start new game"),"D3: a fresh lobby offers to start, not replace");
  check(LobbyRows.newGameLabel(true).equals("New game"),"D3: with a save, New game sits beside Continue");
  check(!LobbyRows.continueFocusedFirst(false) && LobbyRows.continueFocusedFirst(true),"D3: default focus is Continue only when there is something to continue");
  check(!LobbyRows.overwriteWarning(true,false),"D3: New game into an empty slot never warns about erasing");
  check(LobbyRows.overwriteWarning(true,true),"D3: New game into an occupied slot asks before erasing it");
  check(!LobbyRows.overwriteWarning(false,true) && !LobbyRows.overwriteWarning(false,false),"D3: Continue never shows the erase warning");
  String lobby=readSource("app/src/main/java/com/ramentime/game/controllers/ControllerActivity.java");
  check(lobby.contains("continueButton.setVisibility(LobbyRows.continueShown(hasSave)?View.VISIBLE:View.GONE)"),"D3: the lobby hides Continue through the policy");
  check(lobby.contains("MenuControls.focusedLabel(LobbyRows.newGameLabel(hasSave),"),"D3: the lobby labels New game through the policy");
  check(lobby.contains("Button primary=LobbyRows.continueFocusedFirst(hasSavedCampaign())?continueButton:newGameButton;"),"D3: the lobby picks the default focus through the policy");
  check(lobby.split("will be erased",-1).length==2 && lobby.contains("if(LobbyRows.overwriteWarning(true,slotOccupied(which))) {"),"D3: the only erase warning sits behind the occupied-slot policy");
  // Focus marker idempotence under label rewrites (checkbox rows
  // share the button derivation).
  check(MenuControls.focusedLabel("Crew companions",true).equals("> Crew companions"),"focused checkbox gains the marker");
  check(MenuControls.focusedLabel("> Crew companions",true).equals("> Crew companions"),"marker never stacks");
  check(MenuControls.focusedLabel("> Crew companions",false).equals("Crew companions"),"unfocus strips the marker");
  System.out.println("MenusDepth4Checks: "+checks+" checks");
 }
}

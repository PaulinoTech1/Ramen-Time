package com.ramentime.game.controllers;

/** Lobby row text (controller Stage E, Phase F). Pure derivations from
 * slot and registry state, so the 12-row behavior, churn sequences,
 * and registry-full reasons are pinned by checks without Android.
 * The Activity owns the live assignments; this class only formats
 * what the lobby shows for them. Android-free. */
final class LobbyRows {
 private LobbyRows() {}
 /** One slot's join status: no identity means never joined, a null
  * device with an identity means disconnected-but-reserved. */
 static String slotStatus(String identity,int deviceId) { return slotStatus(identity,deviceId,"Confirm (X)"); }
 static String slotStatus(String identity,int deviceId,String confirmLabel) {
  if(identity==null) return "Press "+confirmLabel+" to join";
  return deviceId<0?"Reconnect your controller":"Ready";
 }
 static String slotLine(int slot,String identity,int deviceId) {
  return "Player "+(slot+1)+": "+slotStatus(identity,deviceId);
 }
 /** Party heading for the joined count. Crew companions fill the
  * party to 3 (companions.h desiredCount), so the heading states the
  * crew at every joined count, including that it adds none at 3+.
  * Second Wind only triggers for exactly one human with no companions
  * present (companions.h secondWindPending); when it is switched on
  * but cannot trigger, the heading says why instead of staying
  * silent. Pure derivation, pinned by LobbyRowsChecks. */
 static String partyHeading(int joined,boolean crew,boolean secondWind) {
  String title;
  if(joined<=0) title=crew?"Solo + Crew Ready (June, Theo & Wren)":"Solo Play Ready";
  else if(joined==1) title=crew?"P1 Ready + Crew (Theo & Wren)":"Player 1 Ready";
  else if(joined==2) title=crew?"Co-op Party Ready (2 players + 1 crew companion)":"Co-op Party Ready (2 players)";
  else title="Co-op Party Ready ("+joined+" players"+(crew?"; crew adds none at 3+":"")+")";
  if(secondWind) {
   if(joined>=2) title+="  ·  Second wind will not trigger with 2+ players";
   else if(crew) title+="  ·  Second wind will not trigger while crew companions are on";
   else title+="  ·  Second wind on";
  }
  return title;
 }
 /** Profile-change announcements: assigning, clearing, and naming a
  * host are never silent (title/lobby refinement 2026-12-09). */
 static String profileAssigned(int slot,String name) {
  return name==null?"P"+(slot+1)+" slot cleared.":"P"+(slot+1)+" now plays "+name+".";
 }
 static String hostAssigned(String name) { return name+" is now the host profile."; }
 /** Save-slot choice label (menus depth 4): Continue offered
  * empty slots whose tap closed the dialog with no feedback.
  * The label states there is nothing to continue; new-game and
  * occupied labels read plainly. */
 /** D3 (cert 58eddb6): the lobby's save-aware choices, from whether any campaign save exists.
  * A fresh lobby hides Continue, labels the button "Start new game" and focuses it; only
  * New game into an occupied slot warns that a saved campaign will be erased. */
 static boolean continueShown(boolean hasSave) { return hasSave; }
 static String newGameLabel(boolean hasSave) { return hasSave?"New game":"Start new game"; }
 static boolean continueFocusedFirst(boolean hasSave) { return hasSave; }
 static boolean overwriteWarning(boolean newGame,boolean slotOccupied) { return newGame && slotOccupied; }
 /** D17 (HW-0, reproduced 3 of 4 launches in HW-1b): the save-slot dialog sometimes opened with
  * no focus, so the pad's first Confirm did nothing until a D-pad press. The dialog now opens
  * with a row focused and highlighted: Continue on the first saved slot, New game on the first
  * empty slot, so the first Confirm acts on a row the player can see and never erases a save.
  * New game with every slot full opens with no row picked (-1): the player chooses which save
  * to overwrite, and the overwrite still asks with Cancel focused. */
 static int slotDialogDefaultRow(boolean newGame,boolean[] occupied) {
  if(occupied==null) return -1;
  for(int slot=0;slot<occupied.length;slot++) if(occupied[slot]!=newGame) return slot;
  return -1;
 }
 static String slotChoiceLabel(String summary,boolean occupied,boolean newGame) {
  return !occupied && !newGame?summary+" (nothing to continue)":summary;
 }
 static String inventoryHeader(int connected,int registered,int capacity,int limit) {
  return "Detected gamepads: "+connected+" (registered: "+registered+"/"+capacity+", maximum assigned: "+limit+")";
 }
 /** One detected device's inventory line. An unregistered device shows
  * its rejection reason when the registry gave one (notably "registry
  * full"); a registered device with an ambiguous identity is flagged;
  * a registered unambiguous device shows no suffix. */
 static String deviceLine(String name,int id,int vendorId,int productId,boolean registered,String rejectionReason,boolean ambiguous) {
  StringBuilder line=new StringBuilder("id=").append(id).append(' ').append(name)
   .append(" VID/PID=").append(vendorId).append('/').append(productId);
  if(!registered) { line.append(" (unregistered"); if(rejectionReason!=null) line.append(": ").append(rejectionReason); line.append(')'); }
  else if(ambiguous) line.append(" (ambiguous identity)");
  return line.toString();
 }
}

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
 static String slotStatus(String identity,int deviceId) { return slotStatus(identity,deviceId,"Confirm"); }
 static String slotStatus(String identity,int deviceId,String confirmLabel) {
  if(identity==null) return "Press "+confirmLabel+" to join";
  return deviceId<0?"Reconnect your controller":"Ready";
 }
 static String slotLine(int slot,String identity,int deviceId) {
  return "Player "+(slot+1)+": "+slotStatus(identity,deviceId);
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

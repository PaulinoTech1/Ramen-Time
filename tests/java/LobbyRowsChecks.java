package com.ramentime.game.controllers;

/** Lobby row checks: twelve slot lines, churn sequences (join,
 * disconnect/reserved, reconnect, release), and the inventory lines
 * including registry-full reasons. */
public final class LobbyRowsChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  for(int slot=0;slot<12;slot++) {
   check(LobbyRows.slotLine(slot,null,-1).equals("Player "+(slot+1)+": Press Confirm to join"),"an empty slot invites joining");
   check(LobbyRows.slotLine(slot,"Pad",-1).equals("Player "+(slot+1)+": Reconnect your controller"),"a reserved slot asks for reconnection");
   check(LobbyRows.slotLine(slot,"Pad",7).equals("Player "+(slot+1)+": Ready"),"a connected slot is ready");
  }
  check(LobbyRows.slotStatus(null,7).equals("Press Confirm to join"),"no identity means never joined, even with a device id");
  // Churn: one slot through join, disconnect, reconnect, release.
  String identity=null; int device=-1;
  check(LobbyRows.slotStatus(identity,device).equals("Press Confirm to join"),"churn: waiting");
  identity="Pad1"; device=11;
  check(LobbyRows.slotStatus(identity,device).equals("Ready"),"churn: joined");
  device=-1;
  check(LobbyRows.slotStatus(identity,device).equals("Reconnect your controller"),"churn: disconnected but reserved");
  device=11;
  check(LobbyRows.slotStatus(identity,device).equals("Ready"),"churn: reconnected");
  identity=null; device=-1;
  check(LobbyRows.slotStatus(identity,device).equals("Press Confirm to join"),"churn: released");
  // A mid-lobby disconnect of one slot leaves the others truthful.
  String[] identities=new String[12]; int[] devices=new int[12];
  for(int i=0;i<12;i++) { identities[i]="Pad"+i; devices[i]=20+i; }
  devices[5]=-1;
  for(int i=0;i<12;i++) check(LobbyRows.slotLine(i,identities[i],devices[i]).endsWith(i==5?"Reconnect your controller":"Ready"),"a single disconnect is shown on its own row only");
  check(LobbyRows.inventoryHeader(0,0,12,12).equals("Detected gamepads: 0 (registered: 0/12, maximum assigned: 12)"),"an empty lobby header counts zero");
  check(LobbyRows.inventoryHeader(12,12,12,12).equals("Detected gamepads: 12 (registered: 12/12, maximum assigned: 12)"),"a full lobby header counts twelve");
  check(LobbyRows.inventoryHeader(13,12,12,12).equals("Detected gamepads: 13 (registered: 12/12, maximum assigned: 12)"),"a thirteenth device is detected but not registered");
  check(LobbyRows.deviceLine("Pad13",13,0x54c,0xce6,false,"registry full",false).equals("id=13 Pad13 VID/PID=1356/3302 (unregistered: registry full)"),"a registry-full device shows its reason");
  check(LobbyRows.deviceLine("Pad13",13,0x54c,0xce6,false,null,false).equals("id=13 Pad13 VID/PID=1356/3302 (unregistered)"),"an unregistered device without a reason shows no reason");
  check(LobbyRows.deviceLine("Pad1",1,0x54c,0xce6,true,null,true).equals("id=1 Pad1 VID/PID=1356/3302 (ambiguous identity)"),"a registered ambiguous device is flagged");
  check(LobbyRows.deviceLine("Pad1",1,0x54c,0xce6,true,null,false).equals("id=1 Pad1 VID/PID=1356/3302"),"a registered unambiguous device shows no suffix");
  check(LobbyRows.deviceLine("Pad1",1,0x54c,0xce6,true,"registry full",false).equals("id=1 Pad1 VID/PID=1356/3302"),"a rejection reason never shows on a registered device");
  System.out.println("LobbyRows checks="+checks+" PASS");
 }
}

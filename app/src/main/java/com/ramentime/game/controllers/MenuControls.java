package com.ramentime.game.controllers;
/** Merge menu input without replacing the player's controller identity. */
final class MenuControls {
 static float vertical(float stick,float hat,boolean up,boolean down) {
  if(up!=down) return up?-1:1;
  if(Float.isFinite(hat) && Math.abs(hat)>.5f) return hat<0?-1:1;
  return Float.isFinite(stick)?stick:0;
 }
 static float horizontal(float stick,float hat,boolean left,boolean right) {
  if(left!=right) return left?-1:1;
  if(Float.isFinite(hat) && Math.abs(hat)>.5f) return hat<0?-1:1;
  return Float.isFinite(stick)?stick:0;
 }
 static int actor(int[] devices) { for(int i=0;i<devices.length;i++) if(devices[i]>=0) return i; return 0; }
 static boolean touchFallback(int device) { return device<0; }
 static String counterTitle(int panel,boolean paused) {
  return (panel==2?"Market cat":panel==3 || panel==4?"Conversation":"Ramen counter")+(paused?" | PAUSED":"");
 }
}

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
 /** Touch pause bar (touch audit 2026-12-09): every pause panel except
  * the journal (which has its own bar) gets touch Up/Select/Down/Back
  * when P1 has no live controller, including a disconnected P1 in a
  * hybrid party. Before this, Settings/QA Lab/Character rows were
  * reachable by touch only as panel jumps, never selectable. */
 static boolean touchPauseBarShown(boolean paused,boolean touchSlot,int panel) {
  return paused && touchSlot && panel!=2;
 }
 /** Antidote two-tap arm: the controller cure is a deliberate
  * Guard+Confirm combo, so one tap in the scrolling action bar must
  * not spend an antidote. A tap arms; a second tap within 3 s uses;
  * a stale arm re-arms instead of using. Returns true when this tap
  * only arms. */
 static boolean antidoteTapArms(long armedAtMs,long nowMs) {
  return armedAtMs<=0 || nowMs-armedAtMs>3000L || nowMs<armedAtMs;
 }
 static String counterTitle(int panel,boolean paused) {
  return (panel==2?"Market cat":panel==3 || panel==4?"Conversation":"Ramen counter")+(paused?" | PAUSED":"");
 }
}

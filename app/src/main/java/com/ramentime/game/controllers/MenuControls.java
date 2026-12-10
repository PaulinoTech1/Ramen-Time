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
 /** Hybrid touch fallback belongs to P1's slot, not to "no pad anywhere"
  * (touch depth pass 2): touch-only parties keep touch, a disconnected
  * reserved P1 beside assigned pads keeps touch, and touch that already
  * joined P1 keeps it; an empty P1 beside assigned pads does not summon
  * touch bars over a controller party, and a live P1 pad is always
  * controller-primary. One derivation for bars, hints, and prompt names
  * so they can never disagree about whether touch is live. */
 static boolean touchFallbackActive(int[] devices,String[] identities,boolean touchPlayer) {
  if(devices==null || devices.length==0 || devices[0]>=0) return false;
  if(touchPlayer) return true;
  if(identities!=null && identities.length>0 && identities[0]!=null) return true;
  for(int id:devices) if(id>=0) return false;
  return true;
 }
 /** Surface taps act only on a live game surface: never through pause,
  * the map, a video cutscene, or lost focus, where a tap meant to scroll
  * or dismiss would otherwise throw or confirm underneath. */
 static boolean surfaceTapAllowed(boolean focused,boolean paused,boolean mapOpen,boolean videoActive) {
  return focused && !paused && !mapOpen && !videoActive;
 }
 /** Two-tap arm for consequential bar buttons (rest, leave to lobby):
  * the first tap arms and relabels, a second tap inside three seconds
  * confirms, a stale arm never does. */
 static boolean confirmTap(long armedAtMs,long nowMs) {
  return armedAtMs>0 && nowMs>armedAtMs && nowMs-armedAtMs<=3000;
 }
 // Title/lobby focus label: focus reads by a text marker, never by
 // background color alone. Idempotent both ways so focus churn and
 // label rewrites cannot stack or strand the marker.
 static String focusedLabel(String label,boolean focused) {
  String base=label.startsWith("> ")?label.substring(2):label;
  return focused?"> "+base:base;
 }
 static String counterTitle(int panel,boolean paused) {
  return (panel==2?"Market cat":panel==3 || panel==4?"Conversation":"Ramen counter")+(paused?" | PAUSED":"");
 }
}

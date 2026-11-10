package com.ramentime.game.controllers;
/** Render-only limits. Android thermal status/headroom are inputs, never game state. */
final class RenderBudget {
 private int level;
 private long coolSince=-1,nextFrame;
 int fps() { return level>=2?30:60; }
 int heightCap() { return level>=2?540:level==1?720:900; }
 void thermal(int status,float headroom,long nowMs) {
  int wanted=status>=3 || (Float.isFinite(headroom) && headroom>=.95f)?2:
   status>=1 || (Float.isFinite(headroom) && headroom>=.8f)?1:0;
  if(wanted>level) { level=wanted; coolSince=-1; nextFrame=0; }
  // Step back up only after a full cool minute. Unknown headroom uses status.
  boolean cool=status==0 && (!Float.isFinite(headroom) || headroom<.65f);
  if(wanted<level && cool) {
   if(coolSince<0) coolSince=nowMs;
   if(nowMs-coolSince>=60000) { --level; coolSince=-1; nextFrame=0; }
  } else coolSince=-1;
 }
 boolean due(long frameNs) {
  long period=1_000_000_000L/fps();
  if(nextFrame!=0 && frameNs+500_000L<nextFrame) return false;
  // Clamp lateness to half a period: a slow frame never schedules two
  // catch-up frames, it just slips one.
  nextFrame=nextFrame==0?frameNs+period:Math.max(nextFrame+period,frameNs+period/2);
  return true;
 }
 void resetClock() { nextFrame=0; }
}

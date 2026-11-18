package com.ramentime.game.controllers;
/** Stable action IDs: hiding an entry never changes what another ID does. */
final class PauseMenu {
 static final int BASELINE=(1<<0)|(1<<1)|(1<<5)|(1<<6)|(1<<7);
 static final int RESTART=8;
 // Restart fight has no bit in knownPauseFeatures: bits 8, 9, 10 are the
 // cat/canal/counter discovery flags, so the restart entry rides bit 11,
 // set by GameActivity only while a restartable fight is paused (Batch B).
 static final int RESTART_BIT=1<<11;
 // Restart visibility (Batch S0, A7): Restart fight is offered
 // while a fight is paused, opening or regional. The predicate is
 // the modal guards only: a regional fight satisfies the same
 // shape as the opening fight (no modal open, not exploring, not
 // in the opening), so regionalActive is deliberately not an
 // input. The dispatch (opening rebuild vs regional rebuild) is
 // GameActivity's, keyed on regionalActive at consumption time.
 static boolean restartable(boolean inOpening,boolean inCounter,boolean inSoy,boolean inBuilder,boolean inChallenge,boolean inCooking,boolean inWorld,boolean inFortune) {
  return !inOpening && !inCounter && !inSoy && !inBuilder && !inChallenge && !inCooking && !inWorld && !inFortune;
 }
 static final String[] ENTRIES={"Resume","Character","Bowl Builder","Quest Journal","World Map","Settings","Controller Options","Return to Main Menu","Restart fight"};
 static boolean visible(int mask,int action) {
  if(action==RESTART) return (mask&RESTART_BIT)!=0;
  return action>=0 && action<ENTRIES.length && (mask&(1<<action))!=0;
 }
 static int normalize(int action,int mask) { return visible(mask,action)?action:0; }
 static int move(int action,int direction,int mask) {
  int next=normalize(action,mask);
  for(int i=0;i<ENTRIES.length;i++) {
   next=(next+(direction<0?ENTRIES.length-1:1))%ENTRIES.length;
   if(visible(mask,next)) return next;
  }
  return 0;
 }
}

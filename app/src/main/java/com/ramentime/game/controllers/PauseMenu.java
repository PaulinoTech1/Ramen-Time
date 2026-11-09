package com.ramentime.game.controllers;
/** Stable action IDs: hiding an entry never changes what another ID does. */
final class PauseMenu {
 static final int BASELINE=(1<<0)|(1<<1)|(1<<5)|(1<<6)|(1<<7);
 static final String[] ENTRIES={"Resume","Character","Bowl Builder","Quest Journal","World Map","Settings","Controller Options","Return to Main Menu"};
 static boolean visible(int mask,int action) { return action>=0 && action<ENTRIES.length && (mask&(1<<action))!=0; }
 static int normalize(int action,int mask) { return visible(mask,action)?action:0; }
 static int move(int action,int direction,int mask) {
  int next=normalize(action,mask);
  for(int i=0;i<ENTRIES.length;i++) {
   next=(next+(direction<0?7:1))%ENTRIES.length;
   if(visible(mask,next)) return next;
  }
  return 0;
 }
}

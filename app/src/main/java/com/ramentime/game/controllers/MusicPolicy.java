package com.ramentime.game.controllers;
/** Pure policy; no device measurements or gameplay feedback. */
final class MusicPolicy {
 static boolean shouldPlay(boolean active,boolean muted,boolean focused,boolean prepared) { return active && !muted && focused && prepared; }
 static int scene(boolean fortune,int openingStage,boolean counter,boolean world,int outcome,boolean bossAlive) {
  if(!fortune && openingStage==1) return 2; // deliberate arrival silence
  if(!fortune && !counter && !world && openingStage==2 && outcome==1) return 2; // chicken farewell
  return !fortune && openingStage==2 && !counter && !world && outcome==0 && bossAlive?1:0;
 }
 static String asset(boolean fight) { return fight?"music/hope-battle.ogg":"music/medieval-fair-loop.ogg"; }
}
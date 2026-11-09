package com.ramentime.game.controllers;
import java.util.HashMap;
/** Shared menu input: hat/stick hysteresis, key/axis deduplication, release to step. */
final class MenuNavigation {
 private static final class State { int key,axis,held; }
 private final HashMap<Integer,State> devices=new HashMap<>();
 // Global (cross-device) 100 ms step throttle. Correct for pause-only use
 // (a single actor), but if this is ever reused for a multi-player menu the
 // throttle must become per-device, or one player's input will eat another's.
 private long lastStep=-1;
 void reset() { devices.clear(); lastStep=-1; }
 int axis(int device,float hat,float stick,long now) {
  State s=devices.computeIfAbsent(device,k->new State());
  if(!Float.isFinite(hat)) hat=0; if(!Float.isFinite(stick)) stick=0;
  if(Math.abs(hat)>.5f) s.axis=hat<0?-1:1;
  else if(Math.abs(stick)>.6f) s.axis=stick<0?-1:1;
  else if(Math.abs(stick)<.3f) s.axis=0;
  return step(s,now);
 }
 int key(int device,int direction,boolean down,long now) {
  State s=devices.computeIfAbsent(device,k->new State());
  if(down) s.key=direction; else if(s.key==direction) s.key=0;
  return step(s,now);
 }
 private int step(State s,long now) {
  int direction=s.key!=0?s.key:s.axis;
  if(direction==0) { s.held=0; return 0; }
  if(direction==s.held) return 0;
  s.held=direction;
  if(lastStep>=0 && now-lastStep<100) return 0;
  lastStep=now; return direction;
 }
}

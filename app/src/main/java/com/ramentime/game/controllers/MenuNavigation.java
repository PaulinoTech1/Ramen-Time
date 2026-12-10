package com.ramentime.game.controllers;
import java.util.HashMap;
/** Shared menu input: hat/stick hysteresis, key/axis deduplication, release to step. */
final class MenuNavigation {
 private static final class State { int key,axis,held; long lastStep=-1; }
 private final HashMap<Integer,State> devices=new HashMap<>();
 // Per-device 100 ms step throttle: each pad carries its own last-step
 // timestamp, so one player's step never eats another player's step in
 // a multi-player menu (the lobby shares this instance across pads).
 void reset() { devices.clear(); }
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
  // Menus depth 3: the throttle delays a fast reversal, it must
  // not latch held first and eat the step forever. Held latches
  // only when a step is emitted; a throttled direction still held
  // on the next hat motion or key repeat steps once 100 ms clears.
  if(s.lastStep>=0 && now-s.lastStep<100) return 0;
  s.held=direction;
  s.lastStep=now; return direction;
 }
}

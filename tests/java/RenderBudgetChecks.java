package com.ramentime.game.controllers;
public final class RenderBudgetChecks {
 private static int checks;
 private static void check(boolean ok) { ++checks; if(!ok) throw new AssertionError("render budget check "+checks); }
 public static void main(String[] args) {
  RenderBudget b=new RenderBudget(); check(b.fps()==60 && b.heightCap()==900);
  int frames=0; for(int i=0;i<1200;i++) if(b.due(i*8_333_333L)) ++frames;
  check(frames>=599 && frames<=601);
  b.thermal(0,.85f,0); check(b.heightCap()==720 && b.fps()==60);
  b.thermal(0,.96f,10000); check(b.heightCap()==540 && b.fps()==30);
  // Phase I: the throttle paces at the throttled rate too: 1200 callbacks
  // at 120 Hz span 10 s, so 30 fps admits ~300 frames.
  b.resetClock(); int slow=0; for(int i=0;i<1200;i++) if(b.due(i*8_333_333L)) ++slow;
  check(slow>=299 && slow<=301);
  b.thermal(0,.5f,20000); b.thermal(0,.5f,79999); check(b.fps()==30);
  b.thermal(0,.5f,80000); check(b.heightCap()==720);
  b.thermal(0,.5f,90000); b.thermal(1,.5f,100000); b.thermal(0,.5f,110000);
  b.thermal(0,.5f,160000); check(b.heightCap()==720);
  b.thermal(0,.5f,170000); check(b.heightCap()==900);
  b.thermal(3,Float.NaN,180000); check(b.fps()==30);
  b.thermal(0,Float.NaN,190000); b.thermal(0,Float.NaN,250000); check(b.heightCap()==720);
  b.resetClock(); check(b.due(1) && !b.due(2));
  b.thermal(0,Float.NaN,260000); b.thermal(0,Float.NaN,320000); check(b.heightCap()==900);
  System.out.println(checks+" render-budget checks passed");
 }
}

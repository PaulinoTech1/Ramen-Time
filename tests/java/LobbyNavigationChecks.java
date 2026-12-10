package com.ramentime.game.controllers;
public final class LobbyNavigationChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // F2: the lobby drives focus through one shared MenuNavigation fed by
  // both the D-pad keys and the hat/stick axis, so one physical press
  // steps exactly once no matter which input form the pad sends. Focus
  // movement itself is Android View code (ControllerActivity), verified
  // by the PC gate; this file pins the input contract it is fed.
  MenuNavigation nav=new MenuNavigation();
  check(nav.key(42,1,true,0)==1,"D-pad down steps once");
  check(nav.key(42,1,true,10)==0,"a held D-pad key does not repeat");
  check(nav.key(42,1,false,20)==0,"release rearms without moving");
  check(nav.key(42,1,true,150)==1,"the next D-pad press after release steps again");
  check(nav.key(42,1,false,160)==0,"release after the second press");
  check(nav.axis(42,1,0,300)==1,"hat down steps");
  check(nav.key(42,1,true,320)==0,"the synthesized D-pad key for the same hat press does not double-step");
  check(nav.axis(42,0,0,330)==0,"hat release clears the held direction");
  check(nav.key(42,1,false,340)==0,"key release after a hat press is harmless");
  check(nav.key(42,-1,true,500)==-1,"D-pad up steps after the hat press");
  check(nav.key(42,-1,false,510)==0,"release after the up press");
  nav.reset();
  check(nav.axis(42,0,.7f,0)==1,"left stick down steps");
  check(nav.axis(42,0,0,100)==0,"stick release rearms");
  check(nav.axis(42,0,-.8f,200)==-1,"stick up steps after release");
  check(nav.axis(77,0,0,250)==0,"another controller's neutral does not move the selection");
  check(nav.key(77,1,true,400)==1,"an unjoined controller's D-pad steps too; focus needs no joined slot");
  // F2 device path (C1): the RT_3 0.1.26 repro pad sends its D-pad as
  // hat-axis motion ONLY, with no DPAD key events at all (five hat-down
  // + five hat-up, each with a neutral release, moved no lobby focus
  // on device while the same pad moved the pause selection). Hat-only
  // input through one shared nav instance must step once per press.
  // The View half of the device path (lobby buttons focusable in touch
  // mode, ControllerActivity.button) is Android View code and is
  // verified by the device re-test, not by this file; this file pins
  // the input contract that half is fed.
  MenuNavigation device=new MenuNavigation();
  long t=0;
  for(int i=0;i<5;i++) {
   check(device.axis(42,1,0,t)==1,"device hat down "+i+" steps");
   t+=200;
   check(device.axis(42,0,0,t)==0,"device hat release "+i+" rearms");
   t+=200;
  }
  for(int i=0;i<5;i++) {
   check(device.axis(42,-1,0,t)==-1,"device hat up "+i+" steps");
   t+=200;
   check(device.axis(42,0,0,t)==0,"device hat release "+i+" rearms");
   t+=200;
  }
  // The lobby shares one nav instance across pads: a second pad steps
  // on its own throttle at the same timestamp the first pad stepped.
  check(device.axis(42,1,0,t)==1,"first pad steps again");
  check(device.axis(77,1,0,t)==1,"second pad steps at the same instant");
  // Menus depth 3: a fast direction reversal inside the 100 ms
  // throttle must not latch held and eat the step forever. The
  // reversal is delayed, then steps while still held (hat motion
  // and key repeats keep feeding the nav).
  MenuNavigation fast=new MenuNavigation();
  check(fast.axis(42,1,0,0)==1,"fast hat down steps");
  check(fast.axis(42,0,0,20)==0,"fast hat release rearms");
  check(fast.axis(42,-1,0,50)==0,"reversal inside throttle is delayed, not stepped");
  check(fast.axis(42,-1,0,150)==-1,"held reversal steps once throttle clears");
  check(fast.axis(42,-1,0,400)==0,"held reversal does not repeat after stepping");
  System.out.println("Lobby navigation checks="+checks+" PASS");
 }
}

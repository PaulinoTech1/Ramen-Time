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
  System.out.println("Lobby navigation checks="+checks+" PASS");
 }
}

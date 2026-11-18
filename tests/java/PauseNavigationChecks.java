package com.ramentime.game.controllers;
public final class PauseNavigationChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  int base=PauseMenu.BASELINE;
  check(!PauseMenu.visible(base,2),"Bowl Builder is absent before discovery");
  check(PauseMenu.move(1,1,base)==5,"down skips every hidden feature");
  check(PauseMenu.move(5,-1,base)==1,"up skips every hidden feature");
  check(PauseMenu.move(0,-1,base)==7,"up wraps to the last known action");
  check(PauseMenu.normalize(2,base)==0,"stale hidden selection resets to Resume");
  check(PauseMenu.move(1,1,base|(1<<2))==2,"discovery makes Bowl Builder selectable with its stable action ID");
  for(int combination=0;combination<8;combination++) {
   int mask=base|((combination&1)!=0?1<<2:0)|((combination&2)!=0?1<<3:0)|((combination&4)!=0?1<<4:0);
   for(int direction:new int[]{-1,1}) {
    int selection=0; java.util.HashSet<Integer> reached=new java.util.HashSet<>();
    do { reached.add(selection); selection=PauseMenu.move(selection,direction,mask); check(PauseMenu.visible(mask,selection),"navigation never selects a hidden option"); } while(selection!=0 && reached.size()<9);
    check(selection==0 && reached.size()==Integer.bitCount(mask),"every visible action is reachable exactly once in a cycle");
   }
  }
  check(!PauseMenu.visible(base,PauseMenu.RESTART),"Restart fight is absent without the restart bit");
  check(!PauseMenu.visible(base|(1<<8),PauseMenu.RESTART),"the cat discovery bit does not surface Restart fight");
  check(PauseMenu.visible(base|PauseMenu.RESTART_BIT,PauseMenu.RESTART),"the restart bit surfaces Restart fight");
  // Batch S0, A7: Restart fight is offered while any fight is
  // paused, opening or regional. The predicate is the modal
  // guards only; a regional fight satisfies the same shape, so
  // regionalActive is deliberately not an input.
  check(PauseMenu.restartable(false,false,false,false,false,false,false,false),"a paused fight with no modal open is restartable");
  check(!PauseMenu.restartable(true,false,false,false,false,false,false,false),"the opening hides Restart fight");
  check(!PauseMenu.restartable(false,true,false,false,false,false,false,false),"the counter hides Restart fight");
  check(!PauseMenu.restartable(false,false,true,false,false,false,false,false),"the soy shop hides Restart fight");
  check(!PauseMenu.restartable(false,false,false,true,false,false,false,false),"the Bowl Builder hides Restart fight");
  check(!PauseMenu.restartable(false,false,false,false,true,false,false,false),"the pressure challenge hides Restart fight");
  check(!PauseMenu.restartable(false,false,false,false,false,true,false,false),"cooking hides Restart fight");
  check(!PauseMenu.restartable(false,false,false,false,false,false,true,false),"exploration hides Restart fight");
  check(!PauseMenu.restartable(false,false,false,false,false,false,false,true),"fortune hides Restart fight");
  check(!PauseMenu.restartable(true,true,true,true,true,true,true,true),"every modal open hides Restart fight");
  check(PauseMenu.move(0,-1,base|PauseMenu.RESTART_BIT)==PauseMenu.RESTART,"up wraps to Restart fight when it is visible");
  check(PauseMenu.move(7,1,base|PauseMenu.RESTART_BIT)==PauseMenu.RESTART,"down from Return to Main Menu reaches Restart fight");
  check(PauseMenu.move(PauseMenu.RESTART,1,base|PauseMenu.RESTART_BIT)==0,"down wraps past Restart fight to Resume");
  for(int combination=0;combination<8;combination++) {
   int mask=base|PauseMenu.RESTART_BIT|((combination&1)!=0?1<<2:0)|((combination&2)!=0?1<<3:0)|((combination&4)!=0?1<<4:0);
   for(int direction:new int[]{-1,1}) {
    int selection=0; java.util.HashSet<Integer> reached=new java.util.HashSet<>();
    do { reached.add(selection); selection=PauseMenu.move(selection,direction,mask); check(PauseMenu.visible(mask,selection),"navigation never selects a hidden option"); } while(selection!=0 && reached.size()<10);
    check(selection==0 && reached.size()==Integer.bitCount(mask),"every visible action including Restart fight is reachable exactly once in a cycle");
   }
  }
  MenuNavigation nav=new MenuNavigation();
  check(nav.axis(42,1,0,0)==1,"hat down works without a joined player slot");
  check(nav.axis(42,1,0,500)==0,"held hat does not skip entries");
  check(nav.key(42,1,true,510)==0,"duplicate D-pad key event does not double-step");
  check(nav.axis(42,0,0,520)==0,"key state keeps a duplicate axis release from rearming");
  check(nav.key(42,1,false,530)==0,"release rearms without moving");
  check(nav.key(42,-1,true,700)==-1,"fresh up key works");
  check(nav.key(42,-1,true,900)==0,"key repeat does not skip entries");
  nav.reset();
  check(nav.axis(42,0,.7f,0)==1,"left stick down works");
  check(nav.axis(42,0,.4f,300)==0,"stick hysteresis holds through threshold jitter");
  check(nav.axis(42,0,.1f,400)==0,"stick returns to neutral");
  check(nav.axis(42,0,-.8f,600)==-1,"stick up works after release");
  check(nav.axis(77,0,0,650)==0,"another controller's neutral does not move the selection");
  nav.reset();
  check(nav.axis(42,Float.NaN,Float.POSITIVE_INFINITY,0)==0,"non-finite axes do not move menus");
  check(nav.key(42,1,true,200)==1,"key path works after focus/reset");
  check(nav.key(42,1,false,210)==0,"key release is harmless");
  check(nav.axis(42,1,0,220)==0,"late duplicate axis cannot double-step a physical key press");
  check(nav.axis(42,0,0,300)==0,"duplicate axis can release");
  check(nav.axis(42,1,0,500)==1,"a later intentional press still works");
  System.out.println("Pause navigation checks="+checks+" PASS");
 }
}

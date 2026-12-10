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
  // Batch S1: Back to Boss Select rides bit 12, and the suite mask
  // is Resume/Controller Options/Exit plus Restart/Back-to-Select
  // only while a fight is live.
  check(PauseMenu.ENTRIES.length==10,"the pause menu has ten entries with Back to Boss Select");
  check(PauseMenu.ENTRIES[PauseMenu.BACK_TO_SELECT].equals("Back to Boss Select"),"entry 9 is Back to Boss Select");
  check(PauseMenu.BACK_TO_SELECT==9,"Back to Boss Select keeps the stable action ID 9");
  check(PauseMenu.BACK_TO_SELECT_BIT==(1<<12),"Back to Boss Select rides bit 12");
  check(!PauseMenu.visible(base,PauseMenu.BACK_TO_SELECT),"Back to Boss Select is absent without its bit");
  check(!PauseMenu.visible(base|(1<<9),PauseMenu.BACK_TO_SELECT),"the canal discovery bit does not surface Back to Boss Select");
  check(!PauseMenu.visible(base|(1<<8),PauseMenu.BACK_TO_SELECT),"the cat discovery bit does not surface Back to Boss Select");
  check(!PauseMenu.visible(base|(1<<10),PauseMenu.BACK_TO_SELECT),"the counter discovery bit does not surface Back to Boss Select");
  check(PauseMenu.visible(base|PauseMenu.BACK_TO_SELECT_BIT,PauseMenu.BACK_TO_SELECT),"the bit 12 flag surfaces Back to Boss Select");
  check(!PauseMenu.visible(base|PauseMenu.RESTART_BIT,PauseMenu.BACK_TO_SELECT),"the restart bit does not surface Back to Boss Select");
  check(!PauseMenu.visible(base|PauseMenu.BACK_TO_SELECT_BIT,PauseMenu.RESTART),"the Back-to-Select bit does not surface Restart fight");
  int suiteSelect=PauseMenu.suiteMask(false);
  int suiteFight=PauseMenu.suiteMask(true);
  check(suiteSelect==((1<<0)|(1<<6)|(1<<7)),"the select/results suite mask is Resume, Controller Options, and Exit only");
  check(suiteFight==(suiteSelect|PauseMenu.RESTART_BIT|PauseMenu.BACK_TO_SELECT_BIT),"the live-fight suite mask adds Restart and Back to Boss Select");
  for(int action=0;action<PauseMenu.ENTRIES.length;action++) {
   boolean inSelect=action==0 || action==6 || action==7;
   check(PauseMenu.visible(suiteSelect,action)==inSelect,"the select suite mask shows only Resume, Controller Options, and Exit");
   boolean inFight=action==0 || action==6 || action==7 || action==PauseMenu.RESTART || action==PauseMenu.BACK_TO_SELECT;
   check(PauseMenu.visible(suiteFight,action)==inFight,"the fight suite mask shows the suite entries only");
  }
  check(PauseMenu.normalize(PauseMenu.RESTART,suiteSelect)==0,"a stale Restart selection resets to Resume on the select screen");
  check(PauseMenu.normalize(PauseMenu.BACK_TO_SELECT,suiteSelect)==0,"a stale Back-to-Select selection resets to Resume on the select screen");
  check(PauseMenu.move(0,-1,suiteFight)==PauseMenu.BACK_TO_SELECT,"up wraps to Back to Boss Select in a live suite fight");
  check(PauseMenu.move(PauseMenu.RESTART,1,suiteFight)==PauseMenu.BACK_TO_SELECT,"down from Restart fight reaches Back to Boss Select");
  check(PauseMenu.move(PauseMenu.BACK_TO_SELECT,1,suiteFight)==0,"down wraps past Back to Boss Select to Resume");
  check(PauseMenu.move(0,-1,suiteSelect)==7,"up wraps to Return to Main Menu on the select screen");
  for(int direction:new int[]{-1,1}) {
   int selection=0; java.util.HashSet<Integer> reached=new java.util.HashSet<>();
   do { reached.add(selection); selection=PauseMenu.move(selection,direction,suiteFight); check(PauseMenu.visible(suiteFight,selection),"suite navigation never selects a hidden option"); } while(selection!=0 && reached.size()<10);
   check(selection==0 && reached.size()==Integer.bitCount(suiteFight),"every suite fight entry is reachable exactly once in a cycle");
  }
  for(int direction:new int[]{-1,1}) {
   int selection=0; java.util.HashSet<Integer> reached=new java.util.HashSet<>();
   do { reached.add(selection); selection=PauseMenu.move(selection,direction,suiteSelect); check(PauseMenu.visible(suiteSelect,selection),"select-screen navigation never selects a hidden option"); } while(selection!=0 && reached.size()<10);
   check(selection==0 && reached.size()==Integer.bitCount(suiteSelect),"every select-screen suite entry is reachable exactly once in a cycle");
  }
  // F2+F3+F4 batch, F3: Back fires on the profile Dodge binding, or on
  // the physical Circle button when Circle is otherwise unbound on that
  // pad (a profile whose Dodge binding was lost or rebound left Circle
  // dead as Back on that pad only). The panel map: every nested panel
  // backs to the menu list, except the QA Lab, which backs to Settings,
  // and a running Lab, which cancels and stays.
  check(PauseMenu.back(0,false)==PauseMenu.BACK_RESUME,"Circle on the menu list resumes the game");
  check(PauseMenu.back(1,false)==0,"Circle in Character backs to the menu list");
  check(PauseMenu.back(2,false)==0,"Circle in Quest Journal backs to the menu list");
  check(PauseMenu.back(3,false)==0,"Circle in Settings backs to the menu list");
  check(PauseMenu.back(4,false)==0,"Circle in Controller Options backs to the menu list");
  check(PauseMenu.back(5,false)==3,"Circle in the idle QA Lab backs to Settings");
  check(PauseMenu.back(5,true)==5,"Circle in a running QA Lab cancels and stays");
  int circle=97,cross=99; // KeyEvent.KEYCODE_BUTTON_B / KEYCODE_BUTTON_X
  check(PauseMenu.isBackKey(circle,circle,circle,false),"Circle backs on its own Dodge binding");
  check(PauseMenu.isBackKey(cross,cross,circle,false),"a rebound Dodge binding backs on that key");
  check(PauseMenu.isBackKey(circle,cross,circle,true),"Circle backs when it is otherwise unbound on the pad");
  check(!PauseMenu.isBackKey(circle,cross,circle,false),"Circle does not back when it is bound to something else");
  check(PauseMenu.isBackKey(circle,0,circle,true),"Circle backs when the pad has no Dodge binding at all");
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
  // Menus depth 2: touch MENU shortcuts obey the same visibility mask
  // as the controller list (suite mode hides Settings/QA Lab), and
  // Return to Main Menu is a two-press destructive entry like Restart.
  int suite=PauseMenu.suiteMask(true);
  check(!PauseMenu.touchAllowed(suite,1),"touch Character shortcut is closed in suite mode");
  check(!PauseMenu.touchAllowed(suite,5),"touch Settings shortcut is closed in suite mode");
  check(!PauseMenu.touchAllowed(suite,PauseMenu.QA_LAB_TOUCH),"touch QA Lab shortcut is closed in suite mode");
  check(PauseMenu.touchAllowed(suite,6),"touch Controllers shortcut stays open in suite mode");
  check(PauseMenu.touchAllowed(suite,7),"touch Exit shortcut stays open in suite mode");
  check(PauseMenu.touchAllowed(base,1),"touch Character shortcut is open in campaign pause");
  check(PauseMenu.touchAllowed(base,PauseMenu.QA_LAB_TOUCH),"touch QA Lab shortcut is open when Settings is visible");
  check(!PauseMenu.touchAllowed(base,2),"touch Bowl Builder shortcut stays closed before discovery");
  check(PauseMenu.entryLabel(7,false,"Confirm (X)").equals("Return to Main Menu"),"unarmed Return entry reads plainly");
  check(PauseMenu.entryLabel(7,true,"Confirm (X)").equals("Return to Main Menu? Press Confirm (X) again"),"armed Return entry names the second press");
  check(PauseMenu.entryLabel(PauseMenu.RESTART,true,"Confirm (X)").equals("Restart fight? Press Confirm (X) again"),"armed Restart entry names the second press");
  check(PauseMenu.entryLabel(0,true,"Confirm (X)").equals("Resume"),"non-destructive entries never arm");
  check(PauseMenu.settingsRowActs(6,false)==false,"Cast Gameplay row is informational, Confirm changes nothing");
  check(PauseMenu.settingsRowActs(7,false)==false,"voice rows do not act when voice is unavailable");
  check(PauseMenu.settingsRowActs(7,true)==true,"voice rows act when voice is available");
  check(PauseMenu.settingsRowActs(0,false)==true,"UI Scale row always acts");
  check(PauseMenu.settingsRowActs(8,true,false)==false,"voice style row does not act with one usable voice");
  check(PauseMenu.settingsRowActs(8,true,true)==true,"voice style row acts when voices can cycle");
  check(PauseMenu.settingsMove(5,0)==5,"settings zero direction does not move");
  // Settings rows (menus refinement 2026-12-09): the accessibility
  // options that already existed in prefs and the engine (hold to
  // mash, auto-cross streets, high contrast) must be reachable rows.
  // The row model lives in PauseMenu so navigation is testable here.
  check(PauseMenu.SETTINGS_ROWS==14,"settings has fourteen rows including accessibility and longer prompts");
  check(PauseMenu.SETTINGS_HOLD_TO_MASH==3,"hold to mash is a settings row");
  check(PauseMenu.SETTINGS_AUTO_CROSS==4,"auto-cross streets is a settings row");
  check(PauseMenu.SETTINGS_HIGH_CONTRAST==5,"high contrast is a settings row");
  check(PauseMenu.SETTINGS_QA_LAB==11,"QA Lab row index follows the accessibility rows");
  check(PauseMenu.SETTINGS_FIELD_MANUAL==12,"Field Manual row follows QA Lab");
  check(PauseMenu.SETTINGS_LONGER_PROMPTS==13,"Longer prompts is the last settings row");
  check(PauseMenu.settingsMove(0,-1)==13,"settings up wraps to the last row");
  check(PauseMenu.settingsMove(13,1)==0,"settings down wraps to the first row");
  check(PauseMenu.settingsMove(2,1)==3,"settings down reaches hold to mash");
  {
   int row=0; java.util.HashSet<Integer> reached=new java.util.HashSet<>();
   do { reached.add(row); row=PauseMenu.settingsMove(row,1); check(row>=0 && row<PauseMenu.SETTINGS_ROWS,"settings selection stays in range"); } while(row!=0 && reached.size()<20);
   check(reached.size()==PauseMenu.SETTINGS_ROWS,"every settings row is reachable in one cycle");
  }
  // Stochastic menu mashing (archetype navigation): seeded random
  // up/down/confirm/back over the pause state machine must never
  // soft-lock, never select a hidden entry, never leave the settings
  // range, and Back must always reach resume in at most three presses.
  {
   java.util.Random rng=new java.util.Random(20261209L);
   int mask=base|(1<<2)|(1<<3)|(1<<4)|PauseMenu.RESTART_BIT;
   int panel=0,selection=0,settings=0;
   for(int step=0;step<200000;step++) {
    int action=rng.nextInt(4); // 0 up, 1 down, 2 confirm, 3 back
    if(action<2) {
     int dir=action==0?-1:1;
     if(panel==0) selection=PauseMenu.move(selection,dir,mask);
     else if(panel==3) settings=PauseMenu.settingsMove(settings,dir);
    } else if(action==2) {
     if(panel==0) {
      if(selection==1) panel=1; else if(selection==3) panel=2;
      else if(selection==5) { panel=3; settings=0; }
      else if(selection==6) panel=4;
      // Resume, Bowl Builder, World Map, Return, Restart leave pause;
      // the model restarts at the menu list, as reopening pause does.
      else { panel=0; selection=0; }
     } else if(panel==3 && settings==PauseMenu.SETTINGS_QA_LAB) panel=5;
     else if(panel==1) panel=0; // character sheet confirm backs out
    } else {
     int target=PauseMenu.back(panel,false);
     if(target==PauseMenu.BACK_RESUME) { panel=0; selection=0; }
     else panel=target;
    }
    if(step%1000==0) {
     check(PauseMenu.visible(mask,selection),"mashing never selects a hidden pause entry");
     check(settings>=0 && settings<PauseMenu.SETTINGS_ROWS,"mashing never leaves the settings range");
     check(panel>=0 && panel<=5,"mashing never leaves the panel set");
     int probe=panel,presses=0;
     while(probe!=0 && presses<4) { int t=PauseMenu.back(probe,false); if(t==PauseMenu.BACK_RESUME) { probe=0; presses++; break; } probe=t; presses++; }
     check(probe==0 && presses<=3,"back always reaches resume in at most three presses");
    }
   }
  }
  System.out.println("Pause navigation checks="+checks+" PASS");
 }
}

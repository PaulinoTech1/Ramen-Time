// Session integration (Living Worcester + Comedy): the world clock advances
// in step(), NPC schedules follow clock and area, the Stuggle Brother steps
// and VIBE CHECKs in Kelley Square, Turtle Boy examines in Worcester Common,
// Technocopia rewards grant exactly once, and all new records restore
// transactionally.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,4>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
// Drive a session into exploration in the given area.
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight; // reach fightReady without playing the opening
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory; // encounter ended, counter allowed
 s.world.enter(presence);
 s.world.area=area;
 // Walkers start at the default positions; the caller moves them.
}
int main() {
 // --- The world clock advances with gameplay ---
 {
  Session s; const int d0=s.clock.day,m0=s.clock.minuteOfDay;
  auto in=idle();
  for(int i=0;i<60;i++) s.step(in,15);
  require(s.clock.minuteOfDay==m0+1 && s.clock.day==d0,"the clock advances one in-game minute per 60 ticks");
  require(s.clock.hour()==8,"the clock starts at 08:00");
 }
 // --- NPC schedules follow the clock and the area ---
 {
  Session s; exploreIn(s,AreaId::Market);
  auto in=idle();
  s.step(in,15); // 08:00, Market
  require(s.npcs.present(NpcId::KindEmployee),"Mara is present at 08:00 at the Market");
  require(!s.npcs.present(NpcId::UnfriendlyChef),"Chef Okafor starts at 10:00");
  // Advance the clock to 10:00 (2 hours = 120 minutes = 7200 ticks).
  for(int i=0;i<7200;i++) s.step(in,15);
  require(s.clock.hour()==10,"the clock reaches 10:00");
  require(s.npcs.present(NpcId::UnfriendlyChef),"Chef Okafor is present at 10:00");
  // Talking to Mara raises familiarity and shows her line.
  s.world.walkers[0].x=0; s.world.walkers[0].z=-2; // stand by Mara
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.npcs.npcs[0].rel.familiarity==1,"talking to Mara raises familiarity");
  require(s.ambientText.find("usual")!=std::string::npos,"Mara's line is shown");
 }
 // --- The Stuggle Brother steps and VIBE CHECKs in Kelley Square ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare);
  // Set the clock to the afternoon (12:00) so he is on schedule.
  s.clock.minuteOfDay=720;
  auto in=idle();
  s.step(in,15);
  require(s.stuggle.present,"the Stuggle Brother is present at noon in Kelley Square");
  // Walk player 0 to him and let the VIBE CHECK fire.
  s.world.walkers[0].x=s.stuggle.x; s.world.walkers[0].z=s.stuggle.z;
  s.step(in,15);
  require(s.stuggle.encounterActive,"the VIBE CHECK fires when a player is near");
  require(s.ambientText.find("VIBE CHECK")!=std::string::npos,"the VIBE CHECK text is shown");
  // No second shout while the encounter is active.
  s.step(in,15);
  require(s.stuggle.encounterActive,"the encounter stays active");
 }
 // --- Turtle Boy examines in Worcester Common ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=0; s.world.walkers[0].z=0; // stand at the statue
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.turtle.interactionsThisVisit==1,"examining Turtle Boy registers an interaction");
  require(s.ambientText.find("nice turtle")!=std::string::npos,"the first Turtle Boy line is shown");
  // A second examine (after the first interaction finishes and the button
  // is released) continues the sequence.
  for(int i=0;i<250;i++) s.step(idle(),15); // let the first interaction finish
  auto talk2=idle(); talk2[0].interact=true; s.step(talk2,15);
  require(s.turtle.interactionsThisVisit==2,"a second examine continues the sequence");
  require(s.ambientText.find("Still a pretty nice turtle")!=std::string::npos,"the second Turtle Boy line is shown");
 }
 // --- Miss Ramen exterior examines on Southbridge Street ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the diner
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.missRamen.interactionsThisVisit==1,"examining Miss Ramen registers an interaction");
  require(s.ambientText.find("1948")!=std::string::npos,"the first Miss Ramen line names 1948");
  require(s.ambientText.find("Square to enter")==std::string::npos,"the exterior never promises entry");
  // A second examine (after the first interaction finishes and the button
  // is released) continues the sequence to the blue pillar.
  for(int i=0;i<250;i++) s.step(idle(),15); // let the first interaction finish
  auto talk2=idle(); talk2[0].interact=true; s.step(talk2,15);
  require(s.missRamen.interactionsThisVisit==2,"a second examine continues the sequence");
  require(s.ambientText.find("blue pillar")!=std::string::npos,"the second Miss Ramen line names the blue pillar");
  // Standing at Hurricane Betty's does not examine the diner.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  auto talk3=idle(); talk3[0].interact=true; s.step(talk3,15);
  require(s.missRamen.interactionsThisVisit==2,"examining from Betty's side does not advance the diner sequence");
 }
 // --- Miss Ramen interior: the open door admits the party (M4) ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the diner
  // Before the exterior sequence is complete, Square examines, not enters.
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.missRamen.interactionsThisVisit==1 && s.missInterior.interactionsThisVisit==0,"an unfinished exterior examines instead of entering");
  require(s.ambientText.find("1948")!=std::string::npos,"the first press still shows the exterior");
  // Finish the exterior sequence (four more examines).
  for(int e=0;e<4;e++) {
   for(int i=0;i<250;i++) s.step(idle(),15);
   auto t=idle(); t[0].interact=true; s.step(t,15);
  }
  require(s.missRamen.sequenceComplete,"five examines complete the exterior sequence");
  // The next Square press steps inside: beat 0, the counter.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto enter=idle(); enter[0].interact=true; s.step(enter,15);
  require(s.missInterior.interactionsThisVisit==1,"entering Miss Ramen registers an interior interaction");
  require(s.missRamen.interactionsThisVisit==5,"entering does not advance the exterior sequence");
  require(s.ambientText.find("counter")!=std::string::npos,"the first interior beat names the counter");
  // A second interior press (after the first finishes) shows the menu.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto menu=idle(); menu[0].interact=true; s.step(menu,15);
  require(s.missInterior.interactionsThisVisit==2,"a second interior press continues the sequence");
  require(s.ambientText.find("#812")!=std::string::npos,"the second interior beat names the house bowl #812");
 }
 // --- Miss Ramen ordering (Day 2 task 8): a real 3-bowl menu ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the diner
  // Finish the exterior sequence (5 examines) and the interior tour (5 beats).
  for(int e=0;e<5;e++) {
   for(int i=0;i<250;i++) s.step(idle(),15);
   auto t=idle(); t[0].interact=true; s.step(t,15);
  }
  require(s.missRamen.sequenceComplete,"five examines complete the exterior sequence");
  for(int b=0;b<5;b++) {
   for(int i=0;i<250;i++) s.step(idle(),15);
   auto t=idle(); t[0].interact=true; s.step(t,15);
  }
  require(s.missInterior.sequenceComplete,"five beats complete the interior sequence");
  // The next Square press opens the ordering menu, not a sixth tour beat.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto open=idle(); open[0].interact=true; s.step(open,15);
  require(s.missInterior.ordering,"Square after the tour opens the ordering menu");
  require(s.missInterior.interactionsThisVisit==5,"ordering does not replay the tour beats");
  require(s.ambientText.find("MISS RAMEN")!=std::string::npos && s.ambientText.find("#812")!=std::string::npos,"the ordering menu names the diner and the house bowl");
  // Order the #812: confirm on cursor 0.
  const int tickets0=s.meal.diners[0].tickets;
  for(int i=0;i<25;i++) s.step(idle(),15); // clear the release hold, pass the 20-tick min
  auto buy=idle(); buy[0].fire=true; s.step(buy,15);
  auto rel=idle(); s.step(rel,15);
  require(s.meal.diners[0].tickets==tickets0-4 && s.meal.diners[0].missTray[0]==1,"ordering the #812 costs 4 tickets and fills the tray");
  // Eat it: nav to the eat action (cursor 3) and confirm.
  for(int n=0;n<3;n++) { auto nav=idle(); nav[0].z=1; s.step(nav,15); auto zr=idle(); s.step(zr,15); }
  require(s.missInterior.orderCursor==3,"three nav presses reach the eat action");
  const int full0=s.meal.diners[0].fullness;
  auto eat=idle(); eat[0].fire=true; s.step(eat,15);
  auto rel2=idle(); s.step(rel2,15);
  require(s.meal.diners[0].missTray[0]==0 && s.meal.diners[0].fullness==full0+35,"eating the #812 empties the tray and adds 35 fullness");
  // Leave with dodge: the menu closes and the player is back in the world.
  for(int i=0;i<40;i++) s.step(idle(),15); // past the 60-tick dodge minimum
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,15);
  require(!s.missInterior.ordering,"dodge closes the ordering menu");
  require(s.ambientText.empty(),"the menu text clears on leave");
  // Return: Square re-opens the ordering menu directly (no tour replay).
  for(int i=0;i<5;i++) s.step(idle(),15); // release tick after the dodge close
  auto ret=idle(); ret[0].interact=true; s.step(ret,15);
  require(s.missInterior.ordering && s.missInterior.interactionsThisVisit==5,"returning re-opens the menu without replaying the tour");
 }
 // --- Totality wall: the Southbridge art environment (Art M3) ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=-2.f; // stand at the wall
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.totalityWall.interactionsThisVisit==1,"examining the Totality wall registers a wall interaction");
  require(s.missRamen.interactionsThisVisit==0 && s.missInterior.interactionsThisVisit==0,"the wall does not advance the diner sequences");
  require(s.ambientText.find("faces")!=std::string::npos,"the first wall beat names the geometric faces");
  // A second press (after the first finishes) shows the surreal detail.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto detail=idle(); detail[0].interact=true; s.step(detail,15);
  require(s.totalityWall.interactionsThisVisit==2,"a second wall press continues the sequence");
  require(s.ambientText.find("surreal")!=std::string::npos,"the second wall beat names the surreal detail");
  // Standing at Miss Ramen does not examine the wall.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto diner=idle(); diner[0].interact=true; s.step(diner,15);
  require(s.totalityWall.interactionsThisVisit==2,"examining from the diner does not advance the wall sequence");
  require(s.missRamen.interactionsThisVisit==1,"the diner press examines the exterior");
 }
 // --- Worcester Common: the city's oldest public green (Historical M9) ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the City Hall steps
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.worcesterCommon.interactionsThisVisit==1,"examining the Common registers a Common interaction");
  require(s.turtle.totalInteractions==0,"the Common examine does not advance Turtle Boy");
  require(s.easterEggs.foundCount()==0,"the Common examine does not read a plaque");
  require(s.ambientText.find("1669")!=std::string::npos,"the first Common beat names 1669");
  // A second press (after the first finishes) names the brass-star reading.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto star=idle(); star[0].interact=true; s.step(star,15);
  require(s.worcesterCommon.interactionsThisVisit==2,"a second Common press continues the sequence");
  require(s.ambientText.find("July 14, 1776")!=std::string::npos && s.ambientText.find("Isaiah Thomas")!=std::string::npos,"the second Common beat names the brass-star reading");
  // Standing at the truffle house challenges the Tyrant, not the Common.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f;
  auto truffle=idle(); truffle[0].interact=true; s.step(truffle,15);
  require(s.worcesterCommon.interactionsThisVisit==2,"a press at the truffle house does not examine the Common");
  require(s.regional.has_value(),"the truffle press starts the Tyrant fight");
  // A press at the west gate travels west instead of examining the Common:
  // the gate (-6.5,0) sits 2.5 from the steps, inside the trigger's reach.
  Session g; exploreIn(g,AreaId::WorcesterCommon);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=-6.f; g.world.walkers[0].z=-0.5f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::NorwichStreet,"a press at the Common west gate travels to Norwich Street");
  require(g.worcesterCommon.interactionsThisVisit==0,"the gate press did not examine the Common");
 }
 // --- Union Station: the 1911 railroad station (Historical M10) ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f; // stand at the station
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.unionStation.interactionsThisVisit==1,"examining the station registers a Union Station interaction");
  require(!s.regional.has_value(),"the station examine does not start the Census Hen fight");
  require(s.easterEggs.foundCount()==0,"the station examine does not read a plaque");
  require(s.ambientText.find("June 4, 1911")!=std::string::npos,"the first station beat names the June 4, 1911 opening");
  // A second press (after the first finishes) names Watson & Huckel.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto watson=idle(); watson[0].interact=true; s.step(watson,15);
  require(s.unionStation.interactionsThisVisit==2,"a second station press continues the sequence");
  require(s.ambientText.find("Watson")!=std::string::npos && s.ambientText.find("French Renaissance")!=std::string::npos,"the second station beat names Watson & Huckel and the French Renaissance style");
  // Standing at the ledger office challenges the Census Hen, not the station.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f;
  auto ledger=idle(); ledger[0].interact=true; s.step(ledger,15);
  require(s.unionStation.interactionsThisVisit==2,"a press at the ledger office does not examine the station");
  require(s.regional.has_value(),"the ledger press starts the Census Hen fight");
  // A press at the east gate travels east instead of examining the station:
  // the gate (6.5,0) sits 2.5 from the station, inside the trigger's reach.
  Session g; exploreIn(g,AreaId::PortlandStreet);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=6.f; g.world.walkers[0].z=-0.5f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::Market,"a press at the station east gate travels to Market");
  require(g.unionStation.interactionsThisVisit==0,"the gate press did not examine the station");
 }
 // --- Mechanics Hall: the 1857 concert hall (Historical M11) ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=-2.f; // stand at the hall
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.mechanicsHall.interactionsThisVisit==1,"examining the hall registers a Mechanics Hall interaction");
  require(s.easterEggs.foundCount()==0,"the hall examine does not read a plaque");
  require(s.ambientText.find("March 19, 1857")!=std::string::npos,"the first hall beat names the March 19, 1857 dedication");
  // A second press (after the first finishes) names Elbridge Boyden.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto boyden=idle(); boyden[0].interact=true; s.step(boyden,15);
  require(s.mechanicsHall.interactionsThisVisit==2,"a second hall press continues the sequence");
  require(s.ambientText.find("Boyden")!=std::string::npos && s.ambientText.find("Renaissance")!=std::string::npos,"the second hall beat names Boyden and the Renaissance style");
  // Standing at the Convention marker reads the plaque, not the hall.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-2.f; s.world.walkers[0].z=-2.f;
  auto marker=idle(); marker[0].interact=true; s.step(marker,15);
  require(s.mechanicsHall.interactionsThisVisit==2,"a press at the convention marker does not examine the hall");
  require(s.easterEggs.foundCount()==1,"the marker press reads the 1850 convention plaque");
  // A press between Turtle Boy and the hall examines Turtle Boy first:
  // the statue (0,0) sits 2.83 from the hall and routes first.
  Session t; exploreIn(t,AreaId::WorcesterCommon);
  auto ti=idle(); t.step(ti,15); // clear the post-enter input hold
  t.world.walkers[0].x=1.f; t.world.walkers[0].z=-1.f;
  auto statue=idle(); statue[0].interact=true; t.step(statue,15);
  require(t.mechanicsHall.interactionsThisVisit==0,"a press at Turtle Boy does not examine the hall");
  require(t.turtle.interactionsThisVisit==1,"the statue press examines Turtle Boy");
 }
 // --- Blackstone Canal: the buried canal (Historical M12) ---
 {
  Session s; exploreIn(s,AreaId::Canal);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f; // stand at the trace
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.blackstoneCanal.interactionsThisVisit==1,"examining the canal registers a Blackstone Canal interaction");
  require(s.easterEggs.foundCount()==0,"the canal examine does not read a plaque");
  require(s.ambientText.find("October 7, 1828")!=std::string::npos,"the first canal beat names the October 7, 1828 opening");
  // A second press (after the first finishes) names Benjamin Wright.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto wright=idle(); wright[0].interact=true; s.step(wright,15);
  require(s.blackstoneCanal.interactionsThisVisit==2,"a second canal press continues the sequence");
  require(s.ambientText.find("Benjamin Wright")!=std::string::npos && s.ambientText.find("451")!=std::string::npos,"the second canal beat names Benjamin Wright and the 451-foot rise");
  // Standing at the broth lab challenges the Tonkotsu Titan, not the canal.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto lab=idle(); lab[0].interact=true; s.step(lab,15);
  require(s.blackstoneCanal.interactionsThisVisit==2,"a press at the broth lab does not examine the canal");
  require(s.regional.has_value(),"the broth-lab press starts the Tonkotsu Titan fight");
  // A press at the west gate travels west instead of examining the canal:
  // the gate (-6.5,0) sits 2.5 from the trace, inside the trigger's reach.
  Session g; exploreIn(g,AreaId::Canal);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=-6.f; g.world.walkers[0].z=0.5f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::Market,"a press at the canal west gate travels to Market");
  require(g.blackstoneCanal.interactionsThisVisit==0,"the gate press did not examine the canal");
 }
 // --- Bancroft Tower: the 1900 stone memorial tower (Historical M13) ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-4.f; s.world.walkers[0].z=0.f; // stand at the tower
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.bancroftTower.interactionsThisVisit==1,"examining the tower registers a Bancroft Tower interaction");
  require(s.easterEggs.foundCount()==0,"the tower examine does not read a plaque");
  require(s.ambientText.find("1900")!=std::string::npos && s.ambientText.find("George Bancroft")!=std::string::npos,"the first tower beat names the 1900 plaque for George Bancroft");
  // A second press (after the first finishes) names Stephen Salisbury III.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto salisbury=idle(); salisbury[0].interact=true; s.step(salisbury,15);
  require(s.bancroftTower.interactionsThisVisit==2,"a second tower press continues the sequence");
  require(s.ambientText.find("Salisbury")!=std::string::npos && s.ambientText.find("$15,000")!=std::string::npos,"the second tower beat names Salisbury and the $15,000 cost");
  // Standing at the Elm Park marker reads the plaque, not the tower.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-2.f; s.world.walkers[0].z=2.f;
  auto marker=idle(); marker[0].interact=true; s.step(marker,15);
  require(s.bancroftTower.interactionsThisVisit==2,"a press at the Elm Park marker does not examine the tower");
  require(s.easterEggs.foundCount()==1,"the marker press reads the Elm Park plaque");
  // A press at the west gate travels west instead of examining the tower:
  // the gate (-6.5,0) sits 2.5 from the tower, so the zones overlap.
  Session g; exploreIn(g,AreaId::WorcesterCommon);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=-5.5f; g.world.walkers[0].z=0.f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::NorwichStreet,"a press at the tower west gate travels to Norwich Street");
  require(g.bancroftTower.interactionsThisVisit==0,"the gate press did not examine the tower");
 }
 // --- Green Hill Park: Worcester's largest park (Historical M14) ---
 {
  Session s; exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=0.f; // stand at the park
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.greenHillPark.interactionsThisVisit==1,"examining the park registers a Green Hill Park interaction");
  require(s.easterEggs.foundCount()==0,"the park examine does not read a plaque");
  require(s.ambientText.find("largest")!=std::string::npos && s.ambientText.find("seven hills")!=std::string::npos,"the first park beat names the largest park on one of the seven hills");
  // A second press (after the first finishes) names 1754 and the 180 acres.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto estate=idle(); estate[0].interact=true; s.step(estate,15);
  require(s.greenHillPark.interactionsThisVisit==2,"a second park press continues the sequence");
  require(s.ambientText.find("1754")!=std::string::npos && s.ambientText.find("180 acres")!=std::string::npos,"the second park beat names 1754 and the 180 acres");
  // Standing at the Smiley plaque reads the plaque, not the park.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=2.f;
  auto marker=idle(); marker[0].interact=true; s.step(marker,15);
  require(s.greenHillPark.interactionsThisVisit==2,"a press at the Smiley plaque does not examine the park");
  require(s.easterEggs.foundCount()==1,"the marker press reads the Smiley plaque");
 }
 // --- American Antiquarian Society: the 1812 learned society (Historical M14) ---
 {
  Session s; exploreIn(s,AreaId::NorwichStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=-2.f; // stand at the hall
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.antiquarianSociety.interactionsThisVisit==1,"examining the hall registers an Antiquarian Society interaction");
  require(s.ambientText.find("1812")!=std::string::npos && s.ambientText.find("Isaiah Thomas")!=std::string::npos,"the first hall beat names the 1812 founding by Isaiah Thomas");
  // A second press (after the first finishes) names the 8,000 books and the British fleet.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto gift=idle(); gift[0].interact=true; s.step(gift,15);
  require(s.antiquarianSociety.interactionsThisVisit==2,"a second hall press continues the sequence");
  require(s.ambientText.find("8,000")!=std::string::npos && s.ambientText.find("British fleet")!=std::string::npos,"the second hall beat names the 8,000 books and the British fleet");
  // A press at the east gate travels east instead of examining the hall.
  Session g; exploreIn(g,AreaId::NorwichStreet);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=6.5f; g.world.walkers[0].z=0.f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::WorcesterCommon,"a press at the Norwich east gate travels to Worcester Common");
  require(g.antiquarianSociety.interactionsThisVisit==0,"the gate press did not examine the hall");
 }
 // --- Historical Easter eggs: plaques in the existing districts (Historical M7) ---
 {
  Session s; exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=2.f; // stand at the smiley plaque
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.easterEggs.foundCount()==1,"reading the smiley plaque discovers it");
  require(s.easterEggs.found[0],"the smiley bit is set in the field guide");
  require(s.ambientText.find("Harvey Ball")!=std::string::npos,"the smiley plaque names Harvey Ball");
  // A second press (after the first finishes) rereads the plaque.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto reread=idle(); reread[0].interact=true; s.step(reread,15);
  require(s.easterEggs.foundCount()==1,"a reread does not discover a second plaque");
  require(s.ambientText.find("field guide")!=std::string::npos,"the reread says the plaque is already in the field guide");
  // Standing by Mara does not read a plaque: the smiley is 4 units from her.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=-2.f;
  auto mara=idle(); mara[0].interact=true; s.step(mara,15);
  require(s.easterEggs.foundCount()==1,"talking to Mara does not read a plaque");
  require(s.npcs.npcs[0].rel.familiarity==1,"the Mara press talks to Mara");
  // The valentine plaque, east side of the Market.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=3.f; s.world.walkers[0].z=2.f;
  auto val=idle(); val[0].interact=true; s.step(val,15);
  require(s.easterEggs.foundCount()==2,"reading the valentine plaque discovers a second plaque");
  require(s.ambientText.find("Esther Howland")!=std::string::npos,"the valentine plaque names Esther Howland");
 }
 // The fountain plaque: Turtle Boy routes first at the statue, the plaque
 // reads from its own spot.
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15);
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=0.f; // at Turtle Boy
  auto tb=idle(); tb[0].interact=true; s.step(tb,15);
  require(s.turtle.interactionsThisVisit==1,"standing at the statue examines Turtle Boy");
  require(s.easterEggs.foundCount()==0,"the statue press does not read a plaque");
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=1.f; // at the fountain plaque
  auto pl=idle(); pl[0].interact=true; s.step(pl,15);
  require(s.easterEggs.foundCount()==1,"the fountain plaque reads from its own spot");
  require(s.ambientText.find("Henry Bacon")!=std::string::npos,"the fountain plaque names Henry Bacon");
 }
 // --- Hurricane Betty's: the sole non-ramen storefront (Historical M5) ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f; // stand at Betty's
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.bettysExterior.interactionsThisVisit==1,"examining Hurricane Betty's registers an interaction");
  require(s.ambientText.find("SAVING THE WORLD ONE BOWL AT A TIME")!=std::string::npos,"the first Betty's line carries the exact slogan");
  require(s.ambientText.find("Square to step inside")==std::string::npos,"the exterior never promises entry");
  // A second examine (after the first interaction finishes and the button
  // is released) continues the sequence to the address.
  for(int i=0;i<250;i++) s.step(idle(),15); // let the first interaction finish
  auto talk2=idle(); talk2[0].interact=true; s.step(talk2,15);
  require(s.bettysExterior.interactionsThisVisit==2,"a second examine continues the sequence");
  require(s.ambientText.find("350 Southbridge")!=std::string::npos,"the second Betty's line names the address");
  // Standing at Miss Ramen does not examine Betty's.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto talk3=idle(); talk3[0].interact=true; s.step(talk3,15);
  require(s.bettysExterior.interactionsThisVisit==2,"examining from the diner does not advance the Betty's sequence");
  // Back at Betty's: finish the exterior sequence (three more examines).
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  for(int e=0;e<3;e++) {
   for(int i=0;i<250;i++) s.step(idle(),15);
   auto t=idle(); t[0].interact=true; s.step(t,15);
  }
  require(s.bettysExterior.sequenceComplete,"five examines complete the Betty's exterior sequence");
  // The next Square press steps inside: beat 0, the counter.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto enter=idle(); enter[0].interact=true; s.step(enter,15);
  require(s.bettysInterior.interactionsThisVisit==1,"entering Betty's registers an interior interaction");
  require(s.bettysExterior.interactionsThisVisit==5,"entering does not advance the exterior sequence");
  require(s.ambientText.find("counter")!=std::string::npos,"the first interior beat names the counter");
  // A second interior press (after the first finishes) shows the one bowl.
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto menu=idle(); menu[0].interact=true; s.step(menu,15);
  require(s.bettysInterior.interactionsThisVisit==2,"a second interior press continues the sequence");
  require(s.ambientText.find("not ramen")!=std::string::npos,"the second interior beat names the non-ramen bowl");
 }
 // --- Technocopia: discovery and rewards grant exactly once ---
 {
  Session s; exploreIn(s,AreaId::TechnocopiaResearch);
  auto in=idle(); s.step(in,15);
  require(s.technocopia.discovered,"entering the research floor marks Technocopia discovered");
  // Complete the pH analysis and grant Calibrated Tare.
  s.technocopia.startPh(1);
  s.technocopia.completePh(s.technocopia.ph.correctIndex);
  s.step(in,15);
  require(s.loadouts[0].ownedIngredients&(1u<<20u),"Calibrated Tare is granted to the loadout");
  require(!s.technocopia.calibratedTareDue(),"Calibrated Tare is not due twice");
  // Complete the Overfitted Broth (scientific ending) and grant XP.
  const int before=s.levels[0].xp;
  s.technocopia.overfittedStage=3;
  s.step(in,15);
  require(s.levels[0].xp==before+50,"the Overfitted Broth grants 50 XP");
  require(!s.technocopia.overfittedXpDue(),"the XP reward is not due twice");
 }
 // --- Scooters: mount in exploration, ride, and the speed is 2x ---
 {
  Session s; exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15); // clear the post-enter hold
  auto mount=idle(); mount[0].dodge=true; s.step(mount,15);
  require(s.world.scooters[0].riding,"the scooter mounts in exploration");
  auto ride=idle(); ride[0].x=1;
  const float x0=s.world.walkers[0].x;
  for(int i=0;i<60;i++) s.step(ride,15);
  require(s.world.walkers[0].x-x0>4.0f,"riding covers about twice the walking distance");
 }
 // --- Restore: all new records roundtrip and reject corruption ---
 {
  Session s; exploreIn(s,AreaId::KelleySquare);
  s.clock.minuteOfDay=780; s.stuggle.present=true;
  s.beginClockRestore(); require(s.clock.day==1 && s.clock.minuteOfDay==480,"beginClockRestore resets the clock");
  WorldClock c; c.day=5; c.minuteOfDay=900;
  const auto cs=saveWorldClock(c);
  require(s.restoreClock(cs) && s.clock.day==5 && s.clock.minuteOfDay==900,"RTCLOCK restores");
  require(!s.restoreClock("RTCLOCK 2 0\n0"),"a wrong-version clock record is rejected");
  s.beginStuggleRestore(); require(!s.stuggle.present,"beginStuggleRestore resets the brother");
  const auto ss=saveStuggle(s.stuggle);
  require(s.restoreStuggle(ss),"RTSTUGGLE restores");
  s.beginTurtleRestore(); require(s.turtle.totalInteractions==0,"beginTurtleRestore resets Turtle Boy");
  const auto ts=saveTurtleBoy(s.turtle);
  require(s.restoreTurtle(ts),"RTTURTLE restores");
  s.beginMissRamenRestore(); require(s.missRamen.totalInteractions==0,"beginMissRamenRestore resets Miss Ramen");
  const auto ms=saveMissRamenExterior(s.missRamen);
  require(s.restoreMissRamen(ms),"RTMISSRAMEN restores");
  require(!s.restoreMissRamen("RTMISSRAMEN 2 0\n0"),"a wrong-version Miss Ramen record is rejected");
  s.beginMissInteriorRestore(); require(s.missInterior.totalInteractions==0,"beginMissInteriorRestore resets the Miss Ramen interior");
  const auto mi=saveMissRamenInterior(s.missInterior);
  require(s.restoreMissInterior(mi),"RTMISSIN restores");
  require(!s.restoreMissInterior("RTMISSIN 2 0\n0"),"a wrong-version Miss Ramen interior record is rejected");
  s.beginTotalityWallRestore(); require(s.totalityWall.totalInteractions==0,"beginTotalityWallRestore resets the Totality wall");
  const auto tw=saveTotalityWall(s.totalityWall);
  require(s.restoreTotalityWall(tw),"RTTOTALITY restores");
  require(!s.restoreTotalityWall("RTTOTALITY 2 0\n0"),"a wrong-version Totality wall record is rejected");
  s.beginWorcesterCommonRestore(); require(s.worcesterCommon.totalInteractions==0,"beginWorcesterCommonRestore resets the Common");
  const auto wc=saveWorcesterCommon(s.worcesterCommon);
  require(s.restoreWorcesterCommon(wc),"RTCOMMON restores");
  require(!s.restoreWorcesterCommon("RTCOMMON 2 0\n0"),"a wrong-version Common record is rejected");
  s.beginUnionStationRestore(); require(s.unionStation.totalInteractions==0,"beginUnionStationRestore resets the station");
  const auto us=saveUnionStation(s.unionStation);
  require(s.restoreUnionStation(us),"RTUNION restores");
  require(!s.restoreUnionStation("RTUNION 2 0\n0"),"a wrong-version station record is rejected");
  s.beginMechanicsHallRestore(); require(s.mechanicsHall.totalInteractions==0,"beginMechanicsHallRestore resets the hall");
  const auto mh=saveMechanicsHall(s.mechanicsHall);
  require(s.restoreMechanicsHall(mh),"RTMECH restores");
  require(!s.restoreMechanicsHall("RTMECH 2 0\n0"),"a wrong-version hall record is rejected");
  s.beginBlackstoneCanalRestore(); require(s.blackstoneCanal.totalInteractions==0,"beginBlackstoneCanalRestore resets the canal");
  const auto bc=saveBlackstoneCanal(s.blackstoneCanal);
  require(s.restoreBlackstoneCanal(bc),"RTBLACKSTONE restores");
  require(!s.restoreBlackstoneCanal("RTBLACKSTONE 2 0\n0"),"a wrong-version canal record is rejected");
  s.beginBancroftTowerRestore(); require(s.bancroftTower.totalInteractions==0,"beginBancroftTowerRestore resets the tower");
  const auto bt=saveBancroftTower(s.bancroftTower);
  require(s.restoreBancroftTower(bt),"RTBANCROFT restores");
  require(!s.restoreBancroftTower("RTBANCROFT 2 0\n0"),"a wrong-version tower record is rejected");
  s.beginGreenHillParkRestore(); require(s.greenHillPark.totalInteractions==0,"beginGreenHillParkRestore resets the park");
  const auto gh=saveGreenHillPark(s.greenHillPark);
  require(s.restoreGreenHillPark(gh),"RTGREENHILL restores");
  require(!s.restoreGreenHillPark("RTGREENHILL 2 0\n0"),"a wrong-version park record is rejected");
  s.beginAntiquarianSocietyRestore(); require(s.antiquarianSociety.totalInteractions==0,"beginAntiquarianSocietyRestore resets the hall");
  const auto ah=saveAntiquarianSociety(s.antiquarianSociety);
  require(s.restoreAntiquarianSociety(ah),"RTANTIQUARIAN restores");
  require(!s.restoreAntiquarianSociety("RTANTIQUARIAN 2 0\n0"),"a wrong-version hall record is rejected");
  s.beginHistoricalEasterEggsRestore(); require(s.easterEggs.foundCount()==0,"beginHistoricalEasterEggsRestore resets the field guide");
  const auto eg=saveHistoricalEasterEggs(s.easterEggs);
  require(s.restoreHistoricalEasterEggs(eg),"RTHISTEGG restores");
  require(!s.restoreHistoricalEasterEggs("RTHISTEGG 2 0\n0"),"a wrong-version Easter eggs record is rejected");
  s.beginBettysExteriorRestore(); require(s.bettysExterior.totalInteractions==0,"beginBettysExteriorRestore resets Hurricane Betty's");
  const auto be=saveHurricaneBettysExterior(s.bettysExterior);
  require(s.restoreBettysExterior(be),"RTBETTYS restores");
  require(!s.restoreBettysExterior("RTBETTYS 2 0\n0"),"a wrong-version Betty's exterior record is rejected");
  s.beginBettysInteriorRestore(); require(s.bettysInterior.totalInteractions==0,"beginBettysInteriorRestore resets the Betty's interior");
  const auto bi=saveHurricaneBettysInterior(s.bettysInterior);
  require(s.restoreBettysInterior(bi),"RTBETTIN restores");
  require(!s.restoreBettysInterior("RTBETTIN 2 0\n0"),"a wrong-version Betty's interior record is rejected");
  s.beginNpcRestore(); require(s.npcs.npcs[0].rel.familiarity==0,"beginNpcRestore resets the roster");
  const auto ns=saveNpcRoster(s.npcs);
  require(s.restoreNpcs(ns),"RTNPC restores");
  s.beginTechnocopiaRestore(); require(!s.technocopia.discovered,"beginTechnocopiaRestore resets Technocopia");
  const auto tech=saveTechnocopia(s.technocopia);
  require(s.restoreTechnocopia(tech),"RTTECHNO restores");
  s.beginBossRestore(); require(sealCount(s.bossProgress)==0,"beginBossRestore resets boss progress");
  const auto bs=saveBossProgress(s.bossProgress);
  require(s.restoreBossProgress(bs),"RTBOSS restores");
  s.beginDomainRestore(); require(!s.domain.domainUnlocked,"beginDomainRestore resets the domain");
  const auto ds=saveDomainState(s.domain);
  require(s.restoreDomain(ds),"RTDOMAIN restores");
  require(!s.domain.domainUnlocked,"the Domain stays locked after restore (no override)");
 }
 { // Weather stays outdoors: interiors never see rain (Pixel feedback, 2026-11-08).
  Session s; exploreIn(s,AreaId::Market);
  require(!s.outdoors(),"the Market hall is an interior, not an exposed street");
  exploreIn(s,AreaId::TechnocopiaLobby);
  require(!s.outdoors(),"no outdoors in the Technocopia lobby");
  require(s.localWeather().particleCount()==0,"no rain inside the Technocopia lobby");
  exploreIn(s,AreaId::TechnocopiaResearch);
  require(!s.outdoors(),"no outdoors on the Technocopia research floor");
  require(s.localWeather().particleCount()==0,"no rain on the research floor");
  Session m; exploreIn(m,AreaId::SouthbridgeStreet);
  require(m.outdoors(),"outdoors on Southbridge Street");
  m.missInterior.active=true;
  require(!m.outdoors(),"no outdoors inside Miss Ramen");
  require(m.localWeather().particleCount()==0,"no rain inside Miss Ramen");
  m.missInterior.active=false; m.bettysInterior.active=true;
  require(!m.outdoors(),"no outdoors inside Hurricane Betty's");
  require(m.localWeather().particleCount()==0,"no rain inside Hurricane Betty's");
  m.bettysInterior.active=false;
  require(m.outdoors(),"outdoors again after leaving the interior");
 }
 std::cout<<"session_integration checks="<<checks<<" PASS\n"; return 0;
}

// Session integration (Living Worcester + Comedy): the world clock advances
// in step(), NPC schedules follow clock and area, the Stuggle Brother steps
// and VIBE CHECKs in Kelley Square, Turtle Boy examines in Worcester Common,
// Technocopia rewards grant exactly once, and all new records restore
// transactionally.
#include <algorithm>
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/checkpoint.h"
#include <memory>
// C9-2 (G-011): Session is 16680 bytes, and this file declares 76 of
// them in one main(). That overflows MSVC's default 1 MB stack
// (0xC00000FD); the same binary with an 8 MB stack passes. Heap-
// allocate every test Session behind a reference: use sites read
// unchanged, destruction still runs at scope end, and no test
// semantics change. The in-game Session is a global, so this was
// never a gameplay crash.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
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
// Mark a boss validly defeated (a defeat implies encounter + phase 1).
static void defeat(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.bestPhase=1; r.defeated=true;
}
// Playtest fix 2026-12-12: step inside Miss Ramen, walk to June's
// counter, open the menu there. Assumes the exterior sequence is done
// and slot 0 stands at the diner trigger.
static void enterMissMenu(Session& s,unsigned presence=15) {
 s.world.walkers[0]={kMissRamenX,kMissRamenZ}; // party regroups at the door
 s.step(idle(),presence);
 auto open=idle(); open[0].interact=true; s.step(open,presence); s.step(idle(),presence);
 require(s.shopVisit.active && s.shopVisit.isMiss(),"Confirm steps inside Miss Ramen");
 for(int t=0;t<400 && !s.shopVisit.nearCounter(0);t++) {
  auto in=idle(); in[0].z=-1.f; in[0].x=std::clamp(-s.shopVisit.x[0],-1.f,1.f); s.step(in,presence);
 }
 require(s.shopVisit.nearCounter(0),"walk to June's counter inside");
 auto menu=idle(); menu[0].interact=true; s.step(menu,presence); s.step(idle(),presence);
 require(s.shopVisit.menuOpen,"counter menu opens inside Miss Ramen");
}
static void leaveMissShop(Session& s,unsigned presence=15) {
 if(s.shopVisit.menuOpen) { auto dg=idle(); dg[0].dodge=true; s.step(dg,presence); s.step(idle(),presence); }
 for(int t=0;t<400 && s.shopVisit.active;t++) { auto in=idle(); in[0].z=1.f; s.step(in,presence); }
 require(!s.shopVisit.active,"walk out the south door");
 s.step(idle(),presence); s.step(idle(),presence);
}
int main() {
 // --- The world clock advances with gameplay ---
 {
  HEAP_SESSION(s); const int d0=s.clock.day,m0=s.clock.minuteOfDay;
  auto in=idle();
  for(int i=0;i<60;i++) s.step(in,15);
  require(s.clock.minuteOfDay==m0+1 && s.clock.day==d0,"the clock advances one in-game minute per 60 ticks");
  require(s.clock.hour()==8,"the clock starts at 08:00");
 }
 // --- NPC schedules follow the clock and the area ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  auto in=idle();
  s.step(in,15); // 08:00, Market
  require(s.npcs.present(NpcId::KindEmployee),"Mara is present at 08:00 at the Market");
  require(!s.npcs.present(NpcId::UnfriendlyChef),"Chef Okafor starts at 10:00");
  // Advance the clock to 10:00 (2 hours = 120 minutes = 7200 ticks).
  for(int i=0;i<7200;i++) s.step(in,15);
  require(s.clock.hour()==10,"the clock reaches 10:00");
  require(s.npcs.present(NpcId::UnfriendlyChef),"Chef Okafor is present at 10:00");
  // Talking to Mara raises familiarity and shows her line.
  // A10: stand in the ring outside the cook chat disc (the chat wins
  // inside its disc, 0.4 from Mara's spot).
  s.world.walkers[0].x=0; s.world.walkers[0].z=-0.5f; // stand by Mara
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.npcs.npcs[0].rel.familiarity==1,"talking to Mara raises familiarity");
  require(s.ambientText.find("usual")!=std::string::npos,"Mara's line is shown");
 }
 // --- The Stuggle Brother steps and VIBE CHECKs in Kelley Square ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare);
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
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=0; s.world.walkers[0].z=0; // stand at the statue
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.turtle.interactionsThisVisit==1,"examining Turtle Boy registers an interaction");
  require(s.ambientText.find("nice turtle")!=std::string::npos,"the first Turtle Boy line is shown");
  // A second examine (after the first interaction finishes and the button
  // is released) continues the sequence.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15); // let the first interaction finish
  auto talk2=idle(); talk2[0].interact=true; s.step(talk2,15);
  require(s.turtle.interactionsThisVisit==2,"a second examine continues the sequence");
  require(s.ambientText.find("Still a pretty nice turtle")!=std::string::npos,"the second Turtle Boy line is shown");
 }
 // --- Miss Ramen direct entry on Southbridge Street (PR4) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the diner
  auto talk=idle(); talk[0].interact=true; s.step(talk,15); s.step(idle(),15);
  require(s.shopVisit.active && s.shopVisit.isMiss(),"Confirm at the diner steps inside directly (PR4, no examine gate)");
  require(s.missRamen.sequenceComplete && s.missInterior.interactionsThisVisit==0,"entry marks the door open and takes no tour beat");
  require(s.ambientText.find("June is behind the counter")!=std::string::npos,"entry names June behind the counter");
  // Walk to the counter, open the menu, first item cooks.
  for(int t=0;t<400 && !s.shopVisit.nearCounter(0);t++) {
   auto in2=idle(); in2[0].z=-1.f; in2[0].x=std::clamp(-s.shopVisit.x[0],-1.f,1.f); s.step(in2,15);
  }
  auto menu=idle(); menu[0].interact=true; s.step(menu,15); s.step(idle(),15);
  require(s.shopVisit.menuOpen,"counter menu opens inside");
  auto beat=idle(); beat[0].interact=true; s.step(beat,15); s.step(idle(),15);
  require(s.cooking.open && s.cooking.missRamenEntry,"the first menu item opens June's stove for the #812 (play-test 2026-12-13)");
 }
 // --- Technocopia entry, elevator, and exit (Day 3 G4) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=-9.28f; // in front of the glass doorway
  auto enter=idle(); enter[0].interact=true; s.step(enter,15);
  require(s.world.area==AreaId::TechnocopiaLobby,"pressing Confirm at the doorway enters the lobby");
  require(s.world.walkers[0].x==-5.f,"entry spawns the party on the lobby's west side");
  require(s.ambientText.find("lobby")!=std::string::npos,"entry names the lobby");
  require(validWorld(s.world),"the world stays valid after entry");
  // The entry spawns the party inside the exit trigger; the entering
  // press cannot fire the exit (requireRelease), so a second deliberate
  // press is the way back out.
  s.step(idle(),15);
  auto back=idle(); back[0].interact=true; s.step(back,15);
  require(s.world.area==AreaId::PortlandStreet,"a second press at the spawn exits to Portland Street");
  require(s.world.walkers[0].z<-8.f && !s.world.nearRailPlatform(0),"the exit spawns the party at the Technocopia door stoop, clear of the Rail Conductor trigger (playtest 2026-12-08)");
  // Fire alone does not enter: the doorway is an interact (Confirm) spot.
  // The whole present party parks at the doorway: the tether would reel
  // in a lone walker parked this far from the east-side exit spawn.
  for(int i=0;i<4;i++) s.world.walkers[static_cast<std::size_t>(i)]={2.f,-9.28f};
  s.step(idle(),15);
  auto fire=idle(); fire[0].fire=true; s.step(fire,15);
  require(s.world.area==AreaId::PortlandStreet,"fire at the doorway does not enter");
  // An open modal consumes the press: the builder open means step()
  // never reaches the exploring branch, so no entry.
  s.builder.open=true; s.builder.section[0]=2; s.builder.cursor[0]=1;
  auto blocked=idle(); blocked[0].interact=true; s.step(blocked,15);
  require(s.world.area==AreaId::PortlandStreet,"an open modal blocks entry");
  s.builder.open=false;
  s.step(idle(),15);
  // Re-enter, then ride the elevator up and down, one press per floor.
  auto enter2=idle(); enter2[0].interact=true; s.step(enter2,15);
  require(s.world.area==AreaId::TechnocopiaLobby,"re-entry works");
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=0.f; // the elevator, right side
  s.step(idle(),15);
  auto up=idle(); up[0].interact=true; s.step(up,15);
  require(s.world.area==AreaId::TechnocopiaResearch,"the elevator rises to floor 6");
  require(s.world.walkers[0].x>0.f,"the elevator spawns the party on the east side");
  s.step(idle(),15);
  require(s.technocopia.discovered,"reaching floor 6 discovers Technocopia");
  // Save and reload on floor 6, then ride down and exit: no trap.
  // A restore calls requireRelease, so one idle step clears the hold
  // before the next press, exactly as after entering an area.
  const auto saved6=saveWorld(s.world);
  require(s.restoreWorldState(saved6) && s.world.area==AreaId::TechnocopiaResearch,"a save on floor 6 restores");
  s.step(idle(),15);
  auto down=idle(); down[0].interact=true; s.step(down,15);
  require(s.world.area==AreaId::TechnocopiaLobby,"the elevator returns to the lobby");
  const auto savedLobby=saveWorld(s.world);
  require(s.restoreWorldState(savedLobby) && s.world.area==AreaId::TechnocopiaLobby,"a save in the lobby restores");
  s.step(idle(),15);
  // A disconnected player does not block the elevator: player 0 rides,
  // the whole party moves.
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=0.f;
  s.step(idle(),15);
  auto up2=idle(); up2[1].connected=false; up2[0].interact=true; s.step(up2,15);
  require(s.world.area==AreaId::TechnocopiaResearch,"a disconnect mid-elevator does not strand the party");
  require(s.world.walkers[1].x==5.f,"the disconnected player's walker still rides the elevator");
  // Repeated rides toggle floors cleanly, with the world valid throughout.
  for(int cycle=0;cycle<3;cycle++) {
   s.world.walkers[0].x=5.f; s.world.walkers[0].z=0.f;
   s.step(idle(),15);
   auto ride=idle(); ride[0].interact=true; s.step(ride,15);
   require(s.world.area==(cycle%2==0?AreaId::TechnocopiaLobby:AreaId::TechnocopiaResearch),"the elevator toggles floors on repeated rides");
   require(validWorld(s.world),"the world stays valid across repeated elevator rides");
  }
 }
 // --- Technocopia routing precedence (Day 3 G4) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  // The Salisbury Mansion marker reads from its own spot: standing at
  // (2,-2) is outside the entry disc (2.50 away), so the plaque wins.
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=-2.f;
  auto read=idle(); read[0].interact=true; s.step(read,15);
  require(s.world.area==AreaId::PortlandStreet,"reading the Salisbury marker does not enter Technocopia");
  require(s.ambientText.find("Salisbury")!=std::string::npos,"the marker press reads the mansion plaque");
  // The Technocopia entrance moved to (2,-6.8), so its disc no longer
  // overlaps Union Station (5,-2): the old lens point (3.5,-3.25) is
  // 3.85 from the entrance, outside its radius-2 disc, and only in
  // Union Station's disc (1.95). Each disc routes on its own now.
  s.world.walkers[0].x=3.5f; s.world.walkers[0].z=-3.25f;
  require(!s.world.nearTechnocopiaEntrance(0) && s.world.nearUnionStation(0),"the old lens point is Union-only, outside the entrance disc");
  // The entrance itself is reachable from the walk edge: standing at
  // (2,-6.1) is 0.70 from the stoop, inside its radius-2 disc.
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=-9.28f;
  auto enter=idle(); enter[0].interact=true; s.step(enter,15);
  require(s.world.area==AreaId::TechnocopiaLobby,"the entrance routes from the walk edge");
  // Union Station stays examinable from its own spot. The whole present
  // party parks at the spot: the tether (gameplay/tether.h) would reel
  // in a lone walker parked 7.7 units from the group during the idle
  // wait, so a solo placement cannot hold the spot across 250 ticks.
  s.world.area=AreaId::PortlandStreet;
  for(int i=0;i<4;i++) s.world.walkers[static_cast<std::size_t>(i)]={5.f,-2.f+.4f*static_cast<float>(i)};
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto exam=idle(); exam[0].interact=true; s.step(exam,15);
  require(s.world.area==AreaId::PortlandStreet && s.unionStation.interactionsThisVisit==1,"Union Station still examines from its own spot");
 }
 // --- Miss Ramen ordering (Day 2 task 8): a real 3-bowl menu ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the diner
  // Finish the exterior sequence (5 examines) and the interior tour (5 beats).
  for(int e=0;e<5;e++) {
   for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
   for(int i=0;i<250;i++) s.step(idle(),15);
   auto t=idle(); t[0].interact=true; s.step(t,15);
  }
  require(s.missRamen.sequenceComplete,"five examines complete the exterior sequence");
  // Step inside, walk to the counter, take the tour from the menu.
  enterMissMenu(s,15);
  { auto t=idle(); t[0].interact=true; s.step(t,15); s.step(idle(),15); }
  require(s.cooking.open,"the cooking item opens June's stove");
  for(int guard=0;guard<4000 && s.cooking.open && s.cooking.stage!=CookingStage::Done;guard++) {
   auto h=idle();
   if(s.cooking.stage==CookingStage::Heat) { if(s.cooking.temperature<88) for(int p=0;p<4;p++) h[p].interact=true; s.step(h,15); }
   else { h[0].interact=true; s.step(h,15); s.step(idle(),15); }
  }
  if(s.cooking.open) { auto t=idle(); t[0].interact=true; s.step(t,15); s.step(idle(),15); }
  require(s.missInterior.sequenceComplete,"cooking the #812 completes the errand");
  { auto t=idle(); t[0].interact=true; s.step(t,15); s.step(idle(),15); }
  require(s.shopVisit.menuOpen,"the counter menu reopens for ordering after the bowl");
  require(s.ambientText.find("MISS RAMEN")!=std::string::npos && s.ambientText.find("#812")!=std::string::npos,"the ordering menu names the diner and the house bowl");
  // Order the #812: confirm on cursor 0.
  const int tickets0=s.meal.diners[0].tickets;
  auto buy=idle(); buy[0].fire=true; s.step(buy,15);
  auto rel=idle(); s.step(rel,15);
  require(s.meal.diners[0].tickets==tickets0-4 && s.meal.diners[0].missTray[0]==0 && s.meal.diners[0].fullness>0,"ordering the #812 costs 4 tickets and eats it at once (46c833ce)");
  // 46c833ce: eating is part of the order, so there is no separate eat step.
  // Dodge backs away from the counter; walking out leaves the shop.
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,15); s.step(idle(),15);
  require(s.shopVisit.active && !s.shopVisit.menuOpen,"dodge closes the menu, still inside");
  leaveMissShop(s,15);
  // Return: step inside and order directly (no tour replay).
  enterMissMenu(s,15);
  require(s.shopVisit.menuOpen && s.ambientText.find("Cook the #812 with June")==std::string::npos,"returning orders at the counter without replaying the errand");
 }
 // --- Totality wall: the Southbridge art environment (Art M3) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=-2.f; // stand at the wall
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.totalityWall.interactionsThisVisit==1,"examining the Totality wall registers a wall interaction");
  require(s.missRamen.interactionsThisVisit==0 && s.missInterior.interactionsThisVisit==0,"the wall does not advance the diner sequences");
  require(s.ambientText.find("faces")!=std::string::npos,"the first wall beat names the geometric faces");
  // A second press (after the first finishes) shows the surreal detail.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto detail=idle(); detail[0].interact=true; s.step(detail,15);
  require(s.totalityWall.interactionsThisVisit==2,"a second wall press continues the sequence");
  require(s.ambientText.find("surreal")!=std::string::npos,"the second wall beat names the surreal detail");
  // Standing at Miss Ramen does not examine the wall.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto diner=idle(); diner[0].interact=true; s.step(diner,15);
  require(s.totalityWall.interactionsThisVisit==2,"examining from the diner does not advance the wall sequence");
  require(s.shopVisit.active && s.shopVisit.isMiss(),"the diner press steps inside (PR4)");
 }
 // --- Worcester Common: the city's oldest public green (Historical M9) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the City Hall steps
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.worcesterCommon.interactionsThisVisit==1,"examining the Common registers a Common interaction");
  require(s.turtle.totalInteractions==0,"the Common examine does not advance Turtle Boy");
  require(s.easterEggs.foundCount()==0,"the Common examine does not read a plaque");
  require(s.ambientText.find("1669")!=std::string::npos,"the first Common beat names 1669");
  // A second press (after the first finishes) names the brass-star reading.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  require(s.worcesterCommon.interactionsThisVisit==1,"reading the first beat's pages is not a second examine");
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto star=idle(); star[0].interact=true; s.step(star,15);
  require(s.worcesterCommon.interactionsThisVisit==2,"a second Common press continues the sequence");
  require(s.ambientText.find("July 14, 1776")!=std::string::npos && s.ambientText.find("Isaiah Thomas")!=std::string::npos,"the second Common beat names the brass-star reading");
  // Standing at the truffle house challenges the Tyrant, not the Common.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f;
  auto truffle=idle(); truffle[0].interact=true; s.step(truffle,15);
  require(s.worcesterCommon.interactionsThisVisit==2,"a press at the truffle house does not examine the Common");
  require(!s.regional.has_value() && s.shopVisit.active,"the first truffle press steps inside (playtest 2026-12-12)");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,15);}
  s.step(idle(),15); s.step(truffle,15); s.step(idle(),15); s.step(truffle,15);
  require(s.regional.has_value(),"ordering at the counter starts the Tyrant fight");
  // A press at the west gate travels west instead of examining the Common:
  // the gate (-6.5,0) sits 2.5 from the steps, inside the trigger's reach.
  // The Truffle Tyrant guards this gate, so it must fall first.
  HEAP_SESSION(g); exploreIn(g,AreaId::WorcesterCommon);
  defeat(g,BossId::TruffleTyrant);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=-6.f; g.world.walkers[0].z=-0.5f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  // RT-13 grid: the Common has no west gate (Norwich Street is south, by
  // Foster Street), so the press there never travels.
  require(g.world.area==AreaId::WorcesterCommon,"RT-13 grid: a press at the old Common west gate spot does not travel");
 }
 // --- Union Station: the 1911 railroad station (Historical M10) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f; // stand at the station
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.unionStation.interactionsThisVisit==1,"examining the station registers a Union Station interaction");
  require(!s.regional.has_value(),"the station examine does not start the Census Hen fight");
  require(s.easterEggs.foundCount()==0,"the station examine does not read a plaque");
  require(s.ambientText.find("June 4, 1911")!=std::string::npos,"the first station beat names the June 4, 1911 opening");
  // A second press (after the first finishes) names Watson & Huckel.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto watson=idle(); watson[0].interact=true; s.step(watson,15);
  require(s.unionStation.interactionsThisVisit==2,"a second station press continues the sequence");
  require(s.ambientText.find("Watson")!=std::string::npos && s.ambientText.find("French Renaissance")!=std::string::npos,"the second station beat names Watson & Huckel and the French Renaissance style");
  // Standing at the ledger office challenges the Census Hen, not the station.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f;
  auto ledger=idle(); ledger[0].interact=true; s.step(ledger,15);
  require(s.unionStation.interactionsThisVisit==2,"a press at the ledger office does not examine the station");
  require(!s.regional.has_value() && s.shopVisit.active,"the first ledger press steps inside");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,15);}
  s.step(idle(),15); s.step(ledger,15); s.step(idle(),15); s.step(ledger,15);
  require(s.regional.has_value(),"ordering at the counter starts the Census Hen fight");
  // A press at the east gate travels east instead of examining the station:
  // the gate (6.5,0) sits 2.5 from the station, inside the trigger's reach.
  // The Rail Conductor guards this gate, so it must fall first.
  HEAP_SESSION(g); exploreIn(g,AreaId::PortlandStreet);
  defeat(g,BossId::RailConductor);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=6.f; g.world.walkers[0].z=-0.5f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::Market,"a press at the station east gate travels to Market");
  require(g.unionStation.interactionsThisVisit==0,"the gate press did not examine the station");
 }
 // --- Mechanics Hall: the 1857 concert hall (Historical M11) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=-2.f; // stand at the hall
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.mechanicsHall.interactionsThisVisit==1,"examining the hall registers a Mechanics Hall interaction");
  require(s.easterEggs.foundCount()==0,"the hall examine does not read a plaque");
  require(s.ambientText.find("March 19, 1857")!=std::string::npos,"the first hall beat names the March 19, 1857 dedication");
  // A second press (after the first finishes) names Elbridge Boyden.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto boyden=idle(); boyden[0].interact=true; s.step(boyden,15);
  require(s.mechanicsHall.interactionsThisVisit==2,"a second hall press continues the sequence");
  require(s.ambientText.find("Boyden")!=std::string::npos && s.ambientText.find("Renaissance")!=std::string::npos,"the second hall beat names Boyden and the Renaissance style");
  // Standing at the Convention marker reads the plaque, not the hall.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-2.f; s.world.walkers[0].z=-2.f;
  auto marker=idle(); marker[0].interact=true; s.step(marker,15);
  require(s.mechanicsHall.interactionsThisVisit==2,"a press at the convention marker does not examine the hall");
  require(s.easterEggs.foundCount()==1,"the marker press reads the 1850 convention plaque");
  // A press between Turtle Boy and the hall examines Turtle Boy first:
  // the statue (0,0) sits 2.83 from the hall and routes first.
  HEAP_SESSION(t); exploreIn(t,AreaId::WorcesterCommon);
  auto ti=idle(); t.step(ti,15); // clear the post-enter input hold
  t.world.walkers[0].x=1.f; t.world.walkers[0].z=-1.f;
  auto statue=idle(); statue[0].interact=true; t.step(statue,15);
  require(t.mechanicsHall.interactionsThisVisit==0,"a press at Turtle Boy does not examine the hall");
  require(t.turtle.interactionsThisVisit==1,"the statue press examines Turtle Boy");
 }
 // --- Blackstone Canal: the buried canal (Historical M12) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f; // stand at the trace
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.blackstoneCanal.interactionsThisVisit==1,"examining the canal registers a Blackstone Canal interaction");
  require(s.easterEggs.foundCount()==0,"the canal examine does not read a plaque");
  require(s.ambientText.find("October 7, 1828")!=std::string::npos,"the first canal beat names the October 7, 1828 opening");
  // A second press (after the first finishes) names Benjamin Wright.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto wright=idle(); wright[0].interact=true; s.step(wright,15);
  require(s.blackstoneCanal.interactionsThisVisit==2,"a second canal press continues the sequence");
  require(s.ambientText.find("Benjamin Wright")!=std::string::npos && s.ambientText.find("451")!=std::string::npos,"the second canal beat names Benjamin Wright and the 451-foot rise");
  // Standing at the broth lab challenges the Tonkotsu Titan, not the canal.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto lab=idle(); lab[0].interact=true; s.step(lab,15);
  require(s.blackstoneCanal.interactionsThisVisit==2,"a press at the broth lab does not examine the canal");
  require(!s.regional.has_value() && s.shopVisit.active,"the first broth-lab press steps inside");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,15);}
  s.step(idle(),15); s.step(lab,15); s.step(idle(),15); s.step(lab,15);
  require(s.regional.has_value(),"ordering at the counter starts the Tonkotsu Titan fight");
  // A press at the west gate travels west instead of examining the canal:
  // the gate (-6.5,0) sits 2.5 from the trace, inside the trigger's reach.
  // The Tonkotsu Titan guards this gate, so it must fall first.
  HEAP_SESSION(g); exploreIn(g,AreaId::Canal);
  defeat(g,BossId::TonkotsuTitan);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=-6.f; g.world.walkers[0].z=0.5f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::Market,"a press at the canal west gate travels to Market");
  require(g.blackstoneCanal.interactionsThisVisit==0,"the gate press did not examine the canal");
 }
 // --- Bancroft Tower: the 1900 stone memorial tower (Historical M13) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=-4.f; s.world.walkers[0].z=0.f; // stand at the tower
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.bancroftTower.interactionsThisVisit==1,"examining the tower registers a Bancroft Tower interaction");
  require(s.easterEggs.foundCount()==0,"the tower examine does not read a plaque");
  require(s.ambientText.find("1900")!=std::string::npos && s.ambientText.find("George Bancroft")!=std::string::npos,"the first tower beat names the 1900 plaque for George Bancroft");
  // A second press (after the first finishes) names Stephen Salisbury III.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto salisbury=idle(); salisbury[0].interact=true; s.step(salisbury,15);
  require(s.bancroftTower.interactionsThisVisit==2,"a second tower press continues the sequence");
  require(s.ambientText.find("Salisbury")!=std::string::npos && s.ambientText.find("$15,000")!=std::string::npos,"the second tower beat names Salisbury and the $15,000 cost");
  // Standing at the Elm Park marker reads the plaque, not the tower.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-2.f; s.world.walkers[0].z=2.f;
  auto marker=idle(); marker[0].interact=true; s.step(marker,15);
  require(s.bancroftTower.interactionsThisVisit==2,"a press at the Elm Park marker does not examine the tower");
  require(s.easterEggs.foundCount()==1,"the marker press reads the Elm Park plaque");
  // A press at the west gate travels west instead of examining the tower:
  // the gate (-6.5,0) sits 2.5 from the tower, so the zones overlap.
  // The Truffle Tyrant guards this gate, so it must fall first.
  HEAP_SESSION(g); exploreIn(g,AreaId::WorcesterCommon);
  defeat(g,BossId::TruffleTyrant);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=-5.5f; g.world.walkers[0].z=0.f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::WorcesterCommon,"RT-13 grid: a press by the tower at the old west gate spot does not travel");
 }
 // --- Green Hill Park: Worcester's largest park (Historical M14) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=0.f; // stand at the park
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.greenHillPark.interactionsThisVisit==1,"examining the park registers a Green Hill Park interaction");
  require(s.easterEggs.foundCount()==0,"the park examine does not read a plaque");
  require(s.ambientText.find("largest")!=std::string::npos && s.ambientText.find("seven hills")!=std::string::npos,"the first park beat names the largest park on one of the seven hills");
  // A second press (after the first finishes) names 1754 and the 180 acres.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto estate=idle(); estate[0].interact=true; s.step(estate,15);
  require(s.greenHillPark.interactionsThisVisit==2,"a second park press continues the sequence");
  require(s.ambientText.find("1754")!=std::string::npos && s.ambientText.find("180 acres")!=std::string::npos,"the second park beat names 1754 and the 180 acres");
  // Standing at the Smiley plaque reads the plaque, not the park.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=2.f;
  auto marker=idle(); marker[0].interact=true; s.step(marker,15);
  require(s.greenHillPark.interactionsThisVisit==2,"a press at the Smiley plaque does not examine the park");
  require(s.easterEggs.foundCount()==1,"the marker press reads the Smiley plaque");
 }
 // --- American Antiquarian Society: the 1812 learned society (Historical M14) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::NorwichStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=-2.f; // stand at the hall
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.antiquarianSociety.interactionsThisVisit==1,"examining the hall registers an Antiquarian Society interaction");
  require(s.ambientText.find("1812")!=std::string::npos && s.ambientText.find("Isaiah Thomas")!=std::string::npos,"the first hall beat names the 1812 founding by Isaiah Thomas");
  // A second press (after the first finishes) names the 8,000 books and the British fleet.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto gift=idle(); gift[0].interact=true; s.step(gift,15);
  require(s.antiquarianSociety.interactionsThisVisit==2,"a second hall press continues the sequence");
  require(s.ambientText.find("8,000")!=std::string::npos && s.ambientText.find("British fleet")!=std::string::npos,"the second hall beat names the 8,000 books and the British fleet");
  // A press at the east gate travels east instead of examining the hall.
  HEAP_SESSION(g); exploreIn(g,AreaId::NorwichStreet);
  auto gi=idle(); g.step(gi,15); // clear the post-enter input hold
  g.world.walkers[0].x=6.5f; g.world.walkers[0].z=0.f; g.world.gateCooldown=0;
  auto gate=idle(); gate[0].interact=true; g.step(gate,15);
  require(g.world.area==AreaId::SouthbridgeStreet,"a press at the Norwich east gate travels to Southbridge Street (RT-13 grid)");
  require(g.antiquarianSociety.interactionsThisVisit==0,"the gate press did not examine the hall");
 }
 // --- Historical Easter eggs: plaques in the existing districts (Historical M7) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=2.f; // stand at the smiley plaque
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.easterEggs.foundCount()==1,"reading the smiley plaque discovers it");
  require(s.easterEggs.found[0],"the smiley bit is set in the field guide");
  require(s.ambientText.find("Harvey Ball")!=std::string::npos,"the smiley plaque names Harvey Ball");
  // A second press (after the first finishes) rereads the plaque.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto reread=idle(); reread[0].interact=true; s.step(reread,15);
  require(s.easterEggs.foundCount()==1,"a reread does not discover a second plaque");
  require(s.ambientText.find("field guide")!=std::string::npos,"the reread says the plaque is already in the field guide");
  // Standing by Mara does not read a plaque: the smiley is 4 units from her.
  // A10: the ring outside the cook chat disc (the chat wins inside it).
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=-0.5f;
  auto mara=idle(); mara[0].interact=true; s.step(mara,15);
  require(s.easterEggs.foundCount()==1,"talking to Mara does not read a plaque");
  require(s.npcs.npcs[0].rel.familiarity==1,"the Mara press talks to Mara");
  // The valentine plaque, east side of the Market.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=3.f; s.world.walkers[0].z=2.f;
  auto val=idle(); val[0].interact=true; s.step(val,15);
  require(s.easterEggs.foundCount()==2,"reading the valentine plaque discovers a second plaque");
  require(s.ambientText.find("Esther Howland")!=std::string::npos,"the valentine plaque names Esther Howland");
  require(s.ambientText.find("Field guide: 2/16 plaques found. 14 plaques are still out there.")!=std::string::npos,"a second new plaque counts the field guide");
 }
 // A new plaque says where the field guide stands; a reread does not
 // (2026-12-18). Both plaque sets count as one line, as the ledger does.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15);
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=2.f; // the smiley plaque
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.ambientText.find("Field guide: 1/16 plaques found. 15 plaques are still out there.")!=std::string::npos,"the first new plaque counts 1 of 16");
  require(s.ambientText.find("Field guide")>s.ambientText.find("Harvey Ball"),"the count follows the plaque's own text");
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); }
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto reread=idle(); reread[0].interact=true; s.step(reread,15);
  require(s.ambientText.find("Field guide:")==std::string::npos,"a reread adds no count");
  // A wave-3 plaque counts into the same line.
  HEAP_SESSION(c); exploreIn(c,AreaId::Canal);
  auto cin=idle(); c.step(cin,15);
  c.easterEggs.found[0]=true;
  c.world.walkers[0].x=kWave3Plaques[5].x; c.world.walkers[0].z=kWave3Plaques[5].z;
  auto read=idle(); read[0].interact=true; c.step(read,15);
  require((c.wave3Lore.foundMask&(1u<<5u))!=0,"the Coes plaque is read");
  require(c.ambientText.find("Field guide: 2/16 plaques found. 14 plaques are still out there.")!=std::string::npos,"a wave-3 plaque counts with the field-guide eggs");
  // The last plaque says the guide is complete.
  HEAP_SESSION(f); exploreIn(f,AreaId::Canal);
  auto fin=idle(); f.step(fin,15);
  for(auto& e:f.easterEggs.found) e=true;
  f.wave3Lore.foundMask=static_cast<std::uint8_t>(0xFFu&~(1u<<5u));
  f.world.walkers[0].x=kWave3Plaques[5].x; f.world.walkers[0].z=kWave3Plaques[5].z;
  auto last=idle(); last[0].interact=true; f.step(last,15);
  require(f.ambientText.find("Field guide: 16/16 plaques found. Every plaque in Worcester is in the guide.")!=std::string::npos,"the last plaque closes the guide");
 }
 // The fountain plaque: Turtle Boy routes first at the statue, the plaque
 // reads from its own spot.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  auto in=idle(); s.step(in,15);
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=0.f; // at Turtle Boy
  auto tb=idle(); tb[0].interact=true; s.step(tb,15);
  require(s.turtle.interactionsThisVisit==1,"standing at the statue examines Turtle Boy");
  require(s.easterEggs.foundCount()==0,"the statue press does not read a plaque");
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=2.f; s.world.walkers[0].z=1.f; // at the fountain plaque
  auto pl=idle(); pl[0].interact=true; s.step(pl,15);
  require(s.easterEggs.foundCount()==1,"the fountain plaque reads from its own spot");
  require(s.ambientText.find("Henry Bacon")!=std::string::npos,"the fountain plaque names Henry Bacon");
 }
 // --- Hurricane Betty's: the sole non-ramen storefront (Historical M5) ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  s.world.walkers[0].x=4.3f; s.world.walkers[0].z=-1.6f; // stand at Betty's sign feature
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.bettysExterior.interactionsThisVisit==1,"examining Hurricane Betty's registers an interaction");
  require(s.ambientText.find("SAVING THE WORLD ONE BOWL AT A TIME")!=std::string::npos,"the first Betty's line carries the exact slogan");
  require(s.ambientText.find("Square to step inside")==std::string::npos,"the exterior never promises entry");
  // A second examine (after the first interaction finishes and the button
  // is released) continues the sequence to the address.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15); // let the first interaction finish
  s.world.walkers[0].x=5.85f; s.world.walkers[0].z=-1.6f; // address plaque, east post
  auto talk2=idle(); talk2[0].interact=true; s.step(talk2,15);
  require(s.bettysExterior.interactionsThisVisit==2,"a second examine continues the sequence");
  require(s.ambientText.find("350 Southbridge")!=std::string::npos,"the second Betty's line names the address");
  // Standing at Miss Ramen does not examine Betty's.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto talk3=idle(); talk3[0].interact=true; s.step(talk3,15);
  require(s.bettysExterior.interactionsThisVisit==2,"examining from the diner does not advance the Betty's sequence");
  s.leaveShopVisit(15,"You step back outside Miss Ramen onto Southbridge Street."); // PR4 diner press entered
  // Back at Betty's: finish the exterior sequence at the door,
  // chalkboard, and threshold features.
  const float bettySpots[3][2]={{5.f,-1.5f},{3.55f,-1.7f},{5.f,-2.45f}};
  for(int e=0;e<3;e++) {
   for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
   for(int i=0;i<250;i++) s.step(idle(),15);
   s.world.walkers[0].x=bettySpots[e][0]; s.world.walkers[0].z=bettySpots[e][1];
   auto t=idle(); t[0].interact=true; s.step(t,15);
  }
  require(s.bettysExterior.sequenceComplete,"five examines complete the Betty's exterior sequence");
  // The next Square press steps inside: beat 0, the counter.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto enter=idle(); enter[0].interact=true; s.step(enter,15);
  require(s.bettysInterior.interactionsThisVisit==1,"entering Betty's registers an interior interaction");
  require(s.bettysExterior.interactionsThisVisit==5,"entering does not advance the exterior sequence");
  require(s.ambientText.find("counter")!=std::string::npos,"the first interior beat names the counter");
  // A second interior press (after the first finishes) shows the one bowl.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); } // read the rest first
  for(int i=0;i<250;i++) s.step(idle(),15);
  auto menu=idle(); menu[0].interact=true; s.step(menu,15);
  require(s.bettysInterior.interactionsThisVisit==2,"a second interior press continues the sequence");
  require(s.ambientText.find("not ramen")!=std::string::npos,"the second interior beat names the non-ramen bowl");
 }
 // --- Technocopia: discovery and rewards grant exactly once ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::TechnocopiaResearch);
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
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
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
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare);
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
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  require(!s.outdoors(),"the Market hall is an interior, not an exposed street");
  exploreIn(s,AreaId::TechnocopiaLobby);
  require(!s.outdoors(),"no outdoors in the Technocopia lobby");
  require(s.localWeather().particleCount()==0,"no rain inside the Technocopia lobby");
  exploreIn(s,AreaId::TechnocopiaResearch);
  require(!s.outdoors(),"no outdoors on the Technocopia research floor");
  require(s.localWeather().particleCount()==0,"no rain on the research floor");
  HEAP_SESSION(m); exploreIn(m,AreaId::SouthbridgeStreet);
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
 // --- Cross-restaurant flow (Day 2 task 9): Kuru Kuru -> Miss Ramen ---
 // One Session, one shared Diner: order at the Market counter, carry the
 // bowl, travel to Southbridge Street, order at Miss Ramen, eat there.
 // Gate travel is covered by other tests; this block moves areas directly
 // (the exploreIn pattern) and tests the shared meal state.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  require(s.openCounter(),"the counter opens from Market exploration");
  require(s.meal.counterOpen,"the counter is open");
  const int tickets0=s.meal.diners[0].tickets;
  const int full0=s.meal.diners[0].fullness;
  // Order an Ajitama (cursor 0, 1 ticket) and carry it, uneaten.
  for(int i=0;i<25;i++) s.step(idle(),15); // clear the release hold, pass the 20-tick min
  auto buy=idle(); buy[0].fire=true; s.step(buy,15);
  auto rel=idle(); s.step(rel,15);
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].tickets==tickets0-1,"ordering an Ajitama costs 1 ticket and eats it at once (46c833ce)");
  // Dodge leaves the counter; the eaten order stands.
  for(int i=0;i<65;i++) s.step(idle(),15); // past the 60-tick dodge minimum
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,15);
  require(!s.meal.counterOpen,"dodge leaves the counter");
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].tickets==tickets0-1 && s.meal.diners[0].fullness>0,"the eaten Ajitama order stands after the dodge leave (no refund)");
  // Travel to Southbridge Street (gate travel is covered elsewhere).
  s.world.area=AreaId::SouthbridgeStreet; s.world.enter(15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the diner
  s.step(idle(),15); // clear the post-enter input hold
  // The tour is covered in the Miss Ramen block above; pre-complete it here
  // so this block tests ordering, not the tour.
  s.missRamen.sequenceComplete=true; s.missRamen.interactionsThisVisit=5;
  s.missInterior.sequenceComplete=true; s.missInterior.interactionsThisVisit=5;
  enterMissMenu(s,15);
  // Order the #812 (cursor 0, 4 tickets). The shared Diner pays for it.
  auto buy812=idle(); buy812[0].fire=true; s.step(buy812,15);
  auto rel812=idle(); s.step(rel812,15);
  require(s.meal.diners[0].missTray[0]==0 && s.meal.diners[0].tickets==tickets0-1-4,"ordering the #812 costs 4 tickets from the shared purse (eaten at once)");
  require(s.meal.diners[0].trayCount()+s.meal.diners[0].missTrayCount()==0,"nothing is left on a tray: both orders were eaten at once");
  // 46c833ce: the #812 was eaten with the order, so there is no eat step. The Leave entry is missLeaveAction().
  require(s.meal.diners[0].fullness>full0,"the #812 was eaten with the order (fullness rose)");
  for(int n=0;n<3;n++) { auto nv=idle(); nv[0].z=1; s.step(nv,15); auto z=idle(); s.step(z,15); }
  require(s.shopVisit.menuCursor==MissRamenInterior::missLeaveAction(),"three nav presses reach the Leave action");
  auto leave=idle(); leave[0].fire=true; s.step(leave,15);
  auto relL=idle(); s.step(relL,15);
  require(!s.shopVisit.active,"the Leave cursor steps back outside Miss Ramen");
  require(s.meal.diners[0].trayCount()+s.meal.diners[0].missTrayCount()==0 && s.meal.diners[0].tickets==tickets0-1-4,"the spent tickets survive the Miss Ramen leave; nothing was left on a tray");
 }
 // --- Save/reload across both restaurants (Day 2 task 9) ---
 // Visit both, save the meal and the Miss Ramen records, reload into a
 // fresh Session, verify everything persists, and revisit both.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15);
  require(s.openCounter(),"the counter opens for the save/reload flow");
  // Give player 0 a Kuru Kuru bowl and a Miss Ramen bowl, plus tickets
  // and fullness, via the real ordering paths (not direct field writes).
  for(int i=0;i<25;i++) s.step(idle(),15);
  auto buy=idle(); buy[0].fire=true; s.step(buy,15); // Ajitama, cursor 0
  auto rel=idle(); s.step(rel,15);
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].fullness>0,"the save/reload flow orders an Ajitama and eats it (46c833ce)");
  for(int i=0;i<65;i++) s.step(idle(),15);
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,15);
  require(!s.meal.counterOpen,"dodge leaves the counter for the save/reload flow");
  s.world.area=AreaId::SouthbridgeStreet; s.world.enter(15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  s.step(idle(),15);
  s.missRamen.sequenceComplete=true; s.missRamen.interactionsThisVisit=5;
  s.missInterior.sequenceComplete=true; s.missInterior.interactionsThisVisit=5;
  enterMissMenu(s,15);
  auto buy812=idle(); buy812[0].fire=true; s.step(buy812,15);
  auto rel812=idle(); s.step(rel812,15);
  require(s.meal.diners[0].missTray[0]==0 && s.meal.diners[0].fullness>0,"the save/reload flow orders a #812 and eats it (46c833ce)");
  // Leave Miss Ramen by walking out so the shop is closed at save time.
  leaveMissShop(s,15);
  require(!s.shopVisit.active,"walking out closes the Miss Ramen visit before saving");
  // Snapshot the state, then save every record that carries it.
  const int tickets=s.meal.diners[0].tickets, fullness=s.meal.diners[0].fullness;
  const auto mealText=saveMealState(s.meal);
  const auto ramenText=saveMissRamenExterior(s.missRamen);
  const auto interiorText=saveMissRamenInterior(s.missInterior);
  // Reload into a fresh Session.
  HEAP_SESSION(s2); exploreIn(s2,AreaId::Market);
  require(loadMealState(mealText,s2.meal),"RTMEAL reloads into a fresh Session");
  require(s2.restoreMissRamen(ramenText),"RTMISSRAMEN reloads into a fresh Session");
  require(s2.restoreMissInterior(interiorText),"RTMISSIN reloads into a fresh Session");
  require(s2.meal.diners[0].tray[0]==0 && s2.meal.diners[0].missTray[0]==0,"the reloaded trays are empty: both orders were eaten with the order");
  require(s2.meal.diners[0].tickets==tickets && s2.meal.diners[0].fullness==fullness,"the reloaded tickets and fullness match the saved state");
  require(s2.missRamen.sequenceComplete && s2.missInterior.sequenceComplete,"the reloaded Miss Ramen sequences stay complete");
  require(!s2.shopVisit.active,"the reloaded Miss Ramen visit starts outside");
  // Revisit the Kuru Kuru counter: the tray is still there.
  require(s2.openCounter(),"the counter re-opens after reload");
  require(s2.meal.diners[0].tickets==tickets && s2.meal.diners[0].fullness==fullness,"the counter re-opens after reload with the saved tickets and fullness");
  for(int i=0;i<25;i++) s2.step(idle(),15);
  // Revisit Miss Ramen: the menu opens directly (no tour replay) and the
  // #812 is still on the tray.
  for(int i=0;i<65;i++) s2.step(idle(),15);
  auto dodge3=idle(); dodge3[0].dodge=true; s2.step(dodge3,15);
  require(!s2.meal.counterOpen,"dodge leaves the counter after reload");
  s2.world.area=AreaId::SouthbridgeStreet; s2.world.enter(15);
  s2.world.walkers[0].x=-5.f; s2.world.walkers[0].z=-2.f;
  s2.step(idle(),15);
  enterMissMenu(s2,15);
  require(s2.shopVisit.menuOpen && s2.missInterior.interactionsThisVisit==5,"revisiting Miss Ramen after reload orders at the counter without replaying the tour");
  require(s2.meal.diners[0].missTray[0]==0,"no #812 is left on the tray at the Miss Ramen revisit (eaten with the order)");
 }
 // --- Mabel rewards-once across save/reload (Day 2 task 9) ---
 // The first satisfied service pays 25 XP once; serving again, and serving
 // after a save/reload, pays nothing more.
 {
  HEAP_SESSION(s); s.fortune.page=3; s.opening=MarketOpening::afterOrder();
  s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open();
  s.customer.orderState=2; // clarified order: Chintan + Shio
  const int xp0=s.levels[0].xp;
  s.lastCookedBroth=22; s.lastCookedTare=1; s.cooking.evaluation.overall=95; // Chintan + Shio, Solid
  s.serveCustomerBowl(1);
  require(s.customer.orderState==3 && s.levels[0].xp==xp0+kCustomerFirstServiceXp,"the first satisfied service pays 25 XP and marks the order satisfied");
  s.serveCustomerBowl(1); // serve the same matching bowl again
  require(s.levels[0].xp==xp0+kCustomerFirstServiceXp,"a second satisfied service pays no more XP");
  // Save RTCUST, reload, serve again: still no more XP.
  const auto custText=saveCustomer(s.customer);
  HEAP_SESSION(s2);
  require(s2.restoreCustomer(custText),"RTCUST reloads into a fresh Session");
  require(s2.customer.orderState==3,"the satisfied order persists across reload");
  s2.lastCookedBroth=22; s2.lastCookedTare=1; s2.cooking.evaluation.overall=95;
  const int xp2=s2.levels[0].xp;
  s2.serveCustomerBowl(1);
  require(s2.levels[0].xp==xp2,"no XP after reload for an already-satisfied order");
  // A mismatched serve never pays, even on a fresh order.
  HEAP_SESSION(s3); s3.fortune.page=3; s3.opening=MarketOpening::afterOrder();
  s3.progress.result=RunResult::Victory; s3.arena.targetHealth=0; s3.meal.open();
  s3.customer.orderState=2;
  const int xp3=s3.levels[0].xp;
  s3.lastCookedBroth=22; s3.lastCookedTare=0; s3.cooking.evaluation.overall=95; // right broth, wrong tare
  s3.serveCustomerBowl(1);
  require(s3.customer.orderState!=3 && s3.levels[0].xp==xp3,"a mismatched serve pays no XP and does not satisfy the order");
 }
 // --- Dodge leave mid-order at the counter preserves state (Day 2 task 9) ---
 // Order a bowl, dodge out before eating, re-enter: the bowl and the
 // tickets are exactly where they were, and the counter still works.
 {
  HEAP_SESSION(s); s.fortune.page=3; s.opening=MarketOpening::afterOrder();
  s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open();
  const int tickets0=s.meal.diners[0].tickets;
  const int full0=s.meal.diners[0].fullness;
  for(int i=0;i<25;i++) s.step(idle(),15);
  auto buy=idle(); buy[0].fire=true; s.step(buy,15); // Ajitama, cursor 0
  auto rel=idle(); s.step(rel,15);
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].tickets==tickets0-1 && s.meal.diners[0].fullness>full0,"ordered an Ajitama before the dodge leave (eaten at once)");
  for(int i=0;i<65;i++) s.step(idle(),15); // past the 60-tick dodge minimum
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,15);
  require(!s.meal.counterOpen,"dodge leaves the counter mid-order");
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].tickets==tickets0-1,"the ordered and eaten bowl and the spent tickets survive the dodge leave");
  // Re-enter and keep going: order a second Ajitama, then eat one.
  s.meal.open();
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].tickets==tickets0-1,"the spent tickets survive re-entering");
  for(int i=0;i<25;i++) s.step(idle(),15);
  auto buy2=idle(); buy2[0].fire=true; s.step(buy2,15);
  auto rel2=idle(); s.step(rel2,15);
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].tickets==tickets0-2 && s.meal.diners[0].fullness>full0,"a second Ajitama orders and eats cleanly after re-entering (46c833ce)");
 }
 // --- Controller disconnect mid-meal does not strand the session (Day 2 task 9) ---
 // Player 1 disconnects while the counter is open; player 0 keeps ordering
 // and eating, player 1's state is intact, and player 1 can act again on
 // reconnect. The same check runs for the Miss Ramen ordering menu.
 {
  HEAP_SESSION(s); s.fortune.page=3; s.opening=MarketOpening::afterOrder();
  s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open();
  const int tickets1=s.meal.diners[1].tickets;
  // Two players present (presence 3). Player 0 orders an Ajitama.
  auto both=idle(); both[0].connected=true; both[1].connected=true;
  for(int i=0;i<25;i++) s.step(both,3);
  auto buy=idle(); buy[0].connected=true; buy[1].connected=true; buy[0].fire=true; s.step(buy,3);
  auto rel=idle(); rel[0].connected=true; rel[1].connected=true; s.step(rel,3);
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].fullness>0,"player 0 orders an Ajitama with two players present (eaten at once)");
  // Player 1 disconnects mid-meal (presence drops to 1). Player 0 orders again.
  auto solo=idle(); solo[0].connected=true; solo[1].connected=false;
  for(int i=0;i<25;i++) s.step(solo,1);
  auto buy2=idle(); buy2[0].connected=true; buy2[1].connected=false; buy2[0].fire=true; s.step(buy2,1);
  auto rel2=idle(); rel2[0].connected=true; rel2[1].connected=false; s.step(rel2,1);
  require(s.meal.counterOpen,"the counter stays open after a player disconnects");
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].fullness>0,"the remaining player keeps ordering after the disconnect");
  require(s.meal.diners[1].tickets==tickets1 && s.meal.diners[1].trayCount()==0,"the disconnected player's tickets and tray are untouched");
  // Player 1 reconnects and orders: their state is intact and they can act.
  auto back=idle(); back[0].connected=true; back[1].connected=true;
  for(int i=0;i<25;i++) s.step(back,3);
  auto buy3=idle(); buy3[0].connected=true; buy3[1].connected=true; buy3[1].fire=true; s.step(buy3,3);
  auto rel3=idle(); rel3[0].connected=true; rel3[1].connected=true; s.step(rel3,3);
  require(s.meal.diners[1].tray[0]==0 && s.meal.diners[1].tickets==tickets1-1,"the reconnected player orders and eats an Ajitama");
  require(s.meal.diners[0].tray[0]==0,"player 0 is untouched by player 1's reconnect");
  // Miss Ramen: player 0 opens the menu, player 1 disconnects, player 0
  // still leaves cleanly with dodge and the menu does not strand.
  HEAP_SESSION(m); exploreIn(m,AreaId::SouthbridgeStreet);
  m.world.walkers[0].x=-5.f; m.world.walkers[0].z=-2.f;
  m.step(idle(),15);
  m.missRamen.sequenceComplete=true; m.missRamen.interactionsThisVisit=5;
  m.missInterior.sequenceComplete=true; m.missInterior.interactionsThisVisit=5;
  enterMissMenu(m,15);
  auto mSolo=idle(); mSolo[0].connected=true; mSolo[1].connected=false;
  for(int i=0;i<10;i++) m.step(mSolo,1); // one player gone
  auto mDodge=idle(); mDodge[0].connected=true; mDodge[1].connected=false; mDodge[0].dodge=true; m.step(mDodge,1); m.step(mSolo,1);
  require(m.shopVisit.active && !m.shopVisit.menuOpen,"dodge backs from the counter with a player disconnected");
  leaveMissShop(m,1);
  require(m.meal.diners[0].trayCount()+m.meal.diners[0].missTrayCount()==0,"no phantom order appears after the disconnect leave");
 }
 // --- Day 3 G5+G6: the arrival banner fires exactly once per travel,
 // and the gate prompt names the actual destination travelled to. ---
 {
  // Travel Market -> Portland fires the banner once: area name + arrival line.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  for(int t=0;t<25;t++) { auto i0=idle(); s.step(i0,1); } // drain the enter gateCooldown
  s.world.walkers[0].x=-6.5f; s.world.walkers[0].z=0.f; // Market west gate -> Portland
  auto go=idle(); go[0].interact=true; s.step(go,1);
  require(s.world.area==AreaId::PortlandStreet,"the party travels to Portland Street");
  require(s.ambientText.find("Now entering Portland Street.")!=std::string::npos,"the banner names the area just entered");
  require(s.ambientText.find("Next: Fight.")!=std::string::npos,"the banner carries the objective line, not the generic arrival line (wayfinding re-pin: the objective direction now leads on arrival)");
  require(s.ambientText.find("Technocopia entrance (44 Portland Street)")==std::string::npos,"the Technocopia line no longer hides the objective on arrival");
  require(s.ambientTextTicks==360,"first-visit banner dwell inside the E2 6s ceiling (was 600)");
  require(s.ambientText.find("Sign: PORTLAND STREET")!=std::string::npos,"first visit reads the street sign");
  // It fires exactly once: sixty idle ticks later the same banner is still
  // showing with its timer decayed, not re-fired to a fresh 240.
  for(int t=0;t<60;t++) { auto i0=idle(); s.step(i0,1); }
  require(s.ambientTextTicks==300 && s.ambientText.find("Portland Street")!=std::string::npos,"the banner does not re-fire while the party stays");
  // It expires: after the full dwell the guide returns.
  for(int t=0;t<540;t++) { auto i0=idle(); s.step(i0,1); }
  require(s.ambientText.empty() && s.ambientTextTicks==0,"the banner clears after its dwell");
  require(s.explorationGuideText(1).find("Portland Street")!=std::string::npos,"the guide names the area after the banner expires");
  // Rapid crossings: back to the Market, the banner fires again, once.
  // The Rail Conductor guards the Portland east gate, so it must fall
  // first; this block tests the banner, not the guard.
  defeat(s,BossId::RailConductor);
  s.world.walkers[0].x=6.5f; s.world.walkers[0].z=0.f; // Portland east gate -> Market
  auto back=idle(); back[0].interact=true; s.step(back,1);
  require(s.world.area==AreaId::Market,"the party travels back to the Market");
  require(s.ambientText.find("Worcester Public Market")!=std::string::npos && s.ambientText.find("Sign: WORCESTER PUBLIC MARKET - 160 Green Street")!=std::string::npos && s.ambientTextTicks==360,"the first return reads the Market sign once (district depth 4)");
  // The banner does not persist across a save/reload: it is transient
  // feedback, not state. A fresh session loading the record gets the area
  // and the guide, but no banner.
  const auto saved=saveWorld(s.world);
  HEAP_SESSION(r); exploreIn(r,AreaId::Market,1);
  require(r.restoreWorldState(saved) && r.world.area==AreaId::Market,"the Market record restores into a fresh session");
  require(r.ambientText.empty() && r.ambientTextTicks==0,"no banner survives a load");
  require(r.explorationGuideText(1).find("Worcester Public Market")!=std::string::npos,"the guide names the loaded area");
  // A transient line showing on the travel tick owns it: the banner yields
  // instead of overwriting an encounter or dialogue line.
  HEAP_SESSION(t); exploreIn(t,AreaId::Market,1);
  for(int i=0;i<25;i++) { auto i0=idle(); t.step(i0,1); }
  t.world.walkers[0].x=-6.5f; t.world.walkers[0].z=0.f;
  t.ambientText="Somebody else is talking."; t.ambientTextTicks=100;
  auto go2=idle(); go2[0].interact=true; t.step(go2,1);
  require(t.world.area==AreaId::PortlandStreet,"the party still travels while a line is showing");
  require(t.ambientText=="Somebody else is talking." && t.ambientTextTicks==99,"the showing line survives the travel tick and the banner yields");
  // Disconnect during travel: the whole party still travels, banner included.
  HEAP_SESSION(d); exploreIn(d,AreaId::Market,3);
  for(int i=0;i<25;i++) { auto i0=idle(); d.step(i0,3); }
  d.world.walkers[0].x=-6.5f; d.world.walkers[0].z=0.f;
  auto dgo=idle(); dgo[0].interact=true; dgo[1].connected=false; d.step(dgo,3);
  require(d.world.area==AreaId::PortlandStreet,"the party travels with a player disconnected");
  require(d.ambientText.find("Portland Street")!=std::string::npos,"the banner fires with a player disconnected");
  require(d.world.walkers[1].x==3.25f,"the disconnected player's walker travels with the party");
  // Four players at different gates: the banner names the gate actually
  // travelled through, not just any gate a player stands at. Kelley
  // Square's west and north gates are 7.53 apart, so both stands fit
  // inside the tether (radius 8.0 at 4); at the 8.0 radius a centered
  // 12-apart Market pair fits inside the tether too (6.0 from the
  // centroid), so the Market pair is no longer reeled out of its
  // trigger, and the block stays at Kelley because its gates are close.
  // The Chashu Emperor guards Kelley's west gate, so it must fall
  // first; this block tests the banner, not the guard.
  HEAP_SESSION(f); exploreIn(f,AreaId::KelleySquare,15);
  for(int i=0;i<25;i++) { auto i0=idle(); f.step(i0,15); }
  defeat(f,BossId::ChashuEmperor);
  f.world.walkers[0].x=-6.5f; f.world.walkers[0].z=0.f; // west -> Canal
  f.world.walkers[1].x=0.f; f.world.walkers[1].z=-9.28f; // north -> Worcester Common
  auto fgo=idle(); fgo[0].interact=true; f.step(fgo,15);
  require(f.world.area==AreaId::Canal,"the lowest-index press travels the party");
  require(f.ambientText.find("Canal District")!=std::string::npos && f.ambientText.find("Worcester Common")==std::string::npos,"the banner names the travelled destination only");
  // No travel during a modal: Miss Ramen ordering consumes the frame, so
  // an interact press at the north gate neither travels nor banners.
  HEAP_SESSION(m); exploreIn(m,AreaId::SouthbridgeStreet,15);
  m.world.walkers[0].x=-5.f; m.world.walkers[0].z=-2.f;
  m.step(idle(),15);
  m.missRamen.sequenceComplete=true; m.missRamen.interactionsThisVisit=5;
  m.missInterior.sequenceComplete=true; m.missInterior.interactionsThisVisit=5;
  enterMissMenu(m,15);
  m.world.walkers[0].x=0.f; m.world.walkers[0].z=-9.28f; // Southbridge north gate -> Portland
  auto mgo=idle(); mgo[0].interact=true; m.step(mgo,15);
  require(m.world.area==AreaId::SouthbridgeStreet && m.shopVisit.active,"no travel happens while inside Miss Ramen");
  require(m.ambientText.find("Portland Street")==std::string::npos,"no banner fires while a modal is open");
 }
 // --- Day 3 G9/G10: first-time scooter and map hints. Each shows until
 // its condition clears this session, then never again this session. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  // Fresh session: both hints show in the guide.
  const auto fresh=s.explorationGuideText(1);
  require(fresh.find("Tip: Dodge mounts your scooter (2x walking speed).")!=std::string::npos,"a fresh session hints the scooter");
  require(fresh.find("Tip: Press Map to see the world map.")!=std::string::npos,"a fresh session hints the map");
  // Mount the scooter (dodge edge after release ticks): the scooter
  // hint clears on the next tick, the map hint stays.
  for(int t=0;t<25;t++) { auto i0=idle(); s.step(i0,1); }
  auto mount=idle(); mount[0].dodge=true; s.step(mount,1);
  require(s.world.scooters[0].riding,"dodge mounts the scooter");
  s.step(idle(),1);
  require(s.scooterMountedThisSession,"mounting is observed the next tick");
  const auto mounted=s.explorationGuideText(1);
  require(mounted.find("Tip: Dodge mounts your scooter")==std::string::npos,"the scooter hint clears after the first mount");
  require(mounted.find("Tip: Press Map to see the world map.")!=std::string::npos,"the map hint stays until the map opens");
  // Open the map: the map hint clears and stays cleared.
  require(toggleMap(s.map,0),"the map opens");
  s.step(idle(),1);
  require(s.mapOpenedThisSession,"opening the map is observed the next tick");
  require(toggleMap(s.map,0),"the map closes again");
  s.step(idle(),1);
  const auto mapped=s.explorationGuideText(1);
  require(mapped.find("Tip: Press Map")==std::string::npos,"the map hint clears after the first open");
  require(mapped.find("Tip: Dodge")==std::string::npos,"neither hint returns once cleared");
  // Dismounting does not bring the scooter hint back: the lesson is learned.
  auto dismount=idle(); dismount[0].dodge=true; s.step(dismount,1);
  s.step(idle(),1);
  require(!s.world.scooters[0].riding,"dodge dismounts the scooter");
  require(s.explorationGuideText(1).find("Tip: Dodge")==std::string::npos,"dismounting does not re-show the scooter hint");
  // A Continue starts a new session, so both hints can re-show once:
  // the limitation of teaching without a new save record.
  const auto saved=saveWorld(s.world);
  HEAP_SESSION(r); exploreIn(r,AreaId::Market,1);
  require(r.restoreWorldState(saved),"the Market record restores into a fresh session");
  require(r.explorationGuideText(1).find("Tip: Dodge mounts your scooter")!=std::string::npos && r.explorationGuideText(1).find("Tip: Press Map to see the world map.")!=std::string::npos,"a fresh session after a load hints again until first mount and first map open");
  // The guide footer names the map persistently, even after the hint clears.
  require(mapped.find("Press Map to see the world map (no fast travel; walk or scooter).")!=std::string::npos,"the guide footer keeps naming the map after the hint clears");
 }
 // --- Day 3 G11: boss-spot prompts. The prompt names the boss a press
 // would actually challenge, in routing order; a defeated regional gets
 // no prompt (no rematch path); the Golden rematch prompts "again". ---
 {
  // bossSpotAt: the spot under the walker, and the prompt in the guide.
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; // C2
  s.world.walkers[0]={5.f,-2.f}; // pressure house
  require(s.bossSpotAt(0)==BossId::KettleWarden,"the pressure house spot is the Kettle Warden");
  require(s.explorationGuideText(1).find("P1 (June): Step inside The Harding Kettle. Press Confirm to enter, walk to the counter, and order the Canal Miso-Tonkotsu.")!=std::string::npos,"the guide prompts the Kettle Warden at the trigger");
  // Boundary: radius 2 counts, 2.01 does not.
  s.world.walkers[0]={7.f,-2.f};
  require(s.bossSpotAt(0)==BossId::KettleWarden,"the trigger boundary counts as inside");
  s.world.walkers[0]={7.01f,-2.f};
  require(s.bossSpotAt(0)==BossId::Count,"one step outside the trigger clears the spot");
  require(s.explorationGuideText(1).find("Step inside The Harding Kettle.")==std::string::npos,"the prompt clears outside the trigger");
  // A defeated regional gets no prompt; the guide's "quiet now" line stays.
  s.world.walkers[0]={5.f,-2.f};
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  require(s.bossSpotAt(0)==BossId::KettleWarden,"a defeated boss is still the spot");
  require(s.explorationGuideText(1).find("Step inside The Harding Kettle. Press Confirm to enter, walk to the counter, and order the Canal Miso-Tonkotsu.")==std::string::npos,"a defeated regional gets no challenge prompt");
  require(s.explorationGuideText(1).find("quiet now. The Kettle Warden is beaten")!=std::string::npos,"a defeated regional still shows its quiet line");
  // The press still works while undefeated: interact at the trigger starts the fight.
  HEAP_SESSION(f); exploreIn(f,AreaId::Canal,1);
  for(int t=0;t<25;t++) { auto i0=idle(); f.step(i0,1); }
  f.world.walkers[0]={5.f,-2.f};
  auto go=idle(); go[0].interact=true; f.step(go,1); // step inside the shop
  require(f.shopVisit.active && !f.regionalActive(),"interact at the prompted trigger steps inside");
  for(int t=0;t<1500 && f.shopVisit.active && !f.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-f.shopVisit.x[0],-1.f,1.f);f.step(w,1);}
  f.step(idle(),1); f.step(go,1); f.step(idle(),1); f.step(go,1); // menu, order
  require(f.regionalActive(),"ordering at the counter starts the Kettle Warden fight");
  // No overlap: the Bell Tower and the Truffle House discs no longer
  // overlap (the walking-space layout pushed the bell tower to (-4,6.8),
  // 4.90 from the truffle house, so the two radius-2 discs are separate).
  // Each disc routes to its own boss; no point sits in both.
  HEAP_SESSION(o); exploreIn(o,AreaId::WorcesterCommon,1);
  o.bossProgress.bosses[static_cast<std::size_t>(BossId::Bellringer)].discovered=true; // C2
  o.world.walkers[0]={-4.f,9.28f}; // inside the bell tower disc only, from the south walk edge
  require(o.bossSpotAt(0)==BossId::Bellringer,"the bell tower disc names the Bellringer");
  require(o.explorationGuideText(1).find("Step inside The Bell Chamber.")!=std::string::npos,"the bell tower prompt names the Bellringer");
  o.world.walkers[0]={-5.f,2.f}; // the truffle house alone
  require(o.bossSpotAt(0)==BossId::TruffleTyrant,"the truffle house disc names the Truffle Tyrant");
  { const float bdx=kBellTowerX-kTruffleHouseX,bdz=kBellTowerZ-kTruffleHouseZ;
    require(bdx*bdx+bdz*bdz>16.f,"the bell tower and truffle house discs no longer overlap"); }
  // Overlap, boundary point: the Ledger Office and the Lantern House discs
  // touch at (-5,0); the Census Hen routes first.
  HEAP_SESSION(l); exploreIn(l,AreaId::PortlandStreet,1);
  l.world.walkers[0]={-5.f,0.f};
  require(l.bossSpotAt(0)==BossId::CensusHen,"the shared boundary point belongs to the Census Hen");
  // The Rail Conductor guards the east gate: at the platform edge
  // inside the east gate trigger, the press challenges the Conductor
  // (the old M2 gate guard on this branch is superseded), so the spot
  // is the boss and the prompt names it.
  HEAP_SESSION(r); exploreIn(r,AreaId::PortlandStreet,1);
  r.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered=true; // C2
  r.world.walkers[0]={5.9f,0.5f}; // inside the platform disc and the east gate trigger
  require(r.bossSpotAt(0)==BossId::RailConductor,"the rail platform edge inside a gate is the Rail Conductor spot");
  require(r.explorationGuideText(1).find("Step inside Track Two.")!=std::string::npos,"the lens prompts the Rail Conductor, not travel");
  r.world.walkers[0]={5.f,2.f}; // the platform centre, clear of the gate
  require(r.bossSpotAt(0)==BossId::RailConductor,"the platform centre is the Rail Conductor");
  // The Common south gate sits inside the geometry hall trigger: a press
  // there challenges the Chalk Comb (bosses route before travel), so the
  // boss prompt precedes the gate prompt, and the gate prompt names the
  // guard requirement (one idle step refreshes the guard state first).
  HEAP_SESSION(g); exploreIn(g,AreaId::WorcesterCommon,1);
  g.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].discovered=true; // C2
  g.world.walkers[0]={0.f,9.28f}; // the south gate, inside the geometry hall disc
  g.step(idle(),1);
  require(g.bossSpotAt(0)==BossId::ChalkComb,"the south gate stands inside the geometry hall trigger");
  const auto gg=g.explorationGuideText(1);
  require(gg.find("Step inside The Proof Kitchen.")<gg.find("AT GATE"),"the boss prompt precedes the gate prompt in the overlap");
  require(gg.find("AT GATE - The Chalk Comb guards the south street to ???")!=std::string::npos,"the gate prompt names the guard and hides the unvisited destination below the boss prompt");
  // Two present players at one trigger get one line each; a player
  // outside presence gets no line.
  HEAP_SESSION(p); exploreIn(p,AreaId::Canal,3);
  p.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; // C2
  p.world.walkers[0]={5.f,-2.f}; p.world.walkers[1]={5.f,-2.f};
  const auto two=p.explorationGuideText(3);
  require(two.find("P1 (June): Step inside The Harding Kettle. Press Confirm to enter, walk to the counter, and order the Canal Miso-Tonkotsu.")!=std::string::npos && two.find("P2 (Theo): Step inside The Harding Kettle. Press Confirm to enter, walk to the counter, and order the Canal Miso-Tonkotsu.")!=std::string::npos,"two present players at one trigger get one line each");
  require(p.explorationGuideText(1).find("P1 (June): Step inside The Harding Kettle. Press Confirm to enter, walk to the counter, and order the Canal Miso-Tonkotsu.")!=std::string::npos && p.explorationGuideText(1).find("P2 (Theo): Step inside The Harding Kettle. Press Confirm to enter, walk to the counter, and order the Canal Miso-Tonkotsu.")==std::string::npos,"a player outside presence gets no boss line");
  // The Golden rematch: no prompt before all fourteen seals, "again" after.
  HEAP_SESSION(m); exploreIn(m,AreaId::Market,1);
  m.world.walkers[0]={-5.f,-2.f}; // the rematch spot
  require(m.bossSpotAt(0)==BossId::GoldenChicken,"the rematch spot is the Golden Chicken");
  require(m.explorationGuideText(1).find("order The Four-Ajitama Bowl again.")==std::string::npos,"no rematch prompt before all fourteen seals");
  for(int b=0;b<14;b++) m.bossProgress.bosses[static_cast<std::size_t>(b)].defeated=true;
  require(m.explorationGuideText(1).find("P1 (June): Step inside Kuru Kuru Ramen Counter. Press Confirm to enter, walk to the counter, and order The Four-Ajitama Bowl again.")!=std::string::npos,"the rematch prompts again once all fourteen seals are collected");
  // The prompt is display-only: with a modal open, an interact press at
  // a boss trigger starts no fight and the modal stays open.
  HEAP_SESSION(d); exploreIn(d,AreaId::SouthbridgeStreet,15);
  d.world.walkers[0]={-5.f,-2.f};
  d.step(idle(),15);
  d.missRamen.sequenceComplete=true; d.missRamen.interactionsThisVisit=5;
  d.missInterior.sequenceComplete=true; d.missInterior.interactionsThisVisit=5;
  enterMissMenu(d,15);
  d.world.area=AreaId::Canal; d.world.refresh(15);
  d.world.walkers[0]={5.f,-2.f}; // the pressure house, still inside Miss Ramen
  auto dgo=idle(); dgo[0].interact=true; d.step(dgo,15);
  require(d.shopVisit.active && !d.regionalActive(),"no fight starts while inside Miss Ramen");
 }
 // --- Gate guards (Boss directive 2026-11-11): a boss whose trigger
 // overlaps a gate guards it. Travel through a guarded gate stays
 // blocked while the guard lives, the gate prompt names the guard and
 // the destination, a press in the overlap lens arms the boss
 // challenge (bosses route before travel; second press starts it),
 // and a press at the gate outside the boss trigger challenges the
 // guard directly with the blocks-the-gate banner, so the player is
 // never stuck at a locked barrier. Portland Street's west gate has
 // two guards and opens only once both fall.
 {
  // Per-gate cases: gate centre, a lens point inside both discs, and a
  // point inside the gate trigger but outside the boss trigger. The
  // Chalk Comb fully covers its gate, so it has no outside point.
  // Portland west (two guards) gets its own block below.
  struct GuardCase { AreaId area; BossId guard; float gx,gz,lx,lz,ox,oz; AreaId dest; bool hasOutside; };
  // RT-13 grid: the Truffle Tyrant case is gone (the Common has no west
  // gate); the Chalk Comb's south gate now leads to Norwich Street.
  static constexpr GuardCase cases[6]{
   {AreaId::Canal,BossId::KettleWarden,6.f,0.f,6.02f,-0.64f,6.9f,0.3f,AreaId::KelleySquare,true},
   {AreaId::Canal,BossId::TonkotsuTitan,-6.f,0.f,-6.02f,-0.64f,-6.9f,0.3f,AreaId::Market,true},
   {AreaId::KelleySquare,BossId::ChashuEmperor,-6.f,0.f,-6.02f,-0.64f,-6.9f,0.3f,AreaId::Canal,true},
   {AreaId::WorcesterCommon,BossId::Glassbeak,6.f,0.f,6.02f,0.64f,6.9f,-0.3f,AreaId::PortlandStreet,true},
   {AreaId::WorcesterCommon,BossId::ChalkComb,0.f,8.78f,0.f,8.78f,0.f,0.f,AreaId::NorwichStreet,false},
   {AreaId::PortlandStreet,BossId::RailConductor,6.f,0.f,6.02f,0.64f,6.9f,-0.3f,AreaId::Market,true},
  };
  const auto drain=[&](Session& s) { for(int t=0;t<25;t++) s.step(idle(),1); };
  const auto press=[&](Session& s) { auto go=idle(); go[0].interact=true; s.step(go,1); };
  const auto orderAtCounter=[&](Session& s) {
   for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++) {
    auto w=idle(); w[0].z=-1.f; w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f); s.step(w,1);
   }
   s.step(idle(),1); press(s); s.step(idle(),1); press(s);
  };
  for(const auto& c:cases) {
   const std::string guardName=bossShortName(c.guard);
   // Blocked at the gate centre while the guard lives: no travel.
   // The first press arms the deliberate two-press challenge with
   // the blocks-the-gate banner; the second press starts the fight
   // (Boss playtest 2026-12-08 18:32: gate fights started with no
   // transition, bypassing the arm every trigger disc requires).
   {
    HEAP_SESSION(s); exploreIn(s,c.area,1); drain(s);
    s.world.walkers[0]={c.gx,c.gz}; s.world.gateCooldown=0;
    press(s);
    require(!s.regionalActive() && s.world.area==c.area && s.shopVisit.active,"the first press at a guarded gate steps inside, not travel");
    orderAtCounter(s);
    require(s.world.area==c.area && s.regionalActive() && (c.guard==BossId::ChalkComb || s.ambientText.find("blocks the ")!=std::string::npos),"the second press at a guarded gate challenges the guard while it lives");
   }
   // Blocked from the part of the gate trigger outside the boss
   // trigger: the block covers the whole gate, not just the lens.
   if(c.hasOutside) {
    HEAP_SESSION(s); exploreIn(s,c.area,1); drain(s);
    s.world.walkers[0]={c.ox,c.oz}; s.world.gateCooldown=0;
    require(s.world.gateSide(0)!=0,"the outside point stands in the gate trigger");
    press(s);
    require(s.world.area==c.area && !s.regionalActive() && s.shopVisit.active,"the first press outside the boss trigger steps inside instead of crossing");
    orderAtCounter(s);
    require(s.world.area==c.area && s.regionalActive(),"the second press outside the boss trigger challenges the guard instead of crossing");
   }
   // A press in the overlap lens arms the boss challenge, not travel;
   // the second press starts the fight.
   {
    HEAP_SESSION(s); exploreIn(s,c.area,1); drain(s);
    s.world.walkers[0]={c.lx,c.lz}; s.world.gateCooldown=0;
    press(s);
    require(!s.regionalActive() && s.world.area==c.area && s.shopVisit.active,"a press in the overlap lens steps inside the guard shop");
    orderAtCounter(s);
    require(s.regionalActive() && s.world.area==c.area,"the second lens press challenges the guard");
   }
   // The prompt names the guard and the destination while the guard
   // lives, and returns to normal once the guard falls.
   {
    HEAP_SESSION(s); exploreIn(s,c.area,1);
    s.bossProgress.bosses[static_cast<std::size_t>(c.guard)].discovered=true; // C2: the guard prompt names the guard only once discovered
    s.world.walkers[0]={c.gx,c.gz};
    s.step(idle(),1); // one step refreshes the guard state
    const auto guarded=s.explorationGuideText(1);
    require(guarded.find("AT GATE - The "+guardName+" guards the ")!=std::string::npos,"the guarded prompt names the guard and the destination");
    defeat(s,c.guard);
    s.step(idle(),1);
    const auto open=s.explorationGuideText(1);
    require(open.find("to go.")!=std::string::npos && open.find(std::string("The ")+guardName+" guards the ")==std::string::npos,"the prompt returns to normal once the guard falls");
   }
   // Defeat opens the gate: travel works and the arrival banner fires.
   {
    HEAP_SESSION(s); exploreIn(s,c.area,1); defeat(s,c.guard); drain(s);
    s.world.walkers[0]={c.gx,c.gz}; s.world.gateCooldown=0;
    press(s);
    require(s.world.area==c.dest,"the gate opens once its guard falls");
    require(s.ambientText.find(std::string("Now entering ")+areaShortName(c.dest)+".")!=std::string::npos && (s.ambientTextTicks==240||s.ambientTextTicks==360),"the arrival banner fires on travel after the guard falls");
   }
  }
  // Portland Street's west gate has two guards: blocked while either
  // lives, the prompt names the Census Hen first, then the Lantern
  // Fowl, and the gate opens only once both fall.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); drain(s);
   s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].discovered=true; s.bossProgress.bosses[static_cast<std::size_t>(BossId::LanternFowl)].discovered=true; // C2
   s.world.walkers[0]={-6.5f,0.f}; s.world.gateCooldown=0;
   s.step(idle(),1);
   require(s.explorationGuideText(1).find("AT GATE - The Census Hen guards the west street")!=std::string::npos,"Portland west names the Census Hen first");
   press(s);
   require(s.world.area==AreaId::PortlandStreet && !s.regionalActive() && s.shopVisit.active,"Portland west first press steps inside the Census Hen shop while both guards live");
   orderAtCounter(s);
   require(s.world.area==AreaId::PortlandStreet && s.regionalActive(),"Portland west second press challenges the Census Hen while both guards live");
   s.regional.reset();
   s.step(idle(),1);
   defeat(s,BossId::CensusHen);
   s.step(idle(),1);
   require(s.explorationGuideText(1).find("AT GATE - The Lantern Fowl guards the west street")!=std::string::npos,"Portland west names the Lantern Fowl once the Census Hen falls");
   s.world.gateCooldown=0;
   press(s);
   require(s.world.area==AreaId::PortlandStreet && !s.regionalActive() && s.shopVisit.active,"Portland west first press steps inside the Lantern Fowl shop while it lives");
   orderAtCounter(s);
   require(s.world.area==AreaId::PortlandStreet && s.regionalActive(),"Portland west second press challenges the Lantern Fowl while it lives");
   s.regional.reset();
   s.step(idle(),1);
   defeat(s,BossId::LanternFowl);
   s.world.gateCooldown=0;
   press(s);
   require(s.world.area==AreaId::WorcesterCommon,"Portland west opens once both guards fall");
   // Each guard's own lens challenges that guard: the Census lens and
   // the Lantern lens are distinct spots.
   HEAP_SESSION(cl); exploreIn(cl,AreaId::PortlandStreet,1); drain(cl);
   cl.world.walkers[0]={-6.02f,0.64f}; cl.world.gateCooldown=0; press(cl);
   require(!cl.regionalActive() && cl.shopVisit.active,"the Census lens steps inside first");
   orderAtCounter(cl);
   require(cl.regionalActive(),"the Census lens challenges the Census Hen");
   HEAP_SESSION(ll); exploreIn(ll,AreaId::PortlandStreet,1); drain(ll);
   ll.world.walkers[0]={-6.02f,-0.64f}; ll.world.gateCooldown=0; press(ll);
   require(!ll.regionalActive() && ll.shopVisit.active,"the Lantern lens steps inside first");
   orderAtCounter(ll);
   require(ll.regionalActive(),"the Lantern lens challenges the Lantern Fowl");
  }
  // Remediation (51998551 partial Sheet 6): guarded-gate feedback must
  // not be buried under NPC talk lines in the guide head. P1 stands at
  // the Canal east gate (Kettle Warden guard) while P2 stands by Vance,
  // so the guide carries both a gate line and a talk line; the gate
  // line reads first and the crossing stays blocked.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
   s.clock.minuteOfDay=600; // 10:00, Vance is present
   s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; // C2
   s.world.walkers[0]={6.5f,0.f}; s.world.walkers[1]={3.f,2.f}; s.world.gateCooldown=0;
   s.step(idle(),3);
   const auto guide=s.explorationGuideText(3);
   const auto gatePos=guide.find("AT GATE - ");
   const auto talkPos=guide.find("Confirm to talk");
   // 0d0fda56 puts talk prompts first in the head; the gate feedback must
   // still not be buried: it sits within the first four lines.
   require(gatePos!=std::string::npos && talkPos!=std::string::npos && std::count(guide.begin(),guide.begin()+static_cast<std::ptrdiff_t>(gatePos),'\n')<=3,"the guarded gate line stays in the first four lines of the guide head");
   auto go=idle(); go[0].interact=true; s.step(go,3);
   require(s.world.area==AreaId::Canal,"the guarded crossing remains blocked while the guard lives");
  }
  // Save/reload: a living guard still blocks after a Continue, and a
  // beaten guard stays beaten. The guard state itself is never saved;
  // the refresh after each restore rebuilds it from RTBOSS + RTWORLD.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); drain(s);
   s.world.walkers[0]={6.5f,0.f};
   // exploreIn teleports without marking the area visited; travel would
   // mark it, and a save must be valid to restore. Mark it as travel does.
   s.world.visited|=(1u<<static_cast<unsigned>(AreaId::Canal)); s.world.visits[static_cast<std::size_t>(AreaId::Canal)]=1;
   s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; // C2: the restored guard prompt names the guard only when the record says discovered
   const auto savedWorld=saveWorld(s.world);
   const auto savedBoss=saveBossProgress(s.bossProgress);
   HEAP_SESSION(r); exploreIn(r,AreaId::Canal,1);
   require(r.restoreWorldState(savedWorld),"the guarded-gate world record restores");
   require(r.restoreBossProgress(savedBoss),"the guarded-gate boss record restores");
   require(r.world.gateBlockMask!=0,"the restore refresh rebuilds the block before any step");
   require(r.explorationGuideText(1).find("The Kettle Warden guards the ")!=std::string::npos,"the guard prompt survives the restore");
   r.world.gateCooldown=0; // a load sets the cooldown to 30; clear it so the mask is what blocks
   r.step(idle(),1); // a load also requires a release before the first edge
   press(r);
   require(r.world.area==AreaId::Canal,"a living guard still blocks after a Continue");
   // The beaten case: defeat, save, load, travel.
   HEAP_SESSION(b); exploreIn(b,AreaId::Canal,1); defeat(b,BossId::KettleWarden); drain(b);
   b.world.walkers[0]={6.5f,0.f};
   b.world.visited|=(1u<<static_cast<unsigned>(AreaId::Canal)); b.world.visits[static_cast<std::size_t>(AreaId::Canal)]=1;
   const auto savedWorld2=saveWorld(b.world);
   const auto savedBoss2=saveBossProgress(b.bossProgress);
   HEAP_SESSION(r2); exploreIn(r2,AreaId::Canal,1);
   require(r2.restoreWorldState(savedWorld2),"the beaten-guard world record restores");
   require(r2.restoreBossProgress(savedBoss2),"the beaten-guard boss record restores");
   require((r2.world.gateBlockMask&(1u<<1u))==0,"a beaten guard leaves its own gate open after a restore");
   require((r2.world.gateBlockMask&(1u<<0u))!=0,"the living Titan still guards the west street after the same restore");
   r2.world.gateCooldown=0;
   r2.step(idle(),1); // a load also requires a release before the first edge
   press(r2);
   require(r2.world.area==AreaId::KelleySquare,"a beaten guard stays beaten after a Continue");
  }
  // Four players: the guard is party-wide (RTBOSS), so a gate press
  // challenges it for the whole party and the party travels together
  // once the guard falls, even with a player disconnected mid-block.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,15); drain(s);
   s.world.walkers[0]={6.5f,0.f}; s.world.walkers[1]={6.9f,0.3f};
   s.world.walkers[2]={6.02f,-0.64f}; s.world.walkers[3]={6.5f,0.f};
   s.world.gateCooldown=0;
   auto go=idle(); go[0].interact=true; s.step(go,15);
   require(s.world.area==AreaId::Canal && !s.regionalActive() && s.shopVisit.active,"four players at a guarded gate step inside together first");
   for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,15);}
   s.step(idle(),15); s.step(go,15); s.step(idle(),15); s.step(go,15);
   require(s.world.area==AreaId::Canal && s.regionalActive(),"four players ordering at the counter challenge the guard together");
   s.regional.reset();
   // A disconnect mid-block changes nothing: the guard is session state.
   // (Release the held press first, so the disconnect press is a fresh
   // edge and the block, not the input hold, is what stops it.)
   s.step(idle(),15);
   auto disc=idle(); disc[0].interact=true; disc[1].connected=false; s.step(disc,15);
   require(s.world.area==AreaId::Canal && !s.regionalActive() && s.shopVisit.active,"the guard shop entry works with a player disconnected");
   for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,15);}
   s.step(idle(),15); s.step(disc,15); s.step(idle(),15); s.step(disc,15);
   require(s.world.area==AreaId::Canal && s.regionalActive(),"ordering persists with a player disconnected");
   s.regional.reset();
   s.step(idle(),15);
   defeat(s,BossId::KettleWarden);
   s.world.gateCooldown=0;
   auto go2=idle(); go2[0].interact=true; s.step(go2,15);
   require(s.world.area==AreaId::KelleySquare,"the party travels together once the guard falls");
   require(s.world.walkers[0].x<-3.f && s.world.walkers[3].x<-3.f,"every walker arrives through the gate");
  }
  // Unguarded gates are unchanged: with zero defeats, every gate with
  // no guard travels on the first press.
  {
   struct OpenGate { AreaId area; float x,z; AreaId dest; };
   // RT-13 grid: 17 of the 24 directed gates have no guard.
   static constexpr OpenGate open[16]{
    {AreaId::Market,6.5f,0.f,AreaId::Canal},
    {AreaId::Market,-6.5f,0.f,AreaId::PortlandStreet},
    {AreaId::Market,0.f,9.28f,AreaId::QuinsigamondLake},
    {AreaId::KelleySquare,0.f,9.28f,AreaId::ShrewsburyStreet},
    {AreaId::PortlandStreet,0.f,9.28f,AreaId::SouthbridgeStreet},
    {AreaId::SouthbridgeStreet,-6.5f,0.f,AreaId::NorwichStreet},
    {AreaId::SouthbridgeStreet,6.5f,0.f,AreaId::QuinsigamondLake},
    {AreaId::SouthbridgeStreet,0.f,-9.28f,AreaId::PortlandStreet},
    {AreaId::NorwichStreet,6.5f,0.f,AreaId::SouthbridgeStreet},
    {AreaId::NorwichStreet,-6.5f,0.f,AreaId::ElmPark},
    {AreaId::NorwichStreet,0.f,-9.28f,AreaId::WorcesterCommon},
    {AreaId::QuinsigamondLake,6.5f,0.f,AreaId::ShrewsburyStreet},
    {AreaId::QuinsigamondLake,0.f,-9.28f,AreaId::Market},
    {AreaId::ShrewsburyStreet,-6.5f,0.f,AreaId::QuinsigamondLake},
    {AreaId::ShrewsburyStreet,0.f,-9.28f,AreaId::KelleySquare},
    {AreaId::ElmPark,6.5f,0.f,AreaId::NorwichStreet},
   };
   for(const auto& g:open) {
    HEAP_SESSION(s); exploreIn(s,g.area,1); drain(s);
    s.world.walkers[0]={g.x,g.z}; s.world.gateCooldown=0;
    press(s);
    require(s.world.area==g.dest,"an unguarded gate travels with zero defeats");
   }
   // The Lake's west gate is the seventeenth open gate (looped separately:
   // QuinsigamondLake needs its own exploreIn area, covered above by
   // the table's Southbridge east leg in the walk below).
   HEAP_SESSION(l); exploreIn(l,AreaId::QuinsigamondLake,1); drain(l);
   l.world.walkers[0]={-6.5f,0.f}; l.world.gateCooldown=0;
   press(l);
   require(l.world.area==AreaId::SouthbridgeStreet,"the Lake west gate travels with zero defeats");
  }
  // The full campaign walk: every outdoor area stays reachable, beating
  // each guard on arrival. Blocked before, open after, at every guarded
  // gate; unguarded legs travel immediately.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); drain(s);
   // Pre-existing story behavior, unrelated to guards: returning to the
   // Market can leave a story branch pending, and while it presents, the
   // frame is consumed and the world re-requires release each tick, so
   // no press can travel. Answer it with bounded presses; the world is
   // unfrozen once an idle step clears the held input (world.step ran).
   const auto settleMarketStory=[&]() {
    if(s.world.area!=AreaId::Market) return;
    for(int d=0; d<20; d++) {
     s.step(idle(),1);
     if(!s.world.confirmHeld[0]) return;
     auto choose=idle(); choose[0].interact=true; s.step(choose,1);
    }
   };
   // pressFirst=false defeats before pressing: the Chalk Comb fully
   // covers its gate, so a press there would start the fight (pinned in
   // the per-gate loop above) and the walk cannot travel out of a fight.
   const auto leg=[&](float x,float z,BossId guard,AreaId dest,bool pressFirst=true) {
    settleMarketStory();
    s.world.walkers[0]={x,z}; s.world.gateCooldown=0;
    if(guard!=BossId::Count && !pressFirst) defeat(s,guard);
    press(s);
    if(guard!=BossId::Count && pressFirst) {
     require(s.world.area!=dest,"the guarded leg stays shut before its guard falls");
     // The gate press stepped inside the guard shop; walk back out
     // the south door to walk the leg.
     for(int t=0;t<300 && s.shopVisit.active;t++){auto w=idle();w[0].z=1.f;s.step(w,1);}
     require(!s.shopVisit.active,"walked out of the guard shop");
     s.step(idle(),1);
     defeat(s,guard);
     // Portland west needs both guards; the caller defeats the second.
     if(guard==BossId::CensusHen) defeat(s,BossId::LanternFowl);
     s.world.gateCooldown=0;
     press(s);
    }
    require(s.world.area==dest,"the leg opens once its guard falls (or immediately, unguarded)");
    for(int t=0;t<25;t++) s.step(idle(),1); // drain the travel cooldown + input hold
   };
   // RT-13 grid: the walk crosses all 24 directed street gates once.
   leg(6.5f,0.f,BossId::Count,AreaId::Canal);            // Market east: open
   leg(6.5f,0.f,BossId::KettleWarden,AreaId::KelleySquare);
   leg(0.f,9.28f,BossId::Count,AreaId::ShrewsburyStreet); // Kelley south (Grafton Street): open
   leg(-6.5f,0.f,BossId::Count,AreaId::QuinsigamondLake); // Shrewsbury west: open
   leg(-6.5f,0.f,BossId::Count,AreaId::SouthbridgeStreet);// Lake west: open
   leg(-6.5f,0.f,BossId::Count,AreaId::NorwichStreet);    // Southbridge west: open
   leg(-6.5f,0.f,BossId::Count,AreaId::ElmPark);          // Norwich west: open
   leg(6.5f,0.f,BossId::Count,AreaId::NorwichStreet);     // Elm Park east: open
   leg(0.f,-9.28f,BossId::Count,AreaId::WorcesterCommon);  // Norwich north (Foster Street): open
   leg(0.f,9.28f,BossId::ChalkComb,AreaId::NorwichStreet,false); // Common south: full coverage
   leg(6.5f,0.f,BossId::Count,AreaId::SouthbridgeStreet); // Norwich east: open
   leg(0.f,-9.28f,BossId::Count,AreaId::PortlandStreet);   // Southbridge north: open
   leg(-6.5f,0.f,BossId::CensusHen,AreaId::WorcesterCommon); // Portland west: both guards
   leg(6.5f,0.f,BossId::Glassbeak,AreaId::PortlandStreet);
   leg(6.5f,0.f,BossId::RailConductor,AreaId::Market);
   leg(-6.5f,0.f,BossId::Count,AreaId::PortlandStreet);   // Market west: open (Golden exclusion)
   leg(0.f,9.28f,BossId::Count,AreaId::SouthbridgeStreet); // Portland south: open
   leg(6.5f,0.f,BossId::Count,AreaId::QuinsigamondLake);  // Southbridge east: open
   leg(0.f,-9.28f,BossId::Count,AreaId::Market);           // Lake north (Shrewsbury Street): open
   leg(0.f,9.28f,BossId::Count,AreaId::QuinsigamondLake);  // Market south: open
   leg(6.5f,0.f,BossId::Count,AreaId::ShrewsburyStreet);  // Lake east: open
   leg(0.f,-9.28f,BossId::Count,AreaId::KelleySquare);     // Shrewsbury north (Grafton Street): open
   leg(-6.5f,0.f,BossId::ChashuEmperor,AreaId::Canal);    // Kelley west: Chashu
   leg(-6.5f,0.f,BossId::TonkotsuTitan,AreaId::Market);   // Canal west: Titan
   for(const auto id:{AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake,AreaId::ShrewsburyStreet,AreaId::ElmPark}) require((s.world.visited&(1u<<static_cast<unsigned>(id)))!=0,"the walk visits every outdoor area");
   require((s.world.visited&((1u<<5)|(1u<<6)))==0,"the walk stays on street gates and never enters the Technocopia interiors");
  }
  // Fire never challenges a guard (Boss playtest 2026-12-08 18:32:
  // only a deliberate two-press Confirm starts a boss fight); and
  // mashing the press cannot force a crossing.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); drain(s);
   s.world.walkers[0]={6.5f,0.f}; s.world.gateCooldown=0;
   auto fire=idle(); fire[0].fire=true; s.step(fire,1);
   require(s.world.area==AreaId::Canal && !s.regionalActive() && !s.shopVisit.active,"fire neither challenges nor enters the guard shop");
   s.step(idle(),1); s.step(fire,1);
   require(s.world.area==AreaId::Canal && !s.regionalActive(),"second fire still does not challenge the guard");
   for(int i=0;i<10;i++) { auto mash=idle(); mash[0].interact=true; s.step(mash,1); s.step(idle(),1); }
   require(s.world.area==AreaId::Canal,"mashing the press cannot force a guarded gate");
   require(s.world.gateBlockMask!=0,"the block survives the mash");
  }
  // The objective line and the guard prompt coexist: the objective
  // stays first, the guard requirement surfaces below it on arrival.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1);
   s.progress.openingVictory=true; // the campaign objective is live
   s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].discovered=true; // C2
   s.world.walkers[0]={-6.5f,0.f};
   s.step(idle(),1);
   const auto guide=s.explorationGuideText(1);
   require(guide.find("Kettle Warden")<guide.find("AT GATE - The Census Hen"),"the objective stays first and the guard requirement surfaces below it");
  }
  // The map route itself stays guard-blind by design: mapRoute is a
  // pure graph derivation and still plots the direct path through a
  // guarded gate. The D1 fix annotates the plotted route in mapText
  // (one "Guarded gate:" line per guarded hop) and names the
  // requirement in the objective direction, rather than rerouting:
  // the guard is beatable from the gate's own area, so the route never
  // strands the player, and the guard prompt is the feedback at the gate.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
   s.world.visited|=(1u<<static_cast<unsigned>(AreaId::KelleySquare));
   const auto route=mapRoute(s.world.area,AreaId::KelleySquare,s.world.visited);
   require(route.path.size()==2 && route.path[1]==AreaId::KelleySquare,"the map still routes directly through a guarded gate");
  }
 }
 // --- C9-1 safe return (Boss decision 2026-11-12): Collect (Square)
 // while exploring outside the Market returns the party to the
 // Market. The gates stay guarded and the counter stays Market-only:
 // the retreat is the escape valve for the Canal and Common pockets,
 // not a gate crossing and not a counter visit. It grants nothing,
 // changes no save record, and moves the whole party together.
 {
  const auto drain=[&](Session& s,unsigned presence=1) { for(int t=0;t<25;t++) s.step(idle(),presence); };
  const auto press=[&](Session& s,unsigned presence=1) { auto go=idle(); go[0].interact=true; s.step(go,presence); };
  const auto collect=[&](Session& s,unsigned player,unsigned presence) { auto c=idle(); c[player].collect=true; s.step(c,presence); };
  // A Market arrival can leave a story branch pending, which consumes
  // frames until answered (see the campaign walk above). Settle it
  // with bounded presses; the world is unfrozen once an idle step
  // clears the held input.
  const auto settle=[&](Session& s) {
   for(int d=0; d<20; d++) {
    s.step(idle(),1);
    if(!s.world.confirmHeld[0]) return;
    auto choose=idle(); choose[0].interact=true; s.step(choose,1);
   }
  };
  // The Canal pocket (Grok T2): both gates refuse and the counter is
  // Market-only, but Collect returns the party with zero defeats.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); drain(s);
   s.world.walkers[0]={-6.5f,0.f}; s.world.gateCooldown=0; press(s);
   require(s.world.area==AreaId::Canal && !s.regionalActive() && s.shopVisit.active,"the Titan shop entry first at the Canal west gate");
   for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
   s.step(idle(),1); press(s); s.step(idle(),1); press(s);
   require(s.world.area==AreaId::Canal && s.regionalActive(),"the Titan still guards the Canal west gate");
   s.regional.reset();
   s.step(idle(),1);
   s.world.walkers[0]={6.5f,0.f}; s.world.gateCooldown=0; press(s);
   require(s.world.area==AreaId::Canal && !s.regionalActive() && s.shopVisit.active,"the Warden shop entry first at the Canal east gate");
   for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
   s.step(idle(),1); press(s); s.step(idle(),1); press(s);
   require(s.world.area==AreaId::Canal && s.regionalActive(),"the Warden still guards the Canal east gate");
   s.regional.reset();
   require(!s.openCounter(),"the counter stays Market-only from a pocket");
   const auto bossBefore=saveBossProgress(s.bossProgress);
   const auto questsBefore=saveQuests(s.quests);
   collect(s,0,1);
   require(s.world.area==AreaId::Market && s.world.exploring,"Collect retreats the party from the Canal pocket");
   require(s.ambientText=="You return to the Worcester Public Market." && s.ambientTextTicks==240,"the solo retreat names its destination on the transient line");
   require(saveBossProgress(s.bossProgress)==bossBefore && saveQuests(s.quests)==questsBefore,"the retreat grants no boss or quest progression");
   require(sealCount(s.bossProgress)==0,"the retreat grants no seals");
   require(!s.meal.counterOpen,"the retreat does not open the counter");
   s.step(idle(),1); // the step-top refresh recomputes the Market mask
   require(s.world.gateBlockMask==0,"the Market has no guard blocks after a retreat");
  }
  // The Common pocket (Grok T4): east refuses, south is fully covered
  // by the Chalk Comb, and Collect still returns the party. RT-13 grid:
  // the Common has no west gate (Norwich Street is south of it), so the
  // Truffle Tyrant no longer guards one; a press at the west edge goes
  // nowhere.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,1); drain(s);
   s.world.walkers[0]={-6.5f,0.f}; s.world.gateCooldown=0; press(s);
   require(s.world.area==AreaId::WorcesterCommon && !s.regionalActive(),"the Common west edge has no gate and starts no fight");
   for(int t=0;t<300 && s.shopVisit.active;t++){auto w=idle();w[0].z=1.f;s.step(w,1);}
   s.step(idle(),1);
   s.world.walkers[0]={6.5f,0.f}; s.world.gateCooldown=0; press(s);
   require(s.world.area==AreaId::WorcesterCommon && !s.regionalActive() && s.shopVisit.active,"Glassbeak shop entry first at the Common east gate");
   for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
   s.step(idle(),1); press(s); s.step(idle(),1); press(s);
   require(s.world.area==AreaId::WorcesterCommon && s.regionalActive(),"Glassbeak still guards the Common east gate");
   s.regional.reset();
   require(!s.openCounter(),"the counter stays Market-only from the Common pocket");
   collect(s,0,1);
   require(s.world.area==AreaId::Market && s.world.exploring,"Collect retreats the party from the Common pocket");
   require(!s.meal.counterOpen && sealCount(s.bossProgress)==0,"the Common retreat grants nothing and opens nothing");
  }
  // Every outdoor area retreats, not just the pockets.
  for(const auto id:{AreaId::Canal,AreaId::PortlandStreet,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake}) {
   HEAP_SESSION(s); exploreIn(s,id,1); drain(s);
   collect(s,0,1);
   require(s.world.area==AreaId::Market && s.world.exploring && !s.meal.counterOpen,"every outdoor area retreats to the Market");
  }
  // Collect in the Market still opens the counter: the retreat wiring
  // does not change the existing path.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); drain(s);
   settle(s);
   collect(s,0,1);
   require(s.meal.counterOpen && !s.world.exploring,"Collect in the Market still opens the counter");
  }
  // The availability predicate, pinned directly: every refusal
  // condition returns false and changes nothing.
  {
   HEAP_SESSION(a);
   require(!a.retreatToMarket(1) && !a.world.exploring,"the retreat refuses a session that is not exploring");
   HEAP_SESSION(b); exploreIn(b,AreaId::Market,1);
   require(!b.retreatToMarket(1),"the retreat refuses the Market itself");
   HEAP_SESSION(c); exploreIn(c,AreaId::TechnocopiaResearch,1);
   require(c.retreatToMarket(1),"the retreat recovers from the research floor (playtest 2026-12-08: Collect always returns to the Market)");
   HEAP_SESSION(d); exploreIn(d,AreaId::SouthbridgeStreet,1); d.missInterior.active=true;
   require(d.retreatToMarket(1) && !d.missInterior.active && d.world.area==AreaId::Market,"the retreat interrupts the Miss Ramen tour beat");
   HEAP_SESSION(e); exploreIn(e,AreaId::SouthbridgeStreet,1); e.missInterior.ordering=true;
   require(!e.retreatToMarket(1),"the retreat refuses the Miss Ramen ordering menu");
   HEAP_SESSION(f); exploreIn(f,AreaId::SouthbridgeStreet,1); f.bettysInterior.active=true;
   require(!f.retreatToMarket(1),"the retreat refuses the Betty's interior");
   HEAP_SESSION(g); exploreIn(g,AreaId::Canal,1); g.meal.counterOpen=true;
   require(!g.retreatToMarket(1),"the retreat refuses an open counter");
   HEAP_SESSION(h); exploreIn(h,AreaId::Canal,1); h.progress.shopOpen=true;
   require(!h.retreatToMarket(1),"the retreat refuses an open soy shop");
   HEAP_SESSION(i); exploreIn(i,AreaId::Canal,1); i.builder.open=true;
   require(!i.retreatToMarket(1),"the retreat refuses an open Bowl Builder");
   HEAP_SESSION(j); exploreIn(j,AreaId::Canal,1); j.cooking.open=true;
   require(!j.retreatToMarket(1),"the retreat refuses an open cooking modal");
   HEAP_SESSION(k); exploreIn(k,AreaId::Canal,1); k.challenge.open=true;
   require(!k.retreatToMarket(1),"the retreat refuses an open pressure challenge");
   HEAP_SESSION(l); exploreIn(l,AreaId::Canal,1); l.customer.open=true;
   require(!l.retreatToMarket(1),"the retreat refuses an open customer chat");
   HEAP_SESSION(m); exploreIn(m,AreaId::Canal,1); m.cat.menuOpen=true;
   require(!m.retreatToMarket(1),"the retreat refuses an open cat menu");
   HEAP_SESSION(n); exploreIn(n,AreaId::Canal,1); n.story.active=true;
   require(!n.retreatToMarket(1),"the retreat refuses active story dialogue");
   HEAP_SESSION(o); exploreIn(o,AreaId::Canal,1); o.festival.stage=FestivalStage::Hub;
   require(!o.retreatToMarket(1),"the retreat refuses an open festival");
   HEAP_SESSION(p); exploreIn(p,AreaId::Canal,1); p.winter.progress.active=true;
   require(!p.retreatToMarket(1),"the retreat refuses an active winter modal");
   HEAP_SESSION(q); exploreIn(q,AreaId::Canal,1); q.chats.turn.active=true;
   require(!q.retreatToMarket(1),"the retreat refuses an active NPC chat");
  }
  // Collect during a fight does not retreat, and a refused retreat
  // arms nothing.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); drain(s);
   s.world.walkers[0]={-6.02f,-0.64f}; s.world.gateCooldown=0;
   press(s); // step inside the Titan shop from the lens
   for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
   s.step(idle(),1); press(s); s.step(idle(),1); press(s);
   require(s.regionalActive(),"ordering from the lens entry starts the Titan fight");
   collect(s,0,1);
   require(s.regionalActive() && s.world.area==AreaId::Canal,"Collect during a fight does not retreat");
   require(!s.retreatNeedsCollectRelease,"a refused retreat does not arm the release guard");
  }
  // Collect during the opening does not retreat.
  {
   HEAP_SESSION(s);
   collect(s,0,1);
   require(!s.world.exploring && !s.retreatToMarket(1),"Collect during the opening does not retreat");
  }
  // Collect in a Technocopia interior retreats like everywhere else
  // (playtest 2026-12-08: Square always returns to the Market).
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::TechnocopiaLobby,1); drain(s);
   auto mv=idle(); mv[0].x=1.f; mv[0].collect=true; s.step(mv,1);
   require(s.world.area==AreaId::Market,"Collect in the Technocopia lobby retreats to the Market");
  }
  // Held Collect across a retreat does not open the counter on
  // arrival; releasing and pressing again opens it as before.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); drain(s);
   auto held=idle(); held[0].collect=true;
   s.step(held,1);
   require(s.world.area==AreaId::Market,"held Collect retreats on the first tick");
   require(s.retreatNeedsCollectRelease,"the retreat arms the Collect release guard");
   s.step(held,1); s.step(held,1);
   require(!s.meal.counterOpen,"held Collect does not open the counter after a retreat");
   settle(s);
   s.step(idle(),1);
   require(!s.retreatNeedsCollectRelease,"releasing Collect clears the release guard");
   collect(s,0,1);
   require(s.meal.counterOpen,"a fresh Collect opens the counter after the release");
  }
  // Four players: Collect from any present player retreats the whole
  // party, and a disconnect after the retreat changes nothing.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,15); drain(s,15);
   collect(s,2,15);
   require(s.world.area==AreaId::Market,"Collect from any present player retreats the party");
   for(int i=0;i<4;i++) require(s.world.walkers[static_cast<std::size_t>(i)].x==-1.8f+1.2f*static_cast<float>(i) && s.world.walkers[static_cast<std::size_t>(i)].z==1.5f,"every walker arrives at the Market spawn");
   auto disc=idle(); disc[1].connected=false; s.step(disc,15);
   require(s.world.area==AreaId::Market && s.world.exploring,"a disconnect after a retreat changes nothing");
  }
  // Collect from a disconnected player does not retreat.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,15); drain(s,15);
   auto c=idle(); c[1].connected=false; c[1].collect=true; s.step(c,15);
   require(s.world.area==AreaId::Canal,"Collect from a disconnected player does not retreat");
  }
  // Save/reload: Continue after a retreat lands in the Market with
  // the world record intact.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); drain(s);
   collect(s,0,1);
   require(s.world.area==AreaId::Market,"the retreat lands before the save");
   const auto savedWorld=saveWorld(s.world);
   const auto savedBoss=saveBossProgress(s.bossProgress);
   HEAP_SESSION(r); exploreIn(r,AreaId::Market,1);
   require(r.restoreWorldState(savedWorld),"the post-retreat world record restores");
   require(r.restoreBossProgress(savedBoss),"the post-retreat boss record restores");
   require(r.world.area==AreaId::Market && r.world.exploring,"Continue after a retreat lands in the Market, exploring");
   require(r.world.walkers[0].x==-1.8f+1.2f*0.f && r.world.walkers[3].x==-1.8f+1.2f*3.f && r.world.walkers[0].z==1.5f,"the walkers restore at the Market spawn");
   require(saveWorld(r.world)==savedWorld,"the restored world re-saves identically");
  }
  // Repeated retreats are harmless: retreat, walk back east through
  // the open gate, retreat again.
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); drain(s);
   collect(s,0,1);
   require(s.world.area==AreaId::Market && s.world.visits[0]==2,"the first retreat lands in the Market");
   settle(s);
   s.world.walkers[0]={6.5f,0.f}; s.world.gateCooldown=0;
   press(s);
   require(s.world.area==AreaId::Canal,"the party walks back east through the open gate");
   s.step(idle(),1);
   collect(s,0,1);
   require(s.world.area==AreaId::Market && s.world.visits[0]==3,"the second retreat lands in the Market again");
  }
 }
 // --- Q-OPEN-EXIT (device finding 2026-11-12): the opening fight exits
 // to exploration on DEFEAT, by design, not on input. CampaignProgress
 // observes every present player down, the step tail closes the
 // counter/story/cat/customer, enters the world, and starts Geno's
 // guidance; the arena is deliberately NOT reset, so the save holds
 // the stale record (RTOPEN stage Fight, RTARENA 567 HP Phase I,
 // RTBOSS zeros, RTWORLD exploring). The stale record must never
 // re-trigger the fight, resume after a counter visit, or survive a
 // restore as a live fight; the retry rebuilds a fresh arena.
 {
  // Drive a solo session to the opening defeat with the chicken
  // already damaged to 567 HP, reproducing the device save exactly.
  const auto defeatOpening=[&](Session& s) {
   s.opening=MarketOpening::afterOrder();
   s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
   s.arena.targetHealth=567;
   s.arena.players[0].health=0;
   s.step(idle(),1);
  };
  // Acknowledge Geno's greeting (the scene needs 360 ticks before it
  // accepts the dismiss press) and settle into live exploration. If
  // the dismiss press opened the counter, dodge out of it (the
  // counter needs 60 open ticks before dodge closes it).
  const auto settlePostDefeat=[&](Session& s) {
   if(s.genoScene.active) {
    for(int t=0;t<390;t++) s.step(idle(),1);
    auto go=idle(); go[0].interact=true; s.step(go,1);
    s.step(idle(),1);
   }
   if(s.meal.counterOpen) {
    s.story.close();
    for(int t=0;t<65;t++) s.step(idle(),1);
    auto dg=idle(); dg[0].dodge=true; s.step(dg,1);
    s.step(idle(),1);
   }
   require(s.world.exploring && !s.meal.counterOpen,"the post-defeat session settles into live exploration");
  };
  // The defeat handoff itself: exploring, stale arena, Fight stage,
  // zero boss record, Geno's guidance running.
  {
   HEAP_SESSION(s); defeatOpening(s);
   require(s.progress.result==RunResult::Defeat,"the defeat is observed when the only present player is down");
   require(!s.progress.openingVictory,"the defeat is not a victory");
   require(s.world.exploring && s.world.area==AreaId::Market,"the defeat handler enters Market exploration");
   require(s.arena.targetHealth==567,"the stale arena keeps its 567 HP: the defeat does not reset it");
   require(s.arena.boss.phase==1,"the stale arena keeps Phase I");
   require(s.opening.stage==OpeningStage::Fight && s.opening.fightReady(),"the opening stays at the Fight stage");
   require(s.opening.line==kOpeningLineCount && s.opening.entranceTicks==kOpeningEntranceTicks,"the opening record matches the device save (line 9/9, entrance 240/240)");
   const auto& golden=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
   require(!golden.discovered && !golden.encountered && !golden.defeated && golden.bestPhase==0,"the boss record stays all zeros after the defeat");
   require(sealCount(s.bossProgress)==0,"the defeat grants no seals");
   require(s.genoScene.active && !s.progress.genoGreeted,"Geno's post-defeat guidance starts on the defeat tick");
   require(!s.meal.counterOpen && !s.story.active && !s.cat.menuOpen && !s.customer.open,"the defeat closes the counter, story, cat menu, and customer chat");
  }
  // Soak: 1200 ticks of varied live-exploration input never re-trigger
  // the fight and never move the stale arena. The walker settles on
  // the Market counter trigger, so counter visits are legitimate: the
  // soak asserts the session stays out of combat (exploration or the
  // counter), never that it stays in exploration. The fixed :1707
  // guard no longer freezes the walker behind a re-fired guidance
  // scene, so the soak also observes that no Leave during the 1200
  // ticks re-fires the scene.
  {
   HEAP_SESSION(s); defeatOpening(s); settlePostDefeat(s);
   const auto ticks0=s.arena.ticks;
   bool sawScene=false;
   for(int t=0;t<1200;t++) {
    auto in=idle();
    switch(t%6) {
     case 0: in[0].fire=true; break;
     case 1: in[0].x=1.f; break;
     case 2: in[0].z=-1.f; break;
     case 3: in[0].dodge=true; break;
     case 4: in[0].collect=true; break;
     default: in[0].guard=true; break;
    }
    s.step(in,1);
    sawScene=sawScene || s.genoScene.active;
    if(t%200==199) {
     require(s.world.exploring || s.meal.counterOpen,"the soak stays out of combat: exploration or the counter only");
     require(s.arena.targetHealth==567 && s.arena.boss.phase==1 && s.arena.ticks==ticks0,"the stale arena is never stepped during the soak");
     require(s.progress.result==RunResult::Defeat && s.opening.stage==OpeningStage::Fight,"the defeat result and Fight stage survive the soak");
    }
   }
   require(!sawScene,"no Leave during the soak re-fires Geno's guidance");
   require(!s.regional.has_value(),"the soak starts no regional fight either");
  }
  // Save/restore round trip in the Java restore order: the post-defeat
  // state restores as exploration with the stale arena, and stepping
  // continues in exploration without re-triggering the fight.
  {
   HEAP_SESSION(s); defeatOpening(s); settlePostDefeat(s);
   const auto arenaText=saveArenaState(s.arena);
   const auto openingText=saveOpeningState(s.opening);
   const auto progressText=saveProgress(s.progress);
   const auto bossText=saveBossProgress(s.bossProgress);
   const auto worldText=saveWorld(s.world);
   HEAP_SESSION(r);
   require(loadArenaState(arenaText,r.arena),"the stale arena record loads");
   require(loadOpeningState(openingText,r.opening),"the Fight-stage opening record loads");
   r.beginProgressRestore();
   require(loadProgress(progressText,r.progress),"the Defeat progress record loads");
   require(r.restoreBossProgress(bossText),"the zero boss record restores");
   require(r.restoreWorldState(worldText),"the exploring world restores after the defeat");
   require(r.world.exploring && r.world.area==AreaId::Market,"the restored session explores the Market");
   require(r.arena.targetHealth==567 && r.arena.boss.phase==1,"the restored arena is the stale 567 HP Phase I record");
   require(r.opening.stage==OpeningStage::Fight && r.progress.result==RunResult::Defeat,"the restored opening and progress match the defeat state");
   require(sealCount(r.bossProgress)==0,"the restored boss record stays all zeros");
   const auto ticks0=r.arena.ticks;
   for(int t=0;t<120;t++) r.step(idle(),1);
   require(r.world.exploring && r.arena.targetHealth==567 && r.arena.ticks==ticks0,"the restored session steps in exploration without touching the stale arena");
  }
  // Counter open/Leave cycle: the counter visit does not resume the
  // stale arena, the Leave re-enters exploration through the
  // top-of-step guard WITHOUT re-firing Geno's guidance once given
  // (Boss 2026-11-12: the every-Leave re-fire is a defect), and
  // beginExploration stays available after the Leave.
  {
   HEAP_SESSION(s); defeatOpening(s); settlePostDefeat(s);
   require(s.progress.genoGreeted,"the greeting was given before the counter visit");
   const auto ticks0=s.arena.ticks;
   require(s.openCounter(),"the counter opens after the defeat");
   s.story.close();
   require(!s.world.exploring && s.meal.counterOpen,"the counter visit leaves exploration");
   require(s.arena.targetHealth==567 && s.arena.ticks==ticks0,"opening the counter does not touch the stale arena");
   for(int t=0;t<65;t++) s.step(idle(),1);
   auto dg=idle(); dg[0].dodge=true; s.step(dg,1);
   require(!s.meal.counterOpen,"dodge leaves the counter");
   s.step(idle(),1);
   require(s.world.exploring,"the top-of-step guard re-enters exploration after the Leave");
   require(!s.genoScene.active,"the guard does not re-fire Geno's guidance once given");
   require(s.progress.genoGreeted,"the greeting stays acknowledged across the Leave");
   require(s.arena.targetHealth==567 && s.arena.ticks==ticks0,"the Leave cycle never steps the stale arena");
   // A second Leave cycle: the guidance stays silent on every Leave.
   require(s.openCounter(),"the counter opens for a second Leave cycle");
   s.story.close();
   for(int t=0;t<65;t++) s.step(idle(),1);
   s.step(dg,1);
   require(!s.meal.counterOpen,"dodge leaves the counter a second time");
   s.step(idle(),1);
   require(s.world.exploring && !s.genoScene.active && s.progress.genoGreeted,"the second Leave re-enters exploration without re-firing the guidance");
   require(s.arena.targetHealth==567 && s.arena.ticks==ticks0,"the second Leave cycle never steps the stale arena");
   require(s.beginExploration(1),"beginExploration stays available after the Leave cycles");
   require(s.world.exploring && s.arena.targetHealth==567,"beginExploration keeps the stale arena untouched");
  }
  // The fixed guard still fires the guidance when it is OWED: a
  // post-defeat session that never received the greeting, sitting
  // outside exploration with the counter closed, re-enters
  // exploration AND starts Geno's guidance on the first step. This
  // is the complement of the Leave-cycle fix above: the guard's
  // predicate, not the call, is what changed.
  {
   HEAP_SESSION(s);
   s.opening=MarketOpening::afterOrder();
   s.progress.result=RunResult::Defeat; s.progress.defeats=1;
   require(!s.world.exploring && !s.meal.counterOpen && !s.progress.genoGreeted,"the owed session starts outside exploration, counter closed, greeting owed");
   s.step(idle(),1);
   require(s.world.exploring,"the guard re-enters exploration for an owed greeting");
   require(s.genoScene.active && !s.progress.genoGreeted,"the guard fires the owed guidance");
   require(s.ambientText.starts_with("You're cooked\n"),"the owed guidance carries the defeat message");
  }
  // Restore composition: a greeted defeat, saved and restored in the
  // Java order, still does not re-fire on a counter Leave. The
  // acknowledgement survives the round trip (RTPROGRESS 3 carries
  // genoGreeted; no save-format change).
  {
   HEAP_SESSION(s); defeatOpening(s); settlePostDefeat(s);
   require(s.progress.genoGreeted,"the greeting was given before the save");
   const auto arenaText=saveArenaState(s.arena);
   const auto openingText=saveOpeningState(s.opening);
   const auto progressText=saveProgress(s.progress);
   const auto bossText=saveBossProgress(s.bossProgress);
   const auto worldText=saveWorld(s.world);
   HEAP_SESSION(r);
   require(loadArenaState(arenaText,r.arena),"the stale arena record loads");
   require(loadOpeningState(openingText,r.opening),"the Fight-stage opening record loads");
   r.beginProgressRestore();
   require(loadProgress(progressText,r.progress),"the Defeat progress record loads");
   require(r.restoreBossProgress(bossText),"the zero boss record restores");
   require(r.restoreWorldState(worldText),"the exploring world restores after the defeat");
   require(r.progress.genoGreeted,"the greeting acknowledgement survives the restore");
   const auto ticks0=r.arena.ticks;
   require(r.openCounter(),"the counter opens after the restore");
   r.story.close();
   for(int t=0;t<65;t++) r.step(idle(),1);
   auto dg=idle(); dg[0].dodge=true; r.step(dg,1);
   require(!r.meal.counterOpen,"dodge leaves the counter after the restore");
   r.step(idle(),1);
   require(r.world.exploring && !r.genoScene.active && r.progress.genoGreeted,"the restored Leave re-enters exploration without re-firing the guidance");
   require(r.arena.targetHealth==567 && r.arena.ticks==ticks0,"the restored Leave cycle never steps the stale arena");
  }
  // The restore guard rejects the inconsistent combination (exploring
  // world + live Active fight) and accepts the same world once the
  // fight has ended.
  {
   HEAP_SESSION(s);
   s.opening=MarketOpening::afterOrder();
   s.progress.beginRun(RunKind::Opening);
   s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
   require(!s.counterAllowed(),"a live fight blocks the counter");
   HEAP_SESSION(w); exploreIn(w,AreaId::Market,1);
   const auto exploringText=saveWorld(w.world);
   require(w.world.exploring,"the donor world is exploring");
   require(!s.restoreWorldState(exploringText),"the guard rejects an exploring world during a live fight");
   require(!s.world.exploring,"the rejected restore leaves the world untouched");
   s.arena.players[0].health=0; s.step(idle(),1);
   require(s.progress.result==RunResult::Defeat,"the defeat ends the fight");
   settlePostDefeat(s);
   require(s.restoreWorldState(exploringText),"the guard accepts an exploring world after the defeat");
   require(s.world.exploring && saveWorld(s.world)==exploringText,"the accepted restore holds the donor world");
  }
  // The retry rebuilds a fresh arena and steps it; the stale record
  // is gone, not resumed.
  {
   HEAP_SESSION(s); defeatOpening(s); settlePostDefeat(s);
   require(s.openCounter(),"the counter opens for the retry");
   s.startHungryFight(1);
   require(s.arena.targetHealth==600 && s.arena.boss.phase==1,"the retry rebuilds a fresh 600 HP Phase I arena");
   require(s.progress.result==RunResult::Active,"the retry re-arms the run");
   require(!s.world.exploring && !s.meal.counterOpen,"the retry returns to the fight, not the counter");
   require(s.opening.stage==OpeningStage::Fight,"the retry keeps the opening at the fight stage");
   const auto t0=s.arena.ticks; s.step(idle(),1);
   require(s.arena.ticks==t0+1,"the fresh arena steps on the next tick");
   require(s.progress.result==RunResult::Active,"one idle tick does not end the fresh fight");
  }
 }
 // --- A19: the map closes when its owner disconnects or a fight starts; it cannot open mid-fight ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,15);
  require(openMap(s.map,1) && s.map.open,"player 2 opens the map");
  s.step(idle(),15);
  require(s.map.open && s.map.owner==1,"the map stays open while its owner is present");
  s.step(idle(),13); // player 2 leaves the roster (bit 1 cleared)
  require(!s.map.open && s.map.owner==-1,"the map closes when its owner disconnects");
  require(openMap(s.map,0),"player 1 opens the map");
  s.map.owner=-1; // corrupt state: open with no owner (no one could close it via toggleMap)
  s.step(idle(),15);
  require(!s.map.open,"an ownerless open map closes too");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,15);
  require(!s.mapBlocked(),"the map is not blocked while exploring between fights");
  require(openMap(s.map,0),"the map opens between fights");
  require(s.startRegionalFight(BossId::KettleWarden,15) && s.regional.has_value(),"the Kettle fight starts");
  require(!s.map.open && s.mapBlocked(),"a fight starting closes the map, and the map is blocked during it");
  s.regional.reset();
  require(!s.mapBlocked(),"the map is unblocked once no fight is running");
  require(openMap(s.map,0),"the map opens again after the fight");
  defeat(s,BossId::CensusHen);
  require(!s.startRegionalFight(BossId::CensusHen,15),"a defeated boss refuses the fight");
  require(s.map.open,"a refused fight start leaves the map open");
  s.startHungryFight(15);
  require(!s.map.open,"restarting the opening fight closes the map too");
  HEAP_SESSION(fresh);
  require(fresh.mapBlocked(),"the map is blocked while the opening fight is live");
 }
 std::cout<<"session_integration checks="<<checks<<" PASS\n"; return 0;
}

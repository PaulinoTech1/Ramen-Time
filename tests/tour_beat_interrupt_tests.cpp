// A6b: the final Miss Ramen tour beat is interruptible. While a tour beat
// is active (up to 240 ticks), ordering and retreat both refused silently:
// the ordering press produced an empty ambient line and the retreat press
// produced nothing at all. The beat now ends when the player orders or
// retreats; the 240-tick timeout remains as the fallback for a player who
// never presses. The beat texts, the per-visit counts, and the ordering
// and retreat refusals for real modals are unchanged.
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.world.enter(presence); s.world.area=area;
}
static void standAtDiner(Session& s) {
 s.world.visits[7]=1;
 s.world.walkers[0].x=kMissRamenX; s.world.walkers[0].z=kMissRamenZ;
 require(s.missRamen.nearDiner(s.world.walkers,0) && !s.world.nearGate(0),"the test walker stands at the diner, clear of the gate");
 s.step(idle(),1);
}
// Five exterior examines, step inside, walk to the counter, five
// tour selections from the counter menu (playtest fix 2026-12-12).
static void completeTour(Session& s) {
 auto press=[&]() { auto in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1); };
 for(int i=0;i<5;i++) press();
 require(s.missRamen.sequenceComplete,"five examines complete the exterior");
 press();
 require(s.shopVisit.active && s.shopVisit.isMiss(),"Confirm steps inside Miss Ramen");
 for(int t=0;t<400 && !s.shopVisit.nearCounter(0);t++) {
  auto in=idle(); in[0].z=-1.f; in[0].x=std::clamp(-s.shopVisit.x[0],-1.f,1.f); s.step(in,1);
 }
 press(); // open the counter menu; the #812 cook is cursor 0 (play-test 2026-12-13)
 require(s.shopVisit.menuOpen,"counter menu opens inside");
 press();
 require(s.cooking.open && s.cooking.missRamenEntry,"the first item opens June's stove");
 for(int guard=0;guard<4000 && s.cooking.open && s.cooking.stage!=CookingStage::Done;guard++) {
  if(s.cooking.stage==CookingStage::Heat) { auto h=idle(); if(s.cooking.temperature<88) h[0].interact=true; s.step(h,1); }
  else press();
 }
 if(s.cooking.open) press();
 require(s.missInterior.sequenceComplete,"cooking the #812 completes the errand");
 press(); // reopen the counter menu
 require(s.shopVisit.menuOpen,"ordering is open at the counter right after the bowl");
}
int main() {
 // --- Ordering needs no beat wait: the menu is already open. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1); standAtDiner(s);
  completeTour(s);
  require(s.shopVisit.menuOpen && s.shopVisit.menuCursor==0,"ordering cursor ready right after the bowl");
  require(has(s.ambientText,"MISS RAMEN"),"the ordering menu text shows instead of an empty line");
  auto in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1);
  require(s.meal.diners[0].missTray[0]==0 && s.meal.diners[0].fullness>0,"ordering the #812 works right after the final beat (eaten at once)");
 }
 // --- Retreat after walking out; Collect inside never retreats. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1); standAtDiner(s);
  completeTour(s);
  auto retreat=idle(); retreat[0].collect=true; s.step(retreat,1);
  require(s.shopVisit.active && s.world.area==AreaId::SouthbridgeStreet,"Collect inside the shop does not retreat");
  auto dg=idle(); dg[0].dodge=true; s.step(dg,1); s.step(idle(),1);
  for(int t=0;t<400 && s.shopVisit.active;t++) { auto in=idle(); in[0].z=1.f; s.step(in,1); }
  require(!s.shopVisit.active,"walk out the south door");
  s.step(idle(),1); s.step(idle(),1);
  s.step(retreat,1);
  require(s.world.area==AreaId::Market && s.world.exploring,"retreat reaches the Market after walking out");
  require(!s.missInterior.active,"retreat ends the beat it interrupts");
  require(s.retreatNeedsCollectRelease,"the retreat still arms the Collect release guard");
  // The retreat bumped the Market visit count, so the Market sync would
  // pend a Market branch that consumes the frame in the Market by
  // design (A2). Clear the quest state and align the sync clock so the
  // Collect-reopen steps below test the retreat guard, not the branch.
  s.quests=QuestLog{}; s.storyQuests.lastMarketVisit=s.world.visits[0];
  s.step(retreat,1);
  require(!s.meal.counterOpen,"a held retreat Collect does not open the counter on arrival");
  s.step(idle(),1);
  auto open=idle(); open[0].collect=true; s.step(open,1);
  require(s.meal.counterOpen,"release plus a fresh Collect opens the counter after the retreat");
 }
 // --- Unit pins: beat advance, interrupt, timeout fallback, refusals. ---
 {
  MissRamenInterior m;
  require(m.interact(0,1,1) && m.active && m.step==0 && m.dialogueTicks==240,"the first beat starts with the full timeout");
  require(m.interact(0,1,1) && m.step==1 && m.dialogueTicks==240,"a press during an active beat advances at once");
  require(m.interact(0,1,1) && m.interact(0,1,1) && m.interact(0,1,1),"the remaining beats advance");
  require(m.sequenceComplete && m.active,"the fifth beat completes the tour and stays active");
  require(m.beginOrder(0) && m.ordering && !m.active,"beginOrder interrupts the active beat and opens the menu");
  require(!m.beginOrder(1),"a second beginOrder fails while the menu is open");
  MissRamenInterior bad;
  require(!bad.beginOrder(12),"player 12 does not exist");
  MissRamenInterior slow;
  require(slow.interact(0,1,1),"the timeout beat starts");
  for(int t=0;t<240;t++) slow.stepInteraction();
  require(!slow.active,"the 240-tick timeout still clears a beat nobody interrupts");
 }
 // --- Preserved refusals: real modals still block the retreat. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1);
  s.missInterior.ordering=true;
  require(!s.retreatToMarket(1),"the retreat refuses the open ordering menu");
  s.missInterior.ordering=false; s.bettysInterior.active=true;
  require(!s.retreatToMarket(1),"the retreat refuses the Betty's interior");
 }
 std::cout<<"tour-beat-interrupt checks="<<checks<<" PASS\n"; return 0;
}

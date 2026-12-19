// Autosave triggers (emulator touch pass 2026-12-09).
//
// Android saves the campaign when progress.revision changes
// (GameActivity: progress/8 != lastProgressRevision -> persistFight) and
// in onPause. Walking through an open gate never changed the revision:
// the Session auto-cross and ambush paths call World::travel() directly
// and then read world.crossedGate, which only step()'s Confirm path set.
// The Collect retreat to the Market did not change it either. A crash
// or OS kill then lost every district change since the app was last
// backgrounded (seen on the emulator: Portland -> relaunch -> Market).
//
// Pinned: each way the party's district changes bumps the revision.
#include <array>
#include <iostream>
#include <memory>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
// A real post-opening exploration state (as canal_retreat_tests).
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence); s.world.area=area; s.world.gateCooldown=0;
}
int main() {
 // 1. Auto-cross: push through the Market's open east gate, no Confirm.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1u);
  s.autoCrossOpenStreets=true;
  const auto& market=kAreas[static_cast<std::size_t>(AreaId::Market)];
  s.world.walkers[0].x=market.eastGateX; s.world.walkers[0].z=0.f;
  const int before=s.progress.revision;
  auto push=idle(); push[0].x=1.f;
  for(int t=0;t<40 && s.world.area==AreaId::Market;t++) s.step(push,1u); // Gate-less Tier A: walk through the arch mouth to the seam
  require(s.world.area==AreaId::Canal,"auto-cross: pushing into the open east gate reaches the Canal");
  require(s.progress.revision!=before,"auto-cross: walking through an open gate bumps the autosave revision");
 }
 // 2. World::travel itself reports the crossing to every caller.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1u);
  const auto& market=kAreas[static_cast<std::size_t>(AreaId::Market)];
  s.world.walkers[0].x=market.eastGateX; s.world.walkers[0].z=0.f;
  s.world.crossedGate=false;
  require(s.world.travel(0,1u),"travel: the open east gate travels");
  require(s.world.crossedGate,"travel: a successful crossing sets crossedGate");
 }
 // 3. The Collect retreat to the Market.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1u);
  s.step(idle(),1u);
  const int before=s.progress.revision;
  auto sq=idle(); sq[0].collect=true; s.step(sq,1u);
  s.step(idle(),1u);
  require(s.world.area==AreaId::Market,"retreat: Collect in the Canal returns the party to the Market");
  require(s.progress.revision!=before,"retreat: returning to the Market bumps the autosave revision");
 }
 // 4. Idle exploration does not churn the autosave revision (moved from
 // save_load_soak_tests.cpp so that soak avoids compiling Session::step).
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,15u);
  const int rev=s.progress.revision;
  const auto in=idle();
  for(int t=0;t<600;t++) s.step(in,15u);
  require(s.progress.revision==rev,"idle exploration does not churn autosave revision");
 }
 std::cout<<"autosave_trigger: "<<checks<<" checks passed\n";
 return 0;
}

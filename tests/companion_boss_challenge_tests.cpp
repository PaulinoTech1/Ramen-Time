// Companion boss-challenge guard (Boss playtest 2026-12-08 18:32 EST:
// "the companion started a boss fight without transition").
//
// Only a human player's deliberate two-press Confirm challenge may
// start a boss fight, on every path: trigger discs, guarded gates,
// and gate ambushes. Companions must never arm or start a challenge,
// and a legitimate start plays the entrance transition.
#include <bit>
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
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence); // release the requireRelease latch
}
static void press(Session& s,unsigned slot,unsigned presence=1) {
 auto in=idle(); in[slot].interact=true; s.step(in,presence);
}
int main() {
 // 1. A companion standing in a boss trigger never arms or starts a
 //    fight, however long it stands there. The human is elsewhere.
 {
  HEAP_SESSION(s); s.setSoloOptions(true,false);
  exploreIn(s,AreaId::WorcesterCommon);
  require(s.companions.mask!=0u,"crew companions are active");
  const unsigned comp=static_cast<unsigned>(std::countr_zero(s.companions.mask));
  s.world.walkers[0]={-6.f,-6.f}; // human far from the geometry hall
  s.world.walkers[comp]={kGeometryHallX,kGeometryHallZ};
  for(int t=0;t<120;t++) {
   s.world.walkers[comp]={kGeometryHallX,kGeometryHallZ}; // formation would trail; pin it in the disc
   s.step(idle(),1);
   require(!s.regionalActive(),"companion in a boss trigger does not start a fight");
   require(!s.pendingBossChallenge.has_value(),"companion in a boss trigger does not arm a challenge");
  }
 }
 // 2. A Confirm edge arriving on a companion slot (input plumbing
 //    leak, stale identity) never arms or starts a challenge. The
 //    companion stands in the trigger; the human presses nothing.
 {
  HEAP_SESSION(s); s.setSoloOptions(true,false);
  exploreIn(s,AreaId::WorcesterCommon);
  const unsigned comp=static_cast<unsigned>(std::countr_zero(s.companions.mask));
  s.world.walkers[0]={-6.f,-6.f};
  s.world.walkers[comp]={kGeometryHallX,kGeometryHallZ};
  press(s,comp); s.step(idle(),1); press(s,comp); s.step(idle(),1); press(s,comp);
  require(!s.regionalActive(),"companion-slot Confirm does not start a fight");
  require(!s.pendingBossChallenge.has_value(),"companion-slot Confirm does not arm a challenge");
 }
 // 3. Guarded gate: one Confirm only arms and explains; the second
 //    Confirm starts, and the entrance transition plays.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.world.walkers[0]={6.f,0.f}; // Canal east gate, guarded by Kettle Warden
  s.refreshGateGuards();
  press(s,0);
  require(!s.regionalActive(),"first Confirm at a guarded gate does not start the fight");
  require(has(s.ambientText,"again"),"first Confirm at a guarded gate explains the second press");
  s.step(idle(),1); press(s,0);
  require(s.regionalActive() && s.regional->id()==BossId::KettleWarden,"second Confirm at a guarded gate starts the guard fight");
  s.step(idle(),1);
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->trigger)=="regional_entrance","guard fight start plays the entrance transition");
 }
 // 4. Fire (Throw) at a guarded gate never starts or arms a fight.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.world.walkers[0]={6.f,0.f};
  s.refreshGateGuards();
  auto in=idle(); in[0].fire=true; s.step(in,1);
  require(!s.regionalActive(),"Fire at a guarded gate does not start the fight");
  require(!s.pendingBossChallenge.has_value(),"Fire at a guarded gate does not arm a challenge");
  s.step(idle(),1); in=idle(); in[0].fire=true; s.step(in,1);
  require(!s.regionalActive(),"second Fire at a guarded gate still does not start the fight");
 }
 // 5. Two slots pressing Confirm on the same tick at a trigger arm
 //    only: the prompt must render before any start, so a companion
 //    or second pad can never complete the challenge invisibly.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,3);
  s.world.walkers[0]={kGeometryHallX,kGeometryHallZ};
  s.world.walkers[1]={kGeometryHallX,kGeometryHallZ};
  auto in=idle(); in[0].interact=true; in[1].interact=true; s.step(in,3);
  require(!s.regionalActive(),"same-tick double Confirm arms only, never starts");
  require(has(s.ambientText,"again"),"same-tick double Confirm still shows the challenge prompt");
  s.step(idle(),3); press(s,0,3);
  require(s.regionalActive(),"a later deliberate Confirm starts the fight");
  s.step(idle(),3);
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->trigger)=="regional_entrance","trigger fight start plays the entrance transition");
 }
 std::cout<<"companion_boss_challenge: "<<checks<<" checks passed\n";
 return 0;
}

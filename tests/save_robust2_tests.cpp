// Save robustness depth 2 (2026-12-09): durable changes that never
// reached the Android autosave trigger. Android persists the campaign
// when progress.revision changes and in onPause; a crash or OS kill
// between backgroundings loses every durable change that did not bump
// the revision. District changes through street gates and the Collect
// retreat bump it (autosave_trigger), but the Technocopia door,
// elevator, and exit changed the party's district and visited set
// silently, and resting until morning advanced the durable clock and
// Domain day silently.
//
// Pinned: each of those transitions bumps the revision; a refused
// rest bumps nothing.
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
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence); s.world.area=area; s.world.gateCooldown=0;
}
// One deliberate Confirm press: release tick first so requireRelease
// latches clear, then the press tick.
static void pressConfirm(Session& s,unsigned presence) {
 s.step(idle(),presence);
 auto in=idle(); in[0].interact=true; s.step(in,presence);
 s.step(idle(),presence);
}
int main() {
 // 1. Technocopia door: Portland Street stoop (2,-9.98) into the lobby.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1u);
  s.world.walkers[0]={2.f,-9.98f};
  const int before=s.progress.revision;
  pressConfirm(s,1u);
  require(s.world.area==AreaId::TechnocopiaLobby,"door: Confirm at the stoop enters the lobby");
  require(s.progress.revision!=before,"door: entering Technocopia bumps the autosave revision");
  // 2. Elevator: lobby (5,0) up to floor 6.
  s.world.walkers[0]={5.f,0.f};
  const int beforeElevator=s.progress.revision;
  pressConfirm(s,1u);
  require(s.world.area==AreaId::TechnocopiaResearch,"elevator: Confirm rides to floor 6");
  require(s.progress.revision!=beforeElevator,"elevator: riding to floor 6 bumps the autosave revision");
  // 3. Elevator back down, then the lobby exit to Portland Street.
  s.world.walkers[0]={5.f,0.f};
  const int beforeDown=s.progress.revision;
  pressConfirm(s,1u);
  require(s.world.area==AreaId::TechnocopiaLobby,"elevator: Confirm returns to the lobby");
  require(s.progress.revision!=beforeDown,"elevator: returning to the lobby bumps the autosave revision");
  s.world.walkers[0]={-5.f,0.f};
  const int beforeExit=s.progress.revision;
  pressConfirm(s,1u);
  require(s.world.area==AreaId::PortlandStreet,"exit: Confirm leaves to Portland Street");
  require(s.progress.revision!=beforeExit,"exit: leaving Technocopia bumps the autosave revision");
 }
 // 4. Rest until morning at the counter advances the durable clock.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1u);
  s.meal.counterOpen=true;
  const int dayBefore=s.clock.day;
  const int before=s.progress.revision;
  require(s.restUntilMorning(),"rest: resting at the counter succeeds");
  require(s.clock.day==dayBefore+1,"rest: the clock advances exactly one day");
  require(s.progress.revision!=before,"rest: resting bumps the autosave revision");
 }
 // 5. A refused rest (not at the counter) bumps nothing.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1u);
  s.meal.counterOpen=false;
  const int before=s.progress.revision;
  require(!s.restUntilMorning(),"rest: resting away from the counter is refused");
  require(s.progress.revision==before,"rest: a refused rest bumps nothing");
 }
 std::cout<<"save_robust2: "<<checks<<" checks passed\n";
 return 0;
}

// Confirm-to-cross street gates, stay-in-area during the Miss Ramen tour,
// consistent Portland-to-Market guarded prompts, unguarded detour routing,
// and Charge-hold entrance skip. The first Golden loss stays as intended.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/opening.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static bool lacks(const std::string& text,const char* needle) { return text.find(needle)==std::string::npos; }
int main() {
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true;
  s.refreshGateGuards(); s.world.gateCooldown=0;
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::Market)].westGateX; s.world.walkers[0].z=0.f;
  auto in=idle();
  const auto before=s.world.area;
  s.step(in,1);
  require(s.world.area==before,"walking onto a gate does not change area");
  require(has(s.gatePromptLines(1),"West gate: ???") && has(s.gatePromptLines(1),"Press Confirm to go"),"the unguarded gate asks for Confirm");
  in[0].interact=true;
  s.world.gateCooldown=0;
  s.step(in,1);
  require(s.world.area==AreaId::PortlandStreet,"a Confirm press while standing in the gate crosses");
  require(has(s.ambientText,"Now entering Portland Street."),"the arrival banner leads with Now entering");
  require(has(s.ambientText,"Take the south gate via Green Street and Franklin Street"),"the arrival banner still shows the objective direction");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true;
  require(!s.stayInAreaReason().empty(),"the Recovery tour asks the party to stay on Southbridge");
  s.refreshGateGuards(); s.world.gateCooldown=0;
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::SouthbridgeStreet)].westGateX; s.world.walkers[0].z=0.f;
  auto in=idle(); in[0].interact=true;
  s.step(in,1);
  require(s.world.area==AreaId::SouthbridgeStreet,"Confirm cannot leave Southbridge while the tour is unfinished");
  require(has(s.gatePromptLines(1),"Stay on Southbridge Street until the tour is done") && has(s.gatePromptLines(1),"Press Square (Collect)"),"the gate prompt names the stay reason and Collect");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)].eastGateX; s.world.walkers[0].z=0.f;
  const auto line=s.gatePromptLines(1);
  require(has(line,"A boss guards the east gate") && has(line,"Press Square (Collect) to return to the Market"),"Portland east names Collect as the way back to the Market");
  require(lacks(line,"Defeat the") && lacks(line,"to travel to"),"Portland east does not say a boss must be defeated to reach the Market");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false;
  require(has(s.explorationGoal(),"Take the east gate") && lacks(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"a Kelley detour during the errand points east to Southbridge, not back through the Market");
 }

 {
  MarketOpening o=MarketOpening::afterOrder(); o.stage=OpeningStage::Entrance; o.entranceTicks=0;
  auto in=idle(); in[0].interact=true; in[0].fire=true;
  require(!o.step(in,1) && o.stage==OpeningStage::Entrance && o.entranceTicks==1,"a Confirm mash does not skip the entrance");
  auto hold=MarketOpening::afterOrder(); hold.stage=OpeningStage::Entrance; hold.entranceTicks=0;
  auto ch=idle(); ch[0].charge=true;
  bool started=false;
  for(int t=1;t<=kOpeningSkipHoldTicks+5;t++) { if(hold.step(ch,1)) { started=true; require(t==kOpeningSkipHoldTicks,"the Charge hold skips after one second"); } }
  require(started && hold.fightReady(),"holding Charge for one second skips the entrance");
 }

 {
  HEAP_SESSION(s); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.openingDefeatGuidance();
  require(has(s.ambientText,"You're cooked") && has(s.ambientText,"Losing the first Golden Chicken is expected") && has(s.ambientText,"Level up"),"defeat guidance says the first loss is expected and leveling up is the way back");
  s.progress.defeats=2; s.openingDefeatGuidance();
  require(has(s.ambientText,"You're cooked") && lacks(s.ambientText,"Losing the first Golden Chicken is expected") && has(s.ambientText,"still too strong") && has(s.ambientText,"Level up"),"a rematch loss does not call itself the expected first loss");
 }

 std::cout<<"gate_transition: "<<checks<<" checks passed\n";
 return 0;
}

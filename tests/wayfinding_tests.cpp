// Guard-aware objective routing and the early-game ground arrow.
// Pins: hints steer toward the current objective (not a boss by default);
// walkable routes avoid shut gates and optional pockets; a pocket
// destination is warned; the arrow is on through every seal and off
// after. No save records; triggers and guards are unchanged.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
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
template<typename Route>
static bool pathIs(const Route& r,std::initializer_list<AreaId> expected) {
 if(r.path.size()!=expected.size()) return false;
 std::size_t i=0; for(auto id:expected) { if(r.path[i]!=id) return false; ++i; } return true;
}
int main() {
 const BossProgress fresh;
 require(kWayfindingArrowSealLimit==kSealCount,"the arrow stays on through all seals, from one constant");
 // Finishability batch (Boss 2026-12-09): the pocket warning keyed
 // on an area whose every exit was guarded, which never occurs on
 // the twelve-area map. It now keys on the arrival guard (below).
 require(hopArrivalGuard(AreaId::Market,AreaId::Canal,fresh)==BossId::TonkotsuTitan,"Market east lands beside the Titan");
 require(hopArrivalGuard(AreaId::NorwichStreet,AreaId::WorcesterCommon,fresh)==BossId::ChalkComb,"Norwich north (Foster Street) lands beside the Chalk Comb");
 require(hopOriginGuard(AreaId::Market,AreaId::Canal,fresh)==BossId::Count && hopOriginGuard(AreaId::Market,AreaId::PortlandStreet,fresh)==BossId::Count,"both Market street exits are unguarded on the origin side");

 {
  const auto raw=mapRoute(AreaId::Market,AreaId::KelleySquare);
  require(pathIs(raw,{AreaId::Market,AreaId::Canal,AreaId::KelleySquare}),"mapRoute itself stays the short BFS through Canal");
  const auto errand=objectiveRoute(AreaId::Market,AreaId::SouthbridgeStreet,fresh);
  require(pathIs(errand,{AreaId::Market,AreaId::PortlandStreet,AreaId::SouthbridgeStreet}),"the errand route is the unguarded west path");
  require(!errand.usesGuardedHop && errand.firstOriginGuard==BossId::Count,"the errand route has no shut origin gate");
  require(errand.path.size()>=2 && hopArrivalGuard(errand.path[0],errand.path[1],fresh)==BossId::RailConductor,"Portland, the first hop of the errand, lands beside the Rail Conductor (through-route: no arrival warning)");
  const auto kelley=objectiveRoute(AreaId::Market,AreaId::KelleySquare,fresh);
  // RT-13 grid: the way around guarded Canal is south by the lake and
  // up Grafton Street from Shrewsbury Street.
  require(pathIs(kelley,{AreaId::Market,AreaId::QuinsigamondLake,AreaId::ShrewsburyStreet,AreaId::KelleySquare}),"Kelley is routed south around guarded Canal");
  require(kelley.firstArrivalGuard==BossId::Count,"the Kelley route first hop lands at the lake with no guard beside it");
  bool throughCanal=false; for(auto id:kelley.path) if(id==AreaId::Canal) throughCanal=true;
  require(!throughCanal,"the Kelley route never enters Canal");
  const auto canal=objectiveRoute(AreaId::Market,AreaId::Canal,fresh);
  require(pathIs(canal,{AreaId::Market,AreaId::Canal}),"the Canal objective still uses Market east, the only hop");
  require(canal.firstArrivalGuard==BossId::TonkotsuTitan && canal.firstOriginGuard==BossId::Count,"entering Canal names the arrival-side boss");
 }

 {
  BossProgress afterWarden;
  afterWarden.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  const auto around=objectiveRoute(AreaId::Canal,AreaId::PortlandStreet,afterWarden);
  require(around.path.size()>=2 && around.path[1]==AreaId::KelleySquare,"after the Warden falls, Canal to Portland walks east around the living Titan");
  require(around.firstOriginGuard==BossId::Count,"that detour is unguarded");
  bool throughMarket=false; for(auto id:around.path) if(id==AreaId::Market) throughMarket=true;
  require(!throughMarket,"the detour does not send the party west through the Titan into the Market");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false;
  require(has(s.firstGateDirection(AreaId::SouthbridgeStreet),"Take the west gate"),"Recovery direction from the Market is the west gate");
  require(lacks(s.firstGateDirection(AreaId::SouthbridgeStreet),"east gate"),"the errand does not point at the east gate");
  require(lacks(s.firstGateDirection(AreaId::SouthbridgeStreet),"A boss waits just inside"),"the unguarded west errand hop does not carry the arrival warning");
  require(has(s.explorationGoal(),"Take the west gate") && has(s.explorationGoal(),"Miss Ramen"),"the Recovery objective names the errand and the west gate");
  s.ambientText.clear(); s.ambientTextTicks=0; s.world.area=AreaId::PortlandStreet;
  s.showArrivalBanner(1u);
  require(has(s.ambientText,"Take the south gate via Green Street and Franklin Street"),"the Portland arrival banner shows the objective direction");
  { const auto nl=s.ambientText.find('\n'); std::string goal=nl==std::string::npos?s.ambientText:s.ambientText.substr(nl+1);
  // District depth 3: a first visit appends the street sign and
  // landmark ("Technocopia at number 44" is the sign's own text);
  // that is district identity, not the goal, so the goal ends there.
  if(const auto sign=goal.find("\nSign: "); sign!=std::string::npos) goal.resize(sign);
  require(lacks(goal,"Technocopia"),"the Portland arrival banner goal does not advertise Technocopia"); }
  s.world.area=AreaId::SouthbridgeStreet;
  require(has(s.explorationGoal(),"west side") && has(s.explorationGoal(),"examine it, step inside, and finish the tour"),"the Southbridge line still describes the diner");
  require(has(s.explorationGoal(),"Looks left outside: 5 of 5."),"a fresh diner visit shows five outside examines left");
  s.world.area=AreaId::Canal;
  require(has(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"a Canal detour during the errand names Square as the way home");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.openingVictory=true;
  require(s.objectiveState().phase==Session::ObjectivePhase::NextSeal && s.objectiveArea()==AreaId::Canal,"the first seal stays the Warden in Canal");
  const auto dir=s.firstGateDirection(AreaId::Canal);
  require(has(dir,"Take the east gate"),"the first-seal direction from the Market is the east gate");
  require(has(dir,"A boss waits just inside"),"the first-seal hop warns of the arrival boss inside Canal");
  s.world.area=AreaId::NorwichStreet;
  const auto north=s.firstGateDirection(AreaId::WorcesterCommon);
  require(has(north,"Take the north gate") && has(north,"A boss waits just inside"),"Norwich north toward the Common warns of the arrival boss");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.refreshGateGuards();
  s.world.gateCooldown=0; s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::Market)].eastGateX; s.world.walkers[0].z=0.f;
  const auto east=s.gatePromptLines(1);
  require(has(east,"A boss waits just inside"),"standing at Market east warns of the arrival boss inside Canal");
  s.world.area=AreaId::NorwichStreet; s.world.visited|=(1u<<static_cast<unsigned>(AreaId::NorwichStreet)); s.world.visits[static_cast<std::size_t>(AreaId::NorwichStreet)]=1;
  s.refreshGateGuards();
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)].northGateZ;
  const auto kn=s.gatePromptLines(1);
  require(has(kn,"A boss waits just inside"),"standing at Norwich north warns of the arrival boss inside the Common");
  s.world.area=AreaId::Market; s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::Market)].westGateX; s.world.walkers[0].z=0.f;
  require(has(s.gatePromptLines(1),"A boss waits just inside"),"Market east gate prompt warns of the arrival boss inside Canal");
  // Challenger round (Finding 1) pinned pocket warnings on every
  // pocket entry; the twelve-area map has no pockets, so none fire.
  s.world.area=AreaId::KelleySquare; s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::KelleySquare)].westGateX; s.world.walkers[0].z=0.f;
  require(has(s.gatePromptLines(1),"A boss waits just inside"),"standing at Kelley west warns of the arrival boss into Canal");
  s.world.area=AreaId::NorwichStreet; s.world.visited|=(1u<<static_cast<unsigned>(AreaId::NorwichStreet)); s.world.visits[static_cast<std::size_t>(AreaId::NorwichStreet)]=1;
  s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)].eastGateX; s.world.walkers[0].z=0.f;
  // RT-13 grid: Norwich east is Southbridge Street now, with no guard at the arrival.
  require(!has(s.gatePromptLines(1),"A boss waits just inside"),"standing at Norwich east (to Southbridge Street) gives no arrival warning");
  s.world.area=AreaId::PortlandStreet; s.world.visited|=(1u<<static_cast<unsigned>(AreaId::PortlandStreet)); s.world.visits[static_cast<std::size_t>(AreaId::PortlandStreet)]=1;
  s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)].westGateX; s.world.walkers[0].z=0.f;
  require(has(s.gatePromptLines(1),"A boss waits just inside"),"standing at Portland west warns of the arrival boss into the Common");
  s.world.area=AreaId::WorcesterCommon; s.world.visited|=(1u<<static_cast<unsigned>(AreaId::WorcesterCommon)); s.world.visits[static_cast<std::size_t>(AreaId::WorcesterCommon)]=1;
  s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::WorcesterCommon)].eastGateX; s.world.walkers[0].z=0.f;
  require(has(s.gatePromptLines(1),"A boss waits just inside"),"Common east, toward unsealed Portland, warns of the arrival boss");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false;
  require(s.wayfindingArrowVisible(),"the arrow is on during the post-loss errand");
  float x=0,z=0;
  require(s.wayfindingWaypoint(x,z),"the Recovery arrow has a waypoint");
  require(std::fabs(x-kAreas[static_cast<std::size_t>(AreaId::Market)].westGateX)<0.01f && std::fabs(z)<0.01f,"from the Market the arrow points at the west gate, not the east");
  s.world.walkers[0].x=x; s.world.walkers[0].z=z;
  const float dx=x-s.world.walkers[0].x,dz=z-s.world.walkers[0].z;
  require(std::sqrt(dx*dx+dz*dz)<kWayfindingArrowHideRange,"standing on the waypoint is inside the hide range");
  s.world.area=AreaId::SouthbridgeStreet;
  require(s.wayfindingWaypoint(x,z) && std::fabs(x-kMissRamenX)<0.01f && std::fabs(z-kMissRamenZ)<0.01f,"on Southbridge the arrow points at Miss Ramen");
  // Dots P1-2 (2026-12-05): in Canal pre-tour the Recovery objective
  // is Southbridge and the first hop is guarded, so the guidance
  // names Collect to the Market; the arrow must agree and hide
  // instead of pointing at the guarded gate.
  s.world.area=AreaId::Canal; s.refreshGateGuards();
  require(!s.wayfindingWaypoint(x,z),"from Canal pre-tour the arrow hides rather than pointing at the guarded first hop");
  s.map.open=true;
  require(!s.wayfindingArrowVisible(),"the arrow hides while the map is open");
  s.map.open=false;
  s.progress.openingVictory=true;
  require(s.wayfindingArrowVisible(),"the arrow stays on through the first-seal phase, before any seal is collected");
  s.world.area=AreaId::Market;
  require(s.wayfindingWaypoint(x,z) && std::fabs(x-kAreas[static_cast<std::size_t>(AreaId::Market)].eastGateX)<0.01f,"after the opening win the Market arrow points at the east gate toward the first seal");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  require(sealCount(s.bossProgress)<kWayfindingArrowSealLimit,"the first seal does not fill the seal limit");
  require(s.wayfindingArrowVisible(),"the arrow stays on after the first seal is collected");
  for(auto& b:s.bossProgress.bosses) b.defeated=true;
  require(sealCount(s.bossProgress)>=kWayfindingArrowSealLimit,"defeating every seal holder fills the seal limit");
  require(!s.wayfindingArrowVisible(),"the arrow turns off once every seal is collected");
 }

 std::cout<<"wayfinding: "<<checks<<" checks passed\n";
 return 0;
}

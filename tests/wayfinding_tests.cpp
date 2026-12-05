// Guard-aware objective routing and the early-game ground arrow.
// Pins: hints steer toward the current objective (not a boss by default);
// walkable routes avoid shut gates and optional pockets; a pocket
// destination is warned; the arrow is on through the first seal and off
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
 require(kWayfindingArrowSealLimit==1,"the arrow turns off after the first seal, from one constant");
 require(areaIsExitSealed(AreaId::Canal,fresh) && areaIsExitSealed(AreaId::WorcesterCommon,fresh),"Canal and Common are pockets with every exit guarded");
 require(!areaIsExitSealed(AreaId::Market,fresh) && !areaIsExitSealed(AreaId::PortlandStreet,fresh) && !areaIsExitSealed(AreaId::SouthbridgeStreet,fresh),"Market, Portland, and Southbridge are not pockets");
 require(hopArrivalGuard(AreaId::Market,AreaId::Canal,fresh)==BossId::TonkotsuTitan,"Market east lands beside the Titan");
 require(hopArrivalGuard(AreaId::KelleySquare,AreaId::WorcesterCommon,fresh)==BossId::ChalkComb,"Kelley north lands beside the Chalk Comb");
 require(hopOriginGuard(AreaId::Market,AreaId::Canal,fresh)==BossId::Count && hopOriginGuard(AreaId::Market,AreaId::PortlandStreet,fresh)==BossId::Count,"both Market street exits are unguarded on the origin side");

 {
  const auto raw=mapRoute(AreaId::Market,AreaId::KelleySquare);
  require(pathIs(raw,{AreaId::Market,AreaId::Canal,AreaId::KelleySquare}),"mapRoute itself stays the short BFS through Canal");
  const auto errand=objectiveRoute(AreaId::Market,AreaId::SouthbridgeStreet,fresh);
  require(pathIs(errand,{AreaId::Market,AreaId::PortlandStreet,AreaId::SouthbridgeStreet}),"the errand route is the unguarded west path");
  require(!errand.usesGuardedHop && !errand.entersPocket && errand.firstOriginGuard==BossId::Count,"the errand route has no shut origin gate and no pocket");
  require(errand.path.size()>=2 && !areaIsExitSealed(errand.path[1],fresh),"Portland, the first hop of the errand, is not a pocket even if the Rail Conductor holds its east gate");
  const auto kelley=objectiveRoute(AreaId::Market,AreaId::KelleySquare,fresh);
  require(pathIs(kelley,{AreaId::Market,AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::KelleySquare}),"Kelley is routed west around the Canal pocket");
  require(!kelley.entersPocket,"the Kelley route does not enter a pocket");
  bool throughCanal=false; for(auto id:kelley.path) if(id==AreaId::Canal) throughCanal=true;
  require(!throughCanal,"the Kelley route never enters Canal");
  const auto canal=objectiveRoute(AreaId::Market,AreaId::Canal,fresh);
  require(pathIs(canal,{AreaId::Market,AreaId::Canal}),"the Canal objective still uses Market east, the only hop");
  require(canal.entersPocket && canal.firstArrivalGuard==BossId::TonkotsuTitan && canal.firstOriginGuard==BossId::Count,"entering Canal for an in-pocket objective warns of the arrival-side boss");
 }

 {
  BossProgress afterWarden;
  afterWarden.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  const auto around=objectiveRoute(AreaId::Canal,AreaId::PortlandStreet,afterWarden);
  require(around.path.size()>=2 && around.path[1]==AreaId::KelleySquare,"after the Warden falls, Canal to Portland walks east around the living Titan");
  require(around.firstOriginGuard==BossId::Count && !around.entersPocket,"that detour is unguarded and does not enter a pocket");
  bool throughMarket=false; for(auto id:around.path) if(id==AreaId::Market) throughMarket=true;
  require(!throughMarket,"the detour does not send the party west through the Titan into the Market");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false;
  require(has(s.firstGateDirection(AreaId::SouthbridgeStreet),"Take the west gate"),"Recovery direction from the Market is the west gate");
  require(lacks(s.firstGateDirection(AreaId::SouthbridgeStreet),"east gate"),"the errand does not point at the east gate");
  require(lacks(s.firstGateDirection(AreaId::SouthbridgeStreet),"A boss waits just inside"),"the unguarded west errand hop does not carry the pocket warning");
  require(has(s.explorationGoal(),"Take the west gate") && has(s.explorationGoal(),"Miss Ramen"),"the Recovery objective names the errand and the west gate");
  s.ambientText.clear(); s.ambientTextTicks=0; s.world.area=AreaId::PortlandStreet;
  s.showArrivalBanner();
  require(has(s.ambientText,"Take the south gate via Green Street and Franklin Street"),"the Portland arrival banner shows the objective direction");
  { const auto nl=s.ambientText.find('\n'); const auto goal=nl==std::string::npos?s.ambientText:s.ambientText.substr(nl+1);
  require(lacks(goal,"Technocopia"),"the Portland arrival banner goal does not advertise Technocopia"); }
  s.world.area=AreaId::SouthbridgeStreet;
  require(has(s.explorationGoal(),"west side") && has(s.explorationGoal(),"examine it, step inside, and finish the tour"),"the Southbridge line still describes the diner");
  require(has(s.explorationGoal(),"Outside examines left: 5 of 5."),"a fresh diner visit shows five outside examines left");
  s.world.area=AreaId::Canal;
  require(has(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"a Canal detour during the errand names Square as the way home");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.openingVictory=true;
  require(s.objectiveState().phase==Session::ObjectivePhase::NextSeal && s.objectiveArea()==AreaId::Canal,"the first seal stays the Warden in Canal");
  const auto dir=s.firstGateDirection(AreaId::Canal);
  require(has(dir,"Take the east gate"),"the first-seal direction from the Market is the east gate");
  require(has(dir,"A boss waits just inside") && has(dir,"Press Square to return to the Market"),"the first-seal hop warns that a boss waits inside and Square returns home");
  s.world.area=AreaId::KelleySquare;
  const auto north=s.firstGateDirection(AreaId::WorcesterCommon);
  require(has(north,"Take the north gate") && has(north,"A boss waits just inside") && has(north,"Press Square"),"Kelley north toward the Common warns of the arrival-side boss");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.refreshGateGuards();
  s.world.gateCooldown=0; s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::Market)].eastGateX; s.world.walkers[0].z=0.f;
  const auto east=s.gatePromptLines(1);
  require(has(east,"A boss waits just inside") && has(east,"Press Square to return to the Market"),"standing at Market east names the arrival-side warning");
  s.world.area=AreaId::KelleySquare; s.world.visited|=(1u<<static_cast<unsigned>(AreaId::KelleySquare)); s.world.visits[static_cast<std::size_t>(AreaId::KelleySquare)]=1;
  s.refreshGateGuards();
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=kAreas[static_cast<std::size_t>(AreaId::KelleySquare)].northGateZ;
  const auto kn=s.gatePromptLines(1);
  require(has(kn,"A boss waits just inside") && has(kn,"Press Square"),"standing at Kelley north names the arrival-side warning");
  s.world.area=AreaId::Market; s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::Market)].westGateX; s.world.walkers[0].z=0.f;
  require(lacks(s.gatePromptLines(1),"A boss waits just inside"),"Market west, the errand hop, has no pocket warning");
  // Challenger round (Finding 1): the pocket warning must fire on every
  // entry into a sealed pocket, not just Market east / Kelley north.
  s.world.area=AreaId::KelleySquare; s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::KelleySquare)].westGateX; s.world.walkers[0].z=0.f;
  require(has(s.gatePromptLines(1),"A boss waits just inside") && has(s.gatePromptLines(1),"Press Square"),"standing at Kelley west names the arrival-side warning into sealed Canal");
  s.world.area=AreaId::NorwichStreet; s.world.visited|=(1u<<static_cast<unsigned>(AreaId::NorwichStreet)); s.world.visits[static_cast<std::size_t>(AreaId::NorwichStreet)]=1;
  s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)].eastGateX; s.world.walkers[0].z=0.f;
  require(has(s.gatePromptLines(1),"A boss waits just inside") && has(s.gatePromptLines(1),"Press Square"),"standing at Norwich east names the arrival-side warning into sealed Common");
  s.world.area=AreaId::PortlandStreet; s.world.visited|=(1u<<static_cast<unsigned>(AreaId::PortlandStreet)); s.world.visits[static_cast<std::size_t>(AreaId::PortlandStreet)]=1;
  s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)].westGateX; s.world.walkers[0].z=0.f;
  require(has(s.gatePromptLines(1),"A boss waits just inside") && has(s.gatePromptLines(1),"Press Square"),"standing at Portland west names the arrival-side warning into sealed Common");
  s.world.area=AreaId::WorcesterCommon; s.world.visited|=(1u<<static_cast<unsigned>(AreaId::WorcesterCommon)); s.world.visits[static_cast<std::size_t>(AreaId::WorcesterCommon)]=1;
  s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::WorcesterCommon)].eastGateX; s.world.walkers[0].z=0.f;
  require(lacks(s.gatePromptLines(1),"A boss waits just inside"),"Common east, toward unsealed Portland, has no pocket warning");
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
  require(sealCount(s.bossProgress)>=kWayfindingArrowSealLimit,"defeating the first seal holder fills the seal limit");
  require(!s.wayfindingArrowVisible(),"the arrow turns off once the first seal is collected");
 }

 std::cout<<"wayfinding: "<<checks<<" checks passed\n";
 return 0;
}

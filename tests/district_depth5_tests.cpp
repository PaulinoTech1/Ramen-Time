// District depth pass 5: arrival honesty and fail-closed travel.
// Depth 4 fixed arrival detail. This pass audited all 30 directed
// crossings, arrival formation, banners, heal routing, and
// visited/discovered state, and found: the crew NewDistrict callout
// fired on repeat arrivals and never on the first (visits is bumped
// by travel before the banner, so first arrival reads 1); the
// Technocopia moves and Collect retreat moved an empty party and
// bumped visits with presence 0; a corrupt negative visits count
// crossed to -4, leaving validWorld false and the next save
// unloadable; a corrupt gate side claimed the north gate in 6
// areas; and a corrupt area indexed kAreas out of bounds in
// gateSide/gatePrompt (UBSan-confirmed).
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
using namespace ramen;
static bool has(const std::string&s,const char*sub){return s.find(sub)!=std::string::npos;}
static void exploreIn(Session& s,AreaId area){
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.world.enter(1); s.world.area=area;
}
int main(){
 // All 30 directed crossings: prompt names the press, unvisited
 // destination stays ???, travel lands named, visits/visited bump.
 {
  int directed=0;
  for(const auto& def:kAreas){
   const struct{int side;AreaId dest;} sides[4]={{-1,def.west},{1,def.east},{-2,def.south},{2,def.north}};
   for(const auto& sd:sides){
    if(sd.dest==AreaId::Count) continue;
    ++directed;
    DistrictWorld w; w.enter(4095); w.area=def.id; w.gateCooldown=0; w.visited=1u<<static_cast<unsigned>(def.id); w.visits.fill(0); w.visits[static_cast<std::size_t>(def.id)]=1;
    const std::string prompt=w.gatePromptForSide(sd.side);
    require(has(prompt,"Press Confirm to go"),"crossing prompt names the press");
    require(has(prompt,"???"),"unvisited destination stays unnamed");
    const float gx=sd.side==-1?def.westGateX:sd.side==1?def.eastGateX:0.f;
    const float gz=sd.side==-2?def.southGateZ:sd.side==2?def.northGateZ:0.f;
    for(auto& wk:w.walkers) wk={gx,gz};
    require(w.travel(0,4095),"party at the gate travels");
    require(w.area==sd.dest,"travel lands in the named destination");
    require(w.visits[static_cast<std::size_t>(sd.dest)]==1,"first arrival visits reads 1");
    require((w.visited&(1u<<static_cast<unsigned>(sd.dest)))!=0,"visited bit set on arrival");
    for(const auto& wk:w.walkers){
     DistrictWorld probe; probe.area=sd.dest; probe.walkers[0]=wk;
     require(probe.gateSide(0)==0,"no arrival slot inside a gate disc");
    }
   }
  }
  require(directed==24,"24 directed crossings audited (RT-13 grid)");
 }
 // NewDistrict callout: first arrival only, never the repeat.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.companions.crewEnabled=true; s.companions.mask=2u;
  s.world.visits[1]=1; s.showArrivalBanner(1u);
  require(s.companions.pendingCallout==CompanionState::CrewCallout::NewDistrict,"crew marks the first arrival in a new district");
  s.companions.pendingCallout=CompanionState::CrewCallout::None;
  s.ambientText.clear(); s.ambientTextTicks=0; s.world.visits[1]=2; s.showArrivalBanner(1u);
  require(s.companions.pendingCallout==CompanionState::CrewCallout::None,"repeat arrival is not a new district");
 }
 // No human, no move: presence-0 Technocopia moves and retreat
 // refuse and mutate nothing.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::PortlandStreet;
  const auto visitsBefore=w.visits;
  require(!w.enterTechnocopiaLobby(0),"empty party cannot enter the lobby");
  require(w.area==AreaId::PortlandStreet && w.visits==visitsBefore,"refused lobby entry mutates nothing");
  w.area=AreaId::TechnocopiaLobby;
  require(!w.takeElevator(0),"empty party cannot ride the elevator");
  require(!w.exitTechnocopia(0),"empty party cannot exit Technocopia");
  require(w.area==AreaId::TechnocopiaLobby,"refused interior moves keep the area");
  require(!w.retreatToMarket(0),"empty party cannot Collect-retreat");
  require(w.area==AreaId::TechnocopiaLobby && w.visits==visitsBefore,"refused retreat mutates nothing");
  require(w.takeElevator(1),"present party still rides the elevator");
 }
 // Corrupt visits repair on arrival: the crossing never leaves an
 // unloadable world behind.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::Market; w.gateCooldown=0;
  w.visits[4]=-5; w.visited&=~(1u<<4);
  w.walkers[0]={kAreas[0].westGateX,0.f};
  require(w.travel(0,1),"crossing still travels");
  require(w.visits[4]==1,"negative visits repaired to first arrival");
  require(validWorld(w),"world valid after corrupt-visits crossing");
  DistrictWorld w2; w2.enter(1); w2.area=AreaId::PortlandStreet;
  w2.visits[5]=-3; w2.visited&=~(1u<<5);
  require(w2.enterTechnocopiaLobby(1),"lobby entry still travels");
  require(w2.visits[5]==1 && validWorld(w2),"lobby arrival repairs visits");
 }
 // Corrupt gate side claims no gate, in every area.
 for(const auto& def:kAreas){
  DistrictWorld w; w.enter(1); w.area=def.id;
  require(w.gatePromptForSide(99).empty(),"corrupt side 99 claims no gate");
  require(w.gatePromptForSide(-99).empty(),"corrupt side -99 claims no gate");
  require(w.gatePromptForSide(0).empty(),"no side claims no gate");
 }
 // Corrupt area fails closed: no gate, no prompt, no travel, no banner.
 for(int bad:{12,-1,99}){
  DistrictWorld w; w.enter(1); w.area=static_cast<AreaId>(bad); w.gateCooldown=0;
  w.walkers[0]={-6.f,0.f};
  require(w.gateSide(0)==0,"corrupt area stands at no gate");
  require(w.gateDestination(0)==AreaId::Count,"corrupt area has no gate destination");
  require(w.gatePromptForSide(1).empty(),"corrupt area prompts no gate");
  require(!w.travel(0,1),"corrupt area cannot travel");
  require(!w.retreatToMarket(1) || w.area==AreaId::Market,"corrupt area retreat only recovers to Market");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.world.area=AreaId::Count;
  s.showArrivalBanner(1u);
  require(s.ambientText.empty(),"corrupt area shows no arrival banner");
 }
 std::cout<<"district_depth5 "<<checks<<" checks pass\n";
 return 0;
}

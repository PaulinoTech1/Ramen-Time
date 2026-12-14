// Quality Fortress Phase 2: map navigation, behavioral (tenth area).
// Replaces the fragile static string audits for map behavior with tests
// that drive the real systems: gate travel across the whole chain, the
// lake arrival, destination-driven routing text, the lake-shallows trigger,
// and the quiet shallows after victory. Route math itself stays covered
// by world_map_tests; this suite proves a player can actually walk it.
#include <iostream>
#include <string>
#include "gameplay/session.h"
#include "gameplay/world_map.h"
using namespace ramen;
using Inputs=std::array<Input,12>;
static int failures=0;
static int checks=0;
static void require(bool ok,const std::string& msg) {
  ++checks;
  if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; }
  else std::cout<<"PASS: "<<msg<<"\n";
}
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory;
  s.world.enter(presence);
  s.world.area=area;
}
// Walk player 0 through the gate to `next`: park at the gate, release
// any held Confirm, expire the cooldown, then press Confirm to travel.
static void travelHop(DistrictWorld& w,AreaId next) {
  const auto& def=kAreas[static_cast<std::size_t>(w.area)];
  if(def.west==next) { w.walkers[0].x=def.westGateX; w.walkers[0].z=0; }
  else if(def.east==next) { w.walkers[0].x=def.eastGateX; w.walkers[0].z=0; }
  else if(def.south==next) { w.walkers[0].x=0; w.walkers[0].z=def.southGateZ; }
  else if(def.north==next) { w.walkers[0].x=0; w.walkers[0].z=def.northGateZ; }
  else { require(false,"the hop has a gate in the area definition"); return; }
  w.gateCooldown=0;
  w.step(idle(),1);
  auto go=idle(); go[0].interact=true; w.step(go,1);
  require(w.area==next,"a Confirm press at the gate travels to the next area");
  require(w.gateCooldown==15,"the hop travel re-arms the street-gate cooldown");
}
int main() {
  // The route to the tenth area exists before anyone walks it.
  {
    // Open-world gates (4607abd): the Market's south gate, Shrewsbury
    // Street, opens straight onto the lake.
    const auto r=mapRoute(AreaId::Market,AreaId::QuinsigamondLake);
    require(r.path.size()==2 && r.path[1]==AreaId::QuinsigamondLake &&
            kAreas[static_cast<std::size_t>(AreaId::Market)].south==AreaId::QuinsigamondLake,
      "the Market-to-lake route is one hop through the Market's south gate");
    require(r.distance>12.5f && r.distance<13.5f,"the lake route is 13 units");
  }
  // A player walks the whole chain, gate by gate, to the lake.
  {
    DistrictWorld w; w.enter(1);
    require(w.area==AreaId::Market,"exploration starts at the Market");
    travelHop(w,AreaId::Canal);
    require(w.area==AreaId::Canal,"first hop lands in the Canal District");
    travelHop(w,AreaId::KelleySquare);
    travelHop(w,AreaId::SouthbridgeStreet);
    travelHop(w,AreaId::QuinsigamondLake);
    require(w.area==AreaId::QuinsigamondLake,"the fourth hop lands at Quinsigamond Lake");
    require((w.visited&(1u<<9u))!=0,"the lake is marked visited on arrival");
    require(w.visits[9]==1,"the lake visit count is 1 after the first arrival");
    require(w.visits[1]>=1 && w.visits[2]>=1 && w.visits[7]>=1,
      "every area reached by travel counts its visit");
  }
  // Destination-driven routing: the map screen names the route to the lake.
  {
    DistrictWorld w; w.enter(1);
    BossProgress progress{};
    require(mapText(w,progress,AreaId::QuinsigamondLake).find("Route to Quinsigamond Lake")==std::string::npos,
      "the map hides a route to the undiscovered lake");
    w.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u;
    const std::string text=mapText(w,progress,AreaId::QuinsigamondLake);
    require(text.find("Route to Quinsigamond Lake")!=std::string::npos,
      "the map shows a route to the lake destination from the Market");
    require(text.find("Route to Quinsigamond Lake: Worcester Public Market -> Quinsigamond Lake |")!=std::string::npos,
      "the lake route names the direct hop from the Market");
  }
  // The lake-shallows trigger starts the Brine Matriarch fight.
  {
    Session s; exploreIn(s,AreaId::QuinsigamondLake,1);
    s.step(idle(),1); // clear the post-enter hold
    s.world.walkers[0].x=kLakeShallowsX; s.world.walkers[0].z=kLakeShallowsZ;
    require(s.world.nearLakeShallows(0),"the walker stands in the shallows");
    auto press=idle(); press[0].interact=true;
    s.step(press,1);
    require(!s.regionalActive() && s.shopVisit.active,
      "the first Square in the shallows steps inside, no fight");
    s.step(idle(),1);
    s.shopVisit.x[0]=0.f; s.shopVisit.z[0]=kShopVisitCounterZ;
    s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order the bowl
    require(s.regionalActive() && s.regional->id()==BossId::BrineMatriarch,
      "Square in the shallows starts the Brine Matriarch fight");
    require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)].discovered,
      "the fight marks the Matriarch discovered");
    require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)].encountered,
      "the fight marks the Matriarch encountered");
    require(bossMapArea(BossId::BrineMatriarch)==AreaId::QuinsigamondLake,
      "the Matriarch maps to Quinsigamond Lake");
  }
  // After victory the shallows are quiet: no second fight from the trigger.
  {
    Session s; exploreIn(s,AreaId::QuinsigamondLake,1);
    s.recordRegionalVictory(BossId::BrineMatriarch,1);
    require(sealCount(s.bossProgress)==1,"the Matriarch victory records the brine seal");
    s.step(idle(),1); // clear the post-enter hold
    s.world.walkers[0].x=kLakeShallowsX; s.world.walkers[0].z=kLakeShallowsZ;
    auto press=idle(); press[0].interact=true;
    s.step(press,1); s.step(idle(),1); s.step(press,1); // both presses of a challenge
    require(!s.regionalActive(),"a beaten Matriarch cannot be challenged again from the shallows");
  }
  if(failures==0) std::cout<<"qf_map_navigation checks="<<checks<<" PASS\n";
  else std::cout<<"qf_map_navigation checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}

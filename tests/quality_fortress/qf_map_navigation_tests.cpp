// Quality Fortress Phase 2: map navigation, behavioral (tenth area).
// Replaces the fragile static string audits for map behavior with tests
// that drive the real systems: gate travel across the whole chain, the
// lake arrival, destination-driven routing text, the lake-shallows trigger,
// and the quiet shallows after victory. Route math itself stays covered
// by world_map_tests; this suite proves a player can actually walk it.
#include <algorithm>
#include <array>
#include <cmath>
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
// RT-13: walk player 0 from the shop door to the counter over the shop
// room's real colliders (grid BFS, same probe as boss_shop_visit_tests),
// so the check proves a walkable route rather than a lucky lane.
static void walkToCounter(Session& s,unsigned presence=1) {
  const auto cols=s.shopVisit.colliders();
  constexpr float step=0.3f;
  constexpr int nx=46,nz=32;
  auto cellX=[&](int i){ return -6.75f+step*static_cast<float>(i); };
  auto cellZ=[&](int j){ return -4.05f+step*static_cast<float>(j); };
  auto blocked=[&](float px,float pz){
    for(int c=0;c<cols.count;c++)
      if(insideShopProp(cols.props[static_cast<std::size_t>(c)],px,pz,kShopVisitRadius)) return true;
    return false;
  };
  std::array<int,nx*nz> prev; prev.fill(-2);
  std::array<int,nx*nz> queue{}; int qh=0,qt=0;
  const int si=std::clamp(static_cast<int>((s.shopVisit.x[0]+6.75f)/step+0.5f),0,nx-1);
  const int sj=std::clamp(static_cast<int>((s.shopVisit.z[0]+4.05f)/step+0.5f),0,nz-1);
  prev[static_cast<std::size_t>(sj*nx+si)]=-1; queue[static_cast<std::size_t>(qt++)]=sj*nx+si;
  int goal=-1;
  while(qh<qt && goal<0) {
    const int cur=queue[static_cast<std::size_t>(qh++)];
    const int ci=cur%nx,cj=cur/nx;
    if(std::abs(cellX(ci))<=kShopVisitCounterHalfX && cellZ(cj)<=kShopVisitCounterZ) { goal=cur; break; }
    const int di[4]={1,-1,0,0},dj[4]={0,0,1,-1};
    for(int d=0;d<4;d++) {
      const int ni=ci+di[d],nj=cj+dj[d];
      if(ni<0||ni>=nx||nj<0||nj>=nz) continue;
      const int n=nj*nx+ni;
      if(prev[static_cast<std::size_t>(n)]!=-2) continue;
      if(blocked(cellX(ni),cellZ(nj))) { prev[static_cast<std::size_t>(n)]=-3; continue; }
      prev[static_cast<std::size_t>(n)]=cur; queue[static_cast<std::size_t>(qt++)]=n;
    }
  }
  require(goal>=0,"a walkable route to the shop counter exists");
  if(goal<0) return;
  std::array<int,nx*nz> path{}; int plen=0;
  for(int cur=goal;cur>=0;cur=prev[static_cast<std::size_t>(cur)]) path[static_cast<std::size_t>(plen++)]=cur;
  for(int pi=plen-1;pi>=0 && s.shopVisit.active && !s.shopVisit.nearCounter(0);pi--) {
    const float tx=cellX(path[static_cast<std::size_t>(pi)]%nx),tz=cellZ(path[static_cast<std::size_t>(pi)]/nx);
    for(int t=0;t<60 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++) {
      const float dx=tx-s.shopVisit.x[0],dz=tz-s.shopVisit.z[0];
      if(dx*dx+dz*dz<0.02f) break;
      auto in=idle(); in[0].x=std::clamp(dx*4.f,-1.f,1.f); in[0].z=std::clamp(dz*4.f,-1.f,1.f);
      s.step(in,presence);
    }
  }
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
    require(r.distance>kMapEdgeNorthSouth-0.01f && r.distance<kMapEdgeNorthSouth+0.01f,"the lake route is one north/south crossing (17.5 units)");
  }
  // A player walks the whole chain, gate by gate, to the lake.
  {
    DistrictWorld w; w.enter(1);
    require(w.area==AreaId::Market,"exploration starts at the Market");
    travelHop(w,AreaId::Canal);
    require(w.area==AreaId::Canal,"first hop lands in the Canal District");
    travelHop(w,AreaId::KelleySquare);
    travelHop(w,AreaId::ShrewsburyStreet); // RT-13 grid: Kelley Square's south gate, then west to the lake
    travelHop(w,AreaId::QuinsigamondLake);
    require(w.area==AreaId::QuinsigamondLake,"the fourth hop lands at Quinsigamond Lake");
    require((w.visited&(1u<<9u))!=0,"the lake is marked visited on arrival");
    require(w.visits[9]==1,"the lake visit count is 1 after the first arrival");
    require(w.visits[1]>=1 && w.visits[2]>=1 && w.visits[10]>=1,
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
    require(text.find("Route to Quinsigamond Lake: Worcester Public Ramen Market -> Quinsigamond Lake |")!=std::string::npos,
      "the lake route names the direct hop from the Market");
  }
  // The lake-shallows trigger opens the Brine Matriarch's shop (boss
  // shop entry, playtest fix 2026-12-12): the first Confirm steps inside
  // the shop with no fight, the party walks to the counter, and ordering
  // the signature bowl starts the fight. RT-13: re-pinned from the old
  // two-press challenge to this intended entry flow.
  {
    Session s; exploreIn(s,AreaId::QuinsigamondLake,1);
    s.step(idle(),1); // clear the post-enter hold
    s.world.walkers[0].x=kLakeShallowsX; s.world.walkers[0].z=kLakeShallowsZ;
    require(s.world.nearLakeShallows(0),"the walker stands in the shallows");
    auto press=idle(); press[0].interact=true;
    s.step(press,1); s.step(idle(),1);
    require(s.shopVisit.active && s.shopVisit.isBoss() && s.shopVisit.boss==BossId::BrineMatriarch,
      "the first Confirm in the shallows steps inside the Brine Matriarch's shop");
    require(!s.regionalActive(),"entering the shop starts no fight");
    walkToCounter(s);
    require(s.shopVisit.nearCounter(0),"the party can walk from the shop door to the counter");
    s.step(press,1); s.step(idle(),1);
    require(s.shopVisit.menuOpen && s.shopVisit.menuCursor==0,"Confirm at the counter opens the menu on the signature bowl");
    s.step(press,1); s.step(idle(),1);
    require(s.regionalActive() && s.regional->id()==BossId::BrineMatriarch,
      "ordering the signature bowl starts the Brine Matriarch fight");
    require(!s.shopVisit.active,"the shop visit ends as the fight begins");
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
    s.step(press,1); s.step(idle(),1); s.step(press,1); // a press, then a second (old challenge habit)
    require(!s.regionalActive(),"a beaten Matriarch cannot be challenged again from the shallows");
  }
  if(failures==0) std::cout<<"qf_map_navigation checks="<<checks<<" PASS\n";
  else std::cout<<"qf_map_navigation checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}

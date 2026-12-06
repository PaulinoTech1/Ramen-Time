// First-part traversability (Boss playtest 2026-12-05): walking
// simulations, not teleports. A driven player must be able to WALK
// from spawn to every gate disc and to the first quest's objective
// even when other present slots never move (idle virtual pads).
// Pre-fix, the tether centroid anchored on idle present slots and
// stalled the driven player short of the cross-street gate discs,
// so Portland's south gate and the Miss Ramen errand were
// unreachable with 4 or 12 slots present. Host proof covers the
// logic path only; feel remains device/Boss evidence.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true;
 s.world.enter(presence);
 s.world.area=area;
 s.refreshGateGuards(); s.world.gateCooldown=0;
}
// Walk one player toward (tx,tz); every other present slot stays
// idle. Returns true when the walker gets within r of the target.
static bool walkTo(Session& s,unsigned presence,unsigned player,float tx,float tz,float r,int ticks=3000) {
 for(int t=0;t<ticks;t++) {
  const auto& p=s.world.walkers[player];
  const float dx=tx-p.x,dz=tz-p.z;
  if(std::sqrt(dx*dx+dz*dz)<=r) return true;
  auto in=idle();
  in[player].x=std::clamp(dx/.04f,-1.f,1.f);
  in[player].z=std::clamp(dz/.04f,-1.f,1.f);
  s.step(in,presence);
 }
 const auto& p=s.world.walkers[player];
 const float dx=tx-p.x,dz=tz-p.z;
 return std::sqrt(dx*dx+dz*dz)<=r;
}
static void pressConfirm(Session& s,unsigned presence,unsigned player=0) {
 s.world.gateCooldown=0;
 auto in=idle(); in[player].interact=true; s.step(in,presence);
}
// Touch-button-shaped walk: one axis at a time, full deflection, the
// way sequential LEFT/DOWN holds deliver movement. The proportional
// walkTo above proves the logic path; this proves the same leg under
// single-axis delivery (the Southbridge device stall layer).
static bool walkAxisTo(Session& s,unsigned presence,unsigned player,float tx,float tz,float r,int ticks=4000) {
 for(int t=0;t<ticks;t++) {
  const auto& p=s.world.walkers[player];
  const float dx=tx-p.x,dz=tz-p.z;
  if(std::sqrt(dx*dx+dz*dz)<=r) return true;
  auto in=idle();
  if(std::fabs(dx)>r) in[player].x=dx>0?1.f:-1.f;
  else in[player].z=dz>0?1.f:-1.f;
  s.step(in,presence);
 }
 const auto& p=s.world.walkers[player];
 const float dx=tx-p.x,dz=tz-p.z;
 return std::sqrt(dx*dx+dz*dz)<=r;
}
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
int main() {
 // The first-quest route, walked end to end at three party sizes.
 for(unsigned presence : {1u,15u,4095u}) {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,presence);
  require(walkTo(s,presence,0,-6.f,0.f,0.9f),"Market west gate disc is walkable with idle slots present");
  pressConfirm(s,presence);
  require(s.world.area==AreaId::PortlandStreet,"west gate crossing reaches Portland Street");
  require(walkTo(s,presence,0,0.f,8.78f,0.9f),"Portland south gate disc is walkable with idle slots present");
  pressConfirm(s,presence);
  require(s.world.area==AreaId::SouthbridgeStreet,"south gate crossing reaches Southbridge Street");
  require(walkTo(s,presence,0,kMissRamenX,kMissRamenZ,1.9f),"Miss Ramen diner is walkable from the Southbridge arrival");
  require(s.missRamen.nearDiner(s.world.walkers,0),"the walk ends inside the diner trigger");
 }
 // The Southbridge arrival -> diner leg under single-axis delivery:
 // sequential full-deflection holds, solo and with idle slots present.
 for(unsigned presence : {1u,4095u}) {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,presence);
  s.world.walkers[0]={-1.2f,-7.28f}; // Portland south-gate arrival cell
  require(walkAxisTo(s,presence,0,kMissRamenX,kMissRamenZ,1.9f),"single-axis holds walk the Southbridge arrival to the diner");
  require(s.missRamen.nearDiner(s.world.walkers,0),"the single-axis walk ends inside the diner trigger");
 }
 // Every player slot can be the driven walker to the south gate.
 for(unsigned player=0;player<12;player++) {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,4095u);
  require(walkTo(s,4095u,player,0.f,8.78f,0.9f),"every slot can walk to the Portland south gate disc");
 }
 // Every street gate disc in every outdoor area is walkable from
 // the area spawn with idle slots present. Guarded gates: the disc
 // is reachable and the guard, not the walk, refuses the crossing.
 for(int a=0;a<10;a++) {
  const auto area=static_cast<AreaId>(a);
  if(area==AreaId::TechnocopiaLobby || area==AreaId::TechnocopiaResearch) continue;
  const auto& def=kAreas[static_cast<std::size_t>(a)];
  struct Gate { int side; float x; float z; };
  const Gate gates[4]={{-1,def.westGateX,0.f},{1,def.eastGateX,0.f},{-2,0.f,def.southGateZ},{2,0.f,def.northGateZ}};
  const AreaId dests[4]={def.west,def.east,def.south,def.north};
  for(int g=0;g<4;g++) {
   if(dests[g]==AreaId::Count) continue;
   HEAP_SESSION(s); exploreIn(s,area,15u);
   s.missInterior.sequenceComplete=true; // post-tour: the Recovery stay no longer holds Southbridge exits
   require(walkTo(s,15u,0,gates[g].x,gates[g].z,0.9f),"every gate disc is walkable from spawn");
   require(s.world.gateSide(0)==gates[g].side,"the walk ends inside the gate trigger");
   const BossId guard=livingGateGuard(area,gates[g].side,s.bossProgress);
   pressConfirm(s,15u);
   if(guard==BossId::Count) require(s.world.area==dests[g],"an unguarded gate crossing travels");
   else require(s.world.area==area,"a guarded gate refuses travel while its guard lives");
  }
 }
 // The tether still does its job between participants: a player
 // who has driven input anchors, so a lone runner stalls short of
 // the gate while the participant stands in the opposite half.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,15u);
  auto in=idle(); in[1].x=-1.f; in[2].x=-1.f; in[3].x=-1.f; s.step(in,15u); // P2-P4 participate once
  s.world.walkers[1]={-5.f,0.f}; s.world.walkers[2]={-5.f,0.f}; s.world.walkers[3]={-5.f,0.f};
  require(!walkTo(s,15u,0,6.f,0.f,0.9f,600),"participating teammates still anchor the tether");
  require(s.world.walkers[0].x<5.f,"the lone runner stalls short of the east gate disc");
 }
 // Drive-once-then-idle: participants who stop giving input decay
 // out of the anchor set, so the driven player reaches the gate.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,15u);
  auto in=idle(); in[1].x=-1.f; in[2].x=-1.f; in[3].x=-1.f; s.step(in,15u);
  require(walkTo(s,15u,0,0.f,8.78f,0.9f,4000),"drive-once-then-idle teammates decay out of the anchor set");
 }
 // Disconnected participant: leaves the anchor set at once.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,15u);
  auto in=idle(); in[1].x=-1.f; in[2].x=-1.f; in[3].x=-1.f; s.step(in,15u);
  for(int t=0;t<2000;t++) {
   const auto& p=s.world.walkers[0];
   if(std::sqrt(p.x*p.x+(8.78f-p.z)*(8.78f-p.z))<=0.9f) break;
   auto step=idle(); step[1].connected=false; step[2].connected=false; step[3].connected=false;
   step[0].x=std::clamp(-p.x/.04f,-1.f,1.f); step[0].z=std::clamp((8.78f-p.z)/.04f,-1.f,1.f);
   s.step(step,15u);
  }
  require(s.world.gateSide(0)==-2,"a disconnected participant stops anchoring at once");
 }
 // Guidance names the next hop at every route stage, and the ground
 // arrow points at that same hop (one derivation, two surfaces).
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1u);
  float wx=0.f,wz=0.f;
  require(has(s.explorationGoal(),"west gate"),"Market guidance names the west gate hop");
  require(s.wayfindingWaypoint(wx,wz) && std::fabs(wx-kAreas[static_cast<std::size_t>(AreaId::Market)].westGateX)<0.01f && std::fabs(wz)<0.01f,"Market arrow points at the west gate the guidance names");
  s.world.area=AreaId::PortlandStreet; s.refreshGateGuards();
  require(has(s.explorationGoal(),"south gate"),"Portland guidance names the south gate hop");
  require(s.wayfindingWaypoint(wx,wz) && std::fabs(wx)<0.01f && std::fabs(wz-kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)].southGateZ)<0.01f,"Portland arrow points at the south gate the guidance names");
  s.world.area=AreaId::SouthbridgeStreet; s.refreshGateGuards();
  require(has(s.explorationGoal(),"lunch car diner"),"Southbridge guidance names the diner objective");
  require(s.wayfindingWaypoint(wx,wz) && std::fabs(wx-kMissRamenX)<0.01f && std::fabs(wz-kMissRamenZ)<0.01f,"Southbridge arrow points at the diner the guidance names");
  // Return leg: the Rail-guarded east gate is not the way home;
  // text says Collect, so the arrow shows no walkable hop from
  // Southbridge (first walking hop unguarded, return still Collect)
  // or from Portland (first hop itself guarded).
  s.missInterior.sequenceComplete=true;
  s.refreshGateGuards();
  require(!s.wayfindingWaypoint(wx,wz),"return arrow does not point north from Southbridge while guidance names Collect");
  require(has(s.explorationGoal(),"Collect"),"Southbridge return guidance names Collect");
  s.world.area=AreaId::PortlandStreet; s.refreshGateGuards();
  require(!s.wayfindingWaypoint(wx,wz),"return arrow does not route into the Rail-guarded gate");
  require(has(s.explorationGoal(),"Collect"),"return guidance names Collect");
 }
 std::cout<<"traversability checks "<<checks<<"\n";
 return 0;
}

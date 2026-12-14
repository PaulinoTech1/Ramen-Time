// Playability fixes from Boss's 2026-12-08 playtest (defects 1-9):
// Technocopia recovery, deliberate boss challenge, facade door,
// prop collision, regional arena camera, gate legibility.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/material_kit.h"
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
static void pressInteract(Session& s,unsigned presence=1) {
 auto in=idle(); in[0].interact=true; s.step(in,presence);
}
static void releaseInteract(Session& s,unsigned presence=1) { s.step(idle(),presence); }
int main() {
 // 1. Technocopia: Collect retreat always recovers; exit spawns at the door.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::TechnocopiaLobby;
  require(w.retreatToMarket(1),"Collect retreat works from the Technocopia lobby");
  require(w.area==AreaId::Market,"retreat lands in the Market");
  DistrictWorld w2; w2.enter(1); w2.area=AreaId::TechnocopiaResearch;
  require(w2.retreatToMarket(1),"Collect retreat works from floor 6");
  DistrictWorld w3; w3.enter(1); w3.area=AreaId::TechnocopiaLobby;
  require(w3.exitTechnocopia(1),"lobby exit works");
  const auto& p=w3.walkers[0];
  require(std::abs(p.x-kTechnocopiaEntranceX)<3.f && p.z<0.f,"exit spawns by the Technocopia door, not the rail platform");
  require(!w3.nearRailPlatform(0),"exit spawn is outside the Rail Conductor trigger");
 }
 // 2+5a. Boss challenge is deliberate (interior flow 2026-12-12):
 // first Confirm steps inside, ordering at the counter starts.
 // Rail Conductor (pet-the-cat accident) and Chalk Comb (too easy to start).
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet);
  s.world.walkers[0]={kRailPlatformX,kRailPlatformZ};
  pressInteract(s);
  require(!s.regionalActive() && s.shopVisit.active,"first Confirm at the rail platform steps inside, no fight");
  require(has(s.ambientText,"counter"),"entry explains the counter order");
  releaseInteract(s);
  s.shopVisit.x[0]=0.f; s.shopVisit.z[0]=kShopVisitCounterZ;
  pressInteract(s); releaseInteract(s); pressInteract(s);
  require(s.regionalActive(),"ordering at the counter starts the Rail Conductor fight");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.world.walkers[0]={kGeometryHallX,kGeometryHallZ};
  pressInteract(s);
  require(!s.regionalActive() && s.shopVisit.active,"first Confirm at the geometry hall steps inside, no Chalk Comb");
  releaseInteract(s);
  s.shopVisit.x[0]=0.f; s.shopVisit.z[0]=kShopVisitCounterZ;
  pressInteract(s); releaseInteract(s); pressInteract(s);
  require(s.regionalActive(),"ordering at the counter starts the Chalk Comb fight");
 }
 // 3. Facade door reads as a door: a tall ground-level door slab at the
 // centre bay, distinct from the window rhythm.
 {
  const Model m=buildBrickFacade(7,3,BrickVariant::AgeLight,163);
  bool door=false;
  for(const auto& part:m.parts) {
   float minX=1e9f,maxX=-1e9f,minY=1e9f,maxY=-1e9f;
   for(const auto& v:part.mesh.vertices) {
    minX=std::min(minX,v.x); maxX=std::max(maxX,v.x);
    minY=std::min(minY,v.y); maxY=std::max(maxY,v.y);
   }
   const float cx=(minX+maxX)/2.f;
   if(std::abs(cx)<0.6f && minY<0.15f && (maxY-minY)>1.3f && (maxX-minX)<1.1f) door=true;
  }
  require(door,"brick facade centre bay is a ground-level door, not a window");
 }
 // 4. Prop collision: the Common fountain and a Canal boss house are solid.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::WorcesterCommon; w.gateCooldown=0;
  w.walkers[0]={0.f,2.2f};
  for(int t=0;t<120;t++) { auto in=idle(); in[0].z=-1.f; w.step(in,1); }
  const float d=std::sqrt(w.walkers[0].x*w.walkers[0].x+w.walkers[0].z*w.walkers[0].z);
  require(d>1.1f,"player cannot walk through the Burnside Fountain");
 }
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::Canal; w.gateCooldown=0;
  w.walkers[0]={kPressureHouseX,kPressureHouseZ+2.2f};
  for(int t=0;t<120;t++) { auto in=idle(); in[0].z=-1.f; w.step(in,1); }
  const float dx=w.walkers[0].x-kPressureHouseX,dz=w.walkers[0].z-kPressureHouseZ;
  require(std::sqrt(dx*dx+dz*dz)>0.55f,"player cannot walk through the Canal pressure house");
 }
 // 4b. Solid props never pin a player (playable path 2026-12-09): holding
 // the stick toward a point past any prop, from any of 16 approach
 // directions, gets the player around it. The old slide assist nudged
 // a fixed side per slot and pinned a diagonal walker against the
 // Kelley Square library stacks forever.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::KelleySquare; w.gateCooldown=0;
  w.walkers[0]={3.27f,-2.28f};
  for(int t=0;t<200;t++) { auto in=idle(); in[0].x=-1.f; in[0].z=-1.f; w.step(in,1); }
  require(w.walkers[0].z< -4.f,"a diagonal push past the Kelley Square library stacks slides around them");
 }
 {
  auto blocked=[](AreaId area,float x,float z,const PropCollider* except) {
   for(const auto& c:kPropColliders) if(&c!=except && c.area==area && std::hypot(x-c.x,z-c.z)<c.r+0.32f+0.3f) return true;
   return false;
  };
  int cases=0;
  for(const auto& c:kPropColliders) {
   for(int k=0;k<16;k++) {
    const float a=static_cast<float>(k)*0.39269908f;
    const float ux=std::cos(a),uz=std::sin(a);
    const float sx=c.x+2.f*ux,sz=c.z+2.f*uz,gx=c.x-2.5f*ux,gz=c.z-2.5f*uz;
    if(std::abs(sx)>6.8f || std::abs(sz)>9.f || std::abs(gx)>6.8f || std::abs(gz)>9.f) continue; // walk bounds
    if(blocked(c.area,sx,sz,&c) || blocked(c.area,gx,gz,&c)) continue;                       // another prop in the way
    // Deep water is a correct block, not a prop pin: a goal inside a
    // pond rect (Elm Park WooBox approach 4) can never be reached.
    bool inWater=false; for(const auto& r:kDeepWaterRects) if(r.area==c.area && (insideWaterRect(r,sx,sz,0.32f) || insideWaterRect(r,gx,gz,0.32f))) inWater=true;
    if(inWater) continue;
    // the straight line must not cross a neighbouring prop either
    bool clear=true; for(int s=1;s<10;s++) { const float f=static_cast<float>(s)/10.f; if(blocked(c.area,sx+(gx-sx)*f,sz+(gz-sz)*f,&c)) clear=false; }
    if(!clear) continue;
    // A sealed facade cluster (Miss Ramen diner + entrance posts +
    // menu board, Living Worcester) has no walker-width gap between
    // discs: heading through the building is a correct block, not a
    // single-prop pin. The sweep pins single props; facade
    // traversability around the ends is covered by human_path_audit.
    bool sealedCluster=false;
    for(const auto& o:kPropColliders) if(&o!=&c && o.area==c.area &&
      std::hypot(c.x-o.x,c.z-o.z)<c.r+o.r+0.64f) sealedCluster=true;
    if(sealedCluster) continue;
    DistrictWorld w; w.enter(1); w.area=c.area; w.gateCooldown=0; w.walkers[0]={sx,sz};
    for(int t=0;t<400 && std::hypot(w.walkers[0].x-gx,w.walkers[0].z-gz)>0.3f;t++) {
     auto in=idle(); const float dx=gx-w.walkers[0].x,dz=gz-w.walkers[0].z,n=std::hypot(dx,dz);
     in[0].x=dx/n; in[0].z=dz/n; w.step(in,1);
    }
    ++cases;
    if(std::hypot(w.walkers[0].x-gx,w.walkers[0].z-gz)>0.3f) {
     std::cerr<<"pinned at "<<c.name<<" approach "<<k<<": ("<<w.walkers[0].x<<","<<w.walkers[0].z<<")\n";
     require(false,"a player heading past a solid prop always gets around it");
    }
   }
  }
  require(cases>=200,"the prop sweep covers at least 200 approaches");
 }
 // 4c. Winning the Golden Chicken after a lost opening completes the
 // opening (human_path_audit, 2026-12-09). Both retries after a loss
 // ("Cross: retry" on the results screen and "Challenge the Golden
 // Chicken again" at the counter) call startHungryFight, a Rematch run.
 // The win used to leave openingVictory clear, so the objective stayed
 // on Recovery ("challenge the Golden Chicken again") forever and never
 // pointed at the seals.
 {
  HEAP_SESSION(s);
  s.opening=MarketOpening::afterOrder();
  s.progress.beginRun(RunKind::Opening); s.progress.result=RunResult::Defeat; s.progress.defeats=1; s.progress.genoGreeted=true;
  s.missRamen.sequenceComplete=true; s.missInterior.sequenceComplete=true;
  require(s.objectiveState().phase==Session::ObjectivePhase::Recovery,"a lost opening with the errand done is the Recovery phase");
  s.startHungryFight(1);
  require(s.progress.kind==RunKind::Rematch,"the post-loss retry is a Rematch run");
  s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true;
  s.step(idle(),1);
  require(s.progress.result==RunResult::Victory,"the retry is won");
  require(s.progress.openingVictory,"winning the retry completes the opening");
  require(s.objectiveState().phase==Session::ObjectivePhase::NextSeal && s.objectiveState().seal==BossId::KettleWarden,"the objective moves on to the first seal");
  CampaignProgress restored;
  require(loadProgress(saveProgress(s.progress),restored) && restored.openingVictory,"the completed opening survives a save and load");
 }
 // 5b. Regional arena camera: exploration pan must not warp the arena.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  for(int t=0;t<5;t++) s.step(idle(),1);
  require(s.startRegionalFight(BossId::Glassbeak,1),"Glassbeak fight starts");
  for(int t=0;t<5;t++) s.step(idle(),1);
  const auto f=s.camera.frame();
  require(std::abs(f.panX)<1.5f && std::abs(f.panZ)<1.5f,"regional arena camera is centred on the arena, not the exploration trigger");
 }
 // 6+7. Gate legibility: approaching a tour-locked gate explains the lock
 // before the player is inside the trigger disc.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true;
  // West gate at x=-6; stand 2.2 east of it, outside the trigger disc.
  s.world.walkers[0]={-3.8f,0.f};
  const std::string lines=s.gatePromptLines(1);
  require(has(lines,"#812"),"approaching the locked Southbridge gate explains the errand lock");
 }
 std::cout<<"playability_fixes: "<<checks<<" checks passed\n";
 return 0;
}

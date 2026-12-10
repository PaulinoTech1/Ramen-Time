// Arena depth pass 4: displacement into shop furniture.
// Audit: 19 boss shops, differentials, counter solidity, safe
// ground, spawn pads 1/4/12, grab/clamp. Depth 3 cleared spawn
// pads at encounter construction, but three later displacements
// bypassed shop collision and embedded players in furniture,
// where the started-inside rule then let them stay:
//  1. The encounter grab throw (7 grabbing bosses) landed after
//     Arena::step's shop resolve; 188 of 1824 pad/direction
//     landings across 19 shops ended inside a solid prop.
//  2. Arena-mechanics wind/current push ran after the arena
//     step with no resolve, shoving players into props.
//  3. A mid-fight joiner was placed on the raw pad, re-embedding
//     the 18 pads depth 3 cleared at construction.
// Recorded, not changed: boss spawn (0,-2) overlaps differential
// footprints in 3 shops (boss blocked by counter only, by
// design); 9 supply piles sit inside differential props in 4
// shops but stay refill-reachable within 1.25; people collision
// stays a recorded Boss call.
#include "gameplay/session.h"
#include "gameplay/arena_mechanics.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
using namespace ramen;
static int checks=0;
void require(bool ok,const char* what){ ++checks; if(!ok){ std::cerr<<"FAIL: "<<what<<"\n"; std::abort(); } }
static bool clearOfProps(BossId id,float x,float z){
 const auto cols=bossShopColliders(id);
 for(int i=0;i<cols.count;i++)
  if(insideShopProp(cols.props[static_cast<std::size_t>(i)],x,z,0.32f)) return false;
 return true;
}
static std::array<Input,12> idle(unsigned mask){
 std::array<Input,12> in{};
 for(unsigned i=0;i<12;i++) if((mask&(1u<<i))!=0) in[i].connected=true;
 return in;
}
int main(){
 // Denominator: every shop, every pad, grab landings cleared by
 // the same clear the encounter now applies, in bounds.
 const float dirs[8][2]={{1,0},{-1,0},{0,1},{0,-1},
  {.7071f,.7071f},{.7071f,-.7071f},{-.7071f,.7071f},{-.7071f,-.7071f}};
 int landings=0;
 for(int bi=0;bi<kBossCount;bi++){
  const BossId id=static_cast<BossId>(bi);
  const float hw=id==BossId::GoldenChicken?kMarketPlayerHalfWidth:7.f;
  for(int p=0;p<12;p++) for(const auto& d:dirs){
   float x=Arena::pad(p),z=Arena::padZ(p);
   clearBossShopSpawn(id,x,z,0.32f,hw);
   float lx=std::clamp(x+d[0]*4.f,-hw,hw),lz=std::clamp(z+d[1]*4.f,-4.5f,5.f);
   clearBossShopSpawn(id,lx,lz,0.32f,hw); // grab-landing clear
   ++landings;
   require(std::abs(lx)<=hw && lz>=-4.5f && lz<=5.f,"grab landing in bounds");
   require(clearOfProps(id,lx,lz),"grab landing clear of solid shop props");
  }
  // Counter solidity: boss blocked by counter, never kitchen.
  float bx=0.f,bz=-3.4f;
  resolveBossShopCollision(id,0.f,-3.4f,bx,bz,0.55f,true);
  require(bz>=-3.83f-0.001f || bz<-4.6f,"boss counter face respected");
 }
 require(landings==19*12*8,"1824 grab landings audited");

 // Production grab: Chimney Draft throws the player into the
 // counter footprint; the landing must end clear, at the face.
 {
  ChimneyRoosterEncounter e{BossId::ChimneyRooster,1u};
  auto& p=e.arena.players[0];
  p.x=0.f; p.z=-0.5f; p.health=100; p.present=true;
  e.boss.state=BossState::Execute;
  e.boss.attack=ChimneyAttack::ChimneyDraft;
  e.boss.elapsed=44; e.boss.timer=90;
  e.boss.draftX=0.f; e.boss.draftZ=-0.5f;
  e.boss.directionX=0.f; e.boss.directionZ=-1.f;
  e.step(idle(1u));
  require((p.events&8192u)!=0,"grab throw fired");
  require(clearOfProps(BossId::ChimneyRooster,p.x,p.z),
          "grabbed player does not land inside the counter");
  require(p.z>=-3.83f-0.001f,"grabbed player stops at the counter face");
 }

 // Production wind: flue draft pushes a player standing at a
 // flue stack's edge; the push must block on entry, not embed.
 {
  Arena a;
  a.combatJuiceEnabled=true;
  a.shopCollisionEnabled=true;
  a.shopBossId=BossId::ChimneyRooster;
  a.ticks=185; // north-band draft active, wind +x
  auto& p=a.players[0];
  p.present=true; p.connected=true; p.health=100;
  p.x=-4.53f; p.z=-2.8f; // just west of the (-3.8,-2.8) stack
  require(clearOfProps(BossId::ChimneyRooster,p.x,p.z),"wind start clear");
  stepArenaMechanics(BossId::ChimneyRooster,a,1u);
  require(clearOfProps(BossId::ChimneyRooster,p.x,p.z),
          "wind push does not embed the player in a flue stack");
 }

 // Production join: slot 5 (pad -4.5,2.0) joins a Census fight
 // mid-fight; the pad sits inside a queue rail, joiner must not.
 {
  auto s=std::make_unique<Session>();
  s->opening.stage=OpeningStage::Fight;
  s->progress.openingVictory=true;
  s->progress.result=RunResult::Victory;
  s->world.enter(1u);
  require(s->startRegionalFight(BossId::CensusHen,1u),"census fight starts solo");
  for(int t=0;t<30;t++) s->step(idle(1u),1u);
  s->step(idle(1u|(1u<<4)),1u|(1u<<4));
  const auto& joiner=s->regional->arena().players[4];
  require(joiner.present,"mid-fight joiner present");
  require(clearOfProps(BossId::CensusHen,joiner.x,joiner.z),
          "mid-fight joiner does not spawn inside a queue rail");
 }
 std::cout<<"arena_depth4: "<<checks<<" checks PASS\n";
}

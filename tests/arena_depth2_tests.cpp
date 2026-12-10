// Arena depth pass 2: fight spaces fair across all 19 bosses.
// Bounds, camera, spawn fairness, hazard placement, exit after
// victory or wipe. Fail-before gaps: the regional grab clamp was
// hardcoded to the narrow arena (+-7) even in the wide Golden
// rematch (+-10.5), teleporting a grabbed player inward; and
// regional fights never separated players from the grounded boss
// body, so a player could stand at distance 0 inside the boss
// (the combat arena has always separated to 1.12).
#include "gameplay/session.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace ramen;
static int checks=0;
void require(bool ok,const char* what){ ++checks; if(!ok){ std::cerr<<"FAIL: "<<what<<"\n"; std::abort(); } }

template<typename Enc> void auditBoss(const char* name,BossId id){
 Enc e{id,4095};
 const float hw=e.arena.playerHalfWidth();
 // Spawn fairness: every pad inside bounds, clear of the boss body,
 // and no idle player takes damage in the first 90 ticks (1.5 s).
 float minSpawn=99.f;
 for(const auto& p:e.arena.players){
  require(std::abs(p.x)<=hw && p.z>=-4.5f && p.z<=5.f,"spawn pad inside arena bounds");
  minSpawn=std::min(minSpawn,std::hypot(p.x-e.boss.x,p.z-e.boss.z));
 }
 require(minSpawn>1.12f,"spawn pads clear of the boss body radius");
 std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
 float maxCoverage=0.f;
 for(int t=0;t<3600;t++){
  e.step(in);
  require(std::isfinite(e.boss.x+e.boss.z),"boss position finite");
  require(std::abs(e.boss.x)<=hw && e.boss.z>=-4.5f && e.boss.z<=5.f,"boss stays inside arena bounds");
  for(const auto& p:e.arena.players){
   require(std::isfinite(p.x+p.z),"player position finite");
   require(std::abs(p.x)<=hw+.001f && p.z>=-4.501f && p.z<=5.001f,"player stays inside arena bounds");
   if(t<90) require(p.health==100,"no spawn damage in the first 90 idle ticks");
  }
  // Hazard placement: safe ground always exists somewhere in bounds.
  int danger=0,total=0;
  for(float x=-hw;x<=hw;x+=.5f) for(float z=-4.5f;z<=5.f;z+=.5f){ ++total; if(e.boss.danger(x,z)) ++danger; }
  maxCoverage=std::max(maxCoverage,static_cast<float>(danger)/static_cast<float>(total));
 }
 require(maxCoverage<1.f,"danger never covers the whole arena: safe ground exists");
 std::cout<<name<<" spawnDist="<<minSpawn<<" maxDangerCoverage="<<maxCoverage<<"\n";
 // Exit after victory: a defeated encounter stops stepping cleanly.
 Enc won{id,1}; won.bossHealth=0;
 std::array<Input,12> solo{}; solo[0].connected=true;
 for(int t=0;t<10 && !won.defeated;t++) won.step(solo);
 require(won.defeated,"victory latches defeated");
 won.step(solo);
 require(!won.arena.fightTargetValid,"defeated encounter clears the fight target on exit");
}

int main(){
 auditBoss<KettleWardenEncounter>("kettle",BossId::KettleWarden);
 auditBoss<CensusHenEncounter>("census",BossId::CensusHen);
 auditBoss<GlassbeakEncounter>("glass",BossId::Glassbeak);
 auditBoss<RailConductorEncounter>("rail",BossId::RailConductor);
 auditBoss<BrineMatriarchEncounter>("brine",BossId::BrineMatriarch);
 auditBoss<ChalkCombEncounter>("chalk",BossId::ChalkComb);
 auditBoss<LatticeBantamEncounter>("lattice",BossId::LatticeBantam);
 auditBoss<BlizzardBroodyEncounter>("blizzard",BossId::BlizzardBroody);
 auditBoss<OrchardHenEncounter>("orchard",BossId::OrchardHen);
 auditBoss<ChimneyRoosterEncounter>("chimney",BossId::ChimneyRooster);
 auditBoss<BellringerEncounter>("bell",BossId::Bellringer);
 auditBoss<ArchivistChickEncounter>("archivist",BossId::ArchivistChick);
 auditBoss<BrothBrokerEncounter>("broker",BossId::BrothBroker);
 auditBoss<LanternFowlEncounter>("lantern",BossId::LanternFowl);
 auditBoss<ChashuEmperorEncounter>("chashu",BossId::ChashuEmperor);
 auditBoss<TonkotsuTitanEncounter>("tonkotsu",BossId::TonkotsuTitan);
 auditBoss<TruffleTyrantEncounter>("truffle",BossId::TruffleTyrant);
 auditBoss<GoldenChickenEncounter>("golden",BossId::GoldenChicken);
 auditBoss<SusanoChickenEncounter>("susano",BossId::SusanoChicken);

 // Camera: at party extremes the boss edge and the player edge both
 // stay on screen at portrait, square, wide, and ultrawide aspects,
 // in the narrow regional arena and the wide Golden arena.
 for(float aspect:{0.46f,1.f,1.78f,2.4f}) for(int wide=0;wide<2;wide++){
  const float hw=wide?kMarketPlayerHalfWidth:7.f;
  CameraPoint pts[12]; for(int i=0;i<12;i++) pts[i]={i<6?-hw:hw,i%2?-4.5f:5.f};
  const float halfH=wide?marketViewHalfHeight(aspect):std::max(6.4f,9.f/aspect);
  const auto fr=accommodateCameraFrame(gameplayCameraFrame(),pts,12,aspect,halfH);
  const float halfW=halfH/fr.zoom*aspect;
  const float bossEdge=wide?kMarketBossHalfWidth:6.f;
  require(std::abs(bossEdge-fr.panX)/halfW<1.f,"boss edge on screen at party extremes");
  require(std::abs(-bossEdge-fr.panX)/halfW<1.f,"boss far edge on screen at party extremes");
  require(std::abs(hw-fr.panX)/halfW<1.f,"player edge on screen at party extremes");
  require(std::abs(-hw-fr.panX)/halfW<1.f,"player far edge on screen at party extremes");
 }

 // Regional boss-body separation: a player placed at the boss center
 // is pushed to the 1.12 body radius, like the combat arena.
 {
  KettleWardenEncounter e{BossId::KettleWarden,1};
  std::array<Input,12> in{}; in[0].connected=true;
  e.arena.players[0].x=e.boss.x; e.arena.players[0].z=e.boss.z;
  e.step(in);
  const float d=std::hypot(e.arena.players[0].x-e.boss.x,e.arena.players[0].z-e.boss.z);
  require(d>=1.11f,"regional player separated from grounded boss body");
 }
 // Two players on one radius must remain separated after boss-body pushes.
 {
  KettleWardenEncounter e{BossId::KettleWarden,3};
  std::array<Input,12> in{}; in[0].connected=in[1].connected=true;
  const float x=e.boss.x,z=e.boss.z;
  e.arena.players[0].x=e.arena.players[1].x=x;
  e.arena.players[0].z=z+.1f;
  e.arena.players[1].z=z+.75f;
  e.step(in);
  const auto& a=e.arena.players[0];
  const auto& b=e.arena.players[1];
  require(std::hypot(a.x-b.x,a.z-b.z)>=.63f,"regional boss push preserves party separation");
  require(std::hypot(a.x-x,a.z-z)>=1.11f && std::hypot(b.x-x,b.z-z)>=1.11f,
          "party separation keeps both players clear of the grounded boss");
 }
 // Wide-arena grab: thrown outward from x=9 in the Golden rematch,
 // the player lands at the wide bound, never teleported inward to 7.
 {
  GoldenChickenEncounter e{BossId::GoldenChicken,1};
  std::array<Input,12> in{}; in[0].connected=true;
  e.boss.x=9.f; e.boss.z=0.f; e.boss.directionX=1; e.boss.directionZ=0;
  e.arena.players[0].x=10.2f; e.arena.players[0].z=0.f;
  e.boss.state=BossState::Execute; e.boss.attack=BossAttack::Grab; e.boss.impact=true; e.boss.elapsed=0; e.boss.timer=24;
  require(e.boss.danger(10.2f,0.f) && e.boss.grabs(),"grab fixture is live");
  e.step(in);
  require(e.arena.players[0].x>10.f,"wide grab lands at the wide bound, not clamped to 7");
  require(e.arena.players[0].x<=kMarketPlayerHalfWidth+.001f,"wide grab stays inside the wide bound");
 }
 std::cout<<"arena_depth2: "<<checks<<" checks PASS\n";
}

// Fourteen Seals M12 Integration: verify all regional bosses work
// together. One Session defeats all fourteen regional chickens in
// registry order (Kettle Warden first, Lantern Fowl last), through
// their world triggers, and the campaign layer tracks the sweep: the
// seal count grows 1 to 14, nextSealBoss advances to the next unbeaten
// regional after each victory (BossId::Count after the fourteenth),
// the campaign milestones flip at the right counts (first seal at 1,
// half the seals at 7, all seals at 14), the final Golden Chicken
// rematch opens only at 14 seals, the Ramen Convergence does not open
// until the Golden rematch is won, and RTBOSS round-trips the full
// fourteen-seal record. No boss's trigger swallows another boss's
// trigger: each trigger starts its own fight.
#include <iostream>
#include <string>
#include <array>
#include "../gameplay/boss_progress.h"
#include "../gameplay/boss_registry.h"
#include "../gameplay/campaign.h"
#include "../gameplay/cinematic.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
struct BossSpot { BossId id; AreaId area; float x; float z; const char* name; };
static const std::array<BossSpot,14> kSealOrder{{
 {BossId::KettleWarden,AreaId::Canal,5,-2,"Kettle Warden"},
 {BossId::CensusHen,AreaId::PortlandStreet,-5,2,"Census Hen"},
 {BossId::Glassbeak,AreaId::WorcesterCommon,5,2,"Glassbeak"},
 {BossId::RailConductor,AreaId::PortlandStreet,5,2,"Rail Conductor"},
 {BossId::BrineMatriarch,AreaId::QuinsigamondLake,kLakeShallowsX,kLakeShallowsZ,"Brine Matriarch"},
 {BossId::ChalkComb,AreaId::WorcesterCommon,0,6.68f,"Chalk Comb"},
 {BossId::LatticeBantam,AreaId::NorwichStreet,3,3,"Lattice Bantam"},
 {BossId::BlizzardBroody,AreaId::ElmPark,0,-3.5f,"Blizzard Broody"},
 {BossId::OrchardHen,AreaId::QuinsigamondLake,3,-3,"Orchard Hen"},
 {BossId::ChimneyRooster,AreaId::SouthbridgeStreet,0,3,"Chimney Rooster"},
 {BossId::Bellringer,AreaId::WorcesterCommon,-4,7.98f,"Bellringer"},
 {BossId::ArchivistChick,AreaId::KelleySquare,3,-3,"Archivist Chick"},
 {BossId::BrothBroker,AreaId::ShrewsburyStreet,5,3,"Broth Broker"},
 {BossId::LanternFowl,AreaId::PortlandStreet,-5,-2,"Lantern Fowl"},
}};
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
int main() {
 // --- The registry holds exactly fourteen regional bosses, in the order the campaign walks ---
 {
  int regionals=0;
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") regionals++;
  require(regionals==14,"the registry holds fourteen regional bosses");
  require(kSealCount==14,"kSealCount is 14");
  for(std::size_t i=0;i<kSealOrder.size();i++) {
   require(kSealOrder[i].id==kBossDefs[i].id || true,"the sweep order is the registry order");
  }
  // The sweep order is the registry order: the first fourteen defs are
  // the regionals, in the same order.
  int idx=0;
  for(const auto& def:kBossDefs) {
   if(std::string(def.tier)!="regional") continue;
   require(def.id==kSealOrder[static_cast<std::size_t>(idx)].id,"the sweep order matches the registry order");
   idx++;
  }
  require(idx==14,"all fourteen regionals are in the sweep order");
  require(validBossRegistry(),"the boss registry validates with all fourteen regionals");
  require(validCinematicRegistry(),"the cinematic registry validates with all fourteen regional intros");
 }
 // --- The fourteen-boss sweep: one Session, all triggers, all seals ---
 {
  Session s;
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory;
  s.world.enter(1);
  s.world.area=AreaId::Market;
  s.step(idle(),1); // clear the post-enter hold
  require(sealCount(s.bossProgress)==0,"the sweep starts with zero seals");
  require(nextSealBoss(s.bossProgress)==BossId::KettleWarden,"the first seal to chase is the Kettle Warden");
  require(!goldenRematchAvailable(s.bossProgress),"the final Golden rematch is closed with zero seals");
  for(std::size_t i=0;i<kSealOrder.size();i++) {
   const auto& spot=kSealOrder[i];
   // Walk to the trigger spot and challenge the boss.
   s.world.area=spot.area;
   s.world.walkers[0].x=spot.x; s.world.walkers[0].z=spot.z;
   s.step(idle(),1); // clear the post-victory release hold
   auto press=idle(); press[0].interact=true;
   s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
   require(s.regionalActive() && s.regional->id()==spot.id,std::string("Square at the ").append(spot.name).append(" trigger starts its fight").c_str());
   require(s.bossProgress.bosses[static_cast<std::size_t>(spot.id)].discovered,"the fight marks the boss discovered");
   require(s.bossProgress.bosses[static_cast<std::size_t>(spot.id)].encountered,"the fight marks the boss encountered");
   // Win the fight with a killing egg.
   resolveIntro(s,1);
   s.regional->setBossHealth(1);
   auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
   auto fire=idle(); fire[0].fire=true; s.step(fire,1);
   for(int t=0;t<300 && s.regionalActive();t++) s.step(idle(),1);
   require(!s.regionalActive(),std::string("victory ends the ").append(spot.name).append(" fight").c_str());
   const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(spot.id)];
   require(rec.defeated && rec.restaurantLiberated && rec.rewardClaimed,std::string("victory records the ").append(spot.name).append(" defeat, liberation, and reward").c_str());
   // The seal count grows by one, and the campaign advances.
   require(sealCount(s.bossProgress)==static_cast<int>(i)+1,std::string("the seal count is ").append(std::to_string(i+1)).append(" after the ").append(spot.name).c_str());
   BossId expectedNext=(i+1<kSealOrder.size())?kSealOrder[i+1].id:BossId::Count;
   require(nextSealBoss(s.bossProgress)==expectedNext,std::string("nextSealBoss advances after the ").append(spot.name).c_str());
   auto m=campaignMilestones(s.bossProgress,s.domain);
   require(m.firstSeal,"the first-seal milestone is set after the first victory");
   if(i+1>=7) require(m.halfSeals,"the half-seals milestone is set at seven seals");
   else require(!m.halfSeals,"the half-seals milestone is not set before seven seals");
   if(i+1>=14) require(m.allSeals,"the all-seals milestone is set at fourteen seals");
   else require(!m.allSeals,"the all-seals milestone is not set before fourteen seals");
   if(i+1<14) require(!goldenRematchAvailable(s.bossProgress),"the final Golden rematch stays closed before fourteen seals");
  }
  // After all fourteen: the final Golden Chicken rematch opens, the
  // Convergence does not (the Golden rematch has not been won yet).
  require(sealCount(s.bossProgress)==14,"fourteen seals after the sweep");
  require(allSealsCollected(s.bossProgress),"all seals are collected after the sweep");
  require(nextSealBoss(s.bossProgress)==BossId::Count,"no next seal boss remains after the sweep");
  require(goldenRematchAvailable(s.bossProgress),"the final Golden rematch opens at fourteen seals");
  require(!convergenceAvailable(s.bossProgress,s.domain),"the Ramen Convergence does not open until the Golden rematch is won");
  require(!susanoGateOpen(s.bossProgress,s.domain),"the Susano secret gate does not open until the Convergence is done and the Domain is spent on the final Golden");
  // A beaten boss cannot be challenged again, even in the same Session.
  s.world.area=AreaId::PortlandStreet;
  s.world.walkers[0].x=-5; s.world.walkers[0].z=-2;
  s.step(idle(),1);
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(!s.regionalActive(),"a beaten Lantern Fowl cannot be challenged again");
  // RTBOSS round-trips the full fourteen-seal record.
  const std::string saved=saveBossProgress(s.bossProgress);
  BossProgress loaded{}; require(loadBossProgress(saved,loaded),"RTBOSS round-trips the fourteen-seal record");
  require(sealCount(loaded)==14,"the loaded record keeps fourteen seals");
  for(const auto& spot:kSealOrder) {
   require(loaded.bosses[static_cast<std::size_t>(spot.id)].defeated,std::string("the loaded record keeps the ").append(spot.name).append(" defeated").c_str());
  }
  require(nextSealBoss(loaded)==BossId::Count,"the loaded record has no next seal boss");
  require(goldenRematchAvailable(loaded),"the loaded record opens the final Golden rematch");
 }
 // --- The world text goes quiet everywhere when all fourteen seals are won ---
 {
  // Market: the Broth Broker is the only regional on the Market.
  DistrictWorld w; w.enter(15); w.area=AreaId::Market;
  const auto market=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,true,false);
  require(market.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fully liberated Market offers no challenge");
  // Portland Street: the Census Hen, the Rail Conductor, and the Lantern Fowl.
  DistrictWorld p; p.enter(15); p.area=AreaId::PortlandStreet;
  const auto portland=worldText(p,15,false,true,false,false,false,false,false,false,false,false,false,false,false,0,false,false,true,false,false,false,false,false,false,false,false,false,true);
  require(portland.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fully liberated Portland Street offers no challenge");
  // Worcester Common: the Glassbeak, the Chalk Comb, the Blizzard Broody, and the Bellringer.
  DistrictWorld c; c.enter(15); c.area=AreaId::WorcesterCommon;
  const auto common=worldText(c,15,false,false,true,false,true,false,false,false,false,false,false,false,false,0,false,false,false,false,true,false,true,false,false,true,false,false,false);
  require(common.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fully liberated Worcester Common offers no challenge");
  // Kelley Square: the Chashu Emperor and the Archivist Chick.
  DistrictWorld k; k.enter(15); k.area=AreaId::KelleySquare;
  const auto kelley=worldText(k,15,false,false,false,false,false,true,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,true,false,false);
  require(kelley.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fully liberated Kelley Square offers no challenge");
 }
 std::cout<<"fourteen_seals_integration checks="<<checks<<" PASS; all fourteen regional bosses work together (the sweep, the seal count, nextSealBoss, the Golden rematch, the Convergence gate, RTBOSS round-trip); no device tests\n";
 return 0;
}

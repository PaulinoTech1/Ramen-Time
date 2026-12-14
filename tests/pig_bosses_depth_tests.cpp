// Optional pig bosses depth (autonomous run 2026-12-09): the three
// pigs (Chashu Emperor, Tonkotsu Titan, Truffle Tyrant) as endgame
// content. Optional must read optional before the player commits:
// the prompt and the order arm name the house challenge as optional
// with no seal at stake, without leaking name/shop/bowl before
// discovery (C2). The seal path never targets a pig and a pig
// victory moves no seal. Every pig venue serves as a liberated
// neighborhood shop after defeat, shut before. Outro lines promise
// only rewards that exist. Balance pins from archetype play: a 4P
// aggressive party finishes each pig; solo passive never does but
// deals real damage (PR #59 band edges measurable on main).
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/boss_shops.h"
#include "../gameplay/ramen_shops.h"
#include "../gameplay/boss_counterplay.h"
#include "../gameplay/boss_dialogue.h"
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
using namespace ramen;
using Inputs=std::array<Input,12>;
static bool has(const std::string& s,const char* sub){return s.find(sub)!=std::string::npos;}

namespace {
// Minimal archetype policies (aggressive / passive), human cadence,
// reading boss position the way a player sees it.
struct Policy{
 bool aggressive; std::mt19937 rng; Input held{}; int decisionTick{-100};
 Policy(bool agg,std::uint32_t seed):aggressive(agg),rng(seed){}
 Input frame(const Session& s,int i,int tick){
  if(tick-decisionTick<5) return held;
  decisionTick=tick; Input in{}; in.connected=true;
  if(!s.regional.has_value()){held=in;return held;}
  const auto& a=s.regional->arena(); const auto& p=a.players[std::size_t(i)];
  const float px=p.x,pz=p.z,bx=s.regional->bossX(),bz=s.regional->bossZ();
  const float dx=bx-px,dz=bz-pz,dist=std::hypot(dx,dz);
  const float ux=dist>0.01f?dx/dist:1.f,uz=dist>0.01f?dz/dist:0.f;
  auto moveToward=[&](float tx,float tz,float sp){const float ddx=tx-px,ddz=tz-pz,d=std::hypot(ddx,ddz);if(d>0.3f){in.x=ddx/d*sp;in.z=ddz/d*sp;}};
  std::uniform_real_distribution<float> err(-0.06f,0.06f); const float e=err(rng);
  in.aimX=ux-uz*e; in.aimZ=uz+ux*e;
  const bool tele=s.regional->bossState()==int(BossState::Telegraph)||s.regional->bossState()==int(BossState::Execute);
  if(aggressive){
   if(p.inventory==0){
    int best=-1; float bd=1e9f; const int piles=a.wideArena?Arena::kSupplyCount:8;
    for(int k=0;k<piles;k++){const float d=std::hypot(Arena::supplyX(k)-px,Arena::supplyZ(k)-pz);if(d<bd){bd=d;best=k;}}
    if(best>=0) moveToward(Arena::supplyX(best),Arena::supplyZ(best),1.f);
    if(a.nearSupply(px,pz)) in.collect=true;
   }else{
    if(dist>2.6f) moveToward(bx,bz,1.f); else {in.x=-uz*0.4f;in.z=ux*0.4f;}
    in.fire=(tick%10==0);
    if(tele&&dist<2.f&&(rng()%3u)==0) in.dodge=true;
   }
  }else{
   if(dist<6.f) moveToward(px-ux*3.f,pz-uz*3.f,0.6f);
   if(p.inventory>0&&(rng()%6u)==0) in.fire=true;
   if(p.inventory==0&&(rng()%4u)==0){
    int best=-1; float bd=1e9f; const int piles=a.wideArena?Arena::kSupplyCount:8;
    for(int k=0;k<piles;k++){const float d=std::hypot(Arena::supplyX(k)-px,Arena::supplyZ(k)-pz);if(d<bd){bd=d;best=k;}}
    if(best>=0) moveToward(Arena::supplyX(best),Arena::supplyZ(best),1.f);
    if(a.nearSupply(px,pz)) in.collect=true;
   }
  }
  held=in; return held;
 }
};
struct FightOut{bool win=false;int bossMax=0,bossHp=0,ticks=0;};
FightOut runFight(BossId boss,bool aggressive,unsigned presence,std::uint32_t seed){
 auto s=std::make_unique<Session>(); s->setSoloOptions(false,false);
 s->opening.stage=OpeningStage::Fight; s->progress.openingVictory=true;
 s->progress.result=RunResult::Victory; s->world.enter(presence);
 require(s->startRegionalFight(boss,presence),"pig fight starts");
 s->regionalCinematicDoneThisFight=true;
 std::array<Policy,12> pol{Policy(aggressive,seed),Policy(aggressive,seed+1),Policy(aggressive,seed+2),Policy(aggressive,seed+3),Policy(aggressive,seed+4),Policy(aggressive,seed+5),Policy(aggressive,seed+6),Policy(aggressive,seed+7),Policy(aggressive,seed+8),Policy(aggressive,seed+9),Policy(aggressive,seed+10),Policy(aggressive,seed+11)};
 FightOut r; r.bossMax=s->regional->bossHealth(); r.bossHp=r.bossMax;
 for(int t=0;t<7200;t++){
  Inputs in{}; for(int i=0;i<12;i++) if(presence&(1u<<i)) in[std::size_t(i)]=pol[std::size_t(i)].frame(*s,i,t);
  s->step(in,presence); r.ticks++;
  if(!s->regional.has_value()){r.win=s->bossProgress.bosses[std::size_t(boss)].defeated;if(r.win)r.bossHp=0;break;}
  r.bossHp=s->regional->bossHealth();
 }
 return r;
}
} // namespace

int main(){
 const BossId pigs[3]={BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant};
 const AreaId venues[3]={AreaId::KelleySquare,AreaId::Canal,AreaId::WorcesterCommon};
 const float vx[3]={kPorkHouseX,kBrothLabX,kTruffleHouseX};
 const float vz[3]={kPorkHouseZ,kBrothLabZ,kTruffleHouseZ};

 // --- Optional reads optional, before commitment, C2-safe ---
 for(int p=0;p<3;p++){
  const auto& spec=bossShopSpec(pigs[p]);
  const std::string promptUndisc=bossShopPromptLine(pigs[p],false);
  require(has(promptUndisc,"optional"),"undiscovered pig prompt states the challenge is optional");
  require(has(promptUndisc,"no seal"),"undiscovered pig prompt states no seal is at stake");
  require(!has(promptUndisc,spec.shopName)&&!has(promptUndisc,spec.signatureBowl)&&!has(promptUndisc,spec.chefName),
          "undiscovered pig prompt leaks no shop, bowl, or chef");
  const std::string armUndisc=bossShopOrderArmLine(pigs[p],false);
  require(has(armUndisc,"optional")&&has(armUndisc,"no seal"),"undiscovered pig arm line states optional, no seal");
  require(!has(armUndisc,spec.shopName)&&!has(armUndisc,spec.signatureBowl),
          "undiscovered pig arm line leaks no shop or bowl");
  const std::string promptDisc=bossShopPromptLine(pigs[p],true);
  require(has(promptDisc,"optional")&&has(promptDisc,"no seal"),"discovered pig prompt states optional, no seal");
  const std::string armDisc=bossShopOrderArmLine(pigs[p],true);
  require(has(armDisc,"optional")&&has(armDisc,"no seal"),"discovered pig arm line states optional, no seal");
  require(has(armDisc,"walk out the south door"),"pig counter menu keeps the walk-out exit");
 }
 // Regional seal bosses never read optional.
 for(int b=0;b<kRegionalChickenCount;b++){
  const auto id=static_cast<BossId>(b);
  require(!has(bossShopPromptLine(id,false),"optional"),"regional prompt never says optional");
  require(!has(bossShopPromptLine(id,true),"optional"),"discovered regional prompt never says optional");
  require(!has(bossShopOrderArmLine(id,true),"optional"),"regional arm line never says optional");
 }

 // --- The seal path never targets a pig; pig wins move no seal ---
 {
  auto s=std::make_unique<Session>();
  s->opening.stage=OpeningStage::Fight; s->progress.openingVictory=true;
  s->progress.result=RunResult::Victory; s->world.enter(1);
  for(int seals=0;seals<=kSealCount;seals++){
   for(int b=0;b<kRegionalChickenCount;b++)
    s->bossProgress.bosses[std::size_t(b)].defeated=b<seals;
   const auto o=s->objectiveState();
   require(o.seal!=pigs[0]&&o.seal!=pigs[1]&&o.seal!=pigs[2],
           "objective never targets a pig at any seal count");
   require(sealCount(s->bossProgress)==seals,"seal count tracks regionals only");
   for(auto pig:pigs) s->bossProgress.bosses[std::size_t(pig)].defeated=true;
   require(sealCount(s->bossProgress)==seals,"defeating every pig moves no seal");
   for(auto pig:pigs) s->bossProgress.bosses[std::size_t(pig)].defeated=false;
  }
  // Victory banner: no seal, gate named (each guarding pig). RT-13 grid:
  // the Truffle Tyrant guards no gate, so its banner is not pinned here
  // (reported to Boss).
  for(auto pig:pigs){
   if(pig==BossId::TruffleTyrant) continue;
   s->bossProgress.bosses[std::size_t(pig)].defeated=true;
   const std::string banner=s->victoryBannerText(pig,false,false);
   require(has(banner,"No seal"),"pig victory banner states no seal");
   require(has(banner,"gate"),"pig victory banner names the opened gate");
   s->bossProgress.bosses[std::size_t(pig)].defeated=false;
  }
 }

 // --- Every pig venue serves after defeat, shut before ---
 for(int p=0;p<3;p++){
  BossProgress locked;
  require(openShopAt(venues[p],vx[p],vz[p],locked)==nullptr,
          "pig venue shop stays shut while the pig lives");
  BossProgress beaten;
  beaten.bosses[std::size_t(pigs[p])].defeated=true;
  const auto* shop=openShopAt(venues[p],vx[p],vz[p],beaten);
  require(shop!=nullptr,"pig venue serves as a liberated shop after defeat");
  require(std::string(shop->chefName)==bossShopSpec(pigs[p]).chefName,
          "liberated pig shop keeps the boss shop chef");
  require(std::string(shop->shopName)==bossShopSpec(pigs[p]).shopName,
          "liberated pig shop keeps the boss shop name");
  require(shop->healAmount>=35&&shop->healAmount<=50,"liberated pig shop heals a bounded amount");
  require(has(shop->chefLine,shop->chefName),"liberated pig chef line names the chef");
 }

 // --- Outro lines promise only rewards that exist ---
 {
  // The Truffle Mayu is the signature bowl ordered to start the
  // fight, not an ingredient grant; the outro must not promise it
  // as a take-home reward no system grants.
  require(ingredientById("truffle_mayu")==nullptr,"no truffle_mayu ingredient exists to grant");
  const std::string truffleOutro=bossOutroFor(BossId::TruffleTyrant,PartyView{});
  require(!has(truffleOutro,"Take the Truffle Mayu"),"truffle outro promises no ungranted item");
  require(ingredientById("emperor_chashu")!=nullptr,"emperor chashu ingredient exists for the chashu outro");
 }

 // --- Counterplay cards and telegraph floor for all three pigs ---
 for(auto pig:pigs){
  const char* card=bossCounterplayCardText(pig);
  require(card!=nullptr&&*card,"pig counterplay card exists");
  const auto* def=bossDef(pig);
  require(def!=nullptr&&std::string(def->tier)=="pig"&&!def->requiredForCampaign,
          "pig registry tier is optional");
  int rows=0;
  for(const auto& a:kAttackDefs){
   if(std::string(a.ownerBossId)!=def->idStr) continue;
   rows++;
   require(a.telegraphTicks>=30,"pig attack telegraph is at least half a second");
  }
  require(rows==3,"pig has three registry attacks");
 }

 // --- Archetype balance edges (PR #59 band, measurable on main) ---
 for(int p=0;p<3;p++){
  const auto party=runFight(pigs[p],true,15u,1000u+std::uint32_t(p*101));
  require(party.win,"4P aggressive party finishes the pig");
  const auto passive=runFight(pigs[p],false,1u,1000u+std::uint32_t(p*101));
  require(!passive.win,"solo passive never finishes the pig");
  require(passive.bossMax-passive.bossHp>=passive.bossMax*15/100,
          "solo passive still deals at least 15 percent");
 }

 std::cout<<"pig_bosses_depth checks="<<checks<<" PASS\n";
 return 0;
}

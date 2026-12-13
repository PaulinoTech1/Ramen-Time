// Boss depth pass 4: bosses as chefs, party-true every beat.
// Pins the gaps found on main: the 17 routing branches overwrote
// the fight-start banner, so intro/memory/party-intro lines never
// showed in a normal order; wipe, sparring-rematch, and attempt-
// memory lines addressed one cook to a party; a repeat Golden
// rematch replayed the fourteen-seals intro; a Susano sparring win
// replayed the first-victory outro and never showed the chef line
// authored for that surface. Solo lines stay byte-identical.
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/boss_counterplay.h"
#include "gameplay/boss_dialogue.h"
#include "gameplay/boss_shops.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const std::string& f) { return s.find(f)!=std::string::npos; }
static unsigned maskForCount(int n) { return n>=12?4095u:((1u<<n)-1u); }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.progress.defeats=1;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
static void grantSeals(Session& s) {
 for(int i=0;i<kBossCount;i++) {
  const auto id=static_cast<BossId>(i);
  if(bossDef(id)->seal[0]=='\0') continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.victoryCount=1;
 }
}
int main() {
 // 1. Party wipe/rematch/memory for all 19: distinct, rendered,
 //    speaker-prefixed, solo byte-identical.
 {
  std::set<std::string> wipes,rematches,memories,flavors;
  int flavorCount=0;
  for(int i=0;i<kBossCount;i++) {
   const auto id=static_cast<BossId>(i);
   const std::string name=bossDef(id)->displayName;
   require(bossWipeFor(id,makePartyView(1u))==bossWipeLine(id),"solo wipe byte-identical");
   require(bossRematchFor(id,makePartyView(1u))==bossRematchLine(id),"solo rematch byte-identical");
   require(bossMemoryFor(id,2,makePartyView(1u))==bossMemoryLine(id,2),"solo memory byte-identical");
   require(bossMemoryFor(id,0,makePartyView(0xFu)).empty(),"no party memory before any defeat");
   for(int n:{2,4,12}) {
    const auto view=makePartyView(maskForCount(n));
    const std::string wipe=bossWipeFor(id,view);
    const std::string rematch=bossRematchFor(id,view);
    const std::string memory=bossMemoryFor(id,2,view);
    for(const auto* line:{&wipe,&rematch,&memory}) {
     require(!has(*line,"{"),"no unrendered party token");
     require(line->rfind(name+": ",0)==0,"party beat speaks in the boss voice");
     require(!has(*line,"\xE2\x80\x94"),"no em dash in party beats");
     require(!has(*line,", cook."),"party beat never addresses one cook");
     require(!has(*line,", cook?"),"party beat never asks one cook");
    }
    require(wipe!=bossWipeLine(id),"party wipe differs from solo");
    require(rematch!=bossRematchLine(id),"party rematch differs from solo");
    require(memory!=bossMemoryLine(id,2),"party memory differs from solo");
    require(has(memory,"Attempt 3."),"party memory keeps the attempt count");
    if(n==4) { wipes.insert(wipe); rematches.insert(rematch); memories.insert(memory); }
   }
   const std::string flavor=bossEntryFlavor(id);
   if(id==BossId::GoldenChicken || id==BossId::SusanoChicken) {
    require(flavor.empty(),"Golden/Susano have no routing flavor");
   } else {
    ++flavorCount;
    require(flavor.size()>20,"entry flavor authored");
    require(flavors.insert(flavor).second,"entry flavor distinct per boss");
   }
  }
  require(flavorCount==17,"17 entry flavors, one per routed boss");
  require(static_cast<int>(wipes.size())==kBossCount,"party wipes distinct per boss");
  require(static_cast<int>(rematches.size())==kBossCount,"party rematches distinct per boss");
  require(static_cast<int>(memories.size())==kBossCount,"party memories distinct per boss");
  require(bossWipeFor(BossId::Count,makePartyView(0xFu)).empty(),"party wipe empty out of range");
  require(bossRematchFor(BossId::Count,makePartyView(0xFu)).empty(),"party rematch empty out of range");
  require(bossMemoryFor(BossId::Count,2,makePartyView(0xFu)).empty(),"party memory empty out of range");
  require(std::string(bossEntryFlavor(BossId::Count)).empty(),"flavor empty out of range");
 }
 // 2. Counterplay cards agree with the phase lines they teach.
 {
  const std::string golden=bossCounterplayCardText(BossId::GoldenChicken);
  require(has(golden,"poison"),"Golden card names phase 3 poison");
  require(has(golden,"pulses twice"),"Golden card names the enrage second pulse");
  const std::string susano=bossCounterplayCardText(BossId::SusanoChicken);
  require(has(susano,"punish the predictable repeats"),"Susano card agrees with the stage 3 line");
 }
 // 3. Routing wiring: a party order at the counter shows the party
 //    intro, the entry flavor, and the accepted order, in that
 //    order. Solo shows the solo intro.
 for(unsigned presence:{1u,0xFu}) {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,presence);
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   s.world.walkers[i].x=5.f; s.world.walkers[i].z=-2.f;
  }
  s.step(idle(),presence);
  auto press=idle(); press[0].interact=true;
  s.step(press,presence); // step inside
  require(s.shopVisit.active && !s.regionalActive(),"entry steps inside, no fight yet");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++) {
   auto walk=idle(); walk[0].z=-1.f; walk[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f); s.step(walk,presence);
  }
  s.step(idle(),presence); s.step(press,presence); // open the counter menu
  s.step(idle(),presence); s.step(press,presence); // order the signature bowl
  require(s.regionalActive(),"the ordered fight starts");
  const std::string intro=bossIntroFor(BossId::KettleWarden,makePartyView(presence));
  require(has(s.ambientText,intro),"fight-start banner carries the intro");
  require(has(s.ambientText,bossEntryFlavor(BossId::KettleWarden)),"fight-start banner keeps the entry flavor");
  require(has(s.ambientText,"Chef Marco sets down the Canal Miso-Tonkotsu"),"fight-start banner keeps the accepted order");
  require(s.ambientText.find(intro)<s.ambientText.find(bossEntryFlavor(BossId::KettleWarden)),"intro reads before the flavor");
 }
 // 4. Retry wiring: after a wipe, re-ordering shows the party
 //    memory line, not the flavor alone.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,0xFu);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  r.discovered=true; r.encountered=true; r.defeatCount=2;
  require(s.startRegionalFight(BossId::KettleWarden,0xFu),"the retry fight starts");
  require(has(s.ambientText,bossMemoryFor(BossId::KettleWarden,2,makePartyView(0xFu))),"retry banner carries the party memory line");
  require(!has(s.ambientText,bossIntroFor(BossId::KettleWarden,makePartyView(0xFu))),"memory replaces the intro on retry");
  s.regionalWipeRetry=BossId::KettleWarden;
  const std::string line=s.regionalWipeRetryLine(0xFu);
  require(has(line,"The party fell to The Kettle Warden."),"party wipe clause leads");
  require(has(line,bossWipeFor(BossId::KettleWarden,makePartyView(0xFu))),"wipe offer carries the party wipe line");
 }
 // 5. Sparring wiring: a party rematch opens with the party
 //    rematch line.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,0xFu);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.victoryCount=1;
  require(s.startOpenWorldRematch(BossId::Glassbeak,0xFu),"the party sparring rematch starts");
  require(has(s.ambientText,bossRematchFor(BossId::Glassbeak,makePartyView(0xFu))),"sparring opens with the party rematch line");
 }
 // 6. Golden repeat: once the rematch is won, ordering again opens
 //    with the rematch line, not the fourteen-seals intro.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,0xFu);
  grantSeals(s);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.victoryCount=1; r.defeatCount=3;
  require(s.startGoldenRematch(0xFu),"the repeat Golden rematch starts");
  require(has(s.ambientText,bossRematchFor(BossId::GoldenChicken,makePartyView(0xFu))),"repeat Golden order opens with the rematch line");
  require(!has(s.ambientText,"fourteen seals"),"repeat Golden order drops the first-rematch intro");
 }
 // 7. Susano sparring victory closes with the chef reaction, not
 //    the first-victory outro replay.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,1u);
  grantSeals(s);
  s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
  s.bossProgress.susanoDefeated=true;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::SusanoChicken)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.victoryCount=1;
  require(s.startOpenWorldRematch(BossId::SusanoChicken,1u),"the Susano sparring rematch starts");
  s.regional->setBossHealth(1);
  int t=0;
  for(;t<900 && s.regionalActive();t++) {
   s.regional->setBossPos(0,-2);
   auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
   auto in=idle();
   bool eggActive=false;
   for(const auto& e:s.regional->arena().eggs) if(e.active) eggActive=true;
   if(s.regional->bossHeight()<=1.3f && !eggActive) in[0].fire=true;
   s.step(in,1u);
  }
  require(!s.regionalActive(),"the Susano sparring fight ends");
  require(has(s.ambientText,bossChefReactionLine(BossId::SusanoChicken)),"sparring win closes with the chef reaction");
  require(!has(s.ambientText,bossOutroLine(BossId::SusanoChicken)),"sparring win does not replay the first-victory outro");
 }
 std::cout<<"boss_depth4: "<<checks<<" checks pass\n";
 return 0;
}

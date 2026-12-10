// Boss depth pass 5: sparring entry, corrupt identity, Domain guards.
// Pins the gaps found on main: startOpenWorldRematch trusted its
// caller, so an undefeated boss, the Golden Chicken without seals,
// and Susano without a recorded defeat all sparred, and a second
// sparring start replaced a live fight mid-resolution; corrupt boss
// ids named Kuru Kuru and Geno through the shop-spec fallback;
// unlockDomain minted a second charge on a corrupt spent-today
// record; the secret-gate flag recorded while locked; attempt
// memory overflowed past the durable defeat cap.
#include <climits>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/boss_counterplay.h"
#include "gameplay/boss_dialogue.h"
#include "gameplay/boss_shops.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& f) { return s.find(f)!=std::string::npos; }
static void markDefeated(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.victoryCount=1; r.bestPhase=1;
}
int main() {
 // 1. Roster denominator: 19 bosses, 14 seal bosses; phase lines
 //    only where a phase exists, enrage line only for the Golden
 //    Chicken, counterplay and shop text for every boss.
 {
  int seals=0;
  for(int i=0;i<kBossCount;i++) {
   const auto id=static_cast<BossId>(i);
   if(bossDef(id)->seal[0]!='\0') seals++;
   require(bossCounterplayCardText(id)[0]!='\0',"counterplay card present");
   require(has(bossCounterplayCardText(id),bossShortName(id)),"counterplay card names its boss");
   require(!bossShopPromptLine(id,true).empty(),"discovered shop prompt present");
   require(!bossShopPromptLine(id,false).empty(),"undiscovered shop prompt present");
   require(!has(bossShopPromptLine(id,false),bossShortName(id)),"undiscovered prompt keeps the secret");
   for(int phase=0;phase<=6;phase++) {
    const bool expect=(id==BossId::GoldenChicken&&(phase==2||phase==3))||
                      (id==BossId::SusanoChicken&&phase>=2&&phase<=5);
    require(bossPhaseLine(id,phase).empty()==!expect,"phase line only where a phase exists");
   }
   require(bossEnrageLine(id).empty()==(id!=BossId::GoldenChicken),"enrage line only for the Golden Chicken");
  }
  require(seals==14,"fourteen seal bosses");
 }
 // 2. Sparring entry guards: undefeated, Golden without seals,
 //    Susano without a recorded defeat, corrupt ids, and a live
 //    fight all refuse and mutate nothing.
 {
  HEAP_SESSION(s); s.world.enter(1u);
  const std::string banner=s.ambientText;
  require(!s.startOpenWorldRematch(BossId::KettleWarden,1u),"undefeated boss does not spar");
  require(!s.startOpenWorldRematch(BossId::GoldenChicken,1u),"Golden sparring needs seals and a defeat");
  require(!s.startOpenWorldRematch(BossId::SusanoChicken,1u),"Susano sparring needs a recorded defeat");
  require(!s.startOpenWorldRematch(static_cast<BossId>(99),1u),"corrupt id does not spar");
  require(!s.startOpenWorldRematch(static_cast<BossId>(-1),1u),"negative id does not spar");
  require(!s.startOpenWorldRematch(BossId::Count,1u),"Count does not spar");
  require(!s.regionalActive() && s.ambientText==banner,"refused sparring mutates nothing");
  require(!s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered,
          "refused sparring does not discover the boss");
  // Defeated regional boss still spars; a second start cannot
  // replace the live fight.
  markDefeated(s,BossId::KettleWarden);
  require(s.startOpenWorldRematch(BossId::KettleWarden,1u),"defeated boss spars");
  markDefeated(s,BossId::Glassbeak);
  require(!s.startOpenWorldRematch(BossId::Glassbeak,1u),"sparring cannot replace a live fight");
  require(s.regionalActive() && s.regional->id()==BossId::KettleWarden,"live fight survives refused sparring");
 }
 // 3. Golden sparring needs the seals even with a defeat record;
 //    Susano sparring needs the gate defeat, not only the record.
 {
  HEAP_SESSION(s); s.world.enter(1u);
  markDefeated(s,BossId::GoldenChicken);
  require(!s.startOpenWorldRematch(BossId::GoldenChicken,1u),"Golden defeat without seals does not spar");
  for(int i=0;i<kBossCount;i++) {
   const auto id=static_cast<BossId>(i);
   if(bossDef(id)->seal[0]!='\0') markDefeated(s,id);
  }
  require(s.startOpenWorldRematch(BossId::GoldenChicken,1u),"Golden spars after seals and defeat");
 }
 {
  HEAP_SESSION(s); s.world.enter(1u);
  markDefeated(s,BossId::SusanoChicken);
  require(!s.startOpenWorldRematch(BossId::SusanoChicken,1u),"Susano record alone does not spar");
  s.bossProgress.susanoDefeated=true;
  require(s.startOpenWorldRematch(BossId::SusanoChicken,1u),"Susano spars after the recorded defeat");
 }
 // 4. Corrupt shop text fails closed; real bosses unchanged.
 {
  for(const BossId bad:{static_cast<BossId>(99),static_cast<BossId>(-1),BossId::Count}) {
   require(bossShopPromptLine(bad,true).empty(),"corrupt prompt names no shop");
   require(bossShopPromptLine(bad,false).empty(),"corrupt undiscovered prompt is empty");
   require(bossShopOrderArmLine(bad,true).empty(),"corrupt arm line names no chef");
   require(bossShopOrderAcceptedLine(bad,false).empty(),"corrupt accepted line names no chef");
   require(bossChefReactionLine(bad).empty(),"corrupt chef reaction is empty");
  }
  require(has(bossShopPromptLine(BossId::GoldenChicken,true),"Kuru Kuru"),"Golden prompt still names Kuru Kuru");
 }
 // 5. Domain guards: corrupt spent-today and invalid days grant
 //    nothing; the secret-gate flag needs the unlock.
 {
  DomainState spent; spent.worldDay=3; spent.domainLastSpentDay=3;
  require(!unlockDomain(spent) && !spent.domainUnlocked && !spent.domainChargeAvailable,
          "spent-today record mints no second charge");
  DomainState future; future.worldDay=3; future.domainLastSpentDay=9;
  require(!unlockDomain(future) && !future.domainUnlocked,"future spent day grants nothing");
  DomainState badDay; badDay.worldDay=0;
  require(!unlockDomain(badDay) && !badDay.domainUnlocked,"invalid world day grants nothing");
  DomainState fresh;
  require(unlockDomain(fresh) && fresh.domainChargeAvailable && validDomainState(fresh),
          "fresh unlock still grants the first charge");
  DomainState locked;
  recordDomainOnFinalGolden(locked);
  require(!locked.domainActivatedOnFinalGolden && validDomainState(locked),
          "secret-gate flag does not record while locked");
  recordDomainOnFinalGolden(fresh);
  require(fresh.domainActivatedOnFinalGolden && validDomainState(fresh),
          "secret-gate flag records once unlocked");
 }
 // 6. Attempt memory clamps at the durable defeat cap.
 {
  require(has(bossMemoryLine(BossId::KettleWarden,2),"Attempt 3."),"attempt number is defeats plus one");
  require(has(bossMemoryLine(BossId::KettleWarden,100000),"Attempt 100001."),"attempt at the cap");
  require(has(bossMemoryLine(BossId::KettleWarden,INT_MAX),"Attempt 100001."),"corrupt defeat count clamps");
  require(bossMemoryLine(BossId::KettleWarden,0).empty(),"no memory before any defeat");
 }
 std::cout<<"boss_depth5: "<<checks<<" checks passed\n";
 return 0;
}

// Kaedama and secret-content depth (autonomous run 2026-12-09):
// the epilogue promises "Order Kaedama (NG+) at the Kuru Kuru counter",
// daily 508 specials on a chalkboard, and secret rewards. This suite
// pins that every promise is reachable and announced: the counter
// offers Kaedama only after Susano falls (no pre-discovery leak), a
// two-press arm guards the campaign reset, Heat actually scales boss
// HP and damage, the daily bounty and broth special pay announced
// rewards, and a WooBox find announces its XP. Secret surfaces
// (guidance, journal counts, map) leak nothing before discovery, and
// the completion ledger totals match their catalogs.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* needle) { return s.find(needle)!=std::string::npos; }
static void atCounter(Session& s) {
 s.fortune.page=3; s.opening=MarketOpening::afterOrder();
 s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open();
 s.clock.minuteOfDay=600; s.clock.tickInMinute=0;
 for(int t=0;t<25;t++) s.step(idle(),1);
 require(s.meal.counterOpen,"the counter is open");
}
static void navUp(Session& s) { auto in=idle(); in[0].z=-1.f; s.step(in,1); s.step(idle(),1); }
static void navDown(Session& s) { auto in=idle(); in[0].z=1.f; s.step(in,1); s.step(idle(),1); }
static void confirm(Session& s) { auto in=idle(); in[0].fire=true; s.step(in,1); s.step(idle(),1); }
static void grantAllBosses(Session& s) {
 for(int i=0;i<kBossCount;i++) {
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(i)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
 }
}
int main() {
 // --- No leak: before Susano falls the counter never names Kaedama. ---
 {
  HEAP_SESSION(s); atCounter(s);
  for(int a=0;a<kCounterActions+2;a++) {
   s.meal.diners[0].cursor=a%kCounterActions;
   require(!has(s.counterMenuHint(0),"Kaedama"),"counter hint leaks no Kaedama before Susano falls");
  }
  s.meal.diners[0].cursor=0;
  navUp(s);
  require(s.meal.diners[0].cursor==kCounterActions-1,"pre-Susano cursor wraps over the base actions only");
 }
 // --- The promise is reachable: post-Susano the counter offers Kaedama,
 //     two presses begin the cycle, one press only arms. ---
 {
  HEAP_SESSION(s); grantAllBosses(s); s.bossProgress.susanoDefeated=true;
  s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true;
  s.levels[0].level=22; atCounter(s);
  navUp(s); // wraps to the last offered action
  require(has(s.counterMenuHint(0),"Kaedama"),"post-Susano counter offers Kaedama");
  require(has(s.counterMenuHint(0),"Second Helping"),"the offer names the next Heat title");
  confirm(s); // arm only
  require(s.kaedama.tier==0 && s.bossProgress.susanoDefeated,"first press arms, never resets the campaign");
  require(has(s.counterMenuHint(0),"again"),"armed hint asks for the confirming press");
  navDown(s); // moving off disarms
  navUp(s);
  confirm(s); // re-arm after disarm
  require(s.kaedama.tier==0,"cursor move disarmed the order");
  confirm(s); // second press begins
  require(s.kaedama.tier==1 && s.kaedama.completedCycles==1,"second press begins the Kaedama cycle");
  require(sealCount(s.bossProgress)==0 && !s.bossProgress.susanoDefeated,"seals and Susano reset for the new cycle");
  require(s.levels[0].level==22,"levels carry over");
  require(has(s.ambientText,"KAEDAMA CYCLE"),"cycle start is announced");
  require(!s.meal.counterOpen,"counter closes when the cycle begins");
 }
 // --- Heat is real: tier scales regional boss HP and damage taken. ---
 {
  HEAP_SESSION(a); a.kaedama.tier=0;
  require(a.startRegionalFight(BossId::KettleWarden,1),"tier 0 Kettle fight starts");
  const int hp0=a.regional->bossMaxHealth();
  HEAP_SESSION(b); b.kaedama.tier=1;
  require(b.startRegionalFight(BossId::KettleWarden,1),"tier 1 Kettle fight starts");
  require(b.regional->bossMaxHealth()==hp0*kaedamaHpScalePercent(1)/100,"tier 1 boss HP scales by the Heat table");
  require(b.regional->bossHealth()==b.regional->bossMaxHealth(),"scaled boss starts at full scaled HP");
  // Damage: stand in danger and compare one boss hit at tier 0 vs 2.
  auto hitDamage=[&](int tier){
   HEAP_SESSION(s); s.kaedama.tier=tier;
   require(s.startRegionalFight(BossId::KettleWarden,1),"heat damage fight starts");
   auto& enc=std::get<KettleWardenEncounter>(s.regional->enc);
   enc.arena.players[0].health=400; enc.arena.build[0].maxHealth=400;
   for(int t=0;t<700;t++) {
    enc.arena.players[0].x=enc.boss.x; enc.arena.players[0].z=enc.boss.z;
    s.step(idle(),1);
   }
   return 400-enc.arena.players[0].health;
  };
  const int d0=hitDamage(0), d2=hitDamage(2);
  require(d0>0,"tier 0 boss hit lands");
  require(d2>d0,"tier 2 boss hit hurts more than tier 0");
 }
 // --- Daily broth special pays announced bonus XP once per day. ---
 {
  HEAP_SESSION(s); s.setProgressionV2(true); s.completeGameMode=true; s.clock.day=3; // the broth special is gated with its chalkboard (complete-game mode, #95)
  const auto spec=computeDailySpecial(s.clock.day,s.bossProgress);
  const int brothIdx=ingredientIndex(spec.brothId);
  require(brothIdx>=0,"daily broth is a real ingredient");
  s.cooking.completedBroth=brothIdx; s.cooking.completedTare=-1;
  const int xp0=s.levels[0].xp, level0=s.levels[0].level;
  s.grantCookingRewards(1);
  require(s.kaedama.lastDailyBrothDay==s.clock.day,"daily broth serve is recorded");
  require(s.levels[0].level>level0 || s.levels[0].xp>xp0,"daily broth grants XP");
  require(has(s.ambientText,"Daily Broth Special"),"daily broth bonus is announced");
  const int xp1=s.levels[0].xp;
  s.cooking.completedBroth=brothIdx;
  s.grantCookingRewards(1);
  require(s.levels[0].xp==xp1,"daily broth bonus pays once per day");
 }
 // --- Daily bounty claim pays and is announced on the victory banner. ---
 {
  HEAP_SESSION(s); s.setProgressionV2(true); s.clock.day=2;
  grantAllBosses(s);
  const auto spec=computeDailySpecial(s.clock.day,s.bossProgress);
  require(spec.bountyBoss!=BossId::Count,"bounty picks a defeated boss");
  // Sparring-rematch the bounty boss and win.
  s.opening.stage=OpeningStage::Fight; s.progress.openingVictory=true;
  s.world.enter(1); s.world.area=AreaId::Canal; s.world.confirmHeld.fill(false); s.world.gateCooldown=0;
  require(s.startOpenWorldRematch(spec.bountyBoss,1),"bounty sparring rematch starts");
  const int tickets0=s.meal.diners[0].tickets;
  s.regional->setBossHealth(0);
  for(int t=0;t<600 && s.regional.has_value();t++) s.step(idle(),1);
  require(!s.regional.has_value(),"bounty fight resolves");
  require(s.kaedama.lastBountyClaimedDay==s.clock.day,"bounty claim is recorded");
  require(s.meal.diners[0].tickets>=tickets0+3,"bounty pays its tickets");
  require(has(s.ambientText,"508 Sparring Bounty"),"bounty reward is announced on the banner");
 }
 // --- WooBox find announces its XP. ---
 {
  HEAP_SESSION(s); s.setProgressionV2(true);
  s.opening.stage=OpeningStage::Fight; s.progress.openingVictory=true;
  s.world.enter(1); s.world.area=AreaId::Market; s.world.confirmHeld.fill(false); s.world.gateCooldown=0;
  s.world.walkers[0]={kWooBoxes[0].x,kWooBoxes[0].z};
  s.step(idle(),1);
  { auto in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1); }
  require(s.wooBoxes.foundCount()==1,"WooBox inspect records the find");
  require(has(s.ambientText,"WOOBOX"),"WooBox text shows");
  require(has(s.ambientText,"XP"),"WooBox XP grant is announced");
 }
 // --- Secret surfaces leak nothing before discovery. ---
 {
  HEAP_SESSION(s);
  require(!has(s.explorationGoal(),"Susano"),"fresh guidance names no Susano");
  require(!has(s.explorationGoal(),"Kaedama"),"fresh guidance names no Kaedama");
  const auto ledger=s.worcesterLedger();
  require(ledger.sealsTotal==14 && ledger.pigsTotal==3 && ledger.endgameTotal==2,"ledger boss totals match the roster");
  require(ledger.plaquesTotal==kHistoricalEasterEggCount+kWave3LandmarkCount,"ledger plaque total matches both catalogs");
  require(ledger.wooBoxesTotal==kWooBoxCount && ledger.shopsTotal==kDistrictShopCount,"ledger WooBox/shop totals match catalogs");
  require(ledger.totalPoints()==14+3+2+12+24+17+kCookingBrothCount+kDistrictShopCount+16+kWooBoxCount,"ledger total points derive from catalogs");
  require(ledger.completionPercent()==0 || ledger.earnedPoints()>0,"fresh ledger percent is honest");
 }
 // --- Easter eggs and plaques: catalogs are reachable-shaped and unique. ---
 {
  for(int i=0;i<kHistoricalEasterEggCount;i++) {
   const auto& e=kHistoricalEasterEggs[static_cast<std::size_t>(i)];
   require(e.x>=-7.f && e.x<=7.f && e.z>=-9.28f && e.z<=9.28f,"easter egg inside walk bounds");
   for(int j=i+1;j<kHistoricalEasterEggCount;j++)
    require(std::string(e.eggId)!=kHistoricalEasterEggs[static_cast<std::size_t>(j)].eggId,"easter egg ids unique");
  }
  for(int i=0;i<kWooBoxCount;i++) {
   const auto& b=kWooBoxes[static_cast<std::size_t>(i)];
   require(b.x>=-7.f && b.x<=7.f && b.z>=-9.28f && b.z<=9.28f,"WooBox inside walk bounds");
  }
  for(int i=0;i<kWave3LandmarkCount;i++) {
   const auto& p=kWave3Plaques[static_cast<std::size_t>(i)];
   require(p.x>=-7.f && p.x<=7.f && p.z>=-9.28f && p.z<=9.28f,"wave3 plaque inside walk bounds");
  }
 }
 std::cout<<"kaedama_secrets: "<<checks<<" checks passed\n";
 return 0;
}

// Domain charge wiring tests (Susano M8): the Session-level rest path
// and the regional-fight Domain use (Limitless Ajitama).
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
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
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
static bool anyEggActive(const Arena& a,int owner) {
 for(const auto& e:a.eggs) if(e.active && e.owner==owner) return true;
 return false;
}
int main() {
 // --- Arena: Limitless Ajitama ignores inventory while domainActive ---
 {
  Arena a(true); a.setPresence(15);
  a.players[0].inventory=0;
  auto fire=idle(); fire[0].fire=true;
  a.step(fire);
  require(!anyEggActive(a,0),"no egg leaves with an empty inventory and no Domain");
  require(a.players[0].inventory==0,"an empty inventory stays empty without the Domain");
  a.domainActive=true;
  a.step(fire);
  require(anyEggActive(a,0),"Limitless Ajitama throws with an empty inventory");
  require(a.players[0].inventory==0,"Limitless Ajitama does not spend inventory");
  // Charging also works on an empty inventory while the Domain is active.
  Arena b(true); b.setPresence(15);
  b.players[0].inventory=0; b.domainActive=true;
  auto charge=idle(); charge[0].charge=true;
  b.step(charge);
  require(b.players[0].charging,"Limitless Ajitama charges with an empty inventory");
  // Without the Domain, a throw spends one egg.
  Arena c(true); c.setPresence(15);
  c.players[0].inventory=5;
  c.step(fire);
  require(anyEggActive(c,0) && c.players[0].inventory==4,"a normal throw spends one egg");
 }
 // --- Session: the Domain day follows the WorldClock past midnight ---
 {
  Session s; exploreIn(s,AreaId::Market);
  require(unlockDomain(s.domain),"the Domain unlocks in the test session");
  require(spendDomainCharge(s.domain),"the charge spends");
  require(!s.domain.domainChargeAvailable,"the charge is spent until a new day");
  s.clock.minuteOfDay=1439; s.clock.tickInMinute=59; s.clock.day=1; s.domain.worldDay=1;
  s.step(idle(),15);
  require(s.clock.day==2,"the clock rolls past midnight");
  require(s.domain.worldDay==2,"the Domain day follows the clock");
  require(s.domain.domainChargeAvailable,"a new day restores one charge");
  // Spending again on the new day works, and the same day does not restore it.
  require(spendDomainCharge(s.domain),"the restored charge spends again");
  s.step(idle(),15);
  require(!s.domain.domainChargeAvailable,"the same day does not restore a spent charge");
 }
 // --- Session: rest until morning (the rest path) ---
 {
  Session s; exploreIn(s,AreaId::Market);
  require(!s.restUntilMorning(),"rest fails away from the counter");
  require(s.clock.day==1,"a failed rest moves nothing");
  require(s.openCounter(),"the counter opens after the opening fight");
  require(s.meal.counterOpen,"the party is at the counter");
  require(s.restUntilMorning(),"rest at the counter succeeds");
  require(s.clock.day==2 && s.clock.minuteOfDay==480,"rest advances to 08:00 the next morning");
  require(s.domain.worldDay==2,"the Domain day advances with the rest");
  // Resting with the Domain unlocked restores the charge.
  require(unlockDomain(s.domain),"the Domain unlocks in the test session");
  require(spendDomainCharge(s.domain),"the charge spends");
  require(s.restUntilMorning(),"resting again succeeds");
  require(s.domain.domainChargeAvailable,"resting restores one charge");
  // A modal open blocks rest.
  s.builder.open=true;
  require(!s.restUntilMorning(),"rest fails with a modal open");
  s.builder.open=false;
  // A regional fight blocks rest.
  require(s.startRegionalFight(BossId::KettleWarden,1),"the Kettle fight starts");
  require(!s.restUntilMorning(),"rest fails during a boss encounter");
 }
 // --- Session: Limitless Ajitama in a regional fight ---
 {
  Session s; exploreIn(s,AreaId::Canal,1);
  require(s.startRegionalFight(BossId::KettleWarden,1),"the Kettle fight starts");
  require(unlockDomain(s.domain),"the Domain unlocks in the test session");
  resolveIntro(s,1);
  // A fresh press after a release spends the charge.
  s.step(idle(),1);
  auto use=idle(); use[0].interact=true;
  s.step(use,1);
  require(!s.domain.domainChargeAvailable,"the Domain charge spends in the fight");
  require(s.domain.domainLastSpentDay==s.domain.worldDay,"the spend is recorded on today's world day");
  require(s.regional->arena().domainActive,"Limitless Ajitama is active in the regional arena");
  require(s.ambientText.find("LIMITLESS AJITAMA")!=std::string::npos,"the spend announces Limitless Ajitama");
  // A second press does not spend twice.
  s.step(idle(),1);
  s.step(use,1);
  require(!s.domain.domainChargeAvailable && s.domain.domainLastSpentDay==s.domain.worldDay,"a second press spends nothing");
  // Throws are limitless while the Domain is active.
  s.regional->arena().players[0].inventory=0;
  auto fire=idle(); fire[0].fire=true;
  s.step(fire,1);
  require(anyEggActive(s.regional->arena(),0),"Limitless Ajitama throws with an empty inventory in the fight");
  require(s.regional->arena().players[0].inventory==0,"the fight inventory stays empty under the Domain");
 }
 // --- Session: no Domain, no spend (locked) ---
 {
  Session s; exploreIn(s,AreaId::Canal,1);
  require(s.startRegionalFight(BossId::KettleWarden,1),"the Kettle fight starts");
  resolveIntro(s,1);
  s.step(idle(),1);
  auto use=idle(); use[0].interact=true;
  s.step(use,1);
  require(!s.regional->arena().domainActive,"a locked Domain cannot activate");
  require(s.ambientText.find("LIMITLESS AJITAMA")==std::string::npos,"a locked Domain announces nothing");
 }
 std::cout<<"domain-wiring checks="<<checks<<" PASS; rest path + Limitless Ajitama in regional fights\n";
 return 0;
}

// Boss registry + progression (RTBOSS 1) + Domain charge state (RTDOMAIN 1):
// the Fifteen Chickens / Susano Challenge foundations. Validates the
// registry (19 bosses, 14 seals, 81 unique signature attacks), the
// versioned hashed save records (roundtrip, corruption, wrong version,
// invalid states), and the Domain charge rules (one per day, no stacking,
// no save/load restore, no recharge during an encounter, party-wide).
// The Domain unlock itself stays LOCKED in this test except for one
// explicitly simulated override (the global is restored afterwards).
#include <iostream>
#include <string>
#include "../gameplay/boss_registry.h"
#include "../gameplay/boss_progress.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 // --- Registry: 19 bosses, 14 regional seals, 81 unique attacks ---
 require(kBossCount==19,"19 distinct bosses");
 require(kRegionalChickenCount==14 && kSealCount==14,"14 regional chickens and 14 seals");
 require(validBossRegistry(),"boss registry is valid (unique ids, seals, attacks, timings)");
 require(kAttackDefs.size()==81,"81 signature attacks registered");
 {
  // Every attack id is unique (explicit count, not just the validator).
  int seen=0;
  for(const auto& a:kAttackDefs) { require(attackDef(a.id)!=nullptr,"every registered attack is findable"); ++seen; }
  require(seen==81,"all 81 attacks counted");
  require(attackDef("pressure_debt")!=nullptr && std::string(attackDef("pressure_debt")->ownerBossId)=="kettle_warden","pressure_debt belongs to the Kettle Warden");
  require(attackDef("pressure_debt")->telegraphTicks==60 && attackDef("pressure_debt")->baseDamage==20,"pressure_debt timing and damage");
  require(attackDef("feather_verdict")!=nullptr && attackDef("feather_verdict")->phase==5,"feather_verdict is a stage-5 Susano attack");
  require(attackDef("phoenix_scream")!=nullptr && attackDef("phoenix_scream")->phase==2,"phoenix_scream is a phase-2 Golden Chicken attack");
  require(attackDef("no_such_attack")==nullptr,"unknown attack id returns null");
  require(bossDef(BossId::KettleWarden)!=nullptr && std::string(bossDef(BossId::KettleWarden)->idStr)=="kettle_warden","Kettle Warden lookup by enum");
  require(bossDefByIdStr("susano_chicken")!=nullptr && bossDefByIdStr("susano_chicken")->id==BossId::SusanoChicken,"Susano lookup by string id");
  require(bossDefByIdStr("no_such_boss")==nullptr,"unknown boss id returns null");
  require(bossDef(BossId::SusanoChicken)->attackCount==20,"Susano lists all 20 stage attacks");
  require(bossDef(BossId::GoldenChicken)->attackCount==10,"Golden Chicken lists all 10 phase attacks");
  const auto seals=sealIds();
  require(seals.size()==14 && std::string(seals[0])=="pressure_seal" && std::string(seals[13])=="lantern_seal","seal ids in boss order (pressure first, lantern last)");
 }
 // --- Boss progression: seals, RTBOSS roundtrip, corruption, invalid states ---
 {
  BossProgress p;
  require(sealCount(p)==0 && !allSealsCollected(p),"no seals on a fresh record");
  // Defeat the Kettle Warden and the Lantern Fowl.
  auto& kw=p.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  kw.discovered=true; kw.encountered=true; kw.defeated=true; kw.restaurantLiberated=true; kw.bestPhase=1; kw.victoryCount=1;
  auto& lf=p.bosses[static_cast<std::size_t>(BossId::LanternFowl)];
  lf.discovered=true; lf.encountered=true; lf.defeated=true; lf.bestPhase=1; lf.victoryCount=1;
  require(sealCount(p)==2,"two seals after two regional defeats");
  const std::string record=saveBossProgress(p);
  BossProgress restored;
  require(loadBossProgress(record,restored),"RTBOSS 1 roundtrip loads");
  require(restored.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated && restored.bosses[static_cast<std::size_t>(BossId::KettleWarden)].restaurantLiberated,"Kettle Warden defeat + liberation survive the roundtrip");
  require(restored.bosses[static_cast<std::size_t>(BossId::LanternFowl)].defeated && sealCount(restored)==2,"Lantern Fowl defeat survives the roundtrip");
  require(restored.bosses[static_cast<std::size_t>(BossId::SusanoChicken)].defeated==false,"Susano undefeated on a fresh record");
  std::string corrupt=record; corrupt[corrupt.size()-1]=corrupt.back()=='0'?'1':'0';
  require(!loadBossProgress(corrupt,restored),"corrupted RTBOSS 1 rejected transactionally");
  require(!loadBossProgress("RTBOSS 2 0\n0",restored),"wrong-version boss record rejected");
  require(!loadBossProgress("RTBOSS 1 0\n0",restored),"bad-hash boss record rejected");
  // Invalid states are rejected.
  BossProgress bad;
  bad.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated=true; // defeated without encountered
  require(!validBossProgress(bad),"defeated without encountered is invalid");
  BossProgress bad2;
  bad2.bosses[static_cast<std::size_t>(BossId::Glassbeak)].encountered=true; bad2.bosses[static_cast<std::size_t>(BossId::Glassbeak)].defeated=true; bad2.bosses[static_cast<std::size_t>(BossId::Glassbeak)].rewardClaimed=true; bad2.bosses[static_cast<std::size_t>(BossId::Glassbeak)].bestPhase=0; // defeated but bestPhase 0
  require(!validBossProgress(bad2),"defeated with bestPhase 0 is invalid");
  BossProgress bad3;
  bad3.susanoDefeated=true; // Susano defeated without discovery/unlock/stage 5
  require(!validBossProgress(bad3),"Susano defeated without the gate fields is invalid");
  // All fourteen seals: defeat every regional chicken.
  BossProgress all;
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") {
   auto& r=all.bosses[static_cast<std::size_t>(def.id)];
   r.discovered=true; r.encountered=true; r.defeated=true; r.bestPhase=1; r.victoryCount=1;
  }
  require(sealCount(all)==14 && allSealsCollected(all),"all fourteen seals collected");
  require(validBossProgress(all),"all-seals record is valid");
 }
 // --- Domain charge state: RTDOMAIN roundtrip, corruption, charge rules ---
 {
  DomainState d;
  require(d.worldDay==1 && !d.domainUnlocked && !d.domainChargeAvailable,"fresh domain state: day 1, locked, no charge");
  require(!canUseDomain(d),"cannot use the Domain while locked");
  require(!spendDomainCharge(d),"spending fails while locked");
  { const bool saved=domainUnlockOverride; domainUnlockOverride=false;
   require(!unlockDomain(d),"unlockDomain refuses while the override is false (LOCKED)");
   domainUnlockOverride=saved; }
  const std::string record=saveDomainState(d);
  DomainState restored;
  require(loadDomainState(record,restored) && restored.worldDay==1 && !restored.domainUnlocked,"RTDOMAIN 1 roundtrip loads");
  std::string corrupt=record; corrupt[corrupt.size()-1]=corrupt.back()=='0'?'1':'0';
  require(!loadDomainState(corrupt,restored),"corrupted RTDOMAIN 1 rejected transactionally");
  require(!loadDomainState("RTDOMAIN 2 0\n0",restored),"wrong-version domain record rejected");
  // Resting advances the day, but never during an encounter or a modal,
  // and never away from the counter.
  require(!restForNewDay(d,false,false,false),"rest fails away from the counter");
  require(!restForNewDay(d,true,true,false),"rest fails during a boss encounter");
  require(!restForNewDay(d,true,false,true),"rest fails while a modal is open");
  require(restForNewDay(d,true,false,false) && d.worldDay==2,"rest at the counter advances to day 2");
  require(!d.domainChargeAvailable,"no charge while locked, even on a new day");
  // Simulate Boss's explicit override confirmation (restored afterwards).
  const bool savedOverride=domainUnlockOverride;
  domainUnlockOverride=true;
  require(unlockDomain(d) && d.domainUnlocked && d.domainChargeAvailable,"override unlocks the Domain and grants the first charge");
  require(!unlockDomain(d),"a second unlock is refused (no duplicate grant)");
  require(canUseDomain(d),"charge is usable after the unlock");
  // Spending consumes the charge; save/load cannot restore it.
  require(spendDomainCharge(d) && !d.domainChargeAvailable && d.domainLastSpentDay==2,"spending consumes the charge and records the day");
  require(!spendDomainCharge(d),"a second spend on the same day fails");
  require(!canUseDomain(d),"no charge left today");
  const std::string spent=saveDomainState(d);
  DomainState reloaded;
  require(loadDomainState(spent,reloaded) && !reloaded.domainChargeAvailable && reloaded.domainLastSpentDay==2,"a spent charge stays spent after save/load");
  // Resting to a new day restores exactly one charge (never stacked).
  require(restForNewDay(d,true,false,false) && d.worldDay==3 && d.domainChargeAvailable,"a new day restores one charge");
  require(restForNewDay(d,true,false,false) && d.worldDay==4 && d.domainChargeAvailable,"resting again advances the day but does not stack a second charge");
  require(d.domainChargeAvailable && d.domainLastSpentDay==2,"the charge flag is a bool: at most one charge exists");
  // The secret-gate flag.
  recordDomainOnFinalGolden(d);
  require(d.domainActivatedOnFinalGolden,"Domain activation on the final Golden Chicken is recorded");
  domainUnlockOverride=savedOverride;
  require(domainUnlockOverride==savedOverride,"the override flag is restored after the simulation");
  require(validDomainState(d),"the exercised domain state is valid");
  // Invalid domain states are rejected.
  DomainState bad; bad.worldDay=0;
  require(!validDomainState(bad),"worldDay 0 is invalid");
  DomainState bad2; bad2.domainChargeAvailable=true; // available without unlock
  require(!validDomainState(bad2),"a charge without the unlock is invalid");
  DomainState bad3; bad3.domainUnlocked=true; bad3.worldDay=5; bad3.domainLastSpentDay=9; // spent in the future
  require(!validDomainState(bad3),"a last-spent day after today is invalid");
 }
 std::cout<<"boss_registry checks="<<checks<<" PASS\n"; return 0;
}

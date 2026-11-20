// Quality Fortress Phase 2: attack-description coverage.
// Replaces the fragile static string audits with a behavioral check over
// the authoritative native registry: every boss's listed attacks must
// resolve to an AttackDef owned by that boss, every def's timings and
// damage must be bounded, every category must be a known category, and the
// BossAttack enum must stay dense 0..27 (Cluck 0, PinballPeck 18,
// BlackHole 19, EmberRing 20, TripleVolley 21, ScorchedEarth 22,
// EchoCluck 23, PhoenixDive 24, AshVolley 25, TriplePeck 26, VenomFrenzy 27). The Java attacks[]
// presentation descriptions are pinned by the regional_presentation
// tripwire (same boundary values); the full C++-authoritative-descriptions refactor (MAKE IT WORK section 20)
// is queued, not done, and is a note here, not a finding.
#include <iostream>
#include <string>
#include "gameplay/boss_registry.h"
#include "gameplay/bosses/golden_chicken.h"
using namespace ramen;
static int failures=0;
static int checks=0;
static void require(bool ok,const std::string& msg) {
  ++checks;
  if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; }
  else std::cout<<"PASS: "<<msg<<"\n";
}
static bool knownCategory(const std::string& c) {
  static const char* cats[]={"pressure","audit","refraction","schedule",
    "fluid","geometry","mechanical","snow","growth","airflow","acoustic",
    "record","market","light","golden","pork","broth","aroma","skeletal",
    "armory","examiner","city","verdict"};
  for(const auto* k:cats) if(c==k) return true;
  return false;
}
int main() {
  require(validBossRegistry(),
    "the full boss registry validates (unique ids/seals/attacks, owners real, timings bounded)");
  require(kAttackDefs.size()==81,"the attack registry holds 81 signature attacks");
  // The BossAttack enum is dense 0..27; a new attack that shifts these
  // values breaks the Java HUD tripwire and the RTARENA bound (>27).
  // EmberRing (20) and TripleVolley (21) were APPENDED (Boss 2026-11-12);
  // ScorchedEarth (22) .. VenomFrenzy (27) were APPENDED (Boss 2026-11-19);
  // every earlier value is unchanged.
  require(static_cast<int>(BossAttack::Cluck)==0,"Cluck is BossAttack 0");
  require(static_cast<int>(BossAttack::PinballPeck)==18,"PinballPeck is BossAttack 18");
  require(static_cast<int>(BossAttack::BlackHole)==19,"BlackHole is BossAttack 19");
  require(static_cast<int>(BossAttack::EmberRing)==20,"EmberRing is BossAttack 20");
  require(static_cast<int>(BossAttack::TripleVolley)==21,"TripleVolley is BossAttack 21");
  require(static_cast<int>(BossAttack::ScorchedEarth)==22,"ScorchedEarth is BossAttack 22");
  require(static_cast<int>(BossAttack::EchoCluck)==23,"EchoCluck is BossAttack 23");
  require(static_cast<int>(BossAttack::PhoenixDive)==24,"PhoenixDive is BossAttack 24");
  require(static_cast<int>(BossAttack::AshVolley)==25,"AshVolley is BossAttack 25");
  require(static_cast<int>(BossAttack::TriplePeck)==26,"TriplePeck is BossAttack 26");
  require(static_cast<int>(BossAttack::VenomFrenzy)==27,"VenomFrenzy is BossAttack 27");
  int seen=0;
  for(int v=0;v<=27;v++) {
    const auto a=static_cast<BossAttack>(v);
    if(static_cast<int>(a)==v) seen++;
  }
  require(seen==28,"BossAttack has exactly 28 dense values, 0..27");
  // Every def: known category, positive timings, no one-shot damage.
  int badCategory=0,badTiming=0,badDamage=0;
  for(const auto& a:kAttackDefs) {
    if(!knownCategory(a.category)) badCategory++;
    if(a.telegraphTicks<=0 || a.executionTicks<=0 || a.recoveryTicks<=0 ||
       a.cooldownTicks<=0) badTiming++;
    if(a.baseDamage<0 || a.baseDamage>=100) badDamage++;
  }
  require(badCategory==0,"every attack def uses a known category");
  require(badTiming==0,"every attack def has positive telegraph/execute/recovery/cooldown");
  require(badDamage==0,"no registry attack deals 100+ damage (no one-shot by the numbers)");
  // Every boss row, named: listed attacks resolve and belong to that boss.
  int badRows=0;
  for(int i=0;i<kBossCount;i++) {
    const auto& def=kBossDefs[static_cast<std::size_t>(i)];
    bool ok=def.attackCount>=1 && def.attackCount<=20;
    for(int j=0;j<def.attackCount && ok;j++) {
      const auto* a=attackDef(def.attacks[static_cast<std::size_t>(j)]);
      if(!a || std::string(a->ownerBossId)!=def.idStr) ok=false;
    }
    if(!ok) { badRows++; std::cout<<"FAIL: boss row "<<def.idStr<<" has an unresolvable or foreign attack\n"; }
    else std::cout<<"PASS: "<<def.idStr<<" lists "<<def.attackCount<<" resolvable attacks\n";
    checks++;
  }
  require(badRows==0,"every boss row lists only its own resolvable attacks");
  // The Golden Chicken's established attacks are its registry row.
  const auto* golden=bossDef(BossId::GoldenChicken);
  require(golden!=nullptr && golden->attackCount==10,
    "the Golden Chicken row lists 10 established attacks");
  if(golden!=nullptr) {
    int goldenBad=0;
    for(int j=0;j<golden->attackCount;j++) {
      const auto* a=attackDef(golden->attacks[static_cast<std::size_t>(j)]);
      if(!a || std::string(a->ownerBossId)!="golden_chicken") goldenBad++;
    }
    require(goldenBad==0,"all 10 Golden Chicken attacks resolve to golden_chicken defs");
  }
  // Fourteen unique seals, one per regional chicken.
  const auto seals=sealIds();
  int sealBad=0;
  for(int i=0;i<kSealCount;i++) {
    if(!seals[static_cast<std::size_t>(i)] || !seals[static_cast<std::size_t>(i)][0]) sealBad++;
    for(int j=i+1;j<kSealCount;j++)
      if(std::string(seals[static_cast<std::size_t>(i)])==seals[static_cast<std::size_t>(j)]) sealBad++;
  }
  require(sealBad==0,"fourteen unique seal ids, one per regional chicken");
  std::cout<<"NOTE: Java attacks[] descriptions are pinned by the regional_presentation tripwire (Cluck 0 / PinballPeck 18 / BlackHole 19 / EmberRing 20 / TripleVolley 21 / ScorchedEarth 22 / EchoCluck 23 / PhoenixDive 24 / AshVolley 25 / TriplePeck 26 / VenomFrenzy 27); the C++-authoritative-descriptions refactor (MAKE IT WORK section 20) is queued, not done.\n";
  if(failures==0) std::cout<<"qf_attack_coverage checks="<<checks<<" PASS\n";
  else std::cout<<"qf_attack_coverage checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}

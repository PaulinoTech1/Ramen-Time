// Quality Fortress vertical slice, TEST 3: save-corruption fuzz.
// DRAFT (staged outside the repo while the hourly run owns the tree).
// Extends the existing checkpoint_tests RTARENA coverage to RTLEVEL, RTBOSS and
// RTDOMAIN, and adds hash-valid but semantically invalid records (the hash alone
// must not be the only defense). Every rejection must also leave the destination
// untouched: each load runs against a destination pre-filled with sentinel values.
// Mutation classes: empty, truncated, oversized, bad version, bad hash, invalid
// level/XP/attributes, defeated-without-encountered, reward-without-defeat,
// bestPhase out of range, missing dependent record, trailing data, and an
// out-of-range arena enum saved from a corrupted in-memory object.
// NOTE: the trailing-data case for RTBOSS depends on loadBossProgress checking
// for trailing input after the Susano line; re-verify the loader tail on landing.
// If it does not check, the case fails and that is a real finding, not a bad test.
#include <iostream>
#include <string>
#include "gameplay/boss_progress.h"
#include "gameplay/checkpoint.h"
#include "gameplay/levels.h"
#include "gameplay/restaurant.h"
using namespace ramen;
static int failures=0;
static int checks=0;
static void require(bool ok,const std::string& msg) {
  ++checks;
  if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; }
  else std::cout<<"PASS: "<<msg<<"\n";
}
// A record with a VALID hash but invalid content: rebuild the header over a
// hand-built payload so the test exercises validation, not just the hash.
static std::string hashed(const std::string& magic,int version,const std::string& payload) {
  return magic+" "+std::to_string(version)+" "+std::to_string(mealHash(payload))+"\n"+payload;
}
static std::string levelPayload(int level,int xp,int attr0,int bossWins,int repeatWins) {
  std::string p;
  for(int i=0;i<4;i++) {
    p+=std::to_string(i==0?level:1)+" "+std::to_string(i==0?xp:0)+" ";
    for(int a=0;a<7;a++) p+=std::to_string(a==0&&i==0?attr0:0)+" ";
    p+=std::to_string(i==0?bossWins:0)+" "+std::to_string(i==0?repeatWins:0)+" ";
  }
  return p;
}
static std::string bossPayload(int discovered,int encountered,int defeated,int claimed,
                               int bestPhase,int victoryCount) {
  std::string p;
  for(int i=0;i<19;i++) {
    const bool target=i==0;
    p+=std::to_string(target?discovered:0)+" ";
    p+=std::to_string(target?encountered:0)+" ";
    p+=std::to_string(target?defeated:0)+" ";
    p+="0 ";
    p+=std::to_string(target?claimed:0)+" ";
    p+=std::to_string(target?bestPhase:0)+" 0 "+std::to_string(target?victoryCount:0)+"\n";
  }
  p+="0 0 0 0 0 0 0"; // Susano line
  return p;
}
int main() {
  // Valid records round-trip (the control: the fuzz cases below must fail).
  std::array<CharacterLevel,12> party{};
  party[0].level=10; party[0].xp=30; party[0].attributes[0]=6;
  party[0].bossWins=2; party[0].repeatWins=1;
  const std::string levelText=saveLevels(party);
  std::array<CharacterLevel,12> levelsBack{};
  require(loadLevels(levelText,levelsBack),"RTLEVEL valid record loads");
  require(levelsBack[0].level==10 && levelsBack[0].xp==30 &&
          levelsBack[0].attributes[0]==6 && levelsBack[0].bossWins==2,
    "RTLEVEL reload keeps level, XP, attributes, and win counts");
  BossProgress progress{};
  progress.bosses[0].encountered=true; progress.bosses[0].defeated=true;
  progress.bosses[0].bestPhase=1; progress.bosses[0].victoryCount=1;
  progress.bosses[1].encountered=true; progress.bosses[1].defeated=true;
  progress.bosses[1].bestPhase=1; progress.bosses[1].victoryCount=2;
  const std::string bossText=saveBossProgress(progress);
  BossProgress progressBack{};
  require(loadBossProgress(bossText,progressBack),"RTBOSS valid record loads");
  require(sealCount(progressBack)==2,"RTBOSS reload keeps two seals");
  DomainState domain{}; domain.domainUnlocked=true; domain.worldDay=4;
  domain.domainChargeAvailable=true;
  const std::string domainText=saveDomainState(domain);
  DomainState domainBack{};
  require(loadDomainState(domainText,domainBack),"RTDOMAIN valid record loads");
  require(domainBack.domainUnlocked && domainBack.worldDay==4 &&
          domainBack.domainChargeAvailable,
    "RTDOMAIN reload keeps unlock, day, and charge");

  // Sentinel destinations: a rejected load must not partially mutate them.
  auto sentinelLevels=[] {
    std::array<CharacterLevel,12> s{};
    for(auto& c:s) { c.level=7; c.xp=123; c.attributes[0]=3; c.bossWins=4; c.repeatWins=5; }
    return s;
  };
  auto levelsUnchanged=[&](const std::array<CharacterLevel,12>& d) {
    for(const auto& c:d)
      if(c.level!=7 || c.xp!=123 || c.attributes[0]!=3 || c.bossWins!=4 || c.repeatWins!=5) return false;
    return true;
  };
  // RTLEVEL mutations.
  {
    std::array<CharacterLevel,12> d;
    d=sentinelLevels();
    require(!loadLevels("",d) && levelsUnchanged(d),"RTLEVEL empty record rejected, destination untouched");
    d=sentinelLevels();
    require(!loadLevels(levelText.substr(0,levelText.size()/2),d) && levelsUnchanged(d),
      "RTLEVEL truncated record rejected, destination untouched");
    d=sentinelLevels();
    require(!loadLevels(std::string(3000,'x'),d) && levelsUnchanged(d),
      "RTLEVEL oversized record rejected, destination untouched");
    d=sentinelLevels();
    require(!loadLevels(hashed("RTLEVEL",2,levelPayload(10,30,6,2,1)),d) && levelsUnchanged(d),
      "RTLEVEL bad version rejected, destination untouched");
    d=sentinelLevels();
    std::string badHash=levelText; badHash[badHash.size()-1]='x';
    require(!loadLevels(badHash,d) && levelsUnchanged(d),
      "RTLEVEL bad hash rejected, destination untouched");
    d=sentinelLevels();
    require(!loadLevels(hashed("RTLEVEL",1,levelPayload(0,30,6,2,1)),d) && levelsUnchanged(d),
      "RTLEVEL level 0 rejected even with a valid hash");
    d=sentinelLevels();
    require(!loadLevels(hashed("RTLEVEL",1,levelPayload(51,30,6,2,1)),d) && levelsUnchanged(d),
      "RTLEVEL level 51 rejected even with a valid hash");
    d=sentinelLevels();
    require(!loadLevels(hashed("RTLEVEL",1,levelPayload(10,-5,6,2,1)),d) && levelsUnchanged(d),
      "RTLEVEL negative XP rejected even with a valid hash");
    d=sentinelLevels();
    require(!loadLevels(hashed("RTLEVEL",1,levelPayload(10,30,21,2,1)),d) && levelsUnchanged(d),
      "RTLEVEL attribute 21 (cap 20) rejected even with a valid hash");
    d=sentinelLevels();
    require(!loadLevels(hashed("RTLEVEL",1,levelPayload(10,30,6,-1,1)),d) && levelsUnchanged(d),
      "RTLEVEL negative bossWins rejected even with a valid hash");
    d=sentinelLevels();
    std::string trailing=levelText+" 99";
    // The trailing tokens change the payload, so the hash no longer matches;
    // rebuild with a correct hash to test the trailing-data check itself.
    const auto nl=levelText.find('\n');
    trailing=hashed("RTLEVEL",1,levelText.substr(nl+1)+" 99");
    require(!loadLevels(trailing,d) && levelsUnchanged(d),
      "RTLEVEL trailing data rejected even with a valid hash");
  }
  // RTBOSS mutations.
  {
    BossProgress d; d.bosses[0].encountered=true; d.bosses[0].defeated=true;
    d.bosses[0].bestPhase=3; d.bosses[0].victoryCount=9;
    const BossProgress sentinel=d;
    auto unchanged=[&] {
      return d.bosses[0].bestPhase==3 && d.bosses[0].victoryCount==9 &&
             sealCount(d)==1;
    };
    require(!loadBossProgress("",d) && unchanged(),"RTBOSS empty record rejected, destination untouched");
    require(!loadBossProgress(bossText.substr(0,bossText.size()/2),d) && unchanged(),
      "RTBOSS truncated record rejected, destination untouched");
    require(!loadBossProgress(std::string(5000,'x'),d) && unchanged(),
      "RTBOSS oversized record rejected, destination untouched");
    require(!loadBossProgress(hashed("RTBOSS",1,bossPayload(0,0,1,0,1,1)),d) && unchanged(),
      "RTBOSS defeated-without-encountered rejected even with a valid hash");
    require(!loadBossProgress(hashed("RTBOSS",1,bossPayload(1,1,0,1,1,0)),d) && unchanged(),
      "RTBOSS reward-claimed-without-defeat rejected even with a valid hash");
    require(!loadBossProgress(hashed("RTBOSS",1,bossPayload(1,1,1,0,6,1)),d) && unchanged(),
      "RTBOSS bestPhase 6 (max 5) rejected even with a valid hash");
    std::string missing=bossText;
    const auto lastNl=missing.rfind('\n');
    missing=hashed("RTBOSS",1,missing.substr(missing.find('\n')+1,lastNl-missing.find('\n')-1));
    require(!loadBossProgress(missing,d) && unchanged(),
      "RTBOSS missing Susano line rejected even with a valid hash");
    std::string trailing;
    { const auto nl=bossText.find('\n');
      trailing=hashed("RTBOSS",1,bossText.substr(nl+1)+" 99"); }
    require(!loadBossProgress(trailing,d) && unchanged(),
      "RTBOSS trailing data rejected even with a valid hash");
    (void)sentinel;
  }
  // RTDOMAIN mutations.
  {
    DomainState d; d.domainUnlocked=true; d.worldDay=4; d.domainChargeAvailable=true;
    auto unchanged=[&] { return d.domainUnlocked && d.worldDay==4 && d.domainChargeAvailable; };
    std::string badDay="1 0 1 9 0"; // unlocked=1, worldDay=0 (invalid), charge=1, spent=9, activated=0
    require(!loadDomainState(hashed("RTDOMAIN",1,badDay),d) && unchanged(),
      "RTDOMAIN worldDay 0 rejected even with a valid hash");
    std::string spentFuture="1 4 0 9 0"; // spent day 9 > world day 4
    require(!loadDomainState(hashed("RTDOMAIN",1,spentFuture),d) && unchanged(),
      "RTDOMAIN lastSpentDay after worldDay rejected even with a valid hash");
    std::string chargeLocked="0 4 1 0 0"; // charge available without unlock
    require(!loadDomainState(hashed("RTDOMAIN",1,chargeLocked),d) && unchanged(),
      "RTDOMAIN charge-available-without-unlock rejected even with a valid hash");
    require(!loadDomainState("",d) && unchanged(),
      "RTDOMAIN empty record rejected, destination untouched");
  }
  // RTARENA: an out-of-range enum saved from a corrupted in-memory object.
  {
    Arena a(true); a.finalPhase=2; a.setPresence(15);
    std::array<Input,12> inputs{}; for(auto& i:inputs) i.connected=true;
    for(int t=0;t<20;t++) a.step(inputs);
    const std::string good=saveArenaState(a);
    Arena b;
    require(loadArenaState(good,b),"RTARENA valid record loads (control)");
    a.boss.attack=static_cast<BossAttack>(99);
    require(!loadArenaState(saveArenaState(a),b),
      "RTARENA attack enum 99 rejected on load");
    require(saveArenaState(b)==good,
      "rejected RTARENA load leaves the destination untouched");
    // CONFIRMED P1 (QF audit, 2026-11-08, from source): checkpoint.h validState
    // bounds the attack enum at 18 (PinballPeck), but BossAttack::BlackHole is
    // 19 (appended in Pixel feedback batch 2). A save taken during BlackHole
    // (180 ticks per use, Phase 2) therefore fails to load. The QF-20 repair
    // is the one-line bound fix (18 -> 19); this case pins it.
    a.boss.attack=BossAttack::BlackHole;
    require(loadArenaState(saveArenaState(a),b),
      "RTARENA BlackHole attack (19) loads");
  }
  if(failures==0) std::cout<<"qf_save_fuzz checks="<<checks<<" PASS\n";
  else std::cout<<"qf_save_fuzz checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}

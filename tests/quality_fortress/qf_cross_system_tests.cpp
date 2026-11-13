// Quality Fortress Phase 2: cross-system regression matrix (host legs).
// MAKE IT WORK section 24, the pairs a single-system suite cannot catch.
// Each leg drives two systems through the real Session path and asserts
// the joint outcome. Pairs with no host surface are marked, not faked:
//   MATRIX BLOCKED = device/content work (casting; native packet layout)
//   MATRIX COVERED = already proven by a named suite, no duplicate asserted
// Per-character XP (the P1 ledger) is owned by qf_xp_integrity's OPEN
// FINDING and is not re-printed here.
#include <iostream>
#include <sstream>
#include <string>
#include <variant>
#include "gameplay/boss_encounter.h"
#include "gameplay/bosses/chashu_emperor.h"
#include "gameplay/bosses/tonkotsu_titan.h"
#include "gameplay/build.h"
#include "gameplay/camera.h"
#include "gameplay/checkpoint.h"
#include "gameplay/display_scaling.h"
#include "gameplay/npc_memory.h"
#include "gameplay/restaurant.h"
#include "gameplay/session.h"
#include "gameplay/world.h"
using namespace ramen;
using Inputs=std::array<Input,12>;
static int failures=0;
static int checks=0;
static void require(bool ok,const std::string& msg) {
  ++checks;
  if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; }
  else std::cout<<"PASS: "<<msg<<"\n";
}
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
static void unlockDomain(Session& s) {
  s.domain.domainUnlocked=true; s.domain.worldDay=1; s.domain.domainChargeAvailable=true;
}
// A record with a VALID hash but a hand-built payload (migration testing).
static std::string hashed(const std::string& magic,int version,const std::string& payload) {
  return magic+" "+std::to_string(version)+" "+std::to_string(mealHash(payload))+"\n"+payload;
}
static std::string worldPayload(int version,unsigned visited,const int* visits,int nVisits) {
  std::ostringstream s; s.imbue(std::locale::classic());
  s<<std::setprecision(std::numeric_limits<float>::max_digits10);
  s<<1<<' '<<0<<' '<<visited; // exploring, area Market, visited bits
  for(int i=0;i<nVisits;i++) s<<' '<<visits[i];
  for(int i=0;i<4;i++) s<<' '<<0<<' '<<0; // walkers at the origin
  if(version>=3) for(int i=0;i<4;i++) s<<' '<<1; // scooters owned
  return s.str();
}
int main() {
  // --- Regional boss + HUD data: one end-to-end Rail fight ---
  {
    Session s; exploreIn(s,AreaId::PortlandStreet,1);
    require(s.startRegionalFight(BossId::RailConductor,1),"the Rail fight starts");
    resolveIntro(s,1);
    require(s.regionalActive(),"the fight is live after the intro");
    require(s.regional->bossHealth()==550,"the HUD reads 550 HP for the Conductor");
    require(s.regional->bossState()==static_cast<int>(BossState::Approach),
      "the HUD reads Approach right after the intro");
    require(s.regional->bossPhase()==0,"the HUD reads phase 0 for a single-phase boss");
    require(s.regional->bossHeight()==0.f,"the HUD reads height 0 on the ground");
    for(int i=0;i<120;i++) s.step(idle(),1); // the boss runs its state machine
    require(s.regionalActive(),"the fight is still live after 120 idle ticks");
    require(s.regional->bossState()>=0 && s.regional->bossState()<=6,
      "the HUD reads a valid boss state mid-fight");
    s.regional->setBossHealth(5);
    auto& p0=s.regional->arena().players[0];
    p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
    s.regional->setBossPos(0,-2);
    auto fire=idle(); fire[0].fire=true; s.step(fire,1);
    for(int i=0;i<60 && s.regionalActive();i++) s.step(idle(),1);
    require(!s.regionalActive(),"victory ends the fight");
    require(sealCount(s.bossProgress)==1,"one seal after the regional victory");
    require(s.levels[0].bossWins==1,"the victory counts as a first win");
  }
  // --- Late join + XP: presence masks decide who is paid ---
  {
    Session s;
    s.recordRegionalVictory(BossId::KettleWarden,1); // only player 0 present
    require(s.levels[0].level==2 && s.levels[1].level==1 && s.levels[1].xp==0,
      "a player absent from the fight earns nothing from it");
    s.recordRegionalVictory(BossId::CensusHen,3); // players 0 and 1 present
    require(s.levels[1].level==2 && s.levels[1].xp==0,
      "a late joiner earns full XP for the fight they were present for");
    require(s.levels[0].level==2 && s.levels[0].xp==100,
      "the present-from-the-start player is paid for both fights (100 + 100 = level 2, xp 100)");
    require(s.levels[2].xp==0 && s.levels[3].xp==0,
      "players absent from both fights earn nothing");
  }
  // --- Domain + revive, second half: after the revive, a fresh press spends ---
  {
    Session s; exploreIn(s,AreaId::PortlandStreet,15);
    unlockDomain(s);
    require(s.startRegionalFight(BossId::RailConductor,15),"the Rail fight starts for the Domain leg");
    resolveIntro(s,15);
    auto& a=s.regional->arena();
    a.players[1].health=0; a.players[1].x=0; a.players[1].z=3;
    a.players[0].x=0; a.players[0].z=3; a.players[0].health=100;
    auto hold=idle(); hold[0].interact=true;
    for(int i=0;i<100;i++) s.step(hold,15);
    require(a.players[1].health==50,"the revive completes while the Domain is available");
    require(s.domain.domainChargeAvailable,"the Domain charge survives the revive press");
    s.step(idle(),15); // release the held interact
    auto press=idle(); press[0].interact=true;
    s.step(press,15);
    require(!s.domain.domainChargeAvailable,"a fresh press after the revive spends the Domain charge");
    require(s.regional->arena().domainActive,"the Domain is active after the fresh press");
  }
  // --- Regional fight + recreation (D4 ruling): the fight is not in the save ---
  {
    Session s; exploreIn(s,AreaId::PortlandStreet,1);
    require(s.startRegionalFight(BossId::RailConductor,1),"the Rail fight starts for the recreation leg");
    resolveIntro(s,1);
    const std::string arenaText=saveArenaState(s.arena);
    const std::string levelsText=saveLevels(s.levels);
    const std::string bossText=saveBossProgress(s.bossProgress);
    Session s2; exploreIn(s2,AreaId::PortlandStreet,1);
    require(loadArenaState(arenaText,s2.arena),"the opening arena restores mid-fight");
    require(s2.restoreLevels(levelsText),"levels restore mid-fight");
    require(s2.restoreBossProgress(bossText),"boss progress restores mid-fight");
    require(!s2.regionalActive(),"the restored session has no regional fight in progress");
    require(!s2.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].defeated,
      "the save taken mid-fight does not record the boss defeated");
    require(s2.startRegionalFight(BossId::RailConductor,1),
      "the fight can be started again after the recreation");
  }
  // --- Victory + save, no duplicate: restoring never re-grants the win ---
  {
    Session s; s.recordRegionalVictory(BossId::KettleWarden,1);
    const std::string levelsText=saveLevels(s.levels);
    const std::string bossText=saveBossProgress(s.bossProgress);
    Session s2; exploreIn(s2,AreaId::PortlandStreet,1);
    require(s2.restoreLevels(levelsText) && s2.restoreBossProgress(bossText),
      "the victory save restores");
    require(sealCount(s2.bossProgress)==1 && s2.levels[0].bossWins==1 &&
            s2.levels[0].level==2,"the restored session keeps exactly one seal and one win");
    Session s3; exploreIn(s3,AreaId::PortlandStreet,1);
    require(s3.restoreLevels(levelsText) && s3.restoreBossProgress(bossText),
      "the same victory save restores a second time");
    require(sealCount(s3.bossProgress)==1 && s3.levels[0].bossWins==1,
      "restoring twice grants nothing twice");
    require(!s3.startRegionalFight(BossId::KettleWarden,1),
      "a defeated boss refuses a re-challenge after restore");
  }
  // --- Level-up + ingredient unlock + equip: the reward is usable, not just owned ---
  {
    Session s;
    s.levels[0].level=9; s.levels[0].xp=880;
    s.technocopia.ramenExeStage=5; // Ramen.exe done: 50 XP due
    const auto before=computePlayerBuild(s.levels[0],s.loadouts[0]);
    s.grantTechnocopiaRewards(1);
    require(s.levels[0].level==10,"Ramen.exe XP levels 9 -> 10");
    const int noodle=ingredientIndex("thin_alkaline_noodles");
    require(noodle>=0 && (s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(noodle)))!=0,
      "level 10 grants Thin Alkaline Noodles");
    s.loadouts[0].ingredients[0]=noodle;
    const auto after=computePlayerBuild(s.levels[0],s.loadouts[0]);
    require(after.eggSpeedPercent>before.eggSpeedPercent,
      "equipping the unlocked noodles raises egg speed (+10%)");
  }
  // --- Save migration: old RTWORLD versions load, new areas start unvisited ---
  // validWorld requires visited bits and visit counts to agree exactly
  // (bit set <=> count > 0), so the hand-built saves set both consistently.
  {
    const int v1visits[]={3,5};
    DistrictWorld w1;
    require(loadWorld(hashed("RTWORLD",1,worldPayload(1,3,v1visits,2)),w1),
      "a v1 world save loads");
    require(w1.visits[0]==3 && w1.visits[1]==5,"v1 visit counts survive");
    require(w1.visits[2]==0 && w1.visits[9]==0,"v1 areas that did not exist start unvisited");
    require(w1.scooters[0].owned,"v1 saves predate scooters and grant them owned");
    require(w1.gateCooldown==30,"a loaded world starts with a gate cooldown");
    const int v5visits[]={1,2,3,4,5,6,7,8,9};
    DistrictWorld w5;
    require(loadWorld(hashed("RTWORLD",5,worldPayload(5,511,v5visits,9)),w5),
      "a v5 world save loads");
    require(w5.visits[8]==9 && w5.visits[9]==0,"v5 keeps nine counts and the lake starts unvisited");
    DistrictWorld w6; w6.enter(1); w6.area=AreaId::QuinsigamondLake;
    w6.visited=513; w6.visits[0]=1; w6.visits[9]=1; // bits 0 and 9, matching counts
    require(loadWorld(saveWorld(w6),w6),"the current world save round-trips");
    require(w6.area==AreaId::QuinsigamondLake,"the round-trip keeps the lake as the current area");
    require(w6.visits[9]==1,"the round-trip keeps the lake visit count");
    DistrictWorld bad;
    require(!loadWorld(hashed("RTWORLD",7,worldPayload(6,513,v5visits,9)),bad),
      "an unknown world version is rejected");
    require(!loadWorld(hashed("RTWORLD",0,worldPayload(6,513,v5visits,9)),bad),
      "version 0 is rejected");
    const auto v6text=saveWorld(w6);
    require(!loadWorld(v6text.substr(0,v6text.size()/2),bad),
      "a truncated world save is rejected");
  }
  // --- Pig mechanics + presentation, Session-driven ---
  {
    Session s; exploreIn(s,AreaId::KelleySquare,1);
    require(s.startRegionalFight(BossId::ChashuEmperor,1),"the Chashu fight starts");
    resolveIntro(s,1);
    int heat=-1;
    for(int t=0;t<900 && heat<1;t+=60) {
      auto& p=s.regional->arena().players[0]; p.health=100; // keep the idle party alive
      for(int i=0;i<60;i++) s.step(idle(),1);
      if(!s.regionalActive()) break;
      heat=std::get<ChashuEmperorEncounter>(s.regional->enc).boss.heat;
    }
    require(s.regionalActive(),"the Chashu fight survives the mechanic drive");
    require(heat>=1,"the heat gauge advances through a Session-driven fight");
    require(s.regional->bossHealth()==550,"the HUD still reads 550 HP while the heat builds");
    require(s.regional->bossState()>=0 && s.regional->bossState()<=6,
      "the HUD reads a valid boss state while the heat builds");
  }
  {
    Session s; exploreIn(s,AreaId::Canal,1);
    require(s.startRegionalFight(BossId::TonkotsuTitan,1),"the Titan fight starts");
    resolveIntro(s,1);
    auto emulsion=EmulsionState::Mixing;
    for(int t=0;t<900 && emulsion==EmulsionState::Mixing;t+=60) {
      auto& p=s.regional->arena().players[0]; p.health=100;
      for(int i=0;i<60;i++) s.step(idle(),1);
      if(!s.regionalActive()) break;
      emulsion=std::get<TonkotsuTitanEncounter>(s.regional->enc).boss.emulsion;
    }
    require(s.regionalActive(),"the Titan fight survives the mechanic drive");
    require(emulsion!=EmulsionState::Mixing,
      "the emulsion cycle advances through a Session-driven fight");
    require(s.regional->bossHealth()==600,"the HUD still reads 600 HP while the emulsion cycles");
  }
  // --- NPC memory + restore: a Session-recorded fact survives save/load ---
  {
    Session s;
    s.levels[0].level=9; s.levels[0].xp=880;
    s.technocopia.ramenExeStage=5;
    s.grantTechnocopiaRewards(1);
    require(knowsFact(s.npcMemory,MemorySubject::EmbeddedEngineer,NpcFact::HelpedRepair),
      "Ramen.exe records HelpedRepair for the Embedded Engineer");
    NpcMemoryStore loaded{};
    require(loadNpcMemory(saveNpcMemory(s.npcMemory),loaded),
      "the memory record round-trips");
    require(knowsFact(loaded,MemorySubject::EmbeddedEngineer,NpcFact::HelpedRepair),
      "HelpedRepair survives the save/load round-trip");
  }
  // --- Susano victory + world continuation: the world keeps running ---
  {
    Session s; s.recordSusanoVictory(1);
    require(s.bossProgress.susanoDefeated,"the Susano victory is recorded");
    require(s.quests.hasAchievement(kAchievementFifthBowl),
      "the Susano victory unlocks THE FIFTH BOWL");
    const auto& l=s.loadouts[0];
    require((l.ownedIngredients&((1u<<22)-1))==((1u<<22)-1),
      "the crownless bowl grants all 22 ingredients");
    exploreIn(s,AreaId::Market,1);
    for(int i=0;i<60;i++) s.step(idle(),1);
    require(s.world.exploring && s.world.area==AreaId::Market && !s.regionalActive(),
      "exploration continues at the Market after the Susano victory");
  }
  // --- Resize + HUD: host half covered elsewhere; the native packet is device-only ---
  std::cout<<"MATRIX COVERED: resize + HUD (host leg: display_scaling_tests render targets; qf_accessibility scale independence; the 55-float snapshot layout in native.cpp is IMPLEMENTED_UNVERIFIED, Pixel only)\n";
  std::cout<<"MATRIX COVERED: pig mechanics + rendering (chashu_heat_tests, tonkotsu_emulsion_tests, regional_presentation_tests; the Session-driven legs above re-prove them through the fight path)\n";
  std::cout<<"MATRIX COVERED: save corruption + restore (qf_save_fuzz: RTLEVEL/RTBOSS/RTDOMAIN/RTARENA mutation classes)\n";
  std::cout<<"MATRIX BLOCKED: casting interruption + local game (BLOCKED_DEVICE_UNAVAILABLE: no casting infrastructure exists; DM-09..DM-14 not built)\n";
  std::cout<<"MATRIX BLOCKED: GL context loss + asset reload (BLOCKED_DEVICE_UNAVAILABLE: surface lifecycle is Android-only)\n";
  // Scale independence (accessibility leg): render scaling must never narrow
  // the visible playfield. At every quality the aspect is preserved, so the
  // visible half-width stays at or above the arena half-width (7).
  {
    bool ok=true;
    for(int q=0;q<3;q++) {
      for(const auto& wh:{std::pair<int,int>{2243,933},std::pair<int,int>{3840,2160}}) {
        const auto t=renderTargetSize(wh.first,wh.second,q);
        const float aspect=static_cast<float>(t.w)/static_cast<float>(t.h);
        if(visibleHalfWidth(aspect,1.0f)<7.0f) ok=false;
      }
    }
    require(ok,"render scaling at every quality keeps the full arena visible (half-width >= 7)");
  }
  if(failures==0) std::cout<<"qf_cross_system checks="<<checks<<" PASS\n";
  else std::cout<<"qf_cross_system checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}

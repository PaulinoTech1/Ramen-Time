// Boss Suite Batch S0: regional restart correctness (A7) and the stub
// select screen. Restart rebuilds the active regional fight from the
// same constructor the trigger used, with the same presence and the
// same builds, without touching boss progress, the clock, the Domain,
// or mastery. The stub lists bosses from kBossDefs, costs zero world
// time, exits on the host's Back edge, and leaves nothing behind
// after the exit-hygiene reset. Java guards (persist short-circuits,
// the no-clear guard, the toast) are verified by review checklist
// plus device check; the restartable() predicate itself is pinned
// by the PauseNavigationChecks Java checks.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include "gameplay/voice_text.h"
// Stack (C9-2): Session is 30584 bytes, and main() declares 29 of
// them across its blocks, plus four default-constructed stack
// temporaries. MSVC gives each declaration its own stack slot (no
// cross-scope reuse), so the frame totals over 1 MB and overflows the
// default 1 MB stack (0xC00000FD, zero output; the same binary with an
// 8 MB stack passes all 468 checks). Heap-allocate every test Session
// behind a reference: use sites read unchanged, destruction still runs
// at scope end, and no test semantics change. The in-game Session is a
// global, so this was never a gameplay crash.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss suite S0 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
// Defeat every regional chicken (all fourteen seals). A defeated record
// needs encountered + bestPhase>=1 to stay valid.
void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
 }
}
void openSusanoGate(Session& s) {
 grantSeals(s);
 s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
 require(susanoGateOpen(s.bossProgress,s.domain),"the Susano gate opens with seals, unlock, activation, and a spent charge");
}
// Resolve the regional entrance cinematic the way a player would, when
// the boss has one. Susano has no intro def: the fight steps directly.
void skipIntro(Session& s,unsigned presence) {
 int t=0;
 for(;t<60 && s.cinematicDef==nullptr;++t) s.step(idle(),presence);
 if(s.cinematicDef==nullptr) return;
 t=0; for(;t<500 && s.cinematic.state!=QteState::AwaitingInput;++t) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 t=0; for(;t<1000 && s.cinematicDef!=nullptr;++t) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
// The construction-visible state of an active encounter, for
// fresh-construction equality.
struct EncounterSnapshot {
 BossId id=BossId::Count; int maxHealth=0,health=0,ticks=0,state=0,stage=0;
 float bossX=0,bossZ=0;
 std::array<float,12> px{},pz={};
 std::array<int,12> php{};
};
EncounterSnapshot snap(const Session& s,unsigned presence) {
 EncounterSnapshot e;
 require(s.regionalActive(),"the encounter is active for the snapshot");
 e.id=s.regional->id(); e.maxHealth=s.regional->bossMaxHealth(); e.health=s.regional->bossHealth();
 e.ticks=static_cast<int>(s.regional->arena().ticks); e.state=s.regional->bossState(); e.stage=s.regional->susanoStage();
 e.bossX=s.regional->bossX(); e.bossZ=s.regional->bossZ();
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { const auto& p=s.regional->arena().players[i]; e.px[i]=p.x; e.pz[i]=p.z; e.php[i]=p.health; }
 return e;
}
void requireSameEncounter(const EncounterSnapshot& a,const EncounterSnapshot& b,unsigned presence,const char* what) {
 require(a.id==b.id,what);
 require(a.maxHealth==b.maxHealth && a.health==b.health,what);
 require(a.ticks==b.ticks,what);
 require(a.state==b.state && a.stage==b.stage,what);
 require(near(a.bossX,b.bossX) && near(a.bossZ,b.bossZ),what);
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) require(near(a.px[i],b.px[i]) && near(a.pz[i],b.pz[i]) && a.php[i]==b.php[i],what);
}
int masteryXpTotal(const Session& s) {
 int total=0;
 for(const auto& m:s.mastery) for(int xp:m.xp) total+=xp;
 return total;
}
// Every durable record serialization, in replayStateHash order (the
// 43-record v1 hash surface). Compared element-wise, not hashed, so
// a clear that disturbs any single record fails with the record
// index, not just a moved digest.
std::array<std::string,43> allRecords(const Session& s) {
 return {saveArenaState(s.arena),saveWorld(s.world),saveQuests(s.quests),saveProgress(s.progress),saveWorldClock(s.clock),saveNpcMemory(s.npcMemory),saveBossProgress(s.bossProgress),saveDomainState(s.domain),saveMealState(s.meal),saveLevels(s.levels),saveLoadouts(s.loadouts),saveMastery(s.mastery),saveOpeningState(s.opening),saveWeather(s.weather),saveWinter(s.winter),saveFortune(s.fortune),saveChats(s.chats),saveCat(s.cat),saveNarrative(s.story),saveHospital(s.hospital),saveCreditLog(s.creditLog),saveCampaign(s.campaign),saveNpcRoster(s.npcs),saveMissRamenExterior(s.missRamen),saveMissRamenInterior(s.missInterior),saveHurricaneBettysExterior(s.bettysExterior),saveHurricaneBettysInterior(s.bettysInterior),saveTotalityWall(s.totalityWall),saveWorcesterCommon(s.worcesterCommon),saveUnionStation(s.unionStation),saveMechanicsHall(s.mechanicsHall),saveBlackstoneCanal(s.blackstoneCanal),saveBancroftTower(s.bancroftTower),saveGreenHillPark(s.greenHillPark),saveAntiquarianSociety(s.antiquarianSociety),saveHistoricalEasterEggs(s.easterEggs),saveHistoricalMap(s.historicalMap),saveSouthbridgeNpcs(s.southbridgeNpcs),saveHistoricalNpcs(s.historicalNpcs),saveConvergence(s.convergence),saveBrothWalkers(s.brothWalkers),saveStuggle(s.stuggle),saveTurtleBoy(s.turtle)};
}
} // namespace
int main() {
 // --- Restart: a regional seal fight, two players ---
 {
  HEAP_SESSION(s); const unsigned presence=3;
  require(s.startRegionalFight(BossId::CensusHen,presence),"the Census Hen fight starts");
  const std::string bossAfterStart=saveBossProgress(s.bossProgress);
  skipIntro(s,presence);
  for(int t=0;t<30;++t) s.step(idle(),presence);
  require(s.regionalActive(),"the fight is still active after stepping");
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  const std::string clockBefore=saveWorldClock(s.clock);
  const std::string domainBefore=saveDomainState(s.domain);
  const std::string masteryBefore=saveMastery(s.mastery);
  const unsigned featuresBefore=s.knownPauseFeatures();
  const int arenaTicksBefore=static_cast<int>(s.regional->arena().ticks);
  require(arenaTicksBefore>0,"the stepped fight has advanced ticks");
  require(s.restartRegionalFight(presence),"restart rebuilds the regional fight");
  require(s.regionalActive(),"the rebuilt fight is active");
  require(saveBossProgress(s.bossProgress)==bossBefore,"RTBOSS is byte-identical across a restart");
  require(bossBefore==bossAfterStart,"stepping the fight changed no boss record");
  require(saveWorldClock(s.clock)==clockBefore,"the clock did not jump across a restart");
  require(saveDomainState(s.domain)==domainBefore,"the Domain record is unchanged across a restart");
  require(saveMastery(s.mastery)==masteryBefore,"restart drains no mastery XP");
  require(s.knownPauseFeatures()==featuresBefore,"the pause feature mask is unchanged across a restart");
  require(s.regional->id()==BossId::CensusHen,"the rebuilt fight is the same boss");
  require(s.regional->arena().ticks==0,"the rebuilt encounter starts at tick 0");
  require(s.regional->bossHealth()==s.regional->bossMaxHealth(),"the rebuilt encounter starts at full HP");
  HEAP_SESSION(fresh);
  require(fresh.startRegionalFight(BossId::CensusHen,presence),"the fresh comparison fight starts");
  requireSameEncounter(snap(s,presence),snap(fresh,presence),presence,"the rebuilt encounter equals fresh construction");
  // The rebuilt encounter behaves like a fresh one: same intro, same
  // thirty stepped ticks, same resulting state.
  skipIntro(s,presence); for(int t=0;t<30;++t) s.step(idle(),presence);
  skipIntro(fresh,presence); for(int t=0;t<30;++t) fresh.step(idle(),presence);
  requireSameEncounter(snap(s,presence),snap(fresh,presence),presence,"the rebuilt encounter steps like fresh construction");
  // A second restart is the same rebuild again.
  const std::string bossBefore2=saveBossProgress(s.bossProgress);
  require(s.restartRegionalFight(presence),"a second restart rebuilds again");
  require(saveBossProgress(s.bossProgress)==bossBefore2,"RTBOSS is byte-identical across a second restart");
  require(s.regional->arena().ticks==0,"the second rebuild starts at tick 0");
 }
 // --- Restart: a pig fight with trial state (Truffle Tyrant) ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  require(s.startRegionalFight(BossId::TruffleTyrant,presence),"the Truffle Tyrant fight starts");
  skipIntro(s,presence);
  for(int t=0;t<30;++t) s.step(idle(),presence);
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  const std::string clockBefore=saveWorldClock(s.clock);
  require(s.restartRegionalFight(presence),"restart rebuilds the pig fight");
  require(saveBossProgress(s.bossProgress)==bossBefore,"RTBOSS is byte-identical across a pig restart");
  require(saveWorldClock(s.clock)==clockBefore,"the clock did not jump across a pig restart");
  HEAP_SESSION(fresh);
  require(fresh.startRegionalFight(BossId::TruffleTyrant,presence),"the fresh pig fight starts");
  requireSameEncounter(snap(s,presence),snap(fresh,presence),presence,"the rebuilt pig encounter equals fresh construction");
  require(s.regional->bossTrial()==fresh.regional->bossTrial(),"the rebuilt trial state equals fresh construction");
 }
 // --- Restart: the Golden rematch (separate constructor, repeatable) ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  grantSeals(s);
  require(s.startGoldenRematch(presence),"the rematch starts with all seals");
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  skipIntro(s,presence);
  for(int t=0;t<30;++t) s.step(idle(),presence);
  const std::string clockBefore=saveWorldClock(s.clock);
  const auto& goldenBefore=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  require(!goldenBefore.defeated && goldenBefore.victoryCount==0,"the rematch marks no defeat before victory");
  require(s.restartRegionalFight(presence),"restart rebuilds the rematch");
  require(s.regional->id()==BossId::GoldenChicken,"the rebuilt fight is the rematch");
  require(saveBossProgress(s.bossProgress)==bossBefore,"RTBOSS is byte-identical across a rematch restart");
  require(saveWorldClock(s.clock)==clockBefore,"the clock did not jump across a rematch restart");
  HEAP_SESSION(fresh); grantSeals(fresh);
  require(fresh.startGoldenRematch(presence),"the fresh rematch starts");
  requireSameEncounter(snap(s,presence),snap(fresh,presence),presence,"the rebuilt rematch equals fresh construction");
 }
 // --- Restart: Susano (separate constructor, attempt counter) ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  openSusanoGate(s);
  require(s.startSusanoFight(presence),"the Susano fight starts with the gate open");
  require(s.bossProgress.susanoAttemptCount==1,"starting the fight counts one attempt");
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  for(int t=0;t<30;++t) s.step(idle(),presence); // no intro def: the fight steps directly
  require(s.cinematicDef==nullptr,"Susano runs no entrance cinematic");
  const std::string clockBefore=saveWorldClock(s.clock);
  require(s.restartRegionalFight(presence),"restart rebuilds the Susano fight");
  require(s.regional->id()==BossId::SusanoChicken,"the rebuilt fight is Susano");
  require(s.bossProgress.susanoAttemptCount==1,"restart does not count a second attempt");
  require(!s.bossProgress.susanoDefeated,"restart marks no Susano defeat");
  require(saveBossProgress(s.bossProgress)==bossBefore,"RTBOSS is byte-identical across a Susano restart");
  require(saveWorldClock(s.clock)==clockBefore,"the clock did not jump across a Susano restart");
  HEAP_SESSION(fresh); openSusanoGate(fresh);
  require(fresh.startSusanoFight(presence),"the fresh Susano fight starts");
  requireSameEncounter(snap(s,presence),snap(fresh,presence),presence,"the rebuilt Susano encounter equals fresh construction");
 }
 // --- Restart: presence re-latches, like the opening restart ---
 {
  HEAP_SESSION(s);
  require(s.startRegionalFight(BossId::Glassbeak,1),"the solo Glassbeak fight starts");
  skipIntro(s,1);
  require(s.restartRegionalFight(3),"restart with a larger presence rebuilds");
  HEAP_SESSION(fresh);
  require(fresh.startRegionalFight(BossId::Glassbeak,3),"the fresh three-player fight starts");
  require(s.regional->bossMaxHealth()==fresh.regional->bossMaxHealth(),"restart latches the HP table from the restart presence");
  require(s.regional->bossHealth()==fresh.regional->bossHealth(),"restart latches the HP pool from the restart presence");
 }
 // --- Restart: refused with no fight, and the guards leave the fight intact ---
 {
  HEAP_SESSION(empty);
  const std::string bossBefore=saveBossProgress(empty.bossProgress);
  const std::string clockBefore=saveWorldClock(empty.clock);
  require(!empty.restartRegionalFight(1),"restart with no fight refuses");
  require(saveBossProgress(empty.bossProgress)==bossBefore && saveWorldClock(empty.clock)==clockBefore,"a refused restart changes nothing");
  HEAP_SESSION(geno); require(geno.startRegionalFight(BossId::CensusHen,1),"the guard-test fight starts");
  skipIntro(geno,1);
  const int hpBefore=geno.regional->bossHealth();
  geno.genoScene.active=true;
  require(!geno.restartRegionalFight(1),"restart refuses during a Geno scene");
  require(geno.regionalActive() && geno.regional->bossHealth()==hpBefore,"a refused restart leaves the fight intact");
  geno.genoScene.active=false; geno.domainShowScene.active=true;
  require(!geno.restartRegionalFight(1),"restart refuses during the Domain show");
  require(geno.regionalActive(),"a refused restart leaves the fight intact");
  geno.domainShowScene.active=false;
  geno.fortune.campaign=true; geno.fortune.page=1; geno.opening.stage=OpeningStage::Fight;
  require(geno.fortuneBlocking(),"the fortune guard is armed");
  require(!geno.restartRegionalFight(1),"restart refuses while fortune blocks");
  require(geno.regionalActive(),"a refused restart leaves the fight intact");
 }
 // --- Restart: a refused restart never strands the player when the guards fail ---
 {
  HEAP_SESSION(s);
  require(s.startRegionalFight(BossId::CensusHen,1),"the guard-failure fight starts");
  // The boss is marked defeated out from under the live fight (the
  // only way the constructor guard can fail mid-fight): restart
  // refuses and the live fight survives.
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated=true;
  const int hpBefore=s.regional->bossHealth();
  require(!s.restartRegionalFight(1),"restart refuses when the constructor guard fails");
  require(s.regionalActive() && s.regional->bossHealth()==hpBefore,"the live fight survives a refused restart");
 }
 // --- Restart: during the entrance cinematic, the intro runs exactly once after ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  require(s.startRegionalFight(BossId::CensusHen,presence),"the mid-intro fight starts");
  s.step(idle(),presence); s.step(idle(),presence);
  require(s.cinematicDef!=nullptr,"the entrance cinematic is pending");
  const int hpBefore=s.regional->arena().players[0].health;
  require(s.restartRegionalFight(presence),"restart during the intro rebuilds");
  require(s.cinematicDef==nullptr,"restart clears the pending entrance cinematic");
  require(s.regional->arena().players[0].health==hpBefore,"restart applies no intro outcome");
  skipIntro(s,presence);
  require(s.regionalCinematicDoneThisFight,"the rebuilt fight ran its intro once");
  for(int t=0;t<120;++t) { s.step(idle(),presence); require(s.cinematicDef==nullptr,"no second intro re-arms after the restart"); }
  HEAP_SESSION(fresh);
  require(fresh.startRegionalFight(BossId::CensusHen,presence),"the fresh intro comparison starts");
  skipIntro(fresh,presence);
  require(s.regional->arena().players[0].health==fresh.regional->arena().players[0].health,"one intro deals one intro outcome, no more");
 }
 // --- Wipe path unchanged: no progress, gate cooldown re-armed ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  require(s.startRegionalFight(BossId::CensusHen,presence),"the wipe-test fight starts");
  const std::string bossAfterStart=saveBossProgress(s.bossProgress);
  skipIntro(s,presence);
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.regional->arena().players[i].health=0;
  s.step(idle(),presence);
  require(!s.regionalActive(),"the wipe ends the fight");
  // Pin updated with cause: a wipe intentionally records the defeat
  // (defeatCount +1, boss roster depth 2; regional_wipe_retry pins the
  // same). No defeated/victory/seal progress may move.
  {
   BossProgress expected; require(loadBossProgress(bossAfterStart,expected),"the pre-wipe progress reloads");
   expected.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeatCount+=1;
   require(saveBossProgress(s.bossProgress)==saveBossProgress(expected),"the wipe records only the defeat, no progress");
  }
  require(s.world.gateCooldown==30,"the wipe re-arms the gate cooldown");
 }
 // --- Stub: the list comes from kBossDefs, and only from kBossDefs ---
 {
  HEAP_SESSION(s);
  const std::string text=s.bossSuiteStubText();
  require(text.find("BOSS SUITE")!=std::string::npos,"the stub names the suite");
  require(text.find("Stub select screen")!=std::string::npos,"the stub marks itself as a stub");
  for(const auto& def:kBossDefs) {
   require(text.find(def.displayName)!=std::string::npos,"the stub lists every registry boss");
   require(text.find(def.district)!=std::string::npos,"the stub lists every registry district");
  }
  require(text.find("Geno")==std::string::npos,"the stub never names Geno");
  require(text.find("Kuru Kuru")==std::string::npos,"the stub never names Kuru Kuru");
  require(text.find("\xE2\x80\x94")==std::string::npos,"the stub text carries no em dash");
  require(text.find("Press Dodge")!=std::string::npos,"the stub names the Back input");
 }
 // --- Stub: zero world time, host-only Back, exit request ---
 {
  HEAP_SESSION(s); const unsigned presence=5; // P1 and P3
  s.enterBossSuiteStub();
  require(s.bossSuiteStub,"entering the stub sets the flag");
  const std::string clockBefore=saveWorldClock(s.clock);
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  for(int t=0;t<600;++t) s.step(idle(),presence);
  require(saveWorldClock(s.clock)==clockBefore,"the stub advances no clock in 600 ticks");
  require(saveBossProgress(s.bossProgress)==bossBefore,"the stub touches no boss progress");
  require(!s.regionalActive() && !s.world.exploring,"the stub starts no fight and no exploration");
  require(!s.bossSuiteStubExitRequested,"idle steps request no exit");
  auto nonHost=idle(); nonHost[2].dodge=true;
  for(int t=0;t<10;++t) s.step(nonHost,presence);
  require(!s.bossSuiteStubExitRequested,"a non-host Back edge requests no exit");
  auto hostDown=idle(); hostDown[0].dodge=true; hostDown[0].connected=false;
  s.step(hostDown,presence);
  require(!s.bossSuiteStubExitRequested,"a disconnected host requests no exit");
  auto host=idle(); host[0].dodge=true;
  s.step(host,presence);
  require(s.bossSuiteStubExitRequested,"the host Back edge requests exit");
  require(speakableText(s,presence).empty(),"the stub speaks nothing");
  HEAP_SESSION(plain);
  HEAP_SESSION(otherDefault);
  require(speakableText(plain,presence)==speakableText(otherDefault,presence),"the voice gate changes nothing outside the stub");
 }
 // --- Stub: no presence, no host, no exit, no crash ---
 {
  HEAP_SESSION(s);
  s.enterBossSuiteStub();
  auto dodge=idle(); dodge[0].dodge=true;
  for(int t=0;t<30;++t) s.step(dodge,0);
  require(!s.bossSuiteStubExitRequested,"no presence means no host and no exit");
 }
 // --- Exit hygiene: the reset clears the stub and restores defaults ---
 {
  HEAP_SESSION(s);
  s.enterBossSuiteStub();
  for(int t=0;t<30;++t) s.step(idle(),1);
  auto host=idle(); host[0].dodge=true; s.step(host,1);
  require(s.bossSuiteStubExitRequested,"the exit was requested before the reset");
  s=std::move(*std::make_unique<Session>()); // the exitBossSuite JNI assigns a default Session, exactly like newCampaign; heap-built, so no stack temporary (C9-2)
  require(!s.bossSuiteStub && !s.bossSuiteStubExitRequested,"the reset clears the stub flag and the exit request");
  HEAP_SESSION(freshDefault);
  require(saveWorldClock(s.clock)==saveWorldClock(freshDefault.clock),"the reset restores the default clock");
  require(saveBossProgress(s.bossProgress)==saveBossProgress(freshDefault.bossProgress),"the reset restores default boss progress");
  const std::string clockBefore=saveWorldClock(s.clock);
  for(int t=0;t<60;++t) s.step(idle(),1);
  require(saveWorldClock(s.clock)!=clockBefore,"stepping advances the clock again after the reset");
  require(s.startRegionalFight(BossId::CensusHen,1),"a campaign fight starts cleanly after the reset");
  require(masteryXpTotal(s)==0,"no mastery XP leaked through the stub");
 }
 // --- Fix round G1: the campaign-entry clear unfreezes a leaked stub flag ---
 {
  // A donor campaign with distinctive records: day 3, all seals, an
  // unlocked Domain, banked mastery XP, a leveled player, and a
  // campaign id. The overlay below restores the donor texts the way
  // GameActivity onSurfaceCreated does (begin*Restore, then restore,
  // in the same order, with the native post-restore steps), over a
  // session whose stub flag leaked from a suite activity that was
  // never finished: suite, pause, Controller Options, lobby
  // overlay, Continue. The overlay must not clear the flag (that is
  // the defect); the clear must reset only the three stub fields.
  HEAP_SESSION(donor);
  donor.arena=makeOpeningFight();
  donor.clock.day=3; donor.clock.minuteOfDay=600; donor.clock.tickInMinute=30;
  grantSeals(donor);
  require(unlockDomain(donor.domain),"the donor unlocks the Domain");
  require(grantMasteryXp(donor.mastery[0],kTechWokHei,25),"the donor banks mastery XP");
  donor.levels[0].level=5;
  donor.campaign.campaignId=987654321ull;
  HEAP_SESSION(s);
  s.enterBossSuiteStub();
  auto held=idle(); held[0].dodge=true;
  s.step(held,1); // the host holds Dodge: flag, latch, and exit request all set
  require(s.bossSuiteStub && s.bossSuiteStubDodgeHeld && s.bossSuiteStubExitRequested,"all three stub fields are set before the overlay");
  require(loadArenaState(saveArenaState(donor.arena),s.arena),"the arena record overlays");
  for(int i=0;i<12;i++) { s.arena.cancelActions(i); s.arena.players[i].connected=false; }
  s.arena.clearEvents(); s.applyBuilds();
  require(loadOpeningState(saveOpeningState(donor.opening),s.opening),"the opening record overlays");
  require(loadMealState(saveMealState(donor.meal),s.meal),"the meal record overlays");
  if(s.meal.counterOpen && !s.counterAllowed()) s.meal.counterOpen=false;
  s.beginProgressRestore(); require(loadProgress(saveProgress(donor.progress),s.progress),"the progress record overlays");
  s.beginLevelRestore(); require(s.restoreLevels(saveLevels(donor.levels)),"the levels record overlays");
  s.beginLoadoutRestore(); require(s.restoreLoadouts(saveLoadouts(donor.loadouts)),"the loadouts record overlays");
  s.beginMasteryRestore(); require(s.restoreMastery(saveMastery(donor.mastery)),"the mastery record overlays");
  s.beginProfileRestore(); require(s.restoreProfiles(storeSave(donor.profileStore)),"the profiles record overlays");
  s.beginCampaignRestore(); require(s.restoreCampaign(saveCampaign(donor.campaign)),"the campaign record overlays");
  require(s.restoreCreditLog(saveCreditLog(donor.creditLog)),"the credit log overlays");
  s.beginClockRestore(); require(s.restoreClock(saveWorldClock(donor.clock)),"the clock record overlays");
  s.beginStuggleRestore(); require(s.restoreStuggle(saveStuggle(donor.stuggle)),"the Stuggle record overlays");
  s.beginTurtleRestore(); require(s.restoreTurtle(saveTurtleBoy(donor.turtle)),"the Turtle record overlays");
  s.beginMissRamenRestore(); require(s.restoreMissRamen(saveMissRamenExterior(donor.missRamen)),"the Miss Ramen record overlays");
  s.beginMissInteriorRestore(); require(s.restoreMissInterior(saveMissRamenInterior(donor.missInterior)),"the Miss Ramen interior record overlays");
  s.beginTotalityWallRestore(); require(s.restoreTotalityWall(saveTotalityWall(donor.totalityWall)),"the Totality Wall record overlays");
  s.beginWorcesterCommonRestore(); require(s.restoreWorcesterCommon(saveWorcesterCommon(donor.worcesterCommon)),"the Worcester Common record overlays");
  s.beginUnionStationRestore(); require(s.restoreUnionStation(saveUnionStation(donor.unionStation)),"the Union Station record overlays");
  s.beginMechanicsHallRestore(); require(s.restoreMechanicsHall(saveMechanicsHall(donor.mechanicsHall)),"the Mechanics Hall record overlays");
  s.beginBlackstoneCanalRestore(); require(s.restoreBlackstoneCanal(saveBlackstoneCanal(donor.blackstoneCanal)),"the Blackstone Canal record overlays");
  s.beginBancroftTowerRestore(); require(s.restoreBancroftTower(saveBancroftTower(donor.bancroftTower)),"the Bancroft Tower record overlays");
  s.beginGreenHillParkRestore(); require(s.restoreGreenHillPark(saveGreenHillPark(donor.greenHillPark)),"the Green Hill Park record overlays");
  s.beginAntiquarianSocietyRestore(); require(s.restoreAntiquarianSociety(saveAntiquarianSociety(donor.antiquarianSociety)),"the Antiquarian Society record overlays");
  s.beginHistoricalEasterEggsRestore(); require(s.restoreHistoricalEasterEggs(saveHistoricalEasterEggs(donor.easterEggs)),"the historical Easter eggs record overlays");
  s.beginHistoricalMapRestore(); require(s.restoreHistoricalMap(saveHistoricalMap(donor.historicalMap)),"the historical map record overlays");
  s.beginBettysExteriorRestore(); require(s.restoreBettysExterior(saveHurricaneBettysExterior(donor.bettysExterior)),"the Bettys exterior record overlays");
  s.beginBettysInteriorRestore(); require(s.restoreBettysInterior(saveHurricaneBettysInterior(donor.bettysInterior)),"the Bettys interior record overlays");
  s.beginSouthbridgeNpcsRestore(); require(s.restoreSouthbridgeNpcs(saveSouthbridgeNpcs(donor.southbridgeNpcs)),"the Southbridge NPCs record overlays");
  s.beginHistoricalNpcsRestore(); require(s.restoreHistoricalNpcs(saveHistoricalNpcs(donor.historicalNpcs)),"the historical NPCs record overlays");
  s.beginConvergenceRestore(); require(s.restoreConvergence(saveConvergence(donor.convergence)),"the Convergence record overlays");
  s.beginBrothWalkersRestore(); require(s.restoreBrothWalkers(saveBrothWalkers(donor.brothWalkers)),"the Broth Walkers record overlays");
  s.beginNpcRestore(); require(s.restoreNpcs(saveNpcRoster(donor.npcs)),"the NPC roster overlays");
  s.beginNpcMemoryRestore(); require(s.restoreNpcMemory(saveNpcMemory(donor.npcMemory)),"the NPC memory record overlays");
  s.beginTechnocopiaRestore(); require(s.restoreTechnocopia(saveTechnocopia(donor.technocopia)),"the Technocopia record overlays");
  s.beginBossRestore(); require(s.restoreBossProgress(saveBossProgress(donor.bossProgress)),"the boss record overlays");
  s.beginDomainRestore(); require(s.restoreDomain(saveDomainState(donor.domain)),"the Domain record overlays");
  s.beginStoryRestore(); require(loadNarrative(saveNarrative(donor.story),s.story),"the story record overlays");
  s.beginCatRestore(); require(loadCat(saveCat(donor.cat),s.cat),"the cat record overlays");
  s.beginWeatherRestore(); require(loadWeather(saveWeather(donor.weather),s.weather),"the weather record overlays");
  s.beginCookingRestore(); require(s.restoreCooking(saveCooking(donor.cooking)),"the cooking record overlays");
  s.beginCustomerRestore(); require(s.restoreCustomer(saveCustomer(donor.customer)),"the customer record overlays");
  s.beginWorldRestore(); require(s.restoreWorldState(saveWorld(donor.world)),"the world record overlays");
  s.beginWinterRestore(); require(loadWinter(saveWinter(donor.winter),s.winter),"the winter record overlays"); s.syncHandBuiltQuestMirrors();
  s.beginChatRestore(); require(loadChats(saveChats(donor.chats),s.chats),"the chats record overlays");
  s.beginQuestRestore(); require(loadQuests(saveQuests(donor.quests),s.quests),"the quest record overlays"); s.derivePressureChallengePending(); s.syncHandBuiltQuestMirrors();
  s.beginHospitalRestore(); require(loadHospital(saveHospital(donor.hospital),s.hospital),"the hospital record overlays");
  s.beginFortuneRestore(); require(loadFortune(saveFortune(donor.fortune),s.fortune),"the fortune record overlays"); s.syncHandBuiltQuestMirrors();
  require(s.clock.day==3 && s.clock.minuteOfDay==600,"the overlay lands the donor clock");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated,"the overlay lands the donor seals");
  require(s.domain.domainUnlocked,"the overlay lands the donor Domain unlock");
  require(s.mastery[0].xp[kTechWokHei]==25,"the overlay lands the donor mastery XP");
  require(s.levels[0].level==5,"the overlay lands the donor level");
  require(s.campaign.campaignId==987654321ull,"the overlay lands the donor campaign id");
  require(s.bossSuiteStub && s.bossSuiteStubDodgeHeld && s.bossSuiteStubExitRequested,"the overlay clears no stub field: the leak survives the restore block");
  const auto before=allRecords(s);
  s.clearBossSuiteStub(); // the clearBossSuiteStub JNI calls this method
  require(!s.bossSuiteStub && !s.bossSuiteStubDodgeHeld && !s.bossSuiteStubExitRequested,"the clear resets all three stub fields");
  const auto after=allRecords(s);
  for(std::size_t i=0;i<before.size();++i) require(before[i]==after[i],"the clear changes no record serialization");
  const std::string clockBefore=saveWorldClock(s.clock);
  for(int t=0;t<60;++t) s.step(idle(),1);
  require(saveWorldClock(s.clock)!=clockBefore,"stepping advances the clock after the clear");
  require(!s.bossSuiteStub,"the stub flag stays clear while stepping");
  require(!s.startRegionalFight(BossId::Glassbeak,1),"a defeated seal boss still refuses after the clear");
  require(s.startRegionalFight(BossId::TruffleTyrant,1),"a campaign fight starts cleanly after the clear");
 }
 // --- Fix round: a host disconnect hands the stub screen to the next connected slot ---
 {
  HEAP_SESSION(s); const unsigned presence=5; // P1 and P3
  s.enterBossSuiteStub();
  auto dropped=idle(); dropped[0].connected=false; dropped[2].dodge=true;
  s.step(dropped,presence);
  require(s.bossSuiteStubExitRequested,"the next connected slot's Back edge requests exit after the host disconnects");
 }
 // --- Fix round: a reconnected host resumes driving the stub screen ---
 {
  HEAP_SESSION(s); const unsigned presence=5; // P1 and P3
  s.enterBossSuiteStub();
  auto dropped=idle(); dropped[0].connected=false;
  s.step(dropped,presence);
  require(!s.bossSuiteStubExitRequested,"no exit while the host is disconnected and nobody presses Back");
  auto back=idle(); back[0].connected=true; back[2].dodge=true;
  s.step(back,presence);
  require(!s.bossSuiteStubExitRequested,"the reconnected host resumes: a non-host Back edge requests no exit");
  auto host=idle(); host[0].dodge=true;
  s.step(host,presence);
  require(s.bossSuiteStubExitRequested,"the reconnected host's Back edge requests exit");
 }
 // --- Fix round: every slot disconnected means no host and no exit ---
 {
  HEAP_SESSION(s); const unsigned presence=5;
  s.enterBossSuiteStub();
  auto dark=idle(); dark[0].connected=false; dark[2].connected=false; dark[0].dodge=true; dark[2].dodge=true;
  for(int t=0;t<30;++t) s.step(dark,presence);
  require(!s.bossSuiteStubExitRequested,"no connected slot means no host and no exit");
 }
 // --- Fix round F3: a spent Domain charge survives a regional restart ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  require(unlockDomain(s.domain),"the Domain unlocks before the fight");
  require(s.startRegionalFight(BossId::CensusHen,presence),"the Census Hen fight starts");
  skipIntro(s,presence);
  s.step(idle(),presence); // release the Square press that challenged the boss
  auto use=idle(); use[0].interact=true;
  s.step(use,presence);
  require(!s.domain.domainChargeAvailable && s.domain.domainLastSpentDay==s.domain.worldDay,"the interact edge spends the daily charge");
  require(s.regional->arena().domainActive,"the spent charge lights the arena");
  const std::string domainBefore=saveDomainState(s.domain);
  require(s.restartRegionalFight(presence),"restart rebuilds the fight after the spend");
  require(!s.domain.domainChargeAvailable,"the charge stays spent across a restart");
  require(!canUseDomain(s.domain),"no second Domain use follows the restart");
  require(saveDomainState(s.domain)==domainBefore,"RTDOMAIN is byte-identical across a restart after a spend");
  require(!s.regional->arena().domainActive,"the rebuilt arena starts without the Domain");
  skipIntro(s,presence); // the rebuilt fight runs its own intro before the second use attempt
  s.step(idle(),presence);
  s.step(use,presence);
  require(!s.regional->arena().domainActive,"the rebuilt fight cannot re-light a spent charge");
  require(saveDomainState(s.domain)==domainBefore,"RTDOMAIN is unchanged by the refused second use");
 }
 // --- Fix round F4: banked mastery XP survives a regional restart ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  require(s.startRegionalFight(BossId::CensusHen,presence),"the Census Hen fight starts");
  skipIntro(s,presence);
  const int wokBefore=s.mastery[0].xp[kTechWokHei];
  s.regional->arena().masteryXp[0][kTechWokHei]=5; // an arena grant, banked by the next drain
  s.step(idle(),presence); // stepRegionalFight drains the arena accumulator
  require(s.mastery[0].xp[kTechWokHei]==wokBefore+5,"the drain banks the arena grant");
  require(s.regional->arena().masteryXp[0][kTechWokHei]==0,"the drain empties the arena accumulator");
  const int bankedTotal=masteryXpTotal(s);
  require(bankedTotal>0,"mastery XP is banked before the restart");
  const std::string masteryBefore=saveMastery(s.mastery);
  require(s.restartRegionalFight(presence),"restart rebuilds the fight after the bank");
  require(s.mastery[0].xp[kTechWokHei]==wokBefore+5,"the banked XP is retained across a restart");
  require(masteryXpTotal(s)==bankedTotal,"no banked XP is lost or gained across a restart");
  require(saveMastery(s.mastery)==masteryBefore,"RTMASTERY is byte-identical across a restart after a bank");
  require(s.regional->arena().masteryXp[0][kTechWokHei]==0,"the rebuilt arena starts with an empty accumulator");
  for(int t=0;t<30;++t) s.step(idle(),presence);
  require(s.mastery[0].xp[kTechWokHei]==wokBefore+5,"stepping the rebuilt fight banks nothing twice");
 }
 // --- Fix round: the Susano Domain flag survives a restart ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  require(unlockDomain(s.domain),"the Domain unlocks before the Susano gate");
  openSusanoGate(s);
  // openSusanoGate records a charge spent on day 1; a new day
  // restores the charge for this attempt. worldDay moves to day 2
  // so the restored charge is a valid state: a charge cannot be
  // both available and spent on the same day.
  s.domain.worldDay=2; s.domain.domainChargeAvailable=true;
  require(susanoGateOpen(s.bossProgress,s.domain),"the Susano gate stays open with the restored charge");
  require(s.startSusanoFight(presence),"the Susano fight starts with the gate open");
  require(!s.bossProgress.susanoDomainUsedThisAttempt,"the flag starts clear for the new attempt");
  s.step(idle(),presence); // release the Square press that accepted the choice
  auto use=idle(); use[0].interact=true;
  s.step(use,presence);
  require(!s.domain.domainChargeAvailable,"the interact edge spends the charge in the Susano fight");
  require(s.bossProgress.susanoDomainUsedThisAttempt,"spending the Domain marks the attempt");
  require(s.regional->arena().domainActive,"the spent charge lights the Susano arena");
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  const std::string domainBefore=saveDomainState(s.domain);
  require(s.restartRegionalFight(presence),"restart rebuilds the Susano fight after the spend");
  // Tension, recorded: the flag is named "this attempt", and a
  // restart rebuilds the encounter, yet the restart restores the
  // pre-restart boss record, so the flag stays set. Restart is a
  // rebuild of the same attempt, not a new attempt: the attempt
  // counter likewise stays at one. If Boss ever rules a restart a
  // new attempt, this pin and the counter pin change together.
  require(s.bossProgress.susanoDomainUsedThisAttempt,"restart keeps the Domain-spent mark for the attempt");
  require(s.bossProgress.susanoAttemptCount==1,"restart counts no second attempt");
  require(saveBossProgress(s.bossProgress)==bossBefore,"RTBOSS is byte-identical across a Susano restart after a spend");
  require(saveDomainState(s.domain)==domainBefore,"RTDOMAIN is byte-identical across a Susano restart after a spend");
  require(!s.regional->arena().domainActive,"the rebuilt Susano arena starts without the Domain");
 }
 std::cout<<"boss suite S0 checks="<<checks<<" PASS\n";
 return 0;
}

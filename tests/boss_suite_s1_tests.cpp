// Boss Suite Batch S1: the suite core. The select state machine
// (20 rows since S2 added the Opening row, tier picker, host rule), the guard-free
// encounter entry, tier presets, per-tick suppression (Domain,
// mastery, participation), the timer, results latching, retry and
// abandon, idempotent entry, camera parity, video disarm, suite
// text, and voice silence. Save isolation across a full suite
// session lives in boss_suite_s1_isolation_tests.cpp. The S0 stub
// API compatibility pins live in boss_suite_s0_tests.cpp, which
// must stay green unmodified.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include "gameplay/voice_text.h"
// Stack (C9-2, see boss_suite_s0_tests.cpp): Session is ~30KB and
// MSVC gives each declaration its own stack slot, so heap-allocate
// every test Session behind a reference.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss suite S1 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
Inputs stickSlot(int slot,float x,float z) { Inputs in=idle(); in[static_cast<std::size_t>(slot)].x=x; in[static_cast<std::size_t>(slot)].z=z; return in; }
Inputs pressSlot(int slot,bool interact,bool dodge) { Inputs in=idle(); in[static_cast<std::size_t>(slot)].interact=interact; in[static_cast<std::size_t>(slot)].dodge=dodge; return in; }
// One navigation excursion plus the release step that re-arms the
// latch, so repeated calls step one row each.
void navStep(Session& s,unsigned presence,float z) { s.step(stickSlot(0,0.f,z),presence); s.step(idle(),presence); }
void tierStep(Session& s,unsigned presence,float x) { s.step(stickSlot(0,x,0.f),presence); s.step(idle(),presence); }
// RT-8: a Confirm on boss select opens the item loadout; the second
// Confirm (focus starts on Start fight) launches with the default kits.
void confirmStep(Session& s,unsigned presence) { const bool fromSelect=s.suite.screen==SuiteScreen::Select; s.step(pressSlot(0,true,false),presence); s.step(idle(),presence); if(fromSelect && s.suite.screen==SuiteScreen::Loadout) { s.step(pressSlot(0,true,false),presence); s.step(idle(),presence); } }
void dodgeStep(Session& s,unsigned presence) { s.step(pressSlot(0,false,true),presence); s.step(idle(),presence); }
// Drive the select screen to a row and launch it, the way a player
// would: repeated down-steps from the top, then one Confirm press.
// No release step follows: the fight must sit at tick 0 on return.
void launchRow(Session& s,unsigned presence,int row) {
 for(int i=0;i<row;i++) navStep(s,presence,1.f);
 require(s.suite.selection==row,"the select screen reaches the driven row");
 s.step(pressSlot(0,true,false),presence); s.step(idle(),presence); // RT-8: the first Confirm opens the item loadout
 require(s.suite.screen==SuiteScreen::Loadout,"Confirm opens the item loadout");
 s.step(pressSlot(0,true,false),presence);
 require(s.suite.screen==SuiteScreen::Fight,"Confirm launches the fight");
}
// Force a victory: the boss at zero HP resolves on the next step.
// Returns the arena tick count observed just before the killing step.
std::uint64_t forceVictory(Session& s,unsigned presence) {
 std::uint64_t pre=0;
 for(int i=0;i<10 && s.regionalActive();i++) { pre=s.regional->arena().ticks; s.regional->setBossHealth(0); s.step(idle(),presence); }
 require(!s.regionalActive() && s.suite.screen==SuiteScreen::Results,"the zero-HP boss resolves to the results screen");
 require(s.suite.resultVictory,"the resolution is a victory");
 return pre;
}
// Force a wipe: every present player at zero HP resolves on the
// next step.
void forceWipe(Session& s,unsigned presence) {
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.regional->arena().players[i].health=0;
 for(int i=0;i<10 && s.regionalActive();i++) s.step(idle(),presence);
 require(!s.regionalActive() && s.suite.screen==SuiteScreen::Results,"the wipe resolves to the results screen");
 require(!s.suite.resultVictory,"the resolution is a defeat");
}
// Defeat every regional chicken (all fourteen seals). Copied from
// the S0 suite: a defeated record needs encountered + bestPhase>=1
// to stay valid.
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
// Resolve the regional entrance cinematic the way a player would.
// Copied from the S0 suite; campaign controls only (suite fights
// skip the entrance).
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
bool levelEquals(const CharacterLevel& a,const CharacterLevel& b) {
 return a.level==b.level && a.xp==b.xp && a.attributes==b.attributes && a.bossWins==b.bossWins && a.repeatWins==b.repeatWins;
}
bool loadoutEquals(const PlayerLoadout& a,const PlayerLoadout& b) {
 return a.bowl==b.bowl && a.ingredients==b.ingredients && a.techniques==b.techniques && a.ownedBowls==b.ownedBowls && a.ownedIngredients==b.ownedIngredients && a.ownedTechniques==b.ownedTechniques;
}
int equippedTechniqueCount(const PlayerLoadout& l) { int n=0; for(int t:l.techniques) if(t>=0) n++; return n; }
// Every durable record serialization, in replayStateHash order (the
// 43-record v1 hash surface). Copied from the S0 suite.
std::array<std::string,43> allRecords(const Session& s) {
 return {saveArenaState(s.arena),saveWorld(s.world),saveQuests(s.quests),saveProgress(s.progress),saveWorldClock(s.clock),saveNpcMemory(s.npcMemory),saveBossProgress(s.bossProgress),saveDomainState(s.domain),saveMealState(s.meal),saveLevels(s.levels),saveLoadouts(s.loadouts),saveMastery(s.mastery),saveOpeningState(s.opening),saveWeather(s.weather),saveWinter(s.winter),saveFortune(s.fortune),saveChats(s.chats),saveCat(s.cat),saveNarrative(s.story),saveHospital(s.hospital),saveCreditLog(s.creditLog),saveCampaign(s.campaign),saveNpcRoster(s.npcs),saveMissRamenExterior(s.missRamen),saveMissRamenInterior(s.missInterior),saveHurricaneBettysExterior(s.bettysExterior),saveHurricaneBettysInterior(s.bettysInterior),saveTotalityWall(s.totalityWall),saveWorcesterCommon(s.worcesterCommon),saveUnionStation(s.unionStation),saveMechanicsHall(s.mechanicsHall),saveBlackstoneCanal(s.blackstoneCanal),saveBancroftTower(s.bancroftTower),saveGreenHillPark(s.greenHillPark),saveAntiquarianSociety(s.antiquarianSociety),saveHistoricalEasterEggs(s.easterEggs),saveHistoricalMap(s.historicalMap),saveSouthbridgeNpcs(s.southbridgeNpcs),saveHistoricalNpcs(s.historicalNpcs),saveConvergence(s.convergence),saveBrothWalkers(s.brothWalkers),saveStuggle(s.stuggle),saveTurtleBoy(s.turtle)};
}
} // namespace
int main() {
 // --- Row table, phase-count table, row labels ---
 {
  require(kSuiteRowCount==20,"S2 lists 20 rows: 19 encounters plus the Opening fight");
  require(kSuiteOpeningRow==14,"the Opening row sits at the Golden Chicken registry position");
  for(int i=0;i<kSuiteRowCount;i++) {
   const BossId id=suiteRowBoss(i);
   require(bossDef(id)!=nullptr,"every row resolves a registry definition");
   if(i<kSuiteOpeningRow) {
    require(static_cast<int>(id)==i,"rows before the Opening row follow registry order");
    require(suiteRowKind(i)==SuiteFightKind::Encounter,"rows before the Opening row launch encounters");
   } else if(i==kSuiteOpeningRow) {
    require(id==BossId::GoldenChicken,"the Opening row names the Golden Chicken");
    require(suiteRowKind(i)==SuiteFightKind::Opening,"the Opening row launches the opening fight");
   } else if(i==kSuiteOpeningRow+1) {
    require(id==BossId::GoldenChicken,"the row after the Opening row names the Golden Chicken rematch");
    require(suiteRowKind(i)==SuiteFightKind::Encounter,"the rematch row launches an encounter");
   } else {
    require(static_cast<int>(id)==i-1,"rows after the Golden rows shift by one from the BossId index");
    require(suiteRowKind(i)==SuiteFightKind::Encounter,"rows after the Golden rows launch encounters");
   }
  }
  require(suiteRowBoss(kSuiteRowCount-1)==BossId::SusanoChicken,"the last row is Susano");
  require(suiteRowKind(-1)==SuiteFightKind::Encounter,"an out-of-range row kind reads Encounter");
  require(suiteRowBoss(-1)==BossId::KettleWarden,"an out-of-range row clamps to the first boss");
  require(suiteRowBoss(20)==BossId::KettleWarden,"an out-of-range row clamps to the first boss");
  require(suitePhaseCount(SuiteFightKind::Opening,BossId::GoldenChicken)==3,"the Opening row carries 3 phases for S2");
  require(suitePhaseCount(SuiteFightKind::Encounter,BossId::GoldenChicken)==3,"the rematch carries 3 phases");
  require(suitePhaseCount(SuiteFightKind::Encounter,BossId::SusanoChicken)==5,"Susano carries 5 stages");
  for(int i=0;i<kSuiteRowCount;i++) {
   const BossId id=suiteRowBoss(i);
   if(id==BossId::GoldenChicken || id==BossId::SusanoChicken) continue;
   require(suitePhaseCount(SuiteFightKind::Encounter,id)==1,"every other encounter is a single pool");
   require(std::string(suiteRowPhaseLabel(id))=="1 pool","every other row reads 1 pool");
  }
  require(std::string(suiteRowPhaseLabel(BossId::GoldenChicken))=="3 phases","the rematch row reads 3 phases");
  require(std::string(suiteRowPhaseLabel(BossId::SusanoChicken))=="5 stages","the Susano row reads 5 stages");
 }
 // --- Timer formatter: ticks to M:SS.cc, truncated ---
 {
  require(formatSuiteTime(0)=="0:00.00","zero ticks formats zero");
  require(formatSuiteTime(30)=="0:00.50","thirty ticks formats half a second");
  require(formatSuiteTime(59)=="0:00.98","fifty-nine ticks truncates to .98");
  require(formatSuiteTime(60)=="0:01.00","sixty ticks formats one second");
  require(formatSuiteTime(90)=="0:01.50","ninety ticks formats one and a half seconds");
  require(formatSuiteTime(3599)=="0:59.98","3599 ticks truncates to 59.98");
  require(formatSuiteTime(3600)=="1:00.00","3600 ticks formats one minute");
  require(formatSuiteTime(3661)=="1:01.01","3661 ticks formats 1:01.01");
  require(formatSuiteTime(60000)=="16:40.00","60000 ticks formats 16:40.00");
  require(formatSuiteTime(1000000)=="277:46.66","a result past the snapshot wrap still formats from full ticks");
 }
 // --- Tier presets: levels, spreads, slots, minLevels, owned bits ---
 {
  const CharacterLevel fresh=suiteTierLevel(SuiteTier::Fresh);
  require(fresh.level==1,"Fresh is level 1");
  require(levelEquals(fresh,CharacterLevel{}),"Fresh is the session default level");
  const CharacterLevel seasoned=suiteTierLevel(SuiteTier::Seasoned);
  require(seasoned.level==25,"Seasoned is level 25");
  int seasonedPoints=0; for(int a:seasoned.attributes) { require(a>=0 && a<=20,"every Seasoned attribute is within the cap"); seasonedPoints+=a; }
  require(seasonedPoints==24,"Seasoned spends exactly 24 attribute points");
  const CharacterLevel maxed=suiteTierLevel(SuiteTier::Maxed);
  require(maxed.level==50,"Maxed is level 50");
  int maxedPoints=0; for(int a:maxed.attributes) { require(a>=0 && a<=20,"every Maxed attribute is within the cap"); maxedPoints+=a; }
  require(maxedPoints==49,"Maxed spends exactly 49 attribute points");
  for(SuiteTier tier:{SuiteTier::Fresh,SuiteTier::Seasoned,SuiteTier::Maxed}) {
   const CharacterLevel level=suiteTierLevel(tier);
   const PlayerLoadout loadout=suiteTierLoadout(tier);
   const TechniqueMastery mastery=suiteTierMastery(tier);
   require(validLoadout(level,loadout),"the tier loadout is valid at the tier level");
   require(equippedTechniqueCount(loadout)<=techniqueSlotsForLevel(level.level),"the tier respects its technique slots");
   require(validMastery(mastery),"the tier mastery is valid");
   require(validBuild(computePlayerBuild(level,loadout,&mastery)),"the tier build is valid");
   for(int t:loadout.techniques) if(t>=0) {
    require(kTechniques[static_cast<std::size_t>(t)].minLevel<=level.level,"every equipped technique meets its minLevel");
    require((loadout.ownedTechniques&(1u<<static_cast<unsigned>(t)))!=0,"every equipped technique is owned");
   }
   for(int i:loadout.ingredients) if(i>=0) require((loadout.ownedIngredients&(1u<<static_cast<unsigned>(i)))!=0,"every equipped ingredient is owned");
   require((loadout.ownedBowls&(1u<<static_cast<unsigned>(loadout.bowl)))!=0,"the equipped bowl is owned");
   const int equilibrium=techniqueIndex("ajitama_equilibrium");
   bool hasEquilibrium=false; for(int t:loadout.techniques) if(t==equilibrium) hasEquilibrium=true;
   if(tier==SuiteTier::Seasoned) require(!hasEquilibrium,"Seasoned excludes equilibrium (minLevel 50)");
   if(tier==SuiteTier::Maxed) require(hasEquilibrium,"Maxed equips equilibrium at level 50");
   const int expectedXp=tier==SuiteTier::Fresh?0:tier==SuiteTier::Seasoned?30:kMasteryMaxXp;
   for(int t:loadout.techniques) if(t>=0) require(mastery.xp[static_cast<std::size_t>(t)]==expectedXp,"equipped techniques carry the tier mastery XP");
   for(std::size_t t=0;t<mastery.xp.size();t++) { bool equipped=false; for(int e:loadout.techniques) if(e==static_cast<int>(t)) equipped=true; if(!equipped) require(mastery.xp[t]==0,"unequipped techniques carry no mastery XP"); }
  }
  require(loadoutEquals(suiteTierLoadout(SuiteTier::Fresh),startingLoadout()),"Fresh is the starting loadout");
  require(suiteTierSoy(SuiteTier::Fresh)==Soy::None,"Fresh fights sauceless");
  require(suiteTierSoy(SuiteTier::Seasoned)==Soy::Aged,"Seasoned takes Aged soy");
  require(suiteTierSoy(SuiteTier::Maxed)==Soy::Harmony,"Maxed takes Harmony soy");
  for(SuiteTier tier:{SuiteTier::Fresh,SuiteTier::Seasoned,SuiteTier::Maxed}) {
   const unsigned owned=suiteTierSoyOwned(tier);
   require((owned&1u)!=0,"bit 0 (None) is always owned");
   require((owned&(1u<<static_cast<unsigned>(suiteTierSoy(tier))))!=0,"the tier soy is owned");
  }
  require(std::string(suiteTierName(SuiteTier::Fresh))=="Fresh","the Fresh tier names itself");
  require(std::string(suiteTierName(SuiteTier::Seasoned))=="Seasoned","the Seasoned tier names itself");
  require(std::string(suiteTierName(SuiteTier::Maxed))=="Maxed","the Maxed tier names itself");
  require(suiteTierNext(SuiteTier::Fresh)==SuiteTier::Seasoned && suiteTierNext(SuiteTier::Seasoned)==SuiteTier::Maxed && suiteTierNext(SuiteTier::Maxed)==SuiteTier::Fresh,"tier cycling wraps forward");
  require(suiteTierPrev(SuiteTier::Fresh)==SuiteTier::Maxed && suiteTierPrev(SuiteTier::Maxed)==SuiteTier::Seasoned && suiteTierPrev(SuiteTier::Seasoned)==SuiteTier::Fresh,"tier cycling wraps backward");
 }
 // --- Entry: priming, preset install, mirrors, idempotency ---
 {
  HEAP_SESSION(s);
  require(!s.opening.fightReady(),"a fresh session starts in opening dialogue");
  s.enterBossSuite();
  require(s.suite.active,"entry activates the suite");
  require(s.opening.fightReady(),"entry primes the opening to the Fight stage");
  require(saveOpeningState(s.opening)==saveOpeningState(MarketOpening::afterOrder()),"entry primes exactly afterOrder()");
  require(s.suite.screen==SuiteScreen::Select,"entry lands on the select screen");
  require(s.suite.tier==SuiteTier::Fresh,"entry defaults to the Fresh tier");
  require(s.suite.selection==0,"entry selects the first row");
  require(s.bossSuiteStub && !s.bossSuiteStubDodgeHeld && !s.bossSuiteStubExitRequested,"the S0 mirrors track the real struct at entry");
  require(s.progress.kind==RunKind::Rematch,"the preset install sets kind Rematch so combatSoy applies");
  require(validProgress(s.progress),"the installed progress record is valid");
  require(validLevels(s.levels),"the installed levels are valid");
  for(int i=0;i<12;i++) {
   require(s.levels[static_cast<std::size_t>(i)].level==1,"every slot installs the Fresh level");
   require(loadoutEquals(s.loadouts[static_cast<std::size_t>(i)],startingLoadout()),"every slot installs the Fresh loadout");
   require(validLoadout(s.levels[static_cast<std::size_t>(i)],s.loadouts[static_cast<std::size_t>(i)]),"every installed slot loadout is valid");
   require(s.progress.combatSoy(static_cast<unsigned>(i))==Soy::None,"every slot fights sauceless at Fresh");
   for(int xp:s.mastery[static_cast<std::size_t>(i)].xp) require(xp==0,"every slot installs zero mastery at Fresh");
  }
  require(!s.bossFightActive(),"bossFightActive is false on the select screen");
  // Idempotency: a second entry repairs clobbered opening and slot
  // state without resetting suite progress.
  navStep(s,1,1.f);
  tierStep(s,1,1.f);
  require(s.suite.selection==1 && s.suite.tier==SuiteTier::Seasoned,"navigation and tier state are set before re-entry");
  s.opening=MarketOpening{};
  s.levels[0].level=50;
  s.enterBossSuite();
  require(s.opening.fightReady(),"re-entry re-primes a clobbered opening");
  require(s.suite.selection==1 && s.suite.tier==SuiteTier::Seasoned,"re-entry preserves selection and tier");
  require(s.levels[0].level==25,"re-entry re-installs the current tier preset over clobbered slot state");
  // The S0 wrapper forwards to the real entry.
  HEAP_SESSION(w);
  w.enterBossSuiteStub();
  require(w.suite.active && w.opening.fightReady(),"the S0 wrapper enters the real suite");
  require(w.bossSuiteStub,"the wrapper sets the mirror flag");
  // The campaign-entry clear resets only the struct and mirrors.
  w.clearBossSuiteStub();
  require(!w.suite.active && !w.bossSuiteStub && !w.bossSuiteStubDodgeHeld && !w.bossSuiteStubExitRequested,"the clear resets the struct and the mirrors");
  require(w.opening.fightReady(),"the clear does not un-prime the opening (the restore overlay owns it)");
 }
 // --- Preset install per tier, all slots, exact re-install ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  for(SuiteTier tier:{SuiteTier::Seasoned,SuiteTier::Maxed,SuiteTier::Fresh}) {
   s.installSuitePreset(tier);
   require(validLevels(s.levels),"the installed levels are valid");
   require(validProgress(s.progress),"the installed progress is valid");
   for(int i=0;i<12;i++) {
    const std::size_t idx=static_cast<std::size_t>(i);
    require(levelEquals(s.levels[idx],suiteTierLevel(tier)),"every slot installs the tier level");
    require(loadoutEquals(s.loadouts[idx],suiteTierLoadout(tier)),"every slot installs the tier loadout");
    require(s.mastery[idx].xp==suiteTierMastery(tier).xp,"every slot installs the tier mastery");
    require(validLoadout(s.levels[idx],s.loadouts[idx]),"every installed slot loadout is valid");
    require(validBuild(computePlayerBuild(s.levels[idx],s.loadouts[idx],&s.mastery[idx])),"every installed slot build is valid");
    require(s.progress.combatSoy(static_cast<unsigned>(i))==suiteTierSoy(tier),"combatSoy returns the tier soy at every slot");
   }
  }
  // Fresh re-install after Maxed is exactly the session default.
  HEAP_SESSION(fresh);
  require(saveLevels(s.levels)==saveLevels(fresh.levels),"Fresh re-install restores default levels");
  require(saveLoadouts(s.loadouts)==saveLoadouts(fresh.loadouts),"Fresh re-install restores default loadouts");
  require(saveMastery(s.mastery)==saveMastery(fresh.mastery),"Fresh re-install restores default mastery");
  require(s.progress.kind==RunKind::Rematch,"Fresh re-install keeps kind Rematch");
 }
 // --- State machine: nav wrap, hysteresis, host rule, handover ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.enterBossSuite();
  navStep(s,presence,-1.f);
  require(s.suite.selection==kSuiteRowCount-1,"up from the first row wraps to the last");
  navStep(s,presence,1.f);
  require(s.suite.selection==0,"down from the last row wraps to the first");
  for(int i=0;i<5;i++) navStep(s,presence,1.f);
  require(s.suite.selection==5,"five down-steps reach row five");
  // A held stick fires once: the latch holds through the excursion.
  s.step(stickSlot(0,0.f,1.f),presence);
  require(s.suite.selection==6,"the held stick fires its first edge");
  for(int t=0;t<10;t++) s.step(stickSlot(0,0.f,1.f),presence);
  require(s.suite.selection==6,"the held stick fires no second edge");
  s.step(idle(),presence);
  s.step(stickSlot(0,0.f,1.f),presence);
  require(s.suite.selection==7,"release re-arms the latch");
  s.step(idle(),presence);
  // The mid-zone holds the latch without firing: jitter between the
  // fire threshold (0.5) and the re-arm threshold (0.3) neither
  // steps nor re-arms.
  s.step(stickSlot(0,0.f,1.f),presence);
  require(s.suite.selection==8,"the excursion fires");
  s.step(stickSlot(0,0.f,0.4f),presence);
  require(s.suite.selection==8,"the mid-zone steps nothing");
  s.step(stickSlot(0,0.f,1.f),presence);
  require(s.suite.selection==8,"the mid-zone does not re-arm");
  s.step(idle(),presence);
  // A non-host stick is ignored on the screens.
  HEAP_SESSION(multi); const unsigned presence5=5; // P1 and P3
  multi.enterBossSuite();
  for(int t=0;t<3;t++) { multi.step(stickSlot(2,0.f,1.f),presence5); multi.step(idle(),presence5); }
  require(multi.suite.selection==0,"a non-host stick never moves the selection");
  // Host change preserves the selection; the new host drives.
  navStep(multi,presence5,1.f);
  navStep(multi,presence5,1.f);
  require(multi.suite.selection==2,"the host moves the selection");
  auto dropped=idle(); dropped[0].connected=false;
  multi.step(dropped,presence5); // P1 drops; P3 is the host now
  require(multi.suite.selection==2,"a host change preserves the selection");
  require(multi.suite.lastHost==2,"the host is the lowest present AND connected slot");
  auto p3down=idle(); p3down[0].connected=false; p3down[2].z=1.f;
  multi.step(p3down,presence5);
  require(multi.suite.selection==3,"the new host drives the selection");
  // Held-across-handover: the single global latch (the S0 shape)
  // does not double-fire when the host changes mid-hold.
  auto p3held=idle(); p3held[0].connected=false; p3held[2].z=1.f;
  multi.step(p3held,presence5);
  require(multi.suite.selection==3,"a hold carried across the handover fires nothing new");
  // First-tick edge on a new host: a Back edge held by the newly
  // handed-over host fires immediately (pinned by the S0 handover
  // tests; no re-seed swallows it).
  HEAP_SESSION(hand);
  hand.enterBossSuite();
  auto handover=idle(); handover[0].connected=false; handover[2].dodge=true;
  hand.step(handover,presence5);
  require(hand.suite.exitRequested && hand.bossSuiteStubExitRequested,"the new host's first-tick Back edge requests exit");
  // No host, no action: presence zero never launches, never exits.
  HEAP_SESSION(dark);
  dark.enterBossSuite();
  auto all=idle(); all[0].interact=true; all[0].dodge=true; all[0].z=1.f; all[0].x=1.f;
  for(int t=0;t<30;t++) dark.step(all,0);
  require(dark.suite.selection==0 && dark.suite.tier==SuiteTier::Fresh,"no presence means no navigation and no tier change");
  require(!dark.regionalActive() && !dark.suite.exitRequested,"no presence means no launch and no exit");
  require(dark.suite.lastHost==-1,"no presence means no host");
 }
 // --- Tier picker: stick-X-only cycling, preset re-install ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.enterBossSuite();
  tierStep(s,presence,1.f);
  require(s.suite.tier==SuiteTier::Seasoned && s.levels[0].level==25,"stick right installs Seasoned");
  tierStep(s,presence,1.f);
  require(s.suite.tier==SuiteTier::Maxed && s.levels[0].level==50,"stick right installs Maxed");
  tierStep(s,presence,1.f);
  require(s.suite.tier==SuiteTier::Fresh && s.levels[0].level==1,"stick right wraps to Fresh");
  tierStep(s,presence,-1.f);
  require(s.suite.tier==SuiteTier::Maxed && s.levels[0].level==50,"stick left wraps to Maxed");
  tierStep(s,presence,-1.f);
  require(s.suite.tier==SuiteTier::Seasoned,"stick left steps back to Seasoned");
  require(s.suite.selection==0,"tier cycling never moves the selection");
  // A held stick cycles once.
  s.step(stickSlot(0,1.f,0.f),presence);
  require(s.suite.tier==SuiteTier::Maxed,"the held stick cycles once");
  for(int t=0;t<10;t++) s.step(stickSlot(0,1.f,0.f),presence);
  require(s.suite.tier==SuiteTier::Maxed,"the held stick cycles no further");
  s.step(idle(),presence);
  // D-pad left/right do nothing to the tier: tier cycling is
  // stick-X-only (no new Java held-state wiring). The D-pad path
  // fills the vertical channel only, so a vertical excursion with
  // no horizontal component leaves the tier alone.
  navStep(s,presence,1.f);
  require(s.suite.tier==SuiteTier::Maxed && s.suite.selection==1,"vertical navigation leaves the tier alone");
  // A non-host stick never cycles the tier.
  HEAP_SESSION(multi);
  multi.enterBossSuite();
  for(int t=0;t<3;t++) { multi.step(stickSlot(2,1.f,0.f),5); multi.step(idle(),5); }
  require(multi.suite.tier==SuiteTier::Fresh,"a non-host stick never cycles the tier");
 }
 // --- Launch: all 20 paths, HP table, intro skipped, guards bypassed ---
 {
  for(int row=0;row<kSuiteRowCount;row++) {
   HEAP_SESSION(s);
   s.enterBossSuite();
   const std::string bossBefore=saveBossProgress(s.bossProgress);
   launchRow(s,1,row);
   const BossId id=suiteRowBoss(row);
   const SuiteFightKind kind=suiteRowKind(row);
   if(kind==SuiteFightKind::Opening) {
    require(!s.regionalActive() && s.arena.combat && s.arena.finalPhase==3,"the Opening row launches the main-arena fight");
    require(s.suite.fightKind==SuiteFightKind::Opening && s.suite.fightBoss==BossId::GoldenChicken && s.suite.fightTier==SuiteTier::Fresh && s.suite.fightPartySize==1,"the fight latch records kind, boss, tier, and party size");
    require(s.suite.openingAttempts==1,"launch counts one Opening attempt");
    require(s.suite.attempts[static_cast<std::size_t>(BossId::GoldenChicken)]==0,"an Opening launch counts no rematch attempt");
    require(s.arena.ticks==0,"the opening fight starts at tick 0");
    require(s.bossFightActive(),"bossFightActive is true during the opening fight");
    for(int t=0;t<10;t++) s.step(idle(),1);
    require(s.cinematicDef==nullptr,"no entrance cinematic arms during a suite opening fight");
    require(saveBossProgress(s.bossProgress)==bossBefore,"launch marks no discovery, no encounter, no attempt counter");
    // Same HP as a fresh campaign opening handoff at the same presence.
    HEAP_SESSION(campaign);
    campaign.progress.beginRun(RunKind::Opening); campaign.rearmPhaseCinematics(); campaign.arena=makeOpeningFight(); campaign.applyBuilds(); campaign.arena.setPresence(1); campaign.meal.beginFight(); campaign.story.close(); campaign.cat.close();
    for(int t=0;t<10;t++) campaign.arena.step(idle());
    require(s.arena.targetHealth==campaign.arena.targetHealth,"suite opening HP equals campaign HP at the same presence");
    require(s.arena.phaseMaxHealth==campaign.arena.phaseMaxHealth,"suite opening phase HP equals campaign phase HP");
    require(s.arena.ticks==campaign.arena.ticks,"suite opening ticks equal campaign ticks");
    continue;
   }
   require(s.regionalActive() && s.regional->id()==id,"the row launches its boss");
   require(s.suite.fightBoss==id && s.suite.fightTier==SuiteTier::Fresh && s.suite.fightPartySize==1,"the fight latch records boss, tier, and party size");
   require(s.suite.attempts[static_cast<std::size_t>(id)]==1,"launch counts one attempt");
   require(s.regionalCinematicDoneThisFight,"the suite skips the entrance cinematic");
   require(s.regional->arena().ticks==0,"the encounter starts at tick 0");
   require(s.bossFightActive(),"bossFightActive is true during the fight");
   for(int t=0;t<10;t++) s.step(idle(),1);
   require(s.cinematicDef==nullptr,"no intro cinematic arms during a suite fight");
   require(saveBossProgress(s.bossProgress)==bossBefore,"launch marks no discovery, no encounter, no attempt counter");
   // Same HP as a fresh campaign construction at the same presence.
   HEAP_SESSION(campaign);
   bool started=false;
   if(id==BossId::GoldenChicken) { grantSeals(campaign); started=campaign.startGoldenRematch(1); }
   else if(id==BossId::SusanoChicken) { openSusanoGate(campaign); started=campaign.startSusanoFight(1); }
   else started=campaign.startRegionalFight(id,1);
   require(started,"the campaign comparison fight starts");
   require(s.regional->bossMaxHealth()==campaign.regional->bossMaxHealth(),"suite HP equals campaign HP at the same presence");
   require(s.regional->bossHealth()==campaign.regional->bossHealth(),"suite HP pool equals campaign HP at the same presence");
  }
  // Absolute HP pins from the scaling table.
  {
   HEAP_SESSION(s); s.enterBossSuite();
   require(s.launchSuiteFight(BossId::KettleWarden,1),"the Kettle Warden launches solo");
   require(s.regional->bossMaxHealth()==400,"the Kettle Warden is 400 solo");
   HEAP_SESSION(g); g.enterBossSuite();
   require(g.launchSuiteFight(BossId::GoldenChicken,1),"the rematch launches solo");
   require(g.regional->bossMaxHealth()==1200,"the rematch is 1200 solo");
   HEAP_SESSION(u); u.enterBossSuite();
   require(u.launchSuiteFight(BossId::SusanoChicken,1),"Susano launches solo");
   require(u.regional->bossMaxHealth()==2000,"Susano is 2000 solo");
  }
  // Presence scaling: 3 players and 12 players.
  {
   HEAP_SESSION(s); s.enterBossSuite();
   require(s.launchSuiteFight(BossId::KettleWarden,7),"the Kettle Warden launches at 3 players");
   require(s.regional->bossMaxHealth()==700,"the Kettle Warden is 400 + 150 x 2 at 3 players");
   require(s.suite.fightPartySize==3,"the fight latch records 3 players");
   HEAP_SESSION(g); g.enterBossSuite();
   require(g.launchSuiteFight(BossId::GoldenChicken,7),"the rematch launches at 3 players");
   require(g.regional->bossMaxHealth()==1800,"the rematch is 1200 + 300 x 2 at 3 players");
   HEAP_SESSION(u); u.enterBossSuite();
   require(u.launchSuiteFight(BossId::SusanoChicken,7),"Susano launches at 3 players");
   require(u.regional->bossMaxHealth()==2500,"Susano is 2000 + 250 x 2 at 3 players");
   HEAP_SESSION(twelve); twelve.enterBossSuite();
   require(twelve.launchSuiteFight(BossId::KettleWarden,4095),"the Kettle Warden launches at 12 players");
   require(twelve.regional->bossMaxHealth()==850,"the Kettle Warden at 12 players matches a party of four (850)");
   require(twelve.suite.fightPartySize==12,"the fight latch records 12 players");
  }
  // Guards bypassed: a defeated boss launches, the rematch launches
  // without seals, Susano launches with the gate closed.
  {
   HEAP_SESSION(s);
   auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
   r.discovered=true; r.encountered=true; r.defeated=true; r.bestPhase=1; r.victoryCount=1;
   require(!s.startRegionalFight(BossId::KettleWarden,1),"the campaign starter refuses a defeated boss");
   s.enterBossSuite();
   require(s.launchSuiteFight(BossId::KettleWarden,1),"the suite launches a defeated boss");
   HEAP_SESSION(g);
   require(!goldenRematchAvailable(g.bossProgress),"the fresh session has no seals");
   g.enterBossSuite();
   require(g.launchSuiteFight(BossId::GoldenChicken,1),"the suite launches the rematch without seals");
   HEAP_SESSION(u);
   require(!susanoGateOpen(u.bossProgress,u.domain),"the fresh session has the Susano gate closed");
   u.enterBossSuite();
   require(u.launchSuiteFight(BossId::SusanoChicken,1),"the suite launches Susano with the gate closed");
   require(u.bossProgress.susanoAttemptCount==0,"the suite launch counts no Susano attempt");
  }
  // Launch refuses while a fight is already active; the screen and
  // the live fight survive.
  {
   HEAP_SESSION(s); s.enterBossSuite();
   require(s.launchSuiteFight(BossId::KettleWarden,1),"the first launch succeeds");
   const int hp=s.regional->bossHealth();
   require(!s.launchSuiteFight(BossId::CensusHen,1),"a second launch refuses while a fight is live");
   require(!s.startSuiteEncounter(BossId::CensusHen,1),"the guard-free entry refuses while a fight is live");
   require(s.regionalActive() && s.regional->id()==BossId::KettleWarden && s.regional->bossHealth()==hp,"the refused launch leaves the live fight intact");
   require(s.suite.screen==SuiteScreen::Fight,"the refused launch leaves the fight screen");
  }
  // Same-tick nav + Confirm: navigation applies first, so the
  // launch uses the newly selected row. This pins the order.
  {
   HEAP_SESSION(s); s.enterBossSuite();
   auto both=idle(); both[0].z=1.f; both[0].interact=true;
   s.step(both,1);
   require(s.suite.screen==SuiteScreen::Loadout && s.suite.pendingBoss==BossId::CensusHen,"same-tick nav + Confirm launches the newly selected row"); // RT-8: the launch now waits on the item loadout
  }
 }
 // --- Per-tick guard: the Domain never spends in the suite ---
 {
  HEAP_SESSION(s);
  require(unlockDomain(s.domain),"the Domain unlocks before the suite fight");
  require(canUseDomain(s.domain),"the charge is available before the suite fight");
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::CensusHen,1),"the suite fight starts");
  const std::string domainBefore=saveDomainState(s.domain);
  for(int t=0;t<30;t++) { auto use=idle(); use[0].interact=(t%2==0); s.step(use,1); }
  require(canUseDomain(s.domain),"thirty interact edges spend no Domain charge in the suite");
  require(!s.regional->arena().domainActive,"the spent charge never lights the suite arena");
  require(saveDomainState(s.domain)==domainBefore,"RTDOMAIN is byte-identical across the suite fight");
  require(s.ambientText.empty(),"no Domain spend line is written in the suite");
  require(!s.bossProgress.susanoDomainUsedThisAttempt,"no Susano Domain mark is written in the suite");
  // Control: the same spam spends in a campaign fight.
  HEAP_SESSION(c);
  require(unlockDomain(c.domain),"the control Domain unlocks");
  require(c.startRegionalFight(BossId::CensusHen,1),"the control fight starts");
  skipIntro(c,1);
  c.step(idle(),1); // release the Square press that challenged the boss
  auto use=idle(); use[0].interact=true;
  c.step(use,1);
  require(!canUseDomain(c.domain),"the control interact edge spends the charge");
  require(c.regional->arena().domainActive,"the control spend lights the arena");
 }
 // --- Per-tick guard: mastery never banks in the suite ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.installSuitePreset(SuiteTier::Seasoned);
  require(s.launchSuiteFight(BossId::CensusHen,1),"the Seasoned suite fight starts");
  const std::string masteryBefore=saveMastery(s.mastery);
  const std::string levelsBefore=saveLevels(s.levels);
  for(int t=0;t<30;t++) {
   s.regional->arena().masteryXp[0][kTechWokHei]=50; // an arena grant every tick, banked by the next drain in campaign
   s.step(idle(),1);
  }
  require(saveMastery(s.mastery)==masteryBefore,"thirty injected grants bank nothing in the suite");
  require(saveLevels(s.levels)==levelsBefore,"no tier-up re-applies builds in the suite");
  require(s.regional->arena().masteryXp[0][kTechWokHei]==0,"the suite drain zeroes the accumulator without granting");
  // Control: the same injection banks in a campaign fight.
  HEAP_SESSION(c);
  require(c.startRegionalFight(BossId::CensusHen,1),"the control fight starts");
  skipIntro(c,1);
  const int wokBefore=c.mastery[0].xp[kTechWokHei];
  c.regional->arena().masteryXp[0][kTechWokHei]=5;
  c.step(idle(),1);
  require(c.mastery[0].xp[kTechWokHei]==wokBefore+5,"the control drain banks the arena grant");
 }
 // --- Per-tick guard: participation credit is never observed ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.campaign.campaignId=987654321ull; // a campaign id that would grant, if the observer ran
  require(s.launchSuiteFight(BossId::CensusHen,1),"the suite fight starts");
  const std::string creditBefore=saveCreditLog(s.creditLog);
  const std::string campaignBefore=saveCampaign(s.campaign);
  s.regional->arena().reviveCompletions[0]=3;
  s.regional->arena().cureCompletions[1]=2;
  s.regional->arena().guardBlocks[2]=4;
  for(int t=0;t<5;t++) s.step(idle(),1);
  require(s.lastRegionalRevives[0]==0 && s.lastRegionalCures[1]==0 && s.lastRegionalGuards[2]==0,"the suite never advances the participation baselines");
  require(saveCreditLog(s.creditLog)==creditBefore,"no act credit is granted in the suite");
  require(saveCampaign(s.campaign)==campaignBefore,"the campaign record is untouched in the suite");
  // Control: the same injection advances the baselines in campaign.
  HEAP_SESSION(c);
  require(c.startRegionalFight(BossId::CensusHen,1),"the control fight starts");
  skipIntro(c,1);
  c.regional->arena().reviveCompletions[0]=3;
  c.step(idle(),1);
  require(c.lastRegionalRevives[0]==3,"the control observation advances the baseline");
 }
 // --- Zero world time across select and fight steps ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  const std::string clockBefore=saveWorldClock(s.clock);
  const std::string weatherBefore=saveWeather(s.weather);
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  const std::string domainBefore=saveDomainState(s.domain);
  for(int t=0;t<600;t++) s.step(idle(),1);
  require(saveWorldClock(s.clock)==clockBefore,"the select screen advances no clock in 600 ticks");
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  for(int t=0;t<300;t++) s.step(idle(),1);
  require(saveWorldClock(s.clock)==clockBefore,"the fight advances no clock in 300 ticks");
  require(saveWeather(s.weather)==weatherBefore,"the suite advances no weather");
  require(saveBossProgress(s.bossProgress)==bossBefore,"the suite touches no boss progress");
  require(saveDomainState(s.domain)==domainBefore,"the suite touches no Domain state");
  require(s.world.gateCooldown==0,"the suite sets no gate cooldown");
 }
 // --- Timer: arena ticks start at zero and advance one per step ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  require(s.regional->arena().ticks==0,"the timer starts at zero");
  for(int t=0;t<60;t++) s.step(idle(),1);
  require(s.regional->arena().ticks==60,"sixty steps advance sixty ticks");
  for(int t=0;t<60;t++) s.step(idle(),1);
  require(s.regional->arena().ticks==120,"the timer keeps counting");
  require(formatSuiteTime(s.regional->arena().ticks)=="0:02.00","120 ticks formats two seconds");
 }
 // --- Results latching: victory, defeat, phase/stage, best times ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  for(int t=0;t<30;t++) s.step(idle(),1);
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  const std::uint64_t pre=forceVictory(s,1);
  require(pre==30,"thirty steps ran before the killing step");
  require(s.suite.resultTicks==31,"the latch captures the pre-reset arena ticks");
  require(s.suite.resultBoss==BossId::KettleWarden,"the latch captures the boss");
  require(s.suite.resultPhase==0,"a single-pool boss latches phase 0");
  require(s.suite.resultPartySize==1 && s.suite.resultTier==SuiteTier::Fresh,"the latch captures party size and tier");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]==31,"victory records the session best time");
  require(s.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]==1,"victory counts one attempt");
  require(saveBossProgress(s.bossProgress)==bossBefore,"victory records no campaign progress");
  require(s.ambientText.empty(),"victory writes no banner text");
  require(s.world.gateCooldown==0,"victory sets no gate cooldown");
  require(!s.bossFightActive(),"bossFightActive is false on the results screen");
  // Retry from the results screen, then defeat: no best time.
  confirmStep(s,1);
  require(s.suite.screen==SuiteScreen::Fight && s.regionalActive(),"Confirm retries the same boss");
  require(s.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]==2,"retry counts a second attempt");
  require(s.regional->arena().ticks==1,"the retried fight restarts its timer");
  forceWipe(s,1);
  require(s.suite.resultTicks>=1,"defeat latches the ticks too");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]==31,"defeat records no best time");
  require(saveBossProgress(s.bossProgress)==bossBefore,"defeat records no campaign progress");
  require(s.world.gateCooldown==0,"defeat sets no gate cooldown");
  // Dodge returns to the select screen.
  dodgeStep(s,1);
  require(s.suite.screen==SuiteScreen::Select,"Dodge returns to the select screen");
  require(!s.bossFightActive(),"bossFightActive is false back on the select screen");
 }
 // --- Phase/stage latch shapes: Golden phase, Susano stage ---
 {
  HEAP_SESSION(g);
  g.enterBossSuite();
  require(g.launchSuiteFight(BossId::GoldenChicken,1),"the rematch starts");
  require(g.regional->bossPhase()==1 && g.regional->susanoStage()==0,"the rematch reports phase 1 and no stage");
  forceWipe(g,1);
  require(g.suite.resultPhase==1,"the wipe latches Golden phase 1");
  HEAP_SESSION(u);
  u.enterBossSuite();
  require(u.launchSuiteFight(BossId::SusanoChicken,1),"Susano starts");
  require(u.regional->susanoStage()==1 && u.regional->bossPhase()==0,"Susano reports stage 1 and no phase");
  forceWipe(u,1);
  require(u.suite.resultPhase==1,"the wipe latches Susano stage 1");
  HEAP_SESSION(k);
  k.enterBossSuite();
  require(k.launchSuiteFight(BossId::KettleWarden,1),"the Kettle Warden starts");
  require(k.regional->bossPhase()==0 && k.regional->susanoStage()==0,"a single-pool boss reports neither phase nor stage");
 }
 // --- Best times: fastest wins, keyed by boss, tier, party size ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the first fight starts");
  for(int t=0;t<50;t++) s.step(idle(),1);
  forceVictory(s,1);
  require(s.suite.resultTicks==51,"the first victory takes 51 ticks");
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the second fight starts");
  for(int t=0;t<10;t++) s.step(idle(),1);
  forceVictory(s,1);
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]==11,"a faster victory replaces the best time");
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the third fight starts");
  for(int t=0;t<30;t++) s.step(idle(),1);
  forceVictory(s,1);
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]==11,"a slower victory keeps the best time");
  require(s.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]==3,"three attempts are counted");
  // Party-size keying: a 2-player victory is a separate entry.
  require(s.launchSuiteFight(BossId::KettleWarden,3),"the 2-player fight starts");
  for(int t=0;t<20;t++) s.step(idle(),3);
  forceVictory(s,3);
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][2]==21,"the 2-player victory records its own best time");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]==11,"the solo best time is untouched by the 2-player victory");
  // Tier keying: a Seasoned victory is a separate entry.
  dodgeStep(s,1);
  tierStep(s,1,1.f);
  require(s.suite.tier==SuiteTier::Seasoned,"the tier switches to Seasoned");
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the Seasoned fight starts");
  require(s.suite.fightTier==SuiteTier::Seasoned,"the fight latches the Seasoned tier");
  for(int t=0;t<5;t++) s.step(idle(),1);
  forceVictory(s,1);
  require(s.suite.resultTier==SuiteTier::Seasoned,"the result latches the Seasoned tier");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][1][1]==6,"the Seasoned victory records its own best time");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]==11,"the Fresh best time is untouched by the Seasoned victory");
  // Untouched keys stay empty.
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::CensusHen)][0][1]==-1,"an unfought boss has no best time");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][2][1]==-1,"an unused tier has no best time");
 }
 // --- Restart and abandon ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::CensusHen,1),"the fight starts");
  s.regional->setBossHealth(100);
  s.regional->arena().players[0].health=50;
  for(int t=0;t<30;t++) s.step(idle(),1);
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  const std::string clockBefore=saveWorldClock(s.clock);
  require(s.restartSuiteFight(1),"the suite restart rebuilds the fight");
  require(s.regionalActive() && s.regional->id()==BossId::CensusHen,"the rebuilt fight is the same boss");
  require(s.regional->arena().ticks==0,"the rebuilt fight restarts its timer");
  require(s.regional->bossHealth()==s.regional->bossMaxHealth(),"the rebuilt fight restores full boss HP");
  require(s.regional->arena().players[0].health==100,"the rebuilt fight restores full player HP");
  require(s.suite.attempts[static_cast<std::size_t>(BossId::CensusHen)]==2,"restart counts a new attempt");
  require(saveBossProgress(s.bossProgress)==bossBefore,"restart touches no boss progress");
  require(saveWorldClock(s.clock)==clockBefore,"restart moves no clock");
  require(s.suite.screen==SuiteScreen::Fight,"restart stays on the fight screen");
  // Restart refuses off the fight screen, and outside the suite.
  require(s.abandonSuiteFight(),"abandon returns to the select screen");
  require(s.suite.screen==SuiteScreen::Select && !s.regionalActive(),"abandon ends the fight without a result");
  require(!s.restartSuiteFight(1),"restart refuses on the select screen");
  require(!s.abandonSuiteFight(),"abandon refuses on the select screen");
  HEAP_SESSION(plain);
  require(!plain.restartSuiteFight(1),"restart refuses outside the suite");
  require(!plain.abandonSuiteFight(),"abandon refuses outside the suite");
  // Abandon records nothing: no defeat, no best time.
  HEAP_SESSION(a);
  a.enterBossSuite();
  require(a.launchSuiteFight(BossId::KettleWarden,1),"the abandoned fight starts");
  for(int t=0;t<40;t++) a.step(idle(),1);
  require(a.abandonSuiteFight(),"abandon ends the fight");
  require(a.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]==-1,"abandon records no best time");
  require(a.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]==1,"abandon keeps the launch attempt only");
  // The suite restart rebuilds rematch and Susano fights that the
  // campaign restart refuses in a fresh suite session. This is why
  // the suite has its own restart: restartRegionalFight's campaign
  // pre-checks fail here.
  HEAP_SESSION(g);
  g.enterBossSuite();
  require(g.launchSuiteFight(BossId::GoldenChicken,1),"the rematch starts");
  require(!g.restartRegionalFight(1),"the campaign restart refuses the rematch without seals");
  require(g.regionalActive(),"the refused campaign restart leaves the suite fight intact");
  require(g.restartSuiteFight(1),"the suite restart rebuilds the rematch");
  require(g.regional->id()==BossId::GoldenChicken && g.regional->arena().ticks==0,"the rebuilt rematch restarts");
  HEAP_SESSION(u);
  u.enterBossSuite();
  require(u.launchSuiteFight(BossId::SusanoChicken,1),"Susano starts");
  require(!u.restartRegionalFight(1),"the campaign restart refuses Susano with the gate closed");
  require(u.regionalActive(),"the refused campaign restart leaves the Susano fight intact");
  require(u.restartSuiteFight(1),"the suite restart rebuilds Susano");
  require(u.regional->id()==BossId::SusanoChicken && u.regional->arena().ticks==0,"the rebuilt Susano fight restarts");
  require(u.bossProgress.susanoAttemptCount==0,"suite restarts count no Susano attempt");
 }
 // --- Camera parity: fights run the camera, select does not ---
 {
  HEAP_SESSION(s);
  s.setViewAspect(16.f/9.f);
  s.enterBossSuite();
  CameraFrame sentinel=gameplayCameraFrame(); sentinel.zoom=7.5f;
  s.camera.setGameplayBase(sentinel);
  s.camera.shake(10,0.3f);
  for(int t=0;t<5;t++) s.step(idle(),1);
  require(s.camera.shakeTicks==10,"the select screen runs no camera update");
  require(s.camera.baseFrame().zoom==7.5f,"the select screen runs no party accommodation");
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  for(int t=0;t<5;t++) s.step(idle(),1);
  require(s.camera.shakeTicks==5,"fight steps advance the camera shake countdown");
  require(s.camera.baseFrame().zoom!=7.5f,"fight steps run party accommodation");
 }
 // --- Video disarm: beats start, videos never arm ---
 {
  // Direct pin, arming point 1 (Depths): the Phoenix transition
  // starts its beats but arms no video in the suite.
  HEAP_SESSION(suite);
  suite.enterBossSuite();
  suite.videoArmed=true;
  suite.arena.boss.phase=1; suite.arena.targetHealth=0; suite.arena.finalPhase=2;
  suite.arena.players[0].present=true; suite.arena.players[0].health=100;
  suite.phoenixCinematicDone=false;
  require(suite.startPhaseCinematic(idle(),1),"the Phoenix transition starts in the suite");
  require(suite.cinematicDef!=nullptr,"the beats start in the suite");
  require(suite.videoPending==0,"the suite arms no Depths video");
  HEAP_SESSION(control);
  control.videoArmed=true;
  control.arena.boss.phase=1; control.arena.targetHealth=0; control.arena.finalPhase=2;
  control.arena.players[0].present=true; control.arena.players[0].health=100;
  control.phoenixCinematicDone=false;
  require(control.startPhaseCinematic(idle(),1),"the control transition starts");
  require(control.videoPending==1,"the control arms the Depths video");
  // Direct pin, arming point 2 (Void): the Poltriumph transition.
  HEAP_SESSION(suite2);
  suite2.enterBossSuite();
  suite2.videoArmed=true;
  suite2.arena.boss.phase=2; suite2.arena.targetHealth=0; suite2.arena.finalPhase=3;
  suite2.arena.players[0].present=true; suite2.arena.players[0].health=100;
  suite2.poltriumphCinematicDone=false;
  require(suite2.startPhaseCinematic(idle(),1),"the Poltriumph transition starts in the suite");
  require(suite2.videoPending==0,"the suite arms no Void video");
  HEAP_SESSION(control2);
  control2.videoArmed=true;
  control2.arena.boss.phase=2; control2.arena.targetHealth=0; control2.arena.finalPhase=3;
  control2.arena.players[0].present=true; control2.arena.players[0].health=100;
  control2.poltriumphCinematicDone=false;
  require(control2.startPhaseCinematic(idle(),1),"the control transition starts");
  require(control2.videoPending==2,"the control arms the Void video");
  // Integration: a suite Golden fight with videos armed never
  // pends one across 300 steps.
  HEAP_SESSION(g);
  g.enterBossSuite();
  g.videoArmed=true;
  require(g.launchSuiteFight(BossId::GoldenChicken,1),"the suite rematch starts");
  for(int t=0;t<300;t++) g.step(idle(),1);
  require(g.videoPending==0,"no video pends across a suite fight");
 }
 // --- Suite text: select list and results card ---
 {
  HEAP_SESSION(s);
  require(s.bossSuiteText().empty(),"an inactive suite has no text");
  s.enterBossSuite();
  std::string text=s.bossSuiteText();
  require(text.find("No controller connected")!=std::string::npos,"the list names no host before the first step");
  s.step(idle(),1);
  text=s.bossSuiteText();
  const std::string firstLine=text.substr(0,text.find('\n'));
  require(firstLine=="BOSS SUITE","the first line names the suite");
  require(text.find("HP ")==std::string::npos,"the select text never matches the HP pattern");
  require(text.find(" | HP")==std::string::npos && text.find("| Eggs")==std::string::npos,"the select text never takes the party-row shape");
  require(text.find("Geno")==std::string::npos,"the select text never names Geno");
  require(text.find("Kuru Kuru")==std::string::npos,"the select text never names Kuru Kuru");
  require(text.find("\xE2\x80\x94")==std::string::npos,"the select text carries no em dash");
  require(text.find("Tier: Fresh")!=std::string::npos,"the select text names the tier");
  require(text.find("P1 chooses")!=std::string::npos,"the select text names the choosing player");
  require(text.find("{Confirm}")!=std::string::npos && text.find("{Dodge}")!=std::string::npos,"the hints use live binding placeholders");
  for(const auto& def:kBossDefs) {
   require(text.find(def.displayName)!=std::string::npos,"the list names every registry boss");
   require(text.find(def.district)!=std::string::npos,"the list names every registry district");
  }
  int markers=0; std::size_t at=0;
  while((at=text.find("\n> ",at))!=std::string::npos) { markers++; at+=3; }
  require(markers==1,"exactly one row carries the marker");
  require(text.find(std::string("> ")+bossDef(BossId::KettleWarden)->displayName)!=std::string::npos,"the first row is selected at entry");
  navStep(s,1,1.f);
  text=s.bossSuiteText();
  require(text.find(std::string("> ")+bossDef(BossId::CensusHen)->displayName)!=std::string::npos,"navigation moves the marker");
  require(text.find(std::string("> ")+bossDef(BossId::KettleWarden)->displayName)==std::string::npos,"the old row loses the marker");
  // The fight screen transiently returns the select text; the Java
  // ladder routes fights to the fight branch, so it never shows.
  require(s.launchSuiteFight(BossId::CensusHen,1),"the fight starts");
  require(s.bossSuiteText()==s.suite.selectText(),"the fight screen transiently returns the select text");
  // Results card: victory.
  forceVictory(s,1);
  text=s.bossSuiteText();
  require(text.find("BOSS SUITE RESULTS")==0,"the results card titles itself");
  require(text.find(std::string(bossDef(BossId::CensusHen)->displayName)+" - Victory in ")!=std::string::npos,"the results card names the boss and the victory time");
  require(text.find("Reached Phase")==std::string::npos,"a single-pool victory names no phase");
  require(text.find("Tier: Fresh")!=std::string::npos,"the results card names the tier");
  require(text.find("Party: 1 at start")!=std::string::npos,"the results card names the start party size");
  require(text.find("Best this session: ")!=std::string::npos,"the results card names the best time");
  require(text.find("Attempts: 1")!=std::string::npos,"the results card names the attempt count");
  require(text.find("HP ")==std::string::npos,"the results text never matches the HP pattern");
  require(text.find("Geno")==std::string::npos && text.find("Kuru Kuru")==std::string::npos,"the results text names no canon character or shop");
  require(text.find("\xE2\x80\x94")==std::string::npos,"the results text carries no em dash");
  // Results card: defeat with a phase line.
  HEAP_SESSION(g);
  g.enterBossSuite();
  require(g.launchSuiteFight(BossId::GoldenChicken,1),"the rematch starts");
  forceWipe(g,1);
  text=g.bossSuiteText();
  require(text.find(std::string(bossDef(BossId::GoldenChicken)->displayName)+" - You fell at ")!=std::string::npos,"the defeat card names the fall time");
  require(text.find("Reached Phase 1 of 3")!=std::string::npos,"the defeat card names the reached phase");
  require(text.find("No victory yet this session")!=std::string::npos,"the defeat card names the empty best time");
  HEAP_SESSION(u);
  u.enterBossSuite();
  require(u.launchSuiteFight(BossId::SusanoChicken,1),"Susano starts");
  forceWipe(u,1);
  text=u.bossSuiteText();
  require(text.find("Reached Stage 1 of 5")!=std::string::npos,"the Susano card names the reached stage");
 }
 // --- Voice: the suite is silent everywhere ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(speakableText(s,1).empty(),"the select screen speaks nothing");
  require(speakableTextAllSurfaces(s,1).empty(),"the select screen speaks nothing on any surface");
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  for(int t=0;t<30;t++) { s.step(idle(),1); require(speakableText(s,1).empty(),"the fight speaks nothing"); }
  forceVictory(s,1);
  require(speakableText(s,1).empty(),"the results screen speaks nothing");
  require(speakableTextAllSurfaces(s,1).empty(),"the results screen speaks nothing on any surface");
  HEAP_SESSION(plain);
  HEAP_SESSION(otherDefault);
  require(speakableText(plain,1)==speakableText(otherDefault,1),"the voice gate changes nothing outside the suite");
  require(speakableTextAllSurfaces(plain,1)==speakableTextAllSurfaces(otherDefault,1),"the all-surfaces gate changes nothing outside the suite");
 }
 // --- Adversarial: rotation, host change, held inputs, retry chains ---
 {
  // Rotation mid-fight: re-entry repairs priming and presets
  // without disturbing the live fight.
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::CensusHen,1),"the fight starts");
  for(int t=0;t<20;t++) s.step(idle(),1);
  s.regional->setBossHealth(300);
  const int hpBefore=s.regional->bossHealth();
  const std::uint64_t ticksBefore=s.regional->arena().ticks;
  s.opening=MarketOpening{}; // a restore overlay clobbers the opening
  s.enterBossSuite(); // surface recreation re-enters
  require(s.suite.screen==SuiteScreen::Fight && s.regionalActive(),"re-entry preserves the live fight");
  require(s.regional->bossHealth()==hpBefore,"re-entry preserves boss HP");
  require(s.regional->arena().ticks==ticksBefore,"re-entry adds no ticks");
  require(s.opening.fightReady(),"re-entry re-primes the opening");
  s.step(idle(),1);
  require(s.regional->arena().ticks==ticksBefore+1,"the fight continues after re-entry");
  // Rotation mid-select preserves selection, tier, attempts, best.
  HEAP_SESSION(r);
  r.enterBossSuite();
  require(r.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  forceVictory(r,1);
  dodgeStep(r,1);
  for(int i=0;i<5;i++) navStep(r,1,1.f);
  tierStep(r,1,1.f);
  const std::int64_t bestBefore=r.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1];
  r.enterBossSuite();
  require(r.suite.selection==5 && r.suite.tier==SuiteTier::Seasoned,"re-entry preserves selection and tier");
  require(r.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]==1,"re-entry preserves attempts");
  require(r.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]==bestBefore,"re-entry preserves best times");
  // Mid-fight host change: the fight steps on through a disconnect.
  HEAP_SESSION(m);
  m.enterBossSuite();
  require(m.launchSuiteFight(BossId::KettleWarden,5),"the 2-player fight starts");
  for(int t=0;t<10;t++) m.step(idle(),5);
  auto dropped=idle(); dropped[0].connected=false;
  for(int t=0;t<10;t++) m.step(dropped,5);
  require(m.regional->arena().ticks==20,"the fight steps through a host disconnect");
  require(m.suite.lastHost==2,"the host hands over mid-fight");
  // A held Confirm across the victory does not auto-retry: the
  // latch tracked the hold during the fight, so only a fresh edge
  // retries.
  HEAP_SESSION(h);
  h.enterBossSuite();
  require(h.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  auto held=idle(); held[0].interact=true;
  h.regional->setBossHealth(0);
  h.step(held,1);
  require(h.suite.screen==SuiteScreen::Results,"the held Confirm still resolves the victory");
  for(int t=0;t<10;t++) h.step(held,1);
  require(h.suite.screen==SuiteScreen::Results,"a held Confirm never auto-retries");
  h.step(idle(),1); // release
  confirmStep(h,1);
  require(h.suite.screen==SuiteScreen::Fight,"a fresh Confirm edge retries");
  // Session A O3: a fresh Confirm edge ON the resolution tick queues
  // a retry after the Results dwell instead of being eaten by the
  // latch; a level held from before the transition never queues.
  HEAP_SESSION(q);
  q.enterBossSuite();
  require(q.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  q.regional->setBossHealth(0);
  q.step(pressSlot(0,true,false),1); // fresh edge on the resolving tick
  require(q.suite.screen==SuiteScreen::Results,"the resolution tick still lands on Results");
  for(int t=0;t<30;t++) q.step(idle(),1);
  require(q.suite.screen==SuiteScreen::Fight,"the queued transition-tick Confirm retries after the dwell");
  HEAP_SESSION(hh);
  hh.enterBossSuite();
  require(hh.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  auto heldEarly=idle(); heldEarly[0].interact=true;
  for(int t=0;t<5;t++) hh.step(heldEarly,1); // edge lands mid-fight, latch tracks the hold
  hh.regional->setBossHealth(0);
  hh.step(heldEarly,1);
  require(hh.suite.screen==SuiteScreen::Results,"the held Confirm still resolves the victory");
  for(int t=0;t<30;t++) hh.step(heldEarly,1);
  require(hh.suite.screen==SuiteScreen::Results,"a Confirm held from before the transition never queues a retry");
  // Session A O2: the suite objective line names the suite's next
  // step, never campaign copy.
  require(hh.explorationGoal().find("Retry the fight")!=std::string::npos,"suite Results objective names the retry");
  require(hh.explorationGoal().find("errand")==std::string::npos,"suite objective carries no campaign errand copy");
  // A held Dodge across the wipe does not bounce to select.
  HEAP_SESSION(d);
  d.enterBossSuite();
  require(d.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  auto heldDodge=idle(); heldDodge[0].dodge=true;
  d.regional->arena().players[0].health=0;
  d.step(heldDodge,1);
  require(d.suite.screen==SuiteScreen::Results,"the held Dodge still resolves the wipe");
  for(int t=0;t<10;t++) d.step(heldDodge,1);
  require(d.suite.screen==SuiteScreen::Results,"a held Dodge never bounces to select");
  d.step(idle(),1); // release
  dodgeStep(d,1);
  require(d.suite.screen==SuiteScreen::Select,"a fresh Dodge edge returns to select");
  // F1: a hold carried across a full disconnect fires nothing new.
  // The hold is established while connected (the latch tracks it),
  // then every controller disconnects while presence survives and
  // the wipe resolves on a hostless tick. On reconnect with
  // Confirm still held, the preserved latch swallows the stale
  // hold; only a fresh edge retries. On the pre-fix code the
  // hostless branch cleared the latch, so the reconnect tick
  // auto-retried.
  HEAP_SESSION(heldDisc);
  heldDisc.enterBossSuite();
  require(heldDisc.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  auto heldDiscHeld=idle(); heldDiscHeld[0].interact=true;
  heldDisc.step(heldDiscHeld,1); // the latch tracks the hold while connected
  require(heldDisc.suite.confirmHeld,"the latch tracks the held Confirm");
  auto heldDiscDark=idle(); for(auto& i:heldDiscDark) i.connected=false; heldDiscDark[0].interact=true;
  heldDisc.regional->arena().players[0].health=0;
  for(int i=0;i<10 && heldDisc.regionalActive();i++) heldDisc.step(heldDiscDark,1);
  require(!heldDisc.regionalActive() && heldDisc.suite.screen==SuiteScreen::Results,"the wipe resolves to the results screen while no host is present");
  require(!heldDisc.suite.resultVictory,"the resolution is a defeat");
  require(heldDisc.suite.lastHost==-1,"no host is present during the disconnect");
  for(int t=0;t<10;t++) heldDisc.step(heldDiscHeld,1); // reconnect, Confirm still held
  require(heldDisc.suite.screen==SuiteScreen::Results,"a Confirm held across the disconnect never auto-retries");
  require(!heldDisc.regionalActive(),"no retry launched during the stale hold");
  heldDisc.step(idle(),1); // release
  confirmStep(heldDisc,1);
  require(heldDisc.suite.screen==SuiteScreen::Fight,"a fresh Confirm edge retries after the disconnect");
  // F1 mirror: a held Dodge across a full disconnect bounces
  // nowhere; only a fresh Dodge edge returns to select.
  HEAP_SESSION(dodgeDisc);
  dodgeDisc.enterBossSuite();
  require(dodgeDisc.launchSuiteFight(BossId::KettleWarden,1),"the fight starts");
  auto dodgeDiscHeld=idle(); dodgeDiscHeld[0].dodge=true;
  dodgeDisc.step(dodgeDiscHeld,1); // the latch tracks the hold while connected
  require(dodgeDisc.suite.dodgeHeld,"the latch tracks the held Dodge");
  auto dodgeDiscDark=idle(); for(auto& i:dodgeDiscDark) i.connected=false; dodgeDiscDark[0].dodge=true;
  dodgeDisc.regional->arena().players[0].health=0;
  for(int i=0;i<10 && dodgeDisc.regionalActive();i++) dodgeDisc.step(dodgeDiscDark,1);
  require(!dodgeDisc.regionalActive() && dodgeDisc.suite.screen==SuiteScreen::Results,"the wipe resolves to the results screen while no host is present");
  require(!dodgeDisc.suite.resultVictory,"the resolution is a defeat");
  require(dodgeDisc.suite.lastHost==-1,"no host is present during the disconnect");
  for(int t=0;t<10;t++) dodgeDisc.step(dodgeDiscHeld,1); // reconnect, Dodge still held
  require(dodgeDisc.suite.screen==SuiteScreen::Results,"a Dodge held across the disconnect never bounces to select");
  dodgeDisc.step(idle(),1); // release
  dodgeStep(dodgeDisc,1);
  require(dodgeDisc.suite.screen==SuiteScreen::Select,"a fresh Dodge edge returns to select after the disconnect");
  // Retry chains: victory, retry, victory, retry, defeat, select.
  HEAP_SESSION(chain);
  chain.enterBossSuite();
  require(chain.launchSuiteFight(BossId::KettleWarden,1),"the chain starts");
  forceVictory(chain,1);
  confirmStep(chain,1);
  forceVictory(chain,1);
  confirmStep(chain,1);
  forceWipe(chain,1);
  dodgeStep(chain,1);
  require(chain.suite.screen==SuiteScreen::Select,"the chain ends on the select screen");
  require(chain.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]==3,"the chain counts three attempts");
  require(chain.suite.bestTicks[static_cast<std::size_t>(BossId::KettleWarden)][0][1]>0,"the chain keeps a best time");
  // Same-tick Confirm + Dodge: Confirm wins on both screens, so a
  // launch never also requests exit and a retry never strands the
  // live fight on the select screen.
  HEAP_SESSION(tie);
  tie.enterBossSuite();
  auto both=idle(); both[0].interact=true; both[0].dodge=true;
  tie.step(both,1);
  require(tie.suite.screen==SuiteScreen::Loadout && !tie.suite.exitRequested,"Confirm wins the select-screen tie: the item loadout opens"); // RT-8
  tie.step(idle(),1); { auto go=idle(); go[0].interact=true; tie.step(go,1); }
  require(tie.suite.screen==SuiteScreen::Fight && tie.regionalActive(),"Confirm wins the select-screen tie: the fight launches");
  require(!tie.suite.exitRequested,"Confirm wins the select-screen tie: no exit is requested");
  forceVictory(tie,1);
  tie.step(idle(),1); // release both buttons so the next press is a fresh edge
  tie.step(both,1);
  require(tie.suite.screen==SuiteScreen::Fight && tie.regionalActive(),"Confirm wins the results-screen tie: the retry launches");
  for(int t=0;t<5;t++) tie.step(idle(),1);
  require(tie.regional->arena().ticks==5,"the retried fight steps normally after the tie");
  // Launch refuses outside the suite, with no side effects.
  HEAP_SESSION(plain);
  require(!plain.launchSuiteFight(BossId::KettleWarden,1),"launch refuses outside the suite");
  require(!plain.regionalActive(),"the refused launch starts no fight");
  require(!plain.opening.fightReady(),"the refused launch primes nothing");
  // Tier switch mid-select, then launch: the fight takes the new
  // tier, and the results latch it.
  HEAP_SESSION(tier);
  tier.enterBossSuite();
  tierStep(tier,1,1.f);
  tierStep(tier,1,1.f);
  require(tier.suite.tier==SuiteTier::Maxed,"two stick steps reach Maxed");
  require(tier.launchSuiteFight(BossId::KettleWarden,1),"the Maxed fight starts");
  require(tier.levels[0].level==50,"the Maxed fight runs Maxed slot state");
  forceVictory(tier,1);
  require(tier.suite.resultTier==SuiteTier::Maxed,"the result latches Maxed");
 }
 // --- Record stability: no durable record moves during a suite run ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  const auto before=allRecords(s);
  for(int i=0;i<5;i++) navStep(s,1,1.f);
  tierStep(s,1,1.f);
  tierStep(s,1,-1.f);
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the stability fight starts");
  for(int t=0;t<30;t++) s.step(idle(),1);
  forceVictory(s,1);
  confirmStep(s,1);
  for(int t=0;t<10;t++) s.step(idle(),1);
  forceWipe(s,1);
  dodgeStep(s,1);
  require(s.launchSuiteFight(BossId::CensusHen,1),"the second stability fight starts");
  for(int t=0;t<10;t++) s.step(idle(),1);
  require(s.abandonSuiteFight(),"the second fight is abandoned");
  for(int i=0;i<3;i++) navStep(s,1,-1.f);
  const auto after=allRecords(s);
  for(std::size_t i=0;i<before.size();++i) require(before[i]==after[i],"no record serialization moves during a suite run");
 }
 std::cout<<"boss suite S1 checks="<<checks<<" PASS\n";
 return 0;
}

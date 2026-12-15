// Boss Suite Batch S2: the Opening Golden fight as the 20th suite
// row. The row table and kind mapping, the opening handoff (the
// campaign branch's 9 statements minus applyFourthEggOutcome;
// startHungryFight's applyHunger skipped per D-S14), the suite
// opening tails (victory and defeat, with
// every campaign effect suppressed), the per-tick guards on the
// opening path (Domain, mastery, participation, hunger), the
// timer, phase-transition beats and QTEs with L2 skip, video
// disarm across a full opening fight, the results/retry loop,
// restart and abandon, tier presets and the kind/soy mechanism on
// the opening path, adversarial sequences, and the isolation
// extension proving an opening suite session leaves all 43
// records byte-identical after the exit reset and re-restore.
// The S1 suites cover the 19 encounter rows; this suite covers
// the Opening row only, plus the seams where the two paths meet
// (row order, shared best-time keys, shared launch guards).
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include "gameplay/replay.h"
#include "gameplay/voice_text.h"
// Stack: sizeof(Session) is now 38,592; heap-allocate every test
// Session behind a reference (the HEAP_SESSION precedent from
// boss_suite_s0_tests.cpp). Never declare a stack Session here.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss suite S2 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
Inputs stickSlot(int slot,float x,float z) { Inputs in=idle(); in[static_cast<std::size_t>(slot)].x=x; in[static_cast<std::size_t>(slot)].z=z; return in; }
Inputs pressSlot(int slot,bool interact,bool dodge) { Inputs in=idle(); in[static_cast<std::size_t>(slot)].interact=interact; in[static_cast<std::size_t>(slot)].dodge=dodge; return in; }
void navStep(Session& s,unsigned presence,float z) { s.step(stickSlot(0,0.f,z),presence); s.step(idle(),presence); }
void tierStep(Session& s,unsigned presence,float x) { s.step(stickSlot(0,x,0.f),presence); s.step(idle(),presence); }
// RT-8: a Confirm on boss select opens the item loadout; the second
// Confirm (focus starts on Start fight) launches with the default kits.
void confirmStep(Session& s,unsigned presence) { const bool fromSelect=s.suite.screen==SuiteScreen::Select; s.step(pressSlot(0,true,false),presence); s.step(idle(),presence); if(fromSelect && s.suite.screen==SuiteScreen::Loadout) { s.step(pressSlot(0,true,false),presence); s.step(idle(),presence); } }
void dodgeStep(Session& s,unsigned presence) { s.step(pressSlot(0,false,true),presence); s.step(idle(),presence); }
// Drive the select screen to a row and launch it, the way a player
// would. No release step follows: the fight sits at tick 0.
void launchRow(Session& s,unsigned presence,int row) {
 for(int i=0;i<row;i++) navStep(s,presence,1.f);
 require(s.suite.selection==row,"the select screen reaches the driven row");
 s.step(pressSlot(0,true,false),presence); s.step(idle(),presence); // RT-8: the first Confirm opens the item loadout
 require(s.suite.screen==SuiteScreen::Loadout,"Confirm opens the item loadout");
 s.step(pressSlot(0,true,false),presence);
 require(s.suite.screen==SuiteScreen::Fight,"Confirm launches the fight");
}
// Keep every present player alive while a driver steps: the boss
// damages idle players, and a driver wipe would end the fight
// before the transition under test completes. Called before each
// driven step; the fight itself is never judged on player HP.
void topUp(Session& s,unsigned presence) {
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.arena.players[i].health=100;
}
// Drive one phase transition to completion: zero the boss HP,
// step through the beats and ending QTE with idle inputs (the
// QTE fails on its deadline; the transition proceeds either
// way), and wait for the boss phase to advance. videoPending
// must stay 0 on every tick.
void drivePhaseTransition(Session& s,unsigned presence,int fromPhase) {
 require(s.arena.boss.phase==fromPhase,"the transition starts in the expected phase");
 require(s.cinematicDef==nullptr,"no cinematic is active when the phase is killed");
 s.arena.targetHealth=0;
 bool sawBeats=false,sawQte=false;
 for(int t=0;t<4000;t++) {
  topUp(s,presence);
  s.step(idle(),presence);
  require(s.videoPending==0,"no video pends on any transition tick");
  if(s.transitionCutscene.inBeats()) sawBeats=true;
  if(s.cinematicDef!=nullptr && !s.transitionCutscene.inBeats()) sawQte=true;
  if(s.cinematicDef==nullptr && s.arena.boss.phase==fromPhase+1) break;
  if(t==3999) require(false,"the phase transition completes");
 }
 require(sawBeats,"the transition runs its beats");
 require(sawQte,"the transition runs its ending QTE");
 require(s.arena.boss.phase==fromPhase+1,"the boss advances to the next phase");
 require(s.arena.targetHealth==s.arena.phaseMaxHealth,"the next phase refills to full HP");
 require(s.cinematicDef==nullptr,"the transition consumes its cinematic");
 require(s.suite.screen==SuiteScreen::Fight,"the fight continues after the transition");
}
// Drive a live opening fight to victory through both transitions.
std::uint64_t driveOpeningVictory(Session& s,unsigned presence) {
 drivePhaseTransition(s,presence,1);
 drivePhaseTransition(s,presence,2);
 require(s.arena.boss.phase==3,"the fight reaches phase 3");
 s.arena.targetHealth=0;
 for(int t=0;t<2000 && s.suite.screen==SuiteScreen::Fight;t++) { topUp(s,presence); s.step(idle(),presence); require(s.videoPending==0,"no video pends on the killing ticks"); }
 require(s.suite.screen==SuiteScreen::Results,"the phase 3 kill resolves to the results screen");
 require(s.suite.resultVictory,"the resolution is a victory");
 return s.suite.resultTicks;
}
// Force a wipe: every present player at zero HP resolves on the
// next stepped tick (after any live cinematic resolves).
void forceOpeningWipe(Session& s,unsigned presence) {
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.arena.players[i].health=0;
 for(int t=0;t<2000 && s.suite.screen==SuiteScreen::Fight;t++) s.step(idle(),presence);
 require(s.suite.screen==SuiteScreen::Results,"the wipe resolves to the results screen");
 require(!s.suite.resultVictory,"the resolution is a defeat");
}
// The campaign opening handoff, statement for statement, for
// HP-table comparisons: the same 8 statements plus the Fourth
// Egg outcome (a no-op with no cinematic active).
void campaignOpeningHandoff(Session& s,unsigned presence) {
 s.progress.beginRun(RunKind::Opening); s.rearmPhaseCinematics(); s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence); s.meal.beginFight(); s.story.close(); s.cat.close(); s.applyFourthEggOutcome(presence);
}
bool levelEquals(const CharacterLevel& a,const CharacterLevel& b) {
 return a.level==b.level && a.xp==b.xp && a.attributes==b.attributes && a.bossWins==b.bossWins && a.repeatWins==b.repeatWins;
}
bool loadoutEquals(const PlayerLoadout& a,const PlayerLoadout& b) {
 return a.bowl==b.bowl && a.ingredients==b.ingredients && a.techniques==b.techniques && a.ownedBowls==b.ownedBowls && a.ownedIngredients==b.ownedIngredients && a.ownedTechniques==b.ownedTechniques;
}
// Every durable record serialization, in replayStateHash order (the
// 43-record v1 hash surface). Copied from the S1 isolation suite.
std::array<std::string,43> allRecords(const Session& s) {
 return {saveArenaState(s.arena),saveWorld(s.world),saveQuests(s.quests),saveProgress(s.progress),saveWorldClock(s.clock),saveNpcMemory(s.npcMemory),saveBossProgress(s.bossProgress),saveDomainState(s.domain),saveMealState(s.meal),saveLevels(s.levels),saveLoadouts(s.loadouts),saveMastery(s.mastery),saveOpeningState(s.opening),saveWeather(s.weather),saveWinter(s.winter),saveFortune(s.fortune),saveChats(s.chats),saveCat(s.cat),saveNarrative(s.story),saveHospital(s.hospital),saveCreditLog(s.creditLog),saveCampaign(s.campaign),saveNpcRoster(s.npcs),saveMissRamenExterior(s.missRamen),saveMissRamenInterior(s.missInterior),saveHurricaneBettysExterior(s.bettysExterior),saveHurricaneBettysInterior(s.bettysInterior),saveTotalityWall(s.totalityWall),saveWorcesterCommon(s.worcesterCommon),saveUnionStation(s.unionStation),saveMechanicsHall(s.mechanicsHall),saveBlackstoneCanal(s.blackstoneCanal),saveBancroftTower(s.bancroftTower),saveGreenHillPark(s.greenHillPark),saveAntiquarianSociety(s.antiquarianSociety),saveHistoricalEasterEggs(s.easterEggs),saveHistoricalMap(s.historicalMap),saveSouthbridgeNpcs(s.southbridgeNpcs),saveHistoricalNpcs(s.historicalNpcs),saveConvergence(s.convergence),saveBrothWalkers(s.brothWalkers),saveStuggle(s.stuggle),saveTurtleBoy(s.turtle)};
}
void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
 }
}
// The donor campaign for the isolation extension. Copied from the
// S1 isolation suite: distinctive values across the records that
// matter, so a restore that silently drops a field fails loudly.
void buildDonor(Session& donor) {
 donor.arena=makeOpeningFight();
 donor.clock.day=3; donor.clock.minuteOfDay=600; donor.clock.tickInMinute=30;
 grantSeals(donor);
 require(unlockDomain(donor.domain),"the donor unlocks the Domain");
 require(grantMasteryXp(donor.mastery[0],kTechWokHei,25),"the donor banks mastery XP");
 donor.levels[0].level=5;
 donor.campaign.campaignId=987654321ull;
}
// Restore the donor texts the way GameActivity onSurfaceCreated
// does. Copied from the S1 isolation suite.
void restoreDonor(Session& s,const Session& donor) {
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
}
} // namespace
int main() {
 // --- Row table: 20 rows, the Opening row at the Golden position ---
 {
  require(kSuiteRowCount==20,"S2 lists 20 rows");
  require(kSuiteOpeningRow==14,"the Opening row sits at the Golden Chicken registry position");
  require(suiteRowBoss(13)==BossId::LanternFowl,"row 13 is the last seal");
  require(suiteRowBoss(14)==BossId::GoldenChicken && suiteRowKind(14)==SuiteFightKind::Opening,"row 14 is the Opening fight");
  require(suiteRowBoss(15)==BossId::GoldenChicken && suiteRowKind(15)==SuiteFightKind::Encounter,"row 15 is the rematch");
  require(suiteRowBoss(16)==BossId::ChashuEmperor,"row 16 is the first pig");
  require(suiteRowBoss(19)==BossId::SusanoChicken,"row 19 is Susano");
  for(int i=0;i<kSuiteRowCount;i++) if(i!=kSuiteOpeningRow) require(suiteRowKind(i)==SuiteFightKind::Encounter,"every non-Opening row launches an encounter");
  require(suiteRowBoss(-1)==BossId::KettleWarden && suiteRowBoss(20)==BossId::KettleWarden,"out-of-range rows clamp to the first boss");
  require(suitePhaseCount(SuiteFightKind::Opening,BossId::GoldenChicken)==3,"the Opening phase count comes from the one suite-local table");
  require(suitePhaseCount(SuiteFightKind::Encounter,BossId::GoldenChicken)==3,"the rematch phase count is unchanged");
  require(std::string(suiteRowPhaseLabel(SuiteFightKind::Opening,BossId::GoldenChicken))=="Opening, 3 phases","the Opening row reads Opening, 3 phases");
  require(std::string(suiteRowPhaseLabel(SuiteFightKind::Encounter,BossId::GoldenChicken))=="Rematch, 3 phases","the rematch row reads Rematch, 3 phases");
  require(std::string(suiteRowPhaseLabel(SuiteFightKind::Encounter,BossId::SusanoChicken))=="5 stages","the kind-aware label keeps the Susano stages");
  require(std::string(suiteRowPhaseLabel(SuiteFightKind::Encounter,BossId::KettleWarden))=="1 pool","the kind-aware label keeps the single-pool rows");
  require(std::string(suiteRowPhaseLabel(BossId::GoldenChicken))=="3 phases","the BossId-only label is unchanged for S1 callers");
 }
 // --- Select text: the two Golden rows read differently ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.step(idle(),1);
  std::string text=s.bossSuiteText();
  require(text.find("Opening, 3 phases")!=std::string::npos,"the list names the Opening row");
  require(text.find("Rematch, 3 phases")!=std::string::npos,"the list names the rematch row");
  int goldenLines=0; std::size_t at=0;
  const std::string name=bossDef(BossId::GoldenChicken)->displayName;
  while((at=text.find(name,at))!=std::string::npos) { goldenLines++; at+=name.size(); }
  require(goldenLines==2,"the Golden Chicken appears on exactly two rows");
  require(text.find("HP ")==std::string::npos,"the select text never matches the HP pattern");
  require(text.find("Geno")==std::string::npos && text.find("Kuru Kuru")==std::string::npos,"the select text names no canon character or shop");
  require(text.find("errand")==std::string::npos && text.find("812")==std::string::npos,"the select text carries no defeat-guidance text");
  require(text.find("\xE2\x80\x94")==std::string::npos,"the select text carries no em dash");
  for(int i=0;i<kSuiteOpeningRow;i++) navStep(s,1,1.f);
  require(s.suite.selection==kSuiteOpeningRow,"navigation reaches the Opening row");
  text=s.bossSuiteText();
  require(text.find(std::string("> ")+name+" - Worcester Public Market - Opening, 3 phases")!=std::string::npos,"the marker sits on the Opening row");
  navStep(s,1,1.f);
  text=s.bossSuiteText();
  require(text.find(std::string("> ")+name+" - Worcester Public Market - Rematch, 3 phases")!=std::string::npos,"the marker moves to the rematch row");
  int markers=0; at=0;
  while((at=text.find("\n> ",at))!=std::string::npos) { markers++; at+=3; }
  require(markers==1,"exactly one row carries the marker");
 }
 // --- Opening launch: the 8-statement handoff, statement by statement ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  // Pre-seed every piece of state the handoff and its preamble
  // must repair, so each statement is pinned by its effect.
  s.phoenixCinematicDone=true; s.poltriumphCinematicDone=true;
  s.story.active=true; s.cat.menuOpen=true;
  s.meal.counterOpen=true; s.meal.fightRewarded=true;
  s.meal.diners[0].fullness=0; // starving: applyHunger would start the fight at 90 HP
  s.closeQteCooldown=5; s.blackHoleQteFired=true; s.bossCluckCountdown=5;
  s.map.open=true;
  const auto* fourthEgg=cinematicDefById("fourth_egg");
  require(fourthEgg!=nullptr,"the fourth egg def exists");
  s.cinematicDef=fourthEgg;
  s.cinematic.finished=true; s.cinematic.anyFailure=true; // a failed entrance QTE, as if the player missed it
  s.cinematic.results[0].success=false; s.cinematic.results[0].disconnected=false; s.cinematic.everDisconnected[0]=false;
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the Opening fight launches");
  require(s.opening.fightReady(),"the S1 afterOrder priming holds on the opening path");
  require(s.progress.result==RunResult::Active,"beginRun sets result Active, required for observe()");
  require(s.progress.kind==RunKind::Rematch,"the preset install after the handoff sets kind Rematch, so the tier soy reads live");
  require(!s.phoenixCinematicDone && !s.poltriumphCinematicDone,"rearmPhaseCinematics re-arms both phase cinematics");
  require(s.arena.combat && s.arena.finalPhase==3,"makeOpeningFight builds Arena{true} with finalPhase 3");
  require(s.arena.ticks==0,"the fresh arena starts at tick 0");
  require(s.arena.targetHealth==600,"the fresh arena starts at constructor HP");
  require(!s.arena.scalingLatched,"scaling latches on the first stepped tick, not at construction");
  for(const auto& e:s.arena.eggs) require(!e.active,"the fresh arena holds no live eggs");
  require(s.arena.players[0].health==100,"no applyHunger: a starving diner still starts at full HP");
  require(s.arena.players[0].inventory==12,"the fresh arena stocks 12 eggs");
  require(s.arena.build[0].maxHealth==100,"applyBuilds installs the Fresh build over the fresh arena");
  require(s.arena.players[0].present,"setPresence latches the present player");
  for(int i=1;i<12;i++) require(!s.arena.players[static_cast<std::size_t>(i)].present,"setPresence leaves absent slots absent");
  require(!s.meal.counterOpen && !s.meal.fightRewarded,"meal.beginFight closes the counter and clears the reward flag");
  require(!s.story.active,"story.close() closes the story");
  require(!s.cat.menuOpen,"cat.close() closes the cat menu");
  require(s.closeQteCooldown==300 && !s.blackHoleQteFired && s.bossCluckCountdown==360,"the restart-safety preamble resets the QTE and cluck state");
  require(s.cinematicDef==nullptr,"the preamble clears the stale entrance cinematic");
  require(s.videoPending==0,"the preamble clears any pending video");
  require(!s.transitionCutscene.inBeats(),"the preamble resets the cutscene runner");
  require(!s.map.open,"the launch closes the map");
  require(s.suite.screen==SuiteScreen::Fight,"the launch lands on the fight screen");
  require(s.suite.fightKind==SuiteFightKind::Opening,"the fight latch records the Opening kind");
  require(s.suite.fightBoss==BossId::GoldenChicken && s.suite.fightTier==SuiteTier::Fresh && s.suite.fightPartySize==1,"the fight latch records boss, tier, and party size");
  require(s.suite.openingAttempts==1,"launch counts one Opening attempt");
  require(s.suite.attempts[static_cast<std::size_t>(BossId::GoldenChicken)]==0,"an Opening launch counts no rematch attempt");
  require(!s.regionalActive(),"the opening fight runs no encounter");
  require(s.bossFightActive(),"bossFightActive is true during the opening fight");
  require(saveBossProgress(s.bossProgress)==bossBefore,"launch marks no boss progress");
  require(!s.progress.openingVictory && !s.progress.genoGreeted,"launch sets no victory or greeting flag");
  require(s.ambientText.empty(),"launch writes no banner text");
  // No entrance cinematic and no intro QTE: the fight steps
  // straight into combat, and no Fourth Egg outcome ever lands.
  for(int t=0;t<30;t++) s.step(idle(),1);
  require(s.cinematicDef==nullptr,"no entrance cinematic arms during the opening fight");
  require(s.arena.ticks==30,"the fight steps from the first tick after selection");
 }
 // --- Opening launch through the select screen, and the rematch next door ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  launchRow(s,1,kSuiteOpeningRow);
  require(s.suite.fightKind==SuiteFightKind::Opening && s.arena.combat,"the select screen launches the Opening row as the opening fight");
  require(s.arena.ticks==0,"the fight sits at tick 0 on the launch tick");
  HEAP_SESSION(r);
  r.enterBossSuite();
  launchRow(r,1,kSuiteOpeningRow+1);
  require(r.suite.fightKind==SuiteFightKind::Encounter && r.regionalActive() && r.regional->id()==BossId::GoldenChicken,"the next row down launches the rematch encounter");
 }
 // --- Launch refusals: live fights, wrong ids, outside the suite ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the opening fight starts");
  s.step(idle(),1);
  const std::uint64_t ticks=s.arena.ticks; const int hp=s.arena.targetHealth;
  require(!s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"a second Opening launch refuses while the fight is live");
  require(!s.launchSuiteFight(BossId::CensusHen,1),"an encounter launch refuses while the opening fight is live");
  require(s.arena.ticks==ticks && s.arena.targetHealth==hp,"the refused launches leave the live fight intact");
  require(s.suite.screen==SuiteScreen::Fight,"the refused launches leave the fight screen");
  HEAP_SESSION(e);
  e.enterBossSuite();
  require(e.launchSuiteFight(BossId::KettleWarden,1),"the encounter starts");
  require(!e.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"an Opening launch refuses while an encounter is live");
  require(e.regionalActive() && e.regional->id()==BossId::KettleWarden,"the refused Opening launch leaves the encounter intact");
  require(!e.startSuiteOpeningFight(1),"the guard-free opening entry refuses while an encounter is live");
  HEAP_SESSION(w);
  w.enterBossSuite();
  require(!w.launchSuiteFight(SuiteFightKind::Opening,BossId::KettleWarden,1),"the Opening kind refuses any boss but the Golden Chicken");
  require(w.suite.screen==SuiteScreen::Select && w.suite.openingAttempts==0 && w.arena.ticks==0,"the refused launch leaves the select screen and no fight");
  HEAP_SESSION(plain);
  require(!plain.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"launch refuses outside the suite");
  require(!plain.suite.active && !plain.opening.fightReady() && plain.arena.ticks==0,"the refused launch primes nothing and builds no fight");
 }
 // --- HP table: absolute pins and the campaign-handoff comparison ---
 {
  for(unsigned presence:{1u,3u,7u,4095u}) {
   const int n=presence==1?1:presence==3?2:presence==7?3:12;
   HEAP_SESSION(s);
   s.enterBossSuite();
   require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,presence),"the opening fight launches");
   s.step(idle(),presence); // the first step latches scaling
   require(s.arena.phaseMaxHealth==scalingHealthFor(goldenOpeningScaling(),n),"the phase HP follows the capped opening bar");
   require(s.arena.targetHealth==scalingHealthFor(goldenOpeningScaling(),n),"the boss HP follows the capped opening bar");
   require(s.arena.encounterPartySize==n,"the scaling latch records the party size");
   require(s.suite.fightPartySize==n,"the fight latch records the party size");
  }
  HEAP_SESSION(solo);
  solo.enterBossSuite();
  require(solo.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the solo opening fight launches");
  solo.step(idle(),1);
  require(solo.arena.phaseMaxHealth==600,"the opening fight is 600 solo");
  // The suite opening fight equals a fresh campaign handoff at
  // the same presence, stepped identically: same HP table, same
  // presence, same builds. Only the boss table fields are
  // compared; boss AI positions are not pinned across paths.
  for(unsigned presence:{1u,7u,4095u}) {
   HEAP_SESSION(s);
   s.enterBossSuite();
   require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,presence),"the suite opening fight launches");
   HEAP_SESSION(campaign);
   campaignOpeningHandoff(campaign,presence);
   for(int t=0;t<30;t++) { s.step(idle(),presence); campaign.arena.step(idle()); }
   require(s.arena.targetHealth==campaign.arena.targetHealth,"suite opening HP equals campaign HP at the same presence");
   require(s.arena.phaseMaxHealth==campaign.arena.phaseMaxHealth,"suite opening phase HP equals campaign phase HP");
   require(s.arena.ticks==campaign.arena.ticks,"suite opening ticks equal campaign ticks");
   require(s.arena.boss.phase==campaign.arena.boss.phase,"suite opening phase equals campaign phase");
   for(int i=0;i<12;i++) {
    require(s.arena.players[static_cast<std::size_t>(i)].present==campaign.arena.players[static_cast<std::size_t>(i)].present,"suite presence equals campaign presence");
    require(s.arena.build[static_cast<std::size_t>(i)].maxHealth==campaign.arena.build[static_cast<std::size_t>(i)].maxHealth,"suite builds equal campaign builds at Fresh");
   }
  }
 }
 // --- Timer: arena ticks, frozen during cinematics, latched on resolution ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the fight starts");
  require(s.arena.ticks==0,"the timer starts at zero");
  for(int t=0;t<60;t++) s.step(idle(),1);
  require(s.arena.ticks==60,"sixty steps advance sixty ticks");
  require(formatSuiteTime(s.arena.ticks)=="0:01.00","sixty ticks formats one second through the shared formatter");
  // The timer freezes while a phase cinematic holds the arena.
  s.arena.targetHealth=0;
  for(int t=0;t<10 && !s.transitionCutscene.inBeats();t++) s.step(idle(),1);
  require(s.transitionCutscene.inBeats(),"the beats start");
  const std::uint64_t frozen=s.arena.ticks;
  for(int t=0;t<50;t++) { s.step(idle(),1); require(s.arena.ticks==frozen,"arena ticks freeze while the beats run"); }
  // The defeat latch captures the pre-resolution ticks, S1 style.
  HEAP_SESSION(w);
  w.enterBossSuite();
  require(w.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the wipe fight starts");
  for(int t=0;t<30;t++) w.step(idle(),1);
  require(w.arena.ticks==30,"thirty steps ran before the wipe");
  w.arena.players[0].health=0;
  w.step(idle(),1);
  require(w.suite.screen==SuiteScreen::Results && !w.suite.resultVictory,"the wipe resolves on the next step");
  require(w.suite.resultTicks==31,"the latch captures the resolving tick");
  require(w.suite.resultTicks==w.arena.ticks,"the latch equals the frozen arena ticks");
  require(w.bossSuiteText().find("You fell at "+formatSuiteTime(31))!=std::string::npos,"the card formats the latched ticks");
 }
 // --- Phase transitions: beats run, QTEs run, videos never arm ---
 {
  // A full opening fight with videos armed: both transitions run
  // their beats and ending QTEs, and videoPending stays 0 on
  // every tick (pinned inside the drivers).
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.videoArmed=true;
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the armed fight starts");
  const std::uint64_t victoryTicks=driveOpeningVictory(s,1);
  require(victoryTicks>0,"the full fight takes ticks");
  require(s.videoPending==0,"no video pends at the end of the armed fight");
  require(s.phoenixCinematicDone && s.poltriumphCinematicDone,"both phase cinematics ran");
  require(s.suite.resultPhase==3,"the victory latches phase 3");
  // Direct pins on the live opening path: each arming site in
  // startPhaseCinematic stays disarmed while a suite opening
  // fight is live. S1 pinned these on select-screen sessions;
  // the opening fight is the only path that can arm video, so
  // S2 pins them here, mid-fight.
  HEAP_SESSION(p);
  p.enterBossSuite();
  p.videoArmed=true;
  require(p.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the Phoenix pin fight starts");
  p.arena.boss.phase=1; p.arena.targetHealth=0; p.arena.finalPhase=3;
  require(p.startPhaseCinematic(idle(),1),"the Phoenix transition starts mid-fight");
  require(p.cinematicDef!=nullptr && std::string(p.cinematicDef->id)=="phoenix_awakening","the Phoenix beats start mid-fight");
  require(p.videoPending==0,"the suite arms no Depths video on the opening path");
  HEAP_SESSION(v);
  v.enterBossSuite();
  v.videoArmed=true;
  require(v.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the Poltriumph pin fight starts");
  v.arena.boss.phase=2; v.arena.targetHealth=0; v.arena.finalPhase=3;
  require(v.startPhaseCinematic(idle(),1),"the Poltriumph transition starts mid-fight");
  require(v.cinematicDef!=nullptr && std::string(v.cinematicDef->id)=="poltriumph","the Poltriumph beats start mid-fight");
  require(v.videoPending==0,"the suite arms no Void video on the opening path");
  // Re-arm mid-fight (the Java re-application after a surface
  // recreation): the native guard holds without any Java help.
  HEAP_SESSION(m);
  m.enterBossSuite();
  require(m.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the re-arm fight starts");
  for(int t=0;t<30;t++) m.step(idle(),1);
  m.videoArmed=true;
  drivePhaseTransition(m,1,1);
  require(m.videoPending==0,"a mid-fight re-arm still arms no video");
  // The Poltriumph ending QTE is the group black-hole mash.
  HEAP_SESSION(q);
  q.enterBossSuite();
  require(q.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the mash fight starts");
  drivePhaseTransition(q,1,1);
  q.arena.targetHealth=0;
  for(int t=0;t<1000 && (q.transitionCutscene.inBeats() || q.cinematicDef==nullptr);t++) { topUp(q,1); q.step(idle(),1); }
  require(q.cinematicDef!=nullptr && std::string(q.cinematicDef->id)=="poltriumph","the Poltriumph cinematic runs");
  for(int t=0;t<1000 && q.cinematic.promptCount<1;t++) { topUp(q,1); q.step(idle(),1); }
  require(q.cinematic.promptCount>=1 && q.cinematic.prompts[0].action==QteAction::Mash,"the P2 to P3 ending QTE is the group mash");
 }
 // --- L2 skip: beats skip on a fresh L2 edge, nothing else skips ---
 {
  // A fresh L2 edge ends the beats early and starts the QTE.
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the skip fight starts");
  s.arena.targetHealth=0;
  for(int t=0;t<10 && !s.transitionCutscene.inBeats();t++) s.step(idle(),1);
  require(s.transitionCutscene.inBeats(),"the beats start");
  require(!s.transitionCutscene.skipped,"no skip has fired yet");
  auto l2=idle(); l2[0].aimHold=true;
  s.step(l2,1);
  require(s.transitionCutscene.skipped,"a fresh L2 edge skips the beats");
  require(!s.transitionCutscene.inBeats(),"the beats end on the skip");
  require(s.cinematicDef!=nullptr,"the ending QTE begins on the skip");
  // Action buttons never skip, and neither does the lock toggle.
  HEAP_SESSION(a);
  a.enterBossSuite();
  require(a.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the no-skip fight starts");
  a.arena.targetHealth=0;
  for(int t=0;t<10 && !a.transitionCutscene.inBeats();t++) a.step(idle(),1);
  require(a.transitionCutscene.inBeats(),"the beats start");
  for(int t=0;t<10;t++) {
   auto mash=idle(); mash[0].interact=true; mash[0].fire=true; mash[0].dodge=true; mash[0].lockToggle=true;
   a.step(mash,1);
   require(!a.transitionCutscene.skipped,"action buttons and the lock toggle never skip");
   require(a.transitionCutscene.inBeats(),"the beats continue through action presses");
  }
  // L2 held from the firing tick is seeded held: only a release
  // and a fresh press skips.
  HEAP_SESSION(h);
  h.enterBossSuite();
  require(h.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the held-L2 fight starts");
  h.arena.targetHealth=0;
  auto held=idle(); held[0].aimHold=true;
  h.step(held,1); // the firing tick seeds the hold
  require(h.transitionCutscene.inBeats(),"the beats start under a held L2");
  for(int t=0;t<10;t++) { h.step(held,1); require(!h.transitionCutscene.skipped,"a held L2 never skips"); }
  h.step(idle(),1); // release
  h.step(held,1); // fresh press
  require(h.transitionCutscene.skipped,"a fresh L2 edge after release skips");
  // The ending QTE is never skippable: the runner handed off.
  HEAP_SESSION(e);
  e.enterBossSuite();
  require(e.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the QTE fight starts");
  e.arena.targetHealth=0;
  for(int t=0;t<1000 && (e.transitionCutscene.inBeats() || e.cinematicDef==nullptr);t++) { topUp(e,1); e.step(idle(),1); }
  require(e.cinematicDef!=nullptr && !e.transitionCutscene.inBeats(),"the ending QTE begins");
  for(int t=0;t<1000 && e.cinematic.state!=QteState::AwaitingInput;t++) { topUp(e,1); e.step(idle(),1); }
  require(e.cinematic.state==QteState::AwaitingInput,"the prompt opens");
  auto skip=idle(); skip[0].aimHold=true;
  e.step(skip,1);
  require(e.cinematicDef!=nullptr && !e.cinematic.finished,"an L2 edge during the QTE skips nothing");
 }
 // --- Victory tail: latch plus every campaign suppression ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.videoArmed=true;
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the victory fight starts");
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  const std::string domainBefore=saveDomainState(s.domain);
  const std::string questsBefore=saveQuests(s.quests);
  const std::string mealBefore=saveMealState(s.meal);
  const std::string creditBefore=saveCreditLog(s.creditLog);
  const std::string campaignBefore=saveCampaign(s.campaign);
  const std::string levelsBefore=saveLevels(s.levels);
  const std::string loadoutsBefore=saveLoadouts(s.loadouts);
  const std::string clockBefore=saveWorldClock(s.clock);
  const std::string weatherBefore=saveWeather(s.weather);
  driveOpeningVictory(s,1);
  require(saveBossProgress(s.bossProgress)==bossBefore,"victory records no opening victory, no XP, no credit");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount==0,"no recordOpeningVictory runs");
  require(saveLevels(s.levels)==levelsBefore,"victory grants no XP");
  require(saveLoadouts(s.loadouts)==loadoutsBefore,"victory grants no bowl");
  require(saveCreditLog(s.creditLog)==creditBefore,"victory grants no victory credit");
  require(saveDomainState(s.domain)==domainBefore,"victory touches no Domain state");
  require(!s.domainShowScene.active,"no Domain show begins on a suite opening victory");
  require(!s.domain.domainUnlocked,"no Domain unlock is granted");
  require(s.ambientText.empty(),"victory writes no banner text");
  require(s.world.gateCooldown==0,"victory sets no gate cooldown");
  require(!s.world.exploring,"victory enters no exploration");
  require(saveMealState(s.meal)==mealBefore,"victory grants no meal reward");
  require(!s.meal.fightRewarded,"the reward flag stays clear");
  require(saveQuests(s.quests)==questsBefore,"victory mirrors no quest");
  require(saveCampaign(s.campaign)==campaignBefore,"victory touches no campaign record");
  require(saveWorldClock(s.clock)==clockBefore,"the fight advances no clock");
  require(saveWeather(s.weather)==weatherBefore,"the fight advances no weather");
  require(!s.progress.openingVictory,"kind Rematch keeps openingVictory clear on a suite victory");
  require(s.progress.victories==1 && s.progress.defeats==0,"observe() moves only the suite-owned progress counters");
  require(!s.progress.genoGreeted,"victory greets nobody");
  require(s.suite.resultKind==SuiteFightKind::Opening,"the latch records the Opening kind");
  require(s.suite.resultBoss==BossId::GoldenChicken && s.suite.resultVictory,"the latch records the boss and the victory");
  require(s.suite.resultPhase==3,"the latch records phase 3");
  require(s.suite.resultPartySize==1 && s.suite.resultTier==SuiteTier::Fresh,"the latch records party size and tier");
  require(s.suite.resultTicks==s.arena.ticks,"the latch captures the frozen arena ticks");
  require(s.suite.openingBestTicks[0][1]==static_cast<std::int64_t>(s.suite.resultTicks),"victory records the Opening best time");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::GoldenChicken)][0][1]==-1,"victory records no rematch best time: the keys are separate");
  require(!s.bossFightActive(),"bossFightActive is false on the results screen");
 }
 // --- Defeat tails: suppression at every phase, no guidance ---
 {
  for(int wipePhase=1;wipePhase<=3;wipePhase++) {
   HEAP_SESSION(s);
   s.enterBossSuite();
   require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the defeat fight starts");
   const std::string bossBefore=saveBossProgress(s.bossProgress);
   const std::string domainBefore=saveDomainState(s.domain);
   const std::string mealBefore=saveMealState(s.meal);
   for(int p=1;p<wipePhase;p++) drivePhaseTransition(s,1,p);
   require(s.arena.boss.phase==wipePhase,"the fight reaches the wipe phase");
   forceOpeningWipe(s,1);
   require(s.suite.resultPhase==wipePhase,"the wipe latches the phase it fell in");
   require(s.suite.resultKind==SuiteFightKind::Opening && !s.suite.resultVictory,"the latch records an Opening defeat");
   require(saveBossProgress(s.bossProgress)==bossBefore,"defeat records no boss progress");
   require(saveDomainState(s.domain)==domainBefore,"defeat touches no Domain state");
   require(saveMealState(s.meal)==mealBefore,"defeat touches no meal state");
   require(s.ambientText.empty(),"defeat writes no guidance text: Geno's errand must not fire from a suite loss");
   require(!s.progress.genoGreeted,"defeat greets nobody");
   require(!s.world.exploring,"defeat enters no exploration");
   require(!s.meal.counterOpen,"defeat opens no counter");
   require(!s.domainShowScene.active,"defeat begins no Domain show");
   require(s.suite.openingBestTicks[0][1]==-1,"defeat records no best time");
   require(!s.bossFightActive(),"bossFightActive is false on the results screen");
   const std::string text=s.bossSuiteText();
   require(text.find("errand")==std::string::npos && text.find("Miss Ramen")==std::string::npos && text.find("812")==std::string::npos,"the defeat card carries no guidance text");
   require(text.find("Geno")==std::string::npos,"the defeat card names no canon character");
  }
 }
 // --- Per-tick guard: the Domain never spends on the opening path ---
 {
  HEAP_SESSION(s);
  require(unlockDomain(s.domain),"the Domain unlocks before the suite fight");
  require(canUseDomain(s.domain),"the charge is available before the suite fight");
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the suite fight starts");
  const std::string domainBefore=saveDomainState(s.domain);
  for(int t=0;t<30;t++) { auto use=idle(); use[0].interact=(t%2==0); s.step(use,1); }
  require(canUseDomain(s.domain),"thirty interact edges spend no Domain charge in the suite");
  require(!s.arena.domainActive,"no spend ever lights the main arena: it has no spend site");
  require(saveDomainState(s.domain)==domainBefore,"RTDOMAIN is byte-identical across the suite fight");
  require(s.ambientText.empty(),"no Domain spend line is written in the suite");
  // The whole fight, including both transitions, with the charge
  // available and Confirm spammed: still no spend.
  HEAP_SESSION(f);
  require(unlockDomain(f.domain),"the full-fight Domain unlocks");
  f.enterBossSuite();
  f.videoArmed=true;
  require(f.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the full fight starts");
  const std::string fullBefore=saveDomainState(f.domain);
  for(int p=1;p<=2;p++) {
   f.arena.targetHealth=0;
   for(int t=0;t<4000 && !(f.cinematicDef==nullptr && f.arena.boss.phase==p+1);t++) { topUp(f,1); auto use=idle(); use[0].interact=(t%2==0); f.step(use,1); require(canUseDomain(f.domain),"the charge survives every transition tick"); }
  }
  require(saveDomainState(f.domain)==fullBefore,"RTDOMAIN is byte-identical across the full fight");
  require(!f.arena.domainActive,"the full fight never lights the arena");
 }
 // --- Per-tick guard: mastery never banks on the opening path ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.suite.tier=SuiteTier::Seasoned; // launch installs the selected tier
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the Seasoned suite fight starts");
  const std::string masteryBefore=saveMastery(s.mastery);
  const std::string levelsBefore=saveLevels(s.levels);
  for(int t=0;t<30;t++) {
   s.arena.masteryXp[0][kTechWokHei]=50; // an arena grant every tick, banked by the next drain in campaign
   s.step(idle(),1);
  }
  require(saveMastery(s.mastery)==masteryBefore,"thirty injected grants bank nothing in the suite");
  require(saveLevels(s.levels)==levelsBefore,"no tier-up re-applies builds in the suite");
  require(s.arena.masteryXp[0][kTechWokHei]==0,"the suite drain zeroes the accumulator without granting");
  // Control: the same injection banks through the campaign drain.
  HEAP_SESSION(c);
  c.arena.masteryXp[0][kTechWokHei]=5;
  const int wokBefore=c.mastery[0].xp[kTechWokHei];
  c.drainMasteryXp();
  require(c.mastery[0].xp[kTechWokHei]==wokBefore+5,"the control drain banks the arena grant");
 }
 // --- Per-tick guard: participation credit is never observed ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.campaign.campaignId=987654321ull; // a campaign id that would grant, if the observer ran
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the suite fight starts");
  const std::string creditBefore=saveCreditLog(s.creditLog);
  const std::string campaignBefore=saveCampaign(s.campaign);
  s.arena.reviveCompletions[0]=3;
  s.arena.cureCompletions[1]=2;
  s.arena.guardBlocks[2]=4;
  for(int t=0;t<5;t++) s.step(idle(),1);
  require(s.lastOpeningRevives[0]==0 && s.lastOpeningCures[1]==0 && s.lastOpeningGuards[2]==0,"the suite never advances the opening participation baselines");
  require(saveCreditLog(s.creditLog)==creditBefore,"no act credit is granted in the suite");
  require(saveCampaign(s.campaign)==campaignBefore,"the campaign record is untouched in the suite");
  // Control: the same injection advances the baselines in campaign.
  HEAP_SESSION(c);
  c.arena.reviveCompletions[0]=3;
  c.observeParticipationCredit();
  require(c.lastOpeningRevives[0]==3,"the control observation advances the baseline");
 }
 // --- Per-tick guard: hunger never ticks (D-S14), zero world time ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the fight starts");
  s.meal.diners[0].fullness=5; s.meal.diners[0].decayTicks=0;
  s.meal.diners[1].fullness=3; s.meal.diners[1].decayTicks=0;
  const std::string mealBefore=saveMealState(s.meal);
  const std::string clockBefore=saveWorldClock(s.clock);
  const std::string weatherBefore=saveWeather(s.weather);
  for(int t=0;t<600;t++) { topUp(s,1); s.step(idle(),1); }
  require(s.meal.diners[0].fullness==5 && s.meal.diners[0].decayTicks==0,"six hundred fight ticks decay no hunger");
  require(s.meal.diners[1].fullness==3 && s.meal.diners[1].decayTicks==0,"hunger stays frozen for absent slots too");
  require(saveMealState(s.meal)==mealBefore,"the meal record never moves during the fight");
  require(saveWorldClock(s.clock)==clockBefore,"the fight advances no clock in 600 ticks");
  require(saveWeather(s.weather)==weatherBefore,"the fight advances no weather");
  HEAP_SESSION(sel);
  sel.enterBossSuite();
  const std::string selClock=saveWorldClock(sel.clock);
  for(int t=0;t<600;t++) sel.step(idle(),1);
  require(saveWorldClock(sel.clock)==selClock,"the select screen advances no clock in 600 ticks");
 }
 // --- Retry and select loop: rebuild equals fresh, no entrance, no QTE ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the fight starts");
  driveOpeningVictory(s,1);
  const std::uint64_t firstTicks=s.suite.resultTicks;
  confirmStep(s,1); // single-press Confirm retries
  require(s.suite.screen==SuiteScreen::Fight,"Confirm retries from the results screen");
  require(s.suite.fightKind==SuiteFightKind::Opening && s.arena.combat,"the retry rebuilds the opening fight");
  require(s.arena.ticks==1,"the retried fight restarts its timer (one release step ran)");
  require(s.arena.boss.phase==1 && s.arena.targetHealth==s.arena.phaseMaxHealth,"the retried fight restarts at phase 1 with full HP");
  require(s.arena.phaseMaxHealth==600,"the retried fight keeps the solo HP table");
  require(s.arena.players[0].present && s.arena.build[0].maxHealth==100,"the retried fight keeps the presence and the builds");
  require(!s.phoenixCinematicDone && !s.poltriumphCinematicDone,"the retry re-arms both phase cinematics");
  require(s.cinematicDef==nullptr && s.videoPending==0,"the retry arms no cinematic and no video");
  require(s.suite.openingAttempts==2,"retry counts a second Opening attempt");
  require(s.progress.result==RunResult::Active && s.progress.kind==RunKind::Rematch,"the retry re-runs the handoff plus the preset install");
  for(int t=0;t<30;t++) s.step(idle(),1);
  require(s.cinematicDef==nullptr,"the retry runs no entrance and no intro QTE");
  // Retry chains: victory, retry, victory, retry, defeat, select.
  driveOpeningVictory(s,1);
  require(s.suite.openingBestTicks[0][1]==static_cast<std::int64_t>(std::min(firstTicks,s.suite.resultTicks)),"the chain keeps the fastest best time");
  confirmStep(s,1);
  forceOpeningWipe(s,1);
  dodgeStep(s,1);
  require(s.suite.screen==SuiteScreen::Select,"the chain ends on the select screen");
  require(s.suite.openingAttempts==3,"the chain counts three Opening attempts");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::GoldenChicken)][0][1]==-1,"the chain records no rematch best time");
  require(!s.bossFightActive(),"bossFightActive is false back on the select screen");
  require(s.bossSuiteText()==s.suite.selectText(),"the select screen shows the select text again");
  // A held Confirm across the victory does not auto-retry.
  HEAP_SESSION(h);
  h.enterBossSuite();
  require(h.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the held fight starts");
  drivePhaseTransition(h,1,1);
  drivePhaseTransition(h,1,2);
  h.arena.targetHealth=0;
  auto held=idle(); held[0].interact=true;
  for(int t=0;t<4000 && h.suite.screen!=SuiteScreen::Results;t++) h.step(held,1);
  require(h.suite.screen==SuiteScreen::Results,"the held Confirm still resolves the victory");
  for(int t=0;t<10;t++) h.step(held,1);
  require(h.suite.screen==SuiteScreen::Results,"a held Confirm never auto-retries");
  h.step(idle(),1);
  confirmStep(h,1);
  require(h.suite.screen==SuiteScreen::Fight && h.suite.fightKind==SuiteFightKind::Opening,"a fresh Confirm edge retries the opening fight");
  // A held Dodge across the wipe does not bounce to select.
  HEAP_SESSION(d);
  d.enterBossSuite();
  require(d.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the dodge fight starts");
  auto heldDodge=idle(); heldDodge[0].dodge=true;
  d.arena.players[0].health=0;
  for(int t=0;t<4000 && d.suite.screen!=SuiteScreen::Results;t++) d.step(heldDodge,1);
  require(d.suite.screen==SuiteScreen::Results,"the held Dodge still resolves the wipe");
  for(int t=0;t<10;t++) d.step(heldDodge,1);
  require(d.suite.screen==SuiteScreen::Results,"a held Dodge never bounces to select");
  d.step(idle(),1);
  dodgeStep(d,1);
  require(d.suite.screen==SuiteScreen::Select,"a fresh Dodge edge returns to select");
  // Same-tick Confirm + Dodge on results: Confirm wins, the retry
  // launches and never strands the live fight on select.
  HEAP_SESSION(tie);
  tie.enterBossSuite();
  require(tie.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the tie fight starts");
  forceOpeningWipe(tie,1);
  tie.step(idle(),1);
  auto both=idle(); both[0].interact=true; both[0].dodge=true;
  tie.step(both,1);
  require(tie.suite.screen==SuiteScreen::Fight && tie.arena.combat,"Confirm wins the results-screen tie: the retry launches");
  // Same-tick nav + Confirm on select: navigation applies first,
  // so the launch uses the newly selected Opening row.
  HEAP_SESSION(nav);
  nav.enterBossSuite();
  for(int i=0;i<13;i++) navStep(nav,1,1.f);
  require(nav.suite.selection==13,"the selection sits one row above the Opening row");
  auto navBoth=idle(); navBoth[0].z=1.f; navBoth[0].interact=true;
  nav.step(navBoth,1);
  require(nav.suite.screen==SuiteScreen::Loadout && nav.suite.pendingKind==SuiteFightKind::Opening,"same-tick nav + Confirm launches the newly selected Opening row"); // RT-8: the launch now waits on the item loadout
  nav.step(idle(),1); auto go=idle(); go[0].interact=true; nav.step(go,1);
  require(nav.suite.fightKind==SuiteFightKind::Opening && nav.arena.combat,"Start fight on the loadout launches the Opening row");
 }
 // --- Restart and abandon: the pause-menu paths on the opening fight ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the fight starts");
  for(int t=0;t<30;t++) s.step(idle(),1);
  s.arena.targetHealth=100;
  s.arena.players[0].health=50;
  const std::string bossBefore=saveBossProgress(s.bossProgress);
  const std::string clockBefore=saveWorldClock(s.clock);
  require(s.restartSuiteFight(1),"the suite restart rebuilds the opening fight");
  require(s.arena.combat && s.suite.fightKind==SuiteFightKind::Opening,"the rebuilt fight is the opening fight");
  require(s.arena.ticks==0,"the rebuilt fight restarts its timer");
  require(s.arena.targetHealth==600 && s.arena.boss.phase==1,"the rebuilt fight restores full boss HP at phase 1");
  require(s.arena.players[0].health==100,"the rebuilt fight restores full player HP");
  require(s.suite.openingAttempts==2,"restart counts a new attempt");
  require(saveBossProgress(s.bossProgress)==bossBefore,"restart touches no boss progress");
  require(saveWorldClock(s.clock)==clockBefore,"restart moves no clock");
  require(s.suite.screen==SuiteScreen::Fight,"restart stays on the fight screen");
  require(s.bossFightActive(),"bossFightActive stays true after restart");
  // Restart mid-beats rebuilds cleanly: no stranded cinematic.
  s.arena.targetHealth=0;
  for(int t=0;t<10 && !s.transitionCutscene.inBeats();t++) s.step(idle(),1);
  require(s.transitionCutscene.inBeats(),"the beats start");
  require(s.restartSuiteFight(1),"restart rebuilds mid-beats");
  require(s.cinematicDef==nullptr && !s.transitionCutscene.inBeats(),"the rebuilt fight holds no stale cinematic");
  require(!s.phoenixCinematicDone && !s.poltriumphCinematicDone,"the rebuilt fight re-arms its cinematics");
  require(s.videoPending==0,"the rebuilt fight pends no video");
  require(s.arena.ticks==0 && s.arena.boss.phase==1,"the rebuilt fight restarts");
  for(int t=0;t<10;t++) s.step(idle(),1);
  require(s.arena.ticks==10,"the rebuilt fight steps normally");
  // Restart mid-QTE rebuilds cleanly too.
  s.arena.targetHealth=0;
  for(int t=0;t<1000 && (s.transitionCutscene.inBeats() || s.cinematicDef==nullptr);t++) { topUp(s,1); s.step(idle(),1); }
  require(s.cinematicDef!=nullptr && !s.transitionCutscene.inBeats(),"the ending QTE begins");
  require(s.restartSuiteFight(1),"restart rebuilds mid-QTE");
  require(s.cinematicDef==nullptr && s.arena.ticks==0,"the rebuilt fight holds no stale QTE");
  // Restart refuses off the fight screen, and outside the suite.
  require(s.abandonSuiteFight(),"abandon returns to the select screen");
  require(s.suite.screen==SuiteScreen::Select && !s.regionalActive() && s.arena.ticks==0 && s.arena.targetHealth==600 && s.arena.boss.phase==1,"abandon ends the fight and restores the fresh arena construction");
  require(!s.bossFightActive(),"bossFightActive is false after abandon");
  require(!s.restartSuiteFight(1),"restart refuses on the select screen");
  require(!s.abandonSuiteFight(),"abandon refuses on the select screen");
  HEAP_SESSION(plain);
  require(!plain.restartSuiteFight(1),"restart refuses outside the suite");
  require(!plain.abandonSuiteFight(),"abandon refuses outside the suite");
  // Abandon records nothing: no defeat, no best time.
  HEAP_SESSION(a);
  a.enterBossSuite();
  require(a.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the abandoned fight starts");
  for(int t=0;t<40;t++) a.step(idle(),1);
  require(a.abandonSuiteFight(),"abandon ends the fight");
  require(a.suite.openingBestTicks[0][1]==-1,"abandon records no best time");
  require(a.suite.openingAttempts==1,"abandon keeps the launch attempt only");
  require(a.cinematicDef==nullptr && a.videoPending==0,"abandon clears cinematic state");
  // Abandon mid-beats clears the cinematic too, and the suite
  // relaunches cleanly afterward.
  HEAP_SESSION(b);
  b.enterBossSuite();
  require(b.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the beats fight starts");
  b.arena.targetHealth=0;
  for(int t=0;t<10 && !b.transitionCutscene.inBeats();t++) b.step(idle(),1);
  require(b.transitionCutscene.inBeats(),"the beats start");
  require(b.abandonSuiteFight(),"abandon ends the fight mid-beats");
  require(b.cinematicDef==nullptr && !b.transitionCutscene.inBeats() && b.videoPending==0,"abandon clears the beats");
  require(b.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the suite relaunches after abandon");
  require(b.arena.ticks==0 && b.arena.boss.phase==1,"the relaunched fight is fresh");
  // Restart and abandon refuse on the results screen.
  HEAP_SESSION(r);
  r.enterBossSuite();
  require(r.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the results fight starts");
  forceOpeningWipe(r,1);
  require(!r.restartSuiteFight(1),"restart refuses on the results screen");
  require(!r.abandonSuiteFight(),"abandon refuses on the results screen");
  require(r.suite.screen==SuiteScreen::Results,"the refused calls leave the results screen");
 }
 // --- Tier presets on the opening path: kind, soy, builds, keying ---
 {
  // The mechanism, pinned directly: beginRun(Opening) alone
  // leaves combatSoy at None even with soy equipped, and the
  // preset install after it restores the tier soy. This is why
  // the opening launch installs the preset AFTER the handoff.
  HEAP_SESSION(mech);
  mech.enterBossSuite();
  mech.progress.equipped[0]=Soy::Aged; mech.progress.owned[0]=1u|(1u<<static_cast<unsigned>(Soy::Aged));
  require(mech.startSuiteOpeningFight(1),"the bare handoff runs");
  require(mech.progress.kind==RunKind::Opening,"the bare handoff leaves kind Opening");
  require(mech.progress.combatSoy(0)==Soy::None,"combatSoy reads None while kind is Opening");
  mech.installSuitePreset(SuiteTier::Seasoned);
  require(mech.progress.kind==RunKind::Rematch,"the preset install sets kind Rematch");
  require(mech.progress.combatSoy(0)==Soy::Aged,"combatSoy reads the tier soy after the install");
  // Every tier launches the opening fight with its preset live.
  for(SuiteTier tier:{SuiteTier::Fresh,SuiteTier::Seasoned,SuiteTier::Maxed}) {
   HEAP_SESSION(s);
   s.enterBossSuite();
   s.suite.tier=tier; // launch installs the currently selected tier
   require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the tier opening fight launches");
   require(s.progress.kind==RunKind::Rematch,"the opening fight runs kind Rematch for soy");
   require(s.progress.result==RunResult::Active,"the opening fight runs an Active result");
   require(validProgress(s.progress),"the installed progress is valid");
   for(int i=0;i<12;i++) {
    const std::size_t idx=static_cast<std::size_t>(i);
    require(levelEquals(s.levels[idx],suiteTierLevel(tier)),"every slot installs the tier level");
    require(loadoutEquals(s.loadouts[idx],suiteTierLoadout(tier)),"every slot installs the tier loadout");
    require(s.mastery[idx].xp==suiteTierMastery(tier).xp,"every slot installs the tier mastery");
    require(validLoadout(s.levels[idx],s.loadouts[idx]),"every installed slot loadout is valid");
    require(s.progress.combatSoy(static_cast<unsigned>(i))==suiteTierSoy(tier),"combatSoy returns the tier soy at every slot");
   }
   require(s.suite.fightTier==tier,"the fight latches the tier");
   s.step(idle(),1);
   for(int i=0;i<12;i++) require(s.arena.soy[static_cast<std::size_t>(i)]==suiteTierSoy(tier),"the arena reads the tier soy every tick");
   if(tier==SuiteTier::Fresh) require(s.arena.build[0].maxHealth==100,"Fresh builds at 100 max HP");
   if(tier==SuiteTier::Maxed) require(s.arena.build[0].maxHealth>100,"Maxed builds above 100 max HP");
  }
  // Tier switching on select, then launch: the fight takes the
  // newly selected tier, and the result latches it.
  HEAP_SESSION(sw);
  sw.enterBossSuite();
  tierStep(sw,1,1.f);
  tierStep(sw,1,1.f);
  require(sw.suite.tier==SuiteTier::Maxed,"two stick steps reach Maxed");
  require(sw.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the Maxed fight starts");
  require(sw.levels[0].level==50,"the Maxed fight runs Maxed slot state");
  require(sw.progress.combatSoy(0)==Soy::Harmony,"the Maxed fight runs Harmony soy");
  driveOpeningVictory(sw,1);
  require(sw.suite.resultTier==SuiteTier::Maxed,"the result latches Maxed");
  require(sw.suite.openingBestTicks[2][1]==static_cast<std::int64_t>(sw.suite.resultTicks),"the Maxed victory records its own best time");
  require(sw.suite.openingBestTicks[0][1]==-1,"the Fresh best time is untouched by the Maxed victory");
  // Switching back to Fresh re-installs exactly, then launches.
  dodgeStep(sw,1);
  tierStep(sw,1,1.f);
  require(sw.suite.tier==SuiteTier::Fresh,"the tier wraps back to Fresh");
  require(sw.levels[0].level==1 && sw.progress.combatSoy(0)==Soy::None,"Fresh re-install restores level 1 and sauceless");
  require(sw.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the Fresh fight starts after the switch-back");
  require(sw.arena.build[0].maxHealth==100,"the Fresh fight rebuilds Fresh builds");
  // Party-size keying: a 2-player victory is a separate entry.
  HEAP_SESSION(two);
  two.enterBossSuite();
  require(two.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,3),"the 2-player fight starts");
  two.step(idle(),3); // the first step latches scaling
  require(two.arena.phaseMaxHealth==825,"the 2-player fight scales to 825");
  driveOpeningVictory(two,3);
  require(two.suite.openingBestTicks[0][2]==static_cast<std::int64_t>(two.suite.resultTicks),"the 2-player victory records its own best time");
  require(two.suite.openingBestTicks[0][1]==-1,"the solo best time is untouched by the 2-player victory");
 }
 // --- Adversarial: rotation, host change, disconnect, QTE suspension ---
 {
  // Rotation mid-fight: re-entry repairs priming and presets
  // without disturbing the live opening fight.
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the fight starts");
  for(int t=0;t<20;t++) s.step(idle(),1);
  s.arena.targetHealth=300;
  const std::uint64_t ticksBefore=s.arena.ticks;
  s.opening=MarketOpening{}; // a restore overlay clobbers the opening
  s.levels[0].level=50; // and clobbers slot state
  s.enterBossSuite(); // surface recreation re-enters
  require(s.suite.screen==SuiteScreen::Fight && s.arena.combat,"re-entry preserves the live opening fight");
  require(s.arena.targetHealth==300,"re-entry preserves boss HP");
  require(s.arena.ticks==ticksBefore,"re-entry adds no ticks");
  require(s.opening.fightReady(),"re-entry re-primes the opening");
  require(s.levels[0].level==1,"re-entry re-installs the Fresh preset over clobbered slot state");
  s.step(idle(),1);
  require(s.arena.ticks==ticksBefore+1,"the fight continues after re-entry");
  // Rotation mid-beats: the cinematic survives re-entry and the
  // transition completes.
  HEAP_SESSION(b);
  b.enterBossSuite();
  b.videoArmed=true;
  require(b.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the beats fight starts");
  b.arena.targetHealth=0;
  for(int t=0;t<10 && !b.transitionCutscene.inBeats();t++) b.step(idle(),1);
  require(b.transitionCutscene.inBeats(),"the beats start");
  b.opening=MarketOpening{};
  b.enterBossSuite();
  require(b.cinematicDef!=nullptr && b.transitionCutscene.inBeats(),"re-entry preserves the live beats");
  require(b.videoPending==0,"re-entry arms no video");
  for(int t=0;t<4000 && !(b.cinematicDef==nullptr && b.arena.boss.phase==2);t++) { topUp(b,1); b.step(idle(),1); }
  require(b.arena.boss.phase==2,"the transition completes after re-entry");
  // Rotation on results preserves the result and the best time.
  HEAP_SESSION(r);
  r.enterBossSuite();
  require(r.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the results fight starts");
  driveOpeningVictory(r,1);
  const std::int64_t bestBefore=r.suite.openingBestTicks[0][1];
  const std::uint64_t resultBefore=r.suite.resultTicks;
  r.enterBossSuite();
  require(r.suite.screen==SuiteScreen::Results,"re-entry preserves the results screen");
  require(r.suite.resultTicks==resultBefore,"re-entry preserves the result ticks");
  require(r.suite.openingBestTicks[0][1]==bestBefore,"re-entry preserves the best time");
  require(r.suite.openingAttempts==1,"re-entry preserves attempts");
  // Mid-fight host change: the fight steps on through a disconnect.
  HEAP_SESSION(m);
  m.enterBossSuite();
  require(m.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,5),"the 2-player fight starts");
  for(int t=0;t<10;t++) m.step(idle(),5);
  auto dropped=idle(); dropped[0].connected=false;
  for(int t=0;t<10;t++) m.step(dropped,5);
  require(m.arena.ticks==20,"the fight steps through a host disconnect");
  require(m.suite.lastHost==2,"the host hands over mid-fight");
  // Host change mid-select with the Opening row selected: the
  // selection survives and the new host launches the Opening row.
  HEAP_SESSION(sel);
  sel.enterBossSuite();
  for(int i=0;i<kSuiteOpeningRow;i++) navStep(sel,5,1.f);
  require(sel.suite.selection==kSuiteOpeningRow,"the selection sits on the Opening row");
  auto dropSel=idle(); dropSel[0].connected=false;
  sel.step(dropSel,5);
  require(sel.suite.selection==kSuiteOpeningRow,"a host change preserves the selection");
  require(sel.suite.lastHost==2,"the host hands over on the select screen");
  auto p3confirm=idle(); p3confirm[0].connected=false; p3confirm[2].interact=true;
  sel.step(p3confirm,5);
  require(sel.suite.screen==SuiteScreen::Loadout,"the new host opens the item loadout"); // RT-8
  sel.step(dropSel,5); sel.step(p3confirm,5);
  require(sel.suite.screen==SuiteScreen::Fight && sel.suite.fightKind==SuiteFightKind::Opening,"the new host launches the Opening row");
  // Full disconnect mid-fight: the fight steps hostless, the
  // wipe resolves hostless, and a Confirm held across the
  // disconnect never auto-retries (the S1 F1 shape, opening path).
  HEAP_SESSION(dark);
  dark.enterBossSuite();
  require(dark.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the dark fight starts");
  auto heldDiscHeld=idle(); heldDiscHeld[0].interact=true;
  dark.step(heldDiscHeld,1);
  require(dark.suite.confirmHeld,"the latch tracks the held Confirm");
  auto darkIn=idle(); for(auto& i:darkIn) i.connected=false; darkIn[0].interact=true;
  dark.arena.players[0].health=0;
  for(int i=0;i<10 && dark.suite.screen==SuiteScreen::Fight;i++) dark.step(darkIn,1);
  require(dark.suite.screen==SuiteScreen::Results,"the wipe resolves to the results screen while no host is present");
  require(!dark.suite.resultVictory,"the resolution is a defeat");
  require(dark.suite.lastHost==-1,"no host is present during the disconnect");
  for(int t=0;t<10;t++) dark.step(heldDiscHeld,1);
  require(dark.suite.screen==SuiteScreen::Results,"a Confirm held across the disconnect never auto-retries");
  dark.step(idle(),1);
  confirmStep(dark,1);
  require(dark.suite.screen==SuiteScreen::Fight && dark.suite.fightKind==SuiteFightKind::Opening,"a fresh Confirm edge retries after the disconnect");
  // Disconnect during the ending QTE suspends the deadline; the
  // QTE resolves after reconnect.
  HEAP_SESSION(q);
  q.enterBossSuite();
  require(q.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the suspend fight starts");
  q.arena.targetHealth=0;
  for(int t=0;t<1000 && (q.transitionCutscene.inBeats() || q.cinematicDef==nullptr);t++) { topUp(q,1); q.step(idle(),1); }
  for(int t=0;t<1000 && q.cinematic.state!=QteState::AwaitingInput;t++) { topUp(q,1); q.step(idle(),1); }
  require(q.cinematic.state==QteState::AwaitingInput,"the prompt opens");
  auto disc=idle(); for(auto& i:disc) i.connected=false;
  for(int t=0;t<200;t++) q.step(disc,1);
  require(q.cinematicDef!=nullptr && !q.cinematic.finished,"the disconnected QTE suspends instead of resolving");
  for(int t=0;t<2000 && q.cinematicDef!=nullptr;t++) { topUp(q,1); q.step(idle(),1); }
  require(q.cinematicDef==nullptr,"the QTE resolves after reconnect");
  for(int t=0;t<2000 && q.arena.boss.phase==1;t++) { topUp(q,1); q.step(idle(),1); }
  require(q.arena.boss.phase==2,"the transition completes after the suspended QTE");
 }
 // --- Results text, voice silence, camera parity ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the text fight starts");
  driveOpeningVictory(s,1);
  std::string text=s.bossSuiteText();
  require(text.find("BOSS SUITE RESULTS")==0,"the results card titles itself");
  require(text.find(std::string(bossDef(BossId::GoldenChicken)->displayName)+" - Victory in ")!=std::string::npos,"the results card names the boss and the victory time");
  require(text.find("Fight: Opening")!=std::string::npos,"the results card names the Opening fight");
  require(text.find("Reached Phase 3 of 3")!=std::string::npos,"the victory card names the reached phase from the one phase-count table");
  require(text.find("Tier: Fresh")!=std::string::npos,"the results card names the tier");
  require(text.find("Party: 1 at start")!=std::string::npos,"the results card names the start party size");
  require(text.find("Best this session: ")!=std::string::npos,"the results card names the best time");
  require(text.find("Attempts: 1")!=std::string::npos,"the results card names the Opening attempt count");
  require(text.find("HP ")==std::string::npos,"the results text never matches the HP pattern");
  require(text.find("Geno")==std::string::npos && text.find("Kuru Kuru")==std::string::npos,"the results text names no canon character or shop");
  require(text.find("\xE2\x80\x94")==std::string::npos,"the results text carries no em dash");
  HEAP_SESSION(g);
  g.enterBossSuite();
  require(g.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the defeat text fight starts");
  forceOpeningWipe(g,1);
  text=g.bossSuiteText();
  require(text.find(std::string(bossDef(BossId::GoldenChicken)->displayName)+" - You fell at ")!=std::string::npos,"the defeat card names the fall time");
  require(text.find("Fight: Opening")!=std::string::npos,"the defeat card names the Opening fight");
  require(text.find("Reached Phase 1 of 3")!=std::string::npos,"the defeat card names the reached phase");
  require(text.find("No victory yet this session")!=std::string::npos,"the defeat card names the empty best time");
  HEAP_SESSION(rem);
  rem.enterBossSuite();
  require(rem.launchSuiteFight(BossId::GoldenChicken,1),"the rematch starts");
  rem.regional->arena().players[0].health=0;
  for(int t=0;t<10 && rem.regionalActive();t++) rem.step(idle(),1);
  require(rem.suite.screen==SuiteScreen::Results,"the rematch wipe resolves");
  text=rem.bossSuiteText();
  require(text.find("Fight: Rematch")!=std::string::npos,"the rematch card names the rematch fight");
  require(text.find("Reached Phase 1 of 3")!=std::string::npos,"the rematch card keeps its phase line");
  // Voice: the suite is silent through the opening fight too.
  HEAP_SESSION(v);
  v.enterBossSuite();
  require(speakableText(v,1).empty(),"the select screen speaks nothing");
  require(v.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the voice fight starts");
  for(int t=0;t<30;t++) { v.step(idle(),1); require(speakableText(v,1).empty(),"the opening fight speaks nothing"); }
  forceOpeningWipe(v,1);
  require(speakableText(v,1).empty(),"the results screen speaks nothing");
  require(speakableTextAllSurfaces(v,1).empty(),"the results screen speaks nothing on any surface");
  // Camera: opening-fight steps run the camera, like encounters.
  HEAP_SESSION(cam);
  cam.setViewAspect(16.f/9.f);
  cam.enterBossSuite();
  CameraFrame sentinel=gameplayCameraFrame(); sentinel.zoom=7.5f;
  cam.camera.setGameplayBase(sentinel);
  cam.camera.shake(10,0.3f);
  require(cam.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the camera fight starts");
  for(int t=0;t<5;t++) cam.step(idle(),1);
  require(cam.camera.shakeTicks==5,"opening-fight steps advance the camera shake countdown");
  require(cam.camera.baseFrame().zoom!=7.5f,"opening-fight steps run party accommodation");
 }
 // --- bossFightActive transitions across the opening loop ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(!s.bossFightActive(),"bossFightActive is false on the select screen");
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the fight starts");
  require(s.bossFightActive(),"bossFightActive is true during the fight");
  s.arena.targetHealth=0;
  for(int t=0;t<10 && !s.transitionCutscene.inBeats();t++) s.step(idle(),1);
  require(s.transitionCutscene.inBeats(),"the beats start");
  require(s.bossFightActive(),"bossFightActive is true during the beats");
  for(int t=0;t<1000 && (s.transitionCutscene.inBeats() || s.cinematicDef==nullptr);t++) { topUp(s,1); s.step(idle(),1); }
  require(s.cinematicDef!=nullptr,"the ending QTE begins");
  require(s.bossFightActive(),"bossFightActive is true during the QTE");
  // The full loop in a second session: select, fight, results,
  // retry, abandon.
  HEAP_SESSION(loop);
  loop.enterBossSuite();
  require(!loop.bossFightActive(),"bossFightActive is false on the select screen");
  require(loop.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the loop fight starts");
  require(loop.bossFightActive(),"bossFightActive is true during the fight");
  driveOpeningVictory(loop,1);
  require(!loop.bossFightActive(),"bossFightActive is false on the results screen");
  confirmStep(loop,1);
  require(loop.bossFightActive(),"bossFightActive is true again on retry");
  require(loop.abandonSuiteFight(),"abandon ends the retry");
  require(!loop.bossFightActive(),"bossFightActive is false after abandon");
 }
 // --- Isolation extension: an opening suite session leaves all 43 records byte-identical ---
 {
  HEAP_SESSION(donor);
  buildDonor(donor);
  HEAP_SESSION(a);
  restoreDonor(a,donor);
  const auto before=allRecords(a);
  const std::uint32_t hashBefore=replayStateHash(a);
  // A full opening suite session over the restored campaign:
  // enter, navigate to the Opening row, cycle to Seasoned,
  // launch from the select screen, fight through a transition
  // to victory, retry, fight to defeat, return to select,
  // launch again, abandon, and end on Maxed.
  a.enterBossSuite();
  require(a.suite.active,"the suite activates over the restored campaign");
  for(int i=0;i<kSuiteOpeningRow;i++) navStep(a,1,1.f);
  require(a.suite.selection==kSuiteOpeningRow,"navigation reaches the Opening row over the restored campaign");
  tierStep(a,1,1.f);
  require(a.suite.tier==SuiteTier::Seasoned,"the tier cycles to Seasoned");
  a.videoArmed=true;
  confirmStep(a,1);
  require(a.suite.screen==SuiteScreen::Fight && a.suite.fightKind==SuiteFightKind::Opening,"Confirm launches the Opening fight");
  for(int t=0;t<30;t++) { topUp(a,1); a.step(idle(),1); }
  driveOpeningVictory(a,1);
  require(a.videoPending==0,"no video pends across the isolation fight");
  confirmStep(a,1);
  require(a.suite.screen==SuiteScreen::Fight,"Confirm retries");
  for(int t=0;t<10;t++) a.step(idle(),1);
  forceOpeningWipe(a,1);
  dodgeStep(a,1);
  require(a.suite.screen==SuiteScreen::Select,"Dodge returns to select");
  require(a.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the second opening fight starts");
  for(int t=0;t<10;t++) a.step(idle(),1);
  require(a.abandonSuiteFight(),"the second fight is abandoned");
  for(int i=0;i<3 && a.suite.tier!=SuiteTier::Maxed;i++) tierStep(a,1,1.f);
  require(a.suite.tier==SuiteTier::Maxed,"the run ends on the Maxed tier");
  // During the run, exactly the suite-owned records move
  // (progress 3, levels 9, loadouts 10, mastery 11, opening 12)
  // plus the arena record (0): the main arena IS the opening
  // fight arena, so it moves by design. The meal record must
  // NOT move (hunger skipped, reward suppressed, beginFight a
  // no-op on the donor meal), and no other record moves.
  const auto during=allRecords(a);
  for(std::size_t i=0;i<before.size();++i) {
   const bool owned=i==0 || i==3 || i==9 || i==10 || i==11 || i==12;
   if(owned) require(during[i]!=before[i],"a suite-owned record moves by design during the run");
   else require(during[i]==before[i],"a non-suite-owned record never moves during the run");
  }
  // Exit hygiene: the exitBossSuite JNI assigns a default
  // Session, exactly like newCampaign; heap-built, so no stack
  // temporary.
  a=std::move(*std::make_unique<Session>());
  require(!a.suite.active,"the exit reset clears the suite");
  restoreDonor(a,donor);
  const auto afterA=allRecords(a);
  const std::uint32_t hashA=replayStateHash(a);
  // Session B: the campaign-only control. Same restore, no suite.
  HEAP_SESSION(b);
  restoreDonor(b,donor);
  const auto afterB=allRecords(b);
  const std::uint32_t hashB=replayStateHash(b);
  for(std::size_t i=0;i<before.size();++i) {
   require(afterA[i]==afterB[i],"every record is byte-identical to the campaign-only control after re-restore");
   require(afterA[i]==before[i],"every record is byte-identical to the pre-suite restore after re-restore");
  }
  require(hashA==hashB,"the replay hash matches the campaign-only control");
  require(hashA==hashBefore,"the replay hash is unchanged by an opening suite session in the same process");
  // The restored campaign still plays: the clock advances, a
  // campaign fight starts, and the suite re-enters cleanly.
  const std::string clockBefore=saveWorldClock(a.clock);
  for(int t=0;t<60;++t) a.step(idle(),1);
  require(saveWorldClock(a.clock)!=clockBefore,"stepping advances the clock after the suite round-trip");
  require(a.startRegionalFight(BossId::TruffleTyrant,1),"a campaign fight starts cleanly after the suite round-trip");
  HEAP_SESSION(re);
  restoreDonor(re,donor);
  re.enterBossSuite();
  require(re.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the suite re-enters and launches the opening fight after a round-trip");
  require(re.arena.ticks==0 && re.arena.boss.phase==1,"the re-entered fight is fresh");
 }
 std::cout<<"boss suite S2 checks="<<checks<<" PASS\n";
 return 0;
}

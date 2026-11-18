// Boss Suite Batch S1, save isolation (plan B10.3): a full suite
// session leaves no trace in the campaign records. Session A
// restores a rich campaign record set, runs the suite (enter, tier
// switches, fight, victory, retry, defeat, abandon, exit), resets
// through the exit-hygiene path, and restores the same record set
// again; session B restores the same record set and never enters
// the suite. All 43 records must be byte-identical between A and B
// after the restore, and the replay hash must match. During the
// suite run itself, exactly the five suite-owned records may move
// (progress, levels, loadouts, mastery, opening: presets and
// priming); the other 38 must not move at all.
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
// Stack (C9-2, see boss_suite_s0_tests.cpp): heap-allocate every
// test Session behind a reference.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss suite S1 isolation assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
 }
}
// Every durable record serialization, in replayStateHash order (the
// 43-record v1 hash surface). Copied from the S0 suite.
std::array<std::string,43> allRecords(const Session& s) {
 return {saveArenaState(s.arena),saveWorld(s.world),saveQuests(s.quests),saveProgress(s.progress),saveWorldClock(s.clock),saveNpcMemory(s.npcMemory),saveBossProgress(s.bossProgress),saveDomainState(s.domain),saveMealState(s.meal),saveLevels(s.levels),saveLoadouts(s.loadouts),saveMastery(s.mastery),saveOpeningState(s.opening),saveWeather(s.weather),saveWinter(s.winter),saveFortune(s.fortune),saveChats(s.chats),saveCat(s.cat),saveNarrative(s.story),saveHospital(s.hospital),saveCreditLog(s.creditLog),saveCampaign(s.campaign),saveNpcRoster(s.npcs),saveMissRamenExterior(s.missRamen),saveMissRamenInterior(s.missInterior),saveHurricaneBettysExterior(s.bettysExterior),saveHurricaneBettysInterior(s.bettysInterior),saveTotalityWall(s.totalityWall),saveWorcesterCommon(s.worcesterCommon),saveUnionStation(s.unionStation),saveMechanicsHall(s.mechanicsHall),saveBlackstoneCanal(s.blackstoneCanal),saveBancroftTower(s.bancroftTower),saveGreenHillPark(s.greenHillPark),saveAntiquarianSociety(s.antiquarianSociety),saveHistoricalEasterEggs(s.easterEggs),saveHistoricalMap(s.historicalMap),saveSouthbridgeNpcs(s.southbridgeNpcs),saveHistoricalNpcs(s.historicalNpcs),saveConvergence(s.convergence),saveBrothWalkers(s.brothWalkers),saveStuggle(s.stuggle),saveTurtleBoy(s.turtle)};
}
// The donor campaign: distinctive values across the records that
// matter, so a restore that silently drops a field fails loudly.
// Mirrors the S0 G1 donor.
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
// does (begin*Restore, then restore, in the same order, with the
// native post-restore steps). Copied from the S0 G1 overlay.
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
// A full suite session: enter, navigate, cycle tiers, fight,
// victory, retry, defeat, abandon, and back to select. Ends on the
// Maxed tier so every suite-owned record differs from the donor.
void runSuite(Session& s) {
 const unsigned presence=1;
 s.enterBossSuite();
 require(s.suite.active,"the suite activates over the restored campaign");
 auto down=idle(); down[0].z=1.f;
 for(int i=0;i<3;i++) { s.step(down,presence); s.step(idle(),presence); }
 require(s.suite.selection==3,"navigation runs over the restored campaign");
 auto right=idle(); right[0].x=1.f;
 s.step(right,presence); s.step(idle(),presence);
 require(s.suite.tier==SuiteTier::Seasoned,"the tier cycles to Seasoned");
 require(s.launchSuiteFight(BossId::KettleWarden,presence),"the suite fight starts");
 for(int t=0;t<30;t++) s.step(idle(),presence);
 for(int t=0;t<10 && s.regionalActive();t++) { s.regional->setBossHealth(0); s.step(idle(),presence); }
 require(s.suite.screen==SuiteScreen::Results && s.suite.resultVictory,"the suite victory latches");
 auto confirm=idle(); confirm[0].interact=true;
 s.step(confirm,presence); s.step(idle(),presence);
 require(s.suite.screen==SuiteScreen::Fight,"Confirm retries");
 for(int t=0;t<10;t++) s.step(idle(),presence);
 s.regional->arena().players[0].health=0;
 for(int t=0;t<10 && s.regionalActive();t++) s.step(idle(),presence);
 require(s.suite.screen==SuiteScreen::Results && !s.suite.resultVictory,"the suite defeat latches");
 auto dodge=idle(); dodge[0].dodge=true;
 s.step(dodge,presence); s.step(idle(),presence);
 require(s.suite.screen==SuiteScreen::Select,"Dodge returns to select");
 require(s.launchSuiteFight(BossId::CensusHen,presence),"the second suite fight starts");
 for(int t=0;t<10;t++) s.step(idle(),presence);
 require(s.abandonSuiteFight(),"the second fight is abandoned");
 for(int i=0;i<3 && s.suite.tier!=SuiteTier::Maxed;i++) { s.step(right,presence); s.step(idle(),presence); }
 require(s.suite.tier==SuiteTier::Maxed,"the run ends on the Maxed tier");
}
} // namespace
int main() {
 HEAP_SESSION(donor);
 buildDonor(donor);
 // Session A: restore, run the suite, reset, restore again.
 HEAP_SESSION(a);
 restoreDonor(a,donor);
 const auto before=allRecords(a);
 const std::uint32_t hashBefore=replayStateHash(a);
 runSuite(a);
 // During the run, exactly the five suite-owned records move:
 // progress (3), levels (9), loadouts (10), mastery (11), opening
 // (12). Everything else must be byte-identical.
 const auto during=allRecords(a);
 for(std::size_t i=0;i<before.size();++i) {
  const bool owned=i==3 || i==9 || i==10 || i==11 || i==12;
  if(owned) require(during[i]!=before[i],"a suite-owned record moves by design during the run");
  else require(during[i]==before[i],"a non-suite-owned record never moves during the run");
 }
 // Exit hygiene: the exitBossSuite JNI assigns a default Session,
 // exactly like newCampaign; heap-built, so no stack temporary.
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
 require(hashA==hashBefore,"the replay hash is unchanged by a suite session in the same process");
 // The restored campaign still plays: the clock advances and a
 // campaign fight starts after the suite round-trip.
 const std::string clockBefore=saveWorldClock(a.clock);
 for(int t=0;t<60;++t) a.step(idle(),1);
 require(saveWorldClock(a.clock)!=clockBefore,"stepping advances the clock after the suite round-trip");
 require(a.startRegionalFight(BossId::TruffleTyrant,1),"a campaign fight starts cleanly after the suite round-trip");
 std::cout<<"boss suite S1 isolation checks="<<checks<<" PASS\n";
 return 0;
}

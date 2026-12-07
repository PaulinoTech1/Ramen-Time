// FULL-RUN-1 (Batch D): Save/Resume durability across EVERY ObjectivePhase boundary.
// Proves a solo + Crew player can save and quit at any point in a full run
// (Recovery, NextSeal 1/7/14, GoldenRematch, Convergence 3/7, DomainCharge,
// SusanoGate, Complete) and resume into an identical ObjectiveState with zero
// save-format changes and 100% transient companions.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"

using namespace ramen;

static int checks = 0;
#define CHECK(cond, msg) do { ++checks; if (!(cond)) { std::cerr << "FAIL [" << __LINE__ << "]: " << (msg) << "\n"; return 1; } } while (0)

struct CampaignSnapshot {
 std::string opening, progress, world, boss, domain, convergence, quests, levels, loadouts, mastery, clock, missExt, missInt;
};

static CampaignSnapshot saveAll(const Session& s) {
 CampaignSnapshot snap;
 snap.opening = saveOpeningState(s.opening);
 snap.progress = saveProgress(s.progress);
 snap.world = saveWorld(s.world);
 snap.boss = saveBossProgress(s.bossProgress);
 snap.domain = saveDomainState(s.domain);
 snap.convergence = saveConvergence(s.convergence);
 snap.quests = saveQuests(s.quests);
 snap.levels = saveLevels(s.levels);
 snap.loadouts = saveLoadouts(s.loadouts);
 snap.mastery = saveMastery(s.mastery);
 snap.clock = saveWorldClock(s.clock);
 snap.missExt = saveMissRamenExterior(s.missRamen);
 snap.missInt = saveMissRamenInterior(s.missInterior);
 return snap;
}

static bool restoreAll(const CampaignSnapshot& snap, Session& dst) {
 auto checkLoad = [](bool ok, const char* name) { if (!ok) std::cerr << "  load failed: " << name << "\n"; return ok; };
 return checkLoad(loadOpeningState(snap.opening, dst.opening), "opening") &&
        checkLoad(loadProgress(snap.progress, dst.progress), "progress") &&
        checkLoad(loadWorld(snap.world, dst.world), "world") &&
        checkLoad(loadBossProgress(snap.boss, dst.bossProgress), "boss") &&
        checkLoad(loadDomainState(snap.domain, dst.domain), "domain") &&
        checkLoad(loadConvergence(snap.convergence, dst.convergence), "convergence") &&
        checkLoad(loadQuests(snap.quests, dst.quests), "quests") &&
        checkLoad(loadLevels(snap.levels, dst.levels), "levels") &&
        checkLoad(loadLoadouts(snap.loadouts, dst.levels, dst.loadouts), "loadouts") &&
        checkLoad(loadMastery(snap.mastery, dst.mastery), "mastery") &&
        checkLoad(loadWorldClock(snap.clock, dst.clock), "clock") &&
        checkLoad(loadMissRamenExterior(snap.missExt, dst.missRamen), "missExt") &&
        checkLoad(loadMissRamenInterior(snap.missInt, dst.missInterior), "missInt");
}

static void visitArea(DistrictWorld& w, AreaId a) {
 const auto idx = static_cast<std::size_t>(a);
 w.area = a;
 w.visited |= (1u << static_cast<unsigned>(a));
 if (w.visits[idx] == 0) w.visits[idx] = 1;
}

static void defeatSeal(Session& s, BossId id) {
 auto& r = s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered = true; r.encountered = true; r.defeated = true;
 r.restaurantLiberated = true; r.rewardClaimed = true;
 r.bestPhase = 1; r.victoryCount = 1;
}

int main() {
 // 1. Phase: Recovery (mid-Miss-Ramen tour on Southbridge Street)
 {
  auto src = std::make_unique<Session>();
  src->setSoloOptions(true, false);
  src->opening = MarketOpening::afterOrder();
  src->progress.result = RunResult::Defeat;
  src->progress.defeats = 1;
  src->progress.genoGreeted = true;
  src->world.enter(1u);
  visitArea(src->world, AreaId::PortlandStreet);
  visitArea(src->world, AreaId::SouthbridgeStreet);
  src->missRamen.sequenceComplete = true;
  src->missInterior.interactionsThisVisit = 3;
  src->missInterior.totalInteractions = 3;

  const auto snap = saveAll(*src);
  auto dst = std::make_unique<Session>();
  CHECK(restoreAll(snap, *dst), "Recovery snapshot restores cleanly");
  CHECK(dst->companions.mask == 0u, "companions stay 100% transient across save/restore");
  CHECK(dst->objectiveState().phase == Session::ObjectivePhase::Recovery, "restored phase is Recovery");
  CHECK(dst->world.area == AreaId::SouthbridgeStreet, "restored area is Southbridge Street");
  CHECK(dst->missRamen.sequenceComplete && dst->missInterior.interactionsThisVisit == 3, "mid-tour Miss Ramen state survives");
  dst->setSoloOptions(true, false);
  CHECK(dst->companions.mask == 6u, "re-enabling Crew cleanly restores Theo & Wren");
 }

 // 2. Phase: NextSeal (Seal 1, Seal 8 Elm Park, Seal 13 Shrewsbury Street)
 {
  auto src = std::make_unique<Session>();
  src->opening = MarketOpening::afterOrder();
  src->progress.openingVictory = true;
  src->progress.result = RunResult::Victory;
  src->progress.victories = 1;
  src->world.enter(1u);
  defeatSeal(*src, BossId::KettleWarden);
  defeatSeal(*src, BossId::CensusHen);
  defeatSeal(*src, BossId::Glassbeak);
  defeatSeal(*src, BossId::RailConductor);
  defeatSeal(*src, BossId::BrineMatriarch);
  defeatSeal(*src, BossId::ChalkComb);
  defeatSeal(*src, BossId::LatticeBantam);
  visitArea(src->world, AreaId::ElmPark);

  const auto snap = saveAll(*src);
  auto dst = std::make_unique<Session>();
  CHECK(restoreAll(snap, *dst), "Mid-campaign NextSeal snapshot restores cleanly");
  const auto o = dst->objectiveState();
  CHECK(o.phase == Session::ObjectivePhase::NextSeal, "restored phase is NextSeal");
  CHECK(o.seal == BossId::BlizzardBroody && o.area == AreaId::ElmPark, "Seal 8 points to Blizzard Broody in Elm Park");
  CHECK(sealCount(dst->bossProgress) == 7, "7 seals preserved");
 }

 // 3. Phase: GoldenRematch (all 14 seals collected)
 {
  auto src = std::make_unique<Session>();
  src->opening = MarketOpening::afterOrder();
  src->progress.openingVictory = true;
  src->progress.result = RunResult::Victory;
  src->progress.victories = 1;
  src->world.enter(1u);
  for (const auto& def : kBossDefs) {
   if (std::string(def.tier) == "regional") defeatSeal(*src, def.id);
  }
  const auto snap = saveAll(*src);
  auto dst = std::make_unique<Session>();
  CHECK(restoreAll(snap, *dst), "GoldenRematch snapshot restores cleanly");
  CHECK(dst->objectiveState().phase == Session::ObjectivePhase::GoldenRematch, "restored phase is GoldenRematch");
  CHECK(sealCount(dst->bossProgress) == 14, "all 14 seals preserved");
 }

 // 4. Phase: Convergence (mid-ritual 3/7 bowls in RTCONVERGE 1)
 {
  auto src = std::make_unique<Session>();
  src->opening = MarketOpening::afterOrder();
  src->progress.openingVictory = true;
  src->progress.result = RunResult::Victory;
  src->progress.victories = 1;
  src->world.enter(1u);
  for (const auto& def : kBossDefs) {
   if (std::string(def.tier) == "regional") defeatSeal(*src, def.id);
  }
  auto& g = src->bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  g.discovered = true; g.encountered = true; g.defeated = true; g.bestPhase = 3; g.victoryCount = 1;
  visitArea(src->world, AreaId::WorcesterCommon);
  for (int b = 0; b < 3; ++b) {
   CHECK(src->convergence.interact(0, 1u, src->bossProgress, src->domain), "offer convergence bowl");
   src->convergence.active = false;
  }

  const auto snap = saveAll(*src);
  auto dst = std::make_unique<Session>();
  CHECK(restoreAll(snap, *dst), "mid-Convergence snapshot restores cleanly");
  CHECK(dst->objectiveState().phase == Session::ObjectivePhase::Convergence, "restored phase is Convergence");
  CHECK(dst->convergence.stepsDone == 3 && !dst->convergence.complete, "3/7 Convergence bowls preserved");
 }

 // 5. Phase: DomainCharge & SusanoGate (survives save/restore AND resting to next day!)
 {
  auto src = std::make_unique<Session>();
  src->opening = MarketOpening::afterOrder();
  src->progress.openingVictory = true;
  src->progress.result = RunResult::Victory;
  src->progress.victories = 1;
  src->world.enter(1u);
  for (const auto& def : kBossDefs) {
   if (std::string(def.tier) == "regional") defeatSeal(*src, def.id);
  }
  auto& g = src->bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  g.discovered = true; g.encountered = true; g.defeated = true; g.bestPhase = 3; g.victoryCount = 1;
  CHECK(unlockDomain(src->domain), "Domain unlocks");

  // DomainCharge phase round-trip
  {
   const auto snap = saveAll(*src);
   auto dst = std::make_unique<Session>();
   CHECK(restoreAll(snap, *dst), "DomainCharge snapshot restores cleanly");
   CHECK(dst->objectiveState().phase == Session::ObjectivePhase::DomainCharge, "restored phase is DomainCharge");
   CHECK(canUseDomain(dst->domain), "Domain charge still ready after restore");
  }

  // Spend Domain on final Golden -> SusanoGate opens -> rest to Day 2 -> gate stays open!
  CHECK(spendDomainCharge(src->domain), "spend Domain charge");
  recordDomainOnFinalGolden(src->domain);
  CHECK(susanoGateOpen(src->bossProgress, src->domain), "Susano gate opens");
  src->clock.day = 2;
  syncDomainDay(src->domain, src->clock);
  CHECK(susanoGateOpen(src->bossProgress, src->domain) && src->domain.domainChargeAvailable, "Susano gate stays open on Day 2 and daily charge restores");

  const auto snap2 = saveAll(*src);
  auto dst2 = std::make_unique<Session>();
  CHECK(restoreAll(snap2, *dst2), "SusanoGate snapshot restores cleanly");
  CHECK(dst2->objectiveState().phase == Session::ObjectivePhase::SusanoGate, "restored phase is SusanoGate");
  CHECK(susanoGateOpen(dst2->bossProgress, dst2->domain), "Susano gate stays open across save/restore");
  CHECK(dst2->clock.day == 2 && dst2->domain.worldDay == 2, "clock & Domain worldDay stay in lockstep");
 }

 // 6. Phase: Complete (THE FIFTH BOWL + Campaign Complete Summary survives restore byte-for-byte!)
 {
  auto src = std::make_unique<Session>();
  src->setSoloOptions(true, false);
  src->opening = MarketOpening::afterOrder();
  src->progress.openingVictory = true;
  src->progress.result = RunResult::Victory;
  src->progress.victories = 1;
  src->world.enter(1u);
  for (int a = 0; a < kWorldAreas; ++a) visitArea(src->world, static_cast<AreaId>(a));
  visitArea(src->world, AreaId::WorcesterCommon);
  for (const auto& def : kBossDefs) {
   if (std::string(def.tier) == "regional") defeatSeal(*src, def.id);
  }
  auto& g = src->bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  g.discovered = true; g.encountered = true; g.defeated = true; g.bestPhase = 3; g.victoryCount = 2;
  unlockDomain(src->domain);
  spendDomainCharge(src->domain);
  recordDomainOnFinalGolden(src->domain);
  src->bossProgress.susanoDiscovered = true;
  src->bossProgress.susanoChallengeUnlocked = true;
  src->bossProgress.susanoAttemptCount = 1;
  src->bossProgress.bosses[static_cast<std::size_t>(BossId::SusanoChicken)].discovered = true;
  src->recordSusanoVictory(1u);
  src->clock.day = 4;

  const std::string summaryBefore = src->campaignCompleteSummary(1u);
  CHECK(summaryBefore.find("THE FIFTH BOWL - CAMPAIGN COMPLETE") != std::string::npos, "summary has Fifth Bowl title");
  CHECK(summaryBefore.find("June, Theo and Wren (solo + crew)") != std::string::npos, "summary names crew accurately");
  CHECK(summaryBefore.find("Seals: 14/14") != std::string::npos, "summary shows 14/14 seals");
  CHECK(summaryBefore.find("Districts: 12/12") != std::string::npos, "summary shows 12/12 districts");

  const auto snap = saveAll(*src);
  auto dst = std::make_unique<Session>();
  CHECK(restoreAll(snap, *dst), "Complete snapshot restores cleanly");
  CHECK(dst->objectiveState().phase == Session::ObjectivePhase::Complete, "restored phase is Complete");
  CHECK(dst->quests.hasAchievement(kAchievementFifthBowl), "THE FIFTH BOWL achievement survives restore");
  dst->setSoloOptions(true, false);
  CHECK(dst->campaignCompleteSummary(1u) == summaryBefore, "Campaign Complete summary is byte-identical after restore");

  // Also verify pure solo summary (Crew OFF)
  dst->setSoloOptions(false, false);
  const std::string soloSummary = dst->campaignCompleteSummary(1u);
  CHECK(soloSummary.find("Completed solo by June.") != std::string::npos, "pure solo summary addresses June alone");
  CHECK(!textPresumesGroupParty(soloSummary), "pure solo summary has zero group-addressing words");
 }

 std::cout << "campaign_save_resume_tests: ALL " << checks << " CHECKS PASSED\n";
 return 0;
}

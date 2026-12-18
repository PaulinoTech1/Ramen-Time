#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
 ++gChecks;
 if (!ok) {
  std::fprintf(stderr, "FAIL: %s\n", msg);
  std::exit(1);
 }
}
static bool has(const std::string& s, const char* needle) {
 return s.find(needle) != std::string::npos;
}

// Session standing at the liberated Kettle Warden venue, ready to spar.
static std::unique_ptr<Session> atKettleVenue() {
 auto s = std::make_unique<Session>();
 s->setCompleteGameMode(true);
 s->setProgressionV2(true);
 s->opening.stage = OpeningStage::Fight;
 s->progress.openingVictory = true;
 s->world.enter(1u);
 s->world.area = AreaId::Canal;
 s->world.confirmHeld.fill(false);
 s->world.gateCooldown = 0;
 auto& rec = s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
 rec.defeated = true;
 rec.discovered = true;
 rec.victoryCount = 1;
 s->world.walkers[0] = {kPressureHouseX, kPressureHouseZ};
 return s;
}

int main() {
 // 1. Sparring prompt states the reward before commitment, and the
 //    best time is labeled as this-session only (it is not saved).
 {
  auto s = atKettleVenue();
  s->openWorldBestTicks[static_cast<std::size_t>(BossId::KettleWarden)] = 3600;
  const std::string guide = s->explorationGuideText(1u);
  require(has(guide, "Hold Guard + Confirm to sparring-rematch Kettle Warden"),
          "sparring prompt present at liberated venue");
  require(has(guide, "+2 tickets"), "sparring prompt states the standard ticket reward");
  require(has(guide, "Best this session:"), "best time labeled this-session (not persisted)");
  s->bossModifier = BossModifier::ExtraSpicy;
  const std::string guide2 = s->explorationGuideText(1u);
  require(has(guide2, "+4 tickets"), "modifier prompt states the modifier ticket reward");
  require(has(guide2, "+25% XP"), "modifier prompt states the modifier XP reward");
 }

 // 2. Victory summary never claims the modifier bonus on a first defeat:
 //    the payout path only pays it on a rematch (wasDefeated) win.
 {
  BossProgress bp{};
  const std::string first = formatBossVictorySummary(BossId::RailConductor, true, bp, BossModifier::ExtraSpicy);
  require(!has(first, "BONUS"), "first-defeat summary claims no modifier bonus");
  const std::string rematch = formatBossVictorySummary(BossId::RailConductor, false, bp, BossModifier::ExtraSpicy);
  require(has(rematch, "BONUS"), "rematch summary names the modifier bonus");
  const std::string standard = formatBossVictorySummary(BossId::RailConductor, false, bp, BossModifier::Standard);
  require(!has(standard, "BONUS"), "standard rematch summary claims no bonus");
 }

 // 3. Double Setup actually doubles the team opening: the 50% window
 //    must survive stepLiveCoopActions, not be overwritten to the base.
 {
  auto s = atKettleVenue();
  s->setLiveCoopActions(true);
  s->bossModifier = BossModifier::DoubleSetup;
  require(s->startOpenWorldRematch(BossId::KettleWarden, 1u), "sparring rematch starts");
  auto& arena = s->regional->arena();
  // Simulate a setup window opened by a teammate dodge.
  // (coop state is driven through the public step; here we pin the
  // percent the session publishes while the window is live by
  // stepping with a dodge-telegraph event.)
  arena.players[0].connected = true;
  arena.players[0].health = 100;
  arena.players[0].events = 8u; // dodge event bit read by stepLiveCoopActions
  // Boss must be telegraphing for the opening to trigger; regional
  // arena boss is the Golden fixture, force the state.
  arena.boss.state = BossState::Telegraph;
  std::array<Input, 12> in{};
  in[0].connected = true;
  s->stepLiveCoopActions(arena, in, 1u);
  require(arena.teamSetupBonusPercent == 50, "Double Setup publishes a 50% team opening");
 }

 // 4. Extra Spicy is real: +25% damage dealt and taken in the
 //    sparring fight it was armed for.
 {
  auto s = atKettleVenue();
  s->bossModifier = BossModifier::ExtraSpicy;
  require(s->startOpenWorldRematch(BossId::KettleWarden, 1u), "spicy sparring rematch starts");
  auto& arena = s->regional->arena();
  require(arena.modifierDealtPercent == 125, "Extra Spicy latches +25% dealt");
  require(arena.modifierTakenPercent == 125, "Extra Spicy latches +25% taken");
  // Egg hit: 40 base damage lands as 50.
  const int hpBefore = s->regional->bossHealth();
  auto& egg = arena.eggs[0];
  egg.active = true;
  egg.owner = 0;
  egg.damage = 40;
  egg.stacked = false;
  egg.fullCharge = false;
  egg.x = 0.f;
  egg.z = -2.f;
  egg.vx = 0.f;
  egg.vz = 0.f;
  egg.age = 0.1f;
  std::array<Input, 12> in{};
  in[0].connected = true;
  s->regional->step(in);
  require(s->regional->bossHealth() == hpBefore - 50, "Extra Spicy egg deals 50 from 40 base");
 }
 {
  auto s = atKettleVenue();
  require(s->startOpenWorldRematch(BossId::KettleWarden, 1u), "standard sparring rematch starts");
  auto& arena = s->regional->arena();
  require(arena.modifierDealtPercent == 100 && arena.modifierTakenPercent == 100,
          "standard sparring is damage-neutral");
 }

 // 5. The modifier does not leak into a first-defeat fight: arming it
 //    at a sparring venue, then challenging an undefeated boss, pays
 //    and applies nothing.
 {
  auto s = atKettleVenue();
  s->bossModifier = BossModifier::ExtraSpicy;
  require(s->startRegionalFight(BossId::CensusHen, 1u), "first-defeat fight starts");
  auto& arena = s->regional->arena();
  require(arena.modifierDealtPercent == 100 && arena.modifierTakenPercent == 100,
          "modifier does not leak into a first-defeat fight");
 }

 // 6. Susano sparring door: reachable after defeat at the circle, and
 //    a modifier win there pays the stated bonus (it paid nothing).
 {
  auto s = std::make_unique<Session>();
  s->setCompleteGameMode(true);
  s->setProgressionV2(true);
  s->opening.stage = OpeningStage::Fight;
  s->progress.openingVictory = true;
  s->world.enter(1u);
  s->world.area = AreaId::WorcesterCommon;
  s->world.confirmHeld.fill(false);
  s->world.gateCooldown = 0;
  // Post-completion state: gate open, Susano defeated once.
  for (int i = 0; i < kBossCount; ++i) {
   auto& r = s->bossProgress.bosses[static_cast<std::size_t>(i)];
   r.discovered = true;
   r.defeated = true;
   r.victoryCount = 1;
  }
  s->bossProgress.susanoDefeated = true;
  s->domain.domainUnlocked = true;
  s->domain.domainActivatedOnFinalGolden = true;
  s->domain.domainLastSpentDay = 1;
  s->convergence.complete = true;
  // Stand on the convergence circle.
  s->world.walkers[0] = {kConvergenceX, kConvergenceZ};
  require(s->rematchableBossAt(0) == BossId::SusanoChicken,
          "Susano is sparring-rematchable at the circle after defeat");
  const std::string guide = s->explorationGuideText(1u);
  require(has(guide, "sparring-rematch"), "Susano sparring prompt is shown at the circle");
  // Modifier win at the circle pays the stated bonus, announced.
  s->bossModifier = BossModifier::SpeedBroth;
  const int ticketsBefore = s->meal.diners[0].tickets;
  require(s->startOpenWorldRematch(BossId::SusanoChicken, 1u), "Susano sparring rematch starts");
  s->regional->setBossHealth(0);
  std::array<Input, 12> in{};
  in[0].connected = true;
  for (int i = 0; i < 10 && s->regional.has_value(); ++i) s->step(in, 1u);
  require(!s->regional.has_value(), "Susano sparring victory resolves");
  require(s->meal.diners[0].tickets == ticketsBefore + 4,
          "Susano modifier sparring win pays +4 tickets");
  require(has(s->ambientText, "Sparring win: +4 tickets each"),
          "Susano sparring payout is announced");
 }

 // 7. Today's sparring bounty is stated at the bounty boss's rematch spot.
 {
  auto s = atKettleVenue();
  s->clock.day = 4;
  const auto spec = computeDailySpecial(s->clock.day, s->bossProgress);
  require(spec.bountyBoss == BossId::KettleWarden, "the only defeated boss is today's bounty");
  const int xp = s->effectiveXpGrant(bossVictoryXp(BossId::KettleWarden, s->kaedama.tier, false), false);
  const std::string want = "Today's 508 Sparring Bounty: this win also pays +" + std::to_string(xp) + " XP and up to +3 Noodle Tickets each.";
  const std::string guide = s->explorationGuideText(1u);
  require(has(guide, want.c_str()), "the rematch spot states the bounty");
  require(guide.find("sparring-rematch Kettle Warden") < guide.find(want), "the bounty line follows the rematch prompt");
  s->kaedama.lastBountyClaimedDay = s->clock.day;
  require(!has(s->explorationGuideText(1u), "Today's 508 Sparring Bounty"), "a claimed bounty is not offered again today");
 }
 {
  auto s = atKettleVenue();
  auto& g = s->bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)];
  g.defeated = true; g.discovered = true; g.victoryCount = 1;
  int day = 1;
  while (computeDailySpecial(day, s->bossProgress).bountyBoss != BossId::Glassbeak && day < 400) ++day;
  require(day < 400, "some day picks the other boss");
  s->clock.day = day;
  require(!has(s->explorationGuideText(1u), "Today's 508 Sparring Bounty"), "another boss's bounty is not claimed here");
  require(s->rematchBountyLine(BossId::Glassbeak).find("Today's 508 Sparring Bounty") == 0, "the helper names that day's boss only");
 }

 std::cout << "endgame_doors_tests: " << gChecks << " checks PASS\n";
 return 0;
}

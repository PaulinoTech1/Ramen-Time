// Festival and daily content depth (autonomous run 2026-12-09).
// Pins: the daily chalkboard promises only what the game pays, the
// broth special actually pays once per day, the sparring bounty only
// targets Guard+Confirm sparring bosses and announces its claim,
// WooBox/cooking milestones name their XP, and no player-facing
// daily/festival text carries an em dash or a dead "today" promise.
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
static bool noEmDash(const std::string& s) {
 return s.find("\xE2\x80\x94") == std::string::npos;
}

int main() {
 // 1. Bounty pool: district sparring bosses only. Golden (ordered at
 // Kuru Kuru) and Susano (convergence) are not Guard+Confirm district
 // sparring, so a chalkboard naming them would misdirect the player.
 {
  BossProgress bp{};
  bp.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated = true;
  bp.bosses[static_cast<std::size_t>(BossId::SusanoChicken)].defeated = true;
  for (int day = 1; day <= 30; ++day) {
   require(computeDailySpecial(day, bp).bountyBoss == BossId::Count,
           "bounty never targets Golden or Susano");
  }
  bp.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  for (int day = 1; day <= 30; ++day) {
   require(computeDailySpecial(day, bp).bountyBoss == BossId::KettleWarden,
           "bounty targets the defeated district boss");
  }
 }

 // 2. Chalkboard text: accurate promise, no em dash, states reset.
 {
  BossProgress bp{};
  bp.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  KaedamaState k{};
  const std::string board = formatDailyChalkboard(3, bp, k);
  require(noEmDash(board), "chalkboard has no em dash");
  require(has(board, "Guard+Confirm"), "chalkboard names the sparring route");
  require(has(board, "+13 XP"), "chalkboard states the exact broth bonus paid");
  require(!has(board, "mastery"), "chalkboard does not promise unpaid mastery");
  KaedamaState served{};
  served.lastDailyBrothDay = 3;
  served.lastBountyClaimedDay = 3;
  const std::string done = formatDailyChalkboard(3, bp, served);
  require(has(done, "[SERVED]") && has(done, "[CLEARED]"),
          "chalkboard marks served broth and cleared bounty");
  const std::string tomorrow = formatDailyChalkboard(4, bp, served);
  require(!has(tomorrow, "[SERVED]") && !has(tomorrow, "[CLEARED]"),
          "daily marks reset on the next day");
 }

 // 3. Broth special pays: cooking today's broth grants the bonus once
 // per day, announced; a repeat the same day pays nothing extra; a
 // missed stretch of days never punishes.
 {
  auto s = std::make_unique<Session>();
  s->setCompleteGameMode(true);
  s->clock.day = 3;
  const auto spec = computeDailySpecial(3, s->bossProgress);
  const int brothIdx = ingredientIndex(spec.brothId);
  require(brothIdx >= 0, "daily broth is a real ingredient");
  const int xp0 = s->levels[0].xp;
  s->cooking.completedBroth = brothIdx;
  s->cooking.evaluation.overall = 80;
  s->grantCookingRewards(1u);
  require(s->kaedama.lastDailyBrothDay == 3, "daily broth serve recorded");
  require(s->levels[0].xp > xp0, "daily broth cooking grants XP");
  require(has(s->ambientText, "Daily Broth Special"),
          "daily broth bonus announced, not silent");
  require(has(s->ambientText, "+13 XP"), "daily broth announcement names the bonus");
  const int xp1 = s->levels[0].xp;
  s->cooking.completedBroth = brothIdx;
  s->grantCookingRewards(1u);
  require(s->levels[0].xp == xp1, "same-day repeat broth pays no second bonus");
  // Skip five days entirely: no punishment, bonus available again.
  s->clock.day = 8;
  const auto spec8 = computeDailySpecial(8, s->bossProgress);
  s->cooking.completedBroth = ingredientIndex(spec8.brothId);
  s->grantCookingRewards(1u);
  require(s->kaedama.lastDailyBrothDay == 8, "bonus returns after missed days");
  require(s->levels[0].xp > xp1, "missed days never punish: bonus pays again");
  // A non-special broth pays no daily bonus.
  auto s2 = std::make_unique<Session>();
  s2->setCompleteGameMode(true);
  s2->clock.day = 3;
  int other = -1;
  for (int b = 0; b < kCookingBrothCount; ++b) {
   if (std::string(kCookingBrothIds[static_cast<std::size_t>(b)]) != spec.brothId) {
    other = ingredientIndex(kCookingBrothIds[static_cast<std::size_t>(b)]);
    break;
   }
  }
  s2->cooking.completedBroth = other;
  s2->grantCookingRewards(1u);
  require(s2->kaedama.lastDailyBrothDay == 0, "non-special broth does not consume the daily");
 }

 // 4. Bounty claim announces XP and tickets; once per day.
 {
  auto s = std::make_unique<Session>();
  s->clock.day = 3;
  s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  const int tickets0 = s->meal.diners[0].tickets;
  require(s->claimDaily508BountyIfMatched(BossId::KettleWarden, 1u),
          "matching bounty claim pays");
  require(s->meal.diners[0].tickets == tickets0 + 3, "bounty pays 3 tickets");
  require(has(s->pendingBountyNote, "508 Sparring Bounty"),
          "bounty claim line recorded for the victory banner");
  require(has(s->pendingBountyNote, "+3 Noodle Tickets"),
          "bounty line names the tickets");
  require(has(s->pendingBountyNote, "XP"), "bounty line names the XP");
  require(!s->claimDaily508BountyIfMatched(BossId::KettleWarden, 1u),
          "bounty pays once per day");
  s->clock.day = 4;
  require(s->claimDaily508BountyIfMatched(BossId::KettleWarden, 1u),
          "bounty pays again the next day");
 }

 // 5. WooBox inspect: no em dash, next milestone named, title at 10.
 {
  WooBoxState st{};
  bool newly = false;
  const std::string first = st.inspect(0, newly);
  require(newly && noEmDash(first), "woobox inspect has no em dash");
  require(has(first, "1/10"), "woobox inspect counts progress");
  require(has(first, "3/10"), "woobox inspect names the next milestone");
  for (int i = 1; i < kWooBoxCount; ++i) st.inspect(i, newly);
  require(st.allFound(), "all wooboxes found");
  WooBoxState st2{};
  std::string last;
  for (int i = 0; i < kWooBoxCount; ++i) last = st2.inspect(i, newly);
  require(has(last, "508 Street Curator"), "tenth woobox unlocks the curator title");
  require(!has(last, "Next milestone"), "no next milestone promised after the last");
 }

 // 6. Cooking milestone text names the first-broth XP it accompanies.
 {
  std::array<PlayerLoadout, 12> loadouts{};
  Restaurant meal{};
  const std::string msg = applyCookingBrothMilestone(1, 1u, loadouts, meal);
  require(!has(msg, "XP"), "cooking milestone does not re-claim the first-broth XP");
  require(has(msg, "+2"), "cooking milestone names the tickets");
 }

 // 7. Festival tasting exhausted text makes no daily promise, and
 // festival text carries no em dash in any stage.
 {
  FestivalModal f{};
  f.begin(FestivalStage::Tasting);
  f.lastTasted.clear();
  const std::string t = f.text();
  require(!has(t, "today"), "exhausted tasting does not promise a daily reset");
  require(has(t, "tasted them all"), "exhausted tasting says the pool is done");
  for (auto stage : {FestivalStage::Hub, FestivalStage::Chicken,
                     FestivalStage::Competition, FestivalStage::CompetitionResult}) {
   FestivalModal g{};
   g.begin(stage);
   require(noEmDash(g.text()), "festival stage text has no em dash");
  }
 }

 // 8. Counter regular lines carry no em dash (audit only; wiring the
 // serve path remains Boss's design call from PR #70).
 for (const auto& reg : kCounterRegulars) {
  require(noEmDash(reg.orderLine) && noEmDash(reg.praiseLine) && noEmDash(reg.missLine),
          "counter regular lines have no em dash");
 }

 std::cout << "festival_daily_tests: " << gChecks << " checks PASS\n";
 return 0;
}

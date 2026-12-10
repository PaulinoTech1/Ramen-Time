// Daily content depth pass 2: bounty target stability under mid-day defeats,
// regular serve paid-once honesty, NG+ chalkboard wording, WooBox prompt
// state, rotation fairness pins. Fail-before proven on main b5561e05.
#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
 ++gChecks;
 if (!ok) {
  std::fprintf(stderr, "FAIL: %s\n", msg);
  std::exit(1);
 }
}

static BossProgress defeatedUpTo(int n) {
 BossProgress bp{};
 for (int i = 0; i < n && i < kBossCount; ++i) {
  bp.bosses[static_cast<std::size_t>(i)].discovered = true;
  bp.bosses[static_cast<std::size_t>(i)].encountered = true;
  bp.bosses[static_cast<std::size_t>(i)].defeated = true;
  bp.bosses[static_cast<std::size_t>(i)].bestPhase = 1;
  bp.bosses[static_cast<std::size_t>(i)].victoryCount = 1;
 }
 return bp;
}

int main() {
 // 1. Bounty target stability: defeating one more boss mid-day may move
 //    today's bounty only onto that newly defeated boss, never sideways
 //    onto a third boss the chalkboard never named.
 {
  int changes = 0, sideways = 0, trials = 0;
  for (int day = 1; day <= 365; ++day) {
   for (int n = 1; n < kRegionalChickenCount; ++n) {
    const BossId before = computeDailySpecial(day, defeatedUpTo(n)).bountyBoss;
    const BossId after = computeDailySpecial(day, defeatedUpTo(n + 1)).bountyBoss;
    ++trials;
    if (after != before) {
     ++changes;
     if (after != static_cast<BossId>(n)) ++sideways; // BossId n is the newly defeated one
    }
   }
  }
  std::printf("bounty reroll: %d/%d changed, %d sideways\n", changes, trials, sideways);
  require(sideways == 0, "mid-day defeat never moves bounty sideways to an unnamed boss");
  require(changes * 4 < trials, "mid-day defeat usually leaves today's bounty standing");
 }

 // 2. Bounty rotation fairness over a full pool: every regional boss is
 //    named on a fair share of days.
 {
  std::array<int, kBossCount> days{};
  const BossProgress full = defeatedUpTo(kRegionalChickenCount);
  for (int day = 1; day <= 3650; ++day) {
   const BossId b = computeDailySpecial(day, full).bountyBoss;
   require(b != BossId::Count, "bounty always named with a full pool");
   days[static_cast<std::size_t>(b)]++;
  }
  for (int i = 0; i < kRegionalChickenCount; ++i)
   require(days[static_cast<std::size_t>(i)] >= 150, "every regional boss gets a fair share of bounty days");
 }

 // 3. Broth rotation: all six broths appear, never the same two days running.
 {
  std::array<int, kCookingBrothCount> days{};
  int prev = -1;
  const BossProgress none{};
  for (int day = 1; day <= 365; ++day) {
   const int b = computeDailySpecial(day, none).brothIndex;
   require(b != prev, "broth special never repeats two days running");
   prev = b;
   days[static_cast<std::size_t>(b)]++;
  }
  for (int i = 0; i < kCookingBrothCount; ++i)
   require(days[static_cast<std::size_t>(i)] >= 40, "every broth gets a fair share of special days");
 }

 // 4. Counter regular: paid once per day, second serve honest, missed
 //    days never punish, presence 0 never burns the day.
 {
  auto s = std::make_unique<Session>();
  s->setProgressionV2(true);
  s->clock.day = 2; // Louisa: Tonkotsu + Miso
  const int tonkotsu = ingredientIndex("tonkotsu_broth");
  const int miso = ingredientIndex("miso_tare");
  const auto first = s->serveDailyCounterRegular(1u, tonkotsu, miso, 85);
  require(first.satisfied && first.xpAwarded > 0 && first.ticketsAwarded > 0, "first serve pays");
  const int ticketsAfterFirst = s->meal.diners[0].tickets;
  const auto second = s->serveDailyCounterRegular(1u, tonkotsu, miso, 85);
  require(second.xpAwarded == 0 && second.ticketsAwarded == 0, "second serve same day claims no reward");
  require(second.line.find("already") != std::string::npos, "second serve says the regular was already served");
  require(s->meal.diners[0].tickets == ticketsAfterFirst && s->customer.regularsServed == 1,
          "second serve pays nothing and counts nothing");
  // Miss a week: day 10 is Louisa again ((10-1) % 8 == 1); serve pays.
  s->clock.day = 10;
  const auto afterGap = s->serveDailyCounterRegular(1u, tonkotsu, miso, 85);
  require(afterGap.satisfied && afterGap.xpAwarded > 0, "missed days never punish the next serve");
  require(s->customer.regularsServed == 2, "serve after a gap counts once");
  // Presence 0 must not burn a fresh day.
  s->clock.day = 18; // Louisa again
  const auto nobody = s->serveDailyCounterRegular(0u, tonkotsu, miso, 85);
  require(nobody.xpAwarded == 0 && nobody.ticketsAwarded == 0, "presence 0 serve claims no reward");
  require(s->customer.lastRegularDay != 18, "presence 0 serve does not burn the day");
  const auto real = s->serveDailyCounterRegular(1u, tonkotsu, miso, 85);
  require(real.satisfied && real.xpAwarded > 0, "real serve still pays after a presence 0 call");
 }

 // 5. Bounty claim: paid once per day, presence 0 never burns it, a new
 //    day reopens it.
 {
  auto s = std::make_unique<Session>();
  s->setProgressionV2(true);
  s->bossProgress = defeatedUpTo(kRegionalChickenCount);
  s->clock.day = 5;
  const BossId target = computeDailySpecial(5, s->bossProgress).bountyBoss;
  require(target != BossId::Count, "bounty target exists");
  require(!s->claimDaily508BountyIfMatched(target, 0u), "presence 0 claim pays nothing");
  require(s->kaedama.lastBountyClaimedDay != 5, "presence 0 claim does not burn the day");
  const int ticketsBefore = s->meal.diners[0].tickets;
  require(s->claimDaily508BountyIfMatched(target, 1u), "first claim pays");
  require(s->meal.diners[0].tickets == ticketsBefore + 3, "claim pays 3 tickets");
  require(!s->claimDaily508BountyIfMatched(target, 1u), "second claim same day pays nothing");
  require(s->meal.diners[0].tickets == ticketsBefore + 3, "second claim grants no tickets");
  s->clock.day = 6;
  const BossId next = computeDailySpecial(6, s->bossProgress).bountyBoss;
  require(s->claimDaily508BountyIfMatched(next, 1u), "new day reopens the bounty");
 }

 // 6. NG+ chalkboard: an empty pool in a Kaedama cycle is not a first
 //    defeat; the board says so.
 {
  const BossProgress none{};
  KaedamaState fresh{};
  require(formatDailyChalkboard(1, none, fresh).find("first regional chicken") != std::string::npos,
          "fresh save board names the first defeat");
  KaedamaState cycle{};
  cycle.tier = 1;
  cycle.completedCycles = 1;
  const std::string board = formatDailyChalkboard(40, none, cycle);
  require(board.find("this cycle") != std::string::npos, "NG+ board names the cycle reset");
  require(board.find("first regional chicken") == std::string::npos, "NG+ board never claims a first defeat");
 }

 // 7. WooBox inspect paid once: repeat inspect is not newly found and
 //    the count stands.
 {
  WooBoxState wb{};
  bool newly = false;
  const std::string first = wb.inspect(0, newly);
  require(newly && wb.foundCount() == 1, "first inspect finds the box");
  require(first.find("(1/10)") != std::string::npos, "inspect states the count");
  const std::string again = wb.inspect(0, newly);
  require(!newly && wb.foundCount() == 1, "repeat inspect finds nothing new");
  require(again.find("(1/10)") != std::string::npos, "repeat inspect still states the count");
 }

 std::printf("daily_depth2: %d checks PASS\n", gChecks);
 return 0;
}

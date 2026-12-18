// Daily depth pass 3: chalkboard promises only cookable broths, grant
// notes state actual XP/tickets under Bonus XP buff and ticket cap,
// presence 0 never burns the broth day, day 0 board never reads
// served/cleared, bounty board states exact XP. Fail-before on main
// 4d322a9a.
#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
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

int main() {
 // 1. Day 0 board: header normalizes to Day 1, fresh state must not
 //    read [SERVED]/[CLEARED] (last*Day 0 == worldDay 0 false claim).
 {
  BossProgress bp{};
  bp.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  KaedamaState k{};
  const std::string board = formatDailyChalkboard(0, bp, k);
  require(has(board, "(Day 1"), "day 0 board header reads Day 1");
  require(!has(board, "[SERVED]"), "day 0 board never reads served on fresh state");
  require(!has(board, "[CLEARED]"), "day 0 board never reads cleared on fresh state");
 }

 // 2. Bounty board states the exact XP the claim pays (bossVictoryXp
 //    at the current Kaedama tier), not a vague multiplier.
 {
  BossProgress bp{};
  bp.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  KaedamaState k{};
  k.tier = 2;
  const std::string board = formatDailyChalkboard(3, bp, k);
  const std::string exact = "bounty +" + std::to_string(bossVictoryXp(BossId::KettleWarden, 2, false)) + " XP";
  require(has(board, exact.c_str()), "bounty board states exact claim XP at tier");
  require(has(board, "Guard+Confirm"), "bounty board names the sparring route");
 }

 // 3. Locked broth honesty: cooking offers only owned broths (plus the
 //    house Chintan lesson), so a special nobody owns must not read
 //    "cook it today". Owning it restores the promise.
 {
  auto s = std::make_unique<Session>();
  s->setCompleteGameMode(true);
  int day = -1;
  DailySpecialInfo spec{};
  for (int d = 1; d <= 30; ++d) {
   spec = computeDailySpecial(d, s->bossProgress);
   if (std::string(spec.brothId) != "chintan_broth") { day = d; break; }
  }
  require(day > 0, "found a non-Chintan special day");
  s->clock.day = day;
  const std::string locked = s->dailyChalkboardText();
  require(has(locked, spec.brothName), "board names the locked special");
  require(has(locked, "not in your kitchen yet"), "locked special says so");
  require(!has(locked, "cook it today"), "locked special makes no cook-today promise");
  grantIngredient(s->loadouts[0], spec.brothId);
  const std::string owned = s->dailyChalkboardText();
  require(has(owned, "cook it today"), "owned special promises cook today");
  require(!has(owned, "not in your kitchen yet"), "owned special drops the locked note");
  // Chintan is always cookable through the house lesson.
  auto s2 = std::make_unique<Session>();
  s2->setCompleteGameMode(true);
  for (int d = 1; d <= 30; ++d) {
   if (std::string(computeDailySpecial(d, s2->bossProgress).brothId) == "chintan_broth") {
    s2->clock.day = d;
    break;
   }
  }
  require(has(s2->dailyChalkboardText(), "cook it today"),
          "house Chintan special is cookable without ownership");
 }

 // 4. Broth grant: presence 0 never burns the day; Bonus XP buff note
 //    states the effective grant, not the nominal 13.
 {
  auto s = std::make_unique<Session>();
  s->setCompleteGameMode(true);
  s->clock.day = 3;
  const int brothIdx = ingredientIndex(computeDailySpecial(3, s->bossProgress).brothId);
  s->cooking.completedBroth = brothIdx;
  s->cooking.evaluation.overall = 80;
  s->grantCookingRewards(0u);
  require(s->kaedama.lastDailyBrothDay == 0, "presence 0 broth does not burn the day");
  s->activeShopBuff = ShopBuffKind::BonusXp;
  s->activeShopBuffTicks = 600;
  s->cooking.completedBroth = brothIdx;
  s->grantCookingRewards(1u);
  require(s->kaedama.lastDailyBrothDay == 3, "real serve after presence 0 pays");
  const std::string note = "Daily Broth Special served: +" +
      std::to_string(s->effectiveXpGrant(kDailyBrothBonusXp, false)) + " XP each.";
  require(has(s->ambientText, note.c_str()), "broth note states effective XP under buff");
 }

 // 5. Bounty note at the ticket cap states the actual grant.
 {
  auto s = std::make_unique<Session>();
  s->clock.day = 3;
  s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  s->meal.diners[0].tickets = kMaxTickets;
  require(s->claimDaily508BountyIfMatched(BossId::KettleWarden, 1u), "capped bounty claim pays XP");
  require(has(s->pendingBountyNote, "ticket pouch full"), "bounty note states actual tickets at cap");
  require(!has(s->pendingBountyNote, "+3 Noodle Tickets"), "bounty note never claims capped tickets");
 }

 // 6. Regular serve result states actual XP/tickets under buff and cap,
 //    and the line names the grant.
 {
  auto s = std::make_unique<Session>();
  s->setProgressionV2(true);
  s->clock.day = 1; // Mabel: Chintan + Shio, 90 XP / 2 tickets at 75+
  s->activeShopBuff = ShopBuffKind::BonusXp;
  s->activeShopBuffTicks = 600;
  s->meal.diners[0].tickets = kMaxTickets;
  const auto res = s->serveDailyCounterRegular(1u, ingredientIndex("chintan_broth"),
                                               ingredientIndex("shio_tare"), 85);
  require(res.satisfied, "regular serve satisfied");
  require(res.xpAwarded == s->effectiveXpGrant(90, false), "regular result XP is effective under buff");
  require(res.ticketsAwarded == 0, "regular result tickets actual at cap");
  require(has(res.line, "XP"), "regular line names the grant");
 }

 // 7. Rotation pins: 8 regulars distinct across 8 days, day 9 repeats
 //    day 1; midnight rollover resets board marks.
 {
  std::string seen;
  for (int d = 1; d <= 8; ++d) {
   const std::string name = dailyCounterRegular(d).name;
   require(seen.find(name + ";") == std::string::npos, "regular rotation distinct over 8 days");
   seen += name + ";";
  }
  require(std::string(dailyCounterRegular(9).name) == dailyCounterRegular(1).name,
          "regular rotation repeats on day 9");
  WorldClock clock{};
  clock.day = 5;
  clock.minuteOfDay = 1439;
  clock.tickInMinute = 59;
  clock.step();
  require(clock.day == 6 && clock.minuteOfDay == 0, "midnight rollover advances the day");
 }

 // 9. The chalkboard names today's counter regular while one waits
 //    (Mabel's own order done, nobody satisfied today), so the regular
 //    is findable without talking to Mabel again; it leaves once served.
 {
  auto s = std::make_unique<Session>();
  s->setCompleteGameMode(true);
  s->clock.day = 4;
  require(!has(s->dailyChalkboardText(), "Today's counter regular"), "no regular before Mabel's order is done");
  s->customer.orderState = 3;
  const std::string waiting = s->dailyChalkboardText();
  require(has(waiting, "Today's counter regular: ") && has(waiting, dailyCounterRegular(4).name), "board names today's regular while they wait");
  require(has(waiting, "508-555-RAMN CHALKBOARD"), "the rest of the board is unchanged");
  s->customer.lastRegularDay = 4;
  require(!has(s->dailyChalkboardText(), "Today's counter regular"), "served regular leaves the board for the day");
  s->clock.day = 5;
  require(has(s->dailyChalkboardText(), dailyCounterRegular(5).name), "next day's regular appears the next day");
 }

 std::printf("daily_depth3: %d checks PASS\n", gChecks);
 return 0;
}

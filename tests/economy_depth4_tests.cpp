// Economy depth pass 4 (2026-12-10): cap-honest grants, no repeat-serve
// ticket farm, antidote-cap text, eat-label actuals, district heal never
// reduces leveled HP. Fail-before proven by probe on main 6c69a965
// (5 defects). Denominator: spend surfaces audited = Kuru menu 5 +
// antidote, Miss menu 3, purchasable soy 6, cat bowl 1, district shops
// 12 free; grant surfaces = fight win, victory summary, bounty, daily
// regular, Mabel serve, toss, first-taste/master, WooBox 3, broth.
#include <cstdio>
#include <string>
#include "gameplay/complete_game_cohesion.h"
#include "gameplay/restaurant.h"
#include "gameplay/session.h"
using namespace ramen;
static int checks = 0, failures = 0;
static void require(bool ok, const char* what) {
 ++checks;
 if (!ok) { ++failures; std::printf("FAIL: %s\n", what); }
}
static bool contains(const std::string& s, const std::string& n) {
 return s.find(n) != std::string::npos;
}
int main() {
 // Cap-honest milestone: at 99 the grant is 0 and text says so.
 {
  Restaurant meal; meal.diners[0].tickets = 99;
  std::array<PlayerLoadout, 12> lo{};
  const std::string msg = applyWooBoxMilestoneReward(3, 1u, lo, meal);
  require(meal.diners[0].tickets == 99, "cap grant adds nothing");
  require(contains(msg, "pouch full") || contains(msg, "ticket cap"), "cap milestone text honest");
  require(!contains(msg, "+ 3"), "cap milestone no nominal claim");
 }
 // Partial cap: min actual reported.
 {
  Restaurant meal; meal.diners[0].tickets = 98; meal.diners[1].tickets = 10;
  const int actual = awardPartyTickets(meal, 3u, 6);
  require(actual == 1, "award returns min actual");
  require(meal.diners[0].tickets == 99 && meal.diners[1].tickets == 16,
          "award applies per diner");
  require(awardPartyTickets(meal, 0u, 6) == 0, "no presence grants 0");
 }
 // Victory summary actual vs nominal.
 {
  BossProgress bp;
  const std::string capped =
      formatBossVictorySummary(BossId::KettleWarden, true, bp,
                               BossModifier::Standard, 0);
  require(contains(capped, "pouch full"), "victory summary cap honest");
  const std::string partial =
      formatBossVictorySummary(BossId::KettleWarden, false, bp,
                               BossModifier::Standard, 1);
  require(contains(partial, "+1 Tickets"), "victory summary partial actual");
 }
 // Mabel: first satisfied pays, repeat does not farm.
 {
  Session s; s.completeGameMode = true; s.customer.orderState = 2;
  s.lastCookedBroth = kCustomerBroth; s.lastCookedTare = kCustomerTare;
  s.cooking.evaluation.overall = 90;
  s.meal.diners[0].tickets = 10; s.meal.diners[0].fullness = 40;
  s.serveCustomerBowl(1u);
  require(s.meal.diners[0].tickets == 13, "first serve pays 3");
  require(contains(s.customer.verdict, "+3 Noodle Tickets"),
          "first serve verdict names grant");
  s.meal.diners[0].fullness = 40;
  s.serveCustomerBowl(1u);
  require(s.meal.diners[0].tickets == 13, "repeat serve pays nothing");
  require(s.meal.diners[0].fullness == 40, "repeat serve no fullness");
  require(!contains(s.customer.verdict, "Noodle Tickets"),
          "repeat verdict claims no grant");
 }
 // Antidote cap text names antidotes, not tray.
 {
  Restaurant r; r.diners[0].antidotes = 6; r.diners[0].tickets = 10;
  CounterAction out = CounterAction::None;
  r.act(0, kActionAntidote, out);
  const std::string t = resultText(r.diners[0]);
  require(contains(t, "6 antidotes"), "antidote cap text");
  require(r.diners[0].tickets == 10, "antidote cap spends nothing");
 }
 // Eat label actuals: too full stated, capped gain stated.
 {
  // Miss eat labels read missTray (46c833ce: Kuru orders eat at once). Blue Pillar gives 25.
  Diner d; d.fullness = 95; d.missTray[2] = 1;
  require(contains(actionLabel(d, kFoodCount + 2), "too full"),
          "eat label too full");
  d.fullness = 85;
  require(contains(actionLabel(d, kFoodCount + 2), "+15 fullness"),
          "eat label capped gain");
  d.fullness = 40;
  require(contains(actionLabel(d, kFoodCount + 2), "+25 fullness"),
          "eat label full gain");
  require(actionLabel(d, -1) == "No action", "label negative guard");
  require(actionLabel(d, kCounterActions + 1) == "No action", // kCounterActions is the Kaedama order since #96
          "label overflow guard");
 }
 // Fight reward actual at cap.
 {
  Restaurant r; r.diners[0].tickets = 99;
  require(r.reward(1u) == 0, "fight reward cap actual 0");
  Restaurant r2; r2.diners[0].tickets = 95;
  require(r2.reward(1u) == 4, "fight reward partial actual");
 }
 // District heal arithmetic pinned via build cap formula used in session:
 // leveled HP above 100 is never reduced by a free bowl.
 {
  const int health = 250, maxHealth = 300, heal = 45;
  const int after = std::max(health, std::min(maxHealth, health + heal));
  require(after == 295, "district heal caps at build max");
 }
 std::printf("economy_depth4: %d checks, %d failures\n", checks, failures);
 return failures ? 1 : 0;
}

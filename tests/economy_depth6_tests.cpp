// Economy depth pass 6 (2026-12-10): corrupt economy state fails
// closed or repairs to valid, grants state actuals, nobody-present
// milestones never claim the ticket cap. Fail-before probe on main
// 143c4847: negative tickets granted +6 yet stayed negative, huge
// grant overflowed (UBSan), trayCount overflowed (UBSan), negative
// tray/antidotes spent, eat from negative fullness stayed negative,
// presence-0 milestones claimed cap reached, victory summary
// claimed +999, soy text indexed corrupt cursor/equipped OOB.
// Denominator: grants fight win/reward, party award (bounty,
// regular, Mabel, toss, sparring, first-taste/master, WooBox 3,
// broth), spend Kuru 5 + antidote, Miss 3, soy 18 (6 purchasable),
// cat bowl 1, district shops 12 free. Dominated Kuru stock (Shoyu
// vs Miso, Barley Tea vs Ajitama) stays recorded, no prices changed.
#include <climits>
#include <cstdio>
#include <string>
#include "gameplay/complete_game_cohesion.h"
#include "gameplay/progression.h"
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
 // Grants repair corrupt negative tickets and never overflow.
 {
  Restaurant r; r.diners[0].tickets = -100;
  require(awardPartyTickets(r, 1u, 6) == 6, "award negative actual 6");
  require(r.diners[0].tickets == 6, "award negative repairs to valid");
  Restaurant r2; r2.diners[0].tickets = -100;
  require(r2.reward(1u) == 6, "reward negative actual 6");
  require(r2.diners[0].tickets == 6, "reward negative repairs to valid");
  Restaurant r3; r3.diners[0].tickets = 90;
  require(awardPartyTickets(r3, 1u, INT_MAX) == 9, "huge grant caps actual");
  require(r3.diners[0].tickets == kMaxTickets, "huge grant lands at cap");
  Restaurant r4; r4.diners[0].tickets = 150;
  require(awardPartyTickets(r4, 1u, 6) == 0 && r4.diners[0].tickets == 150,
          "over-cap grant still preserves tickets");
 }
 // Tray counts saturate; corrupt tray cannot order past capacity.
 {
  Diner d; d.tickets = 99; d.tray[0] = INT_MAX; d.tray[1] = INT_MAX;
  require(d.trayCount() >= kTrayCapacity, "tray count saturates");
  // 46c833ce: orders are eaten at once, so no tray cap refuses them.
  require(order(d, 2) == MealResult::Ate, "a corrupt tray does not block an order (eaten at once)");
  require(d.tickets == 95, "that order spends its 4 tickets");
  Diner d2; d2.tickets = 99; d2.tray[0] = -5; d2.missTray[0] = -5;
  require(d2.trayCount() == 0 && d2.missTrayCount() == 0,
          "negative tray counts read empty");
  require(order(d2, 1) == MealResult::Ate, "order after negative tray");
  require(d2.trayCount() == 0, "the eaten bowl leaves nothing on the tray");
 }
 // Antidote stock repairs; label states a valid count.
 {
  Restaurant r; r.diners[0].antidotes = -5; r.diners[0].tickets = 10;
  CounterAction out = CounterAction::None;
  r.act(0, kActionAntidote, out);
  require(r.diners[0].antidotes == 1, "antidote buy repairs negative stock");
  require(r.diners[0].tickets == 8, "antidote buy spends 2");
  Diner d; d.antidotes = -5; d.tickets = 10;
  require(contains(actionLabel(d, kActionAntidote), "have 0/6"),
          "antidote label clamps corrupt stock");
 }
 // Eating repairs corrupt fullness; hunger tick never overflows.
 {
  Diner d; d.fullness = -50; d.tray[1] = 1;
  require(eat(d, 1) == MealResult::Ate, "eat from corrupt fullness");
  require(d.fullness == 35, "eat repairs fullness to valid");
  Diner m; m.fullness = -50; m.missTray[0] = 1;
  require(eatMiss(m, 0) == MealResult::Ate && m.fullness == 35,
          "eatMiss repairs fullness to valid");
  Restaurant r; r.diners[0].fullness = 1000;
  r.encounterEnded(1u);
  require(r.diners[0].fullness >= 0 && r.diners[0].fullness <= kMaxFullness,
          "encounter step normalizes corrupt fullness");
 }
 // Nobody-present milestones claim no cap and grant no tickets.
 {
  std::array<PlayerLoadout, 12> lo{}; Restaurant meal;
  const std::string woo = applyWooBoxMilestoneReward(3, 0u, lo, meal);
  require(!contains(woo, "ticket cap"), "woobox presence-0 no cap claim");
  require(contains(woo, "nobody present"), "woobox presence-0 honest");
  const std::string taste = applyRegionalShopFirstTaste(0, 1u, 0u, lo, meal);
  require(!contains(taste, "ticket cap"), "first-taste presence-0 no cap claim");
  const std::string cook = applyCookingBrothMilestone(1, 0u, lo, meal);
  require(!contains(cook, "ticket cap"), "broth presence-0 no cap claim");
  for (const auto& d : meal.diners)
   require(d.tickets == kStartTickets, "presence-0 grants no tickets");
 }
 // Victory summary clamps corrupt grant, corrupt boss fails closed.
 {
  BossProgress bp;
  const std::string s = formatBossVictorySummary(
      BossId::KettleWarden, true, bp, BossModifier::Standard, 999);
  require(contains(s, "+6 Tickets"), "summary clamps grant to nominal");
  require(!contains(s, "999"), "summary never claims corrupt grant");
  require(formatBossVictorySummary(static_cast<BossId>(-3), true, bp,
                                   BossModifier::Standard, 2).empty(),
          "summary corrupt boss empty");
  require(formatBossVictorySummary(BossId::Count, true, bp,
                                   BossModifier::Standard, 2).empty(),
          "summary Count boss empty");
 }
 // Soy shop text/step fail closed on corrupt cursor/equipped.
 {
  CampaignProgress p; p.shopOpen = true; p.cursor[0] = 99;
  p.equipped[0] = static_cast<Soy>(99);
  Restaurant meal;
  const std::string text = progressText(p, meal, 1u);
  require(contains(text, "SOY SAUCE CASE"), "soy text survives corrupt state");
  std::array<Input, 12> in{}; in[0].connected = true; in[0].z = 1.f;
  p.cursor[0] = -100;
  p.stepShop(in, 1u, meal);
  require(p.cursor[0] >= 0 && p.cursor[0] < 18, "soy cursor normalizes");
 }
 // Mabel fullness grant repairs corrupt fullness, states actual.
 {
  Session s; s.completeGameMode = true; s.customer.orderState = 2;
  s.lastCookedBroth = kCustomerBroth; s.lastCookedTare = kCustomerTare;
  s.cooking.evaluation.overall = 90;
  s.meal.diners[0].fullness = -50;
  s.serveCustomerBowl(1u);
  require(s.meal.diners[0].fullness == 15, "mabel repairs fullness");
  require(contains(s.customer.verdict, "+15 fullness"),
          "mabel verdict states actual fullness");
 }
 std::printf("economy_depth6: %d checks, %d failures\n", checks, failures);
 return failures ? 1 : 0;
}

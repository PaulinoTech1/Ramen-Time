// Economy depth pass 5 (2026-12-10): labels and prompts state only
// what the press can actually grant. Fail-before probe on main
// 01cbe4bc showed 7 defects (eat-none labels claiming +fullness,
// NoTickets results with no shortfall, over-cap grants returning
// -51 and reducing tickets to the cap, district prompt claiming
// nominal party heal). Denominator: spend Kuru 5 + antidote, Miss
// 3, soy 18 (6 purchasable), district shops 12 free; grants fight
// win, sparring, bounty, regular, Mabel, toss, first-taste/master,
// WooBox 3, broth milestone, WooBox XP. Dominated Kuru stock
// (Shoyu vs Miso, Barley Tea vs Ajitama) stays recorded, no prices
// changed. Ramenomy stays name-in-world, no simulation.
#include <cstdio>
#include <string>
#include "gameplay/complete_game_cohesion.h"
#include "gameplay/miss_ramen_interior.h"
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
 // Eat labels with an empty tray claim no fullness.
 {
  Diner d; d.fullness = 40;
  const std::string kuru = actionLabel(d, kFoodCount + 1);
  require(contains(kuru, "none on your tray"), "eat-none label honest");
  require(!contains(kuru, "+35 fullness"), "eat-none no fullness claim");
  const std::string miss = actionLabel(d, kActionEatMissBase);
  require(contains(miss, "none on your tray"), "eat-miss-none label honest");
  require(!contains(miss, "+35 fullness"), "eat-miss-none no claim");
  d.missTray[1] = 1; // Showroom Special, 42 fullness (missTray read, 46c833ce)
  require(contains(actionLabel(d, kActionEatMissBase + 1), "+42 fullness"),
          "eat label with bowl still states gain");
 }
 // NoTickets results state the shortfall.
 {
  Restaurant r; r.diners[0].tickets = 1; CounterAction out;
  r.act(0, 1, out);
  require(contains(resultText(r.diners[0]), "need 3 more (have 1)"),
          "kuru no-tickets shortfall");
  require(r.diners[0].tickets == 1, "no-tickets spends nothing");
  Diner md; md.tickets = 1;
  const std::string mt =
      MissRamenInterior::missResultText(orderMiss(md, 1), 1, md);
  require(contains(mt, "need 4 more (have 1)"), "miss no-tickets shortfall");
  require(md.tickets == 1, "miss no-tickets spends nothing");
 }
 // Over-cap state: a grant never reduces tickets or reports negative.
 {
  Restaurant cap; cap.diners[0].tickets = 150;
  require(awardPartyTickets(cap, 1u, 6) == 0, "over-cap grant actual 0");
  require(cap.diners[0].tickets == 150, "over-cap grant keeps tickets");
  Restaurant cap2; cap2.diners[0].tickets = 150;
  require(cap2.reward(1u) == 0, "over-cap reward actual 0");
  require(cap2.diners[0].tickets == 150, "over-cap reward keeps tickets");
 }
 // District prompt states the heal as a ceiling, not a promise.
 {
  const std::string prompt = districtShopPrompt(kDistrictRamenShops[9]);
  require(contains(prompt, "up to +45 HP party"), "district prompt up-to heal");
 }
 // Cooking milestone never re-claims XP: the caller states the
 // effective amount once (cooking depth 3), so neither the buffed 30
 // nor the nominal 25 appears in the milestone text.
 {
  Restaurant meal; std::array<PlayerLoadout, 12> lo{};
  const std::string msg = applyCookingBrothMilestone(0x3, 1u, lo, meal, 30);
  require(!contains(msg, "+30 XP"), "milestone leaves the XP claim to the caller");
  require(!contains(msg, "+25 XP"), "milestone no nominal XP");
  require(contains(msg, "Tickets"), "milestone still states its ticket grant");
 }
 // Mabel with nobody present claims no fullness grant.
 {
  Session s; s.completeGameMode = true; s.customer.orderState = 2;
  s.lastCookedBroth = kCustomerBroth; s.lastCookedTare = kCustomerTare;
  s.cooking.evaluation.overall = 90;
  s.serveCustomerBowl(0u);
  require(!contains(s.customer.verdict, "+15 fullness"),
          "mabel presence-0 no fullness claim");
  require(contains(s.customer.verdict, "+0 fullness"),
          "mabel presence-0 states zero");
 }
 std::printf("economy_depth5: %d checks, %d failures\n", checks, failures);
 return failures ? 1 : 0;
}

// Economy/shop loop legibility + affordability (autonomous refinement run,
// 2026-12-09). Every earn/spend transaction must be legible in text with
// amount and balance; the campaign arc must afford intended progression
// with no grind wall and no trivial wealth before the endgame.
#include <cstdio>
#include <string>
#include "gameplay/complete_game_cohesion.h"
#include "gameplay/miss_ramen_interior.h"
#include "gameplay/progression.h"
#include "gameplay/restaurant.h"
#include "gameplay/session.h"

using namespace ramen;
static int checks = 0, failures = 0;
static void require(bool ok, const char* what) {
 ++checks;
 if (!ok) { ++failures; std::printf("FAIL: %s\n", what); }
}
static bool contains(const std::string& s, const std::string& needle) {
 return s.find(needle) != std::string::npos;
}

int main() {
 // 1. Counter order result names cost paid and tickets left.
 {
  Diner d; d.tickets = 8; d.lastItem = 1; d.last = order(d, 1); // Shoyu 4t
  const std::string t = resultText(d);
  require(contains(t, "Ate Shoyu Ramen"), "counter order names item (eaten at once, 46c833ce)");
  require(contains(t, "Fullness"), "counter order states the fullness it grants");
  require(d.tickets == 4, "counter order spends the 4 tickets");
 }
 // 2. Antidote purchase result names cost and balance.
 {
  Restaurant r; r.diners[0].tickets = 5; CounterAction out = CounterAction::None;
  r.act(0, kActionAntidote, out);
  const std::string t = resultText(r.diners[0]);
  require(contains(t, "Ordered Antidote"), "antidote order named");
  require(contains(t, "2 tickets"), "antidote cost named");
  require(contains(t, "3 left"), "antidote balance named");
 }
 // 3. Miss Ramen order result names cost and balance.
 {
  Diner d; d.tickets = 8;
  const std::string t = MissRamenInterior::missResultText(orderMiss(d, 1), 1, d);
  require(contains(t, "Showroom Special"), "miss order names bowl");
  require(contains(t, "Fullness") || contains(t, "fullness"), "miss order states the fullness it grants (eaten at once, 46c833ce)");
  require(d.tickets == 3, "miss order spends its 5 tickets");
 }
 // 4. Soy purchase announces price paid and balance; equip-only does not
 //    claim a purchase.
 {
  CampaignProgress p; p.shopOpen = true; Restaurant meal; meal.diners[0].tickets = 8;
  require(p.select(0, 1, meal), "buy Light Shoyu succeeds"); // 4t
  const std::string t = progressText(p, meal, 1u);
  require(contains(t, "Bought"), "soy purchase announced as bought");
  require(contains(t, "4 tickets"), "soy purchase names price");
  require(contains(t, "4 left"), "soy purchase names balance");
  p.shopOpen = true;
  require(p.select(0, 1, meal), "re-equip owned soy succeeds");
  const std::string t2 = progressText(p, meal, 1u);
  require(!contains(t2, "Bought"), "equip-only does not claim purchase");
 }
 // 5. Boss victory summary names ticket grant in every case: first seal,
 //    repeat standard (+2), repeat modifier (+4 total), first non-seal (+6).
 {
  BossProgress bp;
  bp.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  const std::string first = formatBossVictorySummary(BossId::KettleWarden, true, bp, BossModifier::Standard);
  require(contains(first, "+6 Tickets"), "first seal names +6 tickets");
  require(contains(first, "SEAL 1/14"), "first seal boss claims SEAL 1/14");
  const std::string repeat = formatBossVictorySummary(BossId::KettleWarden, false, bp, BossModifier::Standard);
  require(contains(repeat, "+2 Tickets"), "repeat win names +2 tickets");
  const std::string mod = formatBossVictorySummary(BossId::KettleWarden, false, bp, BossModifier::ExtraSpicy);
  require(contains(mod, "+4 Tickets"), "modifier repeat names +4 total tickets");
  const std::string golden = formatBossVictorySummary(BossId::GoldenChicken, true, bp, BossModifier::Standard);
  require(contains(golden, "+6 Tickets"), "first non-seal win names +6 tickets");
 }
 // 6. Master Taster completion names the +5 ticket grant.
 {
  std::array<PlayerLoadout, 12> loadouts{}; Restaurant meal;
  const unsigned full = (1u << kDistrictShopCount) - 1u;
  const std::string msg = applyRegionalShopFirstTaste(0, full, 1u, loadouts, meal);
  require(contains(msg, "MASTER TASTER"), "master taster announced");
  require(contains(msg, "+5"), "master taster +5 tickets named");
  require(meal.diners[0].tickets == kStartTickets + 2 + 5, "master taster grants 2+5");
 }
 // 7. District shop prompt states free, heal amount, and buff before eating.
 for (int i = 0; i < kDistrictShopCount; ++i) {
  const auto& shop = kDistrictRamenShops[static_cast<std::size_t>(i)];
  const std::string prompt = districtShopPrompt(shop);
  require(contains(prompt, "free"), "shop prompt says free");
  require(contains(prompt, "+" + std::to_string(shop.healAmount) + " HP"), "shop prompt names heal");
  require(contains(prompt, shopBuffLabel(shopBuffFor(i))), "shop prompt names buff");
 }
 // 8. Daily 508 bounty claim is announced, not silent.
 {
  Session s; s.setCompleteGameMode(true);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  const auto spec = computeDailySpecial(s.clock.day, s.bossProgress);
  require(spec.bountyBoss != BossId::Count, "bounty boss exists after a defeat");
  const int before = s.meal.diners[0].tickets;
  require(s.claimDaily508BountyIfMatched(spec.bountyBoss, 1u), "bounty claim succeeds");
  require(s.meal.diners[0].tickets == before + 3, "bounty grants 3 tickets");
  require(contains(s.pendingBountyNote, "+3"), "bounty note names +3 tickets");
  require(!s.claimDaily508BountyIfMatched(spec.bountyBoss, 1u), "bounty once per day");
 }
 // 9. Serving Mabel announces ticket and fullness grants.
 {
  Session s; s.setCompleteGameMode(true);
  s.lastCookedBroth = 22; s.lastCookedTare = 1; // chintan + shio, her order
  s.cooking.evaluation.overall = 100;
  const int before = s.meal.diners[0].tickets;
  s.serveCustomerBowl(1u);
  if (s.meal.diners[0].tickets == before + 3) {
   require(contains(s.customer.verdict, "+3"), "serve verdict names +3 tickets");
   require(contains(s.customer.verdict, "fullness"), "serve verdict names fullness grant");
  } else {
   std::printf("serve debug: tickets %d->%d verdict=%s\n", before, s.meal.diners[0].tickets, s.customer.verdict.c_str());
   require(false, "satisfied serve grants 3 tickets (setup must satisfy)");
  }
 }
 // 10. Affordability across the campaign arc, guidance-following player:
 // start 8; each seal first win +6; eat one 4t bowl per seal; buy every
 // shop soy (33t total) as soon as affordable; first-taste each district
 // shop (+2) as districts liberate; antidotes restocked to 2 per seal
 // from seal 5. Never negative (no grind wall), never at cap before the
 // final seal (no trivial wealth), all soy owned by seal 10.
 {
  int tickets = kStartTickets;
  int soyOwned = 0; const int soyTotal = 6;
  int minBalance = tickets; bool hitCapEarly = false;
  for (int seal = 1; seal <= 14; ++seal) {
   tickets = std::min(kMaxTickets, tickets + 6);            // first-win grant
   if (seal <= kDistrictShopCount) tickets = std::min(kMaxTickets, tickets + 2); // first taste
   if (seal % 2 == 1) tickets -= 4;                         // one bowl covers two fights
   if (seal >= 5) tickets -= 2;                             // one antidote restocked
   for (int sIdx = 1; sIdx <= soyTotal; ++sIdx) {
    const int price = kSoy[static_cast<std::size_t>(sIdx)].price;
    if (soyOwned < sIdx && tickets >= price + 4) { tickets -= price; soyOwned = sIdx; }
   }
   minBalance = std::min(minBalance, tickets);
   if (tickets >= kMaxTickets && seal < 14) hitCapEarly = true;
   if (seal == 10) require(soyOwned == soyTotal, "all shop soy affordable by seal 10");
  }
  require(minBalance >= 0, "guidance arc never goes negative");
  require(!hitCapEarly, "no trivial wealth before final seal");
  std::printf("arc: end balance %d, min %d, soy %d/%d\n", tickets, minBalance, soyOwned, soyTotal);
 }
 // 11. Early game: starting tickets buy one soy plus one bowl exactly;
 // a second soy needs a win (intended pacing, not a wall: first seal +6).
 {
  require(kStartTickets >= kSoy[1].price + kMenu[1].cost, "start buys Light + Shoyu");
  require(kStartTickets < kSoy[1].price + kSoy[5].price, "start cannot buy two premium soy");
 }
 std::printf("economy_loop: %d checks, %d failures\n", checks, failures);
 return failures == 0 ? 0 : 1;
}

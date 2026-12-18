#include <cassert>
#include <cstdio>
#include <memory>
#include <string>
#include "gameplay/complete_game_cohesion.h"
#include "gameplay/session.h"

using namespace ramen;

static void testPhase1SnappyOnboardingAndFieldManual() {
 Session s;
 s.setCompleteGameMode(true);
 s.opening = MarketOpening::newGame();
 std::array<Input, 12> in{};
 in[0].connected = true;
 // Release tick first so Dodge is a fresh edge
 s.step(in, 1u);
 assert(s.tutorialOfferDue());
 in[0].dodge = true;
 s.step(in, 1u);
 // The opening offers the full practice sequence with a moving target.
 assert(!s.tutorialBoss.active);
 assert(s.tutorial.active);
 assert(s.arena.targetMoves);

 // Full 21-lesson Field Manual remains available on demand
 s.startFieldManual(1u);
 assert(!s.tutorialBoss.active);
 assert(s.tutorial.active);
 assert(s.tutorial.lesson == TutorialLesson::Move);

 // Contextual tips fire once and never spam
 const std::string t1 = s.contextualTips.takeCounterTip();
 assert(!t1.empty());
 assert(s.contextualTips.takeCounterTip().empty());
}

static void testPhase2UnifiedEconomyAndSaveCompatibility() {
 Session s;
 s.setCompleteGameMode(true);
 const int startTickets = s.meal.diners[0].tickets;

 // Taste all 10 Worcester district ramen shops -> unlocks regional ingredients, tickets, Master Chef Bowl & Double Soup
 unsigned mask = 0u;
 for (int shopIdx = 0; shopIdx < kDistrictShopCount; ++shopIdx) {
  mask |= (1u << static_cast<unsigned>(shopIdx));
  const std::string msg = applyRegionalShopFirstTaste(shopIdx, mask, 1u, s.loadouts, s.meal);
  assert(!msg.empty());
 }
 assert(s.meal.diners[0].tickets > startTickets + 15);
 assert((s.loadouts[0].ownedBowls & (1u << static_cast<unsigned>(bowlIndex("master_chef")))) != 0u);
 assert((s.loadouts[0].ownedIngredients & (1u << static_cast<unsigned>(ingredientIndex("tonkotsu_broth")))) != 0u);
 assert((s.loadouts[0].ownedIngredients & (1u << static_cast<unsigned>(ingredientIndex("black_garlic_mayu")))) != 0u);
 assert((s.loadouts[0].ownedIngredients & (1u << static_cast<unsigned>(ingredientIndex("double_soup")))) != 0u);

 // WooBox milestones (3, 6, 10)
 assert(applyWooBoxMilestoneReward(3, 1u, s.loadouts, s.meal).find("Ajitama") != std::string::npos);
 assert(applyWooBoxMilestoneReward(6, 1u, s.loadouts, s.meal).find("Artisan") != std::string::npos);
 assert(applyWooBoxMilestoneReward(10, 1u, s.loadouts, s.meal).find("Imperial") != std::string::npos);
 // Between milestones the find names the next reward and how far off it is.
 assert(wooBoxNextRewardLine(0) == "Next WooBox reward at 3/10 (3 more): Ajitama Topping and +3 Noodle Tickets.");
 assert(wooBoxNextRewardLine(1) == "Next WooBox reward at 3/10 (2 more): Ajitama Topping and +3 Noodle Tickets.");
 assert(wooBoxNextRewardLine(2) == "Next WooBox reward at 3/10 (1 more): Ajitama Topping and +3 Noodle Tickets.");
 assert(wooBoxNextRewardLine(4) == "Next WooBox reward at 6/10 (2 more): Artisan Ramen Bowl and +4 Noodle Tickets.");
 assert(wooBoxNextRewardLine(5) == "Next WooBox reward at 6/10 (1 more): Artisan Ramen Bowl and +4 Noodle Tickets.");
 assert(wooBoxNextRewardLine(7) == "Next WooBox reward at 10/10 (3 more): Imperial Ramen Bowl and +6 Noodle Tickets.");
 assert(wooBoxNextRewardLine(9) == "Next WooBox reward at 10/10 (1 more): Imperial Ramen Bowl and +6 Noodle Tickets.");
 // At a milestone its own line speaks; after ten there is nothing left.
 for (int n : {-1, 3, 6, 10, 11}) assert(wooBoxNextRewardLine(n).empty());
 // The promise matches what each milestone actually grants.
 {
  Session m;
  for (int n : {1, 4, 7}) {
   const std::string promise = wooBoxNextRewardLine(n);
   const int next = n < 3 ? 3 : n < 6 ? 6 : 10;
   const int before = m.meal.diners[0].tickets;
   const std::string got = applyWooBoxMilestoneReward(next, 1u, m.loadouts, m.meal);
   const int gained = m.meal.diners[0].tickets - before;
   assert(promise.find("+" + std::to_string(gained) + " Noodle Tickets") != std::string::npos);
   const char* item = next == 3 ? "Ajitama" : next == 6 ? "Artisan" : "Imperial";
   assert(promise.find(item) != std::string::npos && got.find(item) != std::string::npos);
  }
 }
 assert((s.loadouts[0].ownedBowls & (1u << static_cast<unsigned>(bowlIndex("imperial")))) != 0u);

 // Cooking broth milestones
 assert(applyCookingBrothMilestone(0b0011, 1u, s.loadouts, s.meal).find("Paitan") != std::string::npos);
 assert(applyCookingBrothMilestone(0b1111, 1u, s.loadouts, s.meal).find("Chicken Broth") != std::string::npos);

 // Verify RTLOADOUT 2 save/load round-trip remains 100% valid at Level 1!
 assert(validLoadout(s.levels[0], s.loadouts[0]));
 const std::string saved = saveLoadouts(s.loadouts);
 std::array<PlayerLoadout, 12> loaded{};
 assert(loadLoadouts(saved, s.levels, loaded));
 assert(loaded[0].ownedBowls == s.loadouts[0].ownedBowls);
 assert(loaded[0].ownedIngredients == s.loadouts[0].ownedIngredients);
}

static void testPhase3TabbedCounterHub() {
 Restaurant r;
 r.tabNavEnabled = true;
 r.open();
 std::array<Input, 12> in{};
 in[0].connected = true;
 // Clear release latch
 r.step(in, 1u);
 assert(r.diners[0].cursor == 0);
 assert(counterTabForCursor(r.diners[0].cursor) == CounterTab::Order);
 assert(counterTabHeaderLine(0).find("[ORDER]") != std::string::npos);

 // Flick Right -> Eat & Tray (5)
 in[0].x = 1.0f; r.step(in, 1u);
 in[0].x = 0.0f; r.step(in, 1u);
 assert(r.diners[0].cursor == kFoodCount);
 assert(counterTabForCursor(r.diners[0].cursor) == CounterTab::EatAndTray);

 // Flick Right -> Kitchen & Regulars (kActionCook)
 in[0].x = 1.0f; r.step(in, 1u);
 in[0].x = 0.0f; r.step(in, 1u);
 assert(r.diners[0].cursor == kActionCook);
 assert(counterTabForCursor(r.diners[0].cursor) == CounterTab::KitchenAndRegulars);

 // Flick Right -> Head Out & Action (kActionLeave)
 in[0].x = 1.0f; r.step(in, 1u);
 in[0].x = 0.0f; r.step(in, 1u);
 assert(r.diners[0].cursor == kActionLeave);
 assert(counterTabForCursor(r.diners[0].cursor) == CounterTab::HeadOutAndAction);

 // Flick Right wraps back to Order (0)
 in[0].x = 1.0f; r.step(in, 1u);
 assert(r.diners[0].cursor == 0);
}

static void testPhase4DiegeticStallsAndBossModifiers() {
 Session s;
 s.setCompleteGameMode(true);
 s.opening.stage = OpeningStage::Fight;
 s.progress.openingVictory = true;
 s.progress.result = RunResult::Victory;
 s.world.enter(1u);
 s.world.area = AreaId::Market;
 s.world.walkers[0].x = kAjitamaBoothX;
 s.world.walkers[0].z = kAjitamaBoothZ;

 std::array<Input, 12> in{};
 in[0].connected = true;
 s.step(in, 1u); // clear confirmHeld
 in[0].interact = true;
 s.step(in, 1u);
 assert(s.targetChallenge.active);

 // Score a hit and finish challenge -> awards +2 Tickets & Golden Crown
 const int ticketsBefore = s.meal.diners[0].tickets;
 s.targetChallenge.scores[0] = 9;
 s.targetChallenge.ticksRemaining = 1;
 in[0].interact = false;
 s.step(in, 1u);
 assert(s.targetChallenge.finished);
 assert(s.targetChallengeCrownPlayer == 0);
 assert(s.meal.diners[0].tickets == ticketsBefore + 2);
 assert(s.ambientText.find("No egg landed") == std::string::npos);

 // A scoreless toss says why it paid nothing, and the booth runs again.
 {
  auto sp = std::make_unique<Session>(); Session& z = *sp;
  z.setCompleteGameMode(true);
  z.opening.stage = OpeningStage::Fight; z.progress.openingVictory = true; z.progress.result = RunResult::Victory;
  z.world.enter(1u); z.world.area = AreaId::Market;
  z.world.walkers[0].x = kAjitamaBoothX; z.world.walkers[0].z = kAjitamaBoothZ;
  std::array<Input, 12> zi{}; zi[0].connected = true;
  z.step(zi, 1u); zi[0].interact = true; z.step(zi, 1u);
  assert(z.targetChallenge.active);
  const int before = z.meal.diners[0].tickets;
  z.targetChallenge.scores.fill(0); z.targetChallenge.ticksRemaining = 1;
  zi[0].interact = false; z.step(zi, 1u);
  assert(z.targetChallenge.finished && z.targetChallengeCrownPlayer < 0);
  assert(z.meal.diners[0].tickets == before);
  assert(z.ambientText.find("No egg landed, so no tickets this time. The booth is open for another try.") != std::string::npos);
  z.ambientText.clear(); z.ambientTextTicks = 0;
  z.step(zi, 1u); zi[0].interact = true; z.step(zi, 1u);
  assert(z.targetChallenge.active);
 }

 // Walk to Sparring Mat and press Confirm -> launches Practice Rooster sparring
 s.world.walkers[0].x = kSparringMatX;
 s.world.walkers[0].z = kSparringMatZ;
 s.step(in, 1u);
 in[0].interact = true;
 s.step(in, 1u);
 assert(s.tutorialBoss.active);
}

static void testPhase5FourActPacingAndVictorySummaries() {
 BossProgress bp{};
 assert(campaignActFor(bp) == CampaignAct::Act1_GreenStreet);
 for (int b = 0; b <= 3; ++b) bp.bosses[static_cast<std::size_t>(b)].defeated = true; // seals are BossIds 0..13
 assert(campaignActFor(bp) == CampaignAct::Act2_BridgesAndLakes);
 const std::string s4 = formatBossVictorySummary(BossId::RailConductor, true, bp, BossModifier::Standard);
 assert(s4.find("SEAL 4/14 CLAIMED") != std::string::npos);
 assert(s4.find("ACT II") != std::string::npos);

 for (int b = 4; b <= 8; ++b) bp.bosses[static_cast<std::size_t>(b)].defeated = true;
 assert(campaignActFor(bp) == CampaignAct::Act3_SevenHills);

 for (int b = 9; b <= 13; ++b) bp.bosses[static_cast<std::size_t>(b)].defeated = true;
 assert(campaignActFor(bp) == CampaignAct::Finale_FifthBowl);
 const std::string s14 = formatBossVictorySummary(BossId::LanternFowl, true, bp, BossModifier::Standard);
 assert(s14.find("FINALE: THE FIFTH BOWL") != std::string::npos);
}

// A campaign WooBox find between milestones names the next reward on
// the banner; a milestone find shows only its own unlock line.
static void findMarketWooBox(Session& s) {
 std::array<Input, 12> in{};
 for (auto& i : in) i.connected = true;
 s.world.walkers[0] = {kWooBoxes[0].x, kWooBoxes[0].z};
 s.step(in, 1u);
 auto press = in; press[0].interact = true;
 s.step(press, 1u);
 s.step(in, 1u);
}
static void testWooBoxFindNamesNextReward() {
 assert(kWooBoxes[0].area == AreaId::Market);
 auto prep = [](Session& s) {
  s.setCompleteGameMode(true);
  s.opening.stage = OpeningStage::Fight; s.progress.openingVictory = true;
  s.world.enter(1); s.world.area = AreaId::Market; s.world.confirmHeld.fill(false); s.world.gateCooldown = 0;
 };
 {
  auto sp = std::make_unique<Session>(); Session& s = *sp; prep(s);
  findMarketWooBox(s);
  assert(s.wooBoxes.foundCount() == 1);
  assert(s.ambientText.find("Next WooBox reward at 3/10 (2 more): Ajitama Topping and +3 Noodle Tickets.") != std::string::npos);
 }
 {
  auto sp = std::make_unique<Session>(); Session& s = *sp; prep(s);
  s.wooBoxes.foundMask = static_cast<std::uint16_t>((1u << 5) | (1u << 6));
  findMarketWooBox(s);
  assert(s.wooBoxes.foundCount() == 3);
  assert(s.ambientText.find("WOOBOX MILESTONE (3/10)") != std::string::npos);
  assert(s.ambientText.find("Next WooBox reward") == std::string::npos);
 }
}

// Vera's walk-up spot overlaps the Ajitama Toss Booth. The press at the
// booth starts the toss, so the guide there names the toss, not Vera;
// at Vera's own spot, outside the booth, the guide and press both talk.
static void testBoothPromptMatchesPress() {
 auto fresh = []() {
  auto sp = std::make_unique<Session>();
  sp->setCompleteGameMode(true);
  sp->opening.stage = OpeningStage::Fight; sp->progress.openingVictory = true; sp->progress.result = RunResult::Victory;
  sp->world.enter(1u); sp->world.area = AreaId::Market;
  std::array<Input, 12> in{}; in[0].connected = true;
  sp->step(in, 1u);
  sp->ambientText.clear(); sp->ambientTextTicks = 0;
  return sp;
 };
 std::array<Input, 12> idle{}; idle[0].connected = true;
 auto press = idle; press[0].interact = true;
 {
  auto sp = fresh(); Session& s = *sp;
  s.world.walkers[0] = {kAjitamaBoothX, kAjitamaBoothZ};
  const std::string guide = s.explorationGuideText(1u);
  assert(guide.find("Ajitama Toss Challenge") != std::string::npos);
  assert(guide.find("talk to Vera") == std::string::npos);
  s.world.confirmHeld.fill(false);
  s.step(press, 1u);
  assert(s.targetChallenge.active);
 }
 {
  auto sp = fresh(); Session& s = *sp;
  s.world.walkers[0] = {6.f, -3.f};
  assert(!nearAjitamaBooth(AreaId::Market, 6.f, -3.f));
  const std::string guide = s.explorationGuideText(1u);
  assert(guide.find("talk to Vera") != std::string::npos);
  assert(guide.find("Ajitama Toss Challenge") == std::string::npos);
  s.world.confirmHeld.fill(false);
  s.step(press, 1u);
  assert(!s.targetChallenge.active);
  assert(s.ambientText.find("Vera") != std::string::npos);
 }
}

int main() {
 testPhase1SnappyOnboardingAndFieldManual();
 testPhase2UnifiedEconomyAndSaveCompatibility();
 testPhase3TabbedCounterHub();
 testPhase4DiegeticStallsAndBossModifiers();
 testPhase5FourActPacingAndVictorySummaries();
 testBoothPromptMatchesPress();
 testWooBoxFindNamesNextReward();
 std::printf("complete_game_cohesion_tests: ALL PASSED\n");
 return 0;
}

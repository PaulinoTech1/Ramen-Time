#include <cassert>
#include <cstdio>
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
 // Complete-Game mode launches the snappy Practice Rooster + moving target warm-up!
 assert(s.tutorialBoss.active);
 assert(!s.tutorial.active);
 assert(s.arena.targetMoves);

 // Full 20-lesson Field Manual remains available on demand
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

int main() {
 testPhase1SnappyOnboardingAndFieldManual();
 testPhase2UnifiedEconomyAndSaveCompatibility();
 testPhase3TabbedCounterHub();
 testPhase4DiegeticStallsAndBossModifiers();
 testPhase5FourActPacingAndVictorySummaries();
 std::printf("complete_game_cohesion_tests: ALL PASSED\n");
 return 0;
}

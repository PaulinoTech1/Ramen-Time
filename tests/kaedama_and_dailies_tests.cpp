#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>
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

int main() {
 // 1. RTKAEDAMA 1 save/load roundtrip & transactional rejection
 {
  KaedamaState k{2, 3, 7, 5};
  const std::string saved = saveKaedamaState(k);
  require(saved.rfind("RTKAEDAMA 1 ", 0) == 0, "RTKAEDAMA 1 header");
  KaedamaState loaded{};
  require(loadKaedamaState(saved, loaded), "RTKAEDAMA 1 loads cleanly");
  require(loaded.tier == 2 && loaded.completedCycles == 3 && loaded.lastBountyClaimedDay == 7 && loaded.lastDailyBrothDay == 5, "RTKAEDAMA 1 roundtrip exact");
  std::string bad = saved;
  bad.back() = (bad.back() == '5') ? '6' : '5';
  KaedamaState untouched{1, 1, 1, 1};
  require(!loadKaedamaState(bad, untouched) && untouched.tier == 1, "corrupt RTKAEDAMA rejected transactionally");
 }

 // 2. RTCUST 1 -> RTCUST 2 backwards-compatible migration
 {
  Customer c1{};
  c1.orderState = 3;
  c1.served = 2;
  const std::string v1 = saveCustomer(c1);
  require(v1.rfind("RTCUST 1 ", 0) == 0, "fresh customer without regulars emits RTCUST 1");
  Customer loaded1{};
  require(loadCustomer(v1, loaded1) && loaded1.orderState == 3 && loaded1.served == 2 && loaded1.regularsServed == 0, "RTCUST 1 migrates cleanly");

  Customer c2 = c1;
  c2.lastRegularDay = 4;
  c2.regularsServed = 3;
  const std::string v2 = saveCustomer(c2);
  require(v2.rfind("RTCUST 2 ", 0) == 0, "customer with regulars emits RTCUST 2");
  Customer loaded2{};
  require(loadCustomer(v2, loaded2) && loaded2.lastRegularDay == 4 && loaded2.regularsServed == 3, "RTCUST 2 roundtrip exact");
 }

 // 3. Kaedama NG+ carryover & reset invariants (D-LW4)
 {
  auto s = std::make_unique<Session>();
  s->setProgressionV2(true);
  require(!s->startKaedamaCycle(1u), "Kaedama locked before Susano defeat");
  for (int i = 0; i < kBossCount; ++i) {
   s->bossProgress.bosses[static_cast<std::size_t>(i)].discovered = true;
   s->bossProgress.bosses[static_cast<std::size_t>(i)].encountered = true;
   s->bossProgress.bosses[static_cast<std::size_t>(i)].defeated = true;
   s->bossProgress.bosses[static_cast<std::size_t>(i)].victoryCount = 1;
  }
  s->bossProgress.susanoDefeated = true;
  s->domain.domainUnlocked = true;
  s->domain.domainActivatedOnFinalGolden = true;
  s->quests.unlockAchievement(kAchievementFifthBowl);
  s->quests.stages[6] = 3;
  s->quests.endings[6] = 1;
  s->quests.choices[6] = 1;
  s->levels[0].level = 22;
  s->progress.grantAllSoy(1u);
  grantAllItems(s->loadouts[0]);

  require(s->startKaedamaCycle(1u), "Kaedama starts after Susano defeat");
  require(s->kaedama.tier == 1 && s->kaedama.completedCycles == 1, "Kaedama tier incremented");
  require(sealCount(s->bossProgress) == 0 && !s->bossProgress.susanoDefeated, "seals and Susano reset for new cycle");
  require(s->bossProgress.bosses[0].victoryCount == 1 && s->bossProgress.bosses[0].discovered, "victoryCount and discovery preserved");
  require(s->levels[0].level == 22, "player level preserved");
  require(s->quests.hasAchievement(kAchievementFifthBowl), "Fifth Bowl achievement preserved");
  require(s->quests.stages[6] == 0 && s->quests.choices[6] == 0, "story quest choices reset for alternate endings");
  require(s->domain.domainUnlocked && !s->domain.domainActivatedOnFinalGolden, "Domain stays unlocked; final golden activation resets");
 }

 // 4. Deterministic 508 Daily Special & District Bounty across 30 days
 {
  BossProgress bp{};
  bp.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  bp.bosses[static_cast<std::size_t>(BossId::BrothBroker)].defeated = true;
  bp.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)].defeated = true;
  KaedamaState k{};
  int distinctBroths = 0;
  unsigned brothMask = 0u;
  for (int day = 1; day <= 30; ++day) {
   const auto s1 = computeDailySpecial(day, bp);
   const auto s2 = computeDailySpecial(day, bp);
   require(s1.brothIndex == s2.brothIndex && s1.bountyBoss == s2.bountyBoss, "daily special is 100% deterministic");
   require(s1.bountyBoss != BossId::Count, "bounty picks from defeated bosses");
   brothMask |= (1u << static_cast<unsigned>(s1.brothIndex));
  }
  for (int b = 0; b < kCookingBrothCount; ++b) if (brothMask & (1u << static_cast<unsigned>(b))) ++distinctBroths;
  require(distinctBroths >= 4, "daily special rotates across broths over 30 days");
  const std::string board = formatDailyChalkboard(3, bp, k);
  require(board.find("508-555-RAMN") != std::string::npos && board.find("Today's Broth Special") != std::string::npos, "chalkboard text formatted");
 }

 // 5. Rotating Worcester counter regulars & Open-World Guard+Confirm sparring rematch
 {
  auto s = std::make_unique<Session>();
  s->setProgressionV2(true);
  s->clock.day = 2; // Louisa (3rd-shift Belmont Hill ER nurse): Tonkotsu + Miso
  const int tonkotsu = ingredientIndex("tonkotsu_broth");
  const int miso = ingredientIndex("miso_tare");
  const int ticketsBefore = s->meal.diners[0].tickets;
  const int xpBefore = s->levels[0].xp;
  const auto res = s->serveDailyCounterRegular(1u, tonkotsu, miso, 85);
  require(res.satisfied && res.xpAwarded > 0 && res.ticketsAwarded > 0, "matching daily regular bowl satisfied");
  require(s->customer.regularsServed == 1 && s->customer.lastRegularDay == 2, "regular serve recorded");
  require(s->meal.diners[0].tickets == ticketsBefore + res.ticketsAwarded, "regular serve granted tickets");
  require(s->levels[0].xp > xpBefore || s->levels[0].level > 1, "regular serve granted XP");

  // Open-world sparring rematch at defeated Kettle Warden venue (Canal 5, -2)
  s->opening.stage = OpeningStage::Fight;
  s->progress.openingVictory = true;
  s->world.enter(1u);
  s->world.area = AreaId::Canal;
  s->world.confirmHeld.fill(false);
  s->world.gateCooldown = 0;
  s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered = true;
  s->world.walkers[0] = {kPressureHouseX, kPressureHouseZ};
  require(s->rematchableBossAt(0) == BossId::KettleWarden, "defeated Kettle Warden is rematchable at venue");
  const std::string guide = s->explorationGuideText(1u);
  require(guide.find("The Harding Kettle") != std::string::npos && guide.find("Hold Guard + Confirm to sparring-rematch Kettle Warden") != std::string::npos,
          "liberated venue shows both ramen shop and Guard+Confirm sparring prompt");
  std::array<Input, 12> in{};
  in[0].connected = true;
  in[0].guard = true;
  in[0].interact = true;
  s->step(in, 1u);
  require(s->shopVisit.active && !s->regionalActive(), "Guard+Confirm steps inside for sparring, no instant fight");
  in[0].guard = false; in[0].interact = false; s->step(in, 1u);
  s->shopVisit.x[0] = 0.f; s->shopVisit.z[0] = kShopVisitCounterZ;
  in[0].interact = true; s->step(in, 1u); // counter menu
  in[0].interact = false; s->step(in, 1u);
  in[0].interact = true; s->step(in, 1u); // order
  require(s->regional.has_value() && s->regional->id() == BossId::KettleWarden, "ordering launches open-world sparring rematch");
 }

 // The counter's Talk row follows Mabel's order: her own ask before her
 // bowl; after it, today's regular and their order; once they have
 // eaten, that they come back tomorrow. The row used to say "she wants
 // the old way" for the rest of the game.
 {
  auto s = std::make_unique<Session>();
  s->setProgressionV2(true);
  s->clock.day = 2; // Louisa: Tonkotsu + Miso, 65+
  auto& d = s->meal.diners[0];
  d.cursor = kActionTalk;
  s->syncKaedamaOffer();
  require(s->meal.labelFor(d, kActionTalk).find("she wants the old way") != std::string::npos, "before Mabel's bowl the Talk row is her own ask");
  s->customer.orderState = 3;
  s->syncKaedamaOffer();
  const std::string waiting = s->meal.labelFor(d, kActionTalk);
  require(waiting.find("she wants the old way") == std::string::npos, "after Mabel's bowl the row drops her old ask");
  require(waiting.find("today's regular waits: Louisa wants Tonkotsu Broth + Miso Tare, 65 overall or better") != std::string::npos, "the row names today's regular and the order");
  require(waiting.find("serve it from the Done screen") != std::string::npos, "the row says where the bowl is served");
  require(restaurantText(s->meal, 1u).find("> " + waiting) != std::string::npos, "the counter text shows the row on the cursor");
  s->serveDailyCounterRegular(1u, ingredientIndex("tonkotsu_broth"), ingredientIndex("miso_tare"), 85);
  s->syncKaedamaOffer();
  const std::string eaten = s->meal.labelFor(d, kActionTalk);
  require(eaten.find("Louisa, has eaten; the next one comes tomorrow") != std::string::npos, "once served, the row says the regular has eaten");
  s->clock.day = 3;
  s->syncKaedamaOffer();
  require(s->meal.labelFor(d, kActionTalk).find("today's regular waits: Conductor Ray") != std::string::npos, "the next day names the next regular");
  require(actionLabel(d, kActionTalk).find("she wants the old way") != std::string::npos, "the base label is unchanged for a counter with no session label");
 }

 // Fight Again at the counter is the opening-strength fight. Once all
 // fourteen seals are in and the final is not yet won, the row says it
 // is practice and where the final is ordered.
 {
  auto s = std::make_unique<Session>();
  s->setProgressionV2(true);
  s->fortune.page = 3; s->opening = MarketOpening::afterOrder(); s->progress.result = RunResult::Victory; s->arena.targetHealth = 0; s->meal.open();
  auto& d = s->meal.diners[0];
  d.cursor = kActionFightAgain;
  s->syncKaedamaOffer();
  require(s->counterPanel() == 1, "the counter menu is the open panel");
  require(s->meal.labelFor(d, kActionFightAgain).rfind("Challenge the Golden Chicken again", 0) == 0, "before the seals the row is the plain challenge");
  require(s->counterMenuHint(0).find("Selected: Challenge the Golden Chicken") != std::string::npos, "the hint keeps the plain challenge");
  for (int b = 0; b < kRegionalChickenCount; ++b) s->bossProgress.bosses[static_cast<std::size_t>(b)].defeated = true;
  require(goldenRematchAvailable(s->bossProgress), "all fourteen seals open the final rematch");
  s->syncKaedamaOffer();
  const std::string practice = s->meal.labelFor(d, kActionFightAgain);
  require(practice.rfind("Practice against the opening Golden Chicken", 0) == 0, "with the final open the row reads as practice");
  require(practice.find("order The Four-Ajitama Bowl again through the Kuru Kuru Ramen Counter's door") != std::string::npos, "the row says where the final is ordered");
  require(restaurantText(s->meal, 1u).find("> " + practice) != std::string::npos, "the counter text shows the practice row on the cursor");
  require(s->counterMenuHint(0).find("Selected: Practice against the opening Golden Chicken") != std::string::npos, "the Selected hint reads as practice");
  s->bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated = true;
  s->syncKaedamaOffer();
  require(s->meal.labelFor(d, kActionFightAgain).rfind("Challenge the Golden Chicken again", 0) == 0, "after the final the row is the plain challenge again");
 }

 // Session restore path the app uses on restart: begin*Restore resets the
 // record, restore* loads it. Before 2026-12-18 these three records were
 // never written by GameActivity, so NG+ heat, plaques and WooBoxes reset
 // on every app restart.
 {
  auto src = std::make_unique<Session>();
  src->kaedama = KaedamaState{2, 1, 4, 4};
  src->wave3Lore.foundMask = 5; src->wave3Lore.totalExamined = 3;
  src->wooBoxes.foundMask = 0x21u;
  const std::string k = saveKaedamaState(src->kaedama), w = saveWave3Lore(src->wave3Lore), b = saveWooBoxes(src->wooBoxes);
  auto dst = std::make_unique<Session>();
  dst->beginKaedamaRestore(); dst->beginWave3LoreRestore(); dst->beginWooBoxesRestore();
  require(dst->restoreKaedama(k) && dst->kaedama.tier == 2 && dst->kaedama.completedCycles == 1 && dst->kaedama.lastDailyBrothDay == 4, "Session restores Kaedama heat tier");
  require(dst->restoreWave3Lore(w) && dst->wave3Lore.foundMask == 5 && dst->wave3Lore.totalExamined == 3, "Session restores Worcester plaques found");
  require(dst->restoreWooBoxes(b) && dst->wooBoxes.foundMask == 0x21u, "Session restores WooBoxes found");
  require(saveKaedamaState(dst->kaedama) == k && saveWave3Lore(dst->wave3Lore) == w && saveWooBoxes(dst->wooBoxes) == b, "restored records resave byte-identically");
  auto bad = std::make_unique<Session>();
  bad->kaedama.tier = 3; bad->wooBoxes.foundMask = 1u; bad->wave3Lore.foundMask = 1;
  bad->beginKaedamaRestore(); bad->beginWave3LoreRestore(); bad->beginWooBoxesRestore();
  require(bad->kaedama.tier == 0 && bad->wooBoxes.foundMask == 0u && bad->wave3Lore.foundMask == 0, "begin*Restore resets to defaults first");
  require(!bad->restoreKaedama(w) && !bad->restoreWave3Lore(b) && !bad->restoreWooBoxes(k), "foreign records are refused");
  require(bad->kaedama.tier == 0 && bad->wooBoxes.foundMask == 0u && bad->wave3Lore.foundMask == 0, "refused records leave defaults");
 }

 // RTPASSPORT 1: the Ramen Passport (district shops tasted) survives a
 // restart, so Master Taster no longer has to happen in one app session.
 {
  const unsigned m = (1u << 0) | (1u << 5) | (1u << 17);
  const std::string saved = saveRamenPassport(m);
  require(saved.rfind("RTPASSPORT 1 ", 0) == 0, "RTPASSPORT 1 header");
  unsigned back = 0u;
  require(loadRamenPassport(saved, back) && back == m, "RTPASSPORT roundtrip");
  unsigned all = 0u;
  require(loadRamenPassport(saveRamenPassport(kRamenPassportAllMask), all) && all == kRamenPassportAllMask, "full passport roundtrips");
  unsigned keep = 7u;
  std::string flipped = saved; flipped.back() = flipped.back() == '1' ? '2' : '1';
  require(!loadRamenPassport(flipped, keep) && keep == 7u, "corrupt passport refused, untouched");
  const std::string over = std::to_string(kRamenPassportAllMask + 1u);
  require(!loadRamenPassport("RTPASSPORT 1 " + std::to_string(mealHash(over)) + "\n" + over, keep), "mask past 18 shops refused");
  require(!loadRamenPassport("RTPASSPORT 1 " + std::to_string(mealHash("07")) + "\n07", keep), "leading zero refused");
  require(!loadRamenPassport(saveWooBoxes(WooBoxState{}), keep) && keep == 7u, "foreign record refused");
  auto src = std::make_unique<Session>();
  src->districtShopsTastedMask = m;
  auto dst = std::make_unique<Session>();
  dst->districtShopsTastedMask = 1u;
  dst->beginRamenPassportRestore();
  require(dst->districtShopsTastedMask == 0u, "beginRamenPassportRestore empties the passport first");
  require(dst->restoreRamenPassport(saveRamenPassport(src->districtShopsTastedMask)) && dst->districtShopsTastedMask == m, "Session restores the passport");
 }

 std::cout << "kaedama_and_dailies_tests: " << gChecks << " checks PASS\n";
 return 0;
}

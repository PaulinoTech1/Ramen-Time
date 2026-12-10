// Endgame depth pass 2 (2026-12-10): after Susano, every door the
// game names must exist, every payout text must state what was
// actually granted, and the ending must not replay on sparring wins.
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) { std::cerr << "FAIL: " << what << "\n"; std::exit(1); }
}
using namespace ramen;
bool has(const std::string& h, const char* n) { return h.find(n) != std::string::npos; }
void completeCampaign(Session& s) {
  for (int i = 0; i < kBossCount; ++i) {
    auto& r = s.bossProgress.bosses[static_cast<std::size_t>(i)];
    r.discovered = r.encountered = r.defeated = r.restaurantLiberated = r.rewardClaimed = true;
    r.bestPhase = 3; r.victoryCount = 1;
  }
  s.domain.domainUnlocked = true;
  s.domain.domainActivatedOnFinalGolden = true;
  s.domain.domainLastSpentDay = 1;
  s.bossProgress.susanoDiscovered = true;
  s.bossProgress.susanoChallengeUnlocked = true;
  s.bossProgress.susanoDefeated = true;
  s.bossProgress.susanoBestStage = 5;
  s.progress.defeats = 1;
  s.progress.openingVictory = true;
}
}  // namespace
int main() {
  // 1. Ledger soy count: the always-owned "No sauce" bit is not a
  // collected sauce (journal depth 3 fixed the journal; the ledger
  // still read 1/18 on a fresh save).
  {
    auto s = std::make_unique<Session>();
    const auto fresh = s->worcesterLedger();
    require(fresh.soysOwned == 0, "fresh ledger owns no real sauces");
    require(fresh.soysTotal == 17, "ledger counts 17 real sauces");
    s->progress.grantAllSoy(1u);
    const auto all = s->worcesterLedger();
    require(all.soysOwned == 17, "crownless grant fills 17/17 sauces");
    require(has(formatWorcesterLedger(fresh, KaedamaState{}), "Soy Sauces: 0/17"),
            "ledger text states 0/17 fresh");
  }
  // 2. Complete objective and epilogue name every post-game door
  // that exists: Golden rematch and Chef's Special included.
  {
    auto s = std::make_unique<Session>();
    completeCampaign(*s);
    const auto goal = s->explorationGoal();
    require(has(goal, "Golden Chicken"), "complete goal names the Golden rematch door");
    require(has(goal, "Chef's Special"), "complete goal names Chef's Special sparring");
    require(has(goal, "Kaedama"), "complete goal names Kaedama");
    FifthBowlEpilogue ep; ep.open();
    WorcesterLedger ledger{}; ledger.seals = 14; ledger.pigs = 3; ledger.districts = 12;
    const auto card = ep.cardText(3, makePartyView(1u, 0u), ledger, KaedamaState{}, 0);
    require(has(card, "Golden Chicken"), "epilogue card names the Golden rematch door");
    require(has(card, "Chef's Special"), "epilogue card names Chef's Special");
    require(has(card, "Kaedama"), "epilogue card names Kaedama");
  }
  // 3. Susano sparring win does not replay the epilogue; the first
  // victory of a cycle does (Kaedama reset re-arms it).
  {
    auto s = std::make_unique<Session>();
    s->setCompleteGameMode(true);
    s->setProgressionV2(true);
    s->opening.stage = OpeningStage::Fight;
    s->progress.openingVictory = true;
    s->world.enter(1u);
    s->world.area = AreaId::WorcesterCommon;
    completeCampaign(*s);
    s->convergence.complete = true;
    s->world.walkers[0] = {kConvergenceX, kConvergenceZ};
    require(!s->epilogue.active, "epilogue closed before sparring win");
    require(s->startOpenWorldRematch(BossId::SusanoChicken, 1u), "Susano sparring starts");
    s->regional->setBossHealth(0);
    std::array<Input, 12> in{}; in[0].connected = true;
    for (int i = 0; i < 10 && s->regional.has_value(); ++i) s->step(in, 1u);
    require(!s->regional.has_value(), "Susano sparring victory resolves");
    require(!s->epilogue.active, "sparring win does not replay the epilogue");
    // Kaedama cycle: seals reset, next Susano victory is a first
    // victory again and the epilogue returns with it.
    require(s->startKaedamaCycle(1u), "Kaedama cycle begins after completion");
    require(!s->bossProgress.susanoDefeated, "cycle resets Susano");
    s->recordSusanoVictory(1u);
    require(s->epilogue.active, "first Susano victory of the new cycle opens epilogue");
  }
  // 4. Cap-honest sparring payout text: at 99 tickets the banner
  // states the actual grant, not the nominal +4/+2.
  {
    auto s = std::make_unique<Session>();
    s->setCompleteGameMode(true);
    s->setProgressionV2(true);
    s->opening.stage = OpeningStage::Fight;
    s->progress.openingVictory = true;
    s->world.enter(1u);
    s->world.area = AreaId::WorcesterCommon;
    completeCampaign(*s);
    s->convergence.complete = true;
    s->world.walkers[0] = {kConvergenceX, kConvergenceZ};
    s->bossModifier = BossModifier::SpeedBroth;
    s->meal.diners[0].tickets = 99;
    require(s->startOpenWorldRematch(BossId::SusanoChicken, 1u), "capped Susano sparring starts");
    s->regional->setBossHealth(0);
    std::array<Input, 12> in{}; in[0].connected = true;
    for (int i = 0; i < 10 && s->regional.has_value(); ++i) s->step(in, 1u);
    require(s->meal.diners[0].tickets == 99, "ticket cap holds at 99");
    require(has(s->ambientText, "Sparring win: +0 tickets each"),
            "capped sparring banner states actual grant");
    require(has(s->ambientText, "ticket cap"), "capped sparring banner names the cap");
    require(!has(s->ambientText, "+4 tickets each"),
            "capped sparring banner never claims the nominal grant");
  }
  // 5. Victory summary ticket claim follows the actual grant.
  {
    BossProgress bp{};
    const auto capped = formatBossVictorySummary(BossId::RailConductor, false, bp,
                                                 BossModifier::ExtraSpicy, 0);
    require(has(capped, "+0 Tickets") || has(capped, "pouch full"), "summary states actual capped grant");
    require(has(capped, "ticket cap") || has(capped, "pouch full"), "summary names the cap");
    const auto full = formatBossVictorySummary(BossId::RailConductor, false, bp,
                                               BossModifier::ExtraSpicy, 4);
    require(has(full, "+4 Tickets"), "summary states full grant when paid");
    const auto first = formatBossVictorySummary(BossId::RailConductor, true, bp,
                                                BossModifier::Standard, 2);
    require(has(first, "+2 Tickets"), "first-defeat summary states actual grant");
  }
  // 6. Kaedama arm: tab navigation by the arming player cancels,
  // like cursor movement already does.
  {
    Restaurant r;
    r.kaedamaOffered = true;
    r.tabNavEnabled = true;
    r.open();
    CounterAction out = CounterAction::None;
    r.act(0, kActionKaedama, out);
    require(r.kaedamaArmed, "first Kaedama press arms");
    std::array<Input, 12> in{};
    in[0].connected = true;
    for (int i = 0; i < 40; ++i) r.step(in, 1u);  // release after open
    require(r.kaedamaArmed, "arm survives idle counter ticks");
    in[0].x = 1.f;  // tab right
    for (int i = 0; i < 40; ++i) r.step(in, 1u);
    require(!r.kaedamaArmed, "arming player's tab move disarms Kaedama");
  }
  std::cout << "endgame_depth2: " << checks << " checks passed\n";
  return 0;
}

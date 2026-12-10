// Endgame depth pass 4 (2026-12-10): the ending surfaces must not
// be skipped by a joining player's held buttons, corrupt transient
// state must fail closed instead of claiming the Domain awake or
// post-game unlocked, and Susano sparring rewards bank to leavers
// like every other regional victory.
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
  // 1. Epilogue: a slot joining/returning while holding Confirm or
  // Dodge must release first; mashing to join never advances or
  // skips a card unread (the debate depth 3 joiner rule).
  {
    FifthBowlEpilogue ep; ep.open();
    std::array<Input, 12> in{}; in[0].connected = true;
    ep.step(in, 1u);  // solo neutral tick; absent slots stay armed-safe
    in[1].connected = true; in[1].interact = true;  // joiner holding Confirm
    ep.step(in, 3u);
    require(ep.active && ep.card == 0, "joiner holding Confirm does not advance the epilogue");
    ep.step(in, 3u);
    require(ep.card == 0, "joiner still holding Confirm does not advance");
    in[1].interact = false; ep.step(in, 3u);  // release
    in[1].interact = true; ep.step(in, 3u);   // deliberate press
    require(ep.card == 1, "released-then-pressed Confirm advances one card");
    // Leave and return holding Dodge: no skip.
    in[1] = Input{}; ep.step(in, 1u);
    in[1].connected = true; in[1].dodge = true; ep.step(in, 3u);
    require(ep.active && ep.card == 1, "returning slot holding Dodge does not skip the epilogue");
    in[1].dodge = false; ep.step(in, 3u);
    in[1].dodge = true; ep.step(in, 3u);
    require(!ep.active, "released-then-pressed Dodge closes the epilogue");
  }
  // 2. Corrupt epilogue state fails closed: no card index outside
  // 0..3 renders the post-game card, counts never print negative,
  // and denominators come from the ledger totals.
  {
    FifthBowlEpilogue ep; ep.active = true; ep.card = -1;
    WorcesterLedger ledger{}; KaedamaState kaedama{};
    require(ep.currentText(makePartyView(1u, 0u), ledger, kaedama, 0).empty(),
            "negative epilogue card renders nothing");
    ep.card = 99;
    require(ep.currentText(makePartyView(1u, 0u), ledger, kaedama, 0).empty(),
            "oversize epilogue card renders nothing");
    require(ep.cardText(4, makePartyView(1u, 0u), ledger, kaedama, 0).empty(),
            "cardText past the last card is empty");
    ledger.seals = -3; ledger.wooBoxesFound = -2;
    const auto roll = ep.cardText(1, makePartyView(1u, 0u), ledger, kaedama, -5);
    require(has(roll, "Seals: 0/14"), "roll call clamps negative seals");
    require(has(roll, "WooBoxes: 0/"), "roll call clamps negative WooBoxes");
    require(has(roll, "Counter Regulars Fed: 0"), "roll call clamps negative regulars");
    require(!has(roll, "-"), "roll call prints no negative counts");
  }
  // 3. Convergence / Susano choice corrupt transient state: active
  // with no player is invalid and renders nothing (was a UB shift);
  // a beat index outside 0..6 never claims the Domain awake.
  {
    Convergence c; c.active = true; c.activePlayer = -1; c.step = 0; c.dialogueTicks = 10;
    require(!validConvergence(c), "active convergence with no player is invalid");
    require(c.text(1u).empty(), "active convergence with no player renders nothing");
    c.activePlayer = 12;
    require(!validConvergence(c), "active convergence player 12 is invalid");
    require(c.text(1u).empty(), "convergence player 12 renders nothing");
    require(std::string(Convergence::beatText(6)).find("LIMITLESS") != std::string::npos,
            "seventh bowl beat still names the unlock");
    require(std::string(Convergence::beatText(7)).empty(), "beat 7 renders nothing");
    require(std::string(Convergence::beatText(-1)).empty(), "beat -1 renders nothing");
    SusanoChoice sc; sc.active = true; sc.activePlayer = -1; sc.dialogueTicks = 10;
    require(!validSusanoChoice(sc), "active Susano choice with no player is invalid");
    require(sc.offerText(1u).empty(), "active Susano choice with no player renders nothing");
    sc.activePlayer = 12;
    require(!validSusanoChoice(sc), "active Susano choice player 12 is invalid");
    require(sc.offerText(1u).empty(), "Susano choice player 12 renders nothing");
    // Inactive state with no player stays valid (the resting shape).
    Convergence rest; SusanoChoice restChoice;
    require(validConvergence(rest), "resting convergence stays valid");
    require(validSusanoChoice(restChoice), "resting Susano choice stays valid");
  }
  // 4. Domain show slot derivation is bounded to the boss roster:
  // a corrupt index never stages a figure off-arena.
  {
    const auto last = domainShowSlot(kBossCount - 1);
    const auto over = domainShowSlot(kBossCount + 50);
    require(over.x == last.x && over.z == last.z, "oversize domain-show slot clamps to the last boss");
    const auto neg = domainShowSlot(-3);
    const auto first = domainShowSlot(0);
    require(neg.x == first.x && neg.z == first.z, "negative domain-show slot clamps to the first boss");
  }
  // 5. Susano sparring rewards bank to a participant who left
  // before the win, like regional sparring already does.
  {
    auto s = std::make_unique<Session>();
    s->setCompleteGameMode(true);
    s->setProgressionV2(true);
    s->opening.stage = OpeningStage::Fight;
    s->progress.openingVictory = true;
    s->world.enter(3u);
    s->world.area = AreaId::WorcesterCommon;
    completeCampaign(*s);
    s->convergence.complete = true;
    s->world.walkers[0] = {kConvergenceX, kConvergenceZ};
    s->world.walkers[1] = {kConvergenceX, kConvergenceZ};
    const int t0 = s->meal.diners[0].tickets;
    const int t1 = s->meal.diners[1].tickets;
    require(s->startOpenWorldRematch(BossId::SusanoChicken, 3u), "Susano sparring starts for two");
    s->regional->setBossHealth(0);
    std::array<Input, 12> in{}; in[0].connected = true;  // slot 1 left before the win
    for (int i = 0; i < 10 && s->regional.has_value(); ++i) s->step(in, 1u);
    require(!s->regional.has_value(), "Susano sparring victory resolves");
    require(s->meal.diners[0].tickets == t0 + 2, "present player paid Susano sparring tickets");
    require(s->meal.diners[1].tickets == t1 + 2, "leaver banked Susano sparring tickets");
  }
  std::cout << "endgame_depth4: " << checks << " checks passed\n";
  return 0;
}

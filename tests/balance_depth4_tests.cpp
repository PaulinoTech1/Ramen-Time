// Balance depth pass 4 (2026-12-10): re-measure after the merge wave
// that landed balance depth 3, the Rail Conductor lane fix (PR #199:
// departure lanes clamp to player arena bounds, wall-pinned players no
// longer escape every discharge), arena spawn/grab clearing, and the
// companion damage-cap reservation. Same evolved archetype instrument,
// base stats, startSuiteEncounter for Golden rematch and Susano.
// Probe grid in docs/balance-depth4-2026-12-10.md: 19 x party 1/4/12
// x 5 archetypes x 8 seeds = 2,280 fights, 1,804 wins / 476 wipes /
// 0 timeouts (depth 3: 1,802 / 478 / 0). This permanent suite re-runs
// the grid at 4 seeds (1,140 fights) and pins the structural results,
// including the Rail cells the lane fix was meant to move and the
// Susano solo cell. Golden rematch stays 0 wins at base stats: the
// recorded Boss call, no tuning in this batch; the pin locks the
// measured fact so any future tuning re-measures instead of drifting.
// Boss decision 2026-12-14 17:37 EST: accept all balance re-pins, no
// tuning. Golden rematch crew OFF re-measured 9/240, all Support
// (4P 3/16, 12P 6/16), else 0/208, after Collect +5. Report:
// balance-remeasure-2026-12-14.md.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include "archetype_policy.h"
#include "gameplay/boss_scaling.h"
namespace {
using namespace ramen;
using namespace archetype_test;
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "balance depth4 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
struct Result {
  int outcome{};  // 0 timeout, 1 win, 2 wipe, -1 refused
  int ticks{}, bossStart{};
};
Result runFight(BossId boss, Archetype kind, int party, std::uint32_t seed) {
  // Presence derives from party size (balance depth 5): the old
  // 1/4/12 ternary silently ran any other size as 12P.
  const unsigned presence = party == 12 ? 4095u : ((1u << party) - 1u);
  auto s = std::make_unique<Session>();
  s->setSoloOptions(false, false);
  skipToExploring(*s, presence);
  Result r;
  if (!s->startSuiteEncounter(boss, presence)) { r.outcome = -1; return r; }
  s->regionalCinematicDoneThisFight = true;
  std::array<Policy, 12> policies = {
      Policy(kind, seed), Policy(kind, seed + 1), Policy(kind, seed + 2),
      Policy(kind, seed + 3), Policy(kind, seed + 4), Policy(kind, seed + 5),
      Policy(kind, seed + 6), Policy(kind, seed + 7), Policy(kind, seed + 8),
      Policy(kind, seed + 9), Policy(kind, seed + 10), Policy(kind, seed + 11)};
  r.bossStart = s->regional->bossHealth();
  for (int t = 0; t < 28800; ++t) {
    Inputs in{};
    for (int i = 0; i < 12; ++i)
      if ((presence & (1u << i)) != 0)
        in[static_cast<std::size_t>(i)] =
            policies[static_cast<std::size_t>(i)].frame(*s, i, t);
    s->step(in, presence);
    ++r.ticks;
    if (!s->regional.has_value()) {
      const bool won =
          s->bossProgress.bosses[static_cast<std::size_t>(boss)].defeated ||
          s->bossProgress.susanoDefeated;
      r.outcome = won ? 1 : 2;
      break;
    }
    const auto& a = s->regional->arena();
    require(s->regional->bossHealth() >= 0, "boss health never negative");
    for (int i = 0; i < 12; ++i) {
      if ((presence & (1u << i)) == 0) continue;
      const auto& p = a.players[static_cast<std::size_t>(i)];
      require(std::isfinite(p.x) && std::isfinite(p.z) && p.health >= 0,
              "balance fighters stay finite and sane");
    }
  }
  return r;
}
}  // namespace
int main() {
  const std::array<BossId, 19> bosses = {
      BossId::KettleWarden, BossId::CensusHen, BossId::Glassbeak,
      BossId::RailConductor, BossId::BrineMatriarch, BossId::ChalkComb,
      BossId::LatticeBantam, BossId::BlizzardBroody, BossId::OrchardHen,
      BossId::ChimneyRooster, BossId::Bellringer, BossId::ArchivistChick,
      BossId::BrothBroker, BossId::LanternFowl, BossId::ChashuEmperor,
      BossId::TonkotsuTitan, BossId::TruffleTyrant, BossId::GoldenChicken,
      BossId::SusanoChicken};
  const std::array<Archetype, 5> kinds = {
      Archetype::Aggressive, Archetype::Passive, Archetype::Support,
      Archetype::Defensive, Archetype::Stochastic};
  int fights = 0, timeouts = 0, goldenWins = 0;
  int goldenWinsByKind[5] = {};
  int wins[3][5] = {};
  int winsByBossParty[19][3] = {};
  int aggWinsByBossParty[19][3] = {};
  for (int bi = 0; bi < 19; ++bi)
    for (int pi = 0; pi < 3; ++pi) {
      const int party = pi == 0 ? 1 : (pi == 1 ? 4 : 12);
      for (int ki = 0; ki < 5; ++ki)
        for (int sd = 0; sd < 4; ++sd) {
          const auto r = runFight(bosses[static_cast<std::size_t>(bi)],
                                  kinds[static_cast<std::size_t>(ki)], party,
                                  1000u + static_cast<std::uint32_t>(sd) * 7919u);
          ++fights;
          require(r.outcome >= 0, "every boss fight starts via suite path");
          require(r.bossStart ==
                      scalingHealthFor(encounterScaling(bosses[static_cast<std::size_t>(bi)]), party),
                  "fight HP matches scaling table for all 19 bosses");
          if (r.outcome == 0) ++timeouts;
          if (r.outcome == 1) {
            ++wins[pi][ki];
            ++winsByBossParty[bi][pi];
            if (ki == 0) {
              ++aggWinsByBossParty[bi][pi];
              if (party == 12)
                require(r.ticks >= 300 && r.ticks <= 7200,
                        "12P aggressive TTK inside 5s..120s band");
            }
            if (bosses[static_cast<std::size_t>(bi)] == BossId::GoldenChicken) {
              ++goldenWins;
              ++goldenWinsByKind[ki];
            }
          }
        }
    }
  require(fights == 1140, "grid denominator 19x3x5x4");
  require(timeouts == 0, "no balance fight times out (no soft-lock)");
  // Every boss except the recorded Golden outlier is winnable at full
  // party by some archetype at base stats.
  for (int bi = 0; bi < 19; ++bi) {
    if (bosses[static_cast<std::size_t>(bi)] == BossId::GoldenChicken) continue;
    require(winsByBossParty[bi][2] > 0,
            "every non-Golden boss winnable at 12 players");
  }
  // Golden rematch outlier: Boss-accepted re-pin 2026-12-14
  // (Collect +5 only) was 2 wins in this 4-seed subset, Support-only.
  // Superseded in the union by the Grok/Boss 5-egg decision
  // 2026-12-13 (RT-10, unconditional 5-egg stacks incl. passive
  // regional pickup, no boss-side compensation): Grok-branch
  // re-measurement is 7 wins of 60 in this grid. Adopted as the
  // measured pin; per-kind breakdown printed for the record.
  // No tuning.
  std::cout << "goldenWins 4-seed subset " << goldenWins << " byKind";
  for (int k = 0; k < 5; ++k) std::cout << " " << goldenWinsByKind[k];
  std::cout << "\n";
  require(goldenWins == 7,
          "Golden rematch cell re-measured for 5-egg stacks (was 2 Support-only)");
  // Susano is endgame but reachable: aggressive wins at 4P and 12P.
  require(aggWinsByBossParty[18][1] == 4 && aggWinsByBossParty[18][2] == 4,
          "Susano aggressive wins at 4 and 12 players");
  // Depth 4 cells: Susano solo aggressive is 4/8 in the probe (was
  // 1/8 at depth 3); at least one of these 4 seeds wins. Rail after
  // the lane fix: aggressive solo 7/8, passive solo 5/8 in the probe
  // (was 8/8 and 6/8); passive still wins sometimes, never always.
  require(aggWinsByBossParty[18][0] >= 1,
          "Susano aggressive solo winnable at base stats");
  require(aggWinsByBossParty[3][0] >= 3,
          "RailConductor aggressive solo mostly wins after lane fix");
  require(winsByBossParty[3][0] > aggWinsByBossParty[3][0],
          "RailConductor solo winnable by non-aggressive archetypes too");
  // At 4P and 12P aggressive wins every non-Golden fight in the probe
  // (144/152 each, losses all Golden); pin the 4-seed subset exactly.
  require(wins[1][0] == 72 && wins[2][0] == 72,
          "aggressive 4P and 12P lose only to Golden");
  // No aggressive party-size inversion per boss (the Tonkotsu 4P
  // inversion from depth 2 does not reproduce on the evolved policy).
  for (int bi = 0; bi < 19; ++bi)
    require(aggWinsByBossParty[bi][0] <= aggWinsByBossParty[bi][1] &&
                aggWinsByBossParty[bi][1] <= aggWinsByBossParty[bi][2],
            "aggressive wins never invert with party size");
  // Passive solo does not trivialize: 5 wins of 152 in the probe,
  // all RailConductor, against 123 aggressive.
  require(wins[0][1] * 4 < wins[0][0], "passive solo far below aggressive solo");
  require(wins[2][0] >= wins[1][0] && wins[1][0] >= wins[0][0],
          "aggressive wins monotonic in party size");
  std::cout << "balance_depth4 tests: " << checks << " checks passed; "
            << "wins solo/4P/12P aggressive " << wins[0][0] << "/" << wins[1][0]
            << "/" << wins[2][0] << " of 76, passive " << wins[0][1] << "/"
            << wins[1][1] << "/" << wins[2][1] << " of 76\n";
  return 0;
}

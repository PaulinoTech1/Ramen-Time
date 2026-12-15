// Balance depth pass 3 (2026-12-10): all 19 bosses measured with the
// evolved zone-reading, charge-throwing, revive-channeling archetype
// instrument. Balance depth 2 measured 17 regional bosses with the
// pre-union policy and its doc says re-measure before quoting; this
// suite is that re-measure, extended to the Golden rematch and Susano
// through startSuiteEncounter (same construction as the campaign
// starters, no campaign guards). Probe grid in
// docs/balance-depth3-2026-12-10.md: 19 x party 1/4/12 x 5 archetypes
// x 8 seeds = 2,280 fights, 1,802 wins / 478 wipes / 0 timeouts. This
// permanent suite re-runs the grid at 2 seeds (570 fights) and pins
// the structural results.
//
// Instrument limits: base stats, no builds, levels, soy, mastery, or
// Domain. A real party reaching the Golden rematch or Susano carries
// all of those, so endgame cells measure the instrument floor, not
// shipped difficulty. The Golden rematch outlier (0 wins in 120 probe
// fights at every party size and archetype) stays recorded for Boss;
// no boss numbers change in this batch. The pin below locks the
// measured fact so any future tuning re-measures instead of drifting.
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
    std::cerr << "balance depth3 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
struct Result {
  int outcome{};  // 0 timeout, 1 win, 2 wipe, -1 refused
  int ticks{}, bossStart{};
};
Result runFight(BossId boss, Archetype kind, int party, std::uint32_t seed) {
  const unsigned presence = party == 1 ? 1u : (party == 4 ? 15u : 4095u);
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
  int wins[3][5] = {};
  int winsByBossParty[19][3] = {};
  int aggWinsByBossParty[19][3] = {};
  for (int bi = 0; bi < 19; ++bi)
    for (int pi = 0; pi < 3; ++pi) {
      const int party = pi == 0 ? 1 : (pi == 1 ? 4 : 12);
      for (int ki = 0; ki < 5; ++ki)
        for (int sd = 0; sd < 2; ++sd) {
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
            if (bosses[static_cast<std::size_t>(bi)] == BossId::GoldenChicken)
              ++goldenWins;
          }
        }
    }
  require(fights == 570, "grid denominator 19x3x5x2");
  require(timeouts == 0, "no balance fight times out (no soft-lock)");
  // Every boss except the recorded Golden outlier is winnable at full
  // party by some archetype at base stats.
  for (int bi = 0; bi < 19; ++bi) {
    if (bosses[static_cast<std::size_t>(bi)] == BossId::GoldenChicken) continue;
    require(winsByBossParty[bi][2] > 0,
            "every non-Golden boss winnable at 12 players");
  }
  // Golden rematch outlier, recorded for Boss (0/120 in the 8-seed
  // probe). If tuning ever moves this, re-measure the doc table.
  // Boss decision 2026-12-13: 5-egg stacks stay and fights are easier (no
  // boss-side compensation). The Golden rematch cell moved 0 -> 3 wins in this
  // 2-seed grid; re-measured, not tuned.
  require(goldenWins == 3, "Golden rematch cell re-measured for 5-egg stacks (was 0)");
  // Susano is endgame but reachable: aggressive wins at 4P and 12P.
  require(aggWinsByBossParty[18][1] == 2 && aggWinsByBossParty[18][2] == 2,
          "Susano aggressive wins at 4 and 12 players");
  // No aggressive party-size inversion per boss (the Tonkotsu 4P
  // inversion from depth 2 does not reproduce on the evolved policy).
  for (int bi = 0; bi < 19; ++bi)
    require(aggWinsByBossParty[bi][0] <= aggWinsByBossParty[bi][1] &&
                aggWinsByBossParty[bi][1] <= aggWinsByBossParty[bi][2],
            "aggressive wins never invert with party size");
  // Passive solo does not trivialize: 1 win of 38 in this grid
  // (RailConductor), against 29 aggressive.
  require(wins[0][1] * 4 < wins[0][0], "passive solo far below aggressive solo");
  require(wins[2][0] >= wins[1][0] && wins[1][0] >= wins[0][0],
          "aggressive wins monotonic in party size");
  std::cout << "balance_depth3 tests: " << checks << " checks passed; "
            << "wins solo/4P/12P aggressive " << wins[0][0] << "/" << wins[1][0]
            << "/" << wins[2][0] << " of 38, passive " << wins[0][1] << "/"
            << wins[1][1] << "/" << wins[2][1] << " of 38\n";
  return 0;
}

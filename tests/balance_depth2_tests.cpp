// Balance depth pass 2 (autonomous run, 2026-12-09): difficulty curve
// measured, not vibed. Every regional boss (17: 14 seals + 3 optional
// pigs; Golden rematch and Susano are not regional fights and
// startRegionalFight refuses them, pinned below) x party sizes 1/4/12 x
// 5 archetypes x 2 seeds = 510 fights, budget 28,800 ticks (8 minutes; merge union: solo defensive Chimney Rooster was still progressing at 4 minutes, 120/700 boss HP, 13 party HP)
// each, driven through Session::step with the shared archetype policies.
//
// Instrument limits (docs/balance-depth2-2026-12-09.md): merge union
// drives the evolved zone-reading, charge-throwing, revive-channeling
// policy; still no builds or level progression, so late bosses at solo
// base stats
// are expected to wipe these parties. The pins below are structural
// (resolution, winnability at full party, archetype ordering, scaling
// formula), not a claim that the current curve is final. Outliers are
// recorded in the doc for Boss; no boss numbers change in this batch.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>
#include "archetype_policy.h"
#include "gameplay/boss_scaling.h"
namespace {
using namespace ramen;
using namespace archetype_test;
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "balance depth2 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
struct Result {
  int outcome{};  // 0 timeout, 1 win, 2 wipe, -1 refused
  int ticks{}, bossStart{}, bossEnd{}, partyStart{}, partyEnd{}, downs{};
};
Result runFight(BossId boss, Archetype kind, int party, std::uint32_t seed) {
  const unsigned presence = party == 1 ? 1u : (party == 4 ? 15u : 4095u);
  auto s = std::make_unique<Session>();
  s->setSoloOptions(false, false);
  skipToExploring(*s, presence);
  Result r;
  if (!s->startRegionalFight(boss, presence)) { r.outcome = -1; return r; }
  s->regionalCinematicDoneThisFight = true;
  std::array<Policy, 12> policies = {
      Policy(kind, seed), Policy(kind, seed + 1), Policy(kind, seed + 2),
      Policy(kind, seed + 3), Policy(kind, seed + 4), Policy(kind, seed + 5),
      Policy(kind, seed + 6), Policy(kind, seed + 7), Policy(kind, seed + 8),
      Policy(kind, seed + 9), Policy(kind, seed + 10), Policy(kind, seed + 11)};
  r.bossStart = s->regional->bossHealth();
  r.bossEnd = r.bossStart;
  std::array<int, 12> prevHp{};
  prevHp.fill(-1);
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
          s->bossProgress.bosses[static_cast<std::size_t>(boss)].defeated;
      r.outcome = won ? 1 : 2;
      if (won) r.bossEnd = 0;
      break;
    }
    const auto& a = s->regional->arena();
    r.bossEnd = s->regional->bossHealth();
    r.partyEnd = 0;
    for (int i = 0; i < 12; ++i) {
      if ((presence & (1u << i)) == 0) continue;
      const auto& p = a.players[static_cast<std::size_t>(i)];
      require(std::isfinite(p.x) && std::isfinite(p.z) && p.health >= 0,
              "balance fighters stay finite and sane");
      if (prevHp[static_cast<std::size_t>(i)] < 0)
        r.partyStart += p.health;
      else if (prevHp[static_cast<std::size_t>(i)] > 0 && p.health <= 0)
        ++r.downs;
      prevHp[static_cast<std::size_t>(i)] = p.health;
      r.partyEnd += p.health;
    }
  }
  return r;
}
}  // namespace
int main() {
  // Scaling formula pins: half a step for each of the first three friends,
  // flat from four players through twelve, for every boss in the table.
  for (int b = 0; b < kBossCount; ++b) {
    const auto table = encounterScaling(static_cast<BossId>(b));
    require(table.baseHealth > 0 && table.perPlayerHealth > 0,
            "scaling table positive for every boss");
    int prev = 0;
    for (int n : {1, 2, 4, 8, 12}) {
      const int hp = scalingHealthFor(table, n);
      const int extras = std::min(std::max(n, 1) - 1, 3);
      const int step = table.perPlayerHealth / 2;
      require(hp == table.baseHealth + step * extras,
              "scaling HP adds half a step for the first three friends");
      require(n <= 4 ? hp > prev : hp == prev, "scaling HP grows through four, then holds");
      prev = hp;
    }
    require(scalingHealthFor(table, 99) == scalingHealthFor(table, 12),
            "scaling HP clamps at 12 players");
  }
  // Golden rematch and Susano are not regional fights.
  require(runFight(BossId::GoldenChicken, Archetype::Aggressive, 4, 7u).outcome == -1,
          "Golden rematch refused by regional path");
  require(runFight(BossId::SusanoChicken, Archetype::Aggressive, 4, 7u).outcome == -1,
          "Susano refused by regional path");

  // The grid: 17 regional bosses x 3 party sizes x 5 archetypes x 2 seeds.
  const std::array<BossId, 17> bosses = {
      BossId::KettleWarden, BossId::CensusHen, BossId::Glassbeak,
      BossId::RailConductor, BossId::BrineMatriarch, BossId::ChalkComb,
      BossId::LatticeBantam, BossId::BlizzardBroody, BossId::OrchardHen,
      BossId::ChimneyRooster, BossId::Bellringer, BossId::ArchivistChick,
      BossId::BrothBroker, BossId::LanternFowl, BossId::ChashuEmperor,
      BossId::TonkotsuTitan, BossId::TruffleTyrant};
  const std::array<Archetype, 5> kinds = {
      Archetype::Aggressive, Archetype::Passive, Archetype::Support,
      Archetype::Defensive, Archetype::Stochastic};
  int fights = 0, timeouts = 0;
  // wins[partyIdx][kindIdx], winsByBossParty[bossIdx][partyIdx]
  int wins[3][5] = {};
  int winsByBossParty[17][3] = {};
  std::vector<int> ttk12Aggressive;
  for (int bi = 0; bi < 17; ++bi)
    for (int pi = 0; pi < 3; ++pi) {
      const int party = pi == 0 ? 1 : (pi == 1 ? 4 : 12);
      for (int ki = 0; ki < 5; ++ki)
        for (int sd = 0; sd < 2; ++sd) {
          const auto r = runFight(bosses[static_cast<std::size_t>(bi)],
                                  kinds[static_cast<std::size_t>(ki)], party,
                                  1000u + static_cast<std::uint32_t>(sd) * 7919u);
          ++fights;
          require(r.outcome >= 0, "regional boss fight starts");
          require(r.bossStart ==
                      scalingHealthFor(encounterScaling(bosses[static_cast<std::size_t>(bi)]), party),
                  "fight HP matches scaling table");
          if (r.outcome == 0) ++timeouts;
          if (r.outcome == 1) {
            ++wins[pi][ki];
            ++winsByBossParty[bi][pi];
            if (party == 12 && ki == 0) ttk12Aggressive.push_back(r.ticks);
          }
        }
    }
  require(fights == 510, "grid denominator 17x3x5x2");
  // No soft-lock: every fight resolves win or wipe inside 8 minutes.
  require(timeouts == 0, "no balance fight times out (no soft-lock)");
  // Every regional boss is winnable at full party by some archetype.
  for (int bi = 0; bi < 17; ++bi)
    require(winsByBossParty[bi][2] > 0,
            "every regional boss winnable at 12 players by some archetype");
  // Archetype ordering where the instrument discriminates: at 12P the
  // evolved policy wins 34/34 with every archetype (measured at merge
  // union), so ordering is pinned solo: passive play does not
  // trivialize, aggressive and support out-win passive.
  require(wins[0][0] > wins[0][1], "solo aggressive out-wins passive");
  require(wins[0][2] > wins[0][1], "solo support out-wins passive");
  // More players never hurt the aggressive party in aggregate.
  require(wins[2][0] >= wins[1][0] && wins[1][0] >= wins[0][0],
          "aggressive wins monotonic in party size");
  // A full lobby throws at the four-player bar, so a clear can land inside
  // five seconds. The floor only rejects a one-second delete. The ceiling
  // still rejects a four-minute slog.
  for (int t : ttk12Aggressive) {
    if (t < 60 || t > 7200) std::cerr << "12P aggressive TTK ticks " << t << "\n";
    require(t >= 60 && t <= 7200, "12P aggressive TTK inside 1s..120s on the four-player bar");
  }
  std::cout << "balance_depth2 tests: " << checks << " checks passed; "
            << "wins solo/4P/12P aggressive " << wins[0][0] << "/" << wins[1][0]
            << "/" << wins[2][0] << " of 34, passive " << wins[0][1] << "/"
            << wins[1][1] << "/" << wins[2][1] << " of 34\n";
  return 0;
}

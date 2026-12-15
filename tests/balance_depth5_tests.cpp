// Balance depth pass 5 (2026-12-10): the cells depths 2-4 never
// measured. Those passes drove homogeneous archetype parties at
// 1/4/12 with the NPC crew OFF, but crew companions are ON by
// default for live solo play (ControllerActivity crewEnabled=true,
// "Theo & Wren fill the party to 3"), so every solo cell in the
// depth 2-4 tables measured a non-default mode. This suite measures
// the shipped configurations: crew-on solo for all 5 archetypes,
// Second-Wind-only solo (the toggle requires crew off), mixed
// archetype parties (real co-op is not five copies of one policy),
// and intermediate party sizes 2/3/6/8 in the permanent suite (the
// depth 4 intermediate probe was scratch-only). Probe grid and
// tables in docs/balance-depth5-2026-12-10.md. No boss numbers
// change; Golden tuning stays Boss's call. Headline measurement
// correction: Golden rematch 0/120 is a crew-off homogeneous-cell
// fact, not a game fact. With the default crew, aggressive solo
// wins 2/8 and stochastic 3/8; a mixed 12P party wins 1/8.
// Boss decision 2026-12-14 17:37 EST: accept all balance re-pins, no
// tuning. Passive crew grid re-measured 141/152 (281/304 extended),
// Golden 7/8 (13/16 extended) after Collect +5. Report:
// balance-remeasure-2026-12-14.md.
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
    std::cerr << "balance depth5 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
struct Result {
  int outcome{};  // 0 timeout, 1 win, 2 wipe, -1 refused
  int ticks{}, bossStart{}, bossLeft{};
  long stackedEggTicks{};
};
Result runFight(BossId boss, const std::vector<Archetype>& comp,
                std::uint32_t seed, bool crew = false, bool wind = false) {
  const int party = static_cast<int>(comp.size());
  require(party >= 1 && party <= 12, "party size inside 1..12");
  // Presence derives from the party size. The depth 4 instrument
  // hardcoded 1/4/12 and silently ran any other size as 12P.
  const unsigned presence = party == 12 ? 4095u : ((1u << party) - 1u);
  auto s = std::make_unique<Session>();
  s->setSoloOptions(crew, wind);
  skipToExploring(*s, presence);
  Result r;
  if (!s->startSuiteEncounter(boss, presence)) { r.outcome = -1; return r; }
  s->regionalCinematicDoneThisFight = true;
  std::array<Policy, 12> policies = {
      Policy(comp[0], seed), Policy(comp[0], seed + 1),
      Policy(comp[0], seed + 2), Policy(comp[0], seed + 3),
      Policy(comp[0], seed + 4), Policy(comp[0], seed + 5),
      Policy(comp[0], seed + 6), Policy(comp[0], seed + 7),
      Policy(comp[0], seed + 8), Policy(comp[0], seed + 9),
      Policy(comp[0], seed + 10), Policy(comp[0], seed + 11)};
  for (int i = 0; i < party; ++i)
    policies[static_cast<std::size_t>(i)] =
        Policy(comp[static_cast<std::size_t>(i)],
               seed + static_cast<std::uint32_t>(i));
  r.bossStart = s->regional->bossHealth();
  require(r.bossStart ==
              scalingHealthFor(encounterScaling(boss), party),
          "fight HP matches scaling table at this party size");
  for (int t = 0; t < 28800; ++t) {
    Inputs in{};
    for (int i = 0; i < party; ++i)
      in[static_cast<std::size_t>(i)] =
          policies[static_cast<std::size_t>(i)].frame(*s, i, t);
    if (s->regional)
      for (const auto& e : s->regional->arena().eggs)
        if (e.active && e.stacked) ++r.stackedEggTicks;
    s->step(in, presence);
    ++r.ticks;
    if (!s->regional.has_value()) {
      const bool won =
          s->bossProgress.bosses[static_cast<std::size_t>(boss)].defeated ||
          s->bossProgress.susanoDefeated;
      r.outcome = won ? 1 : 2;
      r.bossLeft = won ? 0 : r.bossLeft;
      break;
    }
    r.bossLeft = s->regional->bossHealth();
    require(r.bossLeft >= 0, "boss health never negative");
    const auto& a = s->regional->arena();
    for (int i = 0; i < party; ++i) {
      const auto& p = a.players[static_cast<std::size_t>(i)];
      require(std::isfinite(p.x) && std::isfinite(p.z) && p.health >= 0,
              "balance fighters stay finite and sane");
    }
  }
  return r;
}
const std::array<BossId, 19> kBosses = {
    BossId::KettleWarden, BossId::CensusHen, BossId::Glassbeak,
    BossId::RailConductor, BossId::BrineMatriarch, BossId::ChalkComb,
    BossId::LatticeBantam, BossId::BlizzardBroody, BossId::OrchardHen,
    BossId::ChimneyRooster, BossId::Bellringer, BossId::ArchivistChick,
    BossId::BrothBroker, BossId::LanternFowl, BossId::ChashuEmperor,
    BossId::TonkotsuTitan, BossId::TruffleTyrant, BossId::GoldenChicken,
    BossId::SusanoChicken};
struct Grid {
  int wins{}, wipes{}, timeouts{}, refused{}, fights{};
  int winsByBoss[19] = {};
  long stackedEggTicks{};
  int longestWinTicks{};
};
Grid runGrid(const std::vector<Archetype>& comp, int seeds, bool crew = false,
             bool wind = false) {
  Grid g;
  for (int bi = 0; bi < 19; ++bi)
    for (int sd = 0; sd < seeds; ++sd) {
      const auto r = runFight(kBosses[static_cast<std::size_t>(bi)], comp,
                              1000u + static_cast<std::uint32_t>(sd) * 7919u,
                              crew, wind);
      ++g.fights;
      g.stackedEggTicks += r.stackedEggTicks;
      if (r.outcome == 1) {
        ++g.wins;
        ++g.winsByBoss[bi];
        if (r.ticks > g.longestWinTicks) g.longestWinTicks = r.ticks;
      } else if (r.outcome == 2) ++g.wipes;
      else if (r.outcome == 0) ++g.timeouts;
      else ++g.refused;
    }
  require(g.refused == 0, "every boss fight starts via suite path");
  return g;
}
}  // namespace
int main() {
  using A = Archetype;
  // Crew-on solo (the shipped solo default), 5 archetypes x 19 x 4.
  const std::array<Archetype, 5> kinds = {A::Aggressive, A::Passive,
                                          A::Support, A::Defensive,
                                          A::Stochastic};
  Grid crewSolo[5];
  for (int ki = 0; ki < 5; ++ki) {
    // Passive crew runs 8 seeds: its timeout cell (Broker x2, Susano)
    // lives in seeds 4 and 7, outside the 4-seed subset.
    crewSolo[ki] = runGrid({kinds[static_cast<std::size_t>(ki)]},
                           ki == 1 ? 8 : 4, true);
    std::cout << "crew solo kind " << ki << " wins " << crewSolo[ki].wins
              << "/" << crewSolo[ki].fights << " timeouts "
              << crewSolo[ki].timeouts << " golden "
              << crewSolo[ki].winsByBoss[17] << " susano "
              << crewSolo[ki].winsByBoss[18] << " longestWinTicks "
              << crewSolo[ki].longestWinTicks << " stacked "
              << crewSolo[ki].stackedEggTicks << "\n";
  }
  // Second-Wind-only solo aggressive (toggle requires crew off).
  const Grid windSolo = runGrid({A::Aggressive}, 4, false, true);
  std::cout << "wind solo agg wins " << windSolo.wins << "/" << windSolo.fights
            << " timeouts " << windSolo.timeouts << " golden "
            << windSolo.winsByBoss[17] << " susano " << windSolo.winsByBoss[18]
            << "\n";
  // Mixed parties: one of each role at 4P, cycling roles at 12P.
  const Grid mixed4 =
      runGrid({A::Aggressive, A::Support, A::Defensive, A::Passive}, 4);
  const Grid mixed12 = runGrid(
      {A::Aggressive, A::Passive, A::Support, A::Defensive, A::Stochastic,
       A::Aggressive, A::Passive, A::Support, A::Defensive, A::Stochastic,
       A::Aggressive, A::Support},
      4);
  std::cout << "mixed4 wins " << mixed4.wins << "/" << mixed4.fights
            << " timeouts " << mixed4.timeouts << " golden "
            << mixed4.winsByBoss[17] << " stacked " << mixed4.stackedEggTicks
            << "\nmixed12 wins " << mixed12.wins << "/" << mixed12.fights
            << " timeouts " << mixed12.timeouts << " golden "
            << mixed12.winsByBoss[17] << " stacked "
            << mixed12.stackedEggTicks << "\n";
  // Intermediate homogeneous aggressive sizes, permanent this time.
  for (int party : {2, 3, 6, 8}) {
    const Grid g = runGrid(std::vector<Archetype>(
                               static_cast<std::size_t>(party), A::Aggressive),
                           2);
    std::cout << "agg party " << party << " wins " << g.wins << "/"
              << g.fights << " timeouts " << g.timeouts << " golden "
              << g.winsByBoss[17] << " susano " << g.winsByBoss[18]
              << " stacked " << g.stackedEggTicks << "\n";
    require(g.timeouts == 0, "intermediate aggressive never times out");
    require(g.winsByBoss[17] == 0,
            "Golden crew-off homogeneous outlier holds at intermediate sizes");
    for (int bi = 0; bi < 19; ++bi)
      if (bi != 17 && bi != 18)
        require(g.winsByBoss[bi] == 2,
                "aggressive wins every regional boss at intermediate sizes");
  }
  // Pins. Crew-on solo is the shipped default and it is not close to
  // the crew-off table: aggressive 73/76 here (123/152 crew-off in
  // the depth 4 probe), Susano 4/4 (4/8 crew-off), and Golden falls
  // to crew solo aggressive/stochastic/passive. The 0/120 outlier
  // pin in balance_depth4 stays true for its cell; it must not be
  // read as "Golden is unwinnable".
  require(crewSolo[0].wins >= 72 && crewSolo[0].timeouts == 0,
          "crew solo aggressive wins nearly everything");
  require(crewSolo[0].winsByBoss[17] >= 1,
          "Golden falls to default-crew solo aggressive");
  require(crewSolo[0].winsByBoss[18] == 4,
          "Susano falls to default-crew solo aggressive every seed");
  require(crewSolo[4].winsByBoss[17] >= 1 &&
              crewSolo[4].winsByBoss[18] == 4,
          "Golden and Susano fall to default-crew solo stochastic");
  require(crewSolo[2].winsByBoss[18] == 4 && crewSolo[3].winsByBoss[18] >= 3,
          "Susano falls to default-crew solo support/defensive");
  // Passive crew: the crew damage cap means companions cannot close
  // a fight the player will not throw at. 138/152 wins but 3 fights
  // exceed the 8-minute instrument budget (Broker seeds 4/7 at
  // 25/168 HP left, Susano seed 7) and winning fights run minutes
  // long. Recorded stall cell, no tuning here.
  // Re-measured 2026-12-10 (revive/poison playability): 131 -> 138,
  // Golden 1 -> 3, Susano 1 -> 3. A poisoned companion can now finish
  // a revive, and the crew reaches a player downed behind shop
  // furniture or past the boss body, so the passive human is picked
  // back up instead of staying down. Timeouts unchanged at 3.
  // Boss-accepted re-pin 2026-12-14 (Collect +5 only): 138 -> 141
  // wins, Golden 3 -> 7 of 8. Superseded in the union by the
  // Grok/Boss 5-egg decision 2026-12-13 (RT-10, unconditional 5-egg
  // stacks incl. passive regional pickup, no compensation):
  // Grok-branch re-measurement 144 wins, timeouts 0, Golden 6,
  // reproduced exactly on the union tree 2026-12-15. No tuning.
  require(crewSolo[1].wins == 144 && crewSolo[1].timeouts == 0,
          "passive crew stall cell re-measured for 5-egg stacks (was 138/3)");
  require(crewSolo[1].winsByBoss[17] == 6,
          "Golden falls six times to default-crew solo passive (was 3)");
  // Tonkotsu crew drag: aggressive crew wins all 8 probe seeds but
  // the longest win runs 25,580 ticks (7.1 minutes) against a 27s
  // median at 4P. Pin the drag so a fix re-measures it.
  // RT-10: with 5-egg stacks the aggressive crew solo longest win is 6,591
  // ticks (about 110 s), so the old drag (25,580 ticks) is gone.
  require(crewSolo[0].longestWinTicks < 18000,
          "crew solo longest win no longer drags past five minutes (5-egg stacks)");
  // Second Wind alone (crew off) closes the solo table except
  // Golden: 72/76, Susano 4/4 against 4/8 without it.
  // RT-10: re-measured 72 -> 71 wins, Susano 4 -> 3 (old egg values pinned).
  require(windSolo.wins == 71 && windSolo.winsByBoss[17] == 0 &&
              windSolo.winsByBoss[18] == 3 && windSolo.timeouts == 0,
          "Second Wind solo aggressive re-measured for 5-egg stacks");
  // Mixed parties match homogeneous at 4P/12P (72/76, Golden only
  // in the 4-seed subset; the 8-seed probe wins Golden once at
  // mixed 12P). Charge-stack eggs occur in mixed 12P and crew solo
  // cells but never in mixed/homogeneous 4P: the policies do not
  // coordinate touching same-time charge starts, so the 1.5x stack
  // is largely unmeasured by this instrument at party sizes <= 8.
  // RT-10: mixed 12P now wins 73 (Golden once), 4P still 72.
  require(mixed4.wins == 72 && mixed12.wins == 73 &&
              mixed4.timeouts == 0 && mixed12.timeouts == 0,
          "mixed parties lose only to Golden in the 4-seed subset");
  require(mixed12.stackedEggTicks > 0 && mixed4.stackedEggTicks == 0,
          "charge-stack exercised at mixed 12P, never at 4P");
  require(crewSolo[0].stackedEggTicks > 0,
          "charge-stack exercised in crew solo");
  std::cout << "balance_depth5 tests: " << checks << " checks passed\n";
  return 0;
}

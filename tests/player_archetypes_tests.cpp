// Emulated-controller player archetypes (Boss direction 2026-12-09):
// tests should sit closer to human gameplay. Each archetype is a policy
// that only ever produces Input frames, the same frames a pad produces,
// fed through Session::step. No state poking after setup: policies read
// what a player sees (positions, health, boss state) and decide at a
// human reaction cadence (a fresh decision every 5 ticks, held between),
// with aim error and, for the stochastic archetype, seeded timing jitter
// that reproduces exactly from its seed.
//
// Archetypes: aggressive (closes, attacks on cooldown, takes trades),
// passive (hangs back, minimal input), support (positions near the
// weakest ally, collects, throws to cover), defensive (guards and dodges
// telegraphs, retreats at low HP), stochastic (seeded human-like noise).
#include "archetype_policy.h"
namespace {
using namespace ramen;
using namespace archetype_test;
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "player archetypes assertion failed: " << what << "\n";
    std::exit(1);
  }
}
struct FightResult {
  int bossHpStart{}, bossHpEnd{}, partyHpEnd{}, ticksRun{};
  bool resolved{};  // fight ended (win or wipe) inside the budget
  bool anyGuardBlock{};
};
FightResult runFight(BossId boss, const std::array<Archetype, 12>& kinds,
                     unsigned presence, int budget, std::uint32_t seed) {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(false, false);
  skipToExploring(*s, presence);
  require(s->startRegionalFight(boss, presence), "archetype fight starts");
  s->regionalCinematicDoneThisFight = true;
  std::array<Policy, 12> policies = {
      Policy(kinds[0], seed), Policy(kinds[1], seed + 1), Policy(kinds[2], seed + 2),
      Policy(kinds[3], seed + 3), Policy(kinds[4], seed + 4), Policy(kinds[5], seed + 5),
      Policy(kinds[6], seed + 6), Policy(kinds[7], seed + 7), Policy(kinds[8], seed + 8),
      Policy(kinds[9], seed + 9), Policy(kinds[10], seed + 10), Policy(kinds[11], seed + 11)};
  FightResult r;
  r.bossHpStart = s->regional->bossHealth();
  r.bossHpEnd = r.bossHpStart;
  for (int t = 0; t < budget; ++t) {
    Inputs in{};
    for (int i = 0; i < 12; ++i)
      if ((presence & (1u << i)) != 0)
        in[static_cast<std::size_t>(i)] = policies[static_cast<std::size_t>(i)].frame(*s, i, t);
    s->step(in, presence);
    ++r.ticksRun;
    require(s->lastPresenceMask == (presence & 4095u),
            "presence accounting holds under archetype play");
    if (!s->regional.has_value()) { r.resolved = true; r.bossHpEnd = 0; break; }
    const auto& a = s->regional->arena();
    r.bossHpEnd = s->regional->bossHealth();
    r.partyHpEnd = 0;
    for (int i = 0; i < 12; ++i) {
      const auto& p = a.players[static_cast<std::size_t>(i)];
      require(std::isfinite(p.x) && std::isfinite(p.z), "archetype players stay finite");
      require(p.health >= 0 && p.inventory >= 0, "archetype health/inventory stay sane");
      if ((presence & (1u << i)) != 0) r.partyHpEnd += p.health;
      if (a.guardBlocks[static_cast<std::size_t>(i)] > 0) r.anyGuardBlock = true;
    }
    require(r.bossHpEnd >= 0, "boss health never negative under archetype play");
  }
  return r;
}
std::array<Archetype, 12> allOf(Archetype k) {
  std::array<Archetype, 12> a{}; a.fill(k); return a;
}
}  // namespace
int main() {
  // Aggressive party of 4: closes and trades; boss takes real damage.
  {
    const auto r = runFight(BossId::KettleWarden, allOf(Archetype::Aggressive), 15u, 3600, 11u);
    require(r.bossHpEnd < r.bossHpStart, "aggressive party damages the boss");
    require(r.resolved || r.bossHpEnd < r.bossHpStart / 2,
            "aggressive party makes fight-ending progress, no soft-lock");
  }
  // Passive solo: hangs back; the fight does not soft-lock and the
  // passive player deals strictly less damage than aggressive solo.
  {
    const auto passive = runFight(BossId::Glassbeak, allOf(Archetype::Passive), 1u, 1800, 22u);
    const auto aggressive = runFight(BossId::Glassbeak, allOf(Archetype::Aggressive), 1u, 1800, 22u);
    require(aggressive.bossHpEnd < passive.bossHpEnd,
            "aggressive solo out-damages passive solo");
  }
  // Defensive party: guards telegraphs; takes the fight without a
  // soft-lock and registers guard blocks or survives the budget.
  {
    const auto r = runFight(BossId::KettleWarden, allOf(Archetype::Defensive), 15u, 3600, 33u);
    require(r.bossHpEnd < r.bossHpStart, "defensive party still damages the boss");
    require(r.anyGuardBlock || r.partyHpEnd > 0,
            "defensive party guards or survives");
  }
  // Support mixed with aggressive: sane mixed party, boss damaged,
  // support does not break presence or positioning invariants.
  {
    auto kinds = allOf(Archetype::Aggressive);
    kinds[2] = Archetype::Support;
    kinds[3] = Archetype::Support;
    const auto r = runFight(BossId::Glassbeak, kinds, 15u, 3600, 44u);
    require(r.bossHpEnd < r.bossHpStart, "support-mixed party damages the boss");
  }
  // Stochastic: seeded determinism. Same seed, same outcome exactly;
  // a stochastic failure reproduces from its seed.
  {
    const auto a = runFight(BossId::KettleWarden, allOf(Archetype::Stochastic), 15u, 1800, 777u);
    const auto b = runFight(BossId::KettleWarden, allOf(Archetype::Stochastic), 15u, 1800, 777u);
    require(a.bossHpEnd == b.bossHpEnd && a.partyHpEnd == b.partyHpEnd &&
                a.ticksRun == b.ticksRun,
            "stochastic archetype reproduces exactly from its seed");
    require(a.bossHpEnd < a.bossHpStart || a.partyHpEnd < 400,
            "stochastic party interacts with the fight, no frozen soft-lock");
  }
  // Full 12-player mixed party: every archetype at once.
  {
    std::array<Archetype, 12> kinds = {
        Archetype::Aggressive, Archetype::Aggressive, Archetype::Passive,
        Archetype::Support, Archetype::Defensive, Archetype::Stochastic,
        Archetype::Aggressive, Archetype::Support, Archetype::Defensive,
        Archetype::Passive, Archetype::Stochastic, Archetype::Aggressive};
    const auto r = runFight(BossId::KettleWarden, kinds, 4095u, 3600, 55u);
    require(r.bossHpEnd < r.bossHpStart, "12-player mixed archetypes damage the boss");
    require(r.resolved || r.bossHpEnd < r.bossHpStart,
            "12-player mixed party makes progress, no soft-lock");
  }
  // Exploration: archetypes walk the world; aggressive covers ground,
  // passive barely moves, invariants hold for all.
  for (Archetype kind : {Archetype::Aggressive, Archetype::Passive,
                         Archetype::Support, Archetype::Defensive,
                         Archetype::Stochastic}) {
    auto s = std::make_unique<Session>();
    skipToExploring(*s, 15u);
    std::array<Policy, 12> policies = {
        Policy(kind, 99u), Policy(kind, 100u), Policy(kind, 101u), Policy(kind, 102u),
        Policy(kind, 103u), Policy(kind, 104u), Policy(kind, 105u), Policy(kind, 106u),
        Policy(kind, 107u), Policy(kind, 108u), Policy(kind, 109u), Policy(kind, 110u)};
    float travelled = 0.f;
    float lastX = s->world.walkers[0].x, lastZ = s->world.walkers[0].z;
    for (int t = 0; t < 900; ++t) {
      Inputs in{};
      for (int i = 0; i < 4; ++i)
        in[static_cast<std::size_t>(i)] = policies[static_cast<std::size_t>(i)].frame(*s, i, t);
      s->step(in, 15u);
      const auto& w = s->world.walkers[0];
      require(std::isfinite(w.x) && std::isfinite(w.z), "exploration walkers stay finite");
      travelled += std::hypot(w.x - lastX, w.z - lastZ);
      lastX = w.x; lastZ = w.z;
      if (s->regional.has_value()) break;  // walked into a fight: also fine
    }
    if (kind == Archetype::Aggressive)
      require(travelled > 3.f, "aggressive archetype covers ground in exploration");
    if (kind == Archetype::Passive)
      require(travelled < 12.f, "passive archetype moves little in exploration");
  }
  std::cout << "player_archetypes tests: " << checks << " checks passed\n";
  return 0;
}

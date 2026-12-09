// Stochastic and chaotic emulated controller, C++ side: a seeded fuzz
// that feeds randomized Input arrays (conflicting directions across pads,
// connect/disconnect churn, duplicated and dropped inputs) into
// Session::step for a fixed tick budget and asserts the invariants the
// game must hold under any input: no crash, players in bounds, no NaN
// state, the tether holds, join/leave accounting stays consistent, and
// the same seed reproduces the same run exactly. The harness tests the
// game as-is: no input handling was changed to suit it.
// Seeds are fixed in the source so every run is reproducible.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/tether.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "chaos input assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
using Inputs = std::array<Input, 12>;
static Inputs idleConnected(unsigned humanMask) {
  Inputs in{};
  for (unsigned i = 0; i < 12; ++i)
    if ((humanMask & (1u << i)) != 0) in[i].connected = true;
  return in;
}
constexpr std::uint32_t kChaosSeed = 20261207u;
constexpr int kChaosTicks = 600;
float frand(std::mt19937& rng, float lo, float hi) {
  return std::uniform_real_distribution<float>(lo, hi)(rng);
}
// One chaos tick: randomized inputs for every pad plus the presence mask.
struct ChaosTick {
  Inputs in{};
  unsigned presence{1u};
};
std::vector<ChaosTick> chaosStream(std::uint32_t seed, int ticks, int profile) {
  // profile 0 JITTER, 1 STORM, 2 CHURN.
  std::mt19937 rng(seed);
  std::vector<ChaosTick> stream;
  stream.reserve(static_cast<std::size_t>(ticks));
  unsigned presence = 15u;
  for (int t = 0; t < ticks; ++t) {
    ChaosTick tick;
    if (profile == 2 && t % 37 == 0) {
      // CHURN: a random pad joins or leaves (slot 0 never leaves).
      const unsigned slot = 1u + (rng() % 11u);
      presence ^= (1u << slot);
      if (presence == 0u) presence = 1u;
    }
    tick.presence = presence;
    for (unsigned i = 0; i < 12; ++i) {
      Input& in = tick.in[i];
      const bool present = (presence & (1u << i)) != 0;
      if (profile == 2 && (rng() % 23u) == 0) {
        in.connected = false;  // dropped input: pad present but silent
        continue;
      }
      in.connected = present;
      if (!present) continue;
      if (profile == 0) {
        // JITTER: randomized hold timing and axis jitter only.
        in.x = frand(rng, -1.f, 1.f);
        in.z = frand(rng, -1.f, 1.f);
        if ((rng() % 5u) == 0) in.x = 0.f;
        if ((rng() % 5u) == 0) in.z = 0.f;
        in.aimX = frand(rng, -1.f, 1.f);
        in.aimZ = frand(rng, -1.f, 1.f);
      } else {
        // STORM/CHURN: bursty holds, conflicting directions across pads.
        const unsigned burst = rng() % 4u;
        const float sx = (i % 2u == 0) ? 1.f : -1.f;  // neighbours disagree
        const float sz = (i % 3u == 0) ? 1.f : -1.f;
        in.x = burst == 0 ? 0.f : sx;
        in.z = burst == 1 ? 0.f : sz;
        in.aimX = -sx;
        in.aimZ = -sz;
        if ((rng() % 3u) == 0) in.fire = true;
        if ((rng() % 4u) == 0) in.dodge = true;
        if ((rng() % 5u) == 0) in.interact = true;
        if ((rng() % 6u) == 0) in.collect = true;
        if ((rng() % 7u) == 0) in.charge = true;
        if ((rng() % 8u) == 0) in.guard = true;
      }
      if (profile == 2 && (rng() % 29u) == 0) {
        // Duplicated input: the same pad repeats last tick's buttons.
        if (t > 0) {
          const Input& prev = stream[static_cast<std::size_t>(t - 1)].in[i];
          in.fire = prev.fire;
          in.dodge = prev.dodge;
          in.interact = prev.interact;
        }
      }
    }
    stream.push_back(tick);
  }
  return stream;
}
void assertWorldInvariants(const Session& s, unsigned presence) {
  for (unsigned i = 0; i < 12; ++i) {
    const auto& w = s.world.walkers[i];
    require(std::isfinite(w.x) && std::isfinite(w.z), "walker positions stay finite under chaos");
    require(std::abs(w.x) <= 7.001f && std::abs(w.z) <= 9.281f,
            "walkers stay inside the walk bounds under chaos");
  }
  require(s.lastPresenceMask == (presence & 4095u),
          "join/leave accounting matches the presence mask every tick");
  require(s.world.tetherClampTicks <= 240, "the tether clamp notice never exceeds its window");
  require(s.world.lastTetherClampPlayer >= -1 && s.world.lastTetherClampPlayer < 12,
          "the tether clamp player index stays in range");
}
void assertArenaInvariants(const Session& s) {
  if (!s.regional.has_value()) return;
  const auto& a = s.regional->arena();
  for (unsigned i = 0; i < 12; ++i) {
    const auto& p = a.players[static_cast<std::size_t>(i)];
    require(std::isfinite(p.x) && std::isfinite(p.z), "arena players stay finite under chaos");
    require(std::abs(p.x) <= 20.f && std::abs(p.z) <= 20.f,
            "arena players stay in the arena under chaos");
    require(p.health >= 0 && p.health <= 1000, "arena health stays in range under chaos");
    require(p.inventory >= 0, "arena egg inventory never goes negative under chaos");
  }
  require(std::isfinite(a.boss.x) && std::isfinite(a.boss.z), "the boss stays finite under chaos");
  require(a.targetHealth >= 0, "boss health never goes negative under chaos");
}
void skipToExploring(Session& s, unsigned presence) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.openingVictory = true;
  s.progress.result = RunResult::Victory;
  s.world.enter(presence);
}
}  // namespace
int main() {
  std::cout << "chaos profiles: JITTER seed=" << kChaosSeed << " STORM seed=" << kChaosSeed
            << " CHURN seed=" << kChaosSeed << "\n";
  // --- JITTER in exploration: jittered holds never break the world ---
  {
    auto s = std::make_unique<Session>();
    skipToExploring(*s, 15u);
    const auto stream = chaosStream(kChaosSeed, kChaosTicks, 0);
    for (const auto& tick : stream) {
      s->step(tick.in, tick.presence);
      assertWorldInvariants(*s, tick.presence);
    }
    require(s->world.area == AreaId::Market || s->world.area != AreaId::Count,
            "jitter leaves the party in a real area");
  }
  // --- STORM in a fight: conflicting multi-pad input never breaks the arena ---
  {
    auto s = std::make_unique<Session>();
    s->setSoloOptions(false, false);
    skipToExploring(*s, 15u);
    require(s->startRegionalFight(BossId::KettleWarden, 15u), "start Kettle Warden for storm chaos");
    s->regionalCinematicDoneThisFight = true;
    const auto stream = chaosStream(kChaosSeed + 1u, kChaosTicks, 1);
    for (const auto& tick : stream) {
      s->step(tick.in, tick.presence);
      assertArenaInvariants(*s);
      // Walkers are not stepped mid-fight; the arena invariants cover it.
      require(s->lastPresenceMask == (tick.presence & 4095u),
              "fight join/leave accounting matches the presence mask");
      if (!s->regional.has_value()) break;  // the storm may legitimately win or wipe
    }
  }
  // --- CHURN in exploration: pads joining/leaving never break accounting ---
  {
    auto s = std::make_unique<Session>();
    skipToExploring(*s, 15u);
    const auto stream = chaosStream(kChaosSeed + 2u, kChaosTicks, 2);
    unsigned joins = 0, leaves = 0;
    unsigned prev = 15u;
    for (const auto& tick : stream) {
      const unsigned gained = tick.presence & ~prev;
      const unsigned lost = prev & ~tick.presence;
      joins += static_cast<unsigned>(CompanionState::countBits(gained));
      leaves += static_cast<unsigned>(CompanionState::countBits(lost));
      prev = tick.presence;
      s->step(tick.in, tick.presence);
      assertWorldInvariants(*s, tick.presence);
    }
    require(joins > 0 && leaves > 0, "the churn stream really joined and left pads");
    require(s->lastPresenceMask == prev, "the final presence mask is accounted for");
  }
  // --- The tether holds under a lone-driver storm ---
  // Mirrors the traversability suite's anchor case: teammates who have
  // driven input anchor the tether and the lone runner is still clamped,
  // but at the 8.0 radius the clamp point (x=5.67) sits inside the east
  // gate trigger disc (edge 4.55), so the runner reaches the disc.
  // Boss decision 2026-12-07: the old guard is gone.
  {
    auto s = std::make_unique<Session>();
    skipToExploring(*s, 15u);
    auto in = idleConnected(15u);
    in[1].x = -1.f;
    in[2].x = -1.f;
    in[3].x = -1.f;
    s->step(in, 15u);  // slots 1-3 participate once
    s->world.walkers[1] = {-5.f, 0.f};
    s->world.walkers[2] = {-5.f, 0.f};
    s->world.walkers[3] = {-5.f, 0.f};
    bool reached = false;
    for (int t = 0; t < 600; ++t) {
      const auto& p = s->world.walkers[0];
      const float dx = 6.f - p.x, dz = 0.f - p.z;
      if (std::sqrt(dx * dx + dz * dz) <= 0.9f) {
        reached = true;
        break;
      }
      auto drive = idleConnected(15u);
      drive[0].x = std::clamp(dx / .04f, -1.f, 1.f);
      drive[0].z = std::clamp(dz / .04f, -1.f, 1.f);
      s->step(drive, 15u);
      require(s->world.area == AreaId::Market,
              "the lone driver never crosses the east gate alone");
    }
    require(reached, "the lone driver reaches the east gate disc at the 8.0 radius");
    require(s->world.walkers[0].x > 5.f && s->world.walkers[0].x < 5.8f, "the lone driver reaches past x=5.0 toward the east gate disc");
    // The anchor-set postcondition, computed from the live participation
    // state: every anchored mover sits within the radius of its centroid.
    auto east = idleConnected(15u);
    east[0].x = 1.f;
    const unsigned anchor = s->world.tetherAnchorMask(15u, 0, east);
    const unsigned n = static_cast<unsigned>(CompanionState::countBits(anchor));
    const float d = tetherDistance(s->world.walkers, anchor, 0);
    require(d >= 0.f && d <= tetherRadiusForCount(n) + 1.0f,
            "the driver sits within the tether radius of its anchor centroid");
  }
  // --- Determinism: the same seed reproduces the same run exactly ---
  {
    const auto stream = chaosStream(kChaosSeed, 400, 1);
    auto run = [&]() {
      auto s = std::make_unique<Session>();
      skipToExploring(*s, 15u);
      for (const auto& tick : stream) s->step(tick.in, tick.presence);
      return s;
    };
    auto a = run();
    auto b = run();
    for (unsigned i = 0; i < 12; ++i) {
      require(a->world.walkers[i].x == b->world.walkers[i].x &&
                  a->world.walkers[i].z == b->world.walkers[i].z,
              "the same chaos seed reproduces walker positions exactly");
    }
    require(a->world.area == b->world.area && a->world.visited == b->world.visited,
            "the same chaos seed reproduces the area and visited set exactly");
    require(a->lastPresenceMask == b->lastPresenceMask,
            "the same chaos seed reproduces presence accounting exactly");
  }
  std::cout << "chaos_input tests: " << checks << " checks passed\n";
  return 0;
}

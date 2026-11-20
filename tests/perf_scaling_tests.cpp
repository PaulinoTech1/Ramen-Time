// Host scaling harness (Phase I, spec section 21). Drives Arena, Session
// and DistrictWorld fixtures at 1/4/8/12 players and prints a HOST-ONLY
// cost table. Timings are NEVER asserted: host wall time says nothing
// about Pixel frame pacing (see docs/phase-i-performance.md, device gate
// checklist). Only deterministic properties are asserted: sim
// determinism, profiler sample counts, model vertex totals, egg bounds,
// and save-text determinism/bounds.
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "gameplay/actor_pose.h"
#include "gameplay/character_profiles.h"
#include "gameplay/levels.h"
#include "gameplay/loadouts.h"
#include "gameplay/mastery.h"
#include "gameplay/models.h"
#include "gameplay/profiler.h"
#include "gameplay/session.h"
#include "gameplay/world.h"

#ifdef __linux__
#include <fstream>
#endif

static int checks;
static void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::printf("FAIL: %s\n", what);
    std::fflush(stdout);
    std::abort();
  }
}

namespace {
using Inputs = std::array<ramen::Input, 12>;
using Clock = std::chrono::steady_clock;

std::uint32_t lcg(std::uint32_t& seed) {
  seed = seed * 1664525u + 1013904223u;
  return seed;
}

void drive(Inputs& in, int players, std::uint32_t& seed) {
  for (auto& i : in) i = ramen::Input{};
  for (int slot = 0; slot < players; slot++) {
    auto& i = in[static_cast<std::size_t>(slot)];
    const std::uint32_t s = lcg(seed);
    i.connected = s % 19 != 0;
    i.x = float(int((s >> 8) % 3) - 1);
    i.z = float(int((s >> 12) % 3) - 1);
    i.aimX = float(int((s >> 16) % 3) - 1);
    i.aimZ = float(int((s >> 20) % 3) - 1);
    i.fire = s % 5 == 0;
    i.dodge = s % 31 == 0;
    i.charge = s % 7 < 3;
    i.interact = s % 3 == 0;
    i.collect = s % 11 == 0;
  }
}

std::uint64_t arenaDigest(const ramen::Arena& a) {
  std::uint64_t d = static_cast<std::uint64_t>(a.ticks) * 1000003ull +
                    static_cast<std::uint64_t>(a.targetHealth);
  for (const auto& p : a.players) {
    if (!p.present) continue;
    d = d * 31 + static_cast<std::uint64_t>(p.health + 1000) +
        static_cast<std::uint64_t>(static_cast<int>(p.x * 1000.f)) * 7 +
        static_cast<std::uint64_t>(static_cast<int>(p.z * 1000.f)) * 13 +
        static_cast<std::uint64_t>(p.inventory);
  }
  d = d * 31 + static_cast<std::uint64_t>(static_cast<int>(a.boss.phase)) +
      static_cast<std::uint64_t>(static_cast<int>(a.boss.x * 1000.f)) +
      static_cast<std::uint64_t>(static_cast<int>(a.boss.z * 1000.f)) +
      static_cast<std::uint64_t>(static_cast<int>(a.boss.state));
  int active = 0;
  for (const auto& e : a.eggs)
    if (e.active) active++;
  return d * 31 + static_cast<std::uint64_t>(active);
}

std::uint64_t worldDigest(const ramen::DistrictWorld& w, int players) {
  std::uint64_t d = 0;
  for (const auto v : w.visits) d = d * 31 + static_cast<std::uint64_t>(v);
  for (int i = 0; i < players; i++) {
    const auto& wk = w.walkers[static_cast<std::size_t>(i)];
    d = d * 31 + static_cast<std::uint64_t>(static_cast<int>(wk.x * 1000.f)) * 7 +
        static_cast<std::uint64_t>(static_cast<int>(wk.z * 1000.f)) * 13;
  }
  return d + static_cast<std::uint64_t>(static_cast<int>(w.area));
}

double meanUs(const ramen::Profiler& p, ramen::ProfileMetric m) {
  const auto& c = p.counters[static_cast<std::size_t>(m)];
  if (c.count == 0) return 0;
  return static_cast<double>(c.total) / static_cast<double>(c.count) / 1e3;
}

std::uint64_t rssKib() {
#ifdef __linux__
  std::ifstream in("/proc/self/status");
  std::string line;
  while (std::getline(in, line)) {
    if (line.rfind("VmRSS:", 0) == 0) {
      unsigned long long v = 0;
      std::sscanf(line.c_str(), "VmRSS: %llu", &v);
      return static_cast<std::uint64_t>(v);
    }
  }
#endif
  return 0;
}
}  // namespace

int main() {
  using namespace ramen;
  constexpr int kCounts[4] = {1, 4, 8, 12};
  constexpr int kTicks = 600;

  // ---- 1. Model vertex totals per slot (what the cache uploads/draws) ----
  std::size_t totalVerts = 0;
  std::size_t totalParts = 0;
  std::printf("HOST-ONLY model sizes (vertices per slot):");
  for (int slot = 0; slot < 12; slot++) {
    Player p{};
    p.connected = true;
    p.health = 100 - slot * 5;
    p.charging = (slot % 3 == 0);
    p.chargeTime = 0.25f * static_cast<float>(slot);
    p.poisonDoses = slot % 2;
    const Model m = buildPlayerModel(slot, actorBase(p), 0, true);
    std::size_t verts = 0;
    for (const auto& part : m.parts) verts += part.mesh.vertices.size();
    require(verts > 0u, "model has vertices");
    require(verts < 65536u, "model fits the per-slot cache bound");
    require(!m.parts.empty(), "model has parts");
    totalVerts += verts;
    totalParts += m.parts.size();
    std::printf(" [%d]=%zu", slot, verts);
  }
  std::printf(" total=%zu parts=%zu\n", totalVerts, totalParts);
  require(totalVerts > 0u && totalParts >= 12u, "12-slot model totals sane");

  // ---- 2. Arena scaling: determinism, profiler counts, bounds ----
  std::printf("HOST-ONLY arena scaling (600 ticks, LCG inputs):\n");
  for (const int players : kCounts) {
    const unsigned mask = players == 12 ? 4095u : ((1u << players) - 1u);
    std::uint64_t digest0 = 0, digest1 = 0;
    double wallUs = 0, bossUs = 0, colUs = 0;
    for (int run = 0; run < 2; run++) {
      Arena a(true);
      a.setPresence(mask);
      Profiler profiler;
      profiler.enabled = true;
      Inputs in{};
      std::uint32_t seed = 17;
      const auto start = Clock::now();
      std::uint64_t heldTicks = 0, hsTicks = 0, unexplained = 0;
      for (int t = 0; t < kTicks; t++) {
        drive(in, players, seed);
        // Exact held accounting (retune, Boss 2026-11-19): the arena
        // skips BossAi when the boss is held at its check (arena.h:341),
        // which runs after ++ticks, so the pre-step tick is a.ticks+1.
        // A hold can also start in the player loop (a signature prop
        // move hits an Awning/Stockpot before the boss check: pin 90 /
        // slow 180, read back one less after propWorldStep decrements
        // once), expire during the step (pin/slow decremented by
        // propWorldStep after the check), or the whole step can return
        // early on hit-stop (arena.h:176). Post-step bossHeld() alone
        // misreads all three boundaries by a tick (measured: 8 players,
        // pin applied t=376, pin expired t=471); the pre-step snapshot
        // plus these rules classify every tick exactly.
        const bool heldPre = a.props.bossHeld(a.ticks + 1);
        const int hsPre = a.props.hitStop;
        const int prePin = a.props.bossPinTicks, preSlow = a.props.bossSlowTicks;
        const std::uint64_t tickUsed = a.ticks + 1;
        const std::uint64_t bc0 = profiler.counters[static_cast<std::size_t>(ProfileMetric::BossAi)].count;
        a.clearEvents();
        a.step(in, &profiler);
        const bool sampled = profiler.counters[static_cast<std::size_t>(ProfileMetric::BossAi)].count > bc0;
        if (hsPre > 0) ++hsTicks; // hit-stop freezes the whole step: neither BossAi nor Collision is sampled
        if (sampled) continue;
        bool explained = heldPre || hsPre > 0;
        if (!explained && prePin == 0 && a.props.bossPinTicks == kAwningPinTicks - 1) explained = true;
        if (!explained && preSlow == 0 && a.props.bossSlowTicks == kStockpotSlowTicks - 1 && (tickUsed & 1u) != 0) explained = true;
        if (explained) ++heldTicks; else ++unexplained;
      }
      const auto end = Clock::now();
      const std::uint64_t d = arenaDigest(a);
      if (run == 0) {
        digest0 = d;
        wallUs = static_cast<double>(
                     std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()) /
                 kTicks / 1e3;
        bossUs = meanUs(profiler, ProfileMetric::BossAi);
        colUs = meanUs(profiler, ProfileMetric::Collision);
        const auto& boss = profiler.counters[static_cast<std::size_t>(ProfileMetric::BossAi)];
        const auto& col = profiler.counters[static_cast<std::size_t>(ProfileMetric::Collision)];
        require(boss.count + heldTicks == static_cast<std::uint64_t>(kTicks) && unexplained == 0, "BossAi sampled every arena step where the boss is not held (pinned/reaching/slowed)");
        require(col.count + hsTicks == static_cast<std::uint64_t>(kTicks), "Collision sampled every combat step except hit-stop freezes");
        require(!boss.saturated && !col.saturated, "profiler counters not saturated");
      } else {
        digest1 = d;
      }
      int active = 0;
      for (const auto& p : a.players) {
        require(std::isfinite(p.x) && std::isfinite(p.z), "player position finite");
        require(std::abs(p.x) < 100.f && std::abs(p.z) < 100.f, "player position bounded");
      }
      for (const auto& e : a.eggs)
        if (e.active) {
          active++;
          require(std::isfinite(e.x) && std::isfinite(e.z), "egg position finite");
        }
      require(active <= 64, "active eggs within the 64-egg array");
      require(a.ticks == static_cast<std::uint64_t>(kTicks), "arena tick count exact");
    }
    require(digest0 == digest1, "arena sim deterministic at this player count");
    std::printf("  players=%d wall_us_per_tick=%.2f boss_ai_us=%.2f collision_us=%.2f digest=%llu\n",
                players, wallUs, bossUs, colUs, static_cast<unsigned long long>(digest0));
  }

  // ---- 3. Session threading: profiler flows Session -> Arena ----
  std::printf("HOST-ONLY session threading (120 ticks):\n");
  for (const int players : kCounts) {
    const unsigned mask = players == 12 ? 4095u : ((1u << players) - 1u);
    std::uint64_t digest0 = 0, digest1 = 0;
    for (int run = 0; run < 2; run++) {
      Session s;
      s.opening = MarketOpening::afterOrder();
      s.startHungryFight(mask);
      Profiler profiler;
      profiler.enabled = true;
      Inputs in{};
      std::uint32_t seed = 41;
      for (int t = 0; t < 120; t++) {
        drive(in, players, seed);
        s.step(in, mask, &profiler);
      }
      const std::uint64_t d = arenaDigest(s.arena);
      if (run == 0) {
        digest0 = d;
        const auto& sim = profiler.counters[static_cast<std::size_t>(ProfileMetric::CpuSimulation)];
        const auto& phys = profiler.counters[static_cast<std::size_t>(ProfileMetric::Physics)];
        const auto& boss = profiler.counters[static_cast<std::size_t>(ProfileMetric::BossAi)];
        const auto& col = profiler.counters[static_cast<std::size_t>(ProfileMetric::Collision)];
        require(sim.count == 120u, "CpuSimulation sampled every session step");
        require(phys.count > 0u, "Physics sampled on fight ticks");
        require(boss.count == phys.count, "BossAi sampled on every Physics tick");
        require(col.count > 0u && col.count <= phys.count, "Collision sampled on combat ticks");
        std::printf("  players=%d sim_us=%.2f physics_us=%.2f boss_ai_us=%.2f collision_us=%.2f n=%llu\n",
                    players, meanUs(profiler, ProfileMetric::CpuSimulation),
                    meanUs(profiler, ProfileMetric::Physics), meanUs(profiler, ProfileMetric::BossAi),
                    meanUs(profiler, ProfileMetric::Collision),
                    static_cast<unsigned long long>(phys.count));
      } else {
        digest1 = d;
      }
    }
    require(digest0 == digest1, "session sim deterministic at this player count");
  }

  // ---- 4. Exploration scaling: determinism + walker bounds ----
  std::printf("HOST-ONLY exploration scaling (600 ticks):\n");
  for (const int players : kCounts) {
    const unsigned mask = players == 12 ? 4095u : ((1u << players) - 1u);
    std::uint64_t digest0 = 0, digest1 = 0;
    double wallUs = 0;
    for (int run = 0; run < 2; run++) {
      DistrictWorld w;
      w.enter(mask);
      Inputs in{};
      std::uint32_t seed = 531u;
      const auto start = Clock::now();
      for (int t = 0; t < kTicks; t++) {
        drive(in, players, seed);
        w.step(in, mask);
      }
      const auto end = Clock::now();
      const std::uint64_t d = worldDigest(w, players);
      if (run == 0) {
        digest0 = d;
        wallUs = static_cast<double>(
                     std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()) /
                 kTicks / 1e3;
      } else {
        digest1 = d;
      }
      for (int i = 0; i < players; i++) {
        const auto& wk = w.walkers[static_cast<std::size_t>(i)];
        require(std::isfinite(wk.x) && std::isfinite(wk.z), "walker position finite");
      }
    }
    require(digest0 == digest1, "exploration sim deterministic at this player count");
    std::printf("  players=%d wall_us_per_tick=%.2f digest=%llu\n", players, wallUs,
                static_cast<unsigned long long>(digest0));
  }

  // ---- 5. Separation stress: 12 stacked players, worst-case passes ----
  {
    Arena a(true);
    a.setPresence(4095u);
    for (auto& p : a.players) {
      p.x = 0;
      p.z = 0;
    }
    Inputs in{};
    for (auto& i : in) i.connected = true;
    for (int t = 0; t < 300; t++) {
      a.clearEvents();
      a.step(in);
    }
    for (const auto& p : a.players) {
      require(std::isfinite(p.x) && std::isfinite(p.z), "stacked player position finite");
      require(std::abs(p.x) < 100.f && std::abs(p.z) < 100.f, "stacked player position bounded");
    }
    std::printf("HOST-ONLY separation stress: 12 stacked players, 300 ticks, all finite/bounded\n");
  }

  // ---- 6. Save cost: determinism, bounds, timing (informational) ----
  {
    Session s;
    s.opening = MarketOpening::afterOrder();
    s.startHungryFight(4095u);
    Inputs in{};
    std::uint32_t seed = 7;
    for (int t = 0; t < 120; t++) {
      drive(in, 12, seed);
      s.step(in, 4095u);
    }
    auto bundle = [&]() {
      return saveLevels(s.levels) + "|" + saveLoadouts(s.loadouts) + "|" + saveMastery(s.mastery) +
             "|" + saveRoster(s.profileStore.roster) + "|" + s.saveCreditLogText() + "|" +
             s.saveCampaignText();
    };
    const std::string first = bundle();
    const std::string second = bundle();
    require(first == second, "save serialization deterministic");
    require(!first.empty(), "save bundle non-empty");
    require(first.size() < 65536u, "save bundle bounded");
    const auto start = Clock::now();
    std::size_t sink = 0;
    for (int r = 0; r < 200; r++) sink += bundle().size();
    const auto end = Clock::now();
    const double ms = static_cast<double>(
                          std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()) /
                      1e6;
    require(sink == 200 * first.size(), "save timing loop consumed the bundles");
    std::printf("HOST-ONLY save cost: bytes=%zu ms_per_serialization=%.4f\n", first.size(), ms / 200);
  }

  const std::uint64_t rss = rssKib();
  if (rss > 0)
    std::printf("HOST-ONLY host RSS after 12-player fixtures: %llu KiB\n",
                static_cast<unsigned long long>(rss));
  else
    std::printf("HOST-ONLY host RSS: unavailable on this platform\n");

  std::printf("perf_scaling_tests: %d checks passed\n", checks);
  return 0;
}

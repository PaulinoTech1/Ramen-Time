// RT-11 (A): identity test for the parallel resident player rebuild.
// HOST ONLY: builds player models on the Windows host CPU and compares bytes.
// No GL, no Pixel measurement.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "gameplay/player_rebuild.h"

static int checks = 0;
static int failures = 0;
static void require(bool v, const char* what) {
  ++checks;
  if (!v) { ++failures; std::printf("FAIL: %s\n", what); }
}

static ramen::Player fixturePlayer(int slot) {
  ramen::Player p{};
  p.present = slot != 9;  // one absent seat
  p.connected = true;
  p.x = -5.5f + static_cast<float>(slot);
  p.z = (slot % 2 == 0) ? -1.5f : 1.5f;
  p.facingX = 0.f;
  p.facingZ = 1.f;
  p.vx = (slot % 3 == 0) ? 0.5f : 0.f;
  p.health = 100 - slot * 3;
  p.poisonDoses = slot % 2;
  p.charging = (slot % 4 == 0);
  p.chargeTime = 0.25f * static_cast<float>(slot);
  p.dodgeTime = (slot == 5) ? 0.2f : 0.f;
  p.dodgeX = (slot == 5) ? 1.f : 0.f;
  p.inventory = 6;
  return p;
}

static void appendModel(const ramen::Model& m, std::vector<unsigned char>& out) {
  auto put = [&](const void* p, std::size_t n) {
    const auto* b = static_cast<const unsigned char*>(p);
    out.insert(out.end(), b, b + n);
  };
  const std::size_t parts = m.parts.size();
  put(&parts, sizeof parts);
  for (const auto& part : m.parts) {
    put(&part.r, sizeof(float)); put(&part.g, sizeof(float)); put(&part.b, sizeof(float));
    put(&part.textureSlot, sizeof part.textureSlot);
    put(&part.roughness, sizeof(float)); put(&part.metalness, sizeof(float));
    put(&part.poseTag, sizeof part.poseTag);
    const std::size_t n = part.mesh.vertices.size();
    put(&n, sizeof n);
    for (const auto& v : part.mesh.vertices)
      put(&v, sizeof v);
  }
}

// Serial reference: the native.cpp drawPlayer cache step, slot by slot.
static void serialFrame(ramen::PlayerRebuild& rb, const std::array<ramen::Player, 12>& players,
                        int ticks, bool showHealth, bool defeated) {
  for (int i = 0; i < 12; ++i) {
    const auto& p = players[static_cast<std::size_t>(i)];
    if (!p.present) continue;
    const int breath = ramen::breathStepFor(p, ticks, ramen::usesAnimeFigure(i), false);
    rb.ensureSerial(i, p, showHealth, defeated, breath, false);
  }
}

static void parallelFrame(ramen::PlayerRebuild& rb, ramen::JobPool* pool, bool parallel,
                          const std::array<ramen::Player, 12>& players, int ticks, bool showHealth,
                          bool defeated) {
  rb.prefetchResident(pool, parallel, players, showHealth, defeated, [&](int i, const ramen::Player& p) {
    return ramen::breathStepFor(p, ticks, ramen::usesAnimeFigure(i), false);
  });
  serialFrame(rb, players, ticks, showHealth, defeated);  // drawPlayer finds every slot current
}

static bool sameCache(const ramen::PlayerRebuild& a, const ramen::PlayerRebuild& b) {
  for (std::size_t i = 0; i < a.entries.size(); ++i) {
    const auto& x = a.entries[i];
    const auto& y = b.entries[i];
    if (x.valid != y.valid || x.revision != y.revision) return false;
    if (std::memcmp(x.key.data(), y.key.data(), sizeof(float) * x.key.size()) != 0) return false;
    std::vector<unsigned char> bx, by;
    appendModel(x.model, bx);
    appendModel(y.model, by);
    if (bx != by) return false;
  }
  return true;
}

int main() {
  using clock = std::chrono::steady_clock;
  ramen::JobPool pool(3);
  std::printf("HOST ONLY player_rebuild_parallel: pool workers=%d\n", pool.workers());
  std::array<ramen::Player, 12> players{};
  for (int i = 0; i < 12; ++i) players[static_cast<std::size_t>(i)] = fixturePlayer(i);

  ramen::PlayerRebuild serial, par, fallback;
  int frames = 0, staleFrames = 0, parallelCalls = 0, totalRebuilt = 0;
  double serialMs = 0, parMs = 0;
  for (int f = 0; f < 240; ++f) {
    // Scripted state changes: cold frame, single-slot changes, multi-slot bursts.
    if (f == 40) for (auto& p : players) p.health -= 7;
    if (f == 80) { players[2].charging = !players[2].charging; }
    if (f == 120) for (int i = 0; i < 12; i += 2) players[static_cast<std::size_t>(i)].poisonDoses ^= 1;
    if (f == 160) for (auto& p : players) { p.dodgeTime = 0.15f; p.dodgeX = 1.f; }
    if (f == 200) players[9].present = true;
    const bool showHealth = f >= 20;
    const bool defeated = f >= 220;
    const int ticks = f;

    auto t0 = clock::now();
    serialFrame(serial, players, ticks, showHealth, defeated);
    auto t1 = clock::now();
    const auto st = par.prefetchResident(&pool, true, players, showHealth, defeated, [&](int i, const ramen::Player& p) {
      return ramen::breathStepFor(p, ticks, ramen::usesAnimeFigure(i), false);
    });
    serialFrame(par, players, ticks, showHealth, defeated);
    auto t2 = clock::now();
    parallelFrame(fallback, nullptr, true, players, ticks, showHealth, defeated);
    serialMs += std::chrono::duration<double, std::milli>(t1 - t0).count();
    parMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
    ++frames;
    if (st.rebuilt) ++staleFrames;
    if (st.parallel) ++parallelCalls;
    totalRebuilt += st.rebuilt;
    if (!sameCache(serial, par)) { require(false, "parallel cache differs from serial"); break; }
    if (!sameCache(serial, fallback)) { require(false, "no-pool fallback cache differs from serial"); break; }
  }
  require(sameCache(serial, par), "final parallel cache identical to serial");
  require(sameCache(serial, fallback), "final fallback cache identical to serial");
  require(staleFrames >= 5, "script produced several stale-slot frames");
  require(parallelCalls >= 3, "multi-slot bursts ran on workers");
  std::printf("frames=%d stale_frames=%d parallel_calls=%d rebuilt_slots=%d\n", frames, staleFrames, parallelCalls, totalRebuilt);
  std::printf("HOST_ONLY rebuild_ms_total serial=%.3f parallel_plus_commit=%.3f (cache-step rebuilds only, includes frames with nothing stale)\n", serialMs, parMs);

  // Cold 12-slot rebuild timing, repeated.
  double best1 = 1e9, bestP = 1e9;
  for (int r = 0; r < 20; ++r) {
    ramen::PlayerRebuild a, b;
    auto t0 = clock::now();
    serialFrame(a, players, 0, true, false);
    auto t1 = clock::now();
    parallelFrame(b, &pool, true, players, 0, true, false);
    auto t2 = clock::now();
    best1 = std::min(best1, std::chrono::duration<double, std::milli>(t1 - t0).count());
    bestP = std::min(bestP, std::chrono::duration<double, std::milli>(t2 - t1).count());
    require(sameCache(a, b), "cold 12-slot rebuild identical");
  }
  std::printf("HOST_ONLY cold_12_slot_rebuild_ms best_serial=%.3f best_parallel=%.3f (Windows host CPU, not Pixel)\n", best1, bestP);
  std::printf("PLAYER_REBUILD_CHECKS=%d FAILURES=%d\n", checks, failures);
  return failures ? 1 : 0;
}

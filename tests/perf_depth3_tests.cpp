// Performance depth pass 3 (dual-train refinement, 2026-12-10).
// Depth 2 pinned the guide derivation. This suite pins the other
// per-frame/per-tick host surfaces measured on main 4d322a9a:
// exploration tick (0 allocs), fight tick, guide, goal, and mapText
// allocation ceilings (deterministic counts, never wall time).
// Before: guide 40, goal 13, mapText 27 allocations per derivation.
// After: guide 28, goal 11, mapText 11 (string_view name accessors,
// append-in-place composition, map reserve; output byte-identical).
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>
#include <string>

static long long allocCount = 0;
void* operator new(std::size_t n) {
  ++allocCount;
  void* p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  return p;
}
void* operator new[](std::size_t n) { return operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

#include "gameplay/session.h"

static int checks;
static void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::printf("FAIL: %s\n", what);
    std::fflush(stdout);
    std::abort();
  }
}

int main() {
  using namespace ramen;
  auto storage = std::make_unique<Session>();
  Session& s = *storage;
  s.world.exploring = true;
  s.progress.defeats = 1;
  s.progress.openingVictory = true;
  for (int i = 0; i < 7; i++) s.bossProgress.bosses[i].defeated = true;
  s.world.area = AreaId::Canal;

  std::array<Input, 12> in{};
  for (auto& i : in) { i.connected = true; i.x = .5f; }
  for (int t = 0; t < 120; t++) s.step(in, 0xFFF);
  allocCount = 0;
  for (int t = 0; t < 3600; t++) s.step(in, 0xFFF);
  std::printf("explore tick allocs=%lld/3600\n", allocCount);
  require(allocCount == 0, "exploration tick allocates nothing");

  (void)s.explorationGuideText(0xFFF);
  allocCount = 0;
  const std::string guide = s.explorationGuideText(0xFFF);
  std::printf("guide allocs=%lld len=%zu\n", allocCount, guide.size());
  require(!guide.empty(), "guide text present (E1 collapsed or full derivation)");
  require(allocCount <= 32, "guide derivation allocation ceiling (depth 3)");
  require(s.explorationGuideText(0xFFF) == guide, "guide derivation pure");

  allocCount = 0;
  const std::string map = mapText(s.world, s.bossProgress,
      s.mapDestinationEffective(), &s.historicalMap, nullptr,
      s.kaedama.tier, kaedamaHeatTitle(s.kaedama.tier),
      susanoGateOpen(s.bossProgress, s.domain));
  std::printf("map allocs=%lld len=%zu\n", allocCount, map.size());
  require(map.size() > 500, "map text is the full derivation");
  require(allocCount <= 14, "mapText allocation ceiling");
  require(mapText(s.world, s.bossProgress, s.mapDestinationEffective(),
      &s.historicalMap, nullptr, s.kaedama.tier,
      kaedamaHeatTitle(s.kaedama.tier),
      susanoGateOpen(s.bossProgress, s.domain)) == map,
      "mapText derivation pure");

  s.world.area = AreaId::Market;
  (void)s.explorationGoal();
  allocCount = 0;
  const std::string goal = s.explorationGoal();
  std::printf("goal allocs=%lld len=%zu\n", allocCount, goal.size());
  require(!goal.empty(), "goal line present");
  require(allocCount <= 11, "goal derivation allocation ceiling");
  require(s.explorationGoal() == goal, "goal derivation pure");

  // Fight tick: bounded churn, no per-tick allocation growth.
  require(s.startOpenWorldRematch(BossId::Glassbeak, 0xFFF),
          "rematch starts for fight tick measure");
  for (auto& i : in) { i.x = 0; i.fire = false; }
  for (int t = 0; t < 120; t++) s.step(in, 0xFFF);
  allocCount = 0;
  for (int t = 0; t < 600; t++) s.step(in, 0xFFF);
  std::printf("fight tick allocs=%lld/600\n", allocCount);
  require(allocCount <= 90, "fight tick allocation ceiling (measured 81/600 on main 9473086c; bounded, no per-tick growth)");

  std::printf("perf_depth3_tests: %d checks passed\n", checks);
  return 0;
}

// Performance depth pass 2 (autonomous refinement run, 2026-12-09).
// Guidance derivation was the largest host churn recorded in PR #71:
// explorationGuideText() ~65 allocations per call mid-campaign. This
// suite pins allocation ceilings (deterministic counts, never wall
// time) for the guide path and the exact dedupe semantics the fix
// preserves. Ceilings sit between the before/after measurements with
// headroom for SSO-threshold differences across standard libraries.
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
  // Dedupe semantics pinned exactly: first occurrence kept, later
  // exact duplicates dropped, order and other lines unchanged,
  // empty line/text passthrough.
  require(Session::dedupeRepeatedLine("a\nX\nb\nX\nc", "X") == "a\nX\nb\nc",
          "dedupe keeps first, drops later duplicate");
  require(Session::dedupeRepeatedLine("X\nX", "X") == "X",
          "dedupe adjacent duplicates");
  require(Session::dedupeRepeatedLine("a\nb", "X") == "a\nb",
          "dedupe no occurrence unchanged");
  require(Session::dedupeRepeatedLine("a\nb", "") == "a\nb",
          "dedupe empty line passthrough");
  require(Session::dedupeRepeatedLine("", "X") == "",
          "dedupe empty text passthrough");
  require(Session::dedupeRepeatedLine("a\nXY\nX", "X") == "a\nXY\nX",
          "dedupe exact lines only, prefix lines kept");

  auto storage = std::make_unique<Session>();
  Session& s = *storage;
  s.world.exploring = true;
  s.progress.defeats = 1;
  s.progress.openingVictory = true;
  for (int i = 0; i < 7; i++) s.bossProgress.bosses[i].defeated = true;
  s.world.area = AreaId::Canal;

  // Warm any lazy state, then count one derivation.
  (void)s.explorationGuideText(0xFFF);
  allocCount = 0;
  const std::string guide = s.explorationGuideText(0xFFF);
  const long long guideAllocs = allocCount;
  std::printf("guide allocs=%lld len=%zu\n", guideAllocs, guide.size());
  require(guide.size() > 1000, "guide text is the full derivation");
  require(guideAllocs <= 40, "guide derivation allocation ceiling");

  allocCount = 0;
  const std::string world = worldText(s.world, 0xFFF);
  const long long worldAllocs = allocCount;
  std::printf("worldText allocs=%lld len=%zu\n", worldAllocs, world.size());
  require(worldAllocs <= 18, "worldText allocation ceiling");

  // Derivation is pure: repeated calls byte-identical.
  require(s.explorationGuideText(0xFFF) == guide, "guide derivation pure");
  require(worldText(s.world, 0xFFF) == world, "worldText derivation pure");

  std::printf("perf_depth2_tests: %d checks passed\n", checks);
  return 0;
}

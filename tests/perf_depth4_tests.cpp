// Performance depth pass 4 (dual-train refinement, 2026-12-10).
// Depth 3 pinned the Canal guide. Measured on main 3c89a0f4, the
// guide derivation in TechnocopiaLobby cost 130 allocations per call
// (12 present players, each reaching talkCandidates, which built up
// to 7 heap vectors per player) and characterText cost 126
// allocations per call (string-concat chains per player row).
// After: talkCandidates is a fixed-capacity stack list (0 allocs),
// characterText appends in place behind one reserve, and the guide
// per-player lines append the player label without a temporary.
// Outputs byte-identical; deterministic allocation counts, never
// wall time.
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
#include "gameplay/pause_menu.h"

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
  s.world.area = AreaId::Market;

  std::array<Input, 12> in{};
  for (auto& i : in) { i.connected = true; i.x = .5f; }
  for (int t = 0; t < 120; t++) s.step(in, 0xFFF);

  // talkCandidates: pure enumeration, no heap, every area, 12 players.
  for (int a = 0; a < 12; a++) {
    s.world.area = static_cast<AreaId>(a);
    allocCount = 0;
    std::size_t total = 0;
    for (unsigned i = 0; i < 12; i++) total += s.talkCandidates(i).size();
    std::printf("talkCandidates area %2d allocs=%lld total=%zu\n", a,
                allocCount, total);
    require(allocCount == 0, "talkCandidates allocates nothing");
  }

  // Guide derivation ceiling in every area (depth 3 pinned Canal
  // only; TechnocopiaLobby was 130 before this pass).
  for (int a = 0; a < 12; a++) {
    s.world.area = static_cast<AreaId>(a);
    (void)s.explorationGuideText(0xFFF);
    allocCount = 0;
    const std::string guide = s.explorationGuideText(0xFFF);
    std::printf("guide area %2d allocs=%lld len=%zu\n", a, allocCount,
                guide.size());
    require(!guide.empty(), "guide text present (E1 collapsed or full derivation)");
    require(allocCount <= 40, "guide allocation ceiling every area");
    require(s.explorationGuideText(0xFFF) == guide,
            "guide derivation pure");
  }
  s.world.area = AreaId::Market;

  // characterText: one reserve, append in place.
  (void)characterText(s.levels, s.loadouts, s.mastery, true);
  allocCount = 0;
  const std::string chars =
      characterText(s.levels, s.loadouts, s.mastery, true);
  std::printf("characterText allocs=%lld len=%zu\n", allocCount,
              chars.size());
  require(chars.size() > 2000, "character text is the full sheet");
  require(allocCount <= 2, "characterText allocation ceiling");
  require(characterText(s.levels, s.loadouts, s.mastery, true) == chars,
          "characterText derivation pure");
  allocCount = 0;
  const std::string charsHidden =
      characterText(s.levels, s.loadouts, s.mastery, false);
  std::printf("characterText hidden allocs=%lld len=%zu\n", allocCount,
              charsHidden.size());
  require(allocCount <= 2, "characterText hidden allocation ceiling");

  // Fight tick stays bounded (depth 3 ceiling, re-pinned here so the
  // candidate-list change cannot regress the routing press path).
  require(s.startOpenWorldRematch(BossId::Glassbeak, 0xFFF),
          "rematch starts for fight tick measure");
  for (auto& i : in) { i.x = 0; i.fire = false; }
  for (int t = 0; t < 120; t++) s.step(in, 0xFFF);
  allocCount = 0;
  for (int t = 0; t < 600; t++) s.step(in, 0xFFF);
  std::printf("fight tick allocs=%lld/600\n", allocCount);
  require(allocCount <= 90, "fight tick allocation ceiling (measured 81/600 on main 9473086c; bounded, no per-tick growth)");

  std::printf("perf_depth4_tests: %d checks passed\n", checks);
  return 0;
}

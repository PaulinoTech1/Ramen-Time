// Performance depth pass 5 (dual-train refinement, 2026-12-10).
// Depth 4 pinned guide/talkCandidates/characterText. Measured on
// main 1e386258, the remaining per-derivation concat chains:
// dailyChalkboardText 19 allocations per call (format concat chain
// plus ingredientIndex constructing a std::string per catalog id,
// 6 of them past SSO), worcesterLedgerText 13 (ledger + passport
// concat chains). After: append in place behind one reserve with
// to_chars integers, catalog index lookups compare string_views.
// dailyChalkboardText 1, worcesterLedgerText 2, ingredientIndex 0.
// Outputs byte-identical (verified against base across days,
// served/cleared states, tasted masks); deterministic allocation
// counts, never wall time.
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
  s.world.area = AreaId::Market;
  std::array<Input, 12> in{};
  for (auto& i : in) { i.connected = true; i.x = .5f; }
  for (int t = 0; t < 120; t++) s.step(in, 0xFFF);

  // Chalkboard ceiling across days and served/cleared states.
  for (int day : {1, 2, 7, 30, 365, 100000}) {
    s.clock.day = day;
    (void)s.dailyChalkboardText();
    allocCount = 0;
    const std::string board = s.dailyChalkboardText();
    std::printf("chalkboard day %d allocs=%lld len=%zu\n", day, allocCount,
                board.size());
    require(board.size() > 150, "chalkboard is the full derivation");
    require(allocCount <= 2, "chalkboard allocation ceiling");
    require(s.dailyChalkboardText() == board, "chalkboard derivation pure");
  }
  s.kaedama.tier = 2;
  s.kaedama.completedCycles = 1;
  s.kaedama.lastDailyBrothDay = s.clock.day;
  s.kaedama.lastBountyClaimedDay = s.clock.day;
  allocCount = 0;
  const std::string served = s.dailyChalkboardText();
  require(served.find("[SERVED]") != std::string::npos &&
              served.find("[CLEARED]") != std::string::npos,
          "served/cleared chalkboard states render");
  require(allocCount <= 2, "served chalkboard allocation ceiling");

  // Ledger + passport ceiling across tasted masks.
  for (unsigned mask : {0u, 1u, 0x555u, (1u << kDistrictShopCount) - 1u}) { // full 18-shop passport (Boss 2026-12-15)
    s.districtShopsTastedMask = mask;
    (void)s.worcesterLedgerText();
    allocCount = 0;
    const std::string ledger = s.worcesterLedgerText();
    std::printf("ledger mask %x allocs=%lld len=%zu\n", mask, allocCount,
                ledger.size());
    require(ledger.size() > 200, "ledger is the full derivation");
    require(allocCount <= 3, "ledger allocation ceiling");
    require(s.worcesterLedgerText() == ledger, "ledger derivation pure");
  }
  require(s.worcesterLedgerText().find("MASTER TASTER") !=
              std::string::npos,
          "full passport renders master taster");

  // Catalog index lookups allocate nothing, hit or miss.
  allocCount = 0;
  int hits = 0;
  for (const auto& d : kIngredients) hits += ingredientIndex(d.id) >= 0;
  for (const auto& d : kBowls) hits += bowlIndex(d.id) >= 0;
  for (const auto& d : kTechniques) hits += techniqueIndex(d.id) >= 0;
  require(ingredientIndex("no_such_ingredient") == -1 &&
              bowlIndex("no_such_bowl") == -1 &&
              techniqueIndex("no_such_technique") == -1,
          "catalog misses return -1");
  require(ingredientIndex(nullptr) == -1 && bowlIndex(nullptr) == -1 &&
              techniqueIndex(nullptr) == -1,
          "catalog null id returns -1");
  std::printf("catalog lookups allocs=%lld hits=%d\n", allocCount, hits);
  require(hits == static_cast<int>(kIngredients.size() + kBowls.size() +
                                   kTechniques.size()),
          "every catalog id resolves");
  require(allocCount == 0, "catalog lookups allocate nothing");

  std::printf("perf_depth5_tests: %d checks passed\n", checks);
  return 0;
}

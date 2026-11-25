// Entry-state fixture suite (async validation spec, build step 1).
//
// For every registered entry state this checks three things:
//   1. The state the fixture names is really set (not just "a Session").
//   2. The state round-trips through the existing save codec (all 43
//      records, hash equality). A fixture that stops loading fails HERE,
//      under its own name, and no other suite is affected by it.
//   3. The registry is well formed: ids are unique and non-empty.
#include "tests/entry_state_fixtures.h"
#include "gameplay/qa_lab.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace ramen;

namespace {
int checks = 0;
int failures = 0;

void check(bool ok, const std::string& name) {
  ++checks;
  if (!ok) {
    ++failures;
    std::printf("FAIL: %s\n", name.c_str());
  }
}

// setPresence(15) is a bitmask: players 0-3 present, the rest absent.
int presentPlayers(const Session& s) {
  int n = 0;
  for (const auto& p : s.arena.players) n += p.present ? 1 : 0;
  return n;
}

bool bossIs(const Session& s, int phase, BossAttack attack) {
  return s.arena.boss.state == BossState::Execute && s.arena.boss.phase == phase &&
         s.arena.boss.attack == attack && presentPlayers(s) == 4;
}

bool stateMatches(const char* id, const Session& s) {
  if (std::strcmp(id, "counter-open") == 0) return s.meal.counterOpen;
  if (std::strcmp(id, "arena-boss-phase1") == 0) return bossIs(s, 1, BossAttack::Cluck);
  if (std::strcmp(id, "arena-boss-phase2") == 0) return bossIs(s, 2, BossAttack::Scream);
  if (std::strcmp(id, "arena-boss-phase3") == 0) return bossIs(s, 3, BossAttack::TerribleGeometry);
  if (std::strcmp(id, "market-explore") == 0) return s.world.area == AreaId::Market;
  if (std::strcmp(id, "canal-explore") == 0) return s.world.area == AreaId::Canal;
  return false;  // unknown id: the registry and this table must be updated together
}
}  // namespace

int main() {
  // 3. Registry well-formedness.
  for (std::size_t i = 0; i < kEntryStateCount; ++i) {
    const EntryState& e = kEntryStates[i];
    check(e.id != nullptr && e.id[0] != '\0', "entry state has a non-empty id");
    check(e.version >= 1, std::string("entry state ") + (e.id ? e.id : "?") + " has version >= 1");
    for (std::size_t j = 0; j < i; ++j) {
      check(std::strcmp(kEntryStates[j].id, e.id) != 0,
            std::string("entry state id is unique: ") + e.id);
    }
  }

  for (std::size_t i = 0; i < kEntryStateCount; ++i) {
    const EntryState& e = kEntryStates[i];
    const std::string name = e.id;

    // 1. The named state is set.
    const Session src = e.build();
    check(stateMatches(e.id, src), name + ": named state is set");

    // 2. Round-trips through the save codec.
    Session dst;
    std::string detail;
    int passed = 0;
    int failed = 0;
    const bool roundTrip = qaCodecRoundTripSession(src, dst, detail, passed, failed);
    check(roundTrip && failed == 0, name + ": save codec round-trip (" + detail + ")");
    check(passed > 0, name + ": at least one save record was exercised");
    check(stateMatches(e.id, dst), name + ": named state survives the round-trip");

    // 4. Determinism: a second, independent build must produce the same
    // codec result record for record. A fixture that depends on hidden
    // state (uninitialised fields, wall clock, global counters) fails here.
    const Session again = e.build();
    Session dst2;
    std::string detail2;
    int passed2 = 0;
    int failed2 = 0;
    const bool roundTrip2 = qaCodecRoundTripSession(again, dst2, detail2, passed2, failed2);
    check(roundTrip2 == roundTrip && passed2 == passed && failed2 == failed,
          name + ": two independent builds agree on record counts");
    check(detail2 == detail, name + ": two independent builds produce identical codec detail");
  }

  std::printf("%d entry-state checks passed\n", checks - failures);
  return failures == 0 ? 0 : 1;
}

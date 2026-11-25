// Entry-state fixture library (async validation spec, build step 1).
//
// Every test that needs a non-trivial starting point names one of these
// states instead of replaying earlier content. A fixture is plain seeded
// data: it is built in RAM from the same field sets the existing host
// suites already use, it writes no save file, and it changes no save
// format. A fixture whose state stops round-tripping through the codec is
// a filed defect, and only the tests that name that fixture are affected.
//
// Adding a state: append one entry to kEntryStates with a NEW id and
// version 1. Changing a state's contents means bumping its version, so a
// registry entry can name the exact fixture it was observed under.
#pragma once
#include "gameplay/session.h"
#include <cstddef>

namespace ramen {

struct EntryState {
  const char* id;
  int version;
  Session (*build)();
};

// A save-valid campaign identity. A campaign with id 0 is "no campaign" and
// its record is rejected by loadCampaign by design, so every fixture that is
// meant to persist must carry one. QA Lab uses the same convention.
inline void identifyCampaign(Session& s) { s.campaign.campaignId = 1; }

// A Victory result is only save-valid with at least one recorded victory.
inline void recordVictory(Session& s) {
  s.progress.result = RunResult::Victory;
  s.progress.victories = 1;
}

// Mirrors the game's own arrival bookkeeping (World::step area change): the
// area's visited bit is set and its visit count increments. validWorld
// requires the bit and the count to agree, and Market visited for every run.
inline void visitArea(Session& s, AreaId area) {
  const auto index = static_cast<std::size_t>(area);
  s.world.visited |= 1u << static_cast<unsigned>(area);
  s.world.visits[index] = s.world.visits[index] + 1;
  s.world.area = area;
}

// Market opening complete, Worcester Public Market, counter open for a meal.
inline Session entryCounterOpen() {
  Session s;
  identifyCampaign(s);
  s.fortune.page = 3;
  s.opening = MarketOpening::afterOrder();
  recordVictory(s);
  s.arena.targetHealth = 0;
  s.meal.open();
  return s;
}

// Boss fight at phase 1 (Cluck), presence mask 15 (players 0-3), Opening arena.
inline Session entryArenaBossPhase1() {
  Session s;
  identifyCampaign(s);
  s.fortune.page = 3;
  s.opening = MarketOpening::afterOrder();
  s.arena = makeOpeningFight();
  s.arena.setPresence(15);
  s.arena.boss.state = BossState::Execute;
  s.arena.boss.phase = 1;
  s.arena.boss.attack = BossAttack::Cluck;
  return s;
}

// Boss fight at phase 2 (Scream), presence mask 15.
inline Session entryArenaBossPhase2() {
  Session s = entryArenaBossPhase1();
  s.arena.boss.phase = 2;
  s.arena.boss.attack = BossAttack::Scream;
  return s;
}

// Boss fight at phase 3 (TerribleGeometry), presence mask 15.
inline Session entryArenaBossPhase3() {
  Session s = entryArenaBossPhase1();
  s.arena.boss.phase = 3;
  s.arena.boss.attack = BossAttack::TerribleGeometry;
  return s;
}

// Exploring, inside the Market, presence mask 15 (post-Opening).
inline Session entryMarketExplore() {
  Session s;
  identifyCampaign(s);
  s.fortune.page = 3;
  s.opening = MarketOpening::afterOrder();
  s.opening.stage = OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena = makeOpeningFight();
  s.applyBuilds();
  s.arena.setPresence(15);
  s.meal.beginFight();
  recordVictory(s);
  s.world.enter(15);
  visitArea(s, AreaId::Market);
  return s;
}

// Exploring, in the Canal, presence mask 15 (post-Opening). Canal is visited
// through the same bookkeeping as the game's own area change.
inline Session entryCanalExplore() {
  Session s = entryMarketExplore();
  visitArea(s, AreaId::Canal);
  return s;
}

inline constexpr EntryState kEntryStates[] = {
    {"counter-open", 1, entryCounterOpen},
    {"arena-boss-phase1", 1, entryArenaBossPhase1},
    {"arena-boss-phase2", 1, entryArenaBossPhase2},
    {"arena-boss-phase3", 1, entryArenaBossPhase3},
    {"market-explore", 1, entryMarketExplore},
    {"canal-explore", 1, entryCanalExplore},
};

inline constexpr std::size_t kEntryStateCount = sizeof(kEntryStates) / sizeof(kEntryStates[0]);

}  // namespace ramen

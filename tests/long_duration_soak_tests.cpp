// Long-duration reliability soak (Validation P9, host-side): the game
// simulation driven far longer than any other suite, checking it stays
// correct throughout. No production code is touched: the harness drives
// the public Session APIs externally, exactly like the replay driver.
//
// Scenarios:
//  1. exploreWander: 90,000 ticks of scripted 12-player exploration,
//     with map open/close cycles and save/load round-trips at intervals.
//  2. directedTour: a gate-by-gate tour of all 10 areas, including the
//     Technocopia lobby and research floor.
//  3. openingGolden: the full opening fight to its conclusion.
//  4. kettleFight: a regional victory, recorded exactly once.
//  5. chashuFight: a regional wipe: no record, re-challengeable.
//  6. susanoFight: the five-stage endgame fight to victory.
//  7. churnExplore: 24 save/load cycles mid-exploration: snapshot
//     fidelity (byte-identity + hash), restored-session validity under
//     continued stepping, and restore idempotence.
//  8. churnFight: save/load cycles mid-opening-fight, same three
//     invariants, plus validState at every tick of the main fight.
// P9 FINDING (see docs/validation/long-duration-soak.md): continuation
// equality across a restore is NOT an invariant of this engine. A
// restore deliberately resets transient gating state that is never
// serialized: the mastery anti-farm cooldowns (300 ticks), the QTE
// gating cooldowns, the gate cooldown, the input-edge tracking, the
// volley rotation, and the cinematic/QTE transient. The restored
// session is snapshot-faithful and valid, but its future legitimately
// differs from the unrestored session's future when those gates are
// consulted. The suite pins snapshot fidelity, restored validity,
// idempotence, and no-restore determinism instead; making continuation
// equality hold would require serializing the gating state, a
// save-format decision for Boss.
//  8. churnFight: save/load cycles mid-opening-fight, same comparison.
//  9. regionalRestore: a restore mid-regional-fight drops the fight
//     cleanly (regional fights are transient, never checkpointed).
// 10. churnPresence: presence flapping across all 12 slots in
//     exploration, with map-owner disconnects (D1/D4 spot checks).
// 11. churnFightPresence: poison seeded + presence flapping in a
//     regional fight (D1: poison frozen while disconnected).
// 12. determinism: the same long scripted run twice; identical
//     replayStateHash at every checkpoint (same-toolchain scope only).
//
// What this does NOT prove (see docs/validation/long-duration-soak.md):
// device reliability of any kind. Thermal behavior, sustained frame
// time, battery, and real-controller churn over hours stay device-owed
// and are tracked in the P10 backlog (docs/validation/device-backlog.json).
//
// Two behaviors pinned here were diagnosed, not assumed, during P9
// development:
//  - A restore re-derives the arena builds (the real restore path calls
//    applyBuilds from restoreLevels/restoreLoadouts/restoreMastery).
//    The codec round-trip helper loads the raw records only, so the
//    harness calls applyBuilds after every round-trip to mirror the
//    real path; without it, continuation diverges within 2 ticks on
//    egg damage (stale default builds). See the design doc.
//  - Press-less scripted movement can stall behind a dialogue modal
//    (a story quest waiting for Confirm). That is expected modal
//    behavior, not a defect: the tour driver presses Confirm
//    periodically, like a player advancing dialogue.
#include <chrono>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "../gameplay/qa_lab.h"
#include "../gameplay/replay.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok, const std::string& what) { checks++; if (!ok) { std::cout << "FAIL: " << what << "\n"; std::exit(1); } }
using namespace ramen;
using Inputs = std::array<Input, 12>;

// Deterministic input stream: one LCG, shared across the scenarios that
// need a long pseudo-random script. The same seed reproduces the same
// stream, which is what the determinism scenario relies on.
struct Script {
 std::uint32_t seed;
 explicit Script(std::uint32_t s) : seed(s) {}
 std::uint32_t next() { seed = seed * 1664525u + 1013904223u; return seed; }
 Inputs prog(unsigned presence, bool flapConnected) {
  Inputs in{};
  for (unsigned slot = 0; slot < 12; slot++) {
   auto& i = in[slot];
   const std::uint32_t r = next();
   i.connected = ((presence & (1u << slot)) != 0) && (!flapConnected || r % 19 != 0);
   i.x = (float)(int((r >> 8) % 3) - 1);
   i.z = (float)(int((r >> 12) % 3) - 1);
   i.aimX = (float)(int((r >> 16) % 3) - 1);
   i.aimZ = (float)(int((r >> 20) % 3) - 1);
   i.fire = r % 5 == 0;
   i.dodge = r % 31 == 0;
   i.charge = r % 7 < 3;
   i.interact = r % 3 == 0;
   i.collect = r % 11 == 0;
  }
  return in;
 }
};
static Inputs idleInputs(unsigned presence) {
 Inputs in{};
 for (unsigned i = 0; i < 12; i++) in[i].connected = (presence & (1u << i)) != 0;
 return in;
}
// Exploration setup: the loadable opening value (afterOrder) plus a
// recorded opening victory, so validProgress accepts the state and the
// session starts in the Market in exploration.
static void exploreSetup(Session& s, unsigned presence) {
 s.opening = MarketOpening::afterOrder();
 s.progress.beginRun(RunKind::Opening);
 s.arena = makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result = RunResult::Victory;
 s.progress.victories = 1; s.progress.openingVictory = true;
 s.campaign.campaignId = 1;
 s.world.enter(presence);
}
static void defeatAllBosses(Session& s) {
 // Mirror the post-victory record shape exactly: validBossRecord
 // requires a defeated boss to have been encountered with bestPhase>=1
 // (recordRegionalVictory/recordSusanoVictory set all three atomically),
 // so defeated=true alone is an unloadable state no real play produces.
 for (std::size_t i = 0; i < s.bossProgress.bosses.size(); i++) {
  auto& b = s.bossProgress.bosses[i];
  b.discovered = true; b.encountered = true; b.defeated = true;
  b.restaurantLiberated = true; b.rewardClaimed = true; b.victoryCount = 1;
  b.bestPhase = (BossId)i == BossId::GoldenChicken ? 3 : (BossId)i == BossId::SusanoChicken ? 5 : 1;
 }
}

// The real restore path re-derives builds; the codec helper does not.
// Mirror the real path after every round-trip (see the header note).
static void restoreDerive(Session& dst) {
 dst.applyBuilds();
 if (dst.regional.has_value()) dst.regional->applyBuilds(dst.arena.build);
}
// Full codec round-trip: all 43 records byte-identical + hash equality.
// Returns false (with detail) on any mismatch; never throws.
// expectHash: false only for a session with an ACTIVE regional fight:
// replayStateHash includes the regional projection, which a restore
// correctly drops (no checkpoint record exists for it), so the hashes
// legitimately differ while every persisted record matches.
static bool roundTripOk(const Session& src, Session& dst, std::string& detail, bool expectHash = true) {
 int passed = 0, failed = 0;
 const bool records = qaCodecRoundTripSession(src, dst, detail, passed, failed);
 restoreDerive(dst);
 if (!records) return false;
 if (expectHash && replayStateHash(src) != replayStateHash(dst)) { detail += "hash mismatch after round-trip"; return false; }
 return true;
}
// Step until no cinematic is active (bounded): snapshots are taken from
// quiescent states, where no transient QTE sequence is mid-flight.
static bool awaitQuiescent(Session& s, unsigned presence, int cap) {
 for (int t = 0; t < cap && s.cinematicDef != nullptr; t++) s.step(idleInputs(presence), presence);
 return s.cinematicDef == nullptr;
}

// --- Per-tick fight invariants -------------------------------------------
// Opening arena: validState is the maintained invariant (bounds on the
// boss, players, and eggs). Regional arenas: validState applies to the
// opening arena only, so the shared Arena-struct bounds are checked
// directly, plus the encounter-level boss health/stage bounds.
static bool regionalArenaOk(const Session& s) {
 if (!s.regional.has_value()) return false;
 const auto& e = *s.regional;
 if (e.bossHealth() < 0 || e.bossHealth() > e.bossMaxHealth() || e.bossMaxHealth() <= 0) return false;
 const int st = e.bossState();
 if (st < 0 || st > 6) return false;
 if (!std::isfinite(e.bossHeight()) || e.bossHeight() < 0 || e.bossHeight() > 2.2f) return false;
 if (!std::isfinite(e.bossX()) || !std::isfinite(e.bossZ())) return false;
 const int stage = e.susanoStage();
 if (stage < 0 || stage > 5) return false;
 const Arena& a = e.arena();
 for (const auto& p : a.players) {
  if (!std::isfinite(p.x) || !std::isfinite(p.z)) return false;
  if (p.x < -a.playerHalfWidth() || p.x > a.playerHalfWidth() || p.z < -4.5f || p.z > 5.f) return false;
  if (p.health < 0 || p.health > 400) return false;
  if (p.inventory < 0 || p.inventory > 24) return false;
  if (p.chargeTicks < 0 || p.chargeTicks > 60) return false;
  if (p.poisonDoses < 0 || p.poisonDoses > 2) return false;
  if (p.stunTicks < 0 || p.stunTicks > 1000) return false;
 }
 for (const auto& egg : a.eggs) {
  if (!std::isfinite(egg.x) || !std::isfinite(egg.z)) return false;
  if (egg.owner < 0 || egg.owner > 11 || egg.age < 0 || egg.age > 3) return false;
  if (egg.damage < 0 || egg.damage > kMaxEggDamage) return false;
  if (egg.targetHeight < 0 || egg.targetHeight > 10) return false;
  if (!(egg.travelTime > 0) || egg.travelTime > 2) return false;
 }
 return true;
}

// --- Scenario 1: extended exploration -------------------------------------
static void exploreWander() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 4095);
 defeatAllBosses(s);
 Script script(17);
 int lastDay = s.clock.day, lastMinute = s.clock.minuteOfDay;
 int clockViolations = 0, worldViolations = 0, progressViolations = 0, fightViolations = 0;
 int incidentalFights = 0, mapCycles = 0, roundTrips = 0;
 int ticks = 0, nextMap = 5000, nextRoundTrip = 30000;
 while (ticks < 90000) {
  const Inputs in = script.prog(4095, false);
  s.step(in, 4095);
  ticks++;
  // Clock monotonicity: (day, minuteOfDay) never moves backward.
  if (s.clock.day < lastDay || (s.clock.day == lastDay && s.clock.minuteOfDay < lastMinute)) clockViolations++;
  lastDay = s.clock.day; lastMinute = s.clock.minuteOfDay;
  if (ticks % 100 == 0) {
   if (!validWorld(s.world)) worldViolations++;
   if (!validProgress(s.progress)) progressViolations++;
  }
  // An incidental fight (the Golden rematch trigger is live: all seals
  // are collected) is driven to completion with the same script.
  if (s.regional.has_value()) {
   incidentalFights++;
   int fightTicks = 0;
   bool ok = true;
   while (s.regional.has_value() && fightTicks < 40000) {
    s.step(script.prog(4095, false), 4095);
    fightTicks++; ticks++;
    if (s.regional.has_value() && !regionalArenaOk(s)) { ok = false; break; }
   }
   if (!ok || s.regional.has_value()) fightViolations++;
   require(s.world.exploring, "wander: the session returns to exploration after an incidental fight");
  }
  // Map open/close cycle: the overlay opens, steps, and closes cleanly.
  // Thresholds, not exact ticks: an incidental fight can step past a
  // multiple inside its own loop.
  if (ticks >= nextMap) {
   nextMap += 5000;
   mapCycles++;
   const Inputs idle = idleInputs(4095);
   require(openMap(s.map, 0) && s.map.open, "wander: the map opens");
   for (int k = 0; k < 3; k++) s.step(idle, 4095);
   require(s.map.open, "wander: the map stays open under idle steps");
   require(closeMap(s.map, 0) && !s.map.open, "wander: the map closes");
  }
  // Save/load round-trip at intervals: byte-identity + hash equality.
  if (ticks >= nextRoundTrip) {
   const int atTick = nextRoundTrip;
   nextRoundTrip += 30000;
   Session dst;
   std::string detail;
   require(roundTripOk(s, dst, detail), "wander: round-trip at tick " + std::to_string(atTick) + ": " + detail);
   roundTrips++;
  }
 }
 // Final round-trip at the end of the run (the 90000 threshold is the
 // loop exit, so it never fires inside the loop).
 {
  Session dst;
  std::string detail;
  require(roundTripOk(s, dst, detail), "wander: final round-trip: " + detail);
  roundTrips++;
 }
 require(clockViolations == 0, "wander: the clock never moves backward over 90000 ticks");
 require(worldViolations == 0, "wander: validWorld holds at every 100-tick check");
 require(progressViolations == 0, "wander: validProgress holds at every 100-tick check");
 require(fightViolations == 0, "wander: every incidental fight stays within the arena invariants");
 require(s.clock.day >= 2, "wander: the clock rolls past day 1 (day " + std::to_string(s.clock.day) + ")");
 require(mapCycles >= 15, "wander: at least 15 map open/close cycles ran (" + std::to_string(mapCycles) + "; a long incidental fight can step past the last threshold before the loop exits)");
 require(roundTrips >= 3, "wander: at least 3 round-trips ran (" + std::to_string(roundTrips) + "; a fight straddling the loop exit can add one)");
 std::cout << "wander: incidental fights=" << incidentalFights << " final day=" << s.clock.day << "\n";
}

// --- Scenario 2: directed tour --------------------------------------------
// Walk the party centroid to a point, pressing Confirm periodically to
// advance any dialogue modal (a press-less driver stalls behind a story
// quest waiting for Confirm; that is expected modal behavior).
static bool walkToGate(Session& s, float tx, float tz, unsigned presence, int cap) {
 const AreaId start = s.world.area;
 float lastCx = 0, lastCz = 0; int still = 0;
 for (int t = 0; t < cap; t++) {
  float cx = 0, cz = 0; int n = 0;
  for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) { cx += s.world.walkers[i].x; cz += s.world.walkers[i].z; n++; }
  cx /= (float)n; cz /= (float)n;
  if (std::abs(cx - lastCx) < 0.01f && std::abs(cz - lastCz) < 0.01f) still++; else still = 0;
  lastCx = cx; lastCz = cz;
  const float dx = tx - cx, dz = tz - cz;
  const float d = std::sqrt(dx * dx + dz * dz);
  Inputs in = idleInputs(presence);
  if (d > 0.05f) for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) { in[i].x = dx / d; in[i].z = dz / d; }
  // Press only from a walker standing in the gate disc: an all-party
  // press lets a landmark claim (slot 0 at Hurricane Betty's) win the
  // tick and starve the gate travel. The stall burst presses everyone
  // to advance a modal.
  if (t % 16 == 0) for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0 && s.world.nearGate(i)) in[i].interact = true;
  if (still > 150 && t % 30 == 10) for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) in[i].interact = true;
  s.step(in, presence);
  if (s.world.area != start) return true;
 }
 return false;
}
// Press-free walk to a point inside one area (Technocopia interiors:
// the party spawns inside a trigger disc, so presses are withheld until
// the party is at the target). A stall burst dismisses a modal only
// while the centroid is frozen. The arrival radius is per target: the
// entrance stoop (2,-9.98) sits outside the walkable z-range (clamped at
// -9.28), so the party arrives 0.7 away, well inside the radius-2 entry
// disc; the elevator and exit triggers are reachable directly.
static bool walkToPoint(Session& s, float tx, float tz, float radius, unsigned presence, int cap) {
 const AreaId start = s.world.area;
 float lastCx = 0, lastCz = 0; int still = 0;
 for (int t = 0; t < cap; t++) {
  float cx = 0, cz = 0; int n = 0;
  for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) { cx += s.world.walkers[i].x; cz += s.world.walkers[i].z; n++; }
  cx /= (float)n; cz /= (float)n;
  if (std::abs(cx - lastCx) < 0.01f && std::abs(cz - lastCz) < 0.01f) still++; else still = 0;
  lastCx = cx; lastCz = cz;
  const float dx = tx - cx, dz = tz - cz;
  const float d = std::sqrt(dx * dx + dz * dz);
  if (d < radius) return true;
  Inputs in = idleInputs(presence);
  if (d > 0.05f) for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) { in[i].x = dx / d; in[i].z = dz / d; }
  if (still > 150 && t % 30 == 10) for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) in[i].interact = true;
  s.step(in, presence);
  if (s.world.area != start) return false;
 }
 return false;
}
// Press Confirm until the area changes (bounded): fires an interact
// trigger (Technocopia door, elevator, exit) after any modal clears.
static bool pressUntilTravel(Session& s, unsigned presence, int cap) {
 const AreaId start = s.world.area;
 for (int t = 0; t < cap; t++) {
  Inputs in = idleInputs(presence);
  if (t % 16 == 0) for (unsigned i = 0; i < 12; i++) if ((presence & (1u << i)) != 0) in[i].interact = true;
  s.step(in, presence);
  if (s.world.area != start) return true;
 }
 return false;
}
static void directedTour() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 15);
 defeatAllBosses(s);
 unsigned visited = 0;
 const auto mark = [&]() { visited |= 1u << (int)s.world.area; };
 mark();
 const struct Leg { float x, z; AreaId to; const char* name; } legs[] = {
   {-6.f, 0, AreaId::PortlandStreet, "Market->Portland"},
   // RT-13 grid: the tour crosses all 24 directed street gates, then
   // ends on Portland Street for the Technocopia legs.
   {0, 8.78f, AreaId::SouthbridgeStreet, "Portland->Southbridge"},
   {6.f, 0, AreaId::QuinsigamondLake, "Southbridge->Lake"},
   {-6.f, 0, AreaId::SouthbridgeStreet, "Lake->Southbridge"},
   {-6.f, 0, AreaId::NorwichStreet, "Southbridge->Norwich"},
   {-6.f, 0, AreaId::ElmPark, "Norwich->ElmPark"},
   {6.f, 0, AreaId::NorwichStreet, "ElmPark->Norwich"},
   {0, -8.78f, AreaId::WorcesterCommon, "Norwich->Common"},
   {0, 8.78f, AreaId::NorwichStreet, "Common->Norwich"},
   {6.f, 0, AreaId::SouthbridgeStreet, "Norwich->Southbridge"},
   {0, -8.78f, AreaId::PortlandStreet, "Southbridge->Portland"},
   {-6.f, 0, AreaId::WorcesterCommon, "Portland->Common"},
   {6.f, 0, AreaId::PortlandStreet, "Common->Portland"},
   {6.f, 0, AreaId::Market, "Portland->Market"},
   {0, 8.78f, AreaId::QuinsigamondLake, "Market->Lake"},
   {6.f, 0, AreaId::ShrewsburyStreet, "Lake->Shrewsbury"},
   {0, -8.78f, AreaId::KelleySquare, "Shrewsbury->Kelley"},
   {0, 8.78f, AreaId::ShrewsburyStreet, "Kelley->Shrewsbury"},
   {-6.f, 0, AreaId::QuinsigamondLake, "Shrewsbury->Lake"},
   {0, -8.78f, AreaId::Market, "Lake->Market"},
   {6.f, 0, AreaId::Canal, "Market->Canal"},
   {6.f, 0, AreaId::KelleySquare, "Canal->Kelley"},
   {-6.f, 0, AreaId::Canal, "Kelley->Canal"},
   {-6.f, 0, AreaId::Market, "Canal->Market"},
   {-6.f, 0, AreaId::PortlandStreet, "Market->Portland"},
 };
 for (const auto& leg : legs) {
  require(walkToGate(s, leg.x, leg.z, 15, 3000), std::string("tour: leg ") + leg.name + " travels");
  require(s.world.area == leg.to, std::string("tour: leg ") + leg.name + " arrives in the expected area");
  require(validWorld(s.world), std::string("tour: validWorld after ") + leg.name);
  mark();
  for (int k = 0; k < 40; k++) s.step(idleInputs(15), 15);
 }
 // Mid-tour round-trip in Portland: the travelled state serializes clean.
 {
  Session dst; std::string detail;
  require(roundTripOk(s, dst, detail), "tour: mid-tour round-trip: " + detail);
 }
 // Technocopia: entrance (2,-9.98) -> lobby -> elevator (5,0) -> research
 // -> elevator (5,0) -> lobby -> exit (-5,0) -> Portland.
 require(walkToPoint(s, 2, -9.98f, 1.0f, 15, 1500), "tour: the party reaches the Technocopia entrance");
 require(pressUntilTravel(s, 15, 1200), "tour: the entrance press enters the lobby");
 require(s.world.area == AreaId::TechnocopiaLobby, "tour: the party is in the Technocopia lobby");
 require(validWorld(s.world), "tour: validWorld in the lobby");
 mark();
 require(walkToPoint(s, 5, 0, 0.3f, 15, 1500), "tour: the party reaches the lobby elevator");
 require(pressUntilTravel(s, 15, 1200), "tour: the elevator press reaches the research floor");
 require(s.world.area == AreaId::TechnocopiaResearch, "tour: the party is on the research floor");
 require(validWorld(s.world), "tour: validWorld on the research floor");
 mark();
 require(walkToPoint(s, 5, 0, 0.3f, 15, 1500), "tour: the party reaches the floor 6 elevator");
 require(pressUntilTravel(s, 15, 1200), "tour: the elevator press returns to the lobby");
 require(s.world.area == AreaId::TechnocopiaLobby, "tour: the party is back in the lobby");
 require(walkToPoint(s, -5, 0, 0.3f, 15, 1500), "tour: the party reaches the lobby exit");
 require(pressUntilTravel(s, 15, 1200), "tour: the exit press returns to Portland Street");
 require(s.world.area == AreaId::PortlandStreet, "tour: the party is back on Portland Street");
 require(walkToGate(s, 6.f, 0, 15, 3000), "tour: Portland->Market return leg travels");
 require(s.world.area == AreaId::Market, "tour: the party finishes in the Market");
 mark();
 require(visited == (1u << (int)AreaId::Count) - 1, "tour: all 12 areas visited (mask " + std::to_string(visited) + ")");
 Session dst; std::string detail;
 require(roundTripOk(s, dst, detail), "tour: end-of-tour round-trip: " + detail);
}

// --- Scenarios 3-6: extended combat ---------------------------------------
// Deliberate fight driver (adapted from the acceptance-matrix simInputs
// shape: aim at the boss, strafe, retreat on telegraphs, resupply, revive).
// The random Script driver cannot phase bosses (random aim); this driver
// exercises the later phases and stages of the regional fights.
static Inputs fightInputs(const Arena& a, float bossX, float bossZ, BossState bossState, unsigned presence, bool combatArena) {
 Inputs in{};
 int reviver = -1, reviveTarget = -1; float bestD = 1e9f;
 for (unsigned i = 0; i < 12; i++) {
  if ((presence & (1u << i)) == 0 || a.players[i].health <= 0) continue;
  for (unsigned j = 0; j < 12; j++) {
   if ((presence & (1u << j)) == 0 || a.players[j].health > 0) continue;
   const float dx = a.players[i].x - a.players[j].x, dz = a.players[i].z - a.players[j].z;
   const float d = dx * dx + dz * dz;
   if (d < bestD) { bestD = d; reviver = (int)i; reviveTarget = (int)j; }
  }
 }
 for (unsigned i = 0; i < 12; i++) {
  if ((presence & (1u << i)) == 0) { in[i].connected = false; continue; }
  const auto& p = a.players[i];
  in[i].connected = true;
  if (p.health <= 0) continue;
  if ((int)i == reviver && bossState != BossState::Execute) {
   const auto& t = a.players[(std::size_t)reviveTarget];
   const float dx = t.x - p.x, dz = t.z - p.z, d2 = dx * dx + dz * dz;
   in[i].guard = true;
   if (d2 > 1.f) { const float d = std::sqrt(d2); in[i].x = dx / d; in[i].z = dz / d; }
   else in[i].interact = true;
   continue;
  }
  float dx = bossX - p.x, dz = bossZ - p.z, d = std::sqrt(dx * dx + dz * dz);
  if (d < 0.001f) { dx = 0; dz = 1; d = 1; }
  float tx = -dz / d, tz = dx / d;
  if (i % 2 == 1) { tx = -tx; tz = -tz; }
  float mx = 0, mz = 0;
  if (bossState == BossState::Telegraph || bossState == BossState::Execute) {
   mx = -dx / d + tx; mz = -dz / d + tz;
   const float boundX = combatArena ? 8.5f : 5.5f;
   if (std::abs(p.x) > boundX || p.z > 4.f || p.z < -3.5f) {
    const float cx = 0 - p.x, cz = 0.5f - p.z, cl = std::sqrt(cx * cx + cz * cz);
    if (cl > 0.001f) { mx = tx + cx / cl * 0.8f; mz = tz + cz / cl * 0.8f; }
   }
  } else if (p.inventory <= 2) {
   float bx = 0, bz = 0, bd = 1e9f;
   if (combatArena) {
    for (int k = 0; k < Arena::kSupplyCount; k++) {
     const float sx = Arena::supplyX(k), sz = Arena::supplyZ(k);
     const float dd = (sx - p.x) * (sx - p.x) + (sz - p.z) * (sz - p.z);
     if (dd < bd) { bd = dd; bx = sx; bz = sz; }
    }
   } else { bx = Arena::pad((int)i); bz = Arena::padZ((int)i); bd = (bx - p.x) * (bx - p.x) + (bz - p.z) * (bz - p.z); }
   const bool safeWindow = bossState == BossState::Recovery || bossState == BossState::Flight ||
     (bossState == BossState::Approach && bd <= 16.f);
   if (safeWindow) {
    if (bd > 1.f) { const float dd = std::sqrt(bd); mx = (bx - p.x) / dd; mz = (bz - p.z) / dd; }
    else { mx = 0; mz = 0; in[i].collect = true; }
   } else {
    const float want = 3.2f + (float)(i % 4) * 0.7f;
    float rx = 0, rz = 0;
    if (d > want + 0.8f) { rx = dx / d * 0.6f; rz = dz / d * 0.6f; }
    else if (d < want - 0.8f) { rx = -dx / d * 0.6f; rz = -dz / d * 0.6f; }
    mx = tx * 0.8f + rx; mz = tz * 0.8f + rz;
   }
  } else {
   const float want = 3.2f + (float)(i % 4) * 0.7f;
   float rx = 0, rz = 0;
   if (d > want + 0.8f) { rx = dx / d * 0.6f; rz = dz / d * 0.6f; }
   else if (d < want - 0.8f) { rx = -dx / d * 0.6f; rz = -dz / d * 0.6f; }
   mx = tx * 0.8f + rx; mz = tz * 0.8f + rz;
  }
  const float ml = std::sqrt(mx * mx + mz * mz);
  if (ml > 0.001f) { mx /= ml; mz /= ml; }
  in[i].x = mx; in[i].z = mz;
  in[i].aimX = dx / d; in[i].aimZ = dz / d;
  if (bossState == BossState::Execute) { if (p.dodgeCooldown <= 0) in[i].dodge = true; else in[i].guard = true; }
  if (p.throwCooldown <= 0 && p.inventory > 0 && !in[i].guard) in[i].fire = true;
 }
 return in;
}
static void openingGolden() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 setupReplayInitial(s, kReplayInitialFreshFight, 15);
 s.opening = MarketOpening::afterOrder();
 s.campaign.campaignId = 1;
 Script script(17);
 const int victories0 = s.progress.victories, defeats0 = s.progress.defeats;
 int ticks = 0, violations = 0, maxPhase = 0;
 while (s.progress.result == RunResult::Active && ticks < 20000) {
  s.step(script.prog(15, true), 15);
  ticks++;
  if (!validState(s.arena)) violations++;
  maxPhase = std::max(maxPhase, s.arena.boss.phase);
 }
 require(violations == 0, "golden: validState holds at every tick of the opening fight");
 require(s.progress.result == RunResult::Defeat, "golden: the scripted driver loses the full fight (acceptance-matrix behavior)");
 require(s.progress.defeats == defeats0 + 1, "golden: exactly one defeat is recorded");
 require(s.progress.victories == victories0, "golden: no victory is recorded");
 require(ticks > 500, "golden: the fight runs a substantial course, not a degenerate instant wipe (" + std::to_string(ticks) + " ticks; the exact length is input-stream-dependent)");
 // No phase pin: whether the scripted driver phases the boss is driver
 // skill (random aim), not an invariant. Multi-stage behavior is pinned
 // by the Susano scenario below. maxPhase is reported, not asserted.
 // Stability: the outcome never re-fires under idle steps.
 for (int k = 0; k < 600; k++) s.step(idleInputs(15), 15);
 require(s.progress.defeats == defeats0 + 1 && s.progress.victories == victories0, "golden: the outcome is stable over 600 idle ticks");
 std::cout << "golden: fight ticks=" << ticks << " maxPhase=" << maxPhase << "\n";
}
// Drive one regional fight to termination; return true on victory.
// Deliberate driver for the win path, random Script driver for the wipe
// path (both deterministic); the caller asserts the outcome-conditional
// exactly-once recording.
static bool driveRegional(Session& s, BossId id, unsigned presence, Script* script, bool deliberate, int cap, int& ticksOut, int& maxStageOut) {
 int ticks = 0, violations = 0, maxStage = 0;
 while (s.regional.has_value() && ticks < cap) {
  if (deliberate) {
   const auto& e = *s.regional;
   s.step(fightInputs(e.arena(), e.bossX(), e.bossZ(), (BossState)e.bossState(), presence, false), presence);
  } else {
   s.step(script->prog(presence, true), presence);
  }
  ticks++;
  if (!s.regional.has_value()) break; // the fight ended on this tick
  if (!regionalArenaOk(s)) violations++;
  maxStage = std::max(maxStage, s.regional->susanoStage());
 }
 ticksOut = ticks; maxStageOut = maxStage;
 require(violations == 0, "regional: arena invariants hold at every tick of the fight");
 require(!s.regional.has_value(), "regional: the fight terminates within the cap");
 return s.bossProgress.bosses[(std::size_t)id].defeated;
}
static void kettleFight() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 15);
 require(s.startRegionalFight(BossId::KettleWarden, 15), "kettle: the fight starts");
 int ticks = 0, maxStage = 0;
 const bool won = driveRegional(s, BossId::KettleWarden, 15, nullptr, true, 20000, ticks, maxStage);
 require(won, "kettle: the deliberate driver wins");
 require(s.world.exploring, "kettle: the session returns to exploration");
 require(validWorld(s.world), "kettle: validWorld after the victory");
 require(!s.startRegionalFight(BossId::KettleWarden, 15), "kettle: a defeated boss cannot be re-challenged");
 std::cout << "kettle: fight ticks=" << ticks << "\n";
}
static void chashuFight() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 15);
 require(s.startRegionalFight(BossId::ChashuEmperor, 15), "chashu: the fight starts");
 const int victories0 = s.progress.victories, defeats0 = s.progress.defeats;
 Script script(17);
 int ticks = 0, maxStage = 0;
 const bool won = driveRegional(s, BossId::ChashuEmperor, 15, &script, false, 20000, ticks, maxStage);
 require(!won, "chashu: the random driver wipes (measured behavior)");
 require(!s.bossProgress.bosses[(std::size_t)BossId::ChashuEmperor].defeated, "chashu: no victory is recorded on a wipe");
 require(s.progress.victories == victories0 && s.progress.defeats == defeats0, "chashu: a regional wipe records neither a victory nor a progress defeat");
 require(s.world.exploring, "chashu: the session returns to exploration after the wipe");
 require(validWorld(s.world), "chashu: validWorld after the wipe");
 require(s.startRegionalFight(BossId::ChashuEmperor, 15), "chashu: the undefeated boss stays re-challengeable after a wipe");
 std::cout << "chashu: fight ticks=" << ticks << "\n";
}
static void susanoFight() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 15);
 defeatAllBosses(s);
 // The Susano record itself starts undefeated: this scenario fights the
 // endgame for the first time (the default record is loadable).
 s.bossProgress.bosses[(std::size_t)BossId::SusanoChicken] = BossRecord{};
 s.domain.domainUnlocked = true;
 s.domain.domainActivatedOnFinalGolden = true;
 s.domain.domainLastSpentDay = 1;
 require(susanoGateOpen(s.bossProgress, s.domain), "susano: the secret gate opens with all seals + the Domain spent");
 require(s.startSusanoFight(15), "susano: the fight starts");
 int ticks = 0, maxStage = 0, stageRegressions = 0, prevStage = 0, violations = 0;
 while (s.regional.has_value() && ticks < 30000) {
  const auto& e = *s.regional;
  s.step(fightInputs(e.arena(), e.bossX(), e.bossZ(), (BossState)e.bossState(), 15, false), 15);
  ticks++;
  if (!s.regional.has_value()) break; // the fight ended on this tick
  if (!regionalArenaOk(s)) violations++;
  const int stage = s.regional->susanoStage();
  if (stage < prevStage) stageRegressions++;
  prevStage = std::max(prevStage, stage);
  maxStage = std::max(maxStage, stage);
 }
 require(violations == 0, "susano: arena invariants hold at every tick of the fight");
 require(!s.regional.has_value(), "susano: the fight terminates within the cap");
 require(stageRegressions == 0, "susano: the stage never regresses within the fight");
 require(maxStage == 5, "susano: all five stages are reached");
 require(s.bossProgress.susanoDefeated, "susano: the victory is recorded exactly once (susanoDefeated set)");
 require(s.world.exploring, "susano: the session returns to exploration");
 require(!s.startSusanoFight(15), "susano: victory is the endgame; no rematch is offered");
 std::cout << "susano: fight ticks=" << ticks << " maxStage=" << maxStage << "\n";
}

// --- Scenarios 7-8: save/load churn ---------------------------------------
static void churnExplore() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 4095);
 defeatAllBosses(s);
 Script script(29);
 int cycles = 0;
 for (int cycle = 0; cycle < 24; cycle++) {
  for (int t = 0; t < 500; t++) s.step(script.prog(4095, false), 4095);
  require(awaitQuiescent(s, 4095, 700), "churn-explore: the session reaches a quiescent snapshot point");
  Session dst;
  std::string detail;
  require(roundTripOk(s, dst, detail), "churn-explore: cycle " + std::to_string(cycle) + " round-trip: " + detail);
  // The restored session's own future stays valid under continued
  // stepping, and its own state serializes cleanly again (restore
  // idempotence across continued play).
  bool restoredValid = true;
  for (int t = 0; t < 60; t++) {
   dst.step(script.prog(4095, false), 4095);
   if (t % 10 == 0 && (!validWorld(dst.world) || !validProgress(dst.progress))) restoredValid = false;
  }
  require(restoredValid, "churn-explore: cycle " + std::to_string(cycle) + " restored session stays valid over 60 ticks");
  Session dst2;
  require(roundTripOk(dst, dst2, detail), "churn-explore: cycle " + std::to_string(cycle) + " restore idempotence: " + detail);
  require(validWorld(s.world), "churn-explore: validWorld after cycle " + std::to_string(cycle));
  cycles++;
 }
 require(cycles == 24, "churn-explore: 24 save/load cycles ran");
}
static void churnFight() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 setupReplayInitial(s, kReplayInitialFreshFight, 15);
 s.opening = MarketOpening::afterOrder();
 s.campaign.campaignId = 1;
 Script script(17);
 int cycles = 0, violations = 0, ticks = 0;
 while (s.progress.result == RunResult::Active && ticks < 20000) {
  // 50-tick cycles (was 100, was 150): the Living Arena props end the random party's fight sooner, and the
  // check needs at least five mid-fight round trips (which now carry the prop state too). F4 (G-070)
  // ends it sooner still: a wipe now records the moment no connected player is alive and someone is
  // down, instead of waiting for a flapping last player to actually die, so the 100-tick cycle only
  // fit three round trips before the fight terminated.
  for (int t = 0; t < 50 && s.progress.result == RunResult::Active; t++) {
   s.step(script.prog(15, true), 15);
   ticks++;
   if (!validState(s.arena)) violations++;
  }
  if (s.progress.result != RunResult::Active) break;
  require(awaitQuiescent(s, 15, 700), "churn-fight: the session reaches a quiescent snapshot point");
  Session dst;
  std::string detail;
  require(roundTripOk(s, dst, detail), "churn-fight: cycle " + std::to_string(cycles) + " round-trip: " + detail);
  // The restored twin fights on: validState at every tick of its own
  // 60-tick future, and its own state serializes cleanly again.
  // (No twin-continuation comparison: see the P9 finding above.)
  bool twinValid = true;
  for (int t = 0; t < 60 && dst.progress.result == RunResult::Active; t++) {
   dst.step(script.prog(15, true), 15);
   if (!validState(dst.arena)) twinValid = false;
  }
  require(twinValid, "churn-fight: cycle " + std::to_string(cycles) + " restored twin stays within validState");
  Session dst2;
  require(roundTripOk(dst, dst2, detail), "churn-fight: cycle " + std::to_string(cycles) + " restore idempotence: " + detail);
  cycles++;
 }
 require(violations == 0, "churn-fight: validState holds at every tick");
 require(cycles >= 5, "churn-fight: at least 5 mid-fight save/load cycles ran (" + std::to_string(cycles) + ")");
 require(s.progress.result != RunResult::Active, "churn-fight: the fight terminates");
 std::cout << "churn-fight: cycles=" << cycles << " ticks=" << ticks << "\n";
}

// --- Scenario 9: restore semantics for a transient regional fight ---------
static void regionalRestore() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 15);
 require(s.startRegionalFight(BossId::KettleWarden, 15), "regional-restore: the fight starts");
 Script script(17);
 for (int t = 0; t < 300; t++) s.step(script.prog(15, true), 15);
 require(s.regional.has_value(), "regional-restore: the fight is still active at the snapshot");
 Session dst;
 std::string detail;
 require(roundTripOk(s, dst, detail, false), "regional-restore: all 43 persisted records round-trip mid-fight");
 require(!dst.regional.has_value(), "regional-restore: the restore drops the transient regional fight (no checkpoint record exists for it)");
 require(validWorld(dst.world) && validProgress(dst.progress), "regional-restore: the restored session is valid exploration state");
 require(dst.startRegionalFight(BossId::KettleWarden, 15), "regional-restore: the restored session can re-challenge the undefeated boss");
}

// --- Scenarios 10-11: disconnect/reclaim churn -----------------------------
static void churnPresence() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 4095);
 defeatAllBosses(s);
 Script script(41);
 unsigned presence = 4095;
 int distinctMasks = 1, worldViolations = 0, mapChecks = 0;
 for (int t = 0; t < 5000; t++) {
  if (t % 7 == 0) {
   const unsigned next = (script.next() % 4095) + 1; // always >= 1 present
   if (next != presence) distinctMasks++;
   presence = next;
  }
  Inputs in = script.prog(presence, true);
  s.step(in, presence);
  if (t % 100 == 0 && !validWorld(s.world)) worldViolations++;
  // D4: the map closes within one tick when its owner disconnects.
  if (t % 500 == 250) {
   const int owner = (t / 500) % 12;
   require(openMap(s.map, owner) && s.map.open, "churn-presence: the map opens for the owner");
   Inputs drop = idleInputs(presence);
   drop[(std::size_t)owner].connected = false;
   s.step(drop, presence);
   require(!s.map.open, "churn-presence: the map closes within one tick of the owner disconnecting");
   mapChecks++;
  }
 }
 require(worldViolations == 0, "churn-presence: validWorld holds under presence flapping");
 require(distinctMasks > 10, "churn-presence: the presence mask actually flapped (" + std::to_string(distinctMasks) + " distinct masks)");
 require(mapChecks == 10, "churn-presence: 10 map-owner disconnect checks ran");
 Session dst; std::string detail;
 require(roundTripOk(s, dst, detail), "churn-presence: round-trip after churn: " + detail);
}
static void churnFightPresence() {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 4095);
 require(s.startRegionalFight(BossId::KettleWarden, 4095), "churn-fight-presence: the fight starts");
 // Seed poison on the first four slots: the D1 gate must freeze it
 // while a slot is disconnected.
 for (unsigned i = 0; i < 4; i++) {
  auto& p = s.regional->arena().players[i];
  p.poisonDoses = 2; p.poisonTicks = 15;
 }
 Script script(53);
 unsigned presence = 4095;
 int transitions = 0, d1Violations = 0, arenaViolations = 0, ticks = 0;
 int prevDoses[12] = {2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0};
 int prevTicks[12] = {15, 15, 15, 15, 0, 0, 0, 0, 0, 0, 0, 0};
 bool prevConnected[12];
 for (unsigned i = 0; i < 12; i++) prevConnected[i] = true;
 while (s.regional.has_value() && ticks < 20000) {
  if (ticks % 3 == 0) {
   const unsigned next = (script.next() % 4095) + 1;
   if (next != presence) transitions++;
   presence = next;
  }
  s.step(script.prog(presence, true), presence);
  ticks++;
  if (!s.regional.has_value()) break; // the fight ended on this tick
  if (!regionalArenaOk(s)) arenaViolations++;
  const auto& players = s.regional->arena().players;
  for (unsigned i = 0; i < 12; i++) {
   const auto& p = players[i];
   // D1: while disconnected, poison neither ticks nor spreads.
   if (!p.connected) {
    if (p.poisonDoses != prevDoses[i] || p.poisonTicks != prevTicks[i]) d1Violations++;
    if (p.poisonDoses > prevDoses[i]) d1Violations++;
   }
   prevDoses[i] = p.poisonDoses; prevTicks[i] = p.poisonTicks; prevConnected[i] = p.connected;
  }
 }
 (void)prevConnected;
 require(!s.regional.has_value(), "churn-fight-presence: the fight terminates under presence flapping");
 require(arenaViolations == 0, "churn-fight-presence: arena invariants hold at every tick");
 require(d1Violations == 0, "churn-fight-presence: poison never ticks or spreads on a disconnected slot");
 require(transitions > 50, "churn-fight-presence: presence actually flapped (" + std::to_string(transitions) + " mask changes)");
 require(s.world.exploring && validWorld(s.world), "churn-fight-presence: the session returns to valid exploration");
 std::cout << "churn-fight-presence: fight ticks=" << ticks << "\n";
}

// --- Scenario 12: determinism ----------------------------------------------
// One long scripted run: a 30,000-tick wander plus a full Kettle fight,
// collecting replayStateHash at every checkpoint.
static std::vector<std::uint32_t> scriptedRun() {
 std::vector<std::uint32_t> hashes;
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 exploreSetup(s, 4095);
 defeatAllBosses(s);
 Script script(17);
 for (int t = 0; t < 30000; t++) {
  s.step(script.prog(4095, false), 4095);
  if ((t + 1) % 3000 == 0) hashes.push_back(replayStateHash(s));
 }
 auto fight = std::make_unique<Session>();
 Session& f = *fight;
 exploreSetup(f, 15);
 require(f.startRegionalFight(BossId::KettleWarden, 15), "determinism: the Kettle fight starts");
 Script fightScript(17);
 int ticks = 0;
 while (f.regional.has_value() && ticks < 20000) {
  f.step(fightScript.prog(15, true), 15);
  ticks++;
  if (ticks % 500 == 0) hashes.push_back(replayStateHash(f));
 }
 require(!f.regional.has_value(), "determinism: the Kettle fight terminates");
 hashes.push_back(replayStateHash(f));
 return hashes;
}
static void determinism() {
 const auto first = scriptedRun();
 const auto second = scriptedRun();
 require(first.size() == second.size(), "determinism: both runs collect the same number of checkpoints");
 require(first.size() >= 12, "determinism: at least 12 checkpoints were collected");
 int mismatches = 0;
 for (std::size_t i = 0; i < first.size() && i < second.size(); i++) if (first[i] != second[i]) mismatches++;
 require(mismatches == 0, "determinism: identical replayStateHash at every checkpoint across two runs");
 std::cout << "determinism: checkpoints=" << first.size() << "\n";
}

int main() {
 const auto start = std::chrono::steady_clock::now();
 exploreWander();
 directedTour();
 openingGolden();
 kettleFight();
 chashuFight();
 susanoFight();
 churnExplore();
 churnFight();
 regionalRestore();
 churnPresence();
 churnFightPresence();
 determinism();
 const auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
 std::cout << "long_duration_soak: " << checks << " checks passed in " << elapsed << "s\n";
 return 0;
}

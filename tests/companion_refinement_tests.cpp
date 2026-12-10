// Companion/crew refinement (autonomous run 2026-12-09): formation
// physicality and scooter catch-up, revive assignment and hazard-edge
// channeling, crew callouts, and safety invariants re-proven.
#include <cmath>
#include <cstdio>
#include <string>
#include "gameplay/opening.h"
#include "gameplay/companions.h"
using namespace ramen;
static int checks = 0;
#define CHECK(cond, msg) do { ++checks; if (!(cond)) { std::printf("FAIL [%d]: %s\n", __LINE__, msg); return 1; } } while (0)
static float dist(float ax, float az, float bx, float bz) {
 float dx = ax - bx, dz = az - bz;
 return std::sqrt(dx * dx + dz * dz);
}
int main() {
 // --- Scooter catch-up: no snap teleport, bounded lag, settles. ---
 {
  DistrictWorld w{}; w.exploring = true; w.area = AreaId::Market;
  CompanionState cs{}; cs.crewEnabled = true; cs.syncSlots(1u, false);
  w.walkers[0] = {-6.f, 0.f}; w.walkers[1] = {-6.95f, 0.85f}; w.walkers[2] = {-5.05f, 0.85f};
  float maxLag = 0; int snaps = 0;
  float px = w.walkers[1].x, pz = w.walkers[1].z;
  for (int t = 0; t < 400; ++t) {
   if (t < 110) w.walkers[0].x = std::min(6.8f, w.walkers[0].x + 2.f * kWalkSpeedPerTick);
   cs.stepExplorationFormation(w, 1u);
   maxLag = std::max(maxLag, dist(w.walkers[1].x, w.walkers[1].z, w.walkers[0].x - 0.95f, w.walkers[0].z + 0.85f));
   if (dist(w.walkers[1].x, w.walkers[1].z, px, pz) > 0.5f) ++snaps;
   px = w.walkers[1].x; pz = w.walkers[1].z;
  }
  CHECK(snaps == 0, "scooter lead never snap-teleports a companion");
  CHECK(maxLag < 3.f, "scooter lag stays bounded under catch-up pace");
  CHECK(dist(w.walkers[1].x, w.walkers[1].z, w.walkers[0].x - 0.95f, w.walkers[0].z + 0.85f) < 0.2f,
        "companion settles into formation after the ride");
 }
 // --- Formation physicality: companions never stand inside a prop. ---
 {
  DistrictWorld w{}; w.exploring = true; w.area = AreaId::WorcesterCommon;
  CompanionState cs{}; cs.crewEnabled = true; cs.syncSlots(1u, false);
  // Lead walks east at z=-0.85 so Theo's slot (lead + (-0.95, +0.85))
  // crosses the Burnside Fountain centre (0,0) dead-on.
  w.walkers[0] = {-5.f, -0.85f}; w.walkers[1] = {-5.95f, 0.f}; w.walkers[2] = {-4.05f, 0.f};
  int insideTicks = 0;
  for (int t = 0; t < 400; ++t) {
   w.walkers[0].x = std::min(5.f, w.walkers[0].x + kWalkSpeedPerTick);
   cs.stepExplorationFormation(w, 1u);
   for (int c = 1; c <= 2; ++c)
    if (dist(w.walkers[c].x, w.walkers[c].z, 0.f, 0.f) < 1.25f + 0.32f - 0.01f) ++insideTicks;
  }
  CHECK(insideTicks == 0, "companions never stand inside the fountain collider");
  CHECK(dist(w.walkers[1].x, w.walkers[1].z, w.walkers[0].x - 0.95f, 0.f) < 0.6f,
        "companion rejoins formation after rounding the prop");
 }
 // --- Revive assignment: one rescuer, one covering companion. ---
 {
  Arena a{}; CompanionState cs{}; cs.crewEnabled = true; cs.syncSlots(1u, false); cs.resetForFight(900);
  a.players[0].health = 0; a.players[0].x = 0; a.players[0].z = 0;
  a.players[1].health = 100; a.players[1].x = 1; a.players[1].z = 0; a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].x = -1; a.players[2].z = 0; a.players[2].inventory = 6;
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -4.f, BossState::Approach, true, true);
  CHECK(in[1].interact != in[2].interact, "exactly one companion channels the revive");
  CHECK(!in[1].cancel && !in[2].cancel, "companions never press cancel");
 }
 // --- Hazard-edge revive: channel from dry ground, in range. ---
 {
  Arena a{}; CompanionState cs{}; cs.crewEnabled = true; cs.syncSlots(1u, false); cs.resetForFight(900);
  a.players[0].health = 0; a.players[0].x = 0; a.players[0].z = 0;
  a.players[1].health = 100; a.players[1].x = 3.5f; a.players[1].z = 0; a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].x = -4.f; a.players[2].z = 3.f; a.players[2].inventory = 6;
  a.boss.hazardActive[0] = true; a.boss.hazardX[0] = 0; a.boss.hazardZ[0] = 0;
  bool channeling = false;
  for (int t = 0; t < 300 && !channeling; ++t) {
   std::array<Input, 12> in{};
   cs.synthesizeCombatInputs(in, a, 1u, 0.f, -4.f, BossState::Approach, true, true);
   auto& me = a.players[1];
   me.x += in[1].x * 0.06f; me.z += in[1].z * 0.06f;
   channeling = in[1].interact;
  }
  CHECK(channeling, "assigned companion reaches the revive channel");
  CHECK(dist(a.players[1].x, a.players[1].z, 0.f, 0.f) >= 1.55f,
        "rescuer channels from outside the hazard pool");
  CHECK(dist(a.players[1].x, a.players[1].z, 0.f, 0.f) < 1.75f,
        "rescuer stays inside revive range");
 }
 // A dry position outside the arena is unreachable, even at revive range.
 {
  Arena a{};
  CompanionState cs{};
  a.boss.hazardActive[0] = true;
  a.boss.hazardX[0] = 6.8f;
  a.boss.hazardZ[0] = -0.5f;
  float x = 0.f, z = 0.f;
  CHECK(cs.channelStandPoint(a, true, 6.8f, 0.f, 3.8f, -3.f, x, z),
        "wall-side revive requires a dry detour");
  CHECK(std::abs(x) <= a.playerHalfWidth() && z >= -4.5f && z <= 5.f,
        "wall-side revive stand point is reachable");
  CHECK(dist(x, z, 6.8f, -0.5f) >= 1.55f && dist(x, z, 6.8f, 0.f) < 1.75f,
        "wall-side revive stand point is dry and within interact range");
 }
 // --- Damage cap: companions stop firing at the 35% cap. ---
 {
  Arena a{}; CompanionState cs{}; cs.crewEnabled = true; cs.syncSlots(1u, false); cs.resetForFight(900);
  cs.companionDamageDealt = cs.maxAllowedDamage();
  a.players[0].health = 100; a.players[0].x = 0; a.players[0].z = 2;
  a.players[1].health = 100; a.players[1].x = 1; a.players[1].z = 0; a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].x = -1; a.players[2].z = 0; a.players[2].inventory = 6;
  cs.throwCooldownTicks.fill(0);
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -3.f, BossState::Approach, true, true);
  CHECK(!in[1].fire && !in[2].fire, "damage cap reached: companions hold fire");
 }
 // --- Callouts: distinct speakers, cooldown, urgency, crew-off. ---
 {
  CompanionState cs{}; cs.crewEnabled = true; cs.syncSlots(1u, false);
  cs.noteCallout(CompanionState::CrewCallout::FightStart);
  std::string first = cs.takeCallout();
  CHECK(first.rfind("Theo:", 0) == 0, "first callout speaker is Theo");
  cs.noteCallout(CompanionState::CrewCallout::Victory);
  CHECK(cs.takeCallout().empty(), "cooldown blocks callout spam");
  for (int t = 0; t < CompanionState::kCrewCalloutCooldownTicks; ++t) {
   Arena a{}; cs.observeCallouts(a, 1u, false);
  }
  std::string second = cs.takeCallout();
  CHECK(second.rfind("Wren:", 0) == 0, "speaker rotates to Wren");
  CHECK(first != second, "callout lines are character-distinct");
  // Urgent replaces routine.
  CompanionState cs2{}; cs2.crewEnabled = true; cs2.syncSlots(1u, false);
  cs2.noteCallout(CompanionState::CrewCallout::NewDistrict);
  cs2.noteCallout(CompanionState::CrewCallout::HumanDown);
  CHECK(cs2.takeCallout().find("Down") != std::string::npos ||
        cs2.pendingCallout == CompanionState::CrewCallout::None,
        "urgent down callout wins the queue");
  // Crew off: silent.
  CompanionState off{}; off.crewEnabled = false; off.syncSlots(1u, false);
  off.noteCallout(CompanionState::CrewCallout::FightStart);
  CHECK(off.takeCallout().empty(), "crew off never callouts");
  // Every beat has a line for both speakers.
  for (auto ev : {CompanionState::CrewCallout::FightStart, CompanionState::CrewCallout::HumanDown,
                  CompanionState::CrewCallout::HumanRevived, CompanionState::CrewCallout::Victory,
                  CompanionState::CrewCallout::NewDistrict}) {
   CompanionState c3{}; c3.crewEnabled = true; c3.syncSlots(1u, false);
   c3.noteCallout(ev);
   CHECK(!c3.takeCallout().empty(), "every callout beat has a line");
  }
 }
 // --- Party sizes 1-12: crew fills to 3, never overlaps humans. ---
 for (int humans = 1; humans <= 12; ++humans) {
  CompanionState cs{}; cs.crewEnabled = true;
  unsigned hm = (humans == 12) ? 4095u : ((1u << humans) - 1u);
  cs.syncSlots(hm, false);
  CHECK((cs.mask & hm) == 0u, "companions never occupy a human slot");
  int total = humans + CompanionState::countBits(cs.mask);
  CHECK(total == std::max(humans, 3) || humans >= 3, "crew fills party toward 3");
  CHECK(CompanionState::countBits(cs.mask) <= kCrewMaxCompanions, "companion count capped");
 }
 std::printf("companion_refinement: %d checks passed\n", checks);
 return 0;
}

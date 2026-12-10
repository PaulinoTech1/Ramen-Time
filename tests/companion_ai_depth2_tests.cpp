// Companion AI depth 2 (autonomous run 2026-12-09): combat decisions.
// Audit findings this suite pins (measured before the fix, solo human +
// crew, 14 regional bosses): companions spent 4-24% of telegraph/execute
// ticks standing inside drawn danger zones (regional zones were never
// handed to the crew policy), companion damage overshot the 35% cap in
// 13/14 fights (in-flight eggs and same-tick double fire were not
// counted), both companions piled onto the first downed human while a
// second downed teammate waited, low-HP companions kept flank spacing
// and died without guarding or backing off, charge-stack joins chased
// stacks whose 30-tick start window had already closed, and Domain
// (unlimited eggs) was spent on uncharged throws.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "companion ai depth2 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
using Inputs = std::array<Input, 12>;
// Human slot 0, companions slots 1 and 2, boss at (0,-2) unless moved.
void crewArena(Arena& a, CompanionState& cs) {
  a = Arena(true);
  a.setPresence(15u);
  for (int i = 0; i < 4; ++i) {
    a.players[static_cast<std::size_t>(i)].health = 100;
    a.players[static_cast<std::size_t>(i)].connected = true;
    a.players[static_cast<std::size_t>(i)].inventory = 12;
  }
  a.players[0].x = 0; a.players[0].z = 3.5f;
  a.players[1].x = -3.0f; a.players[1].z = 3.5f;
  a.players[2].x = 3.0f; a.players[2].z = 3.5f;
  a.players[3].x = 0; a.players[3].z = 4.5f;
  cs = CompanionState{};
  cs.crewEnabled = true;
  cs.syncSlots(1u, false);  // companions 1 and 2
  cs.resetForFight(400);    // cap 140
  cs.throwCooldownTicks.fill(0);
}
}  // namespace
int main() {
  // --- Regional danger zones: step out of a telegraphed circle ---
  {
    Arena a; CompanionState cs; crewArena(a, cs);
    a.players[1].x = 0.5f; a.players[1].z = 0.f;   // inside circle r=2 at origin
    a.players[2].x = 5.f; a.players[2].z = 3.5f;   // outside
    VisibleZones vz; ZoneShape s; s.kind = ZoneKind::Circle; s.x = 0; s.z = 0; s.radius = 2.f;
    vz.add(s);
    Inputs in{};
    // Reaction delay: first telegraph tick may still be read; by tick 13
    // the companion must be moving out of the circle.
    for (int t = 0; t < 13; ++t)
      cs.synthesizeCombatInputs(in, a, 1u, 0.f, -6.f, BossState::Telegraph, false, true, &vz);
    require(in[1].x > 0.3f, "companion inside a telegraph circle moves out of it");
    // Execute: deep inside, dodge out.
    a.players[1].x = 0.2f; a.players[1].z = 0.f;
    Inputs ex{};
    cs.synthesizeCombatInputs(ex, a, 1u, 0.f, -6.f, BossState::Execute, false, true, &vz);
    require(ex[1].dodge, "companion deep inside an executing zone dodges");
    require(std::fabs(ex[1].x) + std::fabs(ex[1].z) > 0.3f,
            "companion deep inside an executing zone moves");
  }
  // --- Safe-zone complement: outside the safe square is danger ---
  {
    Arena a; CompanionState cs; crewArena(a, cs);
    a.players[1].x = 3.f; a.players[1].z = 0.f;  // outside safe circle r=1.5 at origin
    VisibleZones vz; ZoneShape s; s.kind = ZoneKind::Circle; s.safe = true;
    s.x = 0; s.z = 0; s.radius = 1.5f; vz.add(s);
    Inputs in{};
    for (int t = 0; t < 13; ++t)
      cs.synthesizeCombatInputs(in, a, 1u, 0.f, -6.f, BossState::Telegraph, false, true, &vz);
    require(in[1].x < -0.3f, "companion outside a safe zone moves into it");
  }
  // --- Damage cap counts in-flight eggs and same-tick reservations ---
  {
    Arena a; CompanionState cs; crewArena(a, cs);
    a.players[1].x = -1.f; a.players[1].z = 1.f;
    a.players[2].x = 1.f; a.players[2].z = 1.f;
    cs.companionDamageDealt = 135;  // cap 140
    // One companion egg already in flight for 10: projected 145 >= cap.
    for (auto& e : a.eggs) if (!e.active) { e.active = true; e.owner = 1; e.damage = 10; break; }
    Inputs in{};
    cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Approach, false);
    require(!in[1].fire && !in[2].fire,
            "crew holds fire when in-flight eggs already reach the cap");
    // No eggs in flight, 15 of cap left: one companion may fire, the
    // second same-tick shot would overshoot and must be held.
    for (auto& e : a.eggs) e.active = false;
    cs.companionDamageDealt = 125;
    Inputs in2{};
    cs.synthesizeCombatInputs(in2, a, 1u, 0.f, -2.f, BossState::Approach, false);
    require(in2[1].fire != in2[2].fire,
            "same-tick double fire is reserved against the cap");
  }
  // --- Revive triage: two downed humans, companions split ---
  {
    Arena a; CompanionState cs; crewArena(a, cs);
    // Humans 0 (west) and 3 (east) downed; companion 1 west, 2 east.
    a.players[0].health = 0; a.players[0].x = -5.5f; a.players[0].z = 3.5f;
    a.players[3].health = 0; a.players[3].x = 5.5f; a.players[3].z = 3.5f;
    Inputs in{};
    cs.synthesizeCombatInputs(in, a, 9u, 0.f, -2.f, BossState::Approach, false);
    require(in[1].x < -0.5f, "west companion goes to the west downed human");
    require(in[2].x > 0.5f, "east companion goes to the east downed human, not the same one");
  }
  // --- Low-HP companion backs off and guards ---
  {
    Arena a; CompanionState cs; crewArena(a, cs);
    a.players[1].health = 20;
    a.players[1].x = 0.f; a.players[1].z = 1.2f;  // 3.2 from boss at (0,-2)
    a.players[1].dodgeCooldown = 0.4f;            // dodge unavailable
    Inputs in{};
    for (int t = 0; t < 13; ++t)
      cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Execute, false);
    require(in[1].guard, "low-HP companion guards an execute it cannot dodge");
    require(in[1].z > 0.3f, "low-HP companion retreats from the boss");
  }
  // --- Charge-stack window: do not chase a closed window ---
  {
    Arena a; CompanionState cs; crewArena(a, cs);
    a.ticks = 1000;
    a.players[0].charging = true;
    a.chargeStartTick[0] = 975;  // started 25 ticks ago; window closes in 5
    a.players[0].x = 0; a.players[0].z = 3.5f;
    a.players[1].x = 2.4f; a.players[1].z = 3.5f;  // 2.4 away: cannot arrive in time
    a.players[2].x = 5.f; a.players[2].z = 3.5f;
    Inputs in{};
    cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Approach, false);
    require(!in[1].charge, "companion does not chase a stack whose start window closed");
    require(in[1].x > -0.5f, "companion does not run to a closed stack");
    // Fresh charge, companion already touching: join.
    a.chargeStartTick[0] = 995;
    a.players[1].x = 0.9f;
    Inputs in2{};
    cs.synthesizeCombatInputs(in2, a, 1u, 0.f, -2.f, BossState::Approach, false);
    require(in2[1].charge && in2[1].x == 0.f && in2[1].z == 0.f,
            "touching companion joins a fresh charge stack in place");
  }
  // --- Domain: unlimited eggs are spent on full charges ---
  {
    Arena a; CompanionState cs; crewArena(a, cs);
    a.domainActive = true;
    a.players[1].x = -1.f; a.players[1].z = 1.f;
    Inputs in{};
    cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Approach, false);
    require(in[1].charge && !in[1].fire, "companion charges during Domain instead of tapping");
    a.players[1].charging = true;
    a.players[1].chargeTicks = 60;
    Inputs in2{};
    cs.synthesizeCombatInputs(in2, a, 1u, 0.f, -2.f, BossState::Approach, false);
    require(!in2[1].charge, "companion releases a full Domain charge");
  }
  // --- Driven: crew still never starts anything, cap holds in a fight ---
  {
    auto s = std::make_unique<Session>();
    s->setSoloOptions(true, false);
    s->opening.stage = OpeningStage::Fight;
    s->progress.openingVictory = true;
    s->progress.result = RunResult::Victory;
    s->world.enter(1u);
    require(s->startRegionalFight(BossId::KettleWarden, 1u), "driven fight starts");
    s->regionalCinematicDoneThisFight = true;
    for (int t = 0; t < 7200 && s->regional; ++t) {
      Inputs in{}; in[0].connected = true;
      const auto& a = s->regional->arena();
      const auto& p = a.players[0];
      float bx = s->regional->bossX(), bz = s->regional->bossZ();
      float dx = bx - p.x, dz = bz - p.z, d = std::sqrt(dx * dx + dz * dz);
      in[0].aimX = d > 0.01f ? dx / d : 0; in[0].aimZ = d > 0.01f ? dz / d : -1;
      if (p.inventory == 0) in[0].collect = true;
      else if (t % 12 == 0) in[0].fire = true;
      if (d < 3.0f && d > 0.01f) { in[0].x = -dx / d; in[0].z = -dz / d; }
      s->step(in, 1u);
    }
    require(s->companions.companionDamageDealt <= s->companions.maxAllowedDamage(),
            "crew damage estimate stays within the 35% cap for a whole fight");
  }
  std::cout << "companion_ai_depth2: " << checks << " checks passed\n";
  return 0;
}

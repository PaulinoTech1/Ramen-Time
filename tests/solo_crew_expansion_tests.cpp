// PLAY-SOLO-1 Phase 3 + Batch C expansion: solo Second Wind trigger and
// limits, deterministic NPC crew companions, crew-to-crew revive, and crew
// hazard/fireball/BlackHole evasion. CompanionState is transient and
// deterministic; every assertion here is a pure function of the state
// handed in, so the same setup always yields the same inputs.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include "gameplay/opening.h"
#include "gameplay/bosses/golden_chicken.h"
#include "gameplay/companions.h"
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "solo crew expansion assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
using Inputs = std::array<Input, 12>;
Inputs idleConnected(unsigned humanMask) {
  Inputs in{};
  for (unsigned i = 0; i < 12; ++i)
    if ((humanMask & (1u << i)) != 0) in[i].connected = true;
  return in;
}
void skipToExploring(Session& s, unsigned presence) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.openingVictory = true;
  s.progress.result = RunResult::Victory;
  s.world.enter(presence);
}
bool sameInput(const Input& a, const Input& b) {
  return a.x == b.x && a.z == b.z && a.aimX == b.aimX && a.aimZ == b.aimZ &&
         a.fire == b.fire && a.connected == b.connected && a.dodge == b.dodge &&
         a.charge == b.charge && a.cancel == b.cancel && a.interact == b.interact &&
         a.collect == b.collect && a.guard == b.guard && a.lockToggle == b.lockToggle &&
         a.aimHold == b.aimHold;
}
// One crew-enabled arena, human slot 0 alive, companions in slots 1 and 2.
void crewArena(Arena& a, CompanionState& cs) {
  a = Arena(true);
  a.setPresence(7u);
  for (int i = 0; i < 3; ++i) {
    a.players[static_cast<std::size_t>(i)].health = 100;
    a.players[static_cast<std::size_t>(i)].connected = true;
    a.players[static_cast<std::size_t>(i)].inventory = 12;
  }
  a.players[0].x = 0;
  a.players[0].z = 3.5f;
  a.players[1].x = -3.0f;
  a.players[1].z = 3.5f;
  a.players[2].x = 3.0f;
  a.players[2].z = 3.5f;
  cs = CompanionState{};
  cs.crewEnabled = true;
  cs.syncSlots(1u, false);
  cs.resetForFight(400);
}
}  // namespace
int main() {
  // --- Second Wind, direct: trigger, 3-second hold, 50 HP revive, once only ---
  {
    CompanionState cs;
    cs.secondWindEnabled = true;
    Arena a(true);
    a.players[0].health = 0;
    require(cs.secondWindPending(a, 1u), "a downed solo human pends Second Wind");
    bool held = false;
    for (int t = 0; t < kSecondWindDownTicks - 1; ++t) {
      held = cs.stepSecondWind(a, 1u);
      require(held && a.players[0].health == 0 && !cs.secondWindUsed,
              "Second Wind holds defeat for the first 179 ticks");
    }
    held = cs.stepSecondWind(a, 1u);
    require(held && cs.secondWindUsed && a.players[0].health == 50,
            "tick 180 revives the solo human at 50 HP and marks Second Wind used");
    require(a.players[0].reviveProtectionTicks == 60,
            "the revive grants 60 ticks of protection");
    require(a.players[0].inventory >= 6, "the revive restocks eggs to at least 6");
    require(!cs.secondWindPending(a, 1u), "Second Wind never pends twice");
    require(!cs.stepSecondWind(a, 1u), "a used Second Wind steps as a no-op");
    // A live human never triggers it, and the timer resets on recovery.
    CompanionState fresh;
    fresh.secondWindEnabled = true;
    Arena live(true);
    live.players[0].health = 100;
    require(!fresh.secondWindPending(live, 1u), "a living human never pends Second Wind");
    require(!fresh.stepSecondWind(live, 1u), "a living human never steps Second Wind");
    // Limits: disabled, crewed, multi-human, and boss-already-dead all refuse.
    CompanionState off;
    Arena down(true);
    down.players[0].health = 0;
    require(!off.stepSecondWind(down, 1u), "Second Wind off is a no-op");
    CompanionState crewed;
    crewed.secondWindEnabled = true;
    crewed.crewEnabled = true;
    crewed.syncSlots(1u, false);
    require(crewed.mask != 0u, "crew fixture really has companions");
    require(!crewed.secondWindPending(down, 1u) && !crewed.stepSecondWind(down, 1u),
            "Second Wind never fires while the crew is out");
    CompanionState duo;
    duo.secondWindEnabled = true;
    require(!duo.secondWindPending(down, 3u) && !duo.stepSecondWind(down, 3u),
            "Second Wind is solo-only: two humans get none");
    CompanionState won;
    won.secondWindEnabled = true;
    Arena beaten(true);
    beaten.targetHealth = 0;
    beaten.players[0].health = 0;
    require(!won.secondWindPending(beaten, 1u),
            "Second Wind never pends once the boss is already dead");
  }
  // --- Second Wind, Session-level: holds the fight, then revives; second down wipes ---
  {
    auto s = std::make_unique<Session>();
    s->setSoloOptions(false, true);
    skipToExploring(*s, 1u);
    require(s->startRegionalFight(BossId::KettleWarden, 1u), "start Kettle Warden solo, Second Wind on");
    s->regionalCinematicDoneThisFight = true;
    auto& a = s->regional->arena();
    std::visit([](auto& e) { e.boss.x = 5.0f; e.boss.z = -3.0f; }, s->regional->enc);
    a.players[0].x = -2.0f;
    a.players[0].z = 3.5f;
    a.players[0].health = 0;
    for (int t = 0; t < kSecondWindDownTicks - 1; ++t) {
      s->step(idleConnected(1u), 1u);
      require(s->regional.has_value(), "the fight holds while Second Wind counts down");
      require(s->regional->arena().players[0].health == 0, "the human stays down during the hold");
    }
    s->step(idleConnected(1u), 1u);
    require(s->regional->arena().players[0].health == 50, "the Session revives at 50 HP on tick 180");
    require(s->companions.secondWindUsed, "the Session marks Second Wind used");
    // Second downing after use: no more hold, the fight wipes.
    s->regional->arena().players[0].health = 0;
    bool wiped = false;
    for (int t = 0; t < 300 && s->regional.has_value(); ++t) s->step(idleConnected(1u), 1u);
    wiped = !s->regional.has_value();
    require(wiped, "a second downing with Second Wind spent ends the fight");
  }
  // --- Second Wind stays off for two humans at Session level ---
  {
    auto s = std::make_unique<Session>();
    s->setSoloOptions(false, true);
    skipToExploring(*s, 3u);
    require(s->startRegionalFight(BossId::KettleWarden, 3u), "start Kettle Warden with two humans");
    s->regionalCinematicDoneThisFight = true;
    auto& a = s->regional->arena();
    std::visit([](auto& e) { e.boss.x = 5.0f; e.boss.z = -3.0f; }, s->regional->enc);
    a.players[0].health = 0;
    for (int t = 0; t < 240; ++t) s->step(idleConnected(3u), 3u);
    require(!s->companions.secondWindUsed && s->regional->arena().players[0].health == 0,
            "two humans get no Second Wind after 240 ticks");
  }
  // --- Crew determinism: same seed state, same behavior ---
  {
    Arena a1, a2;
    CompanionState c1, c2;
    crewArena(a1, c1);
    crewArena(a2, c2);
    Inputs in1{}, in2{};
    c1.synthesizeCombatInputs(in1, a1, 1u, 0.f, -2.f, BossState::Approach, true);
    c2.synthesizeCombatInputs(in2, a2, 1u, 0.f, -2.f, BossState::Approach, true);
    for (int i = 0; i < 12; ++i)
      require(sameInput(in1[static_cast<std::size_t>(i)], in2[static_cast<std::size_t>(i)]),
              "two identically built crews synthesize identical inputs");
    // And again after a fight reset: determinism survives resetForFight.
    c1.resetForFight(400);
    c2.resetForFight(400);
    Inputs in3{}, in4{};
    c1.synthesizeCombatInputs(in3, a1, 1u, 0.f, -2.f, BossState::Approach, true);
    c2.synthesizeCombatInputs(in4, a2, 1u, 0.f, -2.f, BossState::Approach, true);
    for (int i = 0; i < 12; ++i)
      require(sameInput(in3[static_cast<std::size_t>(i)], in4[static_cast<std::size_t>(i)]),
              "crews stay deterministic after a fight reset");
    require(sameInput(in1[0], in3[0]), "the human slot is never rewritten by the crew");
    // Damage cap: 35% of boss max HP, reached exactly at the cap.
    CompanionState cap;
    cap.resetForFight(1000);
    require(cap.maxAllowedDamage() == 350, "the crew damage cap is 35% of boss max HP");
    require(!cap.damageCapReached(), "the cap is not reached at zero damage");
    cap.companionDamageDealt = 350;
    require(cap.damageCapReached(), "the cap is reached at exactly 35%");
  }
  // --- Crew-to-crew revive: a companion revives a downed companion ---
  {
    Arena a;
    CompanionState cs;
    crewArena(a, cs);
    // Companion 2 downed far from companion 1; the human is safe.
    a.players[2].health = 0;
    a.players[2].x = -1.0f;
    a.players[2].z = 3.5f;
    Inputs in{};
    cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Approach, true);
    require(in[1].x > 0.9f, "a companion walks toward its downed crewmate");
    require(!in[1].interact, "a companion does not interact from far away");
    // Up close, it stands still and holds Confirm for the revive.
    a.players[1].x = -1.5f;
    a.players[1].z = 3.5f;
    Inputs close{};
    cs.synthesizeCombatInputs(close, a, 1u, 0.f, -2.f, BossState::Approach, true);
    require(close[1].interact && close[1].x == 0.f && close[1].z == 0.f,
            "a companion holds Confirm to revive a crewmate in reach");
    // A downed human outranks a downed crewmate.
    a.players[0].health = 0;
    a.players[0].x = -3.0f;
    a.players[0].z = 3.5f;
    a.players[1].x = -3.0f;
    a.players[1].z = 3.5f;
    Inputs both{};
    cs.synthesizeCombatInputs(both, a, 1u, 0.f, -2.f, BossState::Approach, true);
    require(both[1].x == 0.f && both[1].z == 0.f && both[1].interact,
            "a downed human is revived before a downed crewmate");
    // A downed companion never acts.
    Inputs dead{};
    cs.synthesizeCombatInputs(dead, a, 1u, 0.f, -2.f, BossState::Approach, true);
    require(dead[2].x == 0.f && dead[2].z == 0.f && !dead[2].fire && !dead[2].interact,
            "a downed companion issues no combat input");
  }
  // --- Crew evasion: fireball, BlackHole, hazard, boss telegraph ---
  {
    // Fireball closing on the companion: sidestep perpendicular, dodge.
    {
      Arena a;
      CompanionState cs;
      crewArena(a, cs);
      a.players[1].x = 0;
      a.players[1].z = 0;
      a.boss.fireballs[0] = GoldenChicken::Fireball{};
      a.boss.fireballs[0].active = true;
      a.boss.fireballs[0].x = -0.5f;
      a.boss.fireballs[0].z = 0;
      Inputs in{};
      cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Approach, true);
      require(in[1].x > 0.5f && in[1].dodge, "a companion sidesteps and dodges a closing fireball");
    }
    // BlackHole under the companion: run directly away from the well, dodge.
    {
      Arena a;
      CompanionState cs;
      crewArena(a, cs);
      a.players[1].x = 0;
      a.players[1].z = 0;
      a.boss.blackHoleActive = true;
      a.boss.blackHoleX = 0.5f;
      a.boss.blackHoleZ = 0;
      Inputs in{};
      cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Approach, true);
      require(in[1].x < -0.5f && in[1].dodge, "a companion flees a BlackHole and dodges");
    }
    // Ashen hazard at the companion's feet: step away from it.
    {
      Arena a;
      CompanionState cs;
      crewArena(a, cs);
      a.players[1].x = 0;
      a.players[1].z = 0;
      a.boss.hazardActive[0] = true;
      a.boss.hazardX[0] = 0.3f;
      a.boss.hazardZ[0] = 0;
      Inputs in{};
      cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Approach, true);
      require(in[1].x < 0, "a companion steps away from a hazard underfoot");
    }
    // Boss telegraph, close: after the 12-tick reaction delay the companion
    // dodges clear instead of standing in the strike.
    {
      Arena a;
      CompanionState cs;
      crewArena(a, cs);
      a.players[1].x = 0;
      a.players[1].z = 0;
      Inputs in{};
      for (int t = 0; t < 13; ++t)
        cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Telegraph, true);
      require((in[1].x != 0.f || in[1].z != 0.f) && in[1].dodge,
              "a companion dodges a close boss telegraph after the reaction delay");
    }
    // No threat, no evasion: the companion holds its fighting spacing.
    {
      Arena a;
      CompanionState cs;
      crewArena(a, cs);
      a.players[1].x = 0;
      a.players[1].z = 0;
      Inputs in{};
      cs.synthesizeCombatInputs(in, a, 1u, 0.f, -2.f, BossState::Approach, true);
      require(!in[1].dodge, "a companion does not dodge when nothing threatens it");
    }
  }
  std::cout << "solo_crew_expansion tests: " << checks << " checks passed\n";
  return 0;
}

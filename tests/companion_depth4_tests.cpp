// Companion depth pass 4 (2026-12-10): crew as party members.
// Audited: 12 identities x 5 callout beats, callout queue priority and
// staleness, revive/cure triage assignment, damage-cap gate amounts on
// tap / charge-stack join / charge release / Domain release, and a
// charging companion diverted to a revive channel. Join/leave slot
// sync, zone escape, and formation stay pinned by the earlier suites.
#include <cstdio>
#include <set>
#include <string>
#include "gameplay/opening.h"
#include "gameplay/companions.h"
using namespace ramen;
static int checks = 0;
#define CHECK(cond, msg) do { ++checks; if (!(cond)) { std::printf("FAIL [%d]: %s\n", __LINE__, msg); return 1; } } while (0)

static CompanionState crewWithMask(unsigned mask) {
 CompanionState cs{};
 cs.crewEnabled = true;
 cs.mask = mask;
 return cs;
}

int main() {
 // --- Callout identity: every slot speaks in its own voice. ---
 // The crew fills whichever slots humans left free, so a June or Sol
 // companion must not speak Wren's thesis lines under their own name.
 {
  std::set<std::string> seen;
  for (int slot = 0; slot < 12; ++slot) {
   for (auto ev : {CompanionState::CrewCallout::FightStart,
                   CompanionState::CrewCallout::HumanDown,
                   CompanionState::CrewCallout::HumanRevived,
                   CompanionState::CrewCallout::Victory,
                   CompanionState::CrewCallout::NewDistrict}) {
    CompanionState cs = crewWithMask(1u << static_cast<unsigned>(slot));
    cs.noteCallout(ev);
    const std::string line = cs.takeCallout();
    CHECK(line.rfind(std::string(playerName(static_cast<unsigned>(slot))) + ":", 0) == 0,
          "callout speaker is the actual companion slot");
    CHECK(seen.insert(line).second, "callout lines distinct per identity and beat");
   }
  }
  CHECK(seen.size() == 60, "12 identities x 5 beats all speak");
  CompanionState sol = crewWithMask(1u << 3);
  sol.noteCallout(CompanionState::CrewCallout::FightStart);
  CHECK(sol.takeCallout().find("thesis") == std::string::npos,
        "Sol does not speak Wren's thesis line");
 }
 // --- Callout queue: fight beats outrank district routine, stale
 // fight beats expire when the fight ends. ---
 {
  CompanionState cs = crewWithMask(0b110u);
  cs.noteCallout(CompanionState::CrewCallout::NewDistrict);
  cs.noteCallout(CompanionState::CrewCallout::FightStart);
  CHECK(cs.pendingCallout == CompanionState::CrewCallout::FightStart,
        "fight start replaces queued district routine");
  Arena a{};
  cs.observeCallouts(a, 1u, false);
  CHECK(cs.pendingCallout == CompanionState::CrewCallout::None,
        "queued fight-start expires when no fight is live");
  CompanionState cs2 = crewWithMask(0b110u);
  cs2.noteCallout(CompanionState::CrewCallout::HumanDown);
  cs2.observeCallouts(a, 1u, false);
  CHECK(cs2.pendingCallout == CompanionState::CrewCallout::None,
        "queued human-down expires when the fight ends");
  CompanionState cs3 = crewWithMask(0b110u);
  cs3.noteCallout(CompanionState::CrewCallout::Victory);
  cs3.observeCallouts(a, 1u, false);
  CHECK(cs3.pendingCallout == CompanionState::CrewCallout::Victory,
        "victory callout survives the fight ending");
 }
 // --- Cure triage: the revive-assigned companion is not also the
 // cure assignee; the other companion cures in parallel. ---
 {
  Arena a{};
  CompanionState cs{};
  cs.crewEnabled = true;
  cs.syncSlots(1u, false); // companions 1,2
  cs.resetForFight(900);
  // A second human joined slot 3 mid-fight; crew mask stays 1,2.
  a.players[0].health = 0; a.players[0].x = 0.f; a.players[0].z = 0.f;
  a.players[3].health = 80; a.players[3].poisonDoses = 2;
  a.players[3].x = 1.f; a.players[3].z = 0.f;
  a.players[1].health = 100; a.players[1].x = 0.5f; a.players[1].z = 0.f;
  a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].x = 2.f; a.players[2].z = 0.f;
  a.players[2].inventory = 6;
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u | (1u << 3), 0.f, -4.f,
                            BossState::Approach, true, true);
  CHECK(in[1].interact, "nearest companion channels the revive");
  CHECK(in[2].interact, "other companion cures the poisoned human in parallel");
 }
 // --- Damage cap gate: build-scaled tap damage counts at its real
 // value, not the nominal 10. ---
 {
  Arena a{};
  CompanionState cs{};
  cs.crewEnabled = true;
  cs.syncSlots(1u, false);
  cs.resetForFight(1000); // cap 350
  cs.companionDamageDealt = 345; // 5 of cap room left
  a.build[1].eggDamagePercent = 200; // tap egg really deals 20
  a.players[0].health = 100; a.players[0].x = 0.f; a.players[0].z = 2.f;
  a.players[1].health = 100; a.players[1].x = 1.f; a.players[1].z = 0.f;
  a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].x = -1.f; a.players[2].z = 0.f;
  a.players[2].inventory = 6;
  cs.throwCooldownTicks.fill(0);
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -3.f, BossState::Approach, true, true);
  CHECK(!in[1].fire && !in[2].fire,
        "cap gate counts build-scaled egg damage, crew holds fire");
 }
 // --- Charge-stack join: both companions joining reserves both
 // stacked eggs against the cap; the second does not start a charge
 // the cap cannot pay for. ---
 {
  Arena a{};
  CompanionState cs{};
  cs.crewEnabled = true;
  cs.syncSlots(1u, false);
  cs.resetForFight(1000); // cap 350
  cs.companionDamageDealt = 300; // 50 room; one stacked egg is 45
  a.ticks = 100;
  a.chargeStartTick[0] = 100;
  a.players[0].health = 100; a.players[0].x = 0.f; a.players[0].z = 0.f;
  a.players[0].charging = true; a.players[0].inventory = 6;
  a.players[1].health = 100; a.players[1].x = 0.5f; a.players[1].z = 0.f;
  a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].x = -0.5f; a.players[2].z = 0.f;
  a.players[2].inventory = 6;
  cs.throwCooldownTicks.fill(0);
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -3.f, BossState::Approach, true, true);
  CHECK(in[1].charge, "first companion joins the charge stack");
  CHECK(!in[2].charge && !in[2].fire,
        "second companion does not start a charge past the cap");
 }
 // --- Charge release: a held full charge the cap cannot pay for is
 // held, not released past the cap (flank and Domain paths). ---
 for (int domain = 0; domain < 2; ++domain) {
  Arena a{};
  CompanionState cs = crewWithMask(1u << 1);
  cs.resetForFight(1000);
  cs.companionDamageDealt = 320; // 30 room; stacked full egg is 45
  a.domainActive = domain != 0;
  a.players[0].health = 100; a.players[0].x = 0.f; a.players[0].z = 2.f;
  a.players[1].health = 100; a.players[1].x = 1.f; a.players[1].z = 0.f;
  a.players[1].inventory = 6;
  a.players[1].charging = true; a.players[1].chargeTicks = 60;
  cs.throwCooldownTicks.fill(0);
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -3.f, BossState::Approach, true, true);
  CHECK(in[1].charge && !in[1].fire,
        "full charge past the cap is held, not released");
 }
 // --- Revive diversion: a charging companion assigned to revive
 // defers its charge release (guard) instead of letting the egg go
 // while channeling. ---
 {
  Arena a{};
  CompanionState cs = crewWithMask(1u << 1);
  cs.resetForFight(900);
  a.players[0].health = 0; a.players[0].x = 0.f; a.players[0].z = 0.f;
  a.players[1].health = 100; a.players[1].x = 0.5f; a.players[1].z = 0.f;
  a.players[1].inventory = 6;
  a.players[1].charging = true; a.players[1].chargeTicks = 40;
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -4.f, BossState::Approach, true, true);
  CHECK(in[1].interact, "charging companion still channels the revive");
  CHECK(in[1].guard, "charge release deferred while channeling");
 }
 std::printf("companion_depth4: %d checks passed\n", checks);
 return 0;
}

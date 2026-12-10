// Companion depth pass 5 (2026-12-10): crew as party members.
// Audited: AI priorities, revive/cure triage, zone escape, damage-cap
// accounting, callout edge detection across presence churn, and the
// never-start-fights rule (pinned by companion_boss_challenge).
#include <cstdio>
#include <string>
#include "gameplay/opening.h"
#include "gameplay/companions.h"
using namespace ramen;
static int checks = 0;
#define CHECK(cond, msg) do { ++checks; if (!(cond)) { std::printf("FAIL [%d]: %s\n", __LINE__, msg); return 1; } } while (0)

static CompanionState crew2() {
 CompanionState cs{};
 cs.crewEnabled = true;
 cs.syncSlots(1u, false); // companions 1,2
 cs.resetForFight(1000);
 return cs;
}

int main() {
 // --- Cure triage covers crew: a poisoned companion whose own
 // antidote is spent is cured by the other companion, not left to
 // tick down while the crew throws. ---
 {
  Arena a{};
  CompanionState cs = crew2();
  cs.selfAntidotes[1] = 0; // spent earlier this fight
  a.players[0].health = 100; a.players[0].x = 0.f; a.players[0].z = 3.f;
  a.players[1].health = 80; a.players[1].poisonDoses = 2;
  a.players[1].x = 0.f; a.players[1].z = 0.f; a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].x = 0.5f; a.players[2].z = 0.f;
  a.players[2].inventory = 6;
  cs.throwCooldownTicks.fill(0);
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -4.f, BossState::Approach, true, true);
  CHECK(in[2].interact, "other companion channels a cure for poisoned crew");
  CHECK(!in[1].interact, "poisoned companion does not cure itself by channel");
 }
 // --- Cure triage priority: poisoned human claims a companion
 // before poisoned crew, and both are worked in parallel. ---
 {
  Arena a{};
  CompanionState cs = crew2();
  cs.selfAntidotes[2] = 0;
  a.players[0].health = 80; a.players[0].poisonDoses = 1;
  a.players[0].x = -3.f; a.players[0].z = 0.f;
  a.players[1].health = 100; a.players[1].x = -2.5f; a.players[1].z = 0.f;
  a.players[1].inventory = 6;
  a.players[2].health = 80; a.players[2].poisonDoses = 1;
  a.players[2].x = 3.f; a.players[2].z = 0.f; a.players[2].inventory = 6;
  cs.throwCooldownTicks.fill(0);
  std::array<Input, 12> in{};
  // Only companion 1 is free to cure (2 is the patient): it must go
  // to the human, not stay beside the crew patient.
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -4.f, BossState::Approach, true, true);
  CHECK(in[1].interact && in[1].x <= 0.f,
        "poisoned human outranks poisoned crew for the cure channel");
 }
 // --- Callout edges across presence churn: a downed human who
 // leaves and rejoins alive was not revived by the crew. ---
 {
  CompanionState cs{};
  cs.crewEnabled = true;
  cs.mask = 0b110u;
  Arena a{};
  a.players[0].health = 0;
  cs.observeCallouts(a, 1u, true);
  CHECK(cs.pendingCallout == CompanionState::CrewCallout::HumanDown,
        "down edge noted");
  (void)cs.takeCallout();
  cs.calloutCooldownTicks = 0;
  cs.observeCallouts(a, 0u, true); // human left while down
  a.players[0].health = 100;       // rejoins fresh
  cs.observeCallouts(a, 1u, true);
  CHECK(cs.pendingCallout == CompanionState::CrewCallout::None,
        "leave-and-rejoin-alive is not a crew revive callout");
 }
 // --- Damage-cap accounting weights hits by committed egg damage,
 // not hit count: a companion's big egg beside a human tap counts
 // big, and a companion tap beside a human's big egg counts small.
 // Hit-count attribution leaked the 35% cap in the first case and
 // starved the crew in the second. ---
 for (int bigCompanion = 0; bigCompanion < 2; ++bigCompanion) {
  Arena a{};
  CompanionState cs = crew2();
  a.players[0].health = 100; a.players[0].x = 0.f; a.players[0].z = 3.f;
  a.players[1].health = 100; a.players[1].x = 1.f; a.players[1].z = 0.f;
  a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].x = -1.f; a.players[2].z = 0.f;
  a.players[2].inventory = 6;
  cs.throwCooldownTicks.fill(9999); // no new throws in the snapshot tick
  a.eggs[0].active = true; a.eggs[0].owner = 1;
  a.eggs[0].damage = bigCompanion ? 200 : 10;
  a.eggs[0].fullCharge = bigCompanion != 0;
  a.eggs[1].active = true; a.eggs[1].owner = 0;
  a.eggs[1].damage = bigCompanion ? 10 : 200;
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -4.f, BossState::Approach, true, true);
  // Both eggs land this tick for their stored damage.
  a.eggs[0].active = false; a.eggs[1].active = false;
  a.players[0].events |= 4u;
  a.players[1].events |= 4u;
  cs.observeBossDamage(a, 1000, 790);
  if (bigCompanion)
   CHECK(cs.companionDamageDealt >= 190,
         "companion big egg counts at committed damage, cap cannot leak");
  else
   CHECK(cs.companionDamageDealt <= 20,
         "companion tap beside human big egg counts small");
 }
 // --- Zone escape respects arena bounds: a companion pinned at the
 // wall inside a telegraph does not escape through the wall and
 // stay in the zone. ---
 {
  Arena a{};
  CompanionState cs{};
  cs.crewEnabled = true;
  cs.mask = 1u << 1;
  cs.resetForFight(1000);
  a.players[0].health = 100; a.players[0].x = 0.f; a.players[0].z = 3.f;
  a.players[1].health = 100; a.players[1].x = 6.9f; a.players[1].z = 0.f;
  a.players[1].inventory = 6;
  VisibleZones vz{};
  vz.count = 1;
  vz.shapes[0].kind = ZoneKind::Circle;
  vz.shapes[0].x = 6.9f; vz.shapes[0].z = 0.f; vz.shapes[0].radius = 2.f;
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, 0.f, -4.f, BossState::Execute,
                            false, true, &vz);
  CHECK(in[1].x < 0.5f, "zone escape does not run through the arena wall");
 }
 std::printf("companion_depth5: %d checks passed\n", checks);
 return 0;
}

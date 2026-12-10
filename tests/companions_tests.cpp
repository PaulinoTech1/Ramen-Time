#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"

using namespace ramen;

static int checks = 0;
#define CHECK(cond, msg) do { ++checks; if (!(cond)) { std::cerr << "FAIL [" << __LINE__ << "]: " << (msg) << "\n"; return 1; } } while (0)

static std::array<Input, 12> idleConnected(unsigned humanMask) {
 std::array<Input, 12> in{};
 for (unsigned i = 0; i < 12; ++i) if ((humanMask & (1u << i)) != 0) in[i].connected = true;
 return in;
}

static void skipToExploring(Session& s, unsigned presence) {
 s.opening.stage = OpeningStage::Fight;
 s.progress.openingVictory = true;
 s.progress.result = RunResult::Victory;
 s.world.enter(presence);
}

int main() {
 // 1. D-3 slot counts and late-join collision handoff
 {
  CompanionState cs{};
  cs.crewEnabled = false;
  cs.syncSlots(1u, false);
  CHECK(cs.mask == 0u, "crew OFF yields 0 companions");

  cs.crewEnabled = true;
  cs.syncSlots(1u, false);
  CHECK(cs.mask == 6u, "1 human + crew ON -> slots 1 & 2 (Theo & Wren)");
  CHECK(CompanionState::countBits(cs.mask) == 2, "1 human gets 2 companions");

  cs.syncSlots(3u, false);
  CHECK(cs.mask == 4u, "2 humans + crew ON -> slot 2 (Wren)");
  CHECK(CompanionState::countBits(cs.mask) == 1, "2 humans get 1 companion");

  cs.syncSlots(7u, false);
  CHECK(cs.mask == 0u, "3 humans + crew ON -> 0 companions");

  cs.syncSlots(15u, false);
  CHECK(cs.mask == 0u, "4 humans + crew ON -> 0 companions");

  // Mid-fight late join: human joins slot 1 while Theo occupies slot 1.
  cs.syncSlots(1u, false);
  CHECK(cs.mask == 6u, "pre-fight 1 human has Theo(1) & Wren(2)");
  cs.syncSlots(3u, true); // mid-fight: human joins slot 1
  CHECK((cs.mask & 3u) == 0u, "human joining slot 1 immediately vacates companion from slot 1");
  CHECK(cs.mask == 4u, "Wren stays in slot 2 mid-fight");
 }

 // 2. D-2 boss HP invariance (companions NEVER inflate boss HP)
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  s->opening.stage = OpeningStage::Fight;
  s->startHungryFight(1u);
  auto in = idleConnected(1u);
  s->arena.clearEvents();
  s->step(in, 1u);
  CHECK(s->companions.mask == 6u, "opening fight has 2 companions");
  CHECK(s->arena.encounterPartySize == 1, "opening encounterPartySize counts humans only (1)");
  CHECK(s->arena.phaseMaxHealth == 600, "opening Golden Chicken HP stays solo 600 with 2 crew");
  CHECK(s->arena.players[0].present && s->arena.players[1].present && s->arena.players[2].present, "human + Theo + Wren all present in opening arena");

  auto s2 = std::make_unique<Session>();
  s2->setSoloOptions(true, false);
  skipToExploring(*s2, 1u);
  CHECK(s2->startRegionalFight(BossId::KettleWarden, 1u), "start Kettle Warden with crew ON");
  CHECK(s2->regional->bossMaxHealth() == 400, "Kettle Warden HP stays solo 400 with 2 crew");

  auto s3 = std::make_unique<Session>();
  s3->setSoloOptions(true, false);
  skipToExploring(*s3, 1u);
  CHECK(s3->startRegionalFight(BossId::CensusHen, 1u), "start Census Hen with crew ON");
  CHECK(s3->regional->bossMaxHealth() == 600, "Census Hen HP stays solo 600 with 2 crew");

  auto s4 = std::make_unique<Session>();
  s4->setSoloOptions(true, false);
  skipToExploring(*s4, 3u);
  CHECK(s4->startRegionalFight(BossId::KettleWarden, 3u), "start Kettle Warden with 2 humans + 1 crew");
  CHECK(s4->companions.mask == 4u, "2 humans get 1 crew");
  CHECK(s4->regional->bossMaxHealth() == 700, "Kettle Warden HP scales to 2 humans (700), not 3 (1000)");
 }

 // 3. Revive priority: downed solo human is revived by Theo/Wren without wiping
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  skipToExploring(*s, 1u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 1u), "start Kettle Warden for revive test");
  s->regionalCinematicDoneThisFight = true;
  // Place boss far away so it does not interrupt the revive test, knock human down.
  auto& a = s->regional->arena();
  a.players[0].x = -2.0f; a.players[0].z = 3.5f; a.players[0].health = 0;
  a.players[1].x = -1.0f; a.players[1].z = 3.5f; a.players[1].health = 100;
  a.players[2].x = -3.0f; a.players[2].z = 3.5f; a.players[2].health = 100;
  // Move Kettle Warden to far side
  std::visit([](auto& e) { e.boss.x = 5.0f; e.boss.z = -3.0f; }, s->regional->enc);

  const int t1Before = s->meal.diners[1].tickets;
  const int t2Before = s->meal.diners[2].tickets;
  auto in = idleConnected(1u);
  bool revived = false;
  for (int t = 0; t < 240; ++t) {
   s->step(in, 1u);
   CHECK(s->regional.has_value(), "fight must not wipe while companions are alive to revive");
   if (s->regional->arena().players[0].health > 0) { revived = true; break; }
  }
  CHECK(revived, "companions revived downed solo human within 240 ticks");
  CHECK(s->regional->arena().players[0].health >= 50, "revived human restored to 50 HP");
  // Persistent isolation: companion slots 1 & 2 earned 0 mastery XP and 0 tickets.
  CHECK(s->mastery[1].xp[0] == 0 && s->mastery[2].xp[0] == 0, "companions do not leak mastery XP");
  CHECK(s->meal.diners[1].tickets == t1Before && s->meal.diners[2].tickets == t2Before, "companions do not modify meal.diners");

  // 3b. Crew-to-crew revive: when human is healthy and Wren is down, Theo revives Wren!
  a.players[0].health = 100;
  a.players[1].x = -1.0f; a.players[1].z = 3.5f; a.players[1].health = 100;
  a.players[2].x = -2.0f; a.players[2].z = 3.5f; a.players[2].health = 0;
  std::visit([](auto& e) { e.boss.x = 5.0f; e.boss.z = -3.0f; }, s->regional->enc);
  bool crewRevived = false;
  for (int t = 0; t < 240; ++t) {
   s->step(in, 1u);
   if (s->regional.has_value() && s->regional->arena().players[2].health > 0) { crewRevived = true; break; }
  }
  CHECK(crewRevived, "living companion revives downed fellow companion when human is safe");
 }

 // 4. Poison cure priority
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  skipToExploring(*s, 1u);
  CHECK(s->startRegionalFight(BossId::CensusHen, 1u), "start Census Hen for poison cure test");
  s->regionalCinematicDoneThisFight = true;
  auto& a = s->regional->arena();
  a.players[0].x = -2.0f; a.players[0].z = 3.5f; a.players[0].health = 100; a.players[0].poisonDoses = 1;
  a.players[1].x = -1.2f; a.players[1].z = 3.5f; a.players[1].health = 100;
  std::visit([](auto& e) { e.boss.x = 5.0f; e.boss.z = -3.5f; }, s->regional->enc);

  auto in = idleConnected(1u);
  bool cured = false;
  for (int t = 0; t < 200; ++t) {
   s->step(in, 1u);
   if (s->regional.has_value() && s->regional->arena().players[0].poisonDoses == 0) { cured = true; break; }
  }
  CHECK(cured, "companion cured poisoned solo human");
 }

 // 5. Charge-stack joining
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  skipToExploring(*s, 1u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 1u), "start Kettle Warden for charge stack test");
  s->regionalCinematicDoneThisFight = true;
  auto& a = s->regional->arena();
  a.players[0].x = -2.0f; a.players[0].z = 3.5f;
  a.players[1].x = -1.3f; a.players[1].z = 3.5f;
  a.players[2].x = 4.5f;  a.players[2].z = 3.5f;
  std::visit([](auto& e) { e.boss.x = 0.0f; e.boss.z = -3.5f; }, s->regional->enc);

  auto in = idleConnected(1u);
  in[0].charge = true;
  bool stacked = false;
  for (int t = 0; t < 45; ++t) {
   s->step(in, 1u);
   if (s->regional.has_value()) {
    const auto g = chargeStackGroups(s->regional->arena());
    if (g.groupSize[0] >= 2) { stacked = true; break; }
   }
  }
  CHECK(stacked, "nearby companion joined solo human's charge stack");
 }

 // 6. Damage cap (<= 35% of bossMaxHealth; companions never solo-kill a boss)
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  skipToExploring(*s, 1u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 1u), "start Kettle Warden for damage cap test");
  s->regionalCinematicDoneThisFight = true;
  auto in = idleConnected(1u);
  for (int t = 0; t < 2400 && s->regional.has_value(); ++t) {
   // Human stays alive far away and never throws
   s->regional->arena().players[0].health = 100;
   s->regional->arena().players[0].x = -6.0f;
   s->regional->arena().players[0].z = 4.0f;
   s->step(in, 1u);
  }
  CHECK(s->regional.has_value() && !s->regional->defeated(), "companions never solo-kill a boss while human does nothing");
  // Depth-2 cap projection: in-flight eggs count against the cap, so
  // the crew stops at or just under 35% instead of overshooting it.
  CHECK(s->companions.companionDamageDealt <= s->companions.maxAllowedDamage(),
        "companions never pass their 35% damage cap");
  CHECK(s->companions.companionDamageDealt >= s->companions.maxAllowedDamage() - 20,
        "companions still do their capped share");
  CHECK(s->regional->bossHealth() >= 220, "boss retains > 55% HP after companion cap");
 }

 // 7. Second Wind accessibility toggle (D-1): one self-revive at 50 HP after 180 ticks, second wipe ends fight
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(false, true);
  skipToExploring(*s, 1u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 1u), "start Kettle Warden for Second Wind test");
  s->regionalCinematicDoneThisFight = true;
  CHECK(s->companions.mask == 0u, "Second Wind runs solo with 0 crew");
  s->regional->arena().players[0].health = 0;
  auto in = idleConnected(1u);
  for (int t = 0; t < kSecondWindDownTicks - 1; ++t) {
   s->step(in, 1u);
   CHECK(s->regional.has_value(), "Second Wind holds off defeat during 3s countdown");
  }
  s->step(in, 1u); // tick 180 triggers revive
  CHECK(s->regional.has_value(), "fight still active after Second Wind triggers");
  CHECK(s->regional->arena().players[0].health == 50, "Second Wind revives solo player to 50 HP");
  CHECK(s->companions.secondWindUsed, "Second Wind marked used");

  // Second knockdown must cleanly wipe the fight
  s->regional->arena().players[0].health = 0;
  s->step(in, 1u);
  CHECK(!s->regional.has_value(), "second knockdown after Second Wind wipes the fight");
 }

 // 8. Exploration hard rules: companions trail smoothly, never trigger gates, never anchor tether
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  skipToExploring(*s, 1u);
  const AreaId startArea = s->world.area;
  auto in = idleConnected(1u);
  in[0].x = 0.5f;
  for (int t = 0; t < 120; ++t) s->step(in, 1u);
  CHECK(s->world.area == startArea, "companions do not spuriously trigger area travel");
  CHECK(!s->world.tetherParticipated[1] && !s->world.tetherParticipated[2], "companions never participate in tether anchoring");
  const float d1 = std::hypot(s->world.walkers[1].x - s->world.walkers[0].x, s->world.walkers[1].z - s->world.walkers[0].z);
  const float d2 = std::hypot(s->world.walkers[2].x - s->world.walkers[0].x, s->world.walkers[2].z - s->world.walkers[0].z);
  CHECK(d1 < 2.2f && d2 < 2.2f, "companions trail smoothly near solo human during exploration");
 }

 // 9. Determinism: two identical sessions produce identical state
 {
  auto a = std::make_unique<Session>();
  auto b = std::make_unique<Session>();
  a->setSoloOptions(true, false);
  b->setSoloOptions(true, false);
  skipToExploring(*a, 1u);
  skipToExploring(*b, 1u);
  a->startRegionalFight(BossId::KettleWarden, 1u);
  b->startRegionalFight(BossId::KettleWarden, 1u);
  a->regionalCinematicDoneThisFight = true;
  b->regionalCinematicDoneThisFight = true;
  auto in = idleConnected(1u);
  for (int t = 0; t < 400 && a->regional.has_value() && b->regional.has_value(); ++t) {
   in[0].x = (t % 90 < 45) ? 0.6f : -0.6f;
   in[0].fire = (t % 30 == 0);
   a->step(in, 1u);
   b->step(in, 1u);
  }
  CHECK(a->regional.has_value() == b->regional.has_value(), "determinism: same active state");
  if (a->regional.has_value()) {
   CHECK(a->regional->bossHealth() == b->regional->bossHealth(), "determinism: identical boss HP");
   CHECK(a->companions.companionDamageDealt == b->companions.companionDamageDealt, "determinism: identical companion damage");
   for (int i = 0; i < 3; ++i) {
    CHECK(a->regional->arena().players[i].x == b->regional->arena().players[i].x, "determinism: identical X");
    CHECK(a->regional->arena().players[i].z == b->regional->arena().players[i].z, "determinism: identical Z");
    CHECK(a->regional->arena().players[i].health == b->regional->arena().players[i].health, "determinism: identical HP");
   }
  }
 }

 // 10. PartyView & voice integration (Crew ON vs Crew OFF)
 {
  auto s = std::make_unique<Session>();
  s->opening.stage = OpeningStage::Dialogue;
  s->opening.line = 0;

  // Crew OFF: pure solo
  s->setSoloOptions(false, false);
  s->opening.line = 4;
  const std::string soloText = openingText(s->opening, 1u, s->companions.mask);
  const std::string soloVoice = speakableText(*s, 1u);
  CHECK(soloText.find('{') == std::string::npos, "solo openingText has no unexpanded tokens");
  CHECK(soloVoice.find('{') == std::string::npos, "solo voiceOpeningDialogue has no unexpanded tokens");
  CHECK(!textPresumesGroupParty(soloText), "solo openingText uses singular address");
  CHECK(!textPresumesGroupParty(soloVoice), "solo voiceOpeningDialogue uses singular address");

  // Crew ON: 1 human + Theo & Wren
  s->setSoloOptions(true, false);
  s->opening.line = 4;
  const std::string crewText = openingText(s->opening, 1u, s->companions.mask);
  const std::string crewVoice = speakableText(*s, 1u);
  CHECK(crewText.find('{') == std::string::npos, "crew openingText has no unexpanded tokens");
  CHECK(crewVoice.find('{') == std::string::npos, "crew voiceOpeningDialogue has no unexpanded tokens");
  CHECK(crewText.find("You all") != std::string::npos, "crew openingText addresses the 3-person crew");
  CHECK(crewVoice.find("You all") != std::string::npos, "crew voiceOpeningDialogue addresses the 3-person crew");
  CHECK(namesOf(s->partyView(1u)) == "June, Theo and Wren", "partyView names June, Theo and Wren");
 }

 std::cout << "companions_tests: ALL " << checks << " CHECKS PASSED\n";
 return 0;
}

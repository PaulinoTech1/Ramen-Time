// Co-op depth pass 4 (2026-12-10): no human, no fight. When every
// human leaves a live fight the crew used to keep fighting alone:
// companions killed a low boss and the seal was granted with nobody
// present. A live fight now holds until a player returns. The
// Kaedama arm also ends when the arming player leaves the party, so
// a remaining player's single press cannot begin the cycle.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"

using namespace ramen;
static int checks = 0;
#define CHECK(cond, msg) do { ++checks; if (!(cond)) { std::cerr << "FAIL [" << __LINE__ << "]: " << (msg) << "\n"; return 1; } } while (0)

static std::array<Input, 12> idle(unsigned mask) {
 std::array<Input, 12> in{};
 for (unsigned i = 0; i < 12; ++i) if ((mask & (1u << i)) != 0) in[i].connected = true;
 return in;
}
static void skipToExploring(Session& s, unsigned presence) {
 s.opening.stage = OpeningStage::Fight;
 s.progress.openingVictory = true;
 s.progress.result = RunResult::Victory;
 s.world.enter(presence);
}
static bool has(const std::string& hay, const char* needle) { return hay.find(needle) != std::string::npos; }

int main() {
 // 1. Regional fight, crew on, last human leaves at low boss HP:
 //    boss and crew freeze, no seal, note says the fight holds.
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  skipToExploring(*s, 1u);
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 1u), "regional fight starts solo with crew");
  for (int t = 0; t < 900; ++t) s->step(idle(1u), 1u);
  CHECK(s->regional.has_value(), "fight live after intro");
  CHECK(s->companions.mask != 0u, "crew present");
  s->regional->setBossHealth(30);
  const int sealsBefore = sealCount(s->bossProgress);
  int crewHpBefore = 0;
  for (int i = 0; i < 12; ++i) crewHpBefore += s->regional->arena().players[i].health;
  s->step(idle(0u), 0u); // last human leaves
  CHECK(has(s->ambientText, "left the party"), "leave announced");
  CHECK(has(s->ambientText, "fight holds"), "hold announced");
  for (int t = 0; t < 3600; ++t) s->step(idle(0u), 0u);
  CHECK(s->regional.has_value(), "fight still live, not resolved alone");
  CHECK(s->regional->bossHealth() == 30, "crew deals no damage with no human present");
  int crewHpAfter = 0;
  for (int i = 0; i < 12; ++i) crewHpAfter += s->regional->arena().players[i].health;
  CHECK(crewHpAfter == crewHpBefore, "boss deals no damage with no human present");
  CHECK(sealCount(s->bossProgress) == sealsBefore, "no seal granted to an empty party");
  // Human returns: the fight resumes (the returning player moves
  // under input again; crew egg supply is not the resume proof).
  const float xBefore = s->regional->arena().players[0].x;
  auto move = idle(1u);
  move[0].x = 1.f;
  for (int t = 0; t < 120; ++t) s->step(move, 1u);
  CHECK(s->regional.has_value() &&
        s->regional->arena().players[0].x > xBefore + 0.5f,
        "fight resumes when a player returns");
 }

 // 2. Regional fight, crew off, everyone leaves: holds, resumes.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 3u);
  for (int t = 0; t < 5; ++t) s->step(idle(3u), 3u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 3u), "regional fight starts as a pair");
  for (int t = 0; t < 900; ++t) s->step(idle(3u), 3u);
  const int hpBefore = s->regional->bossHealth();
  s->step(idle(0u), 0u);
  CHECK(has(s->ambientText, "fight holds"), "hold announced without crew");
  for (int t = 0; t < 600; ++t) s->step(idle(0u), 0u);
  CHECK(s->regional.has_value() && s->regional->bossHealth() == hpBefore,
        "empty party fight frozen");
 }

 // 3. Golden arena fight, crew on, last human leaves: target health
 //    and crew health freeze; no victory resolves alone.
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  s->opening.stage = OpeningStage::Fight;
  s->startHungryFight(1u);
  for (int t = 0; t < 900; ++t) s->step(idle(1u), 1u);
  CHECK(s->bossFightActive(), "Golden fight live");
  s->arena.targetHealth = 30;
  int crewHpBefore = 0;
  for (int i = 0; i < 12; ++i) crewHpBefore += s->arena.players[i].health;
  s->step(idle(0u), 0u);
  for (int t = 0; t < 3600; ++t) s->step(idle(0u), 0u);
  CHECK(s->arena.targetHealth == 30, "crew deals no Golden damage with no human present");
  int crewHpAfter = 0;
  for (int i = 0; i < 12; ++i) crewHpAfter += s->arena.players[i].health;
  CHECK(crewHpAfter == crewHpBefore, "Golden deals no damage with no human present");
  CHECK(s->progress.result == RunResult::Active, "no victory resolves for an empty party");
 }

 // 4. Kaedama arm ends when the arming player leaves the party.
 {
  Restaurant r;
  r.open();
  r.kaedamaOffered = true;
  r.diners[0].cursor = kActionKaedama;
  r.diners[1].cursor = kActionKaedama;
  auto in = idle(3u);
  for (int t = 0; t < 70; ++t) r.step(in, 3u);
  in[1].interact = true; r.step(in, 3u);
  in[1].interact = false; r.step(in, 3u);
  CHECK(r.kaedamaArmed && r.kaedamaArmedBy == 1, "P2 arms Kaedama");
  auto in1 = idle(1u);
  r.step(in1, 1u); // P2 leaves the party
  CHECK(!r.kaedamaArmed, "arm ends when the arming player leaves");
  in1[0].interact = true;
  const CounterAction res = r.step(in1, 1u);
  CHECK(res != CounterAction::Kaedama, "single press after armer left only re-arms");
  CHECK(r.kaedamaArmed && r.kaedamaArmedBy == 0, "remaining player arms on their own press");
 }

 // 5. Kaedama arm survives while the armer stays present (party
 //    confirm by design), and a corrupt armer index disarms.
 {
  Restaurant r;
  r.open();
  r.kaedamaOffered = true;
  r.kaedamaArmed = true;
  r.kaedamaArmedBy = 1;
  r.step(idle(3u), 3u);
  CHECK(r.kaedamaArmed, "arm survives while armer present");
  r.kaedamaArmedBy = 99;
  r.step(idle(3u), 3u);
  CHECK(!r.kaedamaArmed, "corrupt armer index disarms");
 }

 std::cout << "coop_depth4: " << checks << " checks PASS\n";
 return 0;
}

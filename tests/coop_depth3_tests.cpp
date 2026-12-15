// Co-op depth pass 3 (2026-12-10): 12-player truth under churn.
// Simultaneous joiners get distinct arrival spots, a human taking over
// a companion slot gets a fresh body, join/leave notes never eat a
// live banner, a disconnected slot does not drag the camera, and a
// leaver's held charge / revive channel ends with the leave.
#include <cmath>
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
 // 1. Eleven simultaneous joiners: twelve distinct spots, none stacked
 //    on the lead or each other, all beside the lead.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  s->world.walkers[0].x = 0.f; s->world.walkers[0].z = 0.f;
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  s->step(idle(4095u), 4095u);
  for (int i = 0; i < 12; ++i) {
   const float dx = s->world.walkers[i].x, dz = s->world.walkers[i].z;
   CHECK(dx * dx + dz * dz < 4.f, "every joiner arrives beside the lead");
   for (int j = 0; j < i; ++j)
    CHECK(std::abs(s->world.walkers[i].x - s->world.walkers[j].x) > 0.01f ||
          std::abs(s->world.walkers[i].z - s->world.walkers[j].z) > 0.01f,
          "simultaneous joiners never stack on one spot");
  }
  // Lead in a corner: offsets reflect inward, joiner not clamped onto lead.
  auto c = std::make_unique<Session>();
  skipToExploring(*c, 1u);
  c->world.walkers[0].x = 6.8f; c->world.walkers[0].z = 8.8f;
  for (int t = 0; t < 5; ++t) c->step(idle(1u), 1u);
  c->step(idle(3u), 3u);
  CHECK(std::abs(c->world.walkers[1].x - 6.8f) > 0.01f ||
        std::abs(c->world.walkers[1].z - 8.8f) > 0.01f,
        "corner lead joiner is not clamped onto the lead");
 }

 // 2. Human takes over a companion slot mid-fight: fresh body, not the
 //    companion's damaged or downed one.
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  skipToExploring(*s, 1u);
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  CHECK(s->companions.mask != 0u, "crew fills companion slots solo");
  CHECK(s->startRegionalFight(BossId::KettleWarden, 1u), "regional fight starts solo with crew");
  for (int t = 0; t < 10; ++t) s->step(idle(1u), 1u);
  auto& ar = s->regional->arena();
  ar.players[1].health = 0; // companion downed
  ar.players[1].poisonDoses = 1;
  s->step(idle(3u), 3u); // P2 human joins into the companion slot
  CHECK(ar.players[1].present, "takeover human is present");
  CHECK(ar.players[1].health == (ar.build[1].maxHealth > 0 ? ar.build[1].maxHealth : 100),
        "takeover human gets a fresh body, not the downed companion");
  CHECK(ar.players[1].poisonDoses == 0, "takeover human inherits no poison");
  CHECK(ar.players[1].reviveProtectionTicks > 0, "takeover human gets join protection");
  CHECK((s->companions.mask & 2u) == 0u, "companion vacates the human slot");
 }
 // 2b. A human who left downed rejoins downed: no leave-rejoin revive.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 3u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 3u), "regional fight starts as a pair");
  for (int t = 0; t < 10; ++t) s->step(idle(3u), 3u);
  auto& ar = s->regional->arena();
  ar.players[1].health = 0;
  s->step(idle(1u), 1u);
  for (int t = 0; t < 60; ++t) s->step(idle(1u), 1u);
  s->step(idle(3u), 3u);
  CHECK(ar.players[1].health == 0, "downed leaver rejoins downed, no exploit");
 }

 // 3. Join/leave note appends to a live banner instead of replacing it.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  s->ambientText = "Victory banner the party is reading.";
  s->ambientTextTicks = 240;
  s->step(idle(3u), 3u);
  CHECK(has(s->ambientText, "Victory banner"), "join note does not eat a live banner");
  CHECK(has(s->ambientText, "joined the party"), "join is still announced");
 }

 // 4. Disconnected present slot does not drag the camera. P1 connected
 //    at x=-6, P2 present-but-disconnected at x=+6: pan follows P1.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 3u);
  s->world.walkers[0].x = -6.f; s->world.walkers[0].z = 0.f;
  s->world.walkers[1].x = 6.f; s->world.walkers[1].z = 0.f;
  auto in = idle(1u); // P2 present, disconnected
  for (int t = 0; t < 5; ++t) s->step(in, 3u);
  CHECK(s->camera.explorationCamera().panX < -5.f,
        "exploration pan follows connected players, not a disconnected slot");
  // Nobody connected: frame holds on presence, never NaN or a jump.
  auto none = idle(0u);
  for (int t = 0; t < 5; ++t) s->step(none, 3u);
  CHECK(std::isfinite(s->camera.explorationCamera().panX), "all-disconnected pan stays finite");
 }

 // 5. Leaver's held charge and revive channel end with the leave; a
 //    later rejoin fires nothing stale.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 3u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 3u), "regional fight starts as a pair");
  for (int t = 0; t < 10; ++t) s->step(idle(3u), 3u);
  auto& ar = s->regional->arena();
  ar.players[1].charging = true;
  ar.players[1].chargeTicks = 60;
  ar.players[1].reviveTicks = 80;
  ar.players[1].reviveTarget = 0;
  s->step(idle(1u), 1u); // P2 leaves mid-charge
  CHECK(!ar.players[1].charging, "held charge ends with the leave");
  CHECK(ar.players[1].chargeTicks == 0, "charge ticks cleared on leave");
  CHECK(ar.players[1].reviveTicks == 0 && ar.players[1].reviveTarget == -1,
        "revive channel ends with the leave");
  for (int t = 0; t < 120; ++t) s->step(idle(1u), 1u);
  const int hpBefore = s->regional->bossHealth();
  s->step(idle(3u), 3u); // rejoin, no input held
  int activeEggs = 0;
  for (const auto& e : ar.eggs) if (e.active && e.owner == 1) ++activeEggs;
  CHECK(activeEggs == 0, "rejoin fires no stale charged egg");
  CHECK(s->regional->bossHealth() == hpBefore, "rejoin deals no stale damage");
 }

 // 6. A late joiner is brought up to half the best present human's level,
 //    keeps a higher saved level, and gets the street bowl after a win.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  s->levels[0].level = 10;
  s->levels[0].bossWins = 1;
  for (int t = 0; t < 3; ++t) s->step(idle(1u), 1u);
  CHECK(s->levels[0].level == 10, "catch-up does not lower the host");
  s->step(idle(3u), 3u);
  CHECK(s->levels[1].level == 5, "a late joiner catches up to half the lead's level");
  CHECK(s->levels[0].level == 10, "the host stays at their saved level");
  CHECK(has(s->ambientText, "Caught up to level 5."), "the join note names the level they reached");
  const int street = bowlIndex("reinforced_street");
  CHECK(street >= 0 && (s->loadouts[1].ownedBowls & (1u << static_cast<unsigned>(street))) != 0u,
        "a late joiner gets the street bowl once the party has a win");
  auto kept = std::make_unique<Session>();
  skipToExploring(*kept, 1u);
  kept->levels[0].level = 10;
  kept->levels[1].level = 8;
  for (int t = 0; t < 3; ++t) kept->step(idle(1u), 1u);
  kept->step(idle(3u), 3u);
  CHECK(kept->levels[1].level == 8, "a joiner already above the share keeps that level");
  CHECK(!has(kept->ambientText, "Caught up"), "no catch-up line when the joiner is already ahead");
 }
 // 7. The east street waits for a player who is on the way, then opens
 //    once they reach the mouth.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 3u);
  for (int t = 0; t < 20; ++t) s->step(idle(3u), 3u);
  s->world.walkers[0] = {6.9f, 0.f};
  s->world.walkers[1] = {1.9f, 0.f};
  s->world.gateCooldown = 0;
  auto push = idle(3u);
  push[0].x = 1.f;
  const auto before = s->world.area;
  s->step(push, 3u);
  CHECK(s->world.area == before, "the street waits while a player is still coming");
  CHECK(has(s->ambientText, "The gate is waiting"), "the wait tells the party to regroup");
  s->world.walkers[0] = {6.9f, 0.f};
  s->world.walkers[1] = {6.5f, 0.4f};
  s->world.gateCooldown = 0;
  s->ambientText.clear();
  s->ambientTextTicks = 0;
  s->step(push, 3u);
  CHECK(s->world.area != before, "the street opens once the coming player reaches the mouth");
 }

 std::cout << "coop_depth3: " << checks << " checks PASS\n";
 return 0;
}

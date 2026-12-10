// Co-op depth pass 5 (2026-12-10): exploration joiner/reconnect
// edges. The modal joiner rule (debate, endgame, festival, opening,
// menus, builder, scooter) never reached free exploration: a slot
// joining or reconnecting already holding Confirm fired the interact
// routing on its first tick, holding Collect retreated the whole
// party to the Market or opened the counter, and guard+dodge
// regrouped the party. Held latches seed on the join/reconnect
// tick; release-then-press acts, an idle joiner's next press is
// not eaten.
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
 // 1. Joiner holding Confirm: no interact on the join tick; after
 //    release, a fresh press interacts.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  auto in = idle(3u);
  in[1].interact = true;
  s->step(in, 3u);
  CHECK(has(s->ambientText, "joined the party"), "join announced");
  CHECK(!has(s->ambientText, "plaque"), "joiner holding Confirm does not interact on join tick");
  for (int t = 0; t < 5; ++t) s->step(in, 3u);
  CHECK(!has(s->ambientText, "plaque"), "held Confirm stays spent");
  s->step(idle(3u), 3u); // release
  s->step(in, 3u);       // fresh press
  CHECK(has(s->ambientText, "plaque"), "release-then-press interacts");
 }

 // 2. Idle joiner: the next press is not eaten.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  s->step(idle(3u), 3u); // join idle
  auto in = idle(3u);
  in[1].interact = true;
  s->step(in, 3u);
  CHECK(has(s->ambientText, "plaque"), "idle joiner's first press interacts");
 }

 // 3. Joiner holding Collect outside the Market: no party retreat;
 //    release-then-press retreats.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  s->world.area = AreaId::PortlandStreet;
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  auto in = idle(3u);
  in[1].collect = true;
  s->step(in, 3u);
  CHECK(s->world.area == AreaId::PortlandStreet, "joiner holding Collect does not retreat the party");
  for (int t = 0; t < 5; ++t) s->step(in, 3u);
  CHECK(s->world.area == AreaId::PortlandStreet, "held Collect stays spent");
  s->step(idle(3u), 3u);
  s->step(in, 3u);
  CHECK(s->world.area == AreaId::Market, "release-then-press retreats");
 }

 // 4. Joiner holding Collect in the Market: counter stays closed;
 //    release-then-press opens it.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  auto in = idle(3u);
  in[1].collect = true;
  s->step(in, 3u);
  CHECK(!s->meal.counterOpen, "joiner holding Collect does not open the counter");
  s->step(idle(3u), 3u);
  s->step(in, 3u);
  CHECK(s->meal.counterOpen, "release-then-press opens the counter");
 }

 // 5. Reconnect holding Confirm (presence never dropped): no
 //    interact on the reconnect tick.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 3u);
  for (int t = 0; t < 5; ++t) s->step(idle(3u), 3u);
  auto dropped = idle(1u); // P2 present, controller dropped
  for (int t = 0; t < 5; ++t) s->step(dropped, 3u);
  auto in = idle(3u);
  in[1].interact = true;
  s->step(in, 3u);
  CHECK(!has(s->ambientText, "plaque"), "reconnector holding Confirm does not interact");
  s->step(idle(3u), 3u);
  s->step(in, 3u);
  CHECK(has(s->ambientText, "plaque"), "release-then-press after reconnect interacts");
 }

 // 6. Joiner holding guard+dodge: no regroup; release-then-press
 //    regroups.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  const float leadX = s->world.walkers[0].x;
  const float leadZ = s->world.walkers[0].z;
  auto in = idle(3u);
  in[1].guard = true;
  in[1].dodge = true;
  s->step(in, 3u);
  CHECK(s->world.walkers[0].x == leadX && s->world.walkers[0].z == leadZ,
        "joiner holding guard+dodge does not regroup the party");
  CHECK(!has(s->ambientText, "regroup"), "no regroup announced on join tick");
  s->step(idle(3u), 3u);
  s->world.walkers[0].x = leadX + 3.f;
  s->step(in, 3u);
  CHECK(has(s->ambientText, "regroup"), "release-then-press regroups");
 }

 // 7. Existing player's held Collect still works while a joiner
 //    latch is active (latch is per-slot).
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  s->world.area = AreaId::PortlandStreet;
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  auto in = idle(3u);
  in[1].collect = true; // joiner holding
  s->step(in, 3u);
  CHECK(s->world.area == AreaId::PortlandStreet, "joiner latch holds");
  in[0].collect = true; // existing player presses
  s->step(in, 3u);
  CHECK(s->world.area == AreaId::Market, "existing player's Collect still retreats");
 }

 std::cout << "coop_depth5: " << checks << " checks PASS\n";
 return 0;
}

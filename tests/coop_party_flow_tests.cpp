// Co-op party flow refinement (autonomous run 2026-12-09): 2-12 players
// joining, playing, leaving. Presence churn must never strand a joiner
// across the map, leave a ghost in a fight, silently change the party,
// or let one player's Confirm complete another player's boss order.
#include <cmath>
#include <cstdint>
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
static float dist2(float ax, float az, float bx, float bz) { const float dx = ax - bx, dz = az - bz; return dx * dx + dz * dz; }

int main() {
 // 1. Join mid-exploration: the joiner arrives beside the party, announced
 //    by slot tag and name, not at the authored grid across the district.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  s->world.walkers[0].x = 5.5f; s->world.walkers[0].z = -6.f;
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  s->step(idle(3u), 3u);
  CHECK(dist2(s->world.walkers[1].x, s->world.walkers[1].z, 5.5f, -6.f) < 4.f,
        "joiner spawns beside the lead player, not across the district");
  CHECK(has(s->ambientText, "P2 (Theo) joined"), "join is announced with slot tag and name");
  // Leave is announced too.
  for (int t = 0; t < 300; ++t) s->step(idle(3u), 3u);
  s->step(idle(1u), 1u);
  CHECK(has(s->ambientText, "P2 (Theo) left"), "leave is announced with slot tag and name");
 }

 // 2. Join mid-regional-fight: the joiner is present in the arena on the
 //    next tick, protected briefly, and announced. (Before the fix the
 //    arena presence only synced when the crew mask changed, so a drop-in
 //    player was invisible and could not fight, be revived, or be hit.)
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 1u), "regional fight starts solo");
  for (int t = 0; t < 30; ++t) s->step(idle(1u), 1u);
  s->step(idle(3u), 3u);
  auto& ar = s->regional->arena();
  CHECK(ar.players[1].present, "mid-fight joiner is present in the regional arena");
  CHECK(ar.players[1].health > 0, "mid-fight joiner arrives alive");
  CHECK(ar.players[1].reviveProtectionTicks > 0, "mid-fight joiner gets brief protection");
  CHECK(has(s->ambientText, "P2 (Theo) joined"), "mid-fight join is announced");
  // 3. Leave mid-fight: no ghost. The departed slot leaves the arena, so
  //    wipe logic and boss targeting stop counting a player who is gone.
  for (int t = 0; t < 300; ++t) s->step(idle(3u), 3u);
  s->step(idle(1u), 1u);
  CHECK(!ar.players[1].present, "mid-fight leaver leaves the arena (no ghost)");
  CHECK(has(s->ambientText, "P2 (Theo) left"), "mid-fight leave is announced");
 }

 // 4. Downed partner leaves, remaining player down: the wipe resolves
 //    instead of waiting forever on a ghost who can never revive anyone.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 3u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 3u), "regional fight starts as a pair");
  for (int t = 0; t < 10; ++t) s->step(idle(3u), 3u);
  auto& ar = s->regional->arena();
  ar.players[0].health = 0;
  ar.players[1].health = 0;
  bool resolved = false;
  for (int t = 0; t < 900; ++t) { s->step(idle(2u), 2u); if (!s->regional.has_value()) { resolved = true; break; } }
  CHECK(resolved, "wipe resolves when the downed partner has left");
 }

 // 5. Everyone leaves mid-fight and returns: no wipe is recorded for a
 //    dropped party and boss progress is not lost.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 1u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 1u), "regional fight starts");
  for (int t = 0; t < 30; ++t) s->step(idle(1u), 1u);
  s->regional->arena().targetHealth -= 40;
  const int hpBefore = s->regional->bossHealth();
  for (int t = 0; t < 240; ++t) s->step(idle(0u), 0u);
  CHECK(s->regional.has_value(), "empty party does not end the fight");
  for (int t = 0; t < 5; ++t) s->step(idle(1u), 1u);
  CHECK(s->regional.has_value() && s->regional->arena().players[0].present, "returning player re-enters the fight");
  CHECK(s->regional->bossHealth() <= hpBefore, "boss damage dealt before the drop is kept");
 }

 // 6. Party order decision (interior flow 2026-12-12): the counter
 //    menu is shared party state (menuPlayer records who opened it;
 //    any human may confirm, companions never do, pinned in
 //    boss_shop_visit). One player steps inside, the other opens
 //    the menu, the first orders: no single press starts a fight.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 3u);
  s->world.area = AreaId::WorcesterCommon;
  s->world.walkers[0] = {kGeometryHallX, kGeometryHallZ};
  CHECK(s->bossChallengeAt(0) != BossId::Count, "geometry hall trigger arms the arm test");
  s->world.walkers[1] = s->world.walkers[0];
  s->world.gateCooldown = 0;
  s->step(idle(3u), 3u); // release latch
  auto in = idle(3u); in[0].interact = true; s->step(in, 3u);
  CHECK(!s->regionalActive() && s->shopVisit.active, "first Confirm steps inside, no fight");
  s->step(idle(3u), 3u);
  s->shopVisit.x[0] = 0.f; s->shopVisit.z[0] = kShopVisitCounterZ;
  s->shopVisit.x[1] = 0.f; s->shopVisit.z[1] = kShopVisitCounterZ;
  in = idle(3u); in[1].interact = true; s->step(in, 3u);
  CHECK(!s->regionalActive() && s->shopVisit.menuOpen && s->shopVisit.menuPlayer == 1,
        "second human opens the shared counter menu, still no fight");
  s->step(idle(3u), 3u);
  in = idle(3u); in[0].interact = true; s->step(in, 3u);
  CHECK(s->regionalActive(), "first human orders from the shared menu, fight starts");
 }

 // 7. Revive inside a multi-player party: P3 revives downed P2 while P1
 //    keeps fighting; XP banner names every present player.
 {
  auto s = std::make_unique<Session>();
  skipToExploring(*s, 7u);
  CHECK(s->startRegionalFight(BossId::KettleWarden, 7u), "regional fight starts as a trio");
  for (int t = 0; t < 10; ++t) s->step(idle(7u), 7u);
  auto& ar = s->regional->arena();
  ar.players[1].health = 0;
  ar.players[2].x = ar.players[1].x; ar.players[2].z = ar.players[1].z;
  auto in = idle(7u); in[2].interact = true;
  for (int t = 0; t < 200 && ar.players[1].health <= 0; ++t) s->step(in, 7u);
  CHECK(ar.players[1].health > 0, "third player revives the downed second player");
  s->awardVictoryXp(7u, false);
  CHECK(has(s->ambientText, "P1 (June)") && has(s->ambientText, "P2 (Theo)") && has(s->ambientText, "P3 (Wren)"),
        "victory XP banner names every present player by slot and name");
 }

 // 8. Presence churn soak: stochastic join/leave across 2-12 slots during
 //    exploration and a regional fight. Invariants every tick: companion
 //    mask disjoint from humans, arena presence matches humans+companions,
 //    positions finite, no soft-lock (steps keep returning).
 {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(true, false);
  skipToExploring(*s, 1u);
  std::uint32_t seed = 20261209u;
  auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return seed >> 8; };
  unsigned presence = 1u;
  bool inFight = false;
  for (int t = 0; t < 20000; ++t) {
   if (rnd() % 90 == 0) { // churn event
    const unsigned slot = rnd() % 12;
    if (slot != 0) presence ^= (1u << slot);
    if (presence == 0) presence = 1u;
   }
   if (!inFight && t == 6000) inFight = s->startRegionalFight(BossId::KettleWarden, presence);
   if (inFight && !s->regional.has_value()) inFight = false;
   auto in = idle(presence);
   for (unsigned i = 0; i < 12; ++i) if ((presence & (1u << i)) != 0) {
    in[i].x = static_cast<float>(static_cast<int>(rnd() % 3) - 1);
    in[i].z = static_cast<float>(static_cast<int>(rnd() % 3) - 1);
    in[i].fire = (rnd() % 9) == 0;
    in[i].interact = (rnd() % 23) == 0;
   }
   s->step(in, presence);
   CHECK((s->companions.mask & presence) == 0u, "companion never occupies a human slot under churn");
   if (s->regional.has_value()) {
    const unsigned eff = s->companions.effectivePresence(presence);
    for (unsigned i = 0; i < 12; ++i)
     CHECK(s->regional->arena().players[i].present == ((eff & (1u << i)) != 0),
           "arena presence matches party presence under churn");
   }
   for (unsigned i = 0; i < 12; ++i)
    CHECK(std::isfinite(s->world.walkers[i].x) && std::isfinite(s->world.walkers[i].z),
          "walker positions stay finite under churn");
  }
  CHECK(true, "20000-tick churn soak completed without soft-lock");
 }

 std::cout << "coop_party_flow: " << checks << " checks PASS\n";
 return 0;
}

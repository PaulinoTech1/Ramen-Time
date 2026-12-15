// Egg guarantee (Arena + Boss Combat Milestone Phase 1): every arena must
// ALWAYS offer a reachable, visible egg source for the whole fight. The
// Phase 0 audit proved the trap: regional fights refilled ONLY at the
// player's own invisible spawn pad while the renderer drew 12 supply piles
// that refilled nothing, with no restart and no leave, so a starved party
// facing a slow-killing boss was soft-locked. The fix (arena.h) makes the
// drawn piles refill in regional fights too; the renderer draws exactly the
// working piles. This suite pins the gameplay side per arena (all 19):
// every working pile refills, the pad still refills, depletion mid-fight
// recovers, disconnects do not latch, the revive loop restores eggs, and
// 12-player parties refill independently. The renderer side (drawn ==
// working) is not host-compilable; it rests on review + device evidence.
// Bosses are parked (Recovery, huge timer) throughout: this suite measures
// egg availability, not lethality.
#include "gameplay/boss_encounter.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace {
void check(bool ok, int line) {
  if (!ok) { std::cerr << "egg_guarantee failure at line " << line << "\n"; std::exit(1); }
}
}  // namespace
#define REQUIRE(x) check((x), __LINE__)

using namespace ramen;

namespace {

// Park the boss so egg availability is measured without interference.
template <typename Enc>
void park(Enc& e) {
  e.boss.state = BossState::Recovery;
  e.boss.timer = 100000;
}

std::array<Input, 12> connectedInputs(unsigned presence) {
  std::array<Input, 12> in{};
  for (unsigned i = 0; i < 12; ++i) in[i].connected = (presence & (1u << i)) != 0;
  return in;
}

// Steps until slot 0 picks up (events bit 1) or the budget is spent.
// Returns ticks waited, or -1.
template <typename Enc>
long ticksToPickup(Enc& e, unsigned presence, long budget) {
  auto in = connectedInputs(presence);
  for (long t = 0; t < budget; ++t) {
    e.step(in);
    const bool picked = (e.arena.players[0].events & 1u) != 0;
    e.arena.clearEvents();
    if (picked) return t;
  }
  return -1;
}

// Every working pile + the own pad refill a starved solo player.
template <typename Enc>
void checkEncounterPiles(const char* name, BossId id) {
  Enc e(id, 1);
  park(e);
  const int working = e.arena.wideArena ? Arena::kSupplyCount : 8;
  for (int k = 0; k < working; ++k) {
    auto& p = e.arena.players[0];
    p.x = Arena::supplyX(k);
    p.z = Arena::supplyZ(k);
    p.inventory = 0;
    p.pickupCooldown = 0;
    const long waited = ticksToPickup(e, 1, 120);
    REQUIRE(waited >= 0 && waited < 120);
    REQUIRE(p.inventory > 0);
  }
  // The own pad still refills (the fallback the fix keeps).
  {
    auto& p = e.arena.players[0];
    p.x = Arena::pad(0);
    p.z = Arena::padZ(0);
    p.inventory = 0;
    p.pickupCooldown = 0;
    REQUIRE(ticksToPickup(e, 1, 120) >= 0);
    REQUIRE(p.inventory > 0);
  }
  // RT-10: each regional pickup takes kEggStackTake (5) and caps at 8.
  {
    Enc f(id, 1);
    park(f);
    auto& p = f.arena.players[0];
    p.x = Arena::supplyX(0);
    p.z = Arena::supplyZ(0);
    p.inventory = 0;
    p.pickupCooldown = 0;
    auto in = connectedInputs(1);
    f.step(in);
    REQUIRE(p.inventory == kEggStackTake);
    for (int t = 0; t < 600; ++t) { f.step(in); f.arena.clearEvents(); }
    REQUIRE(p.inventory == 8);
  }
  std::printf("egg_guarantee: %s piles+pad refill, +5 grant, cap 8\n", name);
}

// Depletion mid-fight: inventory zeroed at an arbitrary position, the
// player walks to a pile and refills.
template <typename Enc>
void checkDepletionWalk(const char* name, BossId id) {
  Enc e(id, 1);
  park(e);
  auto& p = e.arena.players[0];
  p.x = 0;  // center-north: clear of every pile (nearest ~5 units) and pad
  p.z = -2.f;
  p.inventory = 0;
  p.pickupCooldown = 0;
  const float tx = Arena::supplyX(4), tz = Arena::supplyZ(4);
  long firstPickup = -1;
  // RT-10: RT-9 venue cover (e.g. the Truffle dividers) blocks the straight
  // diagonal, so the walk goes west along the open z=-2 row first, then to
  // the pile, the way a player routes around a divider.
  bool leg1 = true;
  for (long t = 0; t < 300; ++t) {
    auto in = connectedInputs(1);
    if (leg1 && std::fabs(p.x - tx) < .3f) leg1 = false;
    const float gx = tx, gz = leg1 ? -2.f : tz;
    const float mx = gx - p.x, mz = gz - p.z;
    const float ml = std::sqrt(mx * mx + mz * mz);
    if (ml > .3f) { in[0].x = mx / ml; in[0].z = mz / ml; }
    e.step(in);
    if ((p.events & 1u) != 0 && firstPickup < 0) firstPickup = t;
    e.arena.clearEvents();
  }
  if (!(firstPickup > 0 && firstPickup < 300)) std::printf("egg_guarantee: %s depletion walk failed (first=%ld, ended at %.2f,%.2f)\n", name, firstPickup, p.x, p.z);
  REQUIRE(firstPickup > 0 && firstPickup < 300);  // >0 pins the walk was required
  REQUIRE(p.inventory > 0);
  std::printf("egg_guarantee: %s depletion walk refills at tick %ld\n", name, firstPickup);
}

void checkGeometry() {
  Arena narrow(false);  // regional: clamp +/-7, 8 working piles
  REQUIRE(!narrow.wideArena && narrow.playerHalfWidth() == 7.f);
  for (int k = 0; k < 8; ++k) {
    REQUIRE(std::abs(Arena::supplyX(k)) <= 7.f && Arena::supplyZ(k) >= -4.5f && Arena::supplyZ(k) <= 5.f);
    REQUIRE(narrow.nearSupply(Arena::supplyX(k), Arena::supplyZ(k)));
  }
  // Piles 8-11 sit outside the narrow clamp and never refill there: no
  // player can stand on them, and the renderer must not draw them there.
  for (int k = 8; k < 12; ++k) {
    REQUIRE(std::abs(Arena::supplyX(k)) > 7.f);
    REQUIRE(!narrow.nearSupply(Arena::supplyX(k), Arena::supplyZ(k)));
    REQUIRE(!narrow.nearSupply(7.f, Arena::supplyZ(k)));
  }
  Arena wide(true);  // opening / rematch: clamp +/-10.5, 12 working piles
  REQUIRE(wide.wideArena && wide.playerHalfWidth() == 10.5f);
  for (int k = 0; k < 12; ++k) {
    REQUIRE(std::abs(Arena::supplyX(k)) <= 10.5f);
    REQUIRE(wide.nearSupply(Arena::supplyX(k), Arena::supplyZ(k)));
  }
  std::printf("egg_guarantee: pile geometry (8 narrow / 12 wide) pins\n");
}

void checkOpening() {
  // Opening leg: piles refill with collect (+5), never without it.
  Arena a(true);
  a.setPresence(1);
  a.boss.state = BossState::Recovery;
  a.boss.timer = 100000;
  auto& p = a.players[0];
  p.x = Arena::supplyX(0);
  p.z = Arena::supplyZ(0);
  p.inventory = 0;
  p.refillTicks = 0;
  auto in = connectedInputs(1);
  for (int t = 0; t < 60; ++t) a.step(in);
  REQUIRE(p.inventory == 0);  // no collect, no refill: the opening rule
  in[0].collect = true;
  a.step(in);
  REQUIRE(p.inventory == kEggStackTake);  // RT-10: 5 per interaction in the opening too
  std::printf("egg_guarantee: opening piles refill with collect only\n");
}

void checkDisconnect() {
  KettleWardenEncounter e(BossId::KettleWarden, 1);
  park(e);
  auto& p = e.arena.players[0];
  p.x = Arena::supplyX(4);
  p.z = Arena::supplyZ(4);
  p.inventory = 0;
  p.pickupCooldown = 0;
  auto in = connectedInputs(1);
  in[0].connected = false;
  for (int t = 0; t < 300; ++t) { e.step(in); e.arena.clearEvents(); }
  REQUIRE(p.inventory == 0);  // nothing while disconnected
  in[0].connected = true;
  const long waited = ticksToPickup(e, 1, 120);
  REQUIRE(waited >= 0 && p.inventory > 0);  // refill works after reconnect
  std::printf("egg_guarantee: disconnect/reconnect does not latch\n");
}

void checkReviveLoop() {
  KettleWardenEncounter e(BossId::KettleWarden, 3);
  park(e);
  REQUIRE(e.arena.allowRevive);
  auto& helper = e.arena.players[0];
  auto& downed = e.arena.players[1];
  helper.x = 0;
  helper.z = 0;
  downed.x = 1;
  downed.z = 0;
  downed.health = 0;
  downed.inventory = 0;
  auto in = connectedInputs(3);
  in[0].interact = true;
  for (int t = 0; t < 100; ++t) { e.step(in); e.arena.clearEvents(); }
  REQUIRE(downed.health == 50);        // revive completed
  REQUIRE(downed.inventory >= 6);      // revive grant restores eggs
  // The revived player can refill further at a pile.
  downed.x = Arena::supplyX(0);
  downed.z = Arena::supplyZ(0);
  downed.pickupCooldown = 0;
  in[0].interact = false;
  bool refilled = false;
  for (int t = 0; t < 600 && !refilled; ++t) {
    e.step(in);
    refilled = downed.inventory >= 8;
    e.arena.clearEvents();
  }
  REQUIRE(refilled);
  std::printf("egg_guarantee: revive loop restores eggs and refills to cap\n");
}

template <typename Enc>
void checkTwelvePlayer(const char* name, BossId id) {
  Enc e(id, 4095);
  park(e);
  for (unsigned i = 0; i < 12; ++i) {
    auto& p = e.arena.players[i];
    p.x = Arena::pad(static_cast<int>(i));
    p.z = Arena::padZ(static_cast<int>(i));
    p.inventory = 0;
    p.pickupCooldown = 0;
  }
  auto in = connectedInputs(4095);
  for (int t = 0; t < 120; ++t) { e.step(in); e.arena.clearEvents(); }
  for (unsigned i = 0; i < 12; ++i) REQUIRE(e.arena.players[i].inventory > 0);
  // Shared piles refill every slot too (no per-pile contention).
  for (unsigned i = 0; i < 12; ++i) {
    auto& p = e.arena.players[i];
    p.x = Arena::supplyX(static_cast<int>(i % 8));
    p.z = Arena::supplyZ(static_cast<int>(i % 8));
    p.inventory = 0;
    p.pickupCooldown = 0;
  }
  for (int t = 0; t < 120; ++t) { e.step(in); e.arena.clearEvents(); }
  for (unsigned i = 0; i < 12; ++i) REQUIRE(e.arena.players[i].inventory > 0);
  std::printf("egg_guarantee: %s 12-player pads+piles refill\n", name);
}

}  // namespace

int main() {
  checkGeometry();
  checkOpening();
  checkEncounterPiles<KettleWardenEncounter>("kettle", BossId::KettleWarden);
  checkEncounterPiles<CensusHenEncounter>("census", BossId::CensusHen);
  checkEncounterPiles<GlassbeakEncounter>("glassbeak", BossId::Glassbeak);
  checkEncounterPiles<RailConductorEncounter>("rail", BossId::RailConductor);
  checkEncounterPiles<BrineMatriarchEncounter>("brine", BossId::BrineMatriarch);
  checkEncounterPiles<ChalkCombEncounter>("chalk", BossId::ChalkComb);
  checkEncounterPiles<LatticeBantamEncounter>("lattice", BossId::LatticeBantam);
  checkEncounterPiles<BlizzardBroodyEncounter>("blizzard", BossId::BlizzardBroody);
  checkEncounterPiles<OrchardHenEncounter>("orchard", BossId::OrchardHen);
  checkEncounterPiles<ChimneyRoosterEncounter>("chimney", BossId::ChimneyRooster);
  checkEncounterPiles<BellringerEncounter>("bellringer", BossId::Bellringer);
  checkEncounterPiles<ArchivistChickEncounter>("archivist", BossId::ArchivistChick);
  checkEncounterPiles<BrothBrokerEncounter>("broker", BossId::BrothBroker);
  checkEncounterPiles<LanternFowlEncounter>("lantern", BossId::LanternFowl);
  checkEncounterPiles<ChashuEmperorEncounter>("chashu", BossId::ChashuEmperor);
  checkEncounterPiles<TonkotsuTitanEncounter>("tonkotsu", BossId::TonkotsuTitan);
  checkEncounterPiles<TruffleTyrantEncounter>("truffle", BossId::TruffleTyrant);
  checkEncounterPiles<GoldenChickenEncounter>("rematch", BossId::GoldenChicken);
  checkEncounterPiles<SusanoChickenEncounter>("susano", BossId::SusanoChicken);
  checkDepletionWalk<KettleWardenEncounter>("kettle", BossId::KettleWarden);
  checkDepletionWalk<TruffleTyrantEncounter>("truffle", BossId::TruffleTyrant);
  checkDepletionWalk<SusanoChickenEncounter>("susano", BossId::SusanoChicken);
  checkDepletionWalk<GoldenChickenEncounter>("rematch", BossId::GoldenChicken);
  checkDisconnect();
  checkReviveLoop();
  checkTwelvePlayer<KettleWardenEncounter>("kettle", BossId::KettleWarden);
  checkTwelvePlayer<TruffleTyrantEncounter>("truffle", BossId::TruffleTyrant);
  std::cout << "Egg guarantee: all 19 arenas refill from every working pile + pad, depletion/disconnect/revive/12p PASS\n";
  return 0;
}

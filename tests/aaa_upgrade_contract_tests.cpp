#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include "gameplay/arena_mechanics.h"
#include "gameplay/qte.h"
#include "gameplay/ramen_shops.h"
#include "gameplay/session.h"
#include "gameplay/street_pets.h"

using namespace ramen;

static void testDefaultsPreserveHostBench() {
 Session s;
 assert(!s.arena.combatJuiceEnabled);
 assert(s.autoCrossOpenStreets); // Gate-less Tier A: walk-through is the default
 assert(!s.holdToMash);
 assert(s.activeShopBuff == ShopBuffKind::None);
 assert(s.activeShopBuffTicks == 0);
}

static void testAll19ArenaMechanics() {
 // Verify all 19 BossId arenas evaluate cleanly across a 360-tick cycle.
 for (int b = 0; b < kBossCount; ++b) {
  const auto id = static_cast<BossId>(b);
  bool sawTelegraphOrActive = false;
  for (int t = 0; t < 360; t += 10) {
   const auto st = evaluateArenaMechanics(id, static_cast<std::uint64_t>(t));
   for (int h = 0; h < st.zoneCount; ++h) {
    const auto& z = st.zones[static_cast<std::size_t>(h)];
    assert(z.hx > 0.f && z.hz > 0.f);
    if (z.phase == ArenaHazardPhase::Telegraph || z.phase == ArenaHazardPhase::Active) {
     sawTelegraphOrActive = true;
    }
   }
  }
  assert(sawTelegraphOrActive);
 }
 // Flagship KettleWarden: staggered steam vents with telegraph before active
 bool kwTele = false, kwActive = false;
 for (int t = 0; t < 300; ++t) {
  const auto st = evaluateArenaMechanics(BossId::KettleWarden, static_cast<std::uint64_t>(t));
  assert(st.zoneCount >= 2);
  for (int h = 0; h < st.zoneCount; ++h) {
   if (st.zones[static_cast<std::size_t>(h)].phase == ArenaHazardPhase::Telegraph) kwTele = true;
   if (st.zones[static_cast<std::size_t>(h)].phase == ArenaHazardPhase::Active) kwActive = true;
  }
 }
 assert(kwTele && kwActive);

 // Flagship BlizzardBroody: ice patch + wind gusts blocked by shelter
 bool bbIce = false, bbWind = false;
 for (int t = 0; t < 360; ++t) {
  const auto st = evaluateArenaMechanics(BossId::BlizzardBroody, static_cast<std::uint64_t>(t));
  if (st.icePatchActive) bbIce = true;
  if (std::abs(st.windPushX) > 0.001f) bbWind = true;
 }
 assert(bbIce && bbWind);

 // Flagship RailConductor: track sweep warning + active sweep
 bool rcTele = false, rcActive = false;
 for (int t = 0; t < 360; ++t) {
  const auto st = evaluateArenaMechanics(BossId::RailConductor, static_cast<std::uint64_t>(t));
  for (int h = 0; h < st.zoneCount; ++h) {
   if (st.zones[static_cast<std::size_t>(h)].phase == ArenaHazardPhase::Telegraph) rcTele = true;
   if (st.zones[static_cast<std::size_t>(h)].phase == ArenaHazardPhase::Active) rcActive = true;
  }
 }
 assert(rcTele && rcActive);
}

static void testShopBuffsAndRamenPassport() {
 for (int i = 0; i < kDistrictShopCount; ++i) {
  const auto b = shopBuffFor(i);
  assert(b != ShopBuffKind::None);
  const char* lbl = shopBuffLabel(b);
  assert(lbl != nullptr && lbl[0] != '\0');
 }
 const std::string p0 = formatRamenPassport(0u);
 assert(p0.find("0/18") != std::string::npos); // passport denominator 18 (Boss 2026-12-15)
 const std::string pAll = formatRamenPassport((1u << kDistrictShopCount) - 1u);
 assert(pAll.find("18/18") != std::string::npos);
 assert(pAll.find("MASTER TASTER OF THE 508") != std::string::npos);

 // BonusXp buff boosts awardXp by +20%
 Session s;
 s.activeShopBuff = ShopBuffKind::BonusXp;
 s.activeShopBuffTicks = 600;
 const int xpBefore = s.levels[0].xp;
 s.awardXp(1u, 100, false);
 // +20% banks 120 XP: level 1->2 consumes the 100-XP threshold and
 // 20 XP carries into level 2 (xp is progress within the level).
 assert(s.levels[0].level == 2);
 assert(s.levels[0].xp - xpBefore == 20);
}

static void testStreetPetDogFollow() {
 StreetPets pets;
 pets.rebuildForArea(AreaId::ElmPark, 1);
 int dogIdx = -1;
 for (int i = 0; i < pets.count; ++i) {
  if (pets.pets[static_cast<std::size_t>(i)].kind == PetKind::Dog) { dogIdx = i; break; }
 }
 assert(dogIdx >= 0);
 const std::string line = pets.pet(dogIdx, 0, false);
 assert(!line.empty());
 assert(pets.pets[static_cast<std::size_t>(dogIdx)].followPlayer == 0);
 assert(pets.pets[static_cast<std::size_t>(dogIdx)].followTicks == 240);
 assert(pets.playerIsPetting(0));

 // Finish petting animation, then verify dog trots toward player 0
 for (int t = 0; t < kPetAnimDurationTicks + 1; ++t) pets.step();
 assert(!pets.playerIsPetting(0));
 float px[12]{}, pz[12]{};
 px[0] = 0.0f; pz[0] = 0.0f;
 const float d0 = std::hypot(px[0] - pets.pets[static_cast<std::size_t>(dogIdx)].x,
                             pz[0] - pets.pets[static_cast<std::size_t>(dogIdx)].z);
 for (int t = 0; t < 40; ++t) pets.step(px, pz, 1u);
 const float d1 = std::hypot(px[0] - pets.pets[static_cast<std::size_t>(dogIdx)].x,
                             pz[0] - pets.pets[static_cast<std::size_t>(dogIdx)].z);
 assert(d1 < d0);
}

static void testHoldToMashAccessibility() {
 QteSequence q;
 q.holdToMashEnabled = true;
 QtePrompt pr{};
 pr.action = QteAction::Mash;
 pr.targetPlayer = 0;
 pr.windowTicks = 150;
 pr.mashThreshold = 4;
 assert(q.begin(&pr, 1, true));
 std::array<Input, 12> in{};
 in[0].connected = true;
 // Advance past PromptPreparation
 for (int t = 0; t < kQtePromptPreparationTicks + 1; ++t) q.step(in, 1u);
 assert(q.state == QteState::AwaitingInput);
 // Hold dodge steadily without rapid tapping
 in[0].dodge = true;
 for (int t = 0; t < 60 && !q.results[0].responded; ++t) q.step(in, 1u);
 assert(q.results[0].responded);
 assert(q.results[0].success);
}

static void testAutoCrossOpenStreetsAndLowHpWayfinding() {
 Session s;
 // A real post-opening exploration state: setting exploring alone
 // leaves Session in the opening/counter branch, which never reaches
 // gate travel.
 s.opening.stage = OpeningStage::Fight;
 s.progress.openingVictory = true;
 s.progress.result = RunResult::Victory;
 s.world.enter(1u);
 s.world.area = AreaId::Market;
 s.world.gateCooldown = 0;
 s.autoCrossOpenStreets = true;
 // Place P0 at Market east gate (Market -> Canal, unguarded) and push east
 const auto& mdef = kAreas[static_cast<std::size_t>(AreaId::Market)];
 s.world.walkers[0].x = mdef.eastGateX;
 s.world.walkers[0].z = 0.0f;
 std::array<Input, 12> in{};
 in[0].connected = true;
 in[0].x = 1.0f; // push east without pressing Confirm
 // Gate-less Tier A (821f4d47): the crossing happens at the seam (the
 // walk bound), not in the arch mouth, so hold east from the mouth the
 // way a player walks through. One metre at walk speed is ~17 ticks.
 for (int t = 0; t < 60 && s.world.area == AreaId::Market; ++t) s.step(in, 1u);
 assert(s.world.area == AreaId::Canal);

 // Low-HP wayfinding steers to open district ramen shop when HP < 50
 s.world.area = AreaId::ShrewsburyStreet; // has an always-open tasting hall
 s.arena.players[0].health = 35;
 float wx = 0.f, wz = 0.f;
 Session::WaypointIntent intent = Session::WaypointIntent::MainObjective;
 const bool hasWp = s.wayfindingIntentWaypoint(1u, wx, wz, intent);
 assert(hasWp);
 assert(intent == Session::WaypointIntent::NearestShop);
}

int main() {
 testDefaultsPreserveHostBench();
 testAll19ArenaMechanics();
 testShopBuffsAndRamenPassport();
 testStreetPetDogFollow();
 testHoldToMashAccessibility();
 testAutoCrossOpenStreetsAndLowHpWayfinding();
 std::printf("aaa_upgrade_contract_tests: ALL PASSED\n");
 return 0;
}

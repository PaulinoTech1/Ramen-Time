// Cats and street pets refinement (2026-12-09 autonomous run).
// Audit findings pinned here:
// - Pets could wander into boss trigger discs (petSpotClear only kept
//   them from gates), crowding the shop counter a Confirm press orders at.
// - Pet cooldown was set but never enforced: repeated presses healed
//   +5 HP each, silently (the heal was never announced).
// - Recognition was per district, so a pet never petted "remembered" you.
// - The same named pet lived in several districts at once (12 templates,
//   23 slots).
// - Pets had no Shell Shock era reaction.
#include "gameplay/session.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

using namespace ramen;
static long checks = 0;
static void require(bool ok, const char* msg) {
  ++checks;
  if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
}

// Boss/landmark trigger discs (radius 2) a pet must never stand in,
// listed independently of street_pets.h so the table cannot drift silently.
struct Disc { AreaId area; float x, z; };
static const Disc kDiscs[] = {
  {AreaId::Market, kGoldenRematchX, kGoldenRematchZ},
  {AreaId::Canal, kPressureHouseX, kPressureHouseZ},
  {AreaId::Canal, kBrothLabX, kBrothLabZ},
  {AreaId::KelleySquare, kPorkHouseX, kPorkHouseZ},
  {AreaId::KelleySquare, kLibraryStacksX, kLibraryStacksZ},
  {AreaId::WorcesterCommon, kGlassGardenX, kGlassGardenZ},
  {AreaId::WorcesterCommon, kTruffleHouseX, kTruffleHouseZ},
  {AreaId::WorcesterCommon, kConvergenceX, kConvergenceZ},
  {AreaId::WorcesterCommon, kGeometryHallX, kGeometryHallZ},
  {AreaId::WorcesterCommon, kBellTowerX, kBellTowerZ},
  {AreaId::PortlandStreet, kLedgerOfficeX, kLedgerOfficeZ},
  {AreaId::PortlandStreet, kRailPlatformX, kRailPlatformZ},
  {AreaId::PortlandStreet, kLanternHouseX, kLanternHouseZ},
  {AreaId::SouthbridgeStreet, kChimneyworksX, kChimneyworksZ},
  {AreaId::SouthbridgeStreet, kMissRamenX, kMissRamenZ},
  {AreaId::SouthbridgeStreet, kHurricaneBettysX, kHurricaneBettysZ},
  {AreaId::NorwichStreet, kMachineShopX, kMachineShopZ},
  {AreaId::QuinsigamondLake, kLakeShallowsX, kLakeShallowsZ},
  {AreaId::QuinsigamondLake, kOrchardX, kOrchardZ},
  {AreaId::ShrewsburyStreet, kTradingFloorX, kTradingFloorZ},
  {AreaId::ElmPark, kElmParkX, kElmParkZ},
};
static bool inDisc(AreaId a, float x, float z) {
  for (const auto& d : kDiscs) {
    if (d.area != a) continue;
    const float dx = x - d.x, dz = z - d.z;
    if (dx * dx + dz * dz <= 4.f) return true;
  }
  return false;
}
static const AreaId kOutdoor[10] = {AreaId::Market, AreaId::Canal, AreaId::KelleySquare,
  AreaId::WorcesterCommon, AreaId::PortlandStreet, AreaId::SouthbridgeStreet,
  AreaId::NorwichStreet, AreaId::QuinsigamondLake, AreaId::ShrewsburyStreet, AreaId::ElmPark};

static void exploreIn(Session& s, AreaId area) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena = makeOpeningFight();
  s.applyBuilds();
  s.arena.setPresence(1u);
  s.meal.beginFight();
  s.progress.result = RunResult::Victory;
  s.progress.openingVictory = true;
  s.world.enter(1u);
  s.world.area = area;
  s.world.visited |= (1u << static_cast<unsigned>(area));
  s.world.gateCooldown = 0;
  s.world.confirmHeld.fill(false);
}

int main() {
  // Unique names citywide; spawn and long wander never enter a trigger disc.
  {
    std::set<std::string> names;
    int total = 0;
    for (const auto area : kOutdoor) {
      StreetPets pets;
      pets.rebuildForArea(area);
      require(pets.count >= 2, "every outdoor district carries pets");
      for (int i = 0; i < pets.count; ++i) {
        const auto& p = pets.pets[static_cast<std::size_t>(i)];
        ++total;
        require(names.insert(p.name).second, "no named pet lives in two districts at once");
        require(StreetPets::petSpotClear(area, p.x, p.z), "pet spawns on clear ground");
        require(!inDisc(area, p.x, p.z), "pet spawns outside boss trigger discs");
      }
      for (int t = 0; t < 20000; ++t) {
        pets.step();
        for (int i = 0; i < pets.count; ++i) {
          const auto& p = pets.pets[static_cast<std::size_t>(i)];
          require(!inDisc(area, p.x, p.z), "wandering pet never enters a boss trigger disc");
          require(StreetPets::petSpotClear(area, p.x, p.z), "wandering pet stays on clear ground");
        }
      }
    }
    require(total == 23, "23 street pets across 10 outdoor districts");
  }
  // Recognition is per pet, not per district.
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::ElmPark);
    require(pets.count == 3, "Elm Park has 3 pets");
    const std::string first = pets.pet(0, 0);
    require(first.find("remembers") == std::string::npos, "first petting is a first meeting");
    const std::string other = pets.pet(1, 0);
    require(other.find("remembers") == std::string::npos,
            "a different pet in the same district does not remember you yet");
    const std::string again = pets.pet(0, 0);
    require(again.find("remembers") != std::string::npos, "the same pet remembers you");
  }
  // Shell Shock era reaction, and the pre-Shell-Shock line is unchanged in kind.
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    const std::string calm = pets.pet(0, 0, false, false);
    require(calm.find("chicken") == std::string::npos, "no chicken talk before Shell Shock");
    StreetPets pets2;
    pets2.rebuildForArea(AreaId::Market);
    const std::string shocked = pets2.pet(0, 0, false, true);
    require(shocked.find("chicken") != std::string::npos,
            "pets react to the Shell Shock era");
    require(shocked.find(pets2.pets[0].name) != std::string::npos, "line names the pet");
  }
  // Session: cooldown enforced, heal announced, prompt honest during cooldown.
  {
    Session s;
    exploreIn(s, AreaId::Market);
    std::array<Input, 12> idle{};
    idle[0].connected = true;
    for (int t = 0; t < 5; ++t) s.step(idle, 1u);
    require(s.streetPets.count >= 2, "Market pets spawned");
    // Park one pet on known-clear ground away from counters and triggers.
    s.streetPets.pets[0].x = 0.f;
    s.streetPets.pets[0].z = 5.f;
    s.streetPets.pets[0].vx = 0.f;
    s.streetPets.pets[0].vz = 0.f;
    s.streetPets.pets[0].waitTicks = 100000;
    s.world.walkers[0] = {0.5f, 5.f};
    s.arena.players[0].health = 50;
    require(s.explorationGuideText(1u).find("Press Confirm to pet") != std::string::npos,
            "guide prompts petting when the pet is ready");
    std::array<Input, 12> press = idle;
    press[0].interact = true;
    s.world.confirmHeld.fill(false);
    s.step(press, 1u);
    require(s.arena.players[0].health == 55, "petting heals 5 HP");
    require(s.ambientText.find("+5 HP") != std::string::npos, "the heal is announced");
    require(s.explorationGuideText(1u).find("Press Confirm to pet") == std::string::npos,
            "no pet prompt while the pet needs space");
    s.step(idle, 1u);
    s.world.walkers[0] = {0.5f, 5.f};
    s.world.confirmHeld.fill(false);
    s.step(press, 1u);
    require(s.arena.players[0].health == 55, "cooldown press does not heal again");
    require(s.ambientText.find("space") != std::string::npos,
            "cooldown press explains itself");
    for (int t = 0; t < 130; ++t) { s.world.walkers[0] = {0.5f, 5.f}; s.step(idle, 1u); }
    s.world.walkers[0] = {0.5f, 5.f};
    s.world.confirmHeld.fill(false);
    s.step(press, 1u);
    require(s.arena.players[0].health == 60, "petting heals again after cooldown");
  }
  std::printf("street_pets_refinement_tests: %ld checks passed\n", checks);
  return 0;
}

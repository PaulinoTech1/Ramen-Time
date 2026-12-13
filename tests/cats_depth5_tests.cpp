// Cats depth pass 5 (2026-12-10 dual PR train).
// Audit findings pinned here:
// - petSpotClear excluded the 21 boss/venue trigger discs but not the
//   8 outdoor landmark discs (Green Hill Park, Union Station, City
//   Hall steps, Mechanics Hall, Bancroft Tower, Blackstone Canal,
//   Totality wall, Antiquarian Society): pets wandered into read-the-
//   landmark ground and crowded that press.
// - The guide pet prompt gated only on talk candidates, so beside a
//   landmark (or chat speaker) it promised a pet press that routing
//   gives to the landmark/chat branch above pets.
// - Corrupt state was not fail-closed: rebuildForArea indexed the
//   slot-offset table out of bounds for a corrupt AreaId,
//   petSpotClear indexed kAreas for Count/corrupt areas and accepted
//   NaN positions, step/nearestPet trusted a corrupt count past the
//   3-pet array, catalogIndex 23..31 claimed recognition from mask
//   bits no catalog pet owns, a null name/breed crashed pet(), and
//   areaBefriended answered for AreaId::Count.
#include "gameplay/session.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <set>
#include <string>

using namespace ramen;
static long checks = 0;
static void require(bool ok, const char* msg) {
  ++checks;
  if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
}
static bool has(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
static const AreaId kOutdoor[10] = {AreaId::Market, AreaId::Canal, AreaId::KelleySquare,
  AreaId::WorcesterCommon, AreaId::PortlandStreet, AreaId::SouthbridgeStreet,
  AreaId::NorwichStreet, AreaId::QuinsigamondLake, AreaId::ShrewsburyStreet, AreaId::ElmPark};

int main() {
  // Denominator: 23 named pets, unique identity, clear spawn ground.
  int total = 0;
  std::set<std::string> names;
  std::set<int> catalog;
  for (const auto area : kOutdoor) {
    StreetPets pets;
    pets.rebuildForArea(area);
    require(pets.count >= 2 && pets.count <= kMaxStreetPets, "district pet count in range");
    for (int i = 0; i < pets.count; ++i) {
      ++total;
      const auto& p = pets.pets[static_cast<std::size_t>(i)];
      require(names.insert(p.name).second, "pet name unique across districts");
      require(catalog.insert(p.catalogIndex).second, "catalog index unique");
      require(p.catalogIndex >= 0 && p.catalogIndex < 23, "catalog index in catalog");
      require(StreetPets::petSpotClear(area, p.x, p.z), "spawn on clear ground");
    }
    // Wander stays out of every trigger disc, landmarks included.
    for (int t = 0; t < 900; ++t) pets.step(nullptr, nullptr, 0u, 12, false);
    for (int i = 0; i < pets.count; ++i) {
      const auto& p = pets.pets[static_cast<std::size_t>(i)];
      require(std::isfinite(p.x) && std::isfinite(p.z), "wander finite");
      require(StreetPets::petSpotClear(area, p.x, p.z), "wander stays on clear ground");
    }
  }
  require(total == 23, "23 street pets audited");

  // Every outdoor site disc (boss, venue, landmark) is pet-free ground.
  int sites = 0;
  for (const auto& site : kSites) {
    if (site.area == AreaId::TechnocopiaLobby || site.area == AreaId::TechnocopiaResearch) continue;
    ++sites;
    require(!StreetPets::petSpotClear(site.area, site.x, site.z),
            "pet spot clear excludes every outdoor site disc");
  }
  require(sites == 31, "31 outdoor site discs audited (the Green Street doors joined 2026-12-13)");

  // Corrupt state fails closed, mutating nothing.
  {
    StreetPets pets;
    pets.rebuildForArea(static_cast<AreaId>(99));
    require(pets.count == 0, "corrupt area spawns no pets");
    pets.rebuildForArea(static_cast<AreaId>(-1));
    require(pets.count == 0, "negative area spawns no pets");
    require(!StreetPets::petSpotClear(AreaId::Count, 0.f, 0.f), "Count area has no pet ground");
    require(!StreetPets::petSpotClear(static_cast<AreaId>(99), 0.f, 0.f), "corrupt area no pet ground");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    require(!StreetPets::petSpotClear(AreaId::Market, nan, 0.f), "NaN x is not clear ground");
    require(!StreetPets::petSpotClear(AreaId::Market, 0.f, nan), "NaN z is not clear ground");
    const float inf = std::numeric_limits<float>::infinity();
    require(!StreetPets::petSpotClear(AreaId::Market, inf, 0.f), "infinite x is not clear ground");
  }
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    pets.count = 99; // corrupt: past the 3-pet array
    pets.step(nullptr, nullptr, 0u, 12, false);
    require(pets.nearestPet(pets.pets[0].x, pets.pets[0].z) == 0, "nearest bounded by array");
    require(!pets.playerIsPetting(0), "petting scan bounded by array");
    pets.count = -3;
    pets.step(nullptr, nullptr, 0u, 12, false);
    require(pets.nearestPet(0.f, 0.f) == -1, "negative count finds no pet");
    require(pets.pet(0, 0).empty(), "negative count pets nothing");
  }
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    pets.pets[0].catalogIndex = 23; // no catalog pet owns bit 23
    pets.befriendedPetsMask |= (1u << 23);
    pets.befriendedPetsByPlayer[0] |= (1u << 23);
    require(!pets.petRecognized(pets.pets[0]), "bit 23 claims no recognition");
    require(!pets.petRecognizedBy(pets.pets[0], 0), "bit 23 claims no per-player recognition");
    const unsigned before = pets.befriendedPetsMask;
    const std::string line = pets.pet(0, 0);
    require(!has(line, "remembers"), "corrupt catalog index is a first meeting");
    require(pets.befriendedPetsMask == before, "corrupt catalog index sets no mask bit");
    pets.befriendedAreasMask |= (1u << static_cast<unsigned>(AreaId::Count));
    require(!pets.areaBefriended(AreaId::Count), "Count is not a befriended area");
  }
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    pets.pets[0].name = nullptr;
    const unsigned areasBefore = pets.befriendedAreasMask;
    require(pets.pet(0, 0).empty(), "null name pets nothing");
    require(pets.befriendedAreasMask == areasBefore, "null name mutates nothing");
    pets.pets[0].name = "Mochi";
    pets.pets[0].breed = nullptr;
    require(pets.pet(0, 0).empty(), "null breed pets nothing");
  }

  // Guide prompt mirrors the press: a landmark disc claims Confirm
  // above pets, so no pet prompt (or cooldown line) there.
  {
    Session s;
    s.opening.stage = OpeningStage::Fight;
    s.progress.beginRun(RunKind::Opening);
    s.arena = makeOpeningFight();
    s.applyBuilds();
    s.arena.setPresence(1u);
    s.meal.beginFight();
    s.progress.result = RunResult::Victory;
    s.progress.openingVictory = true;
    s.world.enter(1u);
    s.world.area = AreaId::Market;
    s.world.visited |= (1u << static_cast<unsigned>(AreaId::Market));
    s.world.gateCooldown = 0;
    s.world.confirmHeld.fill(false);
    std::array<Input, 12> idle{};
    idle[0].connected = true;
    for (int t = 0; t < 5; ++t) s.step(idle, 1u);
    auto placePet = [&](float x, float z) {
      s.streetPets.pets[0].x = x;
      s.streetPets.pets[0].z = z;
      s.streetPets.pets[0].vx = 0.f;
      s.streetPets.pets[0].vz = 0.f;
      s.streetPets.pets[0].waitTicks = 100000;
      s.streetPets.pets[0].petCooldown = 0;
    };
    // Green Hill Park disc (2,0): landmark wins the press.
    s.world.walkers[0] = {2.f, 0.f};
    placePet(2.5f, 0.f);
    std::string guide = s.explorationGuideText(1u);
    require(!has(guide, "Press Confirm to pet"),
            "no pet prompt while landmark wins the press");
    s.streetPets.pets[0].petCooldown = 60;
    guide = s.explorationGuideText(1u);
    require(!has(guide, "some space before petting again"),
            "no cooldown prompt while landmark wins the press");
    // Pet-only spot: prompt and cooldown explanation return.
    placePet(0.f, 5.f);
    s.world.walkers[0] = {0.5f, 5.f};
    guide = s.explorationGuideText(1u);
    require(has(guide, "Press Confirm to pet"), "pet prompt at pet-only spot");
    s.streetPets.pets[0].petCooldown = 60;
    guide = s.explorationGuideText(1u);
    require(has(guide, "some space before petting again"),
            "cooldown explained at pet-only spot");
  }

  std::printf("cats_depth5_tests: %ld checks passed\n", checks);
  return 0;
}

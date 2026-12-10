// Cats depth pass 3 (2026-12-10 dual PR train).
// Audit findings pinned here:
// - Recognition was per pet but player-agnostic: P2's first petting read
//   "remembers your last visit" after P1 had petted the same animal.
// - Returning lines ignored rain and had cats trot.
// - Pets never noticed the settled city after Susano; Shell Shock
//   sky-checking ran forever.
// - Guide prompt went silent during pet cooldown while a press still
//   routed to the pet and explained itself.
// - pet() accepted out-of-range player slots.
#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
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
  int total = 0;
  for (const auto area : kOutdoor) {
    StreetPets probe;
    probe.rebuildForArea(area);
    for (int i = 0; i < probe.count; ++i) {
      ++total;
      const bool cat = probe.pets[static_cast<std::size_t>(i)].kind == PetKind::Cat;
      // Recognition belongs to the player who earned it.
      {
        StreetPets pets;
        pets.rebuildForArea(area);
        require(!has(pets.pet(i, 0), "remembers"), "P1 first petting is a first meeting");
        require(!has(pets.pet(i, 1), "remembers"),
                "P2 first petting is a first meeting even after P1 petted");
        require(has(pets.pet(i, 0), "remembers"), "P1 return visit is remembered");
        require(has(pets.pet(i, 1), "remembers"), "P2 return visit is remembered");
        require(!has(pets.pet(i, 11), "remembers"), "P12 first petting is a first meeting");
      }
      // Returning lines know the weather and the animal.
      {
        StreetPets pets;
        pets.rebuildForArea(area);
        pets.pet(i, 0);
        const std::string wet = pets.pet(i, 0, true);
        require(has(wet, "remembers") && has(wet, "rain"),
                "returning line names the rain");
        if (cat) require(!has(wet, "trots"), "cats do not trot");
      }
      // Settled city after Susano: no eternal sky-checking.
      {
        StreetPets pets;
        pets.rebuildForArea(area);
        const std::string settled = pets.pet(i, 0, false, true, 12, true);
        require(has(settled, "settled"), "pet notices the settled city");
        require(!has(settled, "chicken"), "no sky-checking after completion");
        const std::string settledReturn = pets.pet(i, 0, true, true, 12, true);
        require(has(settledReturn, "remembers") && has(settledReturn, "settled") &&
                has(settledReturn, "rain"),
                "settled returning line keeps recognition and rain");
        if (cat) require(!has(settledReturn, "trots"), "settled cats do not trot");
      }
    }
  }
  require(total == 23, "23 street pets audited");

  // Out-of-range player slots pet nothing and set no state.
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    require(pets.pet(0, -1).empty(), "negative player pets nothing");
    require(pets.pet(1, 12).empty(), "player 12 pets nothing");
    require(pets.pets[1].followPlayer == -1, "invalid player sets no follow target");
    require(pets.pets[0].petCooldown == 0, "invalid player sets no cooldown");
  }

  // Dog follow never enters a boss trigger disc, even toward its player.
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    int dog = -1;
    for (int i = 0; i < pets.count; ++i)
      if (pets.pets[static_cast<std::size_t>(i)].kind == PetKind::Dog) dog = i;
    require(dog >= 0, "Market has a dog");
    pets.pet(dog, 0);
    pets.pets[static_cast<std::size_t>(dog)].petAnimTicks = 0;
    pets.pets[static_cast<std::size_t>(dog)].x = kGoldenRematchX + 2.6f;
    pets.pets[static_cast<std::size_t>(dog)].z = kGoldenRematchZ;
    float px[12]{}, pz[12]{};
    px[0] = kGoldenRematchX;
    pz[0] = kGoldenRematchZ;
    for (int t = 0; t < 300; ++t) {
      pets.step(px, pz, 1u);
      const auto& p = pets.pets[static_cast<std::size_t>(dog)];
      require(StreetPets::petSpotClear(AreaId::Market, p.x, p.z),
              "following dog stays out of the boss disc");
    }
  }

  // Guide prompt and press agree during cooldown.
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
    s.streetPets.pets[0].x = 0.f;
    s.streetPets.pets[0].z = 5.f;
    s.streetPets.pets[0].vx = 0.f;
    s.streetPets.pets[0].vz = 0.f;
    s.streetPets.pets[0].waitTicks = 100000;
    s.world.walkers[0] = {0.5f, 5.f};
    require(has(s.explorationGuideText(1u), "Press Confirm to pet"),
            "guide prompts petting when ready");
    std::array<Input, 12> press = idle;
    press[0].interact = true;
    s.world.confirmHeld.fill(false);
    s.step(press, 1u);
    s.world.walkers[0] = {0.5f, 5.f};
    const std::string guide = s.explorationGuideText(1u);
    require(!has(guide, "Press Confirm to pet"), "no pet press prompt during cooldown");
    require(has(guide, "some space"), "guide names the cooldown the press would explain");
  }

  std::printf("cats_depth3_tests: %ld checks passed\n", checks);
  return 0;
}

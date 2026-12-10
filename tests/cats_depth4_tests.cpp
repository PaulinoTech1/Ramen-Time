// Cats depth pass 4 (2026-12-10 dual PR train).
// Audit findings pinned here:
// - Guide prompted "Press Confirm to pet" beside a talk candidate,
//   but the press routed to talk first (talk branches precede pets).
// - Pet prompt never stated the +5 HP heal the press grants, and a
//   flat claim would lie at full HP: state the actual gain.
// - Night petting line ignored recognition, rain, Shell Shock, and
//   the settled city: every era read the same generic wake-up.
// - Dog follow window froze overnight and during the petting
//   animation, so a dog petted at dusk followed a stale player at
//   dawn. The window is sim ticks and now always elapses.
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
      // Night lines know the era, the weather, and the player.
      {
        StreetPets pets;
        pets.rebuildForArea(area);
        const std::string first = pets.pet(i, 0, false, true, 23, false);
        require(has(first, "chicken"), "night Shell Shock line checks the sky");
        const std::string settled = pets.pet(i, 0, true, true, 23, true);
        require(has(settled, "recognizes") || has(settled, "remembers"),
                "night returning line keeps recognition");
        require(has(settled, "settled"), "night line notices the settled city");
        require(has(settled, "rain"), "night line names the rain");
        require(!has(settled, "chicken"), "no night sky-checking after completion");
      }
      // Follow window elapses through night rest and the animation.
      if (probe.pets[static_cast<std::size_t>(i)].kind == PetKind::Dog) {
        StreetPets pets;
        pets.rebuildForArea(area);
        pets.pet(i, 0, false, false, 21, false);
        float px[12]{}, pz[12]{};
        px[0] = pets.pets[static_cast<std::size_t>(i)].x + 3.f;
        pz[0] = pets.pets[static_cast<std::size_t>(i)].z;
        for (int t = 0; t < 90; ++t) pets.step(px, pz, 1u, 21, false);
        require(pets.pets[static_cast<std::size_t>(i)].followTicks == 150,
                "follow window elapses during petting animation");
        for (int t = 0; t < 600; ++t) pets.step(px, pz, 1u, 23, false);
        require(pets.pets[static_cast<std::size_t>(i)].followTicks == 0 &&
                pets.pets[static_cast<std::size_t>(i)].followPlayer == -1,
                "follow window expires overnight, no stale dawn follow");
      }
    }
  }
  require(total == 23, "23 street pets audited");

  // Guide prompt, press, and heal agree.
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
    // Beside Mara (0,-2) a talk candidate wins the press: no pet prompt.
    s.world.walkers[0] = {0.f, -2.f};
    require(!s.talkCandidates(0).empty(), "talk candidate beside Mara");
    placePet(0.5f, -2.f);
    std::string guide = s.explorationGuideText(1u);
    require(!has(guide, "Press Confirm to pet"),
            "no pet prompt while talk wins the press");
    s.streetPets.pets[0].petCooldown = 60;
    guide = s.explorationGuideText(1u);
    require(!has(guide, "some space"),
            "no cooldown prompt while talk wins the press");
    // Pet-only spot: prompt returns and states the actual heal.
    placePet(0.f, 5.f);
    s.world.walkers[0] = {0.5f, 5.f};
    require(s.talkCandidates(0).empty(), "no talk candidate at pet spot");
    s.arena.players[0].health = s.arena.build[0].maxHealth - 3;
    guide = s.explorationGuideText(1u);
    require(has(guide, "Press Confirm to pet"), "pet prompt at pet-only spot");
    require(has(guide, "(+3 HP)"), "prompt states actual heal before press");
    s.arena.players[0].health = s.arena.build[0].maxHealth;
    guide = s.explorationGuideText(1u);
    require(has(guide, "Press Confirm to pet"), "pet prompt at full HP");
    require(!has(guide, "(+5 HP)") && !has(guide, "(+3 HP)"),
            "no heal claim at full HP");
  }

  std::printf("cats_depth4_tests: %ld checks passed\n", checks);
  return 0;
}

#include "gameplay/session.h"
#include "gameplay/camera.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
  ++gChecks;
  if (!ok) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    std::exit(1);
  }
}

static void exploreIn(Session& s, AreaId area, unsigned presence = 1u) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena = makeOpeningFight();
  s.applyBuilds();
  s.arena.setPresence(presence);
  s.meal.beginFight();
  s.progress.result = RunResult::Victory;
  s.progress.openingVictory = true;
  s.world.enter(presence);
  s.world.area = area;
  s.world.gateCooldown = 0;
  s.world.confirmHeld.fill(false);
}

int main() {
  // 1. Openness & traversal tuning
  require(std::abs(kWalkSpeedPerTick - 0.06f) < 1e-6f, "walk speed upgraded to 0.06/tick (3.6 u/s)");
  require(std::abs(kScooterSpeedPerTick - 0.12f) < 1e-6f, "scooter speed upgraded to 0.12/tick (7.2 u/s)");
  require(std::abs(kScooterSpeedPerTick / kWalkSpeedPerTick - 2.0f) < 1e-6f, "scooter remains exact 2x walking speed");
  require(std::abs(kPlayerTetherRadius - 8.0f) < 1e-6f, "co-op tether widened to 8.0 units");
  require(std::abs(kTownZoom - 1.18f) < 1e-6f, "town camera zoomed out to 1.18f");
  require(std::abs(kGateTriggerRadius - 1.45f) < 1e-6f, "gate trigger radius widened to 1.45 units");
  require(validWorldDefinitions(), "world definitions remain valid and bidirectional");

  // 2. New open cross-street links eliminate dead ends
  {
    const auto& market = kAreas[static_cast<std::size_t>(AreaId::Market)];
    const auto& lake = kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)];
    const auto& canal = kAreas[static_cast<std::size_t>(AreaId::Canal)];
    const auto& norwich = kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)];
    require(market.south == AreaId::QuinsigamondLake && lake.north == AreaId::Market, "Shrewsbury Street links Market <-> Quinsigamond Lake");
    require(canal.south == AreaId::NorwichStreet && norwich.north == AreaId::Canal, "Foster Street links Canal <-> Norwich Street");
    const auto routeToLake = mapRoute(AreaId::Market, AreaId::QuinsigamondLake);
    require(routeToLake.path.size() == 2, "Market -> Quinsigamond Lake is now a direct 1-hop open link");
    require(std::abs(routeToLake.walkSeconds - 13.f / 3.6f) < 1e-3f, "mapRoute walkSeconds uses updated 3.6 u/s speed");
    require(std::abs(routeToLake.scooterSeconds - 13.f / 7.2f) < 1e-3f, "mapRoute scooterSeconds uses updated 7.2 u/s speed");
  }

  // 3. Widened gate trigger catches off-center players while keeping arrivalFormation clear
  {
    DistrictWorld w;
    w.enter(1u);
    w.walkers[0] = {6.0f, 1.3f}; // 1.3 units off-center from east gate (6,0)
    require(w.gateSide(0) == 1, "widened gate trigger catches walker 1.3 units off-center");
    const auto arrived = DistrictWorld::arrivalFormation(1, kAreas[static_cast<std::size_t>(AreaId::Canal)]);
    w.area = AreaId::Canal;
    w.walkers = arrived;
    require(w.gateSide(0) == 0, "arrivalFormation stays strictly outside the widened gate trigger");
  }

  // 4. Interacting with a GUARDED gate directly launches the guarding boss fight
  {
    Session s;
    exploreIn(s, AreaId::Canal);
    s.world.walkers[0] = {6.0f, 0.0f}; // Canal east gate, guarded by KettleWarden
    s.refreshGateGuards();
    const auto prompt = s.world.gatePrompt(0);
    require(prompt.find("Press Confirm to challenge it.") != std::string::npos, "guarded gate prompt invites Confirm to challenge");
    std::array<Input, 12> in{};
    in[0].connected = true;
    in[0].interact = true;
    s.step(in, 1u);
    require(s.regional.has_value(), "pressing Confirm at guarded gate starts a boss fight");
    require(s.regional->id() == BossId::KettleWarden, "guarded Canal east gate launches Kettle Warden");
    require(s.ambientText.find("blocks the east gate") != std::string::npos, "guarded gate sets gate-block callout");
  }

  // 5. Interacting with OPEN gates normally travels, and sometimes triggers a Gate Ambush Boss Fight
  {
    Session s;
    exploreIn(s, AreaId::Market);

    // First crossing: Market -> Canal (east gate, open) must be peaceful travel
    s.world.walkers[0] = {6.0f, 0.0f};
    std::array<Input, 12> in{};
    in[0].connected = true;
    in[0].interact = true;
    s.step(in, 1u);
    require(!s.regional.has_value(), "first open gate crossing is peaceful");
    require(s.world.area == AreaId::Canal, "first open gate crossing arrives in Canal");

    // Continue crossing open gates until an ambush fires (must fire within a few crossings)
    bool ambushFired = false;
    for (int attempt = 0; attempt < 6 && !ambushFired; ++attempt) {
      s.world.gateCooldown = 0;
      s.world.confirmHeld.fill(false);
      if (s.world.area == AreaId::Canal) {
        s.world.walkers[0] = {0.0f, 8.78f}; // Canal south gate -> NorwichStreet (open)
      } else if (s.world.area == AreaId::NorwichStreet) {
        s.world.walkers[0] = {0.0f, -8.78f}; // Norwich north gate -> Canal (open)
      } else {
        s.world.walkers[0] = {0.0f, 8.78f};
      }
      s.step(in, 1u);
      if (s.regional.has_value()) {
        ambushFired = true;
        require(s.ambientText.find("Gate ambush!") != std::string::npos, "open-gate ambush sets Gate ambush callout");
      }
    }
    require(ambushFired, "interacting with open gates sometimes triggers a boss fight");
  }

  std::printf("open_world_gate_boss_tests: %d checks passed\n", gChecks);
  return 0;
}

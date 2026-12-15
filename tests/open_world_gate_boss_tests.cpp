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
    require(canal.south == AreaId::Count && norwich.north == AreaId::WorcesterCommon && kAreas[static_cast<std::size_t>(AreaId::WorcesterCommon)].south == AreaId::NorwichStreet, "RT-13 grid: Foster Street links the Common <-> Norwich Street; the Canal has no south gate");
    const auto routeToLake = mapRoute(AreaId::Market, AreaId::QuinsigamondLake);
    require(routeToLake.path.size() == 2, "Market -> Quinsigamond Lake is now a direct 1-hop open link");
    require(std::abs(routeToLake.walkSeconds - kMapEdgeNorthSouth / 3.6f) < 1e-3f, "mapRoute walkSeconds uses updated 3.6 u/s speed over the north/south length");
    require(std::abs(routeToLake.scooterSeconds - kMapEdgeNorthSouth / 7.2f) < 1e-3f, "mapRoute scooterSeconds uses updated 7.2 u/s speed");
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

  // 3b. The arch frame at the walk edge is inside the trigger. A straight
  // push into the side of the arch used to stop on NEAR STREET: the disc at
  // an east gate only reaches |z|<=1.05 at x=7, and the lintel runs to 1.5.
  {
    DistrictWorld w;
    w.enter(1u);
    w.area = AreaId::ElmPark;
    w.gateCooldown = 0;
    w.walkers[0] = {kWalkBoundX, 1.5f};
    require(w.gateSide(0) == 1, "Elm east: the walk edge at the arch frame is the east gate");
    require(std::hypot(kWalkBoundX - 6.f, 1.5f) > kGateTriggerRadius, "the east frame point is outside the disc");
    require(w.travel(0, 1u), "Confirm from the east frame crosses");
    require(w.area == AreaId::NorwichStreet, "Elm east frame opens onto Norwich Street");

    w.enter(1u);
    w.area = AreaId::KelleySquare; // RT-13 grid: Elm Park has no south gate; Kelley Square's south frame stands in
    w.gateCooldown = 0;
    w.walkers[0] = {1.5f, kWalkBoundZ};
    require(w.gateSide(0) == -2, "Kelley south: the walk edge at the frame is the south gate");
    require(std::hypot(1.5f, kWalkBoundZ - 8.78f) > kGateTriggerRadius, "the south frame point is outside the disc");
    require(w.travel(0, 1u), "Confirm from the south frame crosses");
    require(w.area == AreaId::ShrewsburyStreet, "Kelley south frame opens onto Shrewsbury Street");

    w.enter(1u);
    w.area = AreaId::ElmPark;
    w.gateCooldown = 0;
    w.walkers[0] = {5.f, 1.5f};
    require(w.gateSide(0) == 0, "starting beside the arch is not yet in the trigger");
    std::array<Input, 12> in{};
    in[0].connected = true;
    in[0].x = 1.f;
    bool reached = false;
    for (int t = 0; t < 80 && !reached; ++t) {
      w.step(in, 1u);
      reached = w.gateSide(0) == 1;
    }
    require(reached, "a straight east push from the side of the arch enters the east gate");
    require(w.area == AreaId::ElmPark, "walking into the trigger does not cross by itself");
    w.walkers[0] = {kWalkBoundX, 2.2f};
    require(w.gateSide(0) == 0, "the walk edge outside the arch is not a gate");

    w.area = AreaId::Market;
    w.walkers[0] = {-kWalkBoundX, 1.5f};
    require(w.gateSide(0) == -1, "west frame at the walk edge is the west gate");
    w.area = AreaId::NorwichStreet; // RT-13 grid: the Common has no north gate
    w.walkers[0] = {1.5f, -kWalkBoundZ};
    require(w.gateSide(0) == 2, "north frame at the walk edge is the north gate");

    w.area = AreaId::PortlandStreet;
    w.walkers[0] = {kRailPlatformX, kRailPlatformZ};
    require(w.gateSide(0) == 0, "the rail platform spot is not the east gate");

    const auto arrived = DistrictWorld::arrivalFormation(1, kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)]);
    w.area = AreaId::NorwichStreet;
    w.walkers = arrived;
    require(w.gateSide(0) == 0, "arrival inside Norwich stays outside the return gate");
  }

  // 4. Interacting with a GUARDED gate challenges the guarding boss
  //    through the same two-press deliberate challenge as a boss
  //    trigger (Boss playtest 2026-12-08 18:32: a gate fight started
  //    with no transition; the gate path bypassed the arm).
  {
    Session s;
    exploreIn(s, AreaId::Canal);
    s.world.walkers[0] = {6.0f, 0.0f}; // Canal east gate, guarded by KettleWarden
    s.refreshGateGuards();
    const auto prompt = s.world.gatePrompt(0);
    require(prompt.find("Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.") != std::string::npos, "guarded gate prompt invites Confirm to challenge");
    std::array<Input, 12> in{};
    in[0].connected = true;
    in[0].interact = true;
    s.step(in, 1u);
    require(!s.regional.has_value() && s.shopVisit.active, "first Confirm at guarded gate steps inside, never starts");
    require(s.ambientText.find("counter") != std::string::npos, "guarded gate entry lands inside the shop");
    for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++) {
      std::array<Input, 12> walk{}; walk[0].connected=true; walk[0].z=-1.f;
      walk[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f); s.step(walk, 1u);
    }
    std::array<Input, 12> rel{};
    rel[0].connected = true;
    s.step(rel, 1u); s.step(in, 1u); s.step(rel, 1u); s.step(in, 1u);
    require(s.regional.has_value(), "ordering at the counter starts the guard boss fight");
    require(s.regional->id() == BossId::KettleWarden, "guarded Canal east gate launches Kettle Warden");
    require(s.ambientText.find("blocks the east gate") != std::string::npos, "guarded gate sets gate-block callout");
  }

  // 5. D-4 (PLAY-SOLO-1): Solo players get NO open-gate ambushes before Seal 3;
  //    once 3+ seals are earned, open-gate ambushes offer a Confirm-to-fight / Dodge-to-decline prompt.
  {
    Session s;
    exploreIn(s, AreaId::Market);
    s.progress.openingVictory = true;

    // Early solo (0 seals): 6 open-gate crossings stay completely ambush-free!
    std::array<Input, 12> in{};
    in[0].connected = true;
    in[0].interact = true;
    for (int attempt = 0; attempt < 6; ++attempt) {
      s.world.gateCooldown = 0;
      s.world.confirmHeld.fill(false);
      if (s.world.area == AreaId::Market) s.world.walkers[0] = {6.0f, 0.0f};
      else if (s.world.area == AreaId::Canal) s.world.walkers[0] = {0.0f, 8.78f};
      else if (s.world.area == AreaId::NorwichStreet) s.world.walkers[0] = {0.0f, -8.78f};
      else s.world.walkers[0] = {6.0f, 0.0f};
      s.step(in, 1u);
      require(!s.regional.has_value() && !s.pendingGateAmbush.has_value(), "solo before Seal 3 gets no open-gate ambush");
    }

    // After Seal 3 (3 seals earned): open-gate ambush offers prompt -> Dodge declines, Confirm accepts.
    s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
    s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated = true;
    s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].defeated = true;
    s.gateInteractions = 2;
    s.lastGateAmbushAt = 0;
    // RT-13 grid: the Canal has no south gate any more, so the open
    // north/south crossing is the Market-Lake street (Shrewsbury Street).
    s.world.area = AreaId::Market;
    bool ambushOffered = false;
    for (int attempt = 0; attempt < 6 && !ambushOffered; ++attempt) {
      s.world.gateCooldown = 0;
      s.world.confirmHeld.fill(false);
      if (s.world.area == AreaId::QuinsigamondLake) s.world.walkers[0] = {0.0f, -8.78f};
      else s.world.walkers[0] = {0.0f, 8.78f};
      s.step(in, 1u);
      if (s.pendingGateAmbush.has_value()) {
        ambushOffered = true;
        require(s.ambientText.find("Gate ambush!") != std::string::npos, "open-gate ambush offer sets Gate ambush callout");
        require(s.ambientText.find("Dodge") != std::string::npos, "open-gate ambush offer names Dodge decline");
        // Decline with Dodge -> crosses peacefully without starting a fight!
        const AreaId fromArea = s.world.area;
        std::array<Input, 12> dec{}; dec[0].connected = true; dec[0].dodge = true;
        s.step(dec, 1u);
        require(!s.regional.has_value() && !s.pendingGateAmbush.has_value(), "Dodge declines open-gate ambush cleanly");
        require(s.world.area != fromArea, "declining ambush still crosses the open gate");
      }
    }
    require(ambushOffered, "open-gate ambush offer fires after Seal 3");

    // Verify Confirm on a pending ambush offer starts the fight!
    s.lastGateAmbushAt = 0;
    s.gateInteractions = 6;
    s.world.area = AreaId::Market;
    s.world.gateCooldown = 0;
    s.world.confirmHeld.fill(false);
    s.world.walkers[0] = {0.0f, 8.78f};
    s.step(in, 1u);
    require(s.pendingGateAmbush.has_value(), "second ambush arms offer");
    s.world.confirmHeld.fill(false);
    s.step(in, 1u);
    require(s.shopVisit.active && !s.regional.has_value() && s.ambientText.find("Gate ambush!") != std::string::npos, "Confirm on pending ambush steps inside the shop");
    for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){
      std::array<Input,12> walk{}; walk[0].connected=true; walk[0].z=-1.f;
      walk[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f); s.step(walk,1u);
    }
    std::array<Input,12> rel{}; rel[0].connected=true;
    s.step(rel,1u); s.step(in,1u); s.step(rel,1u); s.step(in,1u);
    require(s.regional.has_value() && s.ambientText.find("Gate ambush!") != std::string::npos, "ordering at the counter starts the ambush fight");
  }

  std::printf("open_world_gate_boss_tests: %d checks passed\n", gChecks);
  return 0;
}

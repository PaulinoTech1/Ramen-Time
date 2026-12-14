// Gate mouth traversal audit (2026-12-09): every directed street
// gate must be reachable by a straight push at the arch frame, on
// foot and on a scooter, and by a diagonal heading aimed at the
// gate centre. The arch posts are colliders (disc radius 0.08 +
// player radius 0.32 at lateral +/-1.35), so a straight push into
// a post slides around it and ends at lateral 1.75 at the walk
// bound. The mouth cap (kGateMouthHalf) must cover that resting
// place or the push stalls outside the trigger with Confirm doing
// nothing (Elm Park east, open_world_gate_boss). Headings steered
// away from the mouth are the player's choice and are not audited.
#include "gameplay/world.h"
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

struct Gate { int side; float gx, gz, ox, oz; };

static bool reachesGate(AreaId area, const Gate& g, float off, float aimLat, bool scooter) {
  DistrictWorld w;
  w.enter(1u);
  w.area = area;
  w.gateCooldown = 0;
  const float lx = -g.oz, lz = g.ox; // lateral unit
  w.walkers[0] = {g.gx - g.ox * 2.2f + lx * off, g.gz - g.oz * 2.2f + lz * off};
  // Heading: straight outward, or aimed at the gate centre line
  // (aimLat is the lateral point on the gate axis being aimed at).
  float dx = g.ox, dz = g.oz;
  if (aimLat != off) {
    dx = g.ox * 2.2f + lx * (aimLat - off);
    dz = g.oz * 2.2f + lz * (aimLat - off);
    const float len = std::sqrt(dx * dx + dz * dz);
    dx /= len; dz /= len;
  }
  if (scooter) {
    w.scooters[0].riding = true;
    w.scooters[0].vx = dx * kScooterSpeedPerTick;
    w.scooters[0].vz = dz * kScooterSpeedPerTick;
  }
  std::array<Input, 12> in{};
  in[0].connected = true;
  in[0].x = dx;
  in[0].z = dz;
  for (int t = 0; t < 300; ++t) {
    w.step(in, 1u);
    if (w.gateSide(0) == g.side) return true;
  }
  return false;
}

int main() {
  int directed = 0;
  const float straightOffs[] = {-1.6f, -1.5f, -1.35f, -1.2f, -1.0f, -0.5f, 0.f,
                                0.5f, 1.0f, 1.2f, 1.35f, 1.5f, 1.6f};
  const float diagonalOffs[] = {-1.5f, -1.0f, 1.0f, 1.5f};
  for (int ai = 0; ai < kWorldAreas; ++ai) {
    const auto& def = kAreas[static_cast<std::size_t>(ai)];
    Gate gates[4];
    int ng = 0;
    if (def.west != AreaId::Count) gates[ng++] = {-1, def.westGateX, 0.f, -1.f, 0.f};
    if (def.east != AreaId::Count) gates[ng++] = {1, def.eastGateX, 0.f, 1.f, 0.f};
    if (def.south != AreaId::Count) gates[ng++] = {-2, 0.f, def.southGateZ, 0.f, 1.f};
    if (def.north != AreaId::Count) gates[ng++] = {2, 0.f, def.northGateZ, 0.f, -1.f};
    for (int gi = 0; gi < ng; ++gi) {
      ++directed;
      for (int mode = 0; mode < 2; ++mode) {
        const bool scooter = mode == 1;
        for (float off : straightOffs)
          require(reachesGate(def.id, gates[gi], off, off, scooter),
                  "straight push at the arch frame reaches the gate trigger");
        for (float off : diagonalOffs)
          require(reachesGate(def.id, gates[gi], off, 0.f, scooter),
                  "diagonal heading at the gate centre reaches the gate trigger");
      }
    }
  }
  require(directed == 24, "24 directed street-gate crossings audited (RT-13 grid)");

  // Mouth boundary pins: the post-slide resting place (lateral
  // 1.75) at the walk bound is the gate; well outside the frame is
  // not, and the rail platform spot inside the east gate stays out.
  {
    DistrictWorld w;
    w.enter(1u);
    w.area = AreaId::ElmPark;
    w.walkers[0] = {kWalkBoundX, 1.75f};
    require(w.gateSide(0) == 1, "Elm east bound at post-slide lateral is the east gate");
    w.walkers[0] = {kWalkBoundX, -1.75f};
    require(w.gateSide(0) == 1, "Elm east bound at negative post-slide lateral is the east gate");
    w.walkers[0] = {kWalkBoundX, 2.2f};
    require(w.gateSide(0) == 0, "Elm east bound outside the frame is not a gate");
    w.area = AreaId::PortlandStreet;
    w.walkers[0] = {kRailPlatformX, kRailPlatformZ};
    require(w.gateSide(0) == 0, "rail platform spot is not the east gate");
  }

  std::printf("gate_mouth_traversal_tests: %d checks passed\n", gChecks);
  return 0;
}

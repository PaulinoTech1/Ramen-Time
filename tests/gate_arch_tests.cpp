// Gate arch material (Boss photo evidence 2026-12-10): the street
// gates rendered as big flat cyan blocks (east/west) and amber blocks
// (north/south), and a tour-locked gate read as an open passage
// although crossing did nothing. The arch is warm stone now; the
// passage reads by shape (posts + lintel + pale threshold +
// chevrons), never by colour alone. A shut gate (living guard or the
// Miss Ramen tour stay) draws the dark barrier bars.
#include "gameplay/gate_arch.h"
#include <cstdio>
#include <cstdlib>

using namespace ramen;
static long checks = 0;
static void require(bool ok, const char* msg) {
  ++checks;
  if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
}
// Saturated cyan (0.45,1,1) and saturated amber (1,0.85,0.45) are the
// placeholder block colours. No arch colour may be either.
static bool isBlockColour(float r, float g, float b) {
  const bool cyan = r < 0.6f && g > 0.95f && b > 0.95f;
  const bool amber = r > 0.95f && g > 0.8f && b < 0.5f;
  return cyan || amber;
}
static void requireNoBlockColour(const GateArchDraw& d, const char* msg) {
  require(!isBlockColour(d.plateR, d.plateG, d.plateB), msg);
  require(!isBlockColour(d.postR, d.postG, d.postB), msg);
}

int main() {
  // Stone, not blocks, in every state.
  for (int live = 0; live < 2; ++live) {
    const GateArchDraw d = gateArchDraw(live != 0, false, false);
    requireNoBlockColour(d, "arch colours are stone, never cyan/amber blocks");
    // Pale stone threshold, same family as the path beyond the gate.
    require(d.plateR > 0.6f && d.plateG > 0.6f && d.plateB > 0.5f,
            "threshold slab is pale stone");
    require(!d.barrier, "an open gate draws no barrier");
  }
  // Live reads lighter than idle, so a gate the player stands in
  // still reads as the live one, by brightness, not hue.
  const GateArchDraw liveD = gateArchDraw(true, false, false);
  const GateArchDraw idleD = gateArchDraw(false, false, false);
  require(liveD.postR > idleD.postR && liveD.postG > idleD.postG && liveD.postB > idleD.postB,
          "live arch is lighter stone than idle arch");
  require(liveD.plateR == idleD.plateR && liveD.plateG == idleD.plateG && liveD.plateB == idleD.plateB,
          "threshold slab is the same pale stone live or idle");
  // A shut gate draws the dark barrier bars: living guard, tour stay,
  // or both. The tour stay is the Photo 2 trap: the gate looked open
  // while stayInAreaReason blocked the crossing.
  require(gateArchDraw(true, true, false).barrier, "guarded gate draws the barrier");
  require(gateArchDraw(true, false, true).barrier, "tour-locked gate draws the barrier");
  require(gateArchDraw(false, true, true).barrier, "guarded and tour-locked gate draws the barrier");
  require(!gateArchDraw(false, false, false).barrier, "open idle gate draws no barrier");
  std::printf("gate_arch %ld checks pass\n", checks);
  return 0;
}

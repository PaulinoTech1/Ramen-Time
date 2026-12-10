// GATE ARCH MATERIAL (Boss photo evidence 2026-12-10, Pixel shots):
// the street gates rendered as big flat cyan blocks (east/west gates,
// 0.45,1,1 live) and amber blocks (north/south, 1,0.85,0.45 live),
// and a tour-locked gate read as an open passage although crossing
// did nothing (Photo 2, Southbridge: both gates cyan-blocked, "Do not
// leave Southbridge Street until the tour is done", the only exit
// Collect, which restarts the tour count).
// The arch is warm stone now. The passage reads by shape (posts +
// lintel + pale threshold slab + chevrons), never by colour alone:
// a live gate is lighter stone, an idle gate dimmer stone. A shut
// gate (living guard or the Miss Ramen tour stay) draws the dark
// barrier bars, so a gate that will not open reads as shut.
#pragma once
namespace ramen {
struct GateArchDraw {
  float plateR, plateG, plateB;  // threshold slab
  float postR, postG, postB;     // posts + lintel
  bool barrier;                  // dark bars across the mouth
};
inline GateArchDraw gateArchDraw(bool live, bool guarded, bool stayLocked) {
  GateArchDraw d{};
  // Pale stone threshold slab, the same family as the path beyond
  // the gate; the old cyan/amber floor plate is gone.
  d.plateR = 0.78f;
  d.plateG = 0.74f;
  d.plateB = 0.66f;
  // Warm stone posts + lintel: lighter when a present player stands
  // in the disc (live), dimmer otherwise. No saturated cyan/amber.
  if (live) {
    d.postR = 0.62f;
    d.postG = 0.57f;
    d.postB = 0.50f;
  } else {
    d.postR = 0.38f;
    d.postG = 0.35f;
    d.postB = 0.31f;
  }
  d.barrier = guarded || stayLocked;
  return d;
}
}  // namespace ramen

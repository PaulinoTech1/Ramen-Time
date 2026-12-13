// Hunger indicator (2026-12-12): a red "H" on a dark plate above a Starving
// diner's head (world) or counter seat. Built from the player-number
// 7-segment tables (mask 0x76 = UR, LR, LL, UL, M), so it reads as a glyph in
// the same x-y plane. It sits above the number plate (which tops out at 2.00).
#pragma once
#include "mesh.h"
#include "player_number.h"
namespace ramen {
inline constexpr int kHungerMarkSegments=0x76;
inline constexpr float kHungerMarkY=2.20f;
inline int hungerMarkPartCount() { return 6; } // plate + UR, LR, LL, UL, M
inline void appendHungerMark(Model& m,float x,float y,float z) {
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.13f,kPlayerNumberPlateHY,kPlayerNumberPlateHZ),x,y,z,0),.12f,.12f,.12f});
 for(int s=0;s<7;s++) {
  if(!((kHungerMarkSegments>>s)&1)) continue;
  m.parts.push_back(ModelPart{transformMesh(boxMesh(kPlayerNumberSegHX[s],kPlayerNumberSegHY[s],kPlayerNumberDigitHZ),x+kPlayerNumberSegX[s],y+kPlayerNumberSegY[s],z+.01f,0),.90f,.25f,.20f});
 }
}
inline Model buildHungerMark(float x,float z) { Model m; appendHungerMark(m,x,kHungerMarkY,z); return m; }
} // namespace ramen

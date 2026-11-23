// Player-number glyph (dots-to-numbers fix, Boss 2026-11-23): the overhead
// markers and counter-diner markers used to be slot+1 white dots (P12 had
// 12 dots), which read at 4 players and turned to clutter at 12. Every
// dot site now draws the player's NUMBER instead, as a 7-segment glyph of
// thin boxes in the slot colour on a dark plate. The digit SHAPE carries
// the identity, so the number reads with colour vision or without it;
// colour is secondary, never the only channel (no-color-only rule).
// One shared helper for all three call sites (both player-model builders
// in models.h and the counter in environment.h), so the glyph cannot drift
// between the world, the boss fight, and the counter.
// Geometry: the glyph sits in the x-y plane at the player's z, the same
// plane as the health bar and the old markers, so the fixed oblique camera
// reads it as a digit. Segment thickness 0.04 (the old dot width); a digit
// cell is 0.16 wide x 0.20 tall centre-to-centre (0.20 x 0.24 incl. the
// thickness); two-digit numbers pitch 0.22. The plate is 0.30 tall and
// 0.26 wide (one digit) or 0.48 wide (two digits), dark .12 like the health
// backdrop, at z; the digits sit at z+0.01, mirroring the health fill vs
// backdrop. Centre y is the caller's (1.85, the authored marker height)
// for every slot and silhouette variant. The glyph is NOT dimmed when a
// player disconnects, exactly like the old markers (bright white while the
// body dimmed); disconnect signaling is the HUD's job, not the glyph's.
#pragma once
#include <algorithm>
#include "mesh.h"
namespace ramen {
// 7-segment masks, one bit per segment: T, UR, LR, B, LL, UL, M.
inline constexpr int kPlayerNumberSegments[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
// Segment offsets (x, y) from the digit centre and half-sizes, in world units.
inline constexpr float kPlayerNumberSegX[7]={0.f,.08f,.08f,0.f,-.08f,-.08f,0.f};
inline constexpr float kPlayerNumberSegY[7]={.10f,.05f,-.05f,-.10f,-.05f,.05f,0.f};
inline constexpr float kPlayerNumberSegHX[7]={.08f,.02f,.02f,.08f,.02f,.02f,.08f};
inline constexpr float kPlayerNumberSegHY[7]={.02f,.05f,.05f,.02f,.05f,.05f,.02f};
// Plate half-sizes: 0.30 tall; 0.26 wide for one digit, 0.48 for two.
inline constexpr float kPlayerNumberPlateHY=.15f;
inline constexpr float kPlayerNumberPlateHZ=.015f;
inline constexpr float kPlayerNumberDigitHZ=.0225f; // 0.045 deep, the old marker depth
inline constexpr float kPlayerNumberPitch=.22f;
inline int playerNumberClamped(int number) { return std::clamp(number,1,12); }
// Part count of one glyph: 1 plate + the digit segments (2 for "1" up to
// 9 for "10"). Tests pin exact model part counts against this.
inline int playerNumberPartCount(int number) {
 int n=playerNumberClamped(number), parts=1;
 for(int d=n; d>0; d/=10) {
  int mask=kPlayerNumberSegments[d%10];
  for(int s=0;s<7;s++) if((mask>>s)&1) ++parts;
 }
 return parts;
}
// Append the glyph for player number (1-12) centred at (x, y, z), the digits
// in the slot colour (r, g, b) on the dark plate. Appended after the health
// bar and before the status parts, in the old markers' slot in the part order.
inline void appendPlayerNumber(Model& m,float x,float y,float z,int number,float r,float g,float b) {
 const int n=playerNumberClamped(number);
 const bool two=n>=10;
 const float plateHX=two?.24f:.13f;
 m.parts.push_back(ModelPart{transformMesh(boxMesh(plateHX,kPlayerNumberPlateHY,kPlayerNumberPlateHZ),x,y,z,0),.12f,.12f,.12f});
 const int digits[2]={two?n/10:-1,n%10};
 for(int k=0;k<2;k++) {
  if(digits[k]<0) continue;
  const float cx=two?x+(k==0?-kPlayerNumberPitch/2:kPlayerNumberPitch/2):x;
  const int mask=kPlayerNumberSegments[digits[k]];
  for(int s=0;s<7;s++) {
   if(!((mask>>s)&1)) continue;
   m.parts.push_back(ModelPart{transformMesh(boxMesh(kPlayerNumberSegHX[s],kPlayerNumberSegHY[s],kPlayerNumberDigitHZ),cx+kPlayerNumberSegX[s],y+kPlayerNumberSegY[s],z+.01f,0),r,g,b});
  }
 }
}
} // namespace ramen

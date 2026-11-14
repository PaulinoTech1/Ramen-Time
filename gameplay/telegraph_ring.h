#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace ramen {
struct RingVertex { float x,y,z; };
// One flat annulus, no allocation: 32 quads instead of 32 separate boxes.
inline constexpr int kRingSegments=32;
using RingVertices=std::array<RingVertex,kRingSegments*6>;
inline RingVertices telegraphRing(float x,float z,float radius) {
 RingVertices out{};
 const float inner=std::max(0.f,radius-.075f),outer=radius+.075f;
 for(int i=0;i<kRingSegments;i++) {
  const float a=float(i)*6.2831853f/float(kRingSegments),b=float(i+1)*6.2831853f/float(kRingSegments);
  const RingVertex v[4]={{x+std::cos(a)*inner,.12f,z+std::sin(a)*inner},
   {x+std::cos(a)*outer,.12f,z+std::sin(a)*outer},
   {x+std::cos(b)*outer,.12f,z+std::sin(b)*outer},
   {x+std::cos(b)*inner,.12f,z+std::sin(b)*inner}};
  constexpr int indices[]={0,1,2,0,2,3};
  for(int j=0;j<6;j++) out[static_cast<std::size_t>(i*6+j)]=v[indices[j]];
 }
 return out;
}
// Feel Alive A21: the regional telegraph/execute ring must differ by
// shape, never hue alone. Telegraphing draws one ring at the
// established radius; executing draws a second, inner ring. The
// difference is static (no pulsing: reduced motion / photosensitivity).
// Executing wins when both flags are set; the caller passes one boss
// state, so both set cannot happen in play.
struct StateRings { int count{}; std::array<float,2> radii{}; };
inline StateRings stateRings(bool tele,bool exec) {
 if(exec) return {2,{1.5f,1.0f}};
 if(tele) return {1,{1.5f,0.f}};
 return {0,{0.f,0.f}};
}
}

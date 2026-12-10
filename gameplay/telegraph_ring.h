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
 // Fight readability depth 4: a corrupt NaN centre or radius drew
 // NaN vertices and a negative radius inverted the annulus. The
 // ring fails closed to a degenerate ring at the origin; valid
 // inputs are byte-identical.
 if(!std::isfinite(x)) x=0.f;
 if(!std::isfinite(z)) z=0.f;
 radius=std::isfinite(radius)?std::max(0.f,radius):0.f;
 struct RingLut {
  std::array<float,static_cast<std::size_t>(kRingSegments+1)> c{}, s{};
 };
 static const RingLut lut = [] {
  RingLut t;
  for(int i=0;i<=kRingSegments;i++) {
   const float a=float(i)*6.2831853f/float(kRingSegments);
   t.c[static_cast<std::size_t>(i)]=std::cos(a);
   t.s[static_cast<std::size_t>(i)]=std::sin(a);
  }
  return t;
 }();
 RingVertices out{};
 const float inner=std::max(0.f,radius-.075f),outer=radius+.075f;
 for(int i=0;i<kRingSegments;i++) {
  const std::size_t idx=static_cast<std::size_t>(i);
  const float ca=lut.c[idx], sa=lut.s[idx];
  const float cb=lut.c[idx+1], sb=lut.s[idx+1];
  const RingVertex v0{x+ca*inner,.12f,z+sa*inner};
  const RingVertex v1{x+ca*outer,.12f,z+sa*outer};
  const RingVertex v2{x+cb*outer,.12f,z+sb*outer};
  const RingVertex v3{x+cb*inner,.12f,z+sb*inner};
  const std::size_t base=idx*6;
  out[base]=v0; out[base+1]=v1; out[base+2]=v2;
  out[base+3]=v0; out[base+4]=v2; out[base+5]=v3;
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

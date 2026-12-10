#pragma once
#include <algorithm>
#include <cmath>
namespace ramen {
struct Vec3 { float x{},y{},z{}; };
// Continuous AABB sweep via Minkowski expansion. Includes height and projectile
// half-extents; tests the whole fixed tick rather than only the endpoint.
inline bool sweptBox3D(Vec3 from,Vec3 to,Vec3 half,Vec3 low,Vec3 high) {
 const float start[3]={from.x,from.y,from.z},end[3]={to.x,to.y,to.z};
 const float radius[3]={half.x,half.y,half.z},minimum[3]={low.x,low.y,low.z},maximum[3]={high.x,high.y,high.z};
 float enter=0,exit=1;
 for(int axis=0;axis<3;axis++) {
  if(!std::isfinite(start[axis]) || !std::isfinite(end[axis]) || !std::isfinite(radius[axis]) || !std::isfinite(minimum[axis]) || !std::isfinite(maximum[axis]) || radius[axis]<0 || minimum[axis]>maximum[axis]) return false;
  const float lo=minimum[axis]-radius[axis],hi=maximum[axis]+radius[axis],delta=end[axis]-start[axis];
  if(std::abs(delta)<.000001f) { if(start[axis]<lo || start[axis]>hi) return false; continue; }
  float first=(lo-start[axis])/delta,last=(hi-start[axis])/delta;
  if(first>last) std::swap(first,last);
  enter=std::max(enter,first); exit=std::min(exit,last);
  if(enter>exit) return false;
 }
 return true;
}
inline bool hitsChicken3D(Vec3 from,Vec3 to,float x,float z,float height) {
 constexpr Vec3 eggHalf{.11f,.15f,.11f};
 // Body and head match rendered boxes; wings/beak are cosmetic, not hurt volumes.
 return sweptBox3D(from,to,eggHalf,{x-.72f,height+.2f,z-.65f},{x+.72f,height+1.8f,z+.65f}) ||
        sweptBox3D(from,to,eggHalf,{x-.37f,height+1.55f,z-.17f},{x+.37f,height+2.45f,z+.57f});
}
// Bounded XZ collision for the prototype: players radius .32, grounded boss .8.
// Arena depth 5: std::clamp passes NaN through, and separation then
// spread one corrupt position to every healthy player it touched
// (d2 NaN fails the >= early-out, push goes NaN). Non-finite
// coordinates land at arena center; finite behavior is unchanged.
inline void clampPlayer(float& x,float& z,float halfWidth=7.f) { if(!std::isfinite(halfWidth)||halfWidth<0) halfWidth=7.f; x=std::isfinite(x)?std::clamp(x,-halfWidth,halfWidth):0.f; z=std::isfinite(z)?std::clamp(z,-4.5f,5.f):0.f; }
inline void separatePlayers(float& ax,float& az,float& bx,float& bz,float halfWidth=7.f) {
 clampPlayer(ax,az,halfWidth); clampPlayer(bx,bz,halfWidth);
 float dx=bx-ax,dz=bz-az,d2=dx*dx+dz*dz;
 if(d2>=.4096f) return;
 float distance=std::sqrt(d2);
 if(distance<.00001f) { dx=1; dz=0; distance=0; } else { dx/=distance; dz/=distance; }
 float push=(.64f-distance)*.5f;
 ax-=dx*push; az-=dz*push; bx+=dx*push; bz+=dz*push;
 clampPlayer(ax,az,halfWidth); clampPlayer(bx,bz,halfWidth);
}
inline void separateBoss(float& x,float& z,float bossX,float bossZ,float halfWidth=7.f) {
 constexpr float radius=1.12f;
 clampPlayer(x,z,halfWidth); if(!std::isfinite(bossX)||!std::isfinite(bossZ)) return; // corrupt boss body never poisons the player
 float dx=x-bossX,dz=z-bossZ,d2=dx*dx+dz*dz;
 if(d2>=radius*radius) return;
 const float oldX=x,oldZ=z;
 float d=std::sqrt(d2); if(d<.00001f) { dx=0; dz=1; } else { dx/=d; dz/=d; }
 x=bossX+dx*radius; z=bossZ+dz*radius; clampPlayer(x,z,halfWidth);
 dx=x-bossX; dz=z-bossZ;
 if(dx*dx+dz*dz>=radius*radius-.0001f) return;
 // A radial push can be blocked by an arena wall; choose the nearest valid lateral exit.
 float best=10000;
 const float choices[4][2]={{bossX+radius,oldZ},{bossX-radius,oldZ},{oldX,bossZ+radius},{oldX,bossZ-radius}};
 for(const auto& choice:choices) {
  float cx=choice[0],cz=choice[1]; clampPlayer(cx,cz,halfWidth);
  float ex=cx-bossX,ez=cz-bossZ,travel=(cx-oldX)*(cx-oldX)+(cz-oldZ)*(cz-oldZ);
  if(ex*ex+ez*ez>=radius*radius-.0001f && travel<best) { x=cx; z=cz; best=travel; }
 }
}
}

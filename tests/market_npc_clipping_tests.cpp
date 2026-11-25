// Market NPC clipping regression tests (2026-11-25, Boss screenshot
// artifact: "NPCs was clipped by an object").
//
// The screenshot (controllers 0.1.47, before the walking-space landing)
// showed the Kuru Kuru cook at (0,-3.3) with his torso cut away by the
// Market counter: head visible in the gap under the yellow valance, one
// leg visible below the counter top, torso missing. The pre-boost
// counter sat at z=-3.6 (DECISIONS.md walking-space entry), so its top
// slab footprint covered the cook's spot; under the fixed oblique
// projection (camera.h: screen y mixes wy*tiltY - wz*tiltZ, depth key
// wz*tiltY + wy*tiltZ, nearer is larger) the slab won the depth order
// over the torso while the head and leg stayed visible. The walking
// batch moved the counter north to z=-5.9, which cleared the cook by
// accident of layout; nothing pinned the clearance. These tests pin it:
// no Market figure may stand inside the counter body/top footprints,
// and no Market figure may lose the depth order to the counter body,
// counter top, or valance where their screen spans overlap. Intended
// occlusion stays: the counter still occludes a point behind it.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/camera.h"
#include "gameplay/market_space.h"
#include "gameplay/npc_separation.h"
#include "gameplay/pedestrians.h"
#include "gameplay/walkup_speakers.h"
#include "gameplay/worcester_npcs.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"market_npc_clipping assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
// A drawn figure is about 0.5 wide (npc_separation.h); 0.3 half-depth
// covers the model parts' z extent with margin.
constexpr float kFigureHalfDepth=0.3f;
// Leg, torso, and head sample heights on a standing figure.
constexpr float kSampleHeights[3]={0.35f,0.9f,1.45f};
float depthKey(float z,float y,const CameraFrame& cam) { return z*cam.tiltY+y*cam.tiltZ; }
float screenY(float z,float y,const CameraFrame& cam) { return y*cam.tiltY-z*cam.tiltZ; }
bool screenOverlaps(float x,float z,float y,const MarketCounterBox& b,const CameraFrame& cam) {
 if(std::fabs(x-b.x)>b.hx+kFigureHalfDepth) return false;
 const float s=screenY(z,y,cam);
 const float lo=screenY(b.z+b.hz,b.y-b.hy,cam),hi=screenY(b.z-b.hz,b.y+b.hy,cam);
 return s>=lo && s<=hi;
}
// The figure at (x,z) keeps the depth order against box b at every
// sample height whose screen span overlaps the box: the figure's back
// edge must still be nearer than the box's nearest (front-top) edge.
bool keepsDepthOrder(float x,float z,const MarketCounterBox& b,const CameraFrame& cam) {
 const float boxKey=depthKey(b.z+b.hz,b.y+b.hy,cam);
 for(float y:kSampleHeights) {
  if(!screenOverlaps(x,z,y,b,cam)) continue;
  if(!(depthKey(z-kFigureHalfDepth,y,cam)>boxKey)) return false;
 }
 return true;
}
bool footprintClear(float x,float z,const MarketCounterBox& b) {
 return !(std::fabs(x-b.x)<b.hx+kFigureHalfDepth && std::fabs(z-b.z)<b.hz+kFigureHalfDepth);
}
void requireFigureClear(float x,float z,const CameraFrame& cam,const char* who) {
 require(footprintClear(x,z,kMarketCounterBody),who);
 require(footprintClear(x,z,kMarketCounterTop),who);
 require(keepsDepthOrder(x,z,kMarketCounterBody,cam),who);
 require(keepsDepthOrder(x,z,kMarketCounterTop,cam),who);
 require(keepsDepthOrder(x,z,kMarketCounterValance,cam),who);
}
} // namespace
int main() {
 const CameraFrame cam=gameplayCameraFrame();
 // --- The counter boxes sit inside the collision AABB region ---
 // world.h blocks |x| < 2.95 at z < -5.2; the visual counter must not
 // poke south of that face or wider than it, or the picture and the
 // collision disagree about where the counter is.
 for(const auto& b:{kMarketCounterBody,kMarketCounterTop}) {
  require(b.z+b.hz<-8.38f,"counter box front stays north of the AABB face z -8.38");
  require(b.hx<=2.95f,"counter box stays inside the AABB half width 2.95");
 }
 // --- Every authored Market figure clears the counter ---
 for(const auto& def:kNpcDefs) {
  if(def.area!=AreaId::Market) continue;
  requireFigureClear(def.x,def.z,cam,"a Market roster NPC clears the counter");
 }
 for(const auto& spot:kWalkupSpots) {
  if(spot.area!=AreaId::Market) continue;
  requireFigureClear(spot.x,spot.z,cam,"a Market walk-up speaker clears the counter");
 }
 // The screenshot figure: the cook on the north walk line.
 requireFigureClear(kMarketCookX,kMarketCookZ,cam,"the cook clears the counter");
 requireFigureClear(kMarketRegularX,kMarketRegularZ,cam,"the Market regular clears the counter");
 requireFigureClear(kMarketCustomerX,kMarketCustomerZ,cam,"the Market customer clears the counter");
 // --- Pedestrians: the whole north band, worst separation offset ---
 // Pedestrians walk the north sidewalk band z [-2.8,-2.0]
 // (pedestrians.h) and draw with a separation offset of up to
 // kMaxSeparationOffset toward the counter. Every clear point in the
 // band, shifted by that worst offset, must keep the depth order.
 for(float x=-6.2f;x<=6.21f;x+=0.25f) {
  for(float z=-2.8f;z<=-1.99f;z+=0.1f) {
   if(!pedestrianClear(AreaId::Market,x,z)) continue;
   requireFigureClear(x,z-kMaxSeparationOffset,cam,"a north-band pedestrian clears the counter");
  }
 }
 // --- Intended occlusion is preserved ---
 // A point behind the counter (north of it, torso height) is still
 // occluded by the counter body: the fix clears figures on the walk
 // lines, it does not make the counter transparent.
 {
  const float x=0.f,z=-9.78f,y=0.8f;
  require(screenOverlaps(x,z,y,kMarketCounterBody,cam),"a point behind the counter overlaps it on screen");
  require(depthKey(kMarketCounterBody.z+kMarketCounterBody.hz,kMarketCounterBody.y+kMarketCounterBody.hy,cam)>depthKey(z+kFigureHalfDepth,y,cam),"the counter still occludes a point behind it");
 }
 std::cout<<"market_npc_clipping: "<<checks<<" checks passed\n";
 return 0;
}

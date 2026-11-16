#pragma once
// Cutaway (world navigation design 2026-11-16, section 1; Boss play-test:
// "things blocking the view" was the top navigation problem). Buildings
// and tall props between the fixed oblique camera and a player drop to a
// waist-high stub until no player has been behind them for
// kCutawayHoldFrames frames. Pure and host-tested; presentation only:
// it never touches collision, triggers, or simulation state.
//
// Projection (camera.h:88): screen y is proportional to
// wy*tiltY - wz*tiltZ and screen x to wx; pan and zoom shift both sides
// of every comparison equally, so the blocking test ignores them.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>
#include "camera.h"
#include "mesh.h"
namespace ramen {
inline constexpr float kCutawayStubY=0.6f;   // stub walls stop at waist height
inline constexpr float kCutawayTallY=1.2f;   // a part taller than this can hide a player
inline constexpr int kCutawayHoldFrames=20;  // clear frames before a stub restores (no flicker)
inline constexpr float kCutawayPlayerHeight=1.5f; // matches camera.h kHeadroom
// Tall parts join one group only when their footprints genuinely overlap
// by this much on both axes (stacked parts of one building). Neighbouring
// facades and lamps that merely touch stay separate, so standing behind
// one building never cuts the whole block (review finding 2026-11-16).
inline constexpr float kCutawayClusterOverlap=0.1f;
inline constexpr float kCutawayScreenSlackX=0.2f;
// Interiors keep their look (spec section 1): the Technocopia shells are
// one room whose walls surround the player, so a cutaway there would cut
// the whole room. The Market hall is drawn by drawMarketHall, not as an
// area scene. Every other area is an outdoor street.
inline bool areaUsesCutaway(AreaId area) {
 return area!=AreaId::TechnocopiaLobby && area!=AreaId::TechnocopiaResearch && area!=AreaId::Market && area!=AreaId::Count;
}
struct OccluderGroup { float minX{},maxX{},minY{},maxY{},minZ{},maxZ{}; std::vector<std::size_t> parts; };
struct CutawaySplit { Model base; std::vector<OccluderGroup> groups; std::vector<Model> full; std::vector<Model> stub; };
namespace cutawayDetail {
struct Box { float minX,maxX,minY,maxY,minZ,maxZ; bool valid; };
inline Box partBox(const ModelPart& p) {
 Box b{1e30f,-1e30f,1e30f,-1e30f,1e30f,-1e30f,false};
 for(const auto& v:p.mesh.vertices) {
  if(!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) continue;
  b.minX=std::min(b.minX,v.x); b.maxX=std::max(b.maxX,v.x);
  b.minY=std::min(b.minY,v.y); b.maxY=std::max(b.maxY,v.y);
  b.minZ=std::min(b.minZ,v.z); b.maxZ=std::max(b.maxZ,v.z);
  b.valid=true;
 }
 return b;
}
inline bool footprintsTouch(const Box& a,const Box& b,float slack) {
 return a.minX<=b.maxX+slack && b.minX<=a.maxX+slack && a.minZ<=b.maxZ+slack && b.minZ<=a.maxZ+slack;
}
inline std::size_t findRoot(std::vector<std::size_t>& parent,std::size_t i) {
 while(parent[i]!=i) { parent[i]=parent[parent[i]]; i=parent[i]; }
 return i;
}
}
// Waist-high copy: vertex y clamps to stubY; parts lying wholly at or
// above stubY (signs, lanterns, awnings) are dropped.
inline Model stubModel(const Model& full,float stubY=kCutawayStubY) {
 Model out;
 for(const auto& p:full.parts) {
  const auto b=cutawayDetail::partBox(p);
  if(!b.valid || b.minY>=stubY) continue;
  ModelPart q=p;
  for(auto& v:q.mesh.vertices) v.y=std::min(v.y,stubY);
  out.parts.push_back(std::move(q));
 }
 return out;
}
// Tall parts cluster by touching XZ footprints (union-find); short parts
// whose footprint overlaps a group join it; everything else is base.
inline CutawaySplit splitForCutaway(const Model& scene) {
 using namespace cutawayDetail;
 const std::size_t n=scene.parts.size();
 std::vector<Box> boxes(n);
 std::vector<std::size_t> tall;
 for(std::size_t i=0;i<n;i++) { boxes[i]=partBox(scene.parts[i]); if(boxes[i].valid && boxes[i].maxY>kCutawayTallY) tall.push_back(i); }
 std::vector<std::size_t> parent(n); std::iota(parent.begin(),parent.end(),std::size_t{0});
 for(std::size_t a=0;a<tall.size();a++) for(std::size_t b=a+1;b<tall.size();b++)
  if(footprintsTouch(boxes[tall[a]],boxes[tall[b]],-kCutawayClusterOverlap)) parent[findRoot(parent,tall[a])]=findRoot(parent,tall[b]);
 CutawaySplit split;
 std::vector<long long> groupOfRoot(n,-1);
 for(std::size_t i:tall) {
  const std::size_t r=findRoot(parent,i);
  if(groupOfRoot[r]<0) {
   groupOfRoot[r]=static_cast<long long>(split.groups.size());
   OccluderGroup g; const Box& b=boxes[i];
   g.minX=b.minX; g.maxX=b.maxX; g.minY=b.minY; g.maxY=b.maxY; g.minZ=b.minZ; g.maxZ=b.maxZ;
   split.groups.push_back(g);
  }
  auto& g=split.groups[static_cast<std::size_t>(groupOfRoot[r])];
  const Box& b=boxes[i];
  g.minX=std::min(g.minX,b.minX); g.maxX=std::max(g.maxX,b.maxX); g.minY=std::min(g.minY,b.minY);
  g.maxY=std::max(g.maxY,b.maxY); g.minZ=std::min(g.minZ,b.minZ); g.maxZ=std::max(g.maxZ,b.maxZ);
  g.parts.push_back(i);
 }
 // Short parts on a group's footprint join it (first match); the group
 // footprint is fixed from its tall parts, so join order cannot chain.
 std::vector<long long> owner(n,-1);
 for(std::size_t gi=0;gi<split.groups.size();gi++) for(std::size_t i:split.groups[gi].parts) owner[i]=static_cast<long long>(gi);
 const auto tallGroups=split.groups;
 for(std::size_t i=0;i<n;i++) {
  if(owner[i]>=0 || !boxes[i].valid) continue;
  for(std::size_t gi=0;gi<tallGroups.size();gi++) {
   const auto& g=tallGroups[gi];
   const Box gb{g.minX,g.maxX,g.minY,g.maxY,g.minZ,g.maxZ,true};
   if(footprintsTouch(boxes[i],gb,0.f)) {
    owner[i]=static_cast<long long>(gi);
    auto& dst=split.groups[gi];
    dst.parts.push_back(i);
    dst.minY=std::min(dst.minY,boxes[i].minY); dst.maxY=std::max(dst.maxY,boxes[i].maxY);
    break;
   }
  }
 }
 split.full.resize(split.groups.size());
 for(std::size_t i=0;i<n;i++) {
  if(owner[i]<0) split.base.parts.push_back(scene.parts[i]);
  else split.full[static_cast<std::size_t>(owner[i])].parts.push_back(scene.parts[i]);
 }
 for(auto& g:split.groups) std::sort(g.parts.begin(),g.parts.end());
 split.stub.reserve(split.full.size());
 for(const auto& f:split.full) split.stub.push_back(stubModel(f));
 return split;
}
// True when the group's projected screen rectangle covers the player's
// projected span (feet to head) and the group stands on the camera side
// of the player (a larger world z is nearer the camera).
inline bool groupBlocksPoint(const OccluderGroup& g,float px,float pz,const CameraFrame& cam=CameraFrame{}) {
 if(!std::isfinite(px) || !std::isfinite(pz)) return false;
 if(!(g.maxZ>pz)) return false;
 if(px<g.minX-kCutawayScreenSlackX || px>g.maxX+kCutawayScreenSlackX) return false;
 const float gLo=g.minY*cam.tiltY-g.maxZ*cam.tiltZ, gHi=g.maxY*cam.tiltY-g.minZ*cam.tiltZ;
 const float pLo=-pz*cam.tiltZ, pHi=kCutawayPlayerHeight*cam.tiltY-pz*cam.tiltZ;
 return gLo<=pHi && pLo<=gHi;
}
struct CutawayState {
 std::vector<int> clearFrames;
 std::vector<bool> stubbed;
 void reset(std::size_t groups) { clearFrames.assign(groups,kCutawayHoldFrames); stubbed.assign(groups,false); }
 // One rendered frame. Returns true when any stub state changed.
 bool step(const std::vector<OccluderGroup>& groups,const float* xs,const float* zs,const bool* present,int count) {
  if(stubbed.size()!=groups.size()) reset(groups.size());
  bool changed=false;
  for(std::size_t g=0;g<groups.size();g++) {
   bool blocked=false;
   for(int i=0;i<count && !blocked;i++) if(present!=nullptr && present[i] && xs!=nullptr && zs!=nullptr) blocked=groupBlocksPoint(groups[g],xs[i],zs[i]);
   if(blocked) { clearFrames[g]=0; if(!stubbed[g]) { stubbed[g]=true; changed=true; } }
   else if(stubbed[g]) { if(++clearFrames[g]>=kCutawayHoldFrames) { stubbed[g]=false; changed=true; } }
  }
  return changed;
 }
};
inline Model composeCutaway(const CutawaySplit& split,const std::vector<bool>& stubbed) {
 Model out=split.base;
 for(std::size_t g=0;g<split.groups.size() && g<split.full.size() && g<split.stub.size();g++) {
  const Model& pick=(g<stubbed.size() && stubbed[g])?split.stub[g]:split.full[g];
  out.parts.insert(out.parts.end(),pick.parts.begin(),pick.parts.end());
 }
 return out;
}
// Cache key: one bit per group; groups beyond 63 fold into bit 63 (any of
// them stubbed sets it), which only costs an extra recompose when one of
// them flips while another stays stubbed.
inline std::uint64_t stubMask(const std::vector<bool>& stubbed) {
 std::uint64_t m=0;
 for(std::size_t i=0;i<stubbed.size();i++) if(stubbed[i]) m|=std::uint64_t{1}<<std::min<std::size_t>(i,63);
 return m;
}
} // namespace ramen

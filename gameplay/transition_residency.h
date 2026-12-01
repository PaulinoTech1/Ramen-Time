#pragma once
#include "cutaway.h"
#include "world_map.h"
namespace ramen {
// Transition residency (fix batch 0606, loading): the pure decision
// logic behind adjacent-area prefetch. The renderer (native.cpp)
// owns the GPU work; this header owns which destination is worth
// prefetching and which cutaway stub set the party will land with,
// so host tests pin the decisions without a GPU.
//
// Approach radius: a present walker within this distance of an
// unguarded gate center (or a Technocopia door center) makes that
// destination the prefetch target. At walk speed 2.4 units/s the
// radius gives roughly 1.25 s of approach, about 75 frames, which
// covers the chunked upload of the largest district model (Canal,
// 10104 verts at 3072 verts/frame = 4 frames) with wide margin. A
// guarded gate yields no target: the party cannot cross until the
// guard falls, and prefetching its destination would spend upload
// budget on a crossing that cannot happen.
inline constexpr float kTransitionApproachRadius=3.f;
// Chunked-upload budget per frame, in vertices. 3072 verts at 60
// bytes (LitVertex) is 184320 bytes per frame, spread over the
// approach instead of one synchronous glBufferData realloc on the
// crossing frame.
inline constexpr int kTransitionPrefetchChunkVerts=3072;
struct PrefetchTarget {
 AreaId area=AreaId::Count;
 int side=0; // gate side crossed, or 0 for a Technocopia door
};
inline float gateCenterX(const AreaDefinition& def,int side) { return side==-1?def.westGateX:side==1?def.eastGateX:0.f; }
inline float gateCenterZ(const AreaDefinition& def,int side) { return side==-2?def.southGateZ:side==2?def.northGateZ:0.f; }
inline AreaId gateDestinationForSide(const AreaDefinition& def,int side) {
 return side==-1?def.west:side==1?def.east:side==-2?def.south:side==2?def.north:AreaId::Count;
}
// The destination worth prefetching now, or Count. Street gates win
// over doors when both are in range (a gate approach is the common
// case; the Technocopia entrance sits far from every Portland gate).
inline PrefetchTarget transitionPrefetchTarget(const DistrictWorld& world,unsigned presence,const BossProgress& progress) {
 if(!world.exploring) return {};
 const auto& def=kAreas[static_cast<std::size_t>(world.area)];
 const int sides[4]={-1,1,-2,2};
 for(int side:sides) {
  const AreaId dest=gateDestinationForSide(def,side);
  if(dest==AreaId::Count) continue;
  if(livingGateGuard(world.area,side,progress)!=BossId::Count) continue;
  const float gx=gateCenterX(def,side),gz=gateCenterZ(def,side);
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   const float dx=world.walkers[i].x-gx,dz=world.walkers[i].z-gz;
   if(dx*dx+dz*dz<=kTransitionApproachRadius*kTransitionApproachRadius) return {dest,side};
  }
 }
 // Technocopia doors: entrance from Portland Street, exit and
 // elevator inside. Centers match the world.h triggers.
 auto nearCenter=[&](float cx,float cz) {
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
   const float dx=world.walkers[i].x-cx,dz=world.walkers[i].z-cz;
   if(dx*dx+dz*dz<=kTransitionApproachRadius*kTransitionApproachRadius) return true;
  }
  return false;
 };
 if(world.area==AreaId::PortlandStreet && nearCenter(kTechnocopiaEntranceX,kTechnocopiaEntranceZ)) return {AreaId::TechnocopiaLobby,0};
 if(world.area==AreaId::TechnocopiaLobby && nearCenter(kTechnocopiaLobbyExitX,kTechnocopiaLobbyExitZ)) return {AreaId::PortlandStreet,0};
 if(world.area==AreaId::TechnocopiaLobby && nearCenter(kTechnocopiaElevatorX,kTechnocopiaElevatorZ)) return {AreaId::TechnocopiaResearch,0};
 if(world.area==AreaId::TechnocopiaResearch && nearCenter(kTechnocopiaElevatorX,kTechnocopiaElevatorZ)) return {AreaId::TechnocopiaLobby,0};
 return {};
}
// The stub set the party lands with after crossing `side` into the
// destination whose definition is `arrived`: simulate one cutaway
// step on a COPY of the destination entry's state with the arrival
// formation positions. The destination entry's state is not stepped
// while the area is not current, so the copy starts from the same
// state the real arrival step will start from, and the simulated
// mask is the mask the crossing frame composes. Door crossings
// (side 0) land on the door spawn formation instead.
inline std::vector<bool> arrivalStubbed(const CutawaySplit& split,CutawayState state,int side,const AreaDefinition& arrived,unsigned presence) {
 std::array<WorldWalker,12> formation{};
 bool interiors=false;
 if(side!=0) formation=DistrictWorld::arrivalFormation(side,arrived);
 else if(arrived.id==AreaId::TechnocopiaLobby || arrived.id==AreaId::TechnocopiaResearch) {
  // Interiors keep their look: the renderer steps the cutaway
  // with no present players there, so the landing stub set is
  // the unstepped state.
  interiors=true;
 } else {
  formation=DistrictWorld::portlandExitFormation();
 }
 std::array<float,12> xs{},zs{}; std::array<bool,12> present{};
 for(unsigned i=0;i<12;i++) { xs[i]=formation[i].x; zs[i]=formation[i].z; present[i]=!interiors && (presence&(1u<<i))!=0; }
 state.step(split.groups,xs.data(),zs.data(),present.data(),12);
 return state.stubbed;
}
// Chunk plan for a chunked upload: how many chunks of at most
// chunkVerts cover totalVerts, and the vertex offset/size of chunk
// k. Pure arithmetic so the upload bound is host-pinned.
inline constexpr int prefetchChunkCount(int totalVerts,int chunkVerts) {
 return totalVerts<=0?0:(totalVerts+chunkVerts-1)/chunkVerts;
}
inline constexpr int prefetchChunkOffset(int chunk,int chunkVerts) { return chunk*chunkVerts; }
inline constexpr int prefetchChunkSize(int totalVerts,int chunk,int chunkVerts) {
 const int left=totalVerts-prefetchChunkOffset(chunk,chunkVerts);
 return left<0?0:(left<chunkVerts?left:chunkVerts);
}
}

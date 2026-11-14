// Ambient pedestrians as visual ambience only (Ramen Time visual re-haul,
// stream 17, city-life pedestrians).
//
// What this is: a bounded set of lightweight walkers per outdoor area who
// make a district feel occupied. They walk waypoint routes in the sidewalk
// bands and pause, using the existing AmbientPedestrian definition from
// gameplay/worcester_npcs.h. They are drawn as simple figures following the
// player-model pattern in gameplay/models.h (body box, head sphere, feet,
// one distinguishing accessory per variant).
//
// Hard boundaries (no exceptions):
// - No interaction, no dialogue, no mechanics, no collision changes, no
//   triggers, no save-format changes, no movement/combat/input changes
//   for players. Pedestrians are never stepped from a save record and
//   never written to one; a crowd is rebuilt deterministically from the
//   area and the world day on entry, so Continue needs no migration.
// - Pedestrians never block gates, triggers, or walking lanes. The
//   primary east-west walking lane is the central band |z| < 1.2, a 2.4
//   unit wide corridor kept clear at all times. Pedestrians walk only
//   in the two sidewalk bands, north z in [-2.8, -2.0] and south z in
//   [2.0, 2.8], and never cross between bands. They stay out of every
//   radius-2 trigger, roster NPC talk spot, and walk-up speaker spot
//   (distance at least 2.0), out of the central circle (radius 1.5,
//   Turtle Boy), at least 1.3 from every gate centre (gate radius 1
//   plus 0.3), and out of the Market counter zone (z < -2.9). Every position a pedestrian ever
//   occupies passes pedestrianClear; every step candidate is checked
//   before it is taken, so the invariant holds for any number of ticks.
// - Cap: kMaxPedestriansPerArea = 4 per outdoor area, 0 in the
//   Technocopia interiors (no street life indoors). The count is fixed
//   per area, never stored, never scaled by anything the player does.
// - No two pedestrians on screen share a look where avoidable: the 8
//   looks below differ in coat colour, height, width, and accessory,
//   and a crowd takes distinct looks from a seeded shuffle.
//
// Determinism: a crowd is seeded only from (area, day). Two crowds built
// from the same area and day step identically, tick for tick, because all
// randomness comes from each pedestrian's own LCG (AmbientPedestrian::
// nextRand), the same generator the base definition uses.
//
// Wiring (coordinator applies; this file is not wired into session.h or
// native.cpp by this stream): Session owns one PedestrianCrowd, rebuilt
// with makePedestrianCrowd(world.area, clock.day) on area entry and when
// the day changes, stepped once per tick in the exploring branch next to
// npcs.step, and drawn in drawDistrict with buildPedestrianCrowdModel
// through drawModel. See the report for the exact snippets.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "mesh.h"
#include "walkup_speakers.h"
#include "worcester_npcs.h"
namespace ramen {
// Cap: at most 4 pedestrians in any one outdoor area, 0 indoors.
inline constexpr int kMaxPedestriansPerArea=4;
inline constexpr int kPedestrianLookCount=8;
// Pedestrian count for an area: 4 outdoors, 0 in the Technocopia
// interiors (they have no street gates and no street life).
inline int pedestrianCountForArea(AreaId area) {
 return (area==AreaId::TechnocopiaLobby || area==AreaId::TechnocopiaResearch) ? 0 : kMaxPedestriansPerArea;
}
// Keep-out spots: every radius-2 trigger centre and every roster NPC
// talk spot (radius 2), per area. Coordinates are copied from
// gameplay/world.h trigger constants and gameplay/worcester_npcs.h
// kNpcDefs. A pedestrian must stay at least 2.0 from each of these.
// Walk-up speaker spots (gameplay/walkup_speakers.h) are talk spots
// too, so pedestrianClear checks them from the live spot table rather
// than a second copied list: the two tables cannot drift apart.
struct PedestrianKeepOut { AreaId area; float x; float z; };
inline constexpr std::array<PedestrianKeepOut,38> kPedestrianKeepOuts{{
 {AreaId::Market,-5.f,-2.f}, {AreaId::Market,5.f,3.f}, {AreaId::Market,2.f,0.f},
 {AreaId::Market,0.f,-2.f}, {AreaId::Market,3.f,-2.f}, {AreaId::Market,-4.f,2.f},
 {AreaId::Market,5.f,0.f}, {AreaId::Market,-3.f,4.f},
 {AreaId::Canal,5.f,-2.f}, {AreaId::Canal,-5.f,-2.f}, {AreaId::Canal,-5.f,2.f},
 {AreaId::Canal,-3.f,0.f}, {AreaId::Canal,3.f,2.f}, {AreaId::Canal,0.f,2.f},
 {AreaId::KelleySquare,-5.f,-2.f}, {AreaId::KelleySquare,3.f,-3.f}, {AreaId::KelleySquare,0.f,0.f},
 {AreaId::WorcesterCommon,5.f,2.f}, {AreaId::WorcesterCommon,-5.f,2.f}, {AreaId::WorcesterCommon,5.f,-2.f},
 {AreaId::WorcesterCommon,-5.f,-2.f}, {AreaId::WorcesterCommon,2.f,-2.f}, {AreaId::WorcesterCommon,-4.f,0.f},
 {AreaId::WorcesterCommon,0.f,3.f}, {AreaId::WorcesterCommon,0.f,-3.5f}, {AreaId::WorcesterCommon,-4.f,4.5f},
 {AreaId::PortlandStreet,-5.f,2.f}, {AreaId::PortlandStreet,5.f,-2.f},
 {AreaId::PortlandStreet,5.f,2.f}, {AreaId::PortlandStreet,-5.f,-2.f},
 {AreaId::SouthbridgeStreet,-5.f,-2.f}, {AreaId::SouthbridgeStreet,5.f,-2.f},
 {AreaId::SouthbridgeStreet,0.f,-2.f}, {AreaId::SouthbridgeStreet,0.f,3.f},
 {AreaId::NorwichStreet,3.f,3.f}, {AreaId::NorwichStreet,0.f,-2.f},
 {AreaId::QuinsigamondLake,5.f,2.f}, {AreaId::QuinsigamondLake,3.f,-3.f},
}};
// Whether a point is legal for a pedestrian to occupy in this area:
// inside walk bounds, in a sidewalk band (the central 2.4 wide lane
// |z| < 1.2 stays clear), outside the central circle (radius 1.5),
// at least 2.0 from every keep-out spot, at least 1.3 from every gate
// centre, and out of the Market counter zone.
inline bool pedestrianClear(AreaId area,float x,float z) {
 if(!std::isfinite(x) || !std::isfinite(z)) return false;
 if(std::abs(x)>6.5f || std::abs(z)>3.5f) return false;
 if(std::abs(z)<1.2f) return false; // the primary walking lane, 2.4 wide
 if(x*x+z*z<2.25f) return false; // the central circle, radius 1.5
 if(area==AreaId::Market && z<-2.9f) return false; // the counter zone
 for(const auto& k:kPedestrianKeepOuts) {
  if(k.area!=area) continue;
  const float dx=x-k.x,dz=z-k.z;
  if(dx*dx+dz*dz<4.f) return false; // radius-2 trigger or talk spot
 }
 // Feel Alive A11: walk-up speakers are talk spots (radius 2), so a
 // pedestrian never walks through a speaker. Read from the live spot
 // table, the same positions the renderer draws and routing talks to.
 for(const auto& spot:kWalkupSpots) {
  if(spot.area!=area) continue;
  const float dx=x-spot.x,dz=z-spot.z;
  if(dx*dx+dz*dz<4.f) return false; // walk-up speaker talk spot
 }
 const auto& def=kAreas[static_cast<std::size_t>(area)];
 auto gateClear=[&](float gx,float gz) {
  const float dx=x-gx,dz=z-gz;
  return dx*dx+dz*dz>=1.69f; // gate radius 1 plus 0.3
 };
 if(def.west!=AreaId::Count && !gateClear(def.westGateX,0.f)) return false;
 if(def.east!=AreaId::Count && !gateClear(def.eastGateX,0.f)) return false;
 if(def.south!=AreaId::Count && !gateClear(0.f,def.southGateZ)) return false;
 if(def.north!=AreaId::Count && !gateClear(0.f,def.northGateZ)) return false;
 return true;
}
// One visual variant: coat colour, overall height scale, body width,
// and one distinguishing accessory. No two variants share a coat colour.
struct PedestrianLook {
 float r{},g{},b{};
 float height{1.f}; // overall scale, 0.90 to 1.08
 float width{0.27f}; // body width
 int accessory{}; // 0 none, 1 cap, 2 wide-brim hat, 3 scarf, 4 hood, 5 apron, 6 satchel, 7 tall hat
};
inline constexpr std::array<PedestrianLook,8> kPedestrianLooks{{
 {0.75f,0.20f,0.15f,1.00f,0.27f,3},
 {0.15f,0.55f,0.55f,0.92f,0.25f,1},
 {0.85f,0.65f,0.15f,1.08f,0.30f,2},
 {0.55f,0.25f,0.55f,0.95f,0.26f,4},
 {0.20f,0.45f,0.25f,1.02f,0.32f,5},
 {0.25f,0.35f,0.60f,0.90f,0.25f,6},
 {0.80f,0.40f,0.15f,1.06f,0.28f,7},
 {0.85f,0.80f,0.70f,0.97f,0.27f,0},
}};
inline bool validPedestrianLook(const PedestrianLook& l) {
 return l.r>=0.f && l.r<=1.f && l.g>=0.f && l.g<=1.f && l.b>=0.f && l.b<=1.f
  && l.height>=0.9f && l.height<=1.08f && l.width>=0.2f && l.width<=0.35f
  && l.accessory>=0 && l.accessory<kPedestrianLookCount;
}
// A crowd: one AmbientPedestrian per slot plus its distinct look.
// Transient only: rebuilt from (area, day), never saved.
struct PedestrianCrowd {
 AreaId area{AreaId::Market};
 int count{};
 std::array<AmbientPedestrian,kMaxPedestriansPerArea> pedestrians{};
 std::array<PedestrianLook,kMaxPedestriansPerArea> looks{};
};
inline bool validPedestrianCrowd(const PedestrianCrowd& c) {
 if(c.count!=pedestrianCountForArea(c.area)) return false;
 if(c.count<0 || c.count>kMaxPedestriansPerArea) return false;
 for(int i=0;i<c.count;i++) {
  if(!validPedestrian(c.pedestrians[static_cast<std::size_t>(i)])) return false;
  if(!pedestrianClear(c.area,c.pedestrians[static_cast<std::size_t>(i)].x,c.pedestrians[static_cast<std::size_t>(i)].z)) return false;
  if(!validPedestrianLook(c.looks[static_cast<std::size_t>(i)])) return false;
  for(int j=0;j<i;j++) {
   const auto& a=c.looks[static_cast<std::size_t>(i)];
   const auto& b=c.looks[static_cast<std::size_t>(j)];
   if(a.accessory==b.accessory && a.r==b.r && a.g==b.g && a.b==b.b) return false;
  }
 }
 return true;
}
namespace detail {
// Pick a waypoint in the same sidewalk band as the pedestrian's current
// z (north band z in [-2.8, -2.0], south band z in [2.0, 2.8]), so a
// route never crosses the central lane. Rejection-sampled from the
// pedestrian's own LCG, then a deterministic grid scan as fallback.
// Returns false only when no clear point exists in the band at all.
inline bool pickPedestrianWaypoint(AreaId area,AmbientPedestrian& p) {
 const bool south=p.z>=0.f;
 for(int t=0;t<64;t++) {
  const float x=-6.2f+static_cast<float>(p.nextRand()%125u)*0.1f;
  const float z=south ? 2.0f+static_cast<float>(p.nextRand()%9u)*0.1f
                      : -2.8f+static_cast<float>(p.nextRand()%9u)*0.1f;
  if(pedestrianClear(area,x,z)) { p.waypointX=x; p.waypointZ=z; return true; }
 }
 for(float gx=-6.2f;gx<=6.21f;gx+=0.25f) {
  for(float gz=south?2.0f:-2.8f; south?gz<=2.81f:gz<=-1.99f; gz+=0.1f) {
   if(pedestrianClear(area,gx,gz)) { p.waypointX=gx; p.waypointZ=gz; return true; }
  }
 }
 return false;
}
// A clear spawn point in the pedestrian's band, same sampling as a
// waypoint, with the band's centre as a last resort when the grid scan
// also fails (the scan failing means the band has no clear point).
inline bool pickPedestrianSpawn(AreaId area,AmbientPedestrian& p) {
 const bool south=p.z>=0.f;
 for(int t=0;t<64;t++) {
  const float x=-6.2f+static_cast<float>(p.nextRand()%125u)*0.1f;
  const float z=south ? 2.0f+static_cast<float>(p.nextRand()%9u)*0.1f
                      : -2.8f+static_cast<float>(p.nextRand()%9u)*0.1f;
  if(pedestrianClear(area,x,z)) { p.x=x; p.z=z; return true; }
 }
 for(float gx=-6.2f;gx<=6.21f;gx+=0.25f) {
  for(float gz=south?2.0f:-2.8f; south?gz<=2.81f:gz<=-1.99f; gz+=0.1f) {
   if(pedestrianClear(area,gx,gz)) { p.x=gx; p.z=gz; return true; }
  }
 }
 return false;
}
} // namespace detail
// Build a crowd for an area on a world day. Deterministic in (area,
// day): the seed mixes area and day only, each pedestrian's seed derives
// from it, and looks are a seeded shuffle of the 8 variants, so the
// first `count` looks are always distinct.
inline PedestrianCrowd makePedestrianCrowd(AreaId area,int day) {
 PedestrianCrowd c;
 c.area=area;
 c.count=pedestrianCountForArea(area);
 std::uint32_t seed=2166136261u ^ (static_cast<std::uint32_t>(area)*2654435761u) ^ (static_cast<std::uint32_t>(day)*40503u);
 if(seed==0) seed=1;
 std::array<int,kPedestrianLookCount> order{{0,1,2,3,4,5,6,7}};
 std::uint32_t shuffle=seed;
 for(int i=kPedestrianLookCount-1;i>0;i--) {
  shuffle=shuffle*1664525u+1013904223u;
  const int j=static_cast<int>((shuffle>>16)%static_cast<std::uint32_t>(i+1));
  std::swap(order[static_cast<std::size_t>(i)],order[static_cast<std::size_t>(j)]);
 }
 for(int i=0;i<c.count;i++) {
  auto& p=c.pedestrians[static_cast<std::size_t>(i)];
  p.seed=seed+static_cast<std::uint32_t>(i)*0x9E3779B9u;
  if(p.seed==0) p.seed=1;
  p.z=(i%2==0) ? -2.4f : 2.4f; // alternate bands at spawn
  p.x=0.f;
  if(!detail::pickPedestrianSpawn(area,p)) { p.x=-2.5f; p.z=-2.5f; } // last resort: 2.55 from the nearest corner trigger in every area
  p.waypointX=p.x; p.waypointZ=p.z;
  p.pauseTicks=0;
  detail::pickPedestrianWaypoint(area,p);
  c.looks[static_cast<std::size_t>(i)]=kPedestrianLooks[static_cast<std::size_t>(order[static_cast<std::size_t>(i)])];
 }
 return c;
}
// Step one pedestrian with clearance enforced. Mirrors the base
// AmbientPedestrian behaviour (pause countdown, 25 percent pause of
// 60 to 180 ticks on arrival, 0.03 units per tick toward the waypoint)
// but the waypoint is always in the pedestrian's own sidewalk band and
// the next position is checked against pedestrianClear before it is
// taken: a step that would enter a trigger, a gate, the central lane,
// or any other keep-out zone is refused and a new waypoint is picked
// instead, so the pedestrian never occupies a forbidden point.
inline void stepPedestrian(AreaId area,AmbientPedestrian& p) {
 if(p.pauseTicks>0) { p.pauseTicks--; return; }
 const float dx=p.waypointX-p.x,dz=p.waypointZ-p.z;
 const float d=std::sqrt(dx*dx+dz*dz);
 if(d<0.1f) {
  if((p.nextRand()%100u)<25) { p.pauseTicks=60+static_cast<int>(p.nextRand()%121u); return; }
  detail::pickPedestrianWaypoint(area,p);
  return;
 }
 const float nx=p.x+dx/d*0.03f,nz=p.z+dz/d*0.03f;
 if(!pedestrianClear(area,nx,nz)) { detail::pickPedestrianWaypoint(area,p); return; }
 float cx=std::clamp(nx,-6.5f,6.5f),cz=std::clamp(nz,-3.5f,3.5f);
 if(!pedestrianClear(area,cx,cz)) { detail::pickPedestrianWaypoint(area,p); return; }
 p.x=cx; p.z=cz;
}
// Step a whole crowd once per tick. No interaction with anything: the
// crowd reads only its own state and the area.
inline void stepPedestrianCrowd(PedestrianCrowd& c) {
 for(int i=0;i<c.count;i++) stepPedestrian(c.area,c.pedestrians[static_cast<std::size_t>(i)]);
}
// Build one pedestrian's figure, following buildPlayerModel in
// gameplay/models.h: body box, head sphere, two feet, a walk bob while
// moving, plus the look's accessory. Flat colours, roughness 0.85,
// metalness 0, no texture slot, so it renders exactly like the other
// flat-colour figures.
inline Model buildPedestrianModel(const AmbientPedestrian& p,const PedestrianLook& look,int ticks) {
 Model m;
 const float s=look.height;
 const float bob=(p.pauseTicks==0)?0.03f*std::sin(static_cast<float>(ticks)*0.3f):0.f;
 const float w=look.width;
 m.parts.push_back(ModelPart{transformMesh(boxMesh(w,0.5f*s,0.25f),p.x,0.65f*s+bob,p.z,0),look.r,look.g,look.b});
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(0.23f,6,8),p.x,1.3f*s+bob,p.z,0),0.85f,0.72f,0.56f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(0.1f,0.18f,0.18f),p.x-0.16f,0.18f,p.z,0),0.1f,0.13f,0.18f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(0.1f,0.18f,0.18f),p.x+0.16f,0.18f,p.z,0),0.1f,0.13f,0.18f});
 switch(look.accessory) {
  case 1: // cap
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.12f,0.03f,0.12f),p.x,1.52f*s+bob,p.z,0),0.15f,0.15f,0.18f});
   break;
  case 2: // wide-brim hat
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.21f,0.02f,0.21f),p.x,1.5f*s+bob,p.z,0),0.3f,0.22f,0.12f});
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.12f,0.08f,0.12f),p.x,1.58f*s+bob,p.z,0),0.3f,0.22f,0.12f});
   break;
  case 3: // scarf
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.15f,0.04f,0.14f),p.x,1.05f*s+bob,p.z,0),0.9f,0.85f,0.6f});
   break;
  case 4: // hood
   m.parts.push_back(ModelPart{transformMesh(sphereMesh(0.26f,6,8),p.x,1.3f*s+bob,p.z,0),look.r*0.7f,look.g*0.7f,look.b*0.7f});
   break;
  case 5: // apron
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.1f,0.17f,0.025f),p.x,0.6f*s+bob,p.z+0.14f,0),0.9f,0.86f,0.78f});
   break;
  case 6: // satchel
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.09f,0.11f,0.04f),p.x+0.2f,0.7f*s+bob,p.z,0),0.4f,0.28f,0.16f});
   break;
  case 7: // tall hat
   m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.12f,0.25f,8),p.x,1.58f*s+bob,p.z,0),0.12f,0.12f,0.12f});
   break;
  default: break; // 0: no accessory, the plain figure
 }
 return m;
}
// Merge every pedestrian in a crowd into one Model for a single
// drawModel call per frame.
inline Model buildPedestrianCrowdModel(const PedestrianCrowd& c,int ticks) {
 Model out;
 for(int i=0;i<c.count;i++) {
  const Model one=buildPedestrianModel(c.pedestrians[static_cast<std::size_t>(i)],c.looks[static_cast<std::size_t>(i)],ticks);
  out.parts.insert(out.parts.end(),one.parts.begin(),one.parts.end());
 }
 return out;
}
} // namespace ramen

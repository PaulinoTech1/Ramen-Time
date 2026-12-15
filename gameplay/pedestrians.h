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
//   plus 0.3), and out of the Market counter zone (z < -8.38). Every position a pedestrian ever
//   occupies passes pedestrianClear; every step candidate is checked
//   before it is taken, so the invariant holds for any number of ticks.
// - Cap: kMaxPedestriansPerArea = 4 per outdoor area, 0 in the
//   Technocopia interiors (no street life indoors). The count is fixed
//   per area, never stored, never scaled by anything the player does.
// - No two pedestrians on screen share a look where avoidable: the 24
//   looks below differ in coat colour, height, width, and accessory,
//   and a crowd takes distinct looks from a seeded shuffle. The 24
//   looks share 8 accessory kinds; what stays distinct is the (coat
//   colour, accessory) pair. The crowd struct holds up to
//   kPedestrianCrowdCapacity (20) for the benchmark crowd; normal
//   crowds still hold pedestrianCountForArea.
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
#include "district_identity.h"
#include "mesh.h"
#include "walkup_speakers.h"
#include "worcester_npcs.h"
namespace ramen {
// Cap: at most 4 pedestrians in any one outdoor area, 0 indoors.
inline constexpr int kMaxPedestriansPerArea=4;
// Accessory kinds (0 none, 1 cap, 2 wide-brim hat, 3 scarf, 4 hood,
// 5 apron, 6 satchel, 7 tall hat). Distinct from the look count: 24
// looks reuse the 8 accessory kinds with distinct coat colours.
inline constexpr int kPedestrianAccessoryCount=8;
// Look variants: 24, so a 20-pedestrian benchmark crowd can give
// every pedestrian a distinct look. Indices 0-7 are byte-identical
// to the original 8, so existing crowds and determinism hold.
inline constexpr int kPedestrianLookCount=24;
// Room in a PedestrianCrowd for the benchmark crowd (20 ambient
// pedestrians). Normal crowds still hold pedestrianCountForArea.
inline constexpr int kPedestrianCrowdCapacity=20;
// Pedestrian count for an area: 4 outdoors, 0 in the Technocopia
// interiors (they have no street gates and no street life).
inline bool validPedestrianArea(AreaId area) {
 return area>=static_cast<AreaId>(0) && area<AreaId::Count;
}
inline int pedestrianCountForArea(AreaId area) {
 if(!validPedestrianArea(area)) return 0; // corrupt area: no crowd (depth 5)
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
inline constexpr std::array<PedestrianKeepOut,46> kPedestrianKeepOuts{{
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
 // LIVING-WORCESTER-2 Phase 5: Wave 2 ElmPark & ShrewsburyStreet keep-outs
 {AreaId::ShrewsburyStreet,5.f,3.f}, {AreaId::ShrewsburyStreet,0.f,-2.5f},
 {AreaId::ShrewsburyStreet,-4.2f,4.2f}, {AreaId::ShrewsburyStreet,4.2f,-4.8f},
 {AreaId::ElmPark,2.4f,-1.6f}, {AreaId::ElmPark,0.f,-3.5f},
 {AreaId::ElmPark,-4.2f,4.2f}, {AreaId::ElmPark,4.2f,4.8f},
}};
// Whether a point is legal for a pedestrian to occupy in this area:
// inside walk bounds, in a sidewalk band (the central 2.4 wide lane
// |z| < 1.2 stays clear), outside the central circle (radius 1.5),
// at least 2.0 from every keep-out spot, at least 1.3 from every gate
// centre, and out of the Market counter zone.
inline bool pedestrianClear(AreaId area,float x,float z) {
 if(!validPedestrianArea(area)) return false; // never index kAreas corruptly
 if(!std::isfinite(x) || !std::isfinite(z)) return false;
 if(std::abs(x)>6.5f || std::abs(z)>3.5f) return false;
 if(std::abs(z)<1.2f) return false; // the primary walking lane, 2.4 wide
 if(x*x+z*z<2.25f) return false; // the central circle, radius 1.5
 if(area==AreaId::Market && z<-8.38f) return false; // the counter zone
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
inline constexpr std::array<PedestrianLook,24> kPedestrianLooks{{
 // Indices 0-7: the original set, byte-identical (see
 // tests/npc_density_tests.cpp, which pins these values).
 {0.75f,0.20f,0.15f,1.00f,0.27f,3},
 {0.15f,0.55f,0.55f,0.92f,0.25f,1},
 {0.85f,0.65f,0.15f,1.08f,0.30f,2},
 {0.55f,0.25f,0.55f,0.95f,0.26f,4},
 {0.20f,0.45f,0.25f,1.02f,0.32f,5},
 {0.25f,0.35f,0.60f,0.90f,0.25f,6},
 {0.80f,0.40f,0.15f,1.06f,0.28f,7},
 {0.85f,0.80f,0.70f,0.97f,0.27f,0},
 // Indices 8-23: new variants, one distinct coat colour each, so a
 // 20-pedestrian crowd can be fully distinct. Heights 0.90-1.08 and
 // widths 0.20-0.35, same ranges as the original set.
 {0.10f,0.20f,0.45f,0.98f,0.29f,1}, // deep navy, cap
 {0.60f,0.10f,0.30f,1.04f,0.24f,2}, // burgundy, wide-brim hat
 {0.30f,0.60f,0.15f,0.93f,0.31f,0}, // leaf green, plain
 {0.90f,0.55f,0.70f,1.00f,0.26f,3}, // pink, scarf
 {0.15f,0.70f,0.75f,1.07f,0.28f,5}, // bright teal, apron
 {0.45f,0.35f,0.15f,0.91f,0.30f,6}, // brown, satchel
 {0.70f,0.70f,0.20f,1.03f,0.25f,7}, // olive yellow, tall hat
 {0.35f,0.15f,0.60f,0.96f,0.33f,4}, // violet, hood
 {0.95f,0.85f,0.45f,1.01f,0.27f,0}, // pale gold, plain
 {0.20f,0.30f,0.30f,1.05f,0.26f,1}, // dark slate, cap
 {0.65f,0.35f,0.55f,0.94f,0.29f,2}, // mauve, wide-brim hat
 {0.10f,0.50f,0.35f,0.99f,0.24f,3}, // sea green, scarf
 {0.85f,0.30f,0.45f,1.08f,0.32f,6}, // rose, satchel
 {0.40f,0.55f,0.85f,0.92f,0.28f,7}, // sky blue, tall hat
 {0.55f,0.60f,0.25f,1.06f,0.25f,5}, // moss, apron
 {0.25f,0.25f,0.25f,0.97f,0.30f,4}, // charcoal, hood
}};
inline bool validPedestrianLook(const PedestrianLook& l) {
 return l.r>=0.f && l.r<=1.f && l.g>=0.f && l.g<=1.f && l.b>=0.f && l.b<=1.f
  && l.height>=0.9f && l.height<=1.08f && l.width>=0.2f && l.width<=0.35f
  && l.accessory>=0 && l.accessory<kPedestrianAccessoryCount;
}
// A crowd: one AmbientPedestrian per slot plus its distinct look.
// Transient only: rebuilt from (area, day), never saved.
struct PedestrianCrowd {
 AreaId area{AreaId::Market};
 int count{};
 std::array<AmbientPedestrian,kPedestrianCrowdCapacity> pedestrians{};
 std::array<PedestrianLook,kPedestrianCrowdCapacity> looks{};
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
// from it, and looks are a seeded shuffle of the 24 variants, so the
// first `count` looks are always distinct.
inline PedestrianCrowd makePedestrianCrowd(AreaId area,int day) {
 PedestrianCrowd c;
 c.area=area;
 c.count=pedestrianCountForArea(area);
 std::uint32_t seed=2166136261u ^ (static_cast<std::uint32_t>(area)*2654435761u) ^ (static_cast<std::uint32_t>(day)*40503u);
 if(seed==0) seed=1;
 std::array<int,kPedestrianLookCount> order{};
 for(int i=0;i<kPedestrianLookCount;i++) order[static_cast<std::size_t>(i)]=i;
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
// AmbientPedestrian behaviour (pause countdown, district pause chance
// of 60 to 180 ticks on arrival, district-scaled walk speed toward
// the waypoint; Market keeps the original 25 percent and 0.03 units
// per tick) but the waypoint is always in the pedestrian's own sidewalk band and
// the next position is checked against pedestrianClear before it is
// taken: a step that would enter a trigger, a gate, the central lane,
// or any other keep-out zone is refused and a new waypoint is picked
// instead, so the pedestrian never occupies a forbidden point.
inline void stepPedestrian(AreaId area,AmbientPedestrian& p) {
 // Corrupt state repairs (depth 6): a NaN body never satisfied
 // pedestrianClear and stayed NaN forever; a huge pause pinned it.
 p.pauseTicks=std::clamp(p.pauseTicks,0,100000);
 if(!std::isfinite(p.x) || !std::isfinite(p.z)) {
  p.x=0.f; p.z=-2.4f;
  if(!detail::pickPedestrianSpawn(area,p)) { p.x=-2.5f; p.z=-2.5f; }
  p.waypointX=p.x; p.waypointZ=p.z;
  detail::pickPedestrianWaypoint(area,p);
  return;
 }
 if(!std::isfinite(p.waypointX) || !std::isfinite(p.waypointZ)) { p.waypointX=p.x; p.waypointZ=p.z; }
 if(p.pauseTicks>0) { p.pauseTicks--; return; }
 // District routine pacing (identity pass B): commuter districts
 // hurry and rarely pause, park districts stroll and linger. Pure
 // pacing inside the existing clearance rules; count, bands, and
 // keep-outs are unchanged, so density and graphics budgets hold.
 const DistrictIdentity* identity=districtIdentity(area);
 const int pausePercent=identity?identity->pausePercent:25;
 const float speed=0.03f*(identity?identity->speedScale:1.f);
 const float dx=p.waypointX-p.x,dz=p.waypointZ-p.z;
 const float d=std::sqrt(dx*dx+dz*dz);
 if(d<0.1f) {
  if(static_cast<int>(p.nextRand()%100u)<pausePercent) { p.pauseTicks=60+static_cast<int>(p.nextRand()%121u); return; }
  detail::pickPedestrianWaypoint(area,p);
  return;
 }
 const float nx=p.x+dx/d*speed,nz=p.z+dz/d*speed;
 if(!pedestrianClear(area,nx,nz)) { detail::pickPedestrianWaypoint(area,p); return; }
 float cx=std::clamp(nx,-6.5f,6.5f),cz=std::clamp(nz,-3.5f,3.5f);
 if(!pedestrianClear(area,cx,cz)) { detail::pickPedestrianWaypoint(area,p); return; }
 p.x=cx; p.z=cz;
}
// Step a whole crowd once per tick. No interaction with anything: the
// crowd reads only its own state and the area.
// Corrupt crowd count clamps to the array capacity (depth 5): the
// step/build/scheduler loops never read past the pedestrian array.
inline int pedestrianCrowdStepCount(const PedestrianCrowd& c) {
 return std::clamp(c.count,0,kPedestrianCrowdCapacity);
}
inline void stepPedestrianCrowd(PedestrianCrowd& c) {
 for(int i=0;i<pedestrianCrowdStepCount(c);i++) stepPedestrian(c.area,c.pedestrians[static_cast<std::size_t>(i)]);
}
// Build one pedestrian's figure, following buildPlayerModel in
// gameplay/models.h: body box, head sphere, two feet, a walk bob while
// moving, plus the look's accessory. Flat colours, roughness 0.85,
// metalness 0, no texture slot, so it renders exactly like the other
// flat-colour figures. rotY turns the whole figure about its own
// centre (feet, apron, and satchel offsets rotate with it); the
// default 0 reproduces the previous geometry exactly, so existing
// callers and tests are unaffected.
inline Model buildPedestrianModel(const AmbientPedestrian& p,const PedestrianLook& look,int ticks,float rotY=0.f) {
 // Corrupt inputs sanitize (depth 6): NaN height/rotation/position
 // poisoned every vertex. Authored looks pass unchanged.
 AmbientPedestrian cleanP=p;
 if(!std::isfinite(cleanP.x)) cleanP.x=0.f;
 if(!std::isfinite(cleanP.z)) cleanP.z=-2.4f;
 PedestrianLook cleanLook=look;
 auto channel=[](float v) { return std::isfinite(v) ? std::clamp(v,0.f,1.f) : 0.f; };
 cleanLook.r=channel(cleanLook.r); cleanLook.g=channel(cleanLook.g); cleanLook.b=channel(cleanLook.b);
 cleanLook.height=std::isfinite(cleanLook.height) ? std::clamp(cleanLook.height,0.5f,1.5f) : 1.f;
 cleanLook.width=std::isfinite(cleanLook.width) ? std::clamp(cleanLook.width,0.1f,0.5f) : 0.27f;
 if(!std::isfinite(rotY)) rotY=0.f;
 const AmbientPedestrian& pRef=cleanP;
 const PedestrianLook& lookRef=cleanLook;
 Model m;
 const float s=lookRef.height;
 const float bob=(pRef.pauseTicks==0)?0.03f*std::sin(static_cast<float>(ticks)*0.3f):0.f;
 const float w=lookRef.width;
 const float c=std::cos(rotY),sn=std::sin(rotY);
 m.parts.push_back(ModelPart{transformMesh(boxMesh(w,0.5f*s,0.25f),pRef.x,0.65f*s+bob,pRef.z,rotY),lookRef.r,lookRef.g,lookRef.b});
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(0.23f,6,8),pRef.x,1.3f*s+bob,pRef.z,rotY),0.85f,0.72f,0.56f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(0.1f,0.18f,0.18f),pRef.x-0.16f*c,0.18f,pRef.z+0.16f*sn,rotY),0.1f,0.13f,0.18f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(0.1f,0.18f,0.18f),pRef.x+0.16f*c,0.18f,pRef.z-0.16f*sn,rotY),0.1f,0.13f,0.18f});
 switch(lookRef.accessory) {
  case 1: // cap
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.12f,0.03f,0.12f),pRef.x,1.52f*s+bob,pRef.z,rotY),0.15f,0.15f,0.18f});
   break;
  case 2: // wide-brim hat
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.21f,0.02f,0.21f),pRef.x,1.5f*s+bob,pRef.z,rotY),0.3f,0.22f,0.12f});
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.12f,0.08f,0.12f),pRef.x,1.58f*s+bob,pRef.z,rotY),0.3f,0.22f,0.12f});
   break;
  case 3: // scarf
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.15f,0.04f,0.14f),pRef.x,1.05f*s+bob,pRef.z,rotY),0.9f,0.85f,0.6f});
   break;
  case 4: // hood
   m.parts.push_back(ModelPart{transformMesh(sphereMesh(0.26f,6,8),pRef.x,1.3f*s+bob,pRef.z,rotY),lookRef.r*0.7f,lookRef.g*0.7f,lookRef.b*0.7f});
   break;
  case 5: // apron
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.1f,0.17f,0.025f),pRef.x+0.14f*sn,0.6f*s+bob,pRef.z+0.14f*c,rotY),0.9f,0.86f,0.78f});
   break;
  case 6: // satchel
   m.parts.push_back(ModelPart{transformMesh(boxMesh(0.09f,0.11f,0.04f),pRef.x+0.2f*c,0.7f*s+bob,pRef.z-0.2f*sn,rotY),0.4f,0.28f,0.16f});
   break;
  case 7: // tall hat
   m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.12f,0.25f,8),pRef.x,1.58f*s+bob,pRef.z,rotY),0.12f,0.12f,0.12f});
   break;
  default: break; // 0: no accessory, the plain figure
 }
 return m;
}
// Merge every pedestrian in a crowd into one Model for a single
// drawModel call per frame.
inline Model buildPedestrianCrowdModel(const PedestrianCrowd& c,int ticks) {
 Model out;
 for(int i=0;i<pedestrianCrowdStepCount(c);i++) {
  const Model one=buildPedestrianModel(c.pedestrians[static_cast<std::size_t>(i)],c.looks[static_cast<std::size_t>(i)],ticks);
  out.parts.insert(out.parts.end(),one.parts.begin(),one.parts.end());
 }
 return out;
}
} // namespace ramen

// NPC density integration + benchmark scenario (Ramen Time 25-NPC
// optimization, Stream 5).
//
// What this is: the density table, the 25-NPC benchmark crowd for the
// Market, its placement validator, and a deterministic host-side
// benchmark harness. It consumes the existing builders
// (buildPedestrianModel / buildPedestrianCrowdModel / buildNpcModel)
// and the existing clearance rule (pedestrianClear); it implements no
// mesh caching, instancing, LOD, culling, or sim scheduling (Streams
// 1-4 own those). It composes with them: the harness counts model
// builds and mesh constructions per frame through the same builders
// the optimized paths will replace, so configuration C can be
// measured at integration time through the backend hook below.
//
// Density model:
// - Normal gameplay density is area-appropriate (see
//   pedestrianCountForArea in gameplay/pedestrians.h): Market 4 (the
//   highest), Canal / Kelley Square / Worcester Common / Portland
//   Street 3, Southbridge / Norwich 2, Quinsigamond Lake 1 (sparse),
//   Technocopia interiors 0. The normal cap kMaxPedestriansPerArea
//   stays 4; nothing in normal play changes except the per-area
//   counts, which were 4 everywhere before.
// - Benchmark density is Market-only: 20 ambient pedestrians plus
//   the 5 Market roster NPCs present at hour 11 (Mara, Okafor,
//   Abernathy, Silas, Geno), 25 NPCs total, all simultaneously
//   visible in the Market. The 20 ambient pedestrians are placed by
//   deterministic rejection over a candidate grid, never by copying
//   one coordinate: every position passes pedestrianClear, no two
//   ambient pedestrians are closer than 0.6 units where the grid
//   allows it (0.45 worst-case fallback, still wider than the widest
//   body at 0.32), and every ambient pedestrian stays at least 2.0
//   from every roster NPC talk spot. 14 walk, 6 stand still; facings
//   cover 8 directions and animation phases are spread over 60
//   ticks, so the crowd is distinct, animated, and at different
//   distances, not 25 copies of one figure.
//
// Determinism: a benchmark crowd is seeded only from (area, day).
// Two crowds built from the same area and day step identically, tick
// for tick, and the harness reports only counts (no wall clock), so
// two harness runs from the same seed return identical numbers.
//
// Configurations measured by the harness:
// - A: current baseline, normal Market crowd (4 ambient + 5 roster).
// - B: 25 NPCs with the ORIGINAL rendering approach (naive: every
//   model rebuilt from scratch every frame, no caching/instancing).
// - C: 25 NPCs with the optimized path. No optimized backend is
//   registered in this copy, so C reports available=false with the
//   reason recorded; register one with setBenchmarkOptimizedBackend
//   at integration time (Streams 1-4) and C becomes measurable
//   through the same result struct.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include "npc_models.h"
#include "pedestrians.h"
#include "worcester_npcs.h"
namespace ramen {
// The benchmark area and the hour at which all five Market roster
// NPCs are present: Mara 8-16, Okafor 10-18, Abernathy 7-12, Silas
// 10-16, Geno 8-18, so hour 11 has all five in the Market.
inline constexpr AreaId kBenchmarkArea=AreaId::Market;
inline constexpr int kBenchmarkHour=11;
inline constexpr int kBenchmarkAmbientCount=20;
inline constexpr int kBenchmarkRosterCount=5;
inline constexpr int kBenchmarkTotalNpcs=25;
inline constexpr int kBenchmarkWalkingCount=14; // of the 20 ambient
inline constexpr int kBenchmarkStationaryPause=3600; // ticks a stationary pedestrian waits
// Preferred minimum centre-to-centre separation between two ambient
// pedestrians at placement. The widest body is 0.32, so 0.6 leaves
// clear air between neighbours; the fallbacks (0.5, 0.45, 0.4) still
// exceed the widest body.
inline constexpr float kBenchmarkMinSeparation=0.6f;
// The drawn Market scene extends past the player walk bounds
// (|z| <= 3.5): Geno's talk spot is at z=4 and the Steam Lantern
// cook at z=-3.3, both drawn. An NPC counts as visible when it is
// inside these drawn-scene bounds.
inline constexpr float kBenchmarkVisibleHalfX=6.5f;
inline constexpr float kBenchmarkVisibleHalfZ=4.5f;
// Four-player traversal lanes through the Market: the central lane
// |z| < 1.2 is 2.4 wide and pedestrians never enter it, so four
// players side by side (lanes at z = -0.6, -0.2, 0.2, 0.6) can cross
// from the west gate to the east gate. A lane point is clear when it
// is at least this far from every NPC.
inline constexpr float kBenchmarkLaneClearance=0.5f;
// Roster NPCs present in an area at an in-game hour, in kNpcDefs
// order. No clock needed: presence is the authored schedule window.
inline int benchmarkRosterIds(AreaId area,int hour,std::array<NpcId,kNpcCount>& out) {
 int n=0;
 for(int i=0;i<kNpcCount;i++) {
  const auto& def=kNpcDefs[static_cast<std::size_t>(i)];
  if(def.area==area && hour>=def.startHour && hour<def.endHour) out[static_cast<std::size_t>(n++)]=static_cast<NpcId>(i);
 }
 return n;
}
// One NPC in the benchmark crowd: either a roster NPC at its authored
// position or an ambient pedestrian at a placed position.
struct BenchmarkNpcEntry {
 bool roster{false};
 NpcId rosterId{NpcId::Count}; // when roster
 int ambientIndex{-1}; // when ambient: index into ambient.pedestrians
 float x{},z{};
 float facing{}; // radians, rotY for the model (0 is south)
 int phase{}; // animation phase offset, ticks 0..59
 bool walking{false};
 int lookIndex{-1}; // ambient only: index into kPedestrianLooks
};
// The 25-NPC benchmark crowd: 20 ambient pedestrians (transient,
// rebuilt from (area, day), never saved) plus the roster NPCs present
// at kBenchmarkHour. The ambient crowd lives in a PedestrianCrowd so
// the existing step / build path applies to it unchanged.
struct BenchmarkCrowd {
 AreaId area{AreaId::Market};
 int day{1};
 int hour{kBenchmarkHour};
 PedestrianCrowd ambient{};
 std::array<BenchmarkNpcEntry,kBenchmarkTotalNpcs> npcs{};
 int count{};
 float minSeparation{}; // achieved minimum ambient pairwise distance
};
inline int benchmarkTotalNpcs(const BenchmarkCrowd& b) { return b.count; }
inline int benchmarkVisibleNpcs(const BenchmarkCrowd& b) {
 int n=0;
 for(int i=0;i<b.count;i++) {
  const auto& e=b.npcs[static_cast<std::size_t>(i)];
  if(std::abs(e.x)<=kBenchmarkVisibleHalfX && std::abs(e.z)<=kBenchmarkVisibleHalfZ) n++;
 }
 return n;
}
// Minimum centre-to-centre distance between any two ambient
// pedestrians in the crowd.
inline float benchmarkMinAmbientSeparation(const BenchmarkCrowd& b) {
 float best=1e9f;
 for(int i=0;i<b.ambient.count;i++) {
  const auto& a=b.ambient.pedestrians[static_cast<std::size_t>(i)];
  for(int j=i+1;j<b.ambient.count;j++) {
   const auto& c=b.ambient.pedestrians[static_cast<std::size_t>(j)];
   const float dx=a.x-c.x,dz=a.z-c.z;
   best=std::min(best,std::sqrt(dx*dx+dz*dz));
  }
 }
 return b.ambient.count<2 ? 1e9f : best;
}
namespace detail {
// Seeded shuffle of the candidate grid, then a greedy take at the
// given minimum separation. Candidates are (x, z) grid points that
// pass pedestrianClear; the shuffle (an LCG from the seed) decides
// which legal points are taken, so the same seed takes the same
// points and a different day takes different ones.
inline int pickBenchmarkSpots(AreaId area,std::uint32_t seed,float minSep,
                              std::array<float,kBenchmarkAmbientCount>& xs,
                              std::array<float,kBenchmarkAmbientCount>& zs) {
 struct Candidate { float x,z; };
 std::array<Candidate,53*71> candidates{};
 int candidateCount=0;
 for(int xi=0;xi<53;xi++) {
  const float x=-6.5f+static_cast<float>(xi)*0.25f;
  for(int zi=0;zi<71;zi++) {
   const float z=-3.5f+static_cast<float>(zi)*0.1f;
   if(pedestrianClear(area,x,z)) candidates[static_cast<std::size_t>(candidateCount++)]={x,z};
  }
 }
 std::uint32_t s=seed==0?1u:seed;
 for(int i=candidateCount-1;i>0;i--) {
  s=s*1664525u+1013904223u;
  const int j=static_cast<int>((s>>16)%static_cast<std::uint32_t>(i+1));
  std::swap(candidates[static_cast<std::size_t>(i)],candidates[static_cast<std::size_t>(j)]);
 }
 int taken=0;
 const float minSq=minSep*minSep;
 for(int i=0;i<candidateCount && taken<kBenchmarkAmbientCount;i++) {
  const auto& c=candidates[static_cast<std::size_t>(i)];
  bool ok=true;
  for(int k=0;k<taken;k++) {
   const float dx=c.x-xs[static_cast<std::size_t>(k)],dz=c.z-zs[static_cast<std::size_t>(k)];
   if(dx*dx+dz*dz<minSq) { ok=false; break; }
  }
  if(!ok) continue;
  xs[static_cast<std::size_t>(taken)]=c.x;
  zs[static_cast<std::size_t>(taken)]=c.z;
  taken++;
 }
 return taken;
}
} // namespace detail
// Build the benchmark crowd for an area on a world day. Deterministic
// in (area, day): the seed mixes area and day only, the look order is
// a seeded shuffle of all 24 looks (so the 20 ambient pedestrians
// have distinct looks), facings and phases come from per-pedestrian
// LCG draws, and placement is a seeded shuffle of the legal grid.
inline BenchmarkCrowd makeBenchmarkCrowd(AreaId area,int day) {
 BenchmarkCrowd b;
 b.area=area;
 b.day=day;
 b.hour=kBenchmarkHour;
 std::uint32_t seed=2166136261u ^ (static_cast<std::uint32_t>(area)*2654435761u)
  ^ (static_cast<std::uint32_t>(day)*40503u) ^ 0xB25C17u;
 if(seed==0) seed=1;
 // Placement: greedy take at 0.6 separation, relaxing only if the
 // grid cannot fit 20 at that spacing (it can in the Market; the
 // fallbacks exist so a future area is not left short).
 std::array<float,kBenchmarkAmbientCount> xs{};
 std::array<float,kBenchmarkAmbientCount> zs{};
 int taken=0;
 for(const float sep:{kBenchmarkMinSeparation,0.5f,0.45f,0.4f}) {
  taken=detail::pickBenchmarkSpots(area,seed,sep,xs,zs);
  if(taken>=kBenchmarkAmbientCount) break;
 }
 // Looks: seeded shuffle of all looks, first 20 are distinct.
 std::array<int,kPedestrianLookCount> order{};
 for(int i=0;i<kPedestrianLookCount;i++) order[static_cast<std::size_t>(i)]=i;
 std::uint32_t shuffle=seed;
 for(int i=kPedestrianLookCount-1;i>0;i--) {
  shuffle=shuffle*1664525u+1013904223u;
  const int j=static_cast<int>((shuffle>>16)%static_cast<std::uint32_t>(i+1));
  std::swap(order[static_cast<std::size_t>(i)],order[static_cast<std::size_t>(j)]);
 }
 b.ambient.area=area;
 b.ambient.count=taken;
 for(int i=0;i<taken;i++) {
  auto& p=b.ambient.pedestrians[static_cast<std::size_t>(i)];
  p.seed=seed+static_cast<std::uint32_t>(i)*0x9E3779B9u;
  if(p.seed==0) p.seed=1;
  p.x=xs[static_cast<std::size_t>(i)];
  p.z=zs[static_cast<std::size_t>(i)];
  p.waypointX=p.x;
  p.waypointZ=p.z;
  const int phase=static_cast<int>(p.nextRand()%60u);
  const int facingIndex=static_cast<int>(p.nextRand()%8u);
  p.pauseTicks=0;
  detail::pickPedestrianWaypoint(area,p); // waypoint in its own band
  if(i>=kBenchmarkWalkingCount) { // stationary: long pause, stays put
   p.pauseTicks=kBenchmarkStationaryPause+phase*7;
   p.waypointX=p.x;
   p.waypointZ=p.z;
  }
  b.ambient.looks[static_cast<std::size_t>(i)]=kPedestrianLooks[static_cast<std::size_t>(order[static_cast<std::size_t>(i)])];
  auto& e=b.npcs[static_cast<std::size_t>(i)];
  e.roster=false;
  e.ambientIndex=i;
  e.x=p.x;
  e.z=p.z;
  e.facing=static_cast<float>(facingIndex)*1.5707963f/2.f; // 8 facings, pi/4 apart
  e.phase=phase;
  e.walking=i<kBenchmarkWalkingCount;
  e.lookIndex=order[static_cast<std::size_t>(i)];
 }
 b.minSeparation=benchmarkMinAmbientSeparation(b);
 // Roster NPCs present at the benchmark hour, at their authored
 // positions, with their authored facings.
 std::array<NpcId,kNpcCount> roster{};
 const int rosterCount=benchmarkRosterIds(area,b.hour,roster);
 int n=taken;
 for(int i=0;i<rosterCount && n<kBenchmarkTotalNpcs;i++) {
  const auto id=roster[static_cast<std::size_t>(i)];
  const auto& def=npcDef(id);
  auto& e=b.npcs[static_cast<std::size_t>(n)];
  e.roster=true;
  e.rosterId=id;
  e.ambientIndex=-1;
  e.x=def.x;
  e.z=def.z;
  e.facing=npcLook(id).facing;
  e.phase=static_cast<int>((seed>>4)+static_cast<std::uint32_t>(i)*13u)%60;
  e.walking=false;
  e.lookIndex=-1;
  n++;
 }
 b.count=n;
 return b;
}
// Step the benchmark crowd one tick: the ambient pedestrians step
// with clearance enforced (stepPedestrianCrowd); roster NPCs are
// stationary by authorship.
inline void stepBenchmarkCrowd(BenchmarkCrowd& b) {
 stepPedestrianCrowd(b.ambient);
 for(int i=0;i<b.ambient.count;i++) {
  auto& e=b.npcs[static_cast<std::size_t>(i)];
  e.x=b.ambient.pedestrians[static_cast<std::size_t>(i)].x;
  e.z=b.ambient.pedestrians[static_cast<std::size_t>(i)].z;
 }
}
// Build the ambient crowd as one merged model, honouring each
// pedestrian's facing and animation phase. Same part counts as
// buildPedestrianCrowdModel; the only difference is the per-pedestrian
// rotY and phase.
inline Model buildBenchmarkAmbientModel(const BenchmarkCrowd& b,int ticks) {
 Model out;
 for(int i=0;i<b.ambient.count;i++) {
  const auto& e=b.npcs[static_cast<std::size_t>(i)];
  const Model one=buildPedestrianModel(b.ambient.pedestrians[static_cast<std::size_t>(i)],
   b.ambient.looks[static_cast<std::size_t>(i)],ticks+e.phase,e.facing);
  out.parts.insert(out.parts.end(),one.parts.begin(),one.parts.end());
 }
 return out;
}
// Placement validator: every ambient position passes pedestrianClear
// (central lane, central circle, triggers, talk spots, gates, Market
// counter zone); no two ambient pedestrians are closer than 0.45
// (the worst-case placement fallback); every ambient pedestrian is
// at least 2.0 from every roster NPC; every roster entry sits at its
// authored position and is present at the benchmark hour; every NPC
// is inside the drawn-scene bounds; the four traversal lanes are
// clear (see benchmarkLaneClear).
inline bool validateBenchmarkPlacement(const BenchmarkCrowd& b) {
 if(b.count!=kBenchmarkTotalNpcs) return false;
 if(b.ambient.count!=kBenchmarkAmbientCount) return false;
 if(b.minSeparation<0.45f) return false;
 if(benchmarkVisibleNpcs(b)!=kBenchmarkTotalNpcs) return false;
 for(int i=0;i<b.ambient.count;i++) {
  const auto& p=b.ambient.pedestrians[static_cast<std::size_t>(i)];
  if(!validPedestrian(p)) return false;
  if(!pedestrianClear(b.area,p.x,p.z)) return false;
  if(!validPedestrianLook(b.ambient.looks[static_cast<std::size_t>(i)])) return false;
  for(int j=0;j<i;j++) {
   const auto& a=b.ambient.looks[static_cast<std::size_t>(i)];
   const auto& c=b.ambient.looks[static_cast<std::size_t>(j)];
   if(a.accessory==c.accessory && a.r==c.r && a.g==c.g && a.b==c.b) return false;
  }
 }
 std::array<NpcId,kNpcCount> roster{};
 const int rosterCount=benchmarkRosterIds(b.area,b.hour,roster);
 if(rosterCount!=kBenchmarkRosterCount) return false;
 for(int i=0;i<rosterCount;i++) {
  const auto id=roster[static_cast<std::size_t>(i)];
  const auto& def=npcDef(id);
  const auto& e=b.npcs[static_cast<std::size_t>(kBenchmarkAmbientCount+i)];
  if(!e.roster || e.rosterId!=id) return false;
  if(e.x!=def.x || e.z!=def.z) return false;
  for(int k=0;k<b.ambient.count;k++) {
   const auto& p=b.ambient.pedestrians[static_cast<std::size_t>(k)];
   const float dx=p.x-def.x,dz=p.z-def.z;
   if(dx*dx+dz*dz<4.f) return false; // inside a roster talk spot
  }
 }
 return true;
}
// Four-player movement clearance: four players cross the Market from
// the west gate to the east gate on parallel lanes (z = -0.6, -0.2,
// 0.2, 0.6) inside the central lane. Every sampled lane point must
// be at least kBenchmarkLaneClearance from every ambient pedestrian.
// Pedestrians never enter the lane, so the binding distance is the
// lane edge (z = 0.6) to the nearest legal pedestrian (|z| >= 1.2).
// Roster NPCs are excluded on purpose: their positions are authored
// talk spots, not lane furniture (Silas stands at (5, 0), in the
// lane, and players walk up to him to talk); the ambient crowd is
// what this stream adds, so the ambient crowd is what must not
// block movement.
inline bool benchmarkLaneClear(const BenchmarkCrowd& b) {
 static constexpr std::array<float,4> kLanes{{-0.6f,-0.2f,0.2f,0.6f}};
 for(const float lane:kLanes) {
  for(float x=-6.f;x<=6.001f;x+=0.25f) {
   for(int i=0;i<b.ambient.count;i++) {
    const auto& p=b.ambient.pedestrians[static_cast<std::size_t>(i)];
    const float dx=x-p.x,dz=lane-p.z;
    if(dx*dx+dz*dz<kBenchmarkLaneClearance*kBenchmarkLaneClearance) return false;
   }
  }
 }
 return true;
}
// ---- Benchmark harness ----
//
enum class BenchmarkPath { Naive, Optimized };
struct NpcBenchmarkConfig {
 AreaId area{AreaId::Market};
 int day{1};
 int hour{kBenchmarkHour};
 int frames{60};
 bool benchmarkDensity{false}; // false: A (normal crowd); true: B/C (25 NPCs)
 BenchmarkPath path{BenchmarkPath::Naive};
};
struct NpcBenchmarkResult {
 bool available{false};
 const char* unavailableReason{nullptr};
 int visibleNpcs{};
 int renderedNpcs{};
 int drawCallsPerFrame{}; // NPC draw calls: 1 merged crowd + 1 per roster NPC
 long meshConstructionsPerFrame{}; // model parts built per frame (naive: full rebuild)
 long meshConstructionsTotal{};
 long modelBuildsPerFrame{}; // buildPedestrianModel + buildNpcModel calls per frame
 long pedestrianStepsPerFrame{}; // ambient pedestrians stepped per tick
 long simOpsPerFrame{}; // steps + builds + mesh constructions per frame
 int frames{};
 int ambientCount{};
 int rosterCount{};
};
// Optimized-path backend hook. Streams 1-4 register their path here
// at integration time; until then the hook is null and configuration
// C reports available=false. The backend receives the config and
// returns the same result struct, measured through its own path.
using BenchmarkOptimizedBackend=NpcBenchmarkResult (*)(const NpcBenchmarkConfig&);
inline BenchmarkOptimizedBackend& benchmarkOptimizedBackendSlot() {
 static BenchmarkOptimizedBackend backend=nullptr;
 return backend;
}
inline void setBenchmarkOptimizedBackend(BenchmarkOptimizedBackend backend) {
 benchmarkOptimizedBackendSlot()=backend;
}
inline void clearBenchmarkOptimizedBackend() { benchmarkOptimizedBackendSlot()=nullptr; }
// Run the harness. Deterministic: only counts are reported, no wall
// clock, so the same config returns identical numbers every run.
// Naive path: every frame steps the ambient crowd once and rebuilds
// every NPC model from scratch (one buildPedestrianModel per ambient
// pedestrian, one buildNpcModel per present roster NPC); mesh
// constructions are the model parts built. The crowd is drawn merged
// (1 draw call) and each roster NPC is drawn separately, matching
// drawDistrict in native.cpp.
inline NpcBenchmarkResult runNpcBenchmark(const NpcBenchmarkConfig& config) {
 if(config.path==BenchmarkPath::Optimized) {
  const auto backend=benchmarkOptimizedBackendSlot();
  if(backend==nullptr) {
   NpcBenchmarkResult r;
   r.available=false;
   r.unavailableReason="no optimized backend registered in this copy; measure configuration C at integration (Streams 1-4)";
   r.frames=config.frames;
   return r;
  }
  return backend(config);
 }
 NpcBenchmarkResult r;
 r.available=true;
 r.frames=config.frames;
 if(config.benchmarkDensity) {
  BenchmarkCrowd b=makeBenchmarkCrowd(config.area,config.day);
  r.ambientCount=b.ambient.count;
  std::array<NpcId,kNpcCount> roster{};
  r.rosterCount=benchmarkRosterIds(config.area,config.hour,roster);
  r.visibleNpcs=benchmarkVisibleNpcs(b);
  long meshPerFrame=0;
  int rendered=0;
  for(int f=0;f<config.frames;f++) {
   stepBenchmarkCrowd(b);
   const int ticks=f;
   long frameMesh=0;
   for(int i=0;i<b.ambient.count;i++) {
    const auto& e=b.npcs[static_cast<std::size_t>(i)];
    const Model one=buildPedestrianModel(b.ambient.pedestrians[static_cast<std::size_t>(i)],
     b.ambient.looks[static_cast<std::size_t>(i)],ticks+e.phase,e.facing);
    frameMesh+=static_cast<long>(one.parts.size());
    if(one.parts.size()>=4) rendered++;
   }
   for(int i=0;i<r.rosterCount;i++) {
    const auto id=roster[static_cast<std::size_t>(i)];
    const auto& def=npcDef(id);
    const Model one=buildNpcModel(def.x,def.z,npcLook(id),ticks);
    frameMesh+=static_cast<long>(one.parts.size());
    if(one.parts.size()>=4) rendered++;
   }
   meshPerFrame=frameMesh;
   r.meshConstructionsTotal+=frameMesh;
  }
  r.renderedNpcs=rendered/config.frames;
  r.meshConstructionsPerFrame=meshPerFrame;
  r.modelBuildsPerFrame=static_cast<long>(b.ambient.count+r.rosterCount);
  r.pedestrianStepsPerFrame=static_cast<long>(b.ambient.count);
  r.drawCallsPerFrame=1+r.rosterCount;
 } else {
  const PedestrianCrowd crowd=makePedestrianCrowd(config.area,config.day);
  std::array<NpcId,kNpcCount> roster{};
  const int rosterCount=benchmarkRosterIds(config.area,config.hour,roster);
  r.ambientCount=crowd.count;
  r.rosterCount=rosterCount;
  r.visibleNpcs=crowd.count+rosterCount;
  long meshPerFrame=0;
  int rendered=0;
  for(int f=0;f<config.frames;f++) {
   PedestrianCrowd stepping=crowd;
   long frameMesh=0;
   for(int i=0;i<stepping.count;i++) {
    stepPedestrian(stepping.area,stepping.pedestrians[static_cast<std::size_t>(i)]);
    const Model one=buildPedestrianModel(stepping.pedestrians[static_cast<std::size_t>(i)],
     stepping.looks[static_cast<std::size_t>(i)],f,0.f);
    frameMesh+=static_cast<long>(one.parts.size());
    if(one.parts.size()>=4) rendered++;
   }
   for(int i=0;i<rosterCount;i++) {
    const auto id=roster[static_cast<std::size_t>(i)];
    const auto& def=npcDef(id);
    const Model one=buildNpcModel(def.x,def.z,npcLook(id),f);
    frameMesh+=static_cast<long>(one.parts.size());
    if(one.parts.size()>=4) rendered++;
   }
   meshPerFrame=frameMesh;
   r.meshConstructionsTotal+=frameMesh;
  }
  r.renderedNpcs=rendered/config.frames;
  r.meshConstructionsPerFrame=meshPerFrame;
  r.modelBuildsPerFrame=static_cast<long>(crowd.count+rosterCount);
  r.pedestrianStepsPerFrame=static_cast<long>(crowd.count);
  r.drawCallsPerFrame=1+rosterCount;
 }
 r.simOpsPerFrame=r.pedestrianStepsPerFrame+r.modelBuildsPerFrame+r.meshConstructionsPerFrame;
 return r;
}
} // namespace ramen

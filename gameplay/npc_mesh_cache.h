// NPC / pedestrian mesh cache (Stream 1, 25-NPC optimization).
//
// Problem: drawDistrict rebuilt every NPC and pedestrian mesh from
// primitives every frame (buildNpcModel / buildPedestrianCrowdModel),
// so each frame paid for every box/sphere/cylinder construction, with
// trigonometry per sphere/cylinder vertex, plus the merge copies.
// What is cached: the static character geometry, built once per
// distinct look at the origin (position 0,0, facing 0, bob 0) and
// stored by value in a bounded array. A miss builds the look twice
// (a flat build plus one probe-bob build that derives the per-vertex
// bob weights), so the first frame costs two old frames; every frame
// after that builds nothing. Per frame only a pose is
// applied: one transform pass per part (translate + rotate about Y,
// no primitive construction, no trigonometry beyond the single
// facing sin/cos), which hands the same vertices to drawModel.
//
// The bob is NOT uniform across a figure, so the pose is not a
// uniform offset: legs and feet stay planted (no bob) while the
// torso, head, arms and accessories breathe, and one part mixes
// both (Abernathy's cane: a still cylinder plus a bobbing handle
// in a single merged part). Each cached entry therefore carries a
// per-vertex bob weight (0 or 1) beside the model. The weights are
// derived, not hand-tabulated: the look is built twice, once with
// bob 0 and once with a nonzero probe bob, and a vertex weighs 1
// exactly when its y moved. That stays correct if a builder ever
// changes which parts bob, because it measures the builder instead
// of duplicating its choices.
//
// What is NOT cached, and why: GPU static slots. The GpuScene
// static slots are owned by the area scene, the district cache, and
// the 12 player actor slots; reusing an occupied slot would draw
// the wrong model whenever revisions collide, so NPCs stay on the
// drawModel path: the GPU still re-uploads the posed vertices every
// frame (upload bytes per frame are unchanged by this stream), and
// the saving is the CPU mesh construction. Moving NPCs onto static
// GPU slots needs a slot-allocation change first.
//
// Key: the full look, field for field (NpcLook: colours, height,
// facing, headwear, front, back, headband; PedestrianLook: colour,
// height, width, accessory), plus an LOD level (0 today; no LOD
// system exists yet, the field reserves the key shape). Two looks
// that differ in any field have different keys, so an appearance
// change is always a miss and a rebuild, and two characters can
// never share geometry they should not share. Keys are compared
// exactly; npcMeshKeyHash is a deterministic FNV-1a digest of the
// same fields, for logging and tests only, never for identity.
//
// Bounds: capacity 64 entries. Distinct looks in the game today are
// 78 (54 NPC/walk-up looks + 24 pedestrian looks), so no feasible
// capacity holds the whole cast; 64 holds 2-3 areas' working sets
// (the per-frame working set is ~12 looks) with FIFO churn on area
// transitions. When full, the oldest-inserted entry is evicted
// (FIFO, deterministic: same insert order gives the same eviction).
// Memory is bounded by the capacity; npcMeshCacheVertexBytes
// reports the live total. Models are stored by value, so no pointer
// into a destroyed temporary ever escapes. Entries are built on
// demand, so the capacity costs nothing until looks are drawn.
//
// Invalidation: npcMeshCacheInvalidate() drops every entry. The
// renderer calls it after GpuScene::initialize succeeds (EGL context
// (re)creation), so a fresh context starts from a known-empty CPU
// cache. The cached models hold no GL handles, so context loss
// cannot corrupt them; the invalidate is a known-state guarantee.
//
// Stats: npcMeshCacheStats is host-visible. Per-frame counters
// (frameMeshBuilds, framePrimitives, frameVerticesBuilt,
// frameVerticesPosed, frameUploadBytes) reset in
// npcMeshCacheBeginFrame, which the renderer calls once per frame
// next to glStats={}; lifetime counters (hits, misses, builds,
// evictions) never reset. frameUploadBytes is posed vertices times
// 60 bytes (one LitVertex: 15 floats), the same bytes gpu.model()
// uploads per frame on the drawModel path.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>
#if defined(__ARM_FEATURE_CRC32)
#include <arm_acle.h>
#endif
#include "mesh.h"
#include "npc_models.h"
#include "pedestrians.h"
namespace ramen {
// One LitVertex is 15 floats (pos, normal, base colour, shade, uv,
// material): 60 bytes. gpu.model() uploads every posed vertex once
// per frame on the drawModel path.
inline constexpr std::size_t kNpcMeshUploadBytesPerVertex=60;
// Distinct looks today: 54 NPC/walk-up + 24 pedestrian = 78.
// Capacity 64 holds 2-3 areas' working sets; beyond that FIFO
// eviction keeps the cache correct (a miss rebuilds), just less
// effective. Anime figures measure 3192-3876 verts each (see the
// capacity-bound pin in tests/npc_mesh_cache_tests.cpp).
inline constexpr std::size_t kNpcMeshCacheCapacity=64;
// Probe ticks for the bob-weight derivation: npcIdleBob(13) is
// 0.01 * sin(1.56), about +0.01; pedestrianBob(13) is 0.03 *
// sin(3.9), about -0.021. Both are far above the 1e-4 weight
// threshold and far above float noise, so a vertex that bobs is
// unmistakable and one that does not is exactly unmoved.
inline constexpr int kNpcMeshBobProbeTicks=13;
enum class NpcMeshKind : std::uint8_t { Npc=0, Pedestrian=1 };
// Deterministic cache key: the whole look, field for field, plus
// the LOD level. Unused fields stay zero, so equality is exact.
struct NpcMeshKey {
 NpcMeshKind kind{NpcMeshKind::Npc};
 int lod{0};
 float r{}, g{}, b{};
 float sr{}, sg{}, sb{};
 float hr{}, hg{}, hb{};
 float height{1.f};
 float facing{0.f};
 float headbandR{}, headbandG{}, headbandB{};
 int headwear{}, front{}, back{};
 float width{0.27f};
 int accessory{0};
 bool operator==(const NpcMeshKey& o) const {
  return kind==o.kind && lod==o.lod
   && r==o.r && g==o.g && b==o.b
   && sr==o.sr && sg==o.sg && sb==o.sb
   && hr==o.hr && hg==o.hg && hb==o.hb
   && height==o.height && facing==o.facing
   && headbandR==o.headbandR && headbandG==o.headbandG && headbandB==o.headbandB
   && headwear==o.headwear && front==o.front && back==o.back
   && width==o.width && accessory==o.accessory;
 }
};
inline NpcMeshKey npcMeshKey(const NpcLook& look,int lod=0) {
 NpcMeshKey k;
 k.kind=NpcMeshKind::Npc; k.lod=lod;
 k.r=look.r; k.g=look.g; k.b=look.b;
 k.sr=look.sr; k.sg=look.sg; k.sb=look.sb;
 k.hr=look.hr; k.hg=look.hg; k.hb=look.hb;
 k.height=look.height; k.facing=look.facing;
 k.headbandR=look.headbandR; k.headbandG=look.headbandG; k.headbandB=look.headbandB;
 k.headwear=static_cast<int>(look.headwear);
 k.front=static_cast<int>(look.front);
 k.back=static_cast<int>(look.back);
 return k;
}
inline NpcMeshKey pedestrianMeshKey(const PedestrianLook& look,int lod=0) {
 NpcMeshKey k;
 k.kind=NpcMeshKind::Pedestrian; k.lod=lod;
 k.r=look.r; k.g=look.g; k.b=look.b;
 k.height=look.height; k.width=look.width; k.accessory=look.accessory;
 return k;
}
// Deterministic FNV-1a digest of the key fields, in field order.
// Identity is operator==, never this digest; the digest is for
// logging and for tests that assert same look, same digest.
inline std::uint32_t npcMeshKeyHash(const NpcMeshKey& k) {
 std::uint32_t h=2166136261u;
 auto mix=[&](std::uint32_t v){ h^=v; h*=16777619u; };
 auto mixf=[&](float v){ std::uint32_t b{}; std::memcpy(&b,&v,sizeof(b)); mix(b); };
 mix(static_cast<std::uint32_t>(k.kind)); mix(static_cast<std::uint32_t>(k.lod));
 mixf(k.r); mixf(k.g); mixf(k.b);
 mixf(k.sr); mixf(k.sg); mixf(k.sb);
 mixf(k.hr); mixf(k.hg); mixf(k.hb);
 mixf(k.height); mixf(k.facing);
 mixf(k.headbandR); mixf(k.headbandG); mixf(k.headbandB);
 mix(static_cast<std::uint32_t>(k.headwear));
 mix(static_cast<std::uint32_t>(k.front));
 mix(static_cast<std::uint32_t>(k.back));
 mixf(k.width); mix(static_cast<std::uint32_t>(k.accessory));
 return h;
}
inline std::size_t npcMeshModelVertexCount(const Model& m) {
 std::size_t n=0;
 for(const auto& p:m.parts) n+=p.mesh.vertices.size();
 return n;
}
struct NpcMeshCacheStats {
 unsigned long long hits{}, misses{}, builds{}, evictions{};
 unsigned long long frameMeshBuilds{};
 unsigned long long framePrimitives{};
 unsigned long long frameVerticesBuilt{};
 unsigned long long frameVerticesPosed{};
 unsigned long long frameUploadBytes{};
};
// One cached look: the local model (origin, facing 0, bob 0) plus
// the per-vertex bob weights, one byte per vertex per part (0 the
// vertex stays planted, 1 it rides the bob). Weights are derived
// from the builder by diffing a bob-0 build against a probe-bob
// build; see npcMeshBobWeights.
struct NpcMeshCacheEntry {
 bool valid{};
 std::uint32_t keyHash{};
 NpcMeshKey key{};
 Model model{};
 std::vector<std::vector<std::uint8_t>> bobWeights{};
 unsigned long long sequence{};
};
inline constexpr std::size_t kNpcMeshHashBuckets=256; // power of two, 4 * capacity (25% max load, 4 L1D cache lines)
struct NpcMeshCache {
 std::array<NpcMeshCacheEntry,kNpcMeshCacheCapacity> entries{};
 std::array<std::int8_t,kNpcMeshHashBuckets> hashIndex{};
 std::size_t count{};
 std::size_t fifoHead{};
 unsigned long long sequence{};
 NpcMeshCacheStats stats{};
 NpcMeshCache() { hashIndex.fill(-1); }
};
// One instance program-wide (function-local static in an inline
// function). Single-threaded render path only; no locking.
inline NpcMeshCache& npcMeshCache() { static NpcMeshCache c; return c; }
inline NpcMeshCacheStats& npcMeshCacheStats() { return npcMeshCache().stats; }
inline std::size_t npcMeshCacheSize() { return npcMeshCache().count; }
inline std::size_t npcMeshCacheVertexBytes() {
 std::size_t verts=0;
 for(const auto& e:npcMeshCache().entries) if(e.valid) verts+=npcMeshModelVertexCount(e.model);
 return verts*sizeof(MeshVertex);
}
// Reset the per-frame counters. The renderer calls this once per
// frame, next to glStats={}. Lifetime counters are untouched.
inline void npcMeshCacheBeginFrame() {
 auto& s=npcMeshCacheStats();
 s.frameMeshBuilds=0; s.framePrimitives=0; s.frameVerticesBuilt=0;
 s.frameVerticesPosed=0; s.frameUploadBytes=0;
}
// Drop every entry: the context-loss entry point. The renderer calls
// this after GpuScene::initialize succeeds. Cached models hold no GL
// handles, so this is a known-state reset, not a repair.
inline void npcMeshCacheInvalidate() {
 auto& c=npcMeshCache();
 for(auto& e:c.entries) e=NpcMeshCacheEntry{};
 c.hashIndex.fill(-1);
 c.count=0;
 c.fifoHead=0;
 npcMeshCacheBeginFrame();
}
// Derive the bob weights for a look: build it flat (bob 0) and with
// a probe bob, and mark every vertex whose y moved. The two builds
// differ only in the bob (ticks feed nothing else in either
// builder), so a still vertex is bit-identical and a bobbing one
// moved by about 0.01 or more; the 1e-4 threshold separates them
// with four orders of magnitude to spare on both sides. A size
// mismatch (impossible for a deterministic builder) falls back to
// all-zero weights rather than reading out of bounds.
inline std::vector<std::vector<std::uint8_t>> npcMeshBobWeights(const Model& flat,const Model& bobbed) {
 std::vector<std::vector<std::uint8_t>> weights;
 weights.reserve(flat.parts.size());
 for(std::size_t i=0;i<flat.parts.size();i++) {
  std::vector<std::uint8_t> part;
  if(i>=bobbed.parts.size()) { weights.push_back(std::move(part)); continue; }
  const auto& f=flat.parts[i].mesh.vertices;
  const auto& b=bobbed.parts[i].mesh.vertices;
  part.reserve(f.size());
  for(std::size_t k=0;k<f.size();k++) {
   const bool moved=(k<b.size())
    && (std::fabs(b[k].y-f[k].y)>0.0001f);
   part.push_back(moved ? static_cast<std::uint8_t>(1) : static_cast<std::uint8_t>(0));
  }
  weights.push_back(std::move(part));
 }
 return weights;
}
namespace detail {
// Fast internal table hash for O(1) cache lookup (key identity is always exact operator==).
// npcMeshKeyHash() stays the full FNV-1a digest pinned by tests and logging.
inline std::uint32_t npcMeshFastHash(const NpcMeshKey& k) {
 std::uint32_t rb{}, gb{}, bb{}, hb{}, fb{};
 std::memcpy(&rb,&k.r,4); std::memcpy(&gb,&k.g,4); std::memcpy(&bb,&k.b,4);
 std::memcpy(&hb,&k.height,4); std::memcpy(&fb,&k.facing,4);
#if defined(__ARM_FEATURE_CRC32)
 // Round 3 bare-metal ARMv9.2 hardware CRC32CW instruction (1-cycle pipelined avalanche).
 std::uint32_t h=__crc32cw(0x9E3779B1u,static_cast<std::uint32_t>(k.kind)|(static_cast<std::uint32_t>(k.lod)<<8u));
 h=__crc32cw(h,rb); h=__crc32cw(h,gb); h=__crc32cw(h,bb);
 h=__crc32cw(h,hb); h=__crc32cw(h,fb);
 h=__crc32cw(h,static_cast<std::uint32_t>(k.headwear)|(static_cast<std::uint32_t>(k.accessory)<<16u));
 return h;
#else
 std::uint32_t h=static_cast<std::uint32_t>(k.kind)^(static_cast<std::uint32_t>(k.lod)*0x9E3779B1u);
 h^=rb*0x85EBCA77u; h^=gb*0xC2B2AE3Du; h^=bb*0x27D4EB2Fu;
 h^=hb*0x165667B1u; h^=fb*0x9E3779B1u;
 h^=static_cast<std::uint32_t>(k.headwear)*0x85EBCA77u;
 h^=static_cast<std::uint32_t>(k.accessory)*0xC2B2AE3Du;
 h^=h>>16;
 return h;
#endif
}
} // namespace detail
// Lookup: hit returns the cached entry, miss returns nullptr. Both
// outcomes are counted; callers that only probe (tests) use this
// directly and read the counters at defined points.
inline const NpcMeshCacheEntry* npcMeshCacheFindEntry(const NpcMeshKey& key) {
 auto& c=npcMeshCache();
 if(c.count>0) {
  const std::uint32_t h=detail::npcMeshFastHash(key);
  std::size_t b=static_cast<std::size_t>(h)&(kNpcMeshHashBuckets-1);
  for(std::size_t probe=0;probe<kNpcMeshHashBuckets;++probe) {
   const std::int8_t slot=c.hashIndex[b];
   if(slot<0) break;
   const auto& e=c.entries[static_cast<std::size_t>(slot)];
   if(e.valid && e.keyHash==h && e.key==key) { ++c.stats.hits; return &e; }
   b=(b+1)&(kNpcMeshHashBuckets-1);
  }
 }
 ++c.stats.misses;
 return nullptr;
}
inline const Model* npcMeshCacheFind(const NpcMeshKey& key) {
 const auto* e=npcMeshCacheFindEntry(key);
 return e ? &e->model : nullptr;
}
namespace detail {
// O(1) Knuth backward-shift deletion on open-addressed linear-probing table:
// removes `slotIdx` with zero tombstones and zero full-table rebuild.
inline void npcMeshCacheEraseHash(NpcMeshCache& c,std::uint32_t oldHash,std::int8_t slotIdx) {
 constexpr std::size_t kMask=kNpcMeshHashBuckets-1;
 std::size_t pos=static_cast<std::size_t>(oldHash)&kMask;
 for(std::size_t p=0;p<kNpcMeshHashBuckets;++p) {
  if(c.hashIndex[pos]==slotIdx) break;
  if(c.hashIndex[pos]<0) return;
  pos=(pos+1)&kMask;
 }
 if(c.hashIndex[pos]!=slotIdx) return;
 std::size_t cur=(pos+1)&kMask;
 while(c.hashIndex[cur]>=0) {
  const std::int8_t s=c.hashIndex[cur];
  const std::size_t home=static_cast<std::size_t>(c.entries[static_cast<std::size_t>(s)].keyHash)&kMask;
  const std::size_t distPos=(pos-home)&kMask;
  const std::size_t distCur=(cur-home)&kMask;
  if(distPos<distCur) {
   c.hashIndex[pos]=s;
   pos=cur;
  }
  cur=(cur+1)&kMask;
 }
 c.hashIndex[pos]=-1;
}
inline void npcMeshCacheInsertHash(NpcMeshCache& c,std::uint32_t h,std::int8_t slotIdx) {
 constexpr std::size_t kMask=kNpcMeshHashBuckets-1;
 std::size_t b=static_cast<std::size_t>(h)&kMask;
 while(c.hashIndex[b]>=0) b=(b+1)&kMask;
 c.hashIndex[b]=slotIdx;
}
// Insert a freshly built local model with its bob weights,
// evicting the oldest-inserted entry (FIFO, deterministic) when
// full. Returns a reference into the cache array; use it at once
// (pose it), do not hold it across another insert, which may evict
// this entry.
inline const NpcMeshCacheEntry& npcMeshCacheInsert(const NpcMeshKey& key,Model model,
                                                   std::vector<std::vector<std::uint8_t>> weights) {
 auto& c=npcMeshCache();
 const std::uint32_t h=npcMeshFastHash(key);
 if(c.count<kNpcMeshCacheCapacity) {
  const std::size_t i=c.count++;
  auto& e=c.entries[i];
  e.valid=true; e.keyHash=h; e.key=key; e.model=std::move(model);
  e.bobWeights=std::move(weights); e.sequence=++c.sequence;
  npcMeshCacheInsertHash(c,h,static_cast<std::int8_t>(i));
  return e;
 }
 const std::size_t victim=c.fifoHead;
 c.fifoHead=(victim+1)%kNpcMeshCacheCapacity;
 auto& e=c.entries[victim];
 npcMeshCacheEraseHash(c,e.keyHash,static_cast<std::int8_t>(victim));
 e.keyHash=h; e.key=key; e.model=std::move(model);
 e.bobWeights=std::move(weights); e.sequence=++c.sequence;
 ++c.stats.evictions;
 npcMeshCacheInsertHash(c,h,static_cast<std::int8_t>(victim));
 return e;
}
// Charge a cache-miss build to the frame counters. The
// meshBuildCounters snapshot gives the exact primitive count, so
// the frame counters measure real construction work, not a model
// count. Note the probe build is counted too: it is construction
// work the miss paid for.
inline void npcMeshCacheChargeBuild(unsigned long long primBefore,
                                    unsigned long long vertsBefore) {
 auto& c=npcMeshCache();
 c.stats.frameMeshBuilds++;
 c.stats.framePrimitives+=meshBuildCounters.primitives-primBefore;
 c.stats.frameVerticesBuilt+=meshBuildCounters.vertices-vertsBefore;
 ++c.stats.builds;
}
} // namespace detail
namespace detail {
// Build a local NPC model on a miss: flat (bob 0) plus a probe-bob
// build for the weights, charged to the frame counters. The probe
// build is counted too: it is construction work the miss paid for.
// Returns the inserted entry.
inline const NpcMeshCacheEntry& npcMeshCacheBuildNpcEntry(const NpcMeshKey& key,const NpcLook& look) {
 NpcLook local=look; local.facing=0.f;
 const unsigned long long primBefore=meshBuildCounters.primitives;
 const unsigned long long vertsBefore=meshBuildCounters.vertices;
 Model flat=buildNpcModel(0.f,0.f,local,0);
 const Model bobbed=buildNpcModel(0.f,0.f,local,kNpcMeshBobProbeTicks);
 auto weights=npcMeshBobWeights(flat,bobbed);
 npcMeshCacheChargeBuild(primBefore,vertsBefore);
 return npcMeshCacheInsert(key,std::move(flat),std::move(weights));
}
// Same for a pedestrian look, from a dummy pedestrian at the
// origin, unpaused, ticks=0 (bob 0).
inline const NpcMeshCacheEntry& npcMeshCacheBuildPedestrianEntry(const NpcMeshKey& key,
                                                                 const PedestrianLook& look) {
 AmbientPedestrian atOrigin;
 atOrigin.x=0.f; atOrigin.z=0.f; atOrigin.pauseTicks=0;
 const unsigned long long primBefore=meshBuildCounters.primitives;
 const unsigned long long vertsBefore=meshBuildCounters.vertices;
 Model flat=buildPedestrianModel(atOrigin,look,0);
 const Model bobbed=buildPedestrianModel(atOrigin,look,kNpcMeshBobProbeTicks);
 auto weights=npcMeshBobWeights(flat,bobbed);
 npcMeshCacheChargeBuild(primBefore,vertsBefore);
 return npcMeshCacheInsert(key,std::move(flat),std::move(weights));
}
} // namespace detail
// The cached entry behind an NPC look, building it on a miss. Pose
// functions use this; npcMeshCacheGetNpc is the model-only view.
// The find runs exactly once: one hit or one miss per call.
inline const NpcMeshCacheEntry& npcMeshCacheEntryNpc(const NpcLook& look,int lod=0) {
 const NpcMeshKey key=npcMeshKey(look,lod);
 if(const auto* hit=npcMeshCacheFindEntry(key)) return *hit;
 return detail::npcMeshCacheBuildNpcEntry(key,look);
}
inline const NpcMeshCacheEntry& npcMeshCacheEntryPedestrian(const PedestrianLook& look,int lod=0) {
 const NpcMeshKey key=pedestrianMeshKey(look,lod);
 if(const auto* hit=npcMeshCacheFindEntry(key)) return *hit;
 return detail::npcMeshCacheBuildPedestrianEntry(key,look);
}
// Local (origin, facing 0, bob 0) model for an NPC look. The look's
// facing is zeroed for the cache build; the pose step applies it.
// ticks=0 makes the builder's idle bob exactly 0.
inline const Model& npcMeshCacheGetNpc(const NpcLook& look,int lod=0) {
 return npcMeshCacheEntryNpc(look,lod).model;
}
// Local model for a pedestrian look: a dummy pedestrian at the
// origin, unpaused, ticks=0 (bob 0). Facing is not part of a
// pedestrian look; the builder always uses rotY 0.
inline const Model& npcMeshCacheGetPedestrian(const PedestrianLook& look,int lod=0) {
 return npcMeshCacheEntryPedestrian(look,lod).model;
}
// Idle bob, exactly as buildNpcModel computes it: 0.01 * sin(ticks *
// 0.12). The pose step adds bob * height to the y of every vertex
// whose bob weight is 1, because the builder scales the bobbed
// local y by height.
inline float npcIdleBob(int ticks) {
 return 0.01f*std::sin(static_cast<float>(ticks)*0.12f);
}
// Walk bob, exactly as buildPedestrianModel computes it: 0.03 *
// sin(ticks * 0.3) while moving, 0 while paused. The builder adds
// the bob after the height scale, so the pose step adds it raw.
inline float pedestrianBob(const AmbientPedestrian& p,int ticks) {
 return (p.pauseTicks==0) ? 0.03f*std::sin(static_cast<float>(ticks)*0.3f) : 0.f;
}
namespace detail {
// One posed part: the transformMesh operation (rotate about Y by
// facing, scale 1, translate by tx/tz) with the bob added to y per
// vertex, only where the bob weight is 1. Operation order matches
// transformMesh exactly, so weight-0 vertices come out
// bit-identical to a fresh build and weight-1 vertices within one
// float ulp (the fresh builder adds the bob before the height
// scale, the pose adds bob * height after it).
inline ModelPart npcMeshPosePartCS(const ModelPart& part,const std::vector<std::uint8_t>& weights,
                                   float tx,float bobY,float tz,float c,float s,bool rotated) {
 Mesh out=part.mesh;
 transformMeshInPlace(out,tx,0.f,tz,c,s,1.f,rotated);
 if(bobY!=0.f && !weights.empty()) {
  const std::size_t n=std::min(out.vertices.size(),weights.size());
  MeshVertex* verts=out.vertices.data();
  const std::uint8_t* w=weights.data();
  for(std::size_t k=0;k<n;++k) {
   if(w[k]) verts[k].y+=bobY;
  }
 }
 return ModelPart{std::move(out),part.r,part.g,part.b,part.roughness,part.metalness,part.textureSlot};
}
inline ModelPart npcMeshPosePart(const ModelPart& part,const std::vector<std::uint8_t>& weights,
                                 float tx,float bobY,float tz,float facing) {
 const bool rotated=(facing!=0.f);
 return npcMeshPosePartCS(part,weights,tx,bobY,tz,rotated?std::cos(facing):1.f,rotated?std::sin(facing):0.f,rotated);
}
} // namespace detail
// Pose a cached local NPC model: translate to (x, z), add the idle
// bob to the bobbing vertices, rotate to the look's facing. One
// pass per part; no primitive is built. Colours and materials come
// from the cached parts unchanged.
inline Model poseNpcModel(const NpcMeshCacheEntry& entry,const NpcLook& look,float x,float z,int ticks) {
 Model out;
 out.parts.reserve(entry.model.parts.size());
 const float bobY=npcIdleBob(ticks)*look.height;
 const bool rotated=(look.facing!=0.f);
 const float c=rotated?std::cos(look.facing):1.f, s=rotated?std::sin(look.facing):0.f;
 std::size_t verts=0;
 for(std::size_t i=0;i<entry.model.parts.size();i++) {
  const auto& part=entry.model.parts[i];
  verts+=part.mesh.vertices.size();
  static const std::vector<std::uint8_t> emptyWeights;
  const auto& weights=(i<entry.bobWeights.size()) ? entry.bobWeights[i] : emptyWeights;
  out.parts.push_back(detail::npcMeshPosePartCS(part,weights,x,bobY,z,c,s,rotated));
 }
 auto& st=npcMeshCacheStats();
 st.frameVerticesPosed+=verts;
 st.frameUploadBytes+=verts*kNpcMeshUploadBytesPerVertex;
 return out;
}
// Pose a cached local pedestrian model: translate to the
// pedestrian's position, add the walk bob to the bobbing vertices.
// No facing: the builder never rotates pedestrians.
inline Model posePedestrianModel(const NpcMeshCacheEntry& entry,const AmbientPedestrian& p,int ticks) {
 Model out;
 out.parts.reserve(entry.model.parts.size());
 const float bobY=pedestrianBob(p,ticks);
 std::size_t verts=0;
 for(std::size_t i=0;i<entry.model.parts.size();i++) {
  const auto& part=entry.model.parts[i];
  verts+=part.mesh.vertices.size();
  static const std::vector<std::uint8_t> emptyWeights;
  const auto& weights=(i<entry.bobWeights.size()) ? entry.bobWeights[i] : emptyWeights;
  out.parts.push_back(detail::npcMeshPosePartCS(part,weights,p.x,bobY,p.z,1.f,0.f,false));
 }
 auto& st=npcMeshCacheStats();
 st.frameVerticesPosed+=verts;
 st.frameUploadBytes+=verts*kNpcMeshUploadBytesPerVertex;
 return out;
}
// One cached NPC figure at (x, z): the drawDistrict replacement for
// drawModel(buildNpcModel(x, z, look, ticks)).
inline Model cachedNpcModel(float x,float z,const NpcLook& look,int ticks) {
 return poseNpcModel(npcMeshCacheEntryNpc(look),look,x,z,ticks);
}
// One cached pedestrian figure: the buildPedestrianModel replacement.
inline Model cachedPedestrianModel(const AmbientPedestrian& p,const PedestrianLook& look,int ticks) {
 return posePedestrianModel(npcMeshCacheEntryPedestrian(look),p,ticks);
}
// The whole crowd in one Model: the buildPedestrianCrowdModel
// replacement for drawDistrict.
inline Model cachedPedestrianCrowdModel(const PedestrianCrowd& c,int ticks) {
 Model out;
 for(int i=0;i<c.count;i++) {
  Model one=cachedPedestrianModel(c.pedestrians[static_cast<std::size_t>(i)],
                                  c.looks[static_cast<std::size_t>(i)],ticks);
  out.parts.reserve(out.parts.size()+one.parts.size());
  out.parts.insert(out.parts.end(),std::make_move_iterator(one.parts.begin()),std::make_move_iterator(one.parts.end()));
 }
 return out;
}
} // namespace ramen

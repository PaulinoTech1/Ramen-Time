#pragma once
namespace ramen {
// GpuScene stream kinds (Phase I). The stream Command carries an int
// kind; the GpuScene dispatcher (gfx.h issue/issueDepth) uses these
// values. The legacy box stream (native.cpp issueLegacy) has its OWN
// numbering (0 guides, 1 rain, 2 boxes) on a separate VertexStream
// and must never use these constants: the two streams never share a
// command, but the numbers overlap by design (both start at 0).
//
// Cache slots map to kinds by kind = kKindCacheBase + index, for ALL
// cache slots. Static slots 0..1 are kinds 3..4 (slot 0: counter /
// area scene, slot 1: wet hall). Actor slots 2..13 are kinds 5..16
// (12 actors). District slots 14..25 are kinds 17..28 (Engine Round 1,
// Finding 1: one slot per AreaId ordinal; the Market slot is never
// used because Market returns an empty scene model and is never drawn
// as a neighbour). District slots hold UNTRANSFORMED geometry and
// draw with the district offset on the actor uniforms (translation
// only: district vertices are tag 0, so the shader's pose/tag block
// is inert for them). The egg scatter kind sits OUTSIDE the cache
// range so no cache slot can ever collide with it: that collision
// (slot 4 on kind 9 under the old numbering) is why slots 4-11 took
// the uncached path before Phase I (D15).
inline constexpr int kKindDynamic = 0; // uncached stream upload
inline constexpr int kKindShadowBlob = 1; // contact shadow quad
inline constexpr int kKindHall = 2; // static hall VAO
inline constexpr int kKindCacheBase = 3;
inline constexpr int kRenderCacheStaticSlots = 2;
inline constexpr int kRenderCacheActorSlots = 12;
inline constexpr int kRenderCacheDistrictSlots = 12; // one per AreaId ordinal (kWorldAreas)
inline constexpr int kRenderCacheSlots =
    kRenderCacheStaticSlots + kRenderCacheActorSlots + kRenderCacheDistrictSlots;
inline constexpr int kKindActorBase = kKindCacheBase + kRenderCacheStaticSlots; // 5
inline constexpr int kKindActorLast = kKindActorBase + kRenderCacheActorSlots - 1; // 16
inline constexpr int kKindDistrictBase = kKindActorLast + 1; // 17
inline constexpr int kKindDistrictLast = kKindDistrictBase + kRenderCacheDistrictSlots - 1; // 28
inline constexpr int kKindEggs = kKindDistrictLast + 1; // 29; instanced decorative-egg scatter; outside the cache range
inline constexpr unsigned actorCacheIndex(unsigned slot) {
  return static_cast<unsigned>(kRenderCacheStaticSlots) + slot;
}
inline constexpr unsigned districtCacheIndex(unsigned areaOrdinal) {
  return static_cast<unsigned>(kRenderCacheStaticSlots + kRenderCacheActorSlots) + areaOrdinal;
}
inline constexpr int kindForCacheIndex(unsigned index) { return kKindCacheBase + static_cast<int>(index); }
inline constexpr int cacheIndexForKind(int kind) { return kind - kKindCacheBase; }
inline constexpr bool isActorCacheIndex(unsigned index) {
  return index >= static_cast<unsigned>(kRenderCacheStaticSlots) &&
         index < static_cast<unsigned>(kRenderCacheStaticSlots + kRenderCacheActorSlots);
}
inline constexpr bool isDistrictCacheIndex(unsigned index) {
  return index >= static_cast<unsigned>(kRenderCacheStaticSlots + kRenderCacheActorSlots) &&
         index < static_cast<unsigned>(kRenderCacheSlots);
}
inline constexpr bool isActorKind(int kind) { return kind >= kKindActorBase && kind <= kKindActorLast; }
inline constexpr bool isDistrictKind(int kind) { return kind >= kKindDistrictBase && kind <= kKindDistrictLast; }
// NPC slots (engine efficiency, Task 2): one slot per NPC mesh cache
// entry (npc_mesh_cache.h, 64 entries), holding the figure at the
// origin with its facing baked in. They sit AFTER the egg kind so
// every earlier slot, kind and index keeps its number: cache index
// kRenderCacheSlots (26) would map to kKindEggs (29) and is left
// unused, so NPC slot 0 is cache index 27, kind 30. An NPC slot
// draws with its position and bob on the actor uniforms and a zero
// facing uniform (see npc_resident.h).
inline constexpr int kRenderCacheNpcSlots = 64;
inline constexpr int kRenderCacheNpcIndexBase = kRenderCacheSlots + 1; // 27; index 26 is the egg kind's hole
inline constexpr int kRenderCacheTotalSlots = kRenderCacheNpcIndexBase + kRenderCacheNpcSlots; // 91
inline constexpr int kKindNpcBase = kKindEggs + 1; // 30
inline constexpr int kKindNpcLast = kKindNpcBase + kRenderCacheNpcSlots - 1; // 93
inline constexpr unsigned npcCacheIndex(unsigned slot) {
  return static_cast<unsigned>(kRenderCacheNpcIndexBase) + slot;
}
inline constexpr bool isNpcCacheIndex(unsigned index) {
  return index >= static_cast<unsigned>(kRenderCacheNpcIndexBase) &&
         index < static_cast<unsigned>(kRenderCacheTotalSlots);
}
inline constexpr bool isNpcKind(int kind) { return kind >= kKindNpcBase && kind <= kKindNpcLast; }
// Upload policy for one cache slot, shared by GpuScene::cached and
// the host tests: a slot uploads iff it never uploaded or its stored
// revision differs from the requested one. Revision equality means
// the GPU copy is current; there is no other invalidation signal.
inline constexpr bool cacheNeedsUpload(bool valid, unsigned long long stored,
                                       unsigned long long revision) {
  return !valid || stored != revision;
}
} // namespace ramen

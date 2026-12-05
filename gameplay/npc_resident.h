#pragma once
// GPU-resident NPC meshes (engine efficiency plan, Task 2).
//
// npc_mesh_cache.h keeps one flat mesh per distinct look and poses it
// on the CPU every frame (rotate by facing, translate, bob the upper
// body), and the posed copy is then packed and uploaded every frame.
// On the Pixel that was 974 KB of vertices per frame in the Canal
// district. This header turns a cache entry into a mesh that is
// uploaded once and posed by the vertex shader:
//
// - facing is baked in here, once, with the same rotation the CPU
//   pose uses (the cache key already includes facing, so one entry
//   never serves two facings);
// - translation rides on the actor uniforms, as it does for players
//   and district slots;
// - bob rides on actor.z and reaches only the vertices whose bob
//   weight is 1, which are marked with the shader's tag 1. The facing
//   uniform is zero for an NPC draw, so tag 1 does not rotate again.
//
// The shader decodes a tag from shade (gfx.h): shade > -1 is tag 0
// and is used as is; tag 1 is stored as -1 - shade and needs shade in
// [0, 1]. A mesh that cannot be encoded is reported as not tag safe
// and the caller keeps the per-frame path for it.
#include <cstddef>
#include <vector>
#include "actor_pose.h"
#include "npc_mesh_cache.h"
#include "render_cache.h"
namespace ramen {
// Index of an entry in the cache table: its GPU slot.
inline std::size_t npcMeshCacheSlot(const NpcMeshCacheEntry& entry) {
 return static_cast<std::size_t>(&entry-npcMeshCache().entries.data());
}
struct NpcResidentMesh {
 Model model;
 bool tagSafe{true};
};
inline NpcResidentMesh npcResidentMesh(const NpcMeshCacheEntry& entry) {
 NpcResidentMesh out;
 out.model.parts.reserve(entry.model.parts.size());
 static const std::vector<std::uint8_t> noWeights;
 const bool rotated=(entry.key.facing!=0.f);
 const float c=rotated?std::cos(entry.key.facing):1.f, s=rotated?std::sin(entry.key.facing):0.f;
 for(std::size_t i=0;i<entry.model.parts.size();i++) {
  ModelPart part=detail::npcMeshPosePartCS(entry.model.parts[i],noWeights,0.f,0.f,0.f,c,s,rotated);
  const auto& weights=(i<entry.bobWeights.size()) ? entry.bobWeights[i] : noWeights;
  for(std::size_t k=0;k<part.mesh.vertices.size();k++) {
   auto& v=part.mesh.vertices[k];
   const bool bobs=k<weights.size() && weights[k]!=0;
   if(bobs) {
    if(!(v.shade>=0.f && v.shade<=1.f)) out.tagSafe=false;
    v.shade=actorShade(v.shade,1);
   } else if(!(v.shade>-1.f)) out.tagSafe=false;
  }
  out.model.parts.push_back(std::move(part));
 }
 return out;
}
// C++ mirror of the lit vertex shader's tag transform (gfx.h) for an
// NPC draw: actor = (x, z, bob), facing = (0, 0). The returned vertex
// carries the decoded shade, so it compares directly with the CPU
// pose. The host test pins this against poseNpcModel.
inline MeshVertex npcResidentShaderVertex(const MeshVertex& v,float x,float z,float bob) {
 MeshVertex out=v;
 int tag=0;
 if(v.shade<=-1.f) { tag=static_cast<int>(-v.shade-1.f)/2+1; out.shade=-v.shade-static_cast<float>(2*tag-1); }
 out.x+=x; out.z+=z;
 if(tag==1) out.y+=bob;
 return out;
}
} // namespace ramen

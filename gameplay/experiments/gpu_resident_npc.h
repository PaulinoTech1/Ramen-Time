// EXPERIMENTAL PROTOTYPE. Operation Mathematical Advantage, Phase 1.
//
// GPU-resident NPC geometry/animation: design plus isolated experiment.
// This header is NOT included by any production file, is NOT wired into
// native.cpp or gfx.h, and changes no production code path. It exists
// only so the Phase 1 host suite (tests/mathadv_phase1_tests.cpp) can
// verify the design's math against the live builders and caches. Delete
// this directory and the suite to remove the experiment entirely.
//
// What it contains:
//  1. The tag scheme that maps the NPC pose onto the EXISTING shader
//     tag block in gfx.h (no shader change): bob weight 1 -> tag 1,
//     bob weight 0 -> tag 7. Tag 7 is the load-bearing discovery:
//     the current shader rotates tag >= 3, bobs only tags 1/5/6, and
//     swings only tags 3-6, so tag 7 already means "rotate, no bob,
//     no swing", which is exactly the planted-vertex behavior. The
//     naive 0/1 mapping is WRONG (tag 0 does not rotate) and the
//     suite pins that failure.
//  2. A CPU mirror of the shader pose block, transcribed line by line
//     from gfx.h, so the suite can prove the shader-side pose
//     reproduces the CPU pose (poseNpcModel / posePedestrianModel)
//     within a measured float tolerance. The mirror is a
//     transcription, not the shader: GLSL execution on the device is
//     device-owed, and the report says so.
//  3. A skeletal (two-joint blend) mirror, implemented to show it
//     collapses to the rigid result for this pose family (binary
//     weights, one transform per vertex) at strictly higher
//     arithmetic cost. Skeletal skinning is NOT recommended.
//  4. A slot-table prototype: N GPU slots keyed by the exact NPC mesh
//     key, FIFO eviction mirroring npcMeshCache, upload-byte and
//     command accounting. It issues no GL calls; it simulates the
//     upload/command consequences of the resident design so the
//     suite can benchmark current vs resident on the Phase 0
//     fixtures. GPU time is unmeasured by this prototype and is
//     never claimed from it.
//
// Design authority: docs/validation/mathadv-phase1-design.md.
// Baseline: docs/validation/mathadv-phase0-baseline.md (Phase 0).
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "gameplay/actor_pose.h"
#include "gameplay/mesh.h"
#include "gameplay/npc_mesh_cache.h"
#include "gameplay/visuals.h"
namespace ramen {
namespace experiment {
// The shader tag block (gfx.h, RESIDENT_ACTORS vertex body) decodes
// a tag t >= 1 from shade = -(2t-1)-shade, rotates tags 1 and >= 3,
// applies swing offsets only to tags 3-6, bobs only tags 1/5/6, and
// offsets only tag 2 by facing. Tag 7 therefore rotates and
// translates with no bob and no swing. Tag 0 translates only and
// must never carry a rotating vertex.
inline constexpr int kResidentTagBobbing = 1;
inline constexpr int kResidentTagPlanted = 7;
// Bob weight (0 or 1, from npcMeshBobWeights) to shader tag.
inline int residentTagForWeight(std::uint8_t weight) {
  return weight != 0 ? kResidentTagBobbing : kResidentTagPlanted;
}
// The encoded shade a resident upload would carry for one vertex:
// the existing actorShade encoding, with the NPC tag scheme.
inline float residentShade(float shade, std::uint8_t weight) {
  return actorShade(shade, residentTagForWeight(weight));
}
// One vertex after the shader pose block: position, normal, and the
// decoded material shade the lighting math uses. Transcribed from
// the RESIDENT_ACTORS block in gfx.h (tag decode, swing, rotation,
// translation, bob, egg offset), in the same order, in float
// arithmetic. actorX/actorZ are the figure translation (the actor
// uniform's x/y), actorBob is the bob uniform (actor.z), facingX /
// facingZ are the facing uniform (sin/cos of the facing angle).
struct ResidentPosedVertex {
  float x{}, y{}, z{};
  float nx{}, ny{}, nz{};
  float materialShade{};
};
inline ResidentPosedVertex residentShaderPose(const LitVertex& v, float actorX, float actorZ,
                                              float actorBob, float facingX, float facingZ) {
  int tag = 0;
  float materialShade = v.shade;
  if (v.shade <= -1.f) {
    tag = static_cast<int>(-v.shade - 1.f) / 2 + 1;
    materialShade = -v.shade - static_cast<float>(2 * tag - 1);
  }
  float px = v.x, py = v.y, pz = v.z;
  float nx = v.nx, ny = v.ny, nz = v.nz;
  if (tag == 3) {
    pz += 4.f * actorBob;
  } else if (tag == 4) {
    pz -= 4.f * actorBob;
  } else if (tag == 5) {
    pz -= 3.f * actorBob;
  } else if (tag == 6) {
    pz += 3.f * actorBob;
  }
  if (tag == 1 || tag >= 3) {
    const float fl = std::sqrt(facingX * facingX + facingZ * facingZ);
    if (fl > 0.001f) {
      const float c = facingZ / fl, s = facingX / fl;
      const float rx = px * c + pz * s, rz = -px * s + pz * c;
      px = rx;
      pz = rz;
      const float nrx = nx * c + nz * s, nrz = -nx * s + nz * c;
      nx = nrx;
      nz = nrz;
    }
  }
  px += actorX;
  pz += actorZ;
  if (tag == 1 || tag == 5 || tag == 6) py += actorBob;
  if (tag == 2) {
    px += facingX * 0.6f;
    pz += facingZ * 0.6f;
  }
  return ResidentPosedVertex{px, py, pz, nx, ny, nz, materialShade};
}
// Skeletal form of the same pose: p = w * T_bob(p) + (1-w) *
// T_planted(p), where both transforms are the rigid Y-rotation plus
// translation and only T_bob adds the bob. For the NPC pose family
// w is 0 or 1, so the blend collapses to one rigid transform; this
// mirror exists to prove that collapse and to count the wasted
// arithmetic, not as a proposed implementation.
inline ResidentPosedVertex residentSkeletalPose(const LitVertex& v, float weight, float actorX,
                                                 float actorZ, float actorBob, float facingX,
                                                 float facingZ) {
  const float fl = std::sqrt(facingX * facingX + facingZ * facingZ);
  const float c = fl > 0.001f ? facingZ / fl : 1.f;
  const float s = fl > 0.001f ? facingX / fl : 0.f;
  const float rx = v.x * c + v.z * s, rz = -v.x * s + v.z * c;
  const float nrx = v.nx * c + v.nz * s, nrz = -v.nx * s + v.nz * c;
  const float plantedX = rx + actorX, plantedZ = rz + actorZ;
  const float bobbedY = v.y + actorBob;
  const float w = weight;
  return ResidentPosedVertex{plantedX, w * bobbedY + (1.f - w) * v.y, plantedZ, nrx, v.ny, nrz,
                             v.shade};
}
// One resident slot: the exact NPC mesh key it holds, the vertex
// count of the uploaded look, and the insertion sequence for FIFO
// eviction. Identity is key equality, exactly like npcMeshCache;
// there is no separate revision because the key IS the revision for
// a look (a look change is a different key).
struct ResidentSlot {
  bool valid{};
  NpcMeshKey key{};
  std::size_t verts{};
  unsigned long long sequence{};
};
struct ResidentSlotStats {
  unsigned long long draws{};
  unsigned long long uploads{};
  unsigned long long uploadBytes{};
  unsigned long long evictions{};
  unsigned long long residentVerts{};
};
// Slot-table prototype: capacity slots, FIFO eviction mirroring the
// CPU cache discipline (same insert order gives the same eviction).
// draw() returns the upload bytes the call would issue (verts * 60
// on a miss, 0 on a hit) and always counts one command. No GL calls.
class ResidentSlotTable {
 public:
  explicit ResidentSlotTable(std::size_t capacity) : slots_(capacity) {}
  std::size_t draw(const NpcMeshKey& key, std::size_t verts) {
    ++stats_.draws;
    for (auto& s : slots_) {
      if (s.valid && s.key == key) return 0;
    }
    const std::size_t bytes = verts * kNpcMeshUploadBytesPerVertex;
    ++stats_.uploads;
    stats_.uploadBytes += bytes;
    for (auto& s : slots_) {
      if (!s.valid) {
        s.valid = true;
        s.key = key;
        s.verts = verts;
        s.sequence = ++sequence_;
        stats_.residentVerts += verts;
        return bytes;
      }
    }
    std::size_t victim = 0;
    for (std::size_t i = 1; i < slots_.size(); i++)
      if (slots_[i].sequence < slots_[victim].sequence) victim = i;
    stats_.residentVerts -= slots_[victim].verts;
    ++stats_.evictions;
    auto& s = slots_[victim];
    s.key = key;
    s.verts = verts;
    s.sequence = ++sequence_;
    stats_.residentVerts += verts;
    return bytes;
  }
  const ResidentSlotStats& stats() const { return stats_; }
  std::size_t residentBytes() const { return stats_.residentVerts * kNpcMeshUploadBytesPerVertex; }
  std::size_t size() const {
    std::size_t n = 0;
    for (const auto& s : slots_)
      if (s.valid) ++n;
    return n;
  }

 private:
  std::vector<ResidentSlot> slots_;
  unsigned long long sequence_{};
  ResidentSlotStats stats_{};
};
}  // namespace experiment
}  // namespace ramen

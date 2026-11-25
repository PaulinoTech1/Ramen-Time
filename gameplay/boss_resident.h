#pragma once
// Renderer R4 (bossresident): the Golden Chicken as a GPU-resident model.
//
// The fight used to rebuild the whole chicken every frame
// (buildTransitionChickenModel: ~3,600 vertices, ~215 KB uploaded per frame)
// because its position, facing, height, wing flap, legs, hit flash and
// Phase 2 flames move every tick. Everything else about the model depends
// only on a small visual state: the rendered phase, the wind-up (Telegraph,
// or the cutscene's raised wings) and enrage. So the renderer builds the
// model ONCE per visual state, at the origin facing +z with tick 0 and no
// flash (the canonical build), tags each part with how it moves, keeps it in
// a GPU cache slot, and the vertex shader (gfx.h RESIDENT_BOSS) applies the
// per-frame pose from a few uniforms. The model builders (models.h) are not
// changed: this header only reads the part layout they document.
//
// The decomposition is self-checked before it is trusted: the first time a
// visual state is drawn, the renderer also builds the real model for that
// frame and requires bossResidentMatches() (the canonical model posed by the
// CPU twin of the shader equals the real build within float tolerance).
// A state that fails (for example after a future change to the builders'
// part layout) is drawn by the previous per-frame path from then on.
//
// Tags (encoded in vertex shade with actorShade, like the player tags):
//   7  rigid part, hit flash applies        8  rigid part, never flashed
//   9  outer wing: rigid + flap, flashed    10 leg: leg lift instead of body lift, flashed
//   11..16 Phase 2 flame cluster 0..5: local sway/bob delta, flame lift, never flashed
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include "actor_pose.h"
#include "models.h"
namespace ramen {
inline constexpr int kBossTagRigid = 7, kBossTagRigidPlain = 8, kBossTagFlap = 9, kBossTagLeg = 10, kBossTagFlame = 11;
// The visual state a resident model is built for. index() is 0..11.
struct BossResidentKey {
  int phase = 1; // rendered phase, 1..3
  bool windup = false;
  bool enraged = false;
  int index() const { return (phase - 1) * 4 + (windup ? 2 : 0) + (enraged ? 1 : 0); }
  bool operator==(const BossResidentKey &o) const { return phase == o.phase && windup == o.windup && enraged == o.enraged; }
};
inline constexpr int kBossResidentKeys = 12;
// The resident path covers the three sculpted phases without the orbiting
// self-stun stars (world-space boxes on the tick); anything else draws the
// previous per-frame way.
inline bool bossResidentEligible(const GoldenChicken &boss, int renderPhase) {
  return renderPhase >= 1 && renderPhase <= 3 && !boss.selfStunned;
}
inline BossResidentKey bossResidentKey(const GoldenChicken &boss, int renderPhase, bool wingsRaised) {
  BossResidentKey k;
  k.phase = renderPhase;
  k.windup = wingsRaised || boss.state == BossState::Telegraph;
  k.enraged = boss.enraged;
  return k;
}
// The part layout of buildAnime{Golden,Phoenix,Poltriumph}Model with no
// health bar and no stars: 16 parts (Phases 1 and 3) or 22 (Phase 2), plus
// the enrage hackle last. Any other count means a different builder answered
// (the legacy fallback) and the resident path is not used.
inline std::size_t bossResidentPartCount(int phase, bool enraged) {
  return (phase == 2 ? 22u : 16u) + (enraged ? 1u : 0u);
}
inline int bossPartTag(int phase, std::size_t part) {
  if (phase == 2) {
    if (part < 6) return kBossTagFlame + int(part); // flame clusters
    part -= 6;                                     // the rest follows the Phase 1 order
  }
  switch (part) {
    case 3: case 4: return kBossTagRigidPlain;     // eyes: never flash-mixed
    case 9: case 10: return phase == 3 ? kBossTagRigid : kBossTagFlap; // outer wings (Poltriumph does not flap)
    case 14: case 15: return kBossTagLeg;          // legs and feet
    case 16: return kBossTagRigidPlain;            // enrage hackle: not flash-mixed
    default: return kBossTagRigid;
  }
}
// The canonical boss: the real one at the origin, grounded, facing +z.
inline GoldenChicken bossCanonical(const GoldenChicken &boss) {
  GoldenChicken c = boss;
  c.x = 0.f;
  c.z = 0.f;
  c.height = 0.f;
  c.directionX = 0.f;
  c.directionZ = 1.f;
  return c;
}
inline Model bossCanonicalModel(const GoldenChicken &boss, int targetHealth, int maxHealth, int renderPhase, bool wingsRaised) {
  return buildTransitionChickenModel(bossCanonical(boss), targetHealth, 0, 0.f, maxHealth, renderPhase, wingsRaised, 0.f);
}
// The canonical model with each vertex's shade carrying its part's tag.
inline Model bossTaggedModel(Model m, int phase) {
  for (std::size_t p = 0; p < m.parts.size(); p++)
    for (auto &v : m.parts[p].mesh.vertices)
      v.shade = actorShade(v.shade, bossPartTag(phase, p));
  return m;
}
// The per-frame pose, laid out exactly as the shader's uniforms:
// a = (world x, world z, cos yaw, sin yaw), b = (body lift, outer-wing flap,
// leg lift, hit flash), c.x = flame lift, flame[f] = (sway x, bob y, sway z)
// relative to the canonical tick-0 build, in local space.
struct BossPose {
  std::array<float, 4> a{}, b{}, c{};
  std::array<float, 18> flame{};
};
inline BossPose bossResidentPose(const GoldenChicken &boss, int ticks, float hitFlash, float yOffset, int renderPhase) {
  BossPose p;
  // Facing: the builders' contract (yaw from the direction, +z when degenerate).
  float dx = boss.directionX, dz = boss.directionZ;
  if (!std::isfinite(dx) || !std::isfinite(dz)) { dx = 0.f; dz = 1.f; }
  const float dLen = std::sqrt(dx * dx + dz * dz);
  if (dLen < 1e-4f) { dx = 0.f; dz = 1.f; } else { dx /= dLen; dz /= dLen; }
  const float yaw = std::atan2(dx, dz);
  const float h = boss.height;
  p.a = {boss.x, boss.z, std::cos(yaw), std::sin(yaw)};
  const float flap = renderPhase == 3 ? 0.f : std::sin(static_cast<float>(ticks % 120) * .55f) * (h > .1f ? .4f : .05f);
  if (!std::isfinite(hitFlash)) hitFlash = 0.f;
  p.b = {h + yOffset, flap, std::max(0.f, h - .22f) + yOffset, std::clamp(hitFlash, 0.f, 1.f)};
  p.c = {yOffset, 0.f, 0.f, 0.f};
  if (renderPhase == 2)
    for (int f = 0; f < 6; f++) {
      float sx = 0.f, sz = 0.f, sx0 = 0.f, sz0 = 0.f;
      phoenixFlameSway(f, ticks, sx, sz);
      phoenixFlameSway(f, 0, sx0, sz0);
      p.flame[std::size_t(f) * 3] = sx - sx0;
      p.flame[std::size_t(f) * 3 + 1] = phoenixFlameBaseY(f, ticks) - phoenixFlameBaseY(f, 0);
      p.flame[std::size_t(f) * 3 + 2] = sz - sz0;
    }
  return p;
}
// CPU twin of the gfx.h RESIDENT_BOSS branch: one tagged canonical vertex
// and its part colour, posed. Keep in step with the shader.
inline void bossPoseVertex(const BossPose &p, const MeshVertex &in, float rgb[3], MeshVertex &out) {
  out = in;
  int tag = 0;
  float shade = in.shade;
  if (shade <= -1.f) { tag = int(-shade - 1.f) / 2 + 1; shade = -shade - float(2 * tag - 1); }
  out.shade = shade;
  float x = in.x, y = in.y, z = in.z;
  if (tag >= kBossTagFlame) {
    const auto f = std::size_t(tag - kBossTagFlame) * 3;
    x += p.flame[f]; y += p.flame[f + 1]; z += p.flame[f + 2];
  }
  if (tag == kBossTagFlap) y += p.b[1];
  const float c = p.a[2], s = p.a[3];
  out.x = x * c + z * s + p.a[0];
  out.z = -x * s + z * c + p.a[1];
  out.y = y + (tag == kBossTagLeg ? p.b[2] : tag >= kBossTagFlame ? p.c[0] : p.b[0]);
  out.nx = in.nx * c + in.nz * s;
  out.nz = -in.nx * s + in.nz * c;
  if (tag == kBossTagRigid || tag == kBossTagFlap || tag == kBossTagLeg)
    for (int i = 0; i < 3; i++) rgb[i] = std::min(1.f, rgb[i] + p.b[3] * (1.f - rgb[i]) * .8f);
}
// True when the tagged canonical model, posed by the CPU twin, reproduces the
// real build part for part and vertex for vertex: positions and normals within
// `tolerance`, colours within 1e-4, material and texture fields equal.
inline bool bossResidentMatches(const Model &real, const Model &tagged, const BossPose &pose, float tolerance = 2e-4f) {
  if (real.parts.size() != tagged.parts.size()) return false;
  for (std::size_t p = 0; p < real.parts.size(); p++) {
    const auto &rp = real.parts[p];
    const auto &tp = tagged.parts[p];
    if (rp.mesh.vertices.size() != tp.mesh.vertices.size()) return false;
    if (rp.textureSlot != tp.textureSlot || rp.roughness != tp.roughness || rp.metalness != tp.metalness) return false;
    for (std::size_t i = 0; i < rp.mesh.vertices.size(); i++) {
      float rgb[3] = {tp.r, tp.g, tp.b};
      MeshVertex v;
      bossPoseVertex(pose, tp.mesh.vertices[i], rgb, v);
      const auto &r = rp.mesh.vertices[i];
      const float d[6] = {v.x - r.x, v.y - r.y, v.z - r.z, v.nx - r.nx, v.ny - r.ny, v.nz - r.nz};
      for (float e : d) if (!(std::fabs(e) <= tolerance)) return false;
      if (v.shade != r.shade || v.u != r.u || v.v != r.v) return false;
      if (!(std::fabs(rgb[0] - rp.r) <= 1e-4f && std::fabs(rgb[1] - rp.g) <= 1e-4f && std::fabs(rgb[2] - rp.b) <= 1e-4f)) return false;
    }
  }
  return true;
}
} // namespace ramen

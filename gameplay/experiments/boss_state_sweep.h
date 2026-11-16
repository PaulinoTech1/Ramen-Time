// EXPERIMENTAL PROTOTYPE. Operation Mathematical Advantage, Phase 1
// follow-on: the boss state-sweep probe.
//
// This header is NOT included by any production file, is NOT wired
// into native.cpp or gfx.h, and changes no production code path. It
// exists only so the boss-sweep host suite
// (tests/mathadv_boss_sweep_tests.cpp) can classify, per boss and
// per fight state, exactly how the live boss builders depend on
// ticks, height, facing, hit flash, and boss state, and can verify
// the slot-key design that would let boss models live in GPU slots
// on the Phase 1 pattern. Delete this file and the suite to remove
// the experiment entirely.
//
// What it contains:
//  1. Per-part motion classification: given the same part built at
//     two ticks, decide whether it is static, a pure translation
//     (Y-only, XZ-only, or full XYZ), or a non-translation
//     (deformation, scale, or in-part rotation). Pure translations
//     are representable by per-draw uniforms with zero shader
//     change; non-translations are not.
//  2. Per-part height classification: given the same part built
//     at heights 0, h1, and h2 (h1/h2 chosen per boss, below the
//     anime/legacy selection boundary), decide whether it rides
//     height (+h), stays fixed, follows the leg rule
//     max(0, h-0.22), or does something else (the Golden wings
//     couple height to the flap amplitude and are classified
//     explicitly by the suite).
//  3. The hit-flash quantization: the draw sites compute hitFlash
//     as a 10-tick linear decay, so exactly 11 distinct values ever
//     occur at runtime (0.0, 0.1, ..., 1.0). The key carries the
//     flash step, which is exact, not approximate.
//  4. The proposed slot-key type (BossCacheKey) and the draw-split
//     vocabulary (BossUniformDriver): the design the suite verifies
//     and the report tabulates per boss. The key covers phase /
//     stage, telegraph, execute, enrage, self-stun, health-bar
//     presence, and flash step. Position, facing, height, ticks,
//     attack choice, and mechanic fields are NOT key fields: the
//     first three ride uniforms, ticks drive only the classified
//     moving parts, and the rest provably do not affect the model
//     (the suite's input-surface section proves it per boss).
//
// Design authority: docs/validation/mathadv-boss-sweep.md.
// Baseline: docs/validation/mathadv-phase0-baseline.md (Phase 0).
// Predecessor: docs/validation/mathadv-phase1-design.md (Phase 1),
// whose default-state probe this sweep extends across all states.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "gameplay/mesh.h"
namespace ramen {
namespace experiment {
// How one part moves between two builds of the same boss at the
// same state but different ticks.
enum class BossMotionKind {
  Static,         // bit-identical vertices and normals
  TranslateY,     // every vertex shifts by the same (0, dy, 0)
  TranslateXZ,    // every vertex shifts by the same (dx, 0, dz)
  TranslateXYZ,   // every vertex shifts by the same (dx, dy, dz)
  NonTranslation  // vertex deltas differ within the part (scale,
                  // deformation, or in-part rotation); no uniform
                  // reproduces it
};
struct BossPartMotion {
  BossMotionKind kind = BossMotionKind::Static;
  float dx = 0.f, dy = 0.f, dz = 0.f;  // the common delta, when translated
  float maxResidual = 0.f;             // worst per-vertex deviation from the common delta
};
// Classify the motion of one part between two builds. The two
// meshes must have the same vertex count (the suite requires part
// layout stability separately). Translation equality uses a 1e-5
// bound: the builders compute part centers in float, so the
// per-vertex deltas of a rigid translation agree to ulps, not
// always to the last bit. The Static verdict is bit-exact: the
// builders are pure functions, so a tick-free part reproduces
// bit-identically.
inline BossPartMotion classifyPartMotion(const Mesh& a, const Mesh& b) {
  BossPartMotion out;
  if (a.vertices.size() != b.vertices.size() || a.vertices.empty()) {
    out.kind = BossMotionKind::NonTranslation;
    return out;
  }
  bool identical = true;
  for (std::size_t i = 0; i < a.vertices.size(); i++) {
    const auto& va = a.vertices[i];
    const auto& vb = b.vertices[i];
    if (va.x != vb.x || va.y != vb.y || va.z != vb.z || va.nx != vb.nx || va.ny != vb.ny ||
        va.nz != vb.nz || va.shade != vb.shade || va.u != vb.u || va.v != vb.v) {
      identical = false;
      break;
    }
  }
  if (identical) return out;
  const float dx = b.vertices[0].x - a.vertices[0].x;
  const float dy = b.vertices[0].y - a.vertices[0].y;
  const float dz = b.vertices[0].z - a.vertices[0].z;
  float worst = 0.f;
  bool normalsSame = true;
  for (std::size_t i = 0; i < a.vertices.size(); i++) {
    const auto& va = a.vertices[i];
    const auto& vb = b.vertices[i];
    const float rx = (vb.x - va.x) - dx;
    const float ry = (vb.y - va.y) - dy;
    const float rz = (vb.z - va.z) - dz;
    worst = std::max(worst, std::max(std::fabs(rx), std::max(std::fabs(ry), std::fabs(rz))));
    if (va.nx != vb.nx || va.ny != vb.ny || va.nz != vb.nz) normalsSame = false;
  }
  out.dx = dx;
  out.dy = dy;
  out.dz = dz;
  out.maxResidual = worst;
  if (worst > 1e-5f || !normalsSame) {
    out.kind = BossMotionKind::NonTranslation;
    return out;
  }
  const bool xMoves = std::fabs(dx) > 1e-5f;
  const bool yMoves = std::fabs(dy) > 1e-5f;
  const bool zMoves = std::fabs(dz) > 1e-5f;
  if (yMoves && !xMoves && !zMoves) {
    out.kind = BossMotionKind::TranslateY;
  } else if (!yMoves && (xMoves || zMoves)) {
    out.kind = BossMotionKind::TranslateXZ;
  } else {
    out.kind = BossMotionKind::TranslateXYZ;
  }
  return out;
}
// How one part responds to boss height. The builders place most
// parts at baseY + h, but legs and ground props break the rule in
// exactly two ways, both classified here. The probe heights are
// parameters because the anime/legacy selection boundary differs
// per boss (the suite probes each variant below its boundary):
// h0 is always 0, h1 and h2 are the two probed heights with
// 0 < h1 < h2. LegResponse needs h2 above the 0.22 knee to
// distinguish it from Fixed.
enum class BossHeightKind {
  RidesHeight,  // delta == (0, h, 0) at every probed height
  Fixed,        // bit-identical at every probed height
  LegResponse,  // delta == (0, max(0, h - 0.22), 0): the Golden /
                // Susano leg rule (legs stand on the floor while
                // grounded and dangle while airborne)
  Other         // any other response (the Golden wings: height
                // also switches the flap amplitude)
};
inline BossHeightKind classifyPartHeight(const Mesh& m0, const Mesh& m1, const Mesh& m2, float h1,
                                         float h2) {
  if (m0.vertices.size() != m1.vertices.size() || m0.vertices.size() != m2.vertices.size() ||
      m0.vertices.empty())
    return BossHeightKind::Other;
  auto deltaY = [](const Mesh& a, const Mesh& b, bool& uniform) {
    uniform = true;
    const float dy = b.vertices[0].y - a.vertices[0].y;
    for (std::size_t i = 0; i < a.vertices.size(); i++) {
      const auto& va = a.vertices[i];
      const auto& vb = b.vertices[i];
      if (vb.x != va.x || vb.z != va.z || vb.nx != va.nx || vb.ny != va.ny || vb.nz != va.nz ||
          std::fabs((vb.y - va.y) - dy) > 1e-5f) {
        uniform = false;
        return 0.f;
      }
    }
    return dy;
  };
  bool u1 = false, u2 = false;
  const float d1 = deltaY(m0, m1, u1);
  const float d2 = deltaY(m0, m2, u2);
  if (!u1 || !u2) return BossHeightKind::Other;
  if (std::fabs(d1) <= 1e-5f && std::fabs(d2) <= 1e-5f) return BossHeightKind::Fixed;
  if (std::fabs(d1 - h1) <= 1e-5f && std::fabs(d2 - h2) <= 1e-5f)
    return BossHeightKind::RidesHeight;
  const float leg1 = std::max(0.f, h1 - 0.22f);
  const float leg2 = std::max(0.f, h2 - 0.22f);
  if (std::fabs(d1 - leg1) <= 1e-5f && std::fabs(d2 - leg2) <= 1e-5f)
    return BossHeightKind::LegResponse;
  return BossHeightKind::Other;
}
// Hit-flash quantization. Both draw sites (native.cpp opening
// fight and regional fight) compute hitFlash = 1 - k/10 for
// k = 0..9 over the 10 ticks after a hit, else 0. Eleven distinct
// values ever occur. The step is the key field; it is exact.
inline int bossFlashStep(float hitFlash) {
  if (!std::isfinite(hitFlash)) return 0;
  const int step = static_cast<int>(std::floor(hitFlash * 10.f + 0.5f));
  return step < 0 ? 0 : (step > 10 ? 10 : step);
}
inline float bossFlashValue(int step) {
  if (step < 0) step = 0;
  if (step > 10) step = 10;
  return static_cast<float>(step) / 10.f;
}
// The proposed slot key for one boss model. A cached slot holds
// the STATIC CORE of the model (all parts that never move with
// ticks, minus the Golden health bar, which is its own draw).
// The key covers every input that changes the core: boss identity,
// phase/stage, telegraph pose, execute pose (Bellringer rings
// only, and the rings are not core parts), enrage colors, the
// self-stun part set, health-bar presence, and the flash step.
// The slot-content fields are boss, phase, telegraph, execute,
// enraged, and flashStep: they select which static core a slot
// holds. selfStunned and barPresent do NOT change the core (the
// suite proves it); they select additional draw-list entries
// (star parts, bar parts) alongside the slotted core, so they
// ride the same struct as draw-configuration fields.
// Position, facing, and height ride uniforms and are not key
// fields; ticks, attack, and mechanic fields do not affect the
// core (proven by the suite). Bosses that do not read a field
// leave it at its default; the suite verifies per boss which
// fields matter.
struct BossCacheKey {
  std::uint8_t boss = 0;       // BossId 0..18 (boss_registry.h order)
  std::uint8_t phase = 0;      // Golden phase 1..3, Susano stage 1..5, else 0
  bool telegraph = false;      // state == Telegraph (wind-up / head-dip / pupil)
  bool execute = false;        // state == Execute (Bellringer only)
  bool enraged = false;        // Golden / Susano color + hackle changes
  bool selfStunned = false;    // Golden star parts present
  bool barPresent = false;     // Golden health bar drawn (opening fight only)
  std::uint8_t flashStep = 0;  // 0..10, see bossFlashStep
  bool operator==(const BossCacheKey& o) const {
    return boss == o.boss && phase == o.phase && telegraph == o.telegraph && execute == o.execute &&
           enraged == o.enraged && selfStunned == o.selfStunned && barPresent == o.barPresent &&
           flashStep == o.flashStep;
  }
  bool operator!=(const BossCacheKey& o) const { return !(*this == o); }
};
// What drives one dynamic (non-core) draw in the resident design.
// Every driver below is expressible with the EXISTING shader tag
// block and per-draw uniforms (actor vec3 + facing vec2) except
// StreamRebuild, which keeps the part on the current CPU path.
enum class BossUniformDriver {
  HeightBob,      // tag 1, actor.z = h (whole-figure height; the core itself)
  FlapBob,        // tag 1, actor.z = h + flap (Golden wings)
  LegHeight,      // tag 1, actor.z = max(0, h - 0.22) (Golden / Susano legs)
  TranslateXZ,    // tag 7, actor.xy = orbit center (orbiting shards / stars)
  TranslateXYZ,   // tag 1, actor.xy = orbit center, actor.z = height
                  // plus bob (Glassbeak shards: h + bob; Golden
                  // flames: bob only, flames do not ride height).
                  // Facing (0,0) disables rotation.
  TranslateX,     // tag 7, actor.x = scroll offset (Broker ticker segments)
  StreamRebuild   // no uniform reproduces it: the part mesh itself
                  // changes (Bellringer pulse rings, Truffle aroma
                  // rings: radius changes). Rebuilt per frame on the
                  // stream path, as today, but only for these parts.
};
// One row of a boss's draw-split design: a set of part indices
// drawn together under one driver. The suite verifies the part
// sets; the report tabulates them per boss.
struct BossDrawSplit {
  std::vector<std::size_t> coreParts;      // resident slot, HeightBob driver
  std::vector<std::size_t> dynamicParts;   // split draws, see driver per part
};
}  // namespace experiment
}  // namespace ramen

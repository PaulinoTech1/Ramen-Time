// EXPERIMENTAL PROTOTYPE. Operation Mathematical Advantage, Phase 6 research track.
//
// Six hypotheses, investigated as hypotheses only. This header is NOT
// included by any production file, is NOT wired into native.cpp, gfx.h,
// or any renderer, and changes no production code path. It exists only
// so the Phase 6 host suite (tests/mathadv_phase6_tests.cpp) can test
// the directive's hypotheses against the live builders and the measured
// formats. Delete this file and the suite to remove the track entirely.
//
// Contents (one group per hypothesis; the report is the authority):
//  A. Dual-quaternion vs affine Y-rotation: the dual quaternion for the
//     exact NPC/boss pose family (one Y rotation + translation), the
//     affine mirror of the shader pose, and op counts counted from the
//     implementations below.
//  B. Vertex quantization: quantizers/dequantizers for positions,
//     octahedral and byte normals, half UVs, packed colors, the
//     tag-encoded shade, and packed material, plus the proposed compact
//     layout. Error bounds are measured by the suite over the real cast.
//  C. Hierarchical visibility: an AABB visibility test using the game's
//     exact projection equations. The projection is affine (no
//     perspective divide), so corner projection is exact. The suite
//     applies it to the real scene bounds and the real figure positions.
//  D. Lighting bases: the current 3-step band mirror, the real SH basis
//     (l <= 2), and a trilinear ambient-probe interpolator, with op
//     counts counted from the implementations and from the gfx.h text.
//     The suite fits SH to the band function and measures the error.
//  E. Analytic representations: no code here. The candidates are counted
//     by the suite from the live builders (telegraphRing, rainBatch) and
//     the SDF-quad arithmetic is done in the suite.
//  F. Precomputation: no code here. The suite measures shadowFit
//     stability and the static depth share from the live builders.
//
// Design authority: docs/validation/mathadv-phase6-research.md.
// Baselines: docs/validation/mathadv-phase0-baseline.md,
// docs/validation/mathadv-phase1-design.md, docs/validation/mathadv-boss-sweep.md.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "gameplay/camera.h"
namespace ramen {
namespace experiment {
struct P6Vec3 {
  float x{}, y{}, z{};
};
// mul/add/special counts, counted from the implementation they label.
// special = rsqrt/div/pow/trig: operations whose cost is not one ALU op.
struct P6OpCount {
  int mul{}, add{}, special{};
};

// ---- A. Dual quaternion vs affine Y-rotation -----------------------
// The pose family is one Y rotation plus translation (NPC pose,
// boss translations; Phase 1 design, boss sweep). There is no second
// pose to blend: weights are binary and each vertex has one transform.
// The dual quaternion for rotation about +Y by `facing` plus
// translation (tx, 0, tz). Quaternion convention (w, x, y, z).
// Real part: rotation about +Y. Dual part: q_d = 0.5 * t * q_r with
// t = (0, tx, 0, tz), expanded symbolically (derivation in the report).
struct P6DualQuat {
  float rw{}, rx{}, ry{}, rz{}, dw{}, dx{}, dy{}, dz{};
};
inline P6DualQuat p6DualQuatFromYRotTrans(float facing, float tx, float tz) {
  const float half = facing * 0.5f;
  const float c = std::cos(half), s = std::sin(half);
  P6DualQuat q;
  q.rw = c;
  q.rx = 0.f;
  q.ry = s;
  q.rz = 0.f;
  q.dw = 0.f;
  q.dx = 0.5f * (tx * c - tz * s);
  q.dy = 0.f;
  q.dz = 0.5f * (tx * s + tz * c);
  return q;
}
// Rotation only (normals), cross-product form:
//   t = 2*cross(q.xyz, v)              9 mul, 3 add
//   v' = v + q.w*t + cross(q.xyz, t)   9 mul, 9 add
// Total: 18 mul, 12 add per rotated vector.
inline P6Vec3 p6DualQuatRotate(const P6DualQuat& q, P6Vec3 v) {
  const float tx = 2.f * (q.ry * v.z - q.rz * v.y);
  const float ty = 2.f * (q.rz * v.x - q.rx * v.z);
  const float tz = 2.f * (q.rx * v.y - q.ry * v.x);
  return {v.x + q.rw * tx + (q.ry * tz - q.rz * ty), v.y + q.rw * ty + (q.rz * tx - q.rx * tz),
          v.z + q.rw * tz + (q.rx * ty - q.ry * tx)};
}
// Translation extracted from the dual part: t = 2*(q_d x conj(q_r)).
// A per-draw constant; the suite verifies it recovers (tx, 0, tz).
inline P6Vec3 p6DualQuatTranslation(const P6DualQuat& q) {
  return {2.f * (q.dx * q.rw + q.dz * q.ry), 0.f, 2.f * (-q.dx * q.ry + q.dz * q.rw)};
}
// Full dual-quaternion pose: rotate, then add the translation (3 adds).
inline P6Vec3 p6DualQuatTransform(const P6DualQuat& q, P6Vec3 v) {
  const P6Vec3 r = p6DualQuatRotate(q, v);
  const P6Vec3 t = p6DualQuatTranslation(q);
  return {r.x + t.x, r.y + t.y, r.z + t.z};
}
// Affine mirror of the shader pose block (gfx.h RESIDENT_ACTORS, as
// transcribed in gpu_resident_npc.h): rotate about Y, translate.
//   x' = x*c + z*s; z' = -x*s + z*c; x' += tx; z' += tz.
// Position: 4 mul, 4 add. Normal (rotation only): 4 mul, 2 add.
inline P6Vec3 p6AffineRotateY(float c, float s, P6Vec3 v) {
  return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
}
inline P6Vec3 p6AffineYRotTrans(float c, float s, float tx, float tz, P6Vec3 v) {
  const P6Vec3 r = p6AffineRotateY(c, s, v);
  return {r.x + tx, r.y, r.z + tz};
}
// Op counts per vertex (position + normal), counted from the code above.
// Affine: pos 4 mul/4 add + normal 4 mul/2 add = 8 mul, 6 add (bob: +1 add).
// Dual quaternion: 2 rotations (18 mul/12 add each) + translation (3 add)
//   = 36 mul, 27 add.
// Dual-quaternion blend (nlerp of two DQs, then pose): blend 8 mul/16 add
//   + normalize 8 mul/7 add + 1 rsqrt + 8 mul scale = 24 mul/23 add/1
//   special, then the pose above. No blend exists in this game (Phase 1:
//   binary weights, one transform per vertex); the count shows what the
//   dual-quaternion use case would cost if it were needed.
// Uniforms: affine 5 floats (actor xyz + facing xy); dual quaternion 8.
inline constexpr P6OpCount kP6AffinePoseOps{8, 6, 0};
inline constexpr P6OpCount kP6DualQuatPoseOps{36, 27, 0};
inline constexpr P6OpCount kP6DualQuatBlendPoseOps{60, 50, 1};

// ---- B. Vertex quantization ----------------------------------------
// Position: 3 x uint16 over explicit per-model bounds. Error per
// component <= range/65535; the suite measures the max over the cast.
// Per-model bounds cost 6 floats of per-draw uniforms (min + scale);
// a single global bound costs none but coarsens the resolution.
struct P6QuantBounds {
  float minX{}, maxX{}, minY{}, maxY{}, minZ{}, maxZ{};
};
struct P6QuantPos16 {
  std::uint16_t x{}, y{}, z{};
};
inline std::uint16_t p6QuantU16(float v, float lo, float hi) {
  const float t = (v - lo) / (hi - lo);
  const float c = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
  return static_cast<std::uint16_t>(std::lround(c * 65535.f));
}
inline float p6DequantU16(std::uint16_t q, float lo, float hi) {
  return lo + (static_cast<float>(q) / 65535.f) * (hi - lo);
}
inline P6QuantPos16 p6QuantizePos16(P6Vec3 p, const P6QuantBounds& b) {
  return {p6QuantU16(p.x, b.minX, b.maxX), p6QuantU16(p.y, b.minY, b.maxY),
          p6QuantU16(p.z, b.minZ, b.maxZ)};
}
inline P6Vec3 p6DequantizePos16(P6QuantPos16 q, const P6QuantBounds& b) {
  return {p6DequantU16(q.x, b.minX, b.maxX), p6DequantU16(q.y, b.minY, b.maxY),
          p6DequantU16(q.z, b.minZ, b.maxZ)};
}
// Octahedral normals (Cigolle et al.): 2 components. Decode needs a
// normalize (3 mul, 2 add, 1 rsqrt) in the shader.
inline void p6OctEncodeUnit(P6Vec3 n, float& outX, float& outY) {
  const float inv = 1.f / (std::fabs(n.x) + std::fabs(n.y) + std::fabs(n.z));
  float px = n.x * inv, py = n.y * inv;
  if (n.z < 0.f) {
    const float tx = (1.f - std::fabs(py)) * (px >= 0.f ? 1.f : -1.f);
    const float ty = (1.f - std::fabs(px)) * (py >= 0.f ? 1.f : -1.f);
    px = tx;
    py = ty;
  }
  outX = px;
  outY = py;
}
struct P6OctNormal8 {
  std::int8_t x{}, y{};
};
struct P6OctNormal16 {
  std::int16_t x{}, y{};
};
inline P6OctNormal8 p6OctEncode8(P6Vec3 n) {
  float ex{}, ey{};
  p6OctEncodeUnit(n, ex, ey);
  return {static_cast<std::int8_t>(std::lround(ex * 127.f)),
          static_cast<std::int8_t>(std::lround(ey * 127.f))};
}
inline P6OctNormal16 p6OctEncode16(P6Vec3 n) {
  float ex{}, ey{};
  p6OctEncodeUnit(n, ex, ey);
  return {static_cast<std::int16_t>(std::lround(ex * 32767.f)),
          static_cast<std::int16_t>(std::lround(ey * 32767.f))};
}
inline P6Vec3 p6OctDecodeUnit(float ex, float ey) {
  P6Vec3 n{ex, ey, 1.f - std::fabs(ex) - std::fabs(ey)};
  if (n.z < 0.f) {
    const float tx = (1.f - std::fabs(n.y)) * (n.x >= 0.f ? 1.f : -1.f);
    const float ty = (1.f - std::fabs(n.x)) * (n.y >= 0.f ? 1.f : -1.f);
    n.x = tx;
    n.y = ty;
  }
  const float inv = 1.f / std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
  return {n.x * inv, n.y * inv, n.z * inv};
}
inline P6Vec3 p6OctDecode8(P6OctNormal8 q) {
  return p6OctDecodeUnit(static_cast<float>(q.x) / 127.f, static_cast<float>(q.y) / 127.f);
}
inline P6Vec3 p6OctDecode16(P6OctNormal16 q) {
  return p6OctDecodeUnit(static_cast<float>(q.x) / 32767.f, static_cast<float>(q.y) / 32767.f);
}
// Byte normals: 3 x int8, hardware-normalized decode (free in the
// vertex fetch on GLES 3; the shader renormalizes after rotation,
// which it already does for the tag block). No octahedral ALU.
struct P6ByteNormal {
  std::int8_t x{}, y{}, z{};
};
inline P6ByteNormal p6ByteEncodeNormal(P6Vec3 n) {
  return {static_cast<std::int8_t>(std::lround(n.x * 127.f)),
          static_cast<std::int8_t>(std::lround(n.y * 127.f)),
          static_cast<std::int8_t>(std::lround(n.z * 127.f))};
}
inline P6Vec3 p6ByteDecodeNormal(P6ByteNormal q) {
  P6Vec3 n{static_cast<float>(q.x) / 127.f, static_cast<float>(q.y) / 127.f,
           static_cast<float>(q.z) / 127.f};
  const float inv = 1.f / std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
  return {n.x * inv, n.y * inv, n.z * inv};
}
// Half-float UVs: IEEE 754 binary16 bit patterns. UVs live in [0,1]
// (the suite verifies the range over the cast). Hardware half decode
// is free in the vertex fetch on GLES 3.
inline std::uint16_t p6FloatToHalf(float f) {
  std::uint32_t bits = 0;
  std::memcpy(&bits, &f, sizeof(bits));
  const std::uint32_t sign = (bits >> 16) & 0x8000u;
  const std::uint32_t exp = (bits >> 23) & 0xffu;
  const std::uint32_t mant = bits & 0x7fffffu;
  if (exp == 0xffu) return static_cast<std::uint16_t>(sign | 0x7c00u | (mant ? 0x200u : 0u));
  const int e = static_cast<int>(exp) - 127 + 15;
  if (e >= 31) return static_cast<std::uint16_t>(sign | 0x7c00u);
  if (e <= 0) {
    if (e < -10) return static_cast<std::uint16_t>(sign);
    const std::uint32_t m = mant | 0x800000u;
    const int shift = 14 - e;
    std::uint32_t h = m >> static_cast<unsigned>(shift);
    if ((m >> static_cast<unsigned>(shift - 1)) & 1u) h += 1u;
    return static_cast<std::uint16_t>(sign | h);
  }
  // Round to nearest on the 13 dropped mantissa bits. The increment
  // can carry out of the mantissa into the exponent (e.g. values just
  // below 0.5 with an odd exponent field); propagate the carry
  // explicitly instead of OR-ing the rounded mantissa into the field,
  // which would silently round 0.4999... down to 0.25.
  std::uint32_t m = mant + 0x1000u;
  int e2 = e;
  if (m >= 0x800000u) {
    m = 0u;
    e2 += 1;
  }
  if (e2 >= 31) return static_cast<std::uint16_t>(sign | 0x7c00u);
  return static_cast<std::uint16_t>(sign | (static_cast<std::uint32_t>(e2) << 10) | (m >> 13));
}
inline float p6HalfToFloat(std::uint16_t h) {
  const std::uint32_t sign = (static_cast<std::uint32_t>(h) & 0x8000u) << 16;
  const std::uint32_t exp = (static_cast<std::uint32_t>(h) >> 10) & 0x1fu;
  const std::uint32_t mant = static_cast<std::uint32_t>(h) & 0x3ffu;
  std::uint32_t bits = 0;
  if (exp == 0u) {
    if (mant == 0u) {
      bits = sign;
    } else {
      std::uint32_t m = mant;
      int e = -14;
      while ((m & 0x400u) == 0u) {
        m <<= 1;
        --e;
      }
      m &= 0x3ffu;
      bits = sign | (static_cast<std::uint32_t>(e + 127) << 23) | (m << 13);
    }
  } else if (exp == 31u) {
    bits = sign | 0x7f800000u | (mant << 13);
  } else {
    bits = sign | ((exp + 112u) << 23) | (mant << 13);
  }
  float f = 0.f;
  std::memcpy(&f, &bits, sizeof(f));
  return f;
}
// Colors: 3 x uint8 (hardware-normalized decode). Shade: uint16 over
// [-16, 1], covering the tag-encoded range [-14, 1] with margin; the
// width 17 divides 65535 exactly (3855 steps per unit), so every
// integer decode boundary is exactly representable and the tag decode
// is exact for all shades the suite sweeps (see the suite). The
// quantizer MUST be uint16: the values run to 61680, past int16 range.
// Material: 4 bytes (tile+1, roughness, metalness, spare). The tile
// range is -1..16 (the suite verifies it), so tile+1 fits in a uint8.
inline std::uint8_t p6QuantU8(float v) {
  const float c = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
  return static_cast<std::uint8_t>(std::lround(c * 255.f));
}
inline float p6DequantU8(std::uint8_t q) { return static_cast<float>(q) / 255.f; }
inline std::uint16_t p6QuantShade16(float shade) {
  return static_cast<std::uint16_t>(std::lround((shade + 16.f) * (65535.f / 17.f)));
}
inline float p6DequantShade16(std::uint16_t q) {
  return (static_cast<float>(q) * 17.f / 65535.f) - 16.f;
}
// Split shade/tag: the tag (0..7) in 3 bits and the material shade as
// uint16 over [0,1]. No decode-boundary hazard: the tag never shares
// arithmetic with the shade. The shader still receives the encoded
// float (re-encoded at pack time); the split lives only in storage.
struct P6SplitShade {
  std::uint8_t tag{};
  std::uint16_t shade{};
};
inline P6SplitShade p6SplitEncode(float shade, int tag) {
  return {static_cast<std::uint8_t>(tag), p6QuantU16(shade, 0.f, 1.f)};
}
inline float p6SplitDecodeShade(P6SplitShade q) { return p6DequantU16(q.shade, 0.f, 1.f); }
// The proposed compact layout: 6 (pos) + 4 (oct16 normal) + 3 (color)
// + 2 (shade) + 4 (half UV) + 4 (material) = 23 bytes, padded to 24,
// vs 60 for LitVertex. The byte-normal variant is 22 bytes (3-byte
// normal, 1 pad). Neither layout is used anywhere: the suite only
// asserts the sizes and measures the round-trip error.
struct P6QuantVertex {
  std::uint16_t px{}, py{}, pz{};
  std::int16_t nx{}, ny{};
  std::uint8_t r{}, g{}, b{};
  std::uint16_t shade{};
  std::uint16_t u{}, v{};
  std::uint8_t tilePlus1{}, roughness{}, metalness{}, spare{};
};

// ---- C. Hierarchical visibility ------------------------------------
// AABB visibility under the game's exact projection. The projection is
// affine (no perspective divide: see boxVisible in box_instance.h and
// the gl_Position computation in gfx.h), so projecting the 8 corners
// and testing the NDC AABB is exact, not an approximation. `half` is
// the effective half-height (the renderer divides halfHeight by zoom).
inline bool p6BoundsVisible(float minX, float maxX, float minY, float maxY, float minZ,
                            float maxZ, const CameraFrame& frame, float aspect, float half) {
  const float invX = 1.f / (half * aspect);
  const float invY = 1.f / half;
  float loX = 1e9f, hiX = -1e9f, loY = 1e9f, hiY = -1e9f, loZ = 1e9f, hiZ = -1e9f;
  for (int i = 0; i < 8; i++) {
    const float wx = (i & 1) != 0 ? maxX : minX;
    const float wy = (i & 2) != 0 ? maxY : minY;
    const float wz = (i & 4) != 0 ? maxZ : minZ;
    const float sx = (wx - frame.panX) * invX;
    const float sy = (wy * frame.tiltY - (wz - frame.panZ) * frame.tiltZ + frame.offsetY) * invY;
    const float sz = (-(wz - frame.panZ) * frame.tiltY - wy * frame.tiltZ) / 20.f;
    if (sx < loX) loX = sx;
    if (sx > hiX) hiX = sx;
    if (sy < loY) loY = sy;
    if (sy > hiY) hiY = sy;
    if (sz < loZ) loZ = sz;
    if (sz > hiZ) hiZ = sz;
  }
  constexpr float margin = 0.00001f;
  return !(hiX < -1.f - margin || loX > 1.f + margin || hiY < -1.f - margin ||
           loY > 1.f + margin || hiZ < -1.f - margin || loZ > 1.f + margin);
}

// ---- D. Lighting bases ---------------------------------------------
// The current 3-step band (gfx.h RESIDENT_ACTORS), as a function of ndl:
//   ndl > 0.62 -> 1.0, ndl > 0.30 -> 0.68, else 0.42.
inline float p6BandDirect(float ndl) {
  return ndl > 0.62f ? 1.0f : (ndl > 0.30f ? 0.68f : 0.42f);
}
// Real spherical harmonics, l <= 2, standard constants (Ramamoorthi &
// Hanrahan). out[0..8] = Y00, Y1-1, Y10, Y11, Y2-2, Y2-1, Y20, Y21, Y22.
// Basis cost: 15 mul, 2 add (counted from the code below).
inline void p6ShBasis9(P6Vec3 n, float out[9]) {
  const float x = n.x, y = n.y, z = n.z;
  out[0] = 0.28209479177387814f;
  out[1] = 0.4886025119029199f * y;
  out[2] = 0.4886025119029199f * z;
  out[3] = 0.4886025119029199f * x;
  out[4] = 1.0925484305920792f * x * y;
  out[5] = 1.0925484305920792f * y * z;
  out[6] = 0.3153916502165481f * (3.f * z * z - 1.f);
  out[7] = 1.0925484305920792f * x * z;
  out[8] = 0.5462742152960396f * (x * x - y * y);
}
// Irradiance from 9 coefficients (one channel): 9 mul, 8 add.
inline float p6ShEval9(const float basis[9], const float coeffs[9]) {
  float s = 0.f;
  for (int i = 0; i < 9; i++) s += basis[i] * coeffs[i];
  return s;
}
// Trilinear ambient-probe interpolation: 8 corner probes (RGB each),
// 7 lerps per channel (21 mul, 42 add). The probes would be uniforms;
// the cost here is the interpolation only, not the fetch.
inline void p6ProbeTrilinear(const float probes[8][3], float fx, float fy, float fz,
                             float out[3]) {
  for (int ch = 0; ch < 3; ch++) {
    const float c00 = probes[0][ch] + fx * (probes[1][ch] - probes[0][ch]);
    const float c10 = probes[2][ch] + fx * (probes[3][ch] - probes[2][ch]);
    const float c01 = probes[4][ch] + fx * (probes[5][ch] - probes[4][ch]);
    const float c11 = probes[6][ch] + fx * (probes[7][ch] - probes[6][ch]);
    const float c0 = c00 + fy * (c10 - c00);
    const float c1 = c01 + fy * (c11 - c01);
    out[ch] = c0 + fz * (c1 - c0);
  }
}
// Op counts per vertex for the DIFFUSE part only (ambient mix, lantern
// pools, rim, sun band). Specular, contact AO, and floorMask are
// shared by every basis and excluded from all four counts.
//  Current (counted line by line from gfx.h, RESIDENT_ACTORS):
//    ndl+band 3 mul/2 add, ambient mix 3/6, direct 3/0, pools 3x(9/9),
//    rim 13/8 + 1 rsqrt (the rim direction normalize is uniform-
//    invariant and hoistable; the light-direction normalize is too).
//    As written: 49 mul, 43 add, 1 rsqrt + 6 compares. The constant
//    below is the as-written count; the hoistable part is 6 mul, 2 add,
//    1 rsqrt, leaving 43 mul, 41 add, 0 special.
//  SH-9 RGB: basis 15/2 + 3 channels x (9/8) = 42 mul, 26 add.
//  Probe trilinear RGB: 7 lerps x 3 channels = 21 mul, 42 add.
//  Baked (per-vertex ambient in the vertex stream): 0 ALU.
inline constexpr P6OpCount kP6CurrentDiffuseOps{49, 43, 1};
inline constexpr P6OpCount kP6Sh9Ops{42, 26, 0};
inline constexpr P6OpCount kP6ProbeOps{21, 42, 0};
inline constexpr P6OpCount kP6BakedOps{0, 0, 0};
}  // namespace experiment
}  // namespace ramen

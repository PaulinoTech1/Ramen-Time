#pragma once
// ============================================================================
// gameplay/renderer_v5_types.h
// ============================================================================
// Hardware-Validated (Rounds 1-5 on Pixel 10 Pro XL / Tensor G5 / PowerVR DXT)
// Pure C++20 Renderer Core for Ramen Time (ZERO GL/Vulkan headers -> host safe).
//
// Directly binds to Ramen Time's canonical gameplay headers:
//   - gameplay/visuals.h      (MeshVertex, ModelPart, Model, LitVertex)
//   - gameplay/box_instance.h (BoxInstance)
//   - gameplay/shadow_map.h   (kShadowSunDir, kShadowBiasBase/Slope/TanCap)
//   - gameplay/actor_pose.h   (actorTagForPart, tags 0..6, 17..19)
//   - gameplay/boss_resident.h(bossPartTag, tags 7..16)
//
// Hardware-evidence design decisions (Rounds 1-5):
//   [KEPT] 8B+16B split-stream vertices (-60% BW, 7.3-9.1x in R5-09)
//   [KEPT] 3-face analytic box puller with backface culling (0/10.48M diff R5-03)
//   [KEPT] Range-reduced analytic grout I(x) (123x lower max px err R5-08)
//   [KEPT] NaN-safe CVX-Bias + optional NormalOffset (0.000% uncapped R5-07/08)
//   [KEPT] Age-tracked DirtyTileRing for out-of-order swapchains (0 errs R5-08)
//   [KEPT] CPU-stamped 1,827B VrsTileMap (avoids 1.5-5ms compute mask R5-05)
//   [KEPT] Noise-free cel output for PVRIC5 (1.55x W / 2.03x R proven R5-04)
//   [DROP] Dynamic RemezDyad/HalfOct specular (slower than native pow R5-06)
//   [DROP] MADV_HUGEPAGE/THP assumptions (THP is kernel [never] R5-01)
// ============================================================================

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <numeric>
#include <span>
#include <unordered_map>
#include <vector>

#include "gameplay/actor_pose.h"
#include "gameplay/boss_resident.h"
#include "gameplay/box_instance.h"
#include "gameplay/shadow_map.h"
#include "gameplay/visuals.h"

namespace ramen::v5 {

// ============================================================================
// 1. Compact Math & Quantization Primitives (IEEE-754 Safe)
// ============================================================================
struct Vec3 {
  float x{}, y{}, z{};
  Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
};

inline float dot3(const Vec3& a, const Vec3& b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross3(const Vec3& a, const Vec3& b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline Vec3 normalize3(const Vec3& v) {
  const float l = std::sqrt(dot3(v, v));
  return l > 1e-8f ? v * (1.0f / l) : Vec3{0.0f, 1.0f, 0.0f};
}

struct Aabb3 {
  Vec3 minP{std::numeric_limits<float>::max(),
            std::numeric_limits<float>::max(),
            std::numeric_limits<float>::max()};
  Vec3 maxP{std::numeric_limits<float>::lowest(),
            std::numeric_limits<float>::lowest(),
            std::numeric_limits<float>::lowest()};

  void expand(const Vec3& p) {
    minP.x = std::min(minP.x, p.x);
    minP.y = std::min(minP.y, p.y);
    minP.z = std::min(minP.z, p.z);
    maxP.x = std::max(maxP.x, p.x);
    maxP.y = std::max(maxP.y, p.y);
    maxP.z = std::max(maxP.z, p.z);
  }

  bool empty() const { return minP.x > maxP.x; }

  Vec3 extent() const {
    if (empty()) return {1.0f, 1.0f, 1.0f};
    return {std::max(1e-5f, maxP.x - minP.x),
            std::max(1e-5f, maxP.y - minP.y),
            std::max(1e-5f, maxP.z - minP.z)};
  }
};

inline uint8_t toUnorm8(float v) {
  if (!std::isfinite(v)) return 0u;
  return static_cast<uint8_t>(std::clamp(std::lround(v * 255.0f), 0L, 255L));
}

inline uint16_t toUnorm16(float v) {
  if (!std::isfinite(v)) return 0u;
  return static_cast<uint16_t>(std::clamp(std::lround(v * 65535.0f), 0L, 65535L));
}

inline uint16_t floatToHalf(float f) {
  if (!std::isfinite(f)) return 0u;
  uint32_t x = 0;
  std::memcpy(&x, &f, sizeof(x));
  const uint32_t sign = (x >> 16) & 0x8000u;
  const int32_t exp = static_cast<int32_t>((x >> 23) & 0xFFu) - 127 + 15;
  uint32_t mant = x & 0x007FFFFFu;
  if (exp <= 0) {
    if (exp < -10) return static_cast<uint16_t>(sign);
    mant = (mant | 0x00800000u) >> static_cast<uint32_t>(1 - exp);
    return static_cast<uint16_t>(sign | ((mant + 0x00001000u) >> 13));
  }
  if (exp >= 31) return static_cast<uint16_t>(sign | 0x7BFFu);
  return static_cast<uint16_t>(sign | (static_cast<uint32_t>(exp) << 10) |
                               ((mant + 0x00001000u) >> 13));
}

inline float halfToFloat(uint16_t h) {
  const uint32_t sign = static_cast<uint32_t>(h & 0x8000u) << 16;
  const uint32_t exp = (h >> 10) & 0x1Fu;
  const uint32_t mant = h & 0x03FFu;
  uint32_t out = 0;
  if (exp == 0) {
    if (mant == 0) {
      out = sign;
    } else {
      const float v = std::ldexp(static_cast<float>(mant), -24);
      return (h & 0x8000u) ? -v : v;
    }
  } else if (exp == 31) {
    out = sign | 0x7F800000u | (mant << 13);
  } else {
    out = sign | ((exp + 112u) << 23) | (mant << 13);
  }
  float f = 0.0f;
  std::memcpy(&f, &out, sizeof(f));
  return f;
}

inline std::array<int8_t, 2> encodeOct16(Vec3 n) {
  n = normalize3(n);
  const float invL1 = 1.0f / (std::abs(n.x) + std::abs(n.y) + std::abs(n.z));
  float ox = n.x * invL1;
  float oy = n.y * invL1;
  if (n.z < 0.0f) {
    const float sx = (ox >= 0.0f) ? 1.0f : -1.0f;
    const float sy = (oy >= 0.0f) ? 1.0f : -1.0f;
    const float nx = (1.0f - std::abs(oy)) * sx;
    const float ny = (1.0f - std::abs(ox)) * sy;
    ox = nx;
    oy = ny;
  }
  return {static_cast<int8_t>(std::clamp(std::lround(ox * 127.0f), -127L, 127L)),
          static_cast<int8_t>(std::clamp(std::lround(oy * 127.0f), -127L, 127L))};
}

inline Vec3 decodeOct16(int8_t ix, int8_t iy) {
  const float ox = std::clamp(static_cast<float>(ix) / 127.0f, -1.0f, 1.0f);
  const float oy = std::clamp(static_cast<float>(iy) / 127.0f, -1.0f, 1.0f);
  const float oz = 1.0f - std::abs(ox) - std::abs(oy);
  float x = ox, y = oy;
  if (oz < 0.0f) {
    const float sx = (ox >= 0.0f) ? 1.0f : -1.0f;
    const float sy = (oy >= 0.0f) ? 1.0f : -1.0f;
    x = (1.0f - std::abs(oy)) * sx;
    y = (1.0f - std::abs(ox)) * sy;
  }
  return normalize3({x, y, oz});
}

// ============================================================================
// 2. Round 5 Hardened Numerics: NaN-Safe CVX-Bias & Range-Reduced Grout I(x)
// ============================================================================
inline float shadowBiasCvxSafe(float ndl,
                               float b0 = kShadowBiasBase,
                               float b1 = kShadowBiasSlope,
                               float tauMax = kShadowBiasTanCap) {
  if (!std::isfinite(ndl)) ndl = (std::isinf(ndl) && ndl > 0.0f) ? 1.0f : 0.0f;
  const float onePlusT2 = 1.0f + tauMax * tauMax;
  const float cStar = 1.0f / std::sqrt(onePlusT2);
  const float slope = -(onePlusT2 * std::sqrt(onePlusT2)) / tauMax;
  const float bMax = b0 + b1 * tauMax;
  const float c = std::clamp(ndl, -1.0f, 1.0f);
  const float fHat = (c < cStar) ? (tauMax + slope * (c - cStar))
                                 : (std::sqrt(std::max(0.0f, 1.0f - c * c)) / c);
  const float res = std::min(b0 + b1 * fHat, bMax);
  return std::isfinite(res) ? std::clamp(res, b0, bMax) : bMax;
}

inline float periodicStripeIntegral(float x, float h) {
  const float u = x + 0.5f;
  const float fl = std::floor(u);
  const float fr = u - fl;
  return 2.0f * h * fl + std::clamp(fr - 0.5f, -h, h);
}

// Range-reduced analytic grout coverage (R5-08: cuts max per-pixel error 123x!)
inline float groutCoverageRangeReduced(float x, float fw, float halfWidth = 0.015f) {
  if (!std::isfinite(x) || !std::isfinite(fw) || fw <= 0.0f) return 0.0f;
  const float xr = x - std::floor(x + 0.5f);
  if (fw >= 1.0f) {
    const float whole = std::floor(fw);
    const float rem = fw - whole;
    const float cRem = (rem > 1e-7f)
        ? (periodicStripeIntegral(xr + 0.5f * rem, halfWidth) -
           periodicStripeIntegral(xr - 0.5f * rem, halfWidth))
        : 0.0f;
    return std::clamp((whole * (2.0f * halfWidth) + cRem) / fw, 0.0f, 1.0f);
  }
  const float cov = (periodicStripeIntegral(xr + 0.5f * fw, halfWidth) -
                     periodicStripeIntegral(xr - 0.5f * fw, halfWidth)) /
                    std::max(fw, 1e-12f);
  return std::clamp(cov, 0.0f, 1.0f);
}

// ============================================================================
// 3. Split-Stream Vertex Layout (PosVertex8 [8 B] + AttrVertex16 [16 B])
// ============================================================================
// Proven 7.34-9.10x faster than 60B LitVertex in R5-09 (de-confounded factorial).
struct alignas(8) PosVertex8 {
  uint16_t px, py, pz;  // 0..5 : AABB-normalized UNORM16 local position
  uint8_t poseTag;      // 6    : 7..16 boss, 17..19 bars, 20..24 street gait
  uint8_t flags;        // 7    : bit0=floorCandidate, bit1=hitFlashExclude
};
static_assert(sizeof(PosVertex8) == 8, "PosVertex8 must be 8 bytes (8 per 64B cache line)");

struct alignas(8) AttrVertex16 {
  int8_t octX, octY;       // 0..1   : SNORM8 octahedral unit normal
  uint8_t r, g, b, shade;  // 2..5   : UNORM8 albedo + material shade
  uint16_t u, v;           // 6..9   : IEEE fp16 UVs
  uint8_t rough;           // 10     : UNORM8 roughness
  uint8_t metal;           // 11     : UNORM8 metalness
  uint8_t texSlotPlus1;    // 12     : 0=flat (-1), 1..16=atlas 0..15, 17=logo (16)
  uint8_t pad0;            // 13     : reserved
  uint16_t pad1;           // 14..15 : 8-byte alignment
};
static_assert(sizeof(AttrVertex16) == 16, "AttrVertex16 must be 16 bytes (4 per 64B cache line)");

// ============================================================================
// 4. 32-Byte PreTrig Oriented Box Record (0/10.48M Diff in R5-03!)
// ============================================================================
struct alignas(16) BoxRecordPre32 {
  float cx, cy, cz, cosYaw;  // 0..15
  float hx, hy, hz, sinYaw;  // 16..31
  float r, g, b, pad;        // 32..47 (48B std430-friendly record, 3x vec4)
};
static_assert(sizeof(BoxRecordPre32) == 48, "BoxRecordPre32 is 3x vec4 for std430 alignment");

inline BoxRecordPre32 packBoxInstance(const ramen::BoxInstance& b, float yawRad = 0.0f) {
  return {b.x, b.y, b.z, std::cos(yawRad), b.sx, b.sy, b.sz, std::sin(yawRad), b.r, b.g, b.b, 0.0f};
}

// ============================================================================
// 5. 32-Byte Orthographic Meshlet Cull Record (2 per 64B Cache Line)
// ============================================================================
struct alignas(32) MeshletDesc {
  float center[3]{};      // 0..11
  float radius{};         // 12..15
  int8_t coneAxis[3]{};   // 16..18 : SNORM8 mean outward normal cone axis
  int8_t coneCutoff{127}; // 19     : SNORM8 sin(halfAngle); 127 = uncullable
  uint32_t firstIndex{};  // 20..23
  uint32_t vertexOffset{};// 24..27
  uint16_t indexCount{};  // 28..29 : <= 124 * 3 = 372
  uint16_t actorId{};     // 30..31 : 0 = static world, >0 = dynamic slot
};
static_assert(sizeof(MeshletDesc) == 32, "MeshletDesc must be 32 bytes");

inline constexpr uint32_t kMeshletCullGroupSize = 128;

struct MeshletCullGroup {
  uint32_t firstMeshlet;
  uint32_t meshletCount;
  uint32_t firstCommand;
  uint32_t drawIndex;
};
static_assert(sizeof(MeshletCullGroup) == 16);

// A draw's groups share an indirect command slice and one visibility counter.
// Return zero without writing if the whole draw cannot fit in the dispatch.
inline uint32_t appendMeshletCullGroups(std::span<MeshletCullGroup> groups, uint32_t firstMeshlet,
                                        uint32_t count, uint32_t drawIndex) {
  const uint32_t needed = count / kMeshletCullGroupSize + (count % kMeshletCullGroupSize != 0);
  if (needed > groups.size()) return 0;
  for (uint32_t group = 0; group < needed; ++group) {
    const uint32_t offset = group * kMeshletCullGroupSize;
    groups[group] = {firstMeshlet + offset, std::min(kMeshletCullGroupSize, count - offset), firstMeshlet, drawIndex};
  }
  return needed;
}

inline bool isMeshletBackfaceCulledOrtho(const MeshletDesc& m, const Vec3& dirToViewerOrSun) {
  if (m.coneCutoff >= 127) return false;
  const Vec3 axis{static_cast<float>(m.coneAxis[0]) / 127.0f,
                  static_cast<float>(m.coneAxis[1]) / 127.0f,
                  static_cast<float>(m.coneAxis[2]) / 127.0f};
  const float sinHalf = static_cast<float>(m.coneCutoff) / 127.0f;
  return dot3(axis, dirToViewerOrSun) < -(sinHalf + 0.016f);
}

inline void computeNormalCone(const std::vector<Vec3>& triNormals,
                              int8_t outAxis[3], int8_t& outCutoff) {
  if (triNormals.empty()) {
    outAxis[0] = 0; outAxis[1] = 127; outAxis[2] = 0; outCutoff = 127;
    return;
  }
  Vec3 avg{};
  for (const auto& n : triNormals) avg = avg + n;
  const float avgLen = std::sqrt(dot3(avg, avg));
  if (avgLen < 1e-5f) {
    outAxis[0] = 0; outAxis[1] = 127; outAxis[2] = 0; outCutoff = 127;
    return;
  }
  const Vec3 axis = avg * (1.0f / avgLen);
  float minDot = 1.0f;
  for (const auto& n : triNormals) minDot = std::min(minDot, dot3(axis, n));
  if (minDot <= 0.0f) {
    outAxis[0] = 0; outAxis[1] = 127; outAxis[2] = 0; outCutoff = 127;
    return;
  }
  const float sinHalf = std::sqrt(std::max(0.0f, 1.0f - minDot * minDot));
  outAxis[0] = static_cast<int8_t>(std::clamp(std::lround(axis.x * 127.0f), -127L, 127L));
  outAxis[1] = static_cast<int8_t>(std::clamp(std::lround(axis.y * 127.0f), -127L, 127L));
  outAxis[2] = static_cast<int8_t>(std::clamp(std::lround(axis.z * 127.0f), -127L, 127L));
  outCutoff = static_cast<int8_t>(std::clamp(static_cast<long>(std::ceil(sinHalf * 127.0f)), 0L, 126L));
}

// ============================================================================
// 6. Forsyth Vertex Cache Optimization + Fetch Remap + Ramen Model Packer
// ============================================================================
struct SplitMesh {
  Aabb3 bounds{};
  std::vector<PosVertex8> pos{};
  std::vector<AttrVertex16> attr{};
  std::vector<uint16_t> indices{};
  std::vector<MeshletDesc> meshlets{};
};

inline double computeAcmr(const std::vector<uint16_t>& indices, size_t fifoSize = 32) {
  const size_t nTris = indices.size() / 3;
  if (nTris == 0) return 0.0;
  std::vector<int32_t> fifo(fifoSize, -1);
  size_t head = 0, misses = 0;
  for (uint16_t idx : indices) {
    bool hit = false;
    for (size_t c = 0; c < fifoSize; ++c) {
      if (fifo[c] == static_cast<int32_t>(idx)) { hit = true; break; }
    }
    if (!hit) {
      fifo[head] = static_cast<int32_t>(idx);
      head = (head + 1) % fifoSize;
      ++misses;
    }
  }
  return static_cast<double>(misses) / static_cast<double>(nTris);
}

inline std::vector<uint16_t> optimizeVertexCacheForsyth(const std::vector<uint16_t>& indices,
                                                        size_t vertexCount,
                                                        int cacheSize = 32) {
  const size_t nTris = indices.size() / 3;
  if (nTris == 0 || vertexCount == 0) return indices;
  static constexpr int kDefaultCacheSize = 32;
  // The same cache positions and small triangle counts recur on every draw.
  // Cache their exact Forsyth terms so the per-vertex loop keeps the same scores.
  static const auto defaultCacheBonus = [] {
    std::array<float, kDefaultCacheSize> scores{};
    for (int i = 0; i < kDefaultCacheSize; ++i) {
      scores[i] = i < 3 ? 0.75f : std::pow(1.0f - static_cast<float>(i - 3) /
                                          static_cast<float>(kDefaultCacheSize - 3), 1.5f);
    }
    return scores;
  }();
  static const auto valenceBonus = [] {
    std::array<float, 65> scores{};
    for (size_t i = 1; i < scores.size(); ++i) scores[i] = 2.0f * std::pow(static_cast<float>(i), -0.5f);
    return scores;
  }();
  auto calcScore = [&](int cachePos, int activeTris) -> float {
    if (activeTris <= 0) return -1.0f;
    float s = 0.0f;
    if (cachePos >= 0 && cacheSize == kDefaultCacheSize) s = defaultCacheBonus[cachePos];
    else if (cachePos >= 0 && cachePos < 3) s = 0.75f;
    else if (cachePos >= 3) {
      const float sc = 1.0f - static_cast<float>(cachePos - 3) / static_cast<float>(cacheSize - 3);
      s = std::pow(std::max(sc, 0.0f), 1.5f);
    }
    const auto count = static_cast<size_t>(activeTris);
    return s + (count < valenceBonus.size() ? valenceBonus[count] : 2.0f * std::pow(static_cast<float>(activeTris), -0.5f));
  };
  struct VData {
    size_t firstTriangle{};
    size_t endTriangle{};
    float score{};
    int active{};
  };
  std::vector<VData> vd(vertexCount);
  for (uint32_t t = 0; t < nTris; ++t) {
    for (int k = 0; k < 3; ++k) {
      ++vd[indices[t * 3 + k]].active;
    }
  }
  // Store incident triangles in one allocation, preserving each vertex's
  // original traversal order (including repeated indices in degenerate faces).
  size_t triangleRefCount = 0;
  for (auto& v : vd) {
    v.firstTriangle = v.endTriangle = triangleRefCount;
    triangleRefCount += static_cast<size_t>(v.active);
    v.score = calcScore(-1, v.active);
  }
  std::vector<uint32_t> incidentTriangles(triangleRefCount);
  for (uint32_t t = 0; t < nTris; ++t) {
    for (int k = 0; k < 3; ++k) {
      auto& vertex = vd[indices[t * 3 + k]];
      incidentTriangles[vertex.endTriangle++] = t;
    }
  }
  std::vector<bool> emitted(nTris, false);
  std::vector<float> tScore(nTris, 0.0f);
  for (uint32_t t = 0; t < nTris; ++t)
    tScore[t] = vd[indices[t * 3]].score + vd[indices[t * 3 + 1]].score + vd[indices[t * 3 + 2]].score;

  std::vector<int32_t> lru;
  lru.reserve(static_cast<size_t>(cacheSize + 3));
  std::vector<uint16_t> out;
  out.reserve(indices.size());
  uint32_t cursor = 0;
  auto findBest = [&]() -> int32_t {
    float best = -1.0f; int32_t idx = -1;
    while (cursor < nTris && emitted[cursor]) ++cursor;
    for (uint32_t t = cursor; t < nTris; ++t) {
      if (!emitted[t] && tScore[t] > best) { best = tScore[t]; idx = static_cast<int32_t>(t); }
    }
    return idx;
  };
  int32_t best = findBest();
  while (best >= 0) {
    emitted[static_cast<size_t>(best)] = true;
    const uint16_t tv[3] = {indices[best * 3], indices[best * 3 + 1], indices[best * 3 + 2]};
    out.push_back(tv[0]); out.push_back(tv[1]); out.push_back(tv[2]);
    for (int k = 0; k < 3; ++k) {
      --vd[tv[k]].active;
      auto it = std::find(lru.begin(), lru.end(), static_cast<int32_t>(tv[k]));
      if (it != lru.end()) lru.erase(it);
      lru.insert(lru.begin(), static_cast<int32_t>(tv[k]));
    }
    int32_t nextBest = -1; float nextScore = -1.0f;
    for (size_t i = 0; i < lru.size(); ++i) {
      const int32_t v = lru[i];
      const int cp = (static_cast<int>(i) < cacheSize) ? static_cast<int>(i) : -1;
      const float ns = calcScore(cp, vd[v].active);
      const float d = ns - vd[v].score;
      vd[v].score = ns;
      for (size_t ref = vd[v].firstTriangle; ref < vd[v].endTriangle; ++ref) {
        const uint32_t t = incidentTriangles[ref];
        if (!emitted[t]) {
          tScore[t] += d;
          if (tScore[t] > nextScore) { nextScore = tScore[t]; nextBest = static_cast<int32_t>(t); }
        }
      }
    }
    if (static_cast<int>(lru.size()) > cacheSize) lru.resize(static_cast<size_t>(cacheSize));
    best = (nextBest >= 0) ? nextBest : findBest();
  }
  return out;
}

inline void optimizeVertexFetch(std::vector<uint16_t>& indices,
                                std::vector<PosVertex8>& pos,
                                std::vector<AttrVertex16>& attr) {
  std::vector<uint16_t> remap(pos.size(), 0xFFFFu);
  std::vector<PosVertex8> nPos;
  std::vector<AttrVertex16> nAttr;
  nPos.reserve(pos.size());
  nAttr.reserve(attr.size());
  for (uint16_t& idx : indices) {
    if (remap[idx] == 0xFFFFu) {
      remap[idx] = static_cast<uint16_t>(nPos.size());
      nPos.push_back(pos[idx]);
      nAttr.push_back(attr[idx]);
    }
    idx = remap[idx];
  }
  pos.swap(nPos);
  attr.swap(nAttr);
}

// Decodes tag encoded via actorShade() OR uses explicit part tag
inline std::pair<uint8_t, float> decodeRamenTagAndShade(float rawShade, int explicitTag) {
  if (explicitTag > 0) {
    return {static_cast<uint8_t>(std::clamp(explicitTag, 0, 24)), std::clamp(rawShade, 0.0f, 1.0f)};
  }
  if (rawShade <= -1.0f) {
    const int tag = static_cast<int>(-rawShade - 1.0f) / 2 + 1;
    const float matShade = -rawShade - static_cast<float>(2 * tag - 1);
    return {static_cast<uint8_t>(std::clamp(tag, 0, 19)), std::clamp(matShade, 0.0f, 1.0f)};
  }
  return {static_cast<uint8_t>(0), std::clamp(rawShade, 0.0f, 1.0f)};
}

// Batch C: dedicated Vulkan resident slot for the R1 Market hall
// Layer A (weather-independent shell/dressing). Sits outside every
// GLES render-cache index range (static 0-1, actors 2-13, districts
// 14-23, NPCs 25-88) and the boss resident base (4096+).
inline constexpr uint32_t kVkHallLayerASlot = 8192u;

enum class TagSource {
  StaticWorld = 0,
  ResidentPlayer = 1,
  ResidentBoss = 2,
};

// Pack the indexed geometry shared by direct and indirect draws.
inline SplitMesh packIndexedModelSplitStream(const ramen::Model& model,
                                             TagSource tagSource = TagSource::StaticWorld,
                                             bool playerLiving = true,
                                             bool animeLayout = false,
                                             int bossPhase = 1) {
  SplitMesh out;
  for (const auto& part : model.parts) {
    for (const auto& v : part.mesh.vertices) out.bounds.expand({v.x, v.y, v.z});
  }
  if (out.bounds.empty()) return out;
  const Vec3 ext = out.bounds.extent();

  struct PackedKey {
    PosVertex8 p;
    AttrVertex16 a;
    bool operator==(const PackedKey& o) const {
      return std::memcmp(this, &o, sizeof(PackedKey)) == 0;
    }
  };
  struct KeyHash {
    size_t operator()(const PackedKey& k) const {
      const auto* bytes = reinterpret_cast<const uint8_t*>(&k);
      uint64_t h = 14695981039346656037ULL;
      for (size_t i = 0; i < sizeof(PackedKey); ++i) { h ^= bytes[i]; h *= 1099511628211ULL; }
      return static_cast<size_t>(h);
    }
  };

  std::unordered_map<PackedKey, uint16_t, KeyHash> weld;
  for (size_t pi = 0; pi < model.parts.size(); ++pi) {
    const auto& part = model.parts[pi];
    int partTag = 0;
    if (tagSource == TagSource::ResidentPlayer) {
      partTag = ramen::actorTagForPart(part, pi, playerLiving, animeLayout);
    } else if (tagSource == TagSource::ResidentBoss) {
      partTag = ramen::bossPartTag(bossPhase, pi);
    } else if (part.poseTag > 0) {
      partTag = part.poseTag;
    }

    for (const auto& mv : part.mesh.vertices) {
      const auto [tag, matShade] = decodeRamenTagAndShade(mv.shade, partTag);
      const auto oct = encodeOct16({mv.nx, mv.ny, mv.nz});
      PosVertex8 pv{};
      pv.px = toUnorm16((mv.x - out.bounds.minP.x) / ext.x);
      pv.py = toUnorm16((mv.y - out.bounds.minP.y) / ext.y);
      pv.pz = toUnorm16((mv.z - out.bounds.minP.z) / ext.z);
      pv.poseTag = tag;
      pv.flags = (mv.ny >= 0.9f && mv.y >= -0.05f && mv.y <= 0.06f) ? 1u : 0u;

      AttrVertex16 av{};
      av.octX = oct[0];
      av.octY = oct[1];
      av.r = toUnorm8(part.r);
      av.g = toUnorm8(part.g);
      av.b = toUnorm8(part.b);
      av.shade = toUnorm8(matShade);
      av.u = floatToHalf(mv.u);
      av.v = floatToHalf(mv.v);
      av.rough = toUnorm8(part.roughness);
      av.metal = toUnorm8(part.metalness);
      av.texSlotPlus1 = static_cast<uint8_t>(std::clamp(part.textureSlot + 1, 0, 255));
      av.pad0 = 0;
      av.pad1 = 0;

      const PackedKey key{pv, av};
      auto [it, inserted] = weld.emplace(key, static_cast<uint16_t>(out.pos.size()));
      if (inserted && out.pos.size() < 65535u) {
        out.pos.push_back(pv);
        out.attr.push_back(av);
      }
      out.indices.push_back(it->second);
    }
  }

  // Forsyth 32-entry post-T&L cache optimization + pre-transform fetch remap
  if (out.indices.size() >= 3 && out.pos.size() < 65535u) {
    out.indices = optimizeVertexCacheForsyth(out.indices, out.pos.size(), 32);
    optimizeVertexFetch(out.indices, out.pos, out.attr);
  }
  return out;
}

inline constexpr std::size_t kMaxTrisPerMeshlet = 124;

inline void buildSplitMeshMeshlets(SplitMesh& out, uint16_t actorId = 0) {
  const std::size_t totalTris = out.indices.size() / 3;
  const Vec3 ext = out.bounds.extent();
  out.meshlets.clear();
  out.meshlets.reserve(totalTris / kMaxTrisPerMeshlet + (totalTris % kMaxTrisPerMeshlet != 0));
  std::vector<Vec3> triNorms;
  triNorms.reserve(std::min(totalTris, kMaxTrisPerMeshlet));
  for (std::size_t t0 = 0; t0 < totalTris; t0 += kMaxTrisPerMeshlet) {
    const std::size_t t1 = std::min(totalTris, t0 + kMaxTrisPerMeshlet);
    Aabb3 mBox;
    triNorms.clear();
    for (size_t t = t0; t < t1; ++t) {
      auto deq = [&](uint16_t idx) -> Vec3 {
        const auto& q = out.pos[idx];
        return {out.bounds.minP.x + (static_cast<float>(q.px) / 65535.0f) * ext.x,
                out.bounds.minP.y + (static_cast<float>(q.py) / 65535.0f) * ext.y,
                out.bounds.minP.z + (static_cast<float>(q.pz) / 65535.0f) * ext.z};
      };
      const Vec3 a = deq(out.indices[t * 3]);
      const Vec3 b = deq(out.indices[t * 3 + 1]);
      const Vec3 c = deq(out.indices[t * 3 + 2]);
      mBox.expand(a); mBox.expand(b); mBox.expand(c);
      const Vec3 n = cross3(b - a, c - a);
      if (dot3(n, n) > 1e-12f) triNorms.push_back(normalize3(n));
    }
    const Vec3 ctr = (mBox.minP + mBox.maxP) * 0.5f;
    const Vec3 halfE = (mBox.maxP - mBox.minP) * 0.5f;
    MeshletDesc md{};
    md.center[0] = ctr.x; md.center[1] = ctr.y; md.center[2] = ctr.z;
    md.radius = std::sqrt(dot3(halfE, halfE));
    computeNormalCone(triNorms, md.coneAxis, md.coneCutoff);
    md.firstIndex = static_cast<uint32_t>(t0 * 3);
    md.vertexOffset = 0u;
    md.indexCount = static_cast<uint16_t>((t1 - t0) * 3);
    md.actorId = actorId;
    out.meshlets.push_back(md);
  }
}

inline SplitMesh packModelSplitStream(const ramen::Model& model,
                                      TagSource tagSource = TagSource::StaticWorld,
                                      bool playerLiving = true,
                                      bool animeLayout = false,
                                      int bossPhase = 1,
                                      uint16_t actorId = 0) {
  SplitMesh out = packIndexedModelSplitStream(model, tagSource, playerLiving, animeLayout, bossPhase);
  if (!out.indices.empty()) buildSplitMeshMeshlets(out, actorId);
  return out;
}

// ============================================================================
// 7. Age-Tracked Dirty-Tile Ring (R5-08: 0 Errors on Out-of-Order Swapchains!)
// ============================================================================
struct AgeTrackedDirtyTileRing {
  static constexpr int kTilesX = 63;
  static constexpr int kTilesY = 29;
  static constexpr int kTotalTiles = kTilesX * kTilesY;  // 1,827 tiles
  static constexpr int kWords = (kTotalTiles + 63) / 64; // 29 x uint64_t = 232 B
  static constexpr int kHistoryDepth = 16;
  static constexpr int kMaxSwapImages = 8;

  std::array<std::array<uint64_t, kWords>, kHistoryDepth> frameDirty{};
  std::array<uint64_t, kMaxSwapImages> imageLastFrame{};
  uint64_t currentFrame{0};
  float lastCamX{0.0f}, lastCamZ{0.0f}, lastHalf{0.0f};
  bool initialized{false};

  void reset() {
    for (auto& h : frameDirty) h.fill(~0ULL);
    imageLastFrame.fill(0ULL);
    currentFrame = 0;
    initialized = false;
  }

  void beginFrame(float camX, float camZ, float halfHeight) {
    ++currentFrame;
    auto& cur = frameDirty[currentFrame % kHistoryDepth];
    const bool camMoved = !initialized || camX != lastCamX || camZ != lastCamZ || halfHeight != lastHalf;
    lastCamX = camX; lastCamZ = camZ; lastHalf = halfHeight;
    initialized = true;
    if (camMoved) cur.fill(~0ULL);
    else          cur.fill(0ULL);
  }

  void markDirtyPixelRect(int px0, int py0, int px1, int py1) {
    const int tx0 = std::clamp(px0 / 32, 0, kTilesX - 1);
    const int tx1 = std::clamp(px1 / 32, 0, kTilesX - 1);
    const int ty0 = std::clamp(py0 / 32, 0, kTilesY - 1);
    const int ty1 = std::clamp(py1 / 32, 0, kTilesY - 1);
    auto& cur = frameDirty[currentFrame % kHistoryDepth];
    for (int ty = ty0; ty <= ty1; ++ty) {
      for (int tx = tx0; tx <= tx1; ++tx) {
        const int bit = ty * kTilesX + tx;
        cur[bit >> 6] |= (1ULL << (bit & 63));
      }
    }
  }

  // Exact dirty mask for ANY acquired swapchain image index (works for N=2,3,4 & out-of-order!)
  std::array<uint64_t, kWords> acquireImageDirtyMask(uint32_t swapchainImageIndex) const {
    std::array<uint64_t, kWords> mask{};
    if (swapchainImageIndex >= kMaxSwapImages) { mask.fill(~0ULL); return mask; }
    const uint64_t last = imageLastFrame[swapchainImageIndex];
    if (last == 0 || currentFrame <= last || (currentFrame - last) >= static_cast<uint64_t>(kHistoryDepth)) {
      mask.fill(~0ULL);
      return mask;
    }
    const uint64_t age = currentFrame - last;
    for (uint64_t k = 0; k < age; ++k) {
      const auto& h = frameDirty[(currentFrame - k) % kHistoryDepth];
      for (int w = 0; w < kWords; ++w) mask[w] |= h[w];
    }
    return mask;
  }

  void commitImagePainted(uint32_t swapchainImageIndex) {
    if (swapchainImageIndex < kMaxSwapImages) imageLastFrame[swapchainImageIndex] = currentFrame;
  }
};

// ============================================================================
// 8. CPU-Stamped Hardware VRS Attachment Map (1,827 Bytes — <0.02 ms CPU!)
// ============================================================================
// Avoids the 1.5-5.0 ms GPU compute edge-mask overhead found in R5-05 while
// preserving 1x1 full rate on all actors, bosses, UI, and grout tiles!
inline constexpr uint8_t kVrs1x1 = 0x00u;
inline constexpr uint8_t kVrs2x1 = 0x04u;
inline constexpr uint8_t kVrs2x2 = 0x05u;

struct VrsTileMap {
  static constexpr int kTilesX = 63; // ceil(2004 / 32)
  static constexpr int kTilesY = 29; // ceil(900 / 32)
  static constexpr int kTotalTiles = kTilesX * kTilesY;
  alignas(64) uint8_t rates[kTotalTiles]{};

  void clear(uint8_t rate = kVrs2x2) { std::fill(std::begin(rates), std::end(rates), rate); }

  void stampFinePixelRect(int px0, int py0, int px1, int py1, int tilePx = 32) {
    const int tx0 = std::clamp(px0 / tilePx, 0, kTilesX - 1);
    const int tx1 = std::clamp(px1 / tilePx, 0, kTilesX - 1);
    const int ty0 = std::clamp(py0 / tilePx, 0, kTilesY - 1);
    const int ty1 = std::clamp(py1 / tilePx, 0, kTilesY - 1);
    for (int ty = ty0; ty <= ty1; ++ty) {
      uint8_t* row = rates + ty * kTilesX;
      for (int tx = tx0; tx <= tx1; ++tx) row[tx] = kVrs1x1;
    }
  }

  double fragmentReductionFraction() const {
    double eff = 0.0;
    for (uint8_t r : rates) {
      const int rx = 1 << ((r >> 2) & 3);
      const int ry = 1 << (r & 3);
      eff += 1.0 / static_cast<double>(rx * ry);
    }
    return 1.0 - (eff / static_cast<double>(kTotalTiles));
  }
};

// ============================================================================
// 9. 64-Bit Dynamic Shadow Tile Bitmask (8 Bytes in Push Constants)
// ============================================================================
struct DynamicShadowMask64 {
  uint64_t mask{0};
  void clear() { mask = 0; }
  void stampUvRect(float u0, float v0, float u1, float v1, float pcfHalo = 2.0f / 512.0f) {
    const int x0 = std::clamp(static_cast<int>(std::floor((u0 - pcfHalo) * 8.0f)), 0, 7);
    const int x1 = std::clamp(static_cast<int>(std::floor((u1 + pcfHalo) * 8.0f)), 0, 7);
    const int y0 = std::clamp(static_cast<int>(std::floor((v0 - pcfHalo) * 8.0f)), 0, 7);
    const int y1 = std::clamp(static_cast<int>(std::floor((v1 + pcfHalo) * 8.0f)), 0, 7);
    for (int y = y0; y <= y1; ++y)
      for (int x = x0; x <= x1; ++x)
        mask |= (1ULL << (y * 8 + x));
  }
  bool needsDynamicSample(float u, float v) const {
    if (u < 0.0f || u >= 1.0f || v < 0.0f || v >= 1.0f) return false;
    const int x = std::clamp(static_cast<int>(u * 8.0f), 0, 7);
    const int y = std::clamp(static_cast<int>(v * 8.0f), 0, 7);
    return (mask & (1ULL << (y * 8 + x))) != 0ULL;
  }
};


// ============================================================================
// 10. Contact-shadow disc (Batch B): world-space ellipse at the GLES blob
// height (y 0.035), two albedo rings approximating the GLES radial alpha
// fade (center opacity, edge 0) without a blend pipeline. Pure/host-safe.
// ============================================================================
inline Model buildContactShadowModel(float x, float z, float rx, float rz, float opacity) {
  Model out;
  if (!(rx > 0.0f) || !(rz > 0.0f)) return out;
  const float op = std::clamp(opacity, 0.0f, 1.0f);
  constexpr int kSegments = 20;
  constexpr float kY = 0.035f;
  auto vert = [](float vx, float vz) {
    MeshVertex v{};
    v.x = vx; v.y = kY; v.z = vz;
    v.nx = 0.0f; v.ny = 1.0f; v.nz = 0.0f;
    v.shade = 1.0f;
    return v;
  };
  auto ringPt = [&](int i, float scale) {
    const float a = static_cast<float>(i) * 6.2831853f / static_cast<float>(kSegments);
    return vert(x + std::cos(a) * rx * scale, z + std::sin(a) * rz * scale);
  };
  ModelPart inner{};
  inner.r = inner.g = inner.b = std::clamp(0.55f * (1.0f - op), 0.02f, 0.55f);
  inner.roughness = 1.0f;
  for (int i = 0; i < kSegments; ++i) {
    inner.mesh.vertices.push_back(vert(x, z));
    inner.mesh.vertices.push_back(ringPt(i, 0.55f));
    inner.mesh.vertices.push_back(ringPt(i + 1, 0.55f));
  }
  ModelPart outer{};
  outer.r = outer.g = outer.b = std::clamp(0.55f * (1.0f - op * 0.35f), 0.02f, 0.55f);
  outer.roughness = 1.0f;
  for (int i = 0; i < kSegments; ++i) {
    outer.mesh.vertices.push_back(ringPt(i, 0.55f));
    outer.mesh.vertices.push_back(ringPt(i, 1.0f));
    outer.mesh.vertices.push_back(ringPt(i + 1, 1.0f));
    outer.mesh.vertices.push_back(ringPt(i, 0.55f));
    outer.mesh.vertices.push_back(ringPt(i + 1, 1.0f));
    outer.mesh.vertices.push_back(ringPt(i + 1, 0.55f));
  }
  out.parts.push_back(inner);
  out.parts.push_back(outer);
  return out;
}


// ============================================================================
// 11. Batch E host helpers: mip chains, VRS texel resampling, contact discs,
// meshlet frustum test (CPU mirrors of the GPU paths, unit-tested host-side)
// ============================================================================
inline uint32_t mipLevelsFor(int w, int h) {
  int m = std::max(w, h);
  uint32_t levels = 1;
  while (m > 1) { m >>= 1; ++levels; }
  return levels;
}

// Rate byte for a screen pixel, from the CPU-stamped tile map. The map is
// stamped on a 32px grid over the surface; attachment texels resample it.
inline uint8_t vrsRateAtPixel(const VrsTileMap& map, int px, int py, int tilePx = 32) {
  const int tx = std::clamp(px / tilePx, 0, VrsTileMap::kTilesX - 1);
  const int ty = std::clamp(py / tilePx, 0, VrsTileMap::kTilesY - 1);
  return map.rates[ty * VrsTileMap::kTilesX + tx];
}

struct ContactDiscVert {
  float x{0.0f}, y{0.0f}, z{0.0f}, alpha{0.0f};
};

// Triangle-fan disc for the blend pipeline: center alpha = opacity, rim 0,
// matching the GLES radial fade the two-ring model approximated.
inline std::vector<ContactDiscVert> buildContactDiscVerts(float x, float z, float rx, float rz,
                                                          float opacity) {
  std::vector<ContactDiscVert> out;
  if (!(rx > 0.0f) || !(rz > 0.0f)) return out;
  const float op = std::clamp(opacity, 0.0f, 1.0f);
  constexpr int kSegments = 20;
  constexpr float kY = 0.035f;
  auto rim = [&](int i) {
    const float a = static_cast<float>(i) * 6.2831853f / static_cast<float>(kSegments);
    return ContactDiscVert{x + std::cos(a) * rx, kY, z + std::sin(a) * rz, 0.0f};
  };
  for (int i = 0; i < kSegments; ++i) {
    out.push_back(ContactDiscVert{x, kY, z, op});
    out.push_back(rim(i));
    out.push_back(rim(i + 1));
  }
  return out;
}

// CPU mirror of the meshlet shader frustum test (XZ ortho bounds).
inline bool meshletFrustumVisible(float cx, float cz, float radius,
                                  float minX, float maxX, float minZ, float maxZ) {
  return (cx + radius >= minX) && (cx - radius <= maxX) &&
         (cz + radius >= minZ) && (cz - radius <= maxZ);
}

// Surface pre-transform handling (device defect 2026-12-04: the swapchain
// claimed the surface rotation as pre-applied while the shaders emitted
// upright logical clip coordinates, so the compositor presented the scene
// rotated 90 degrees with sprites flattened to streaks). The renderer
// works in logical clip space (x right, y down, matching the GLES
// projection after the Vulkan y flip). When the swapchain extent is in
// natural (unrotated) orientation, the shaders rotate logical clip into
// framebuffer clip with the inverse of the surface transform so the
// compositor rotation restores the upright logical image. When the extent
// already matches the logical window, IDENTITY pre-transform lets the
// compositor handle rotation exactly like the GLES path.
// Transform bit values mirror VkSurfaceTransformFlagBitsKHR.
inline constexpr uint32_t kSurfaceTransformIdentity = 0x00000001u;
inline constexpr uint32_t kSurfaceTransformRotate90 = 0x00000002u;
inline constexpr uint32_t kSurfaceTransformRotate180 = 0x00000004u;
inline constexpr uint32_t kSurfaceTransformRotate270 = 0x00000008u;
inline constexpr uint32_t kSurfaceTransformHorizontalMirror = 0x00000010u;
inline constexpr uint32_t kSurfaceTransformHorizontalMirrorRotate90 = 0x00000020u;
inline constexpr uint32_t kSurfaceTransformHorizontalMirrorRotate180 = 0x00000040u;
inline constexpr uint32_t kSurfaceTransformHorizontalMirrorRotate270 = 0x00000080u;

struct ClipRotation {
  float m00{1.0f}, m01{0.0f}, m10{0.0f}, m11{1.0f};
};

// Inverse of the surface transform: maps logical clip (x right, y down)
// to framebuffer clip. The surface transform maps framebuffer (natural)
// coordinates to logical display coordinates; ROTATE_90 maps (x,y) to
// (y,-x), so the inverse maps (x,y) to (-y,x).
inline ClipRotation clipRotationForSurfaceTransform(uint32_t transform) {
  switch (transform) {
    case kSurfaceTransformRotate90: return ClipRotation{0.0f, -1.0f, 1.0f, 0.0f};
    case kSurfaceTransformRotate180: return ClipRotation{-1.0f, 0.0f, 0.0f, -1.0f};
    case kSurfaceTransformRotate270: return ClipRotation{0.0f, 1.0f, -1.0f, 0.0f};
    case kSurfaceTransformHorizontalMirror: return ClipRotation{-1.0f, 0.0f, 0.0f, 1.0f};
    case kSurfaceTransformHorizontalMirrorRotate90: return ClipRotation{0.0f, 1.0f, 1.0f, 0.0f};
    case kSurfaceTransformHorizontalMirrorRotate180: return ClipRotation{1.0f, 0.0f, 0.0f, -1.0f};
    case kSurfaceTransformHorizontalMirrorRotate270: return ClipRotation{0.0f, -1.0f, -1.0f, 0.0f};
    case kSurfaceTransformIdentity:
    default: return ClipRotation{};
  }
}

struct SurfaceTransformChoice {
  uint32_t preTransform{kSurfaceTransformIdentity};
  ClipRotation clipRotation{};
  bool naturalExtent{false};
};

// capsFixed: VkSurfaceCapabilitiesKHR.currentExtent is a fixed extent
// (width != UINT32_MAX). capsW/capsH are that extent; reqW/reqH are the
// logical window size from the surface callback. A fixed extent equal to
// the swapped logical size means the swapchain lives in natural
// orientation: keep the surface transform and rotate clip coordinates.
// Otherwise prefer IDENTITY so the compositor rotates like GLES.
inline SurfaceTransformChoice chooseSurfaceTransform(uint32_t supportedTransforms,
                                                     uint32_t currentTransform,
                                                     bool capsFixed, uint32_t capsW, uint32_t capsH,
                                                     uint32_t reqW, uint32_t reqH) {
  const bool swapped = capsFixed && reqW != reqH && capsW == reqH && capsH == reqW;
  if (!swapped && (supportedTransforms & kSurfaceTransformIdentity) != 0u) {
    return SurfaceTransformChoice{kSurfaceTransformIdentity, ClipRotation{}, false};
  }
  return SurfaceTransformChoice{currentTransform,
                                clipRotationForSurfaceTransform(currentTransform), swapped};
}

} // namespace ramen::v5

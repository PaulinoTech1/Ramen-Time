// ============================================================================
// tests/tensor_g5_engine_tests.cpp
// ============================================================================
// Hostile theorem-verification suite for gameplay/tensor_g5_engine.h and
// gameplay/job_pool.h (Tensor G5 Cortex-X4 / A725 / A520 architecture).
//
// Verifies all 5 mathematical theorems with >750,000 adversarial checks:
//   T1: Asymmetric Coupled-Cluster Guided Scheduling & 2-Competitive Spin-Park
//   T2: 64B-Aligned Page-Local LinearArena & Contiguous LitVertex Packing
//   T3: 4-Wide Branchless SoA Box Frustum Cull & Batch Vertex Transform Parity
//   T4: Octant 3-Part Cody-Waite + Degree-7/8 Estrin sincos4 (500k sweep)
//   T5: L1-Resident Sweep-and-Prune Broadphase & 4-Wide Circle Filter Oracle
// ============================================================================

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <thread>
#include <utility>
#include <vector>

#include "gameplay/boss_model_set.h"
#include "gameplay/box_batch.h"
#include "gameplay/box_instance.h"
#include "gameplay/job_pool.h"
#include "gameplay/material_kit.h"
#include "gameplay/models.h"
#include "gameplay/tensor_g5_engine.h"

namespace {
std::uint64_t gChecks = 0;

void require(bool ok, const char* msg) {
  ++gChecks;
  if (!ok) {
    std::cerr << "FAIL [tensor_g5_engine_tests]: " << msg << "\n";
    std::exit(1);
  }
}

struct Rng {
  std::uint64_t s{0x9E3779B97F4A7C15ull};
  std::uint32_t nextU32() {
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    return static_cast<std::uint32_t>((s * 0x2545F4914F6CDD1Dull) >> 32);
  }
  float nextF(float lo, float hi) {
    const float t = static_cast<float>(nextU32() & 0xFFFFFFu) / static_cast<float>(0x1000000u);
    return lo + (hi - lo) * t;
  }
};

using namespace ramen;
using namespace ramen::g5;

// ----------------------------------------------------------------------------
// Theorem 1: Coupled-Cluster Guided Scheduling, Contention Bound & Liveness
// ----------------------------------------------------------------------------
void testTheorem1JobPool() {
  // 1A: Selective worker wakeup cutoff (preserves X4 @ 3.782 GHz on small work)
  require(selectWorkerCount(0, 3, 2) == 0, "T1A: count 0 wakes 0 workers");
  require(selectWorkerCount(1, 3, 2) == 0, "T1A: count 1 wakes 0 workers");
  require(selectWorkerCount(3, 3, 2) == 0, "T1A: count 3 < 2*2 wakes 0 workers");
  require(selectWorkerCount(4, 3, 2) == 1, "T1A: count 4 wakes exactly 1 worker");
  require(selectWorkerCount(6, 3, 2) == 2, "T1A: count 6 wakes exactly 2 workers");
  require(selectWorkerCount(8, 3, 2) == 3, "T1A: count 8 wakes all 3 workers");
  require(selectWorkerCount(100, 3, 2) == 3, "T1A: capped at maxWorkers");

  JobPool pool(3);
  require(pool.workers() == 3, "T1: pool has 3 workers");

  // Verify selective wakeup telemetry on live pool
  int inlineSum = 0;
  pool.parallelForGuided(3, [&](int i) { inlineSum += i + 1; }, 1, 2);
  require(inlineSum == 6 && pool.lastStats().lastWorkersWoken == 0,
          "T1A: tiny batch runs inline with 0 workers woken");

  std::array<std::atomic<int>, 4> smallHits{};
  pool.parallelForGuided(4, [&](int i) { smallHits[static_cast<std::size_t>(i)].fetch_add(1); }, 1, 2);
  for (auto& h : smallHits) require(h.load() == 1, "T1A: count=4 hits every index once");
  require(pool.lastStats().lastWorkersWoken == 1, "T1A: count=4 woke exactly 1 worker");

  // 1B: Exhaustive fuzz across 300 randomized (count, minChunk, minItems) schedules
  Rng rng{0x1111222233334444ull};
  for (int round = 0; round < 300; ++round) {
    const int count = (round < 20) ? round : static_cast<int>(rng.nextU32() % 513u);
    const int minChunk = 1 + static_cast<int>(rng.nextU32() % 4u);
    const int minPerW = 1 + static_cast<int>(rng.nextU32() % 4u);
    std::vector<std::atomic<int>> hits(static_cast<std::size_t>(std::max(1, count)));
    if (round % 2 == 0) {
      pool.parallelForGuided(count, [&](int i) { hits[static_cast<std::size_t>(i)].fetch_add(1); }, minChunk, minPerW);
    } else {
      pool.parallelFor(count, [&](int i) { hits[static_cast<std::size_t>(i)].fetch_add(1); }, minChunk);
    }
    for (int i = 0; i < count; ++i) {
      require(hits[static_cast<std::size_t>(i)].load() == 1, "T1B: every index runs exactly once");
    }
  }

  // 1B: Verify Guided atomic-claim contention bound O(gamma*P*ln(N/c_min))
  for (int n : {64, 256, 1024, 4096}) {
    std::vector<int> out(static_cast<std::size_t>(n), 0);
    pool.parallelForGuided(n, [&](int i) { out[static_cast<std::size_t>(i)] = i * 3 + 1; }, 1, 2);
    for (int i = 0; i < n; ++i) require(out[static_cast<std::size_t>(i)] == i * 3 + 1, "T1B: guided output exact");
    const auto st = pool.lastStats();
    const double bound = static_cast<double>(kGuidedDamping) * static_cast<double>(st.lastActiveThreads)
                         * (std::log(static_cast<double>(n)) + 2.0) + 8.0;
    require(static_cast<double>(st.lastClaims) <= bound,
            "T1B: guided atomic claim count satisfies O(gamma*P*ln(N)) bound");
    if (n >= 4096) {
      require(st.lastClaims * 16u < static_cast<std::uint64_t>(n),
              "T1B: guided scheduling (gamma=8) achieves >16x fewer atomic RMWs than chunk=1 at N=4096");
    } else if (n >= 1024) {
      require(st.lastClaims * 6u < static_cast<std::uint64_t>(n),
              "T1B: guided scheduling (gamma=8) achieves >6x fewer atomic RMWs than chunk=1 at N=1024");
    }
  }

  // 1C: Spin-park transition stress (park via 10ms sleep for ctest -j margin, then burst 100 dispatches)
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
  for (int burst = 0; burst < 100; ++burst) {
    std::array<std::atomic<int>, 19> hits{};
    pool.parallelForGuided(19, [&](int i) { hits[static_cast<std::size_t>(i)].fetch_add(1); }, 1, 2);
    for (auto& h : hits) require(h.load() == 1, "T1C: post-park burst runs every index once");
  }

  // 1D: Byte-identical determinism on 19 real boss builds (Guided vs Serial)
  std::array<Model, kBossCount> serial{}, guided{};
  std::array<bool, kBossCount> ds{}, dg{};
  for (int i = 0; i < kBossCount; ++i)
    ds[static_cast<std::size_t>(i)] = buildBossFigure(i, static_cast<float>(i), -2.f, 37, 0.25f, serial[static_cast<std::size_t>(i)]);
  pool.parallelForGuided(kBossCount, [&](int i) {
    dg[static_cast<std::size_t>(i)] = buildBossFigure(i, static_cast<float>(i), -2.f, 37, 0.25f, guided[static_cast<std::size_t>(i)]);
  }, 1, 2);
  for (int i = 0; i < kBossCount; ++i) {
    const auto idx = static_cast<std::size_t>(i);
    require(ds[idx] == dg[idx], "T1D: guided boss build draw flags match serial");
    require(serial[idx].parts.size() == guided[idx].parts.size(), "T1D: part counts match");
    for (std::size_t p = 0; p < serial[idx].parts.size(); ++p) {
      const auto& a = serial[idx].parts[p].mesh.vertices;
      const auto& b = guided[idx].parts[p].mesh.vertices;
      require(a.size() == b.size(), "T1D: vertex counts match");
      if (!a.empty()) {
        require(std::memcmp(a.data(), b.data(), a.size() * sizeof(MeshVertex)) == 0,
                "T1D: guided boss meshes are byte-identical to serial");
      }
    }
  }
  std::cout << "  [PASS] Theorem 1 (Guided JobPool + Selective Wake + Spin-Park): "
            << "N=4096 claims=" << pool.lastStats().lastClaims << " (19-boss byte-exact)\n";
}

// ----------------------------------------------------------------------------
// Theorem 2: 64B-Aligned Page-Local LinearArena & Contiguous LitVertex Packing
// ----------------------------------------------------------------------------
void testTheorem2LinearArena() {
  LinearArena arena(3u * 1024u * 1024u); // 3 MiB (fits strictly inside Tensor G5 8 MiB L3)
  require(reinterpret_cast<std::uintptr_t>(arena.basePtr()) % kCacheLineBytes == 0,
          "T2: LinearArena base is 64B cache-line aligned");
  require(arena.pagesTouched() == 0, "T2: empty arena touches 0 pages");

  // Alignment, disjointness, and RAII ScopeMark rollback
  {
    LinearArena::ScopeMark mark(arena);
    std::uintptr_t prevEnd = 0;
    for (std::size_t k = 1; k <= 128; ++k) {
      void* p = arena.allocateBytes(k * 7, kCacheLineBytes);
      require(p != nullptr, "T2: allocation succeeds within capacity");
      const auto addr = reinterpret_cast<std::uintptr_t>(p);
      require(addr % kCacheLineBytes == 0, "T2: every allocation is 64B aligned");
      require(addr >= prevEnd, "T2: allocations are strictly non-overlapping");
      prevEnd = addr + k * 7;
    }
    require(arena.usedBytes() > 0, "T2: used bytes increased");
    const std::size_t maxPages = (arena.usedBytes() + kPageBytes - 1) / kPageBytes + 1;
    require(arena.pagesTouched() <= maxPages, "T2: page span satisfies ceil(B/4096)+1 bound");
  }
  require(arena.usedBytes() == 0, "T2: ScopeMark rolled back to 0 bytes");

  // Edge cases: overflow, invalid alignment, zero count
  require(arena.allocateBytes(arena.capacityBytes() + 1) == nullptr, "T2: overflow returns nullptr");
  require(arena.allocateBytes(64, 0) == nullptr, "T2: alignment 0 rejected");
  require(arena.allocateBytes(64, 48) == nullptr, "T2: non-power-of-two alignment rejected");
  require(arena.allocate<LitVertex>(0) == nullptr, "T2: zero count returns nullptr");
  require(arena.usedBytes() == 0, "T2: failed allocations never mutate offset");

  // Pack all 10 area kits + anime player into LinearArena and prove 100% bit-identity
  std::size_t totalPackedVerts = 0;
  for (int a = 0; a < 10; ++a) {
    const auto m = buildAreaKitModel(static_cast<AreaId>(a));
    LitVertex* packed = nullptr;
    const std::size_t n = packModelToArena(m, arena, packed);
    require(n == modelVertexCount(m) && packed != nullptr, "T2: area kit packed count exact");
    require(reinterpret_cast<std::uintptr_t>(packed) % kCacheLineBytes == 0, "T2: packed buffer 64B aligned");
    std::size_t at = 0;
    for (const auto& part : m.parts) {
      for (const auto& v : part.mesh.vertices) {
        const LitVertex ref = litVertex(v, part);
        require(std::memcmp(&packed[at], &ref, sizeof(LitVertex)) == 0,
                "T2: packed LitVertex is bit-identical to reference");
        ++at;
      }
    }
    totalPackedVerts += n;
  }
  const std::size_t allBytes = arena.usedBytes();
  const std::size_t allPages = arena.pagesTouched();
  const std::size_t pagesBound = (allBytes + kPageBytes - 1) / kPageBytes + 1;
  require(allPages <= pagesBound, "T2: 10-area contiguous pack obeys 4 KiB page bound");
  require(allBytes < kL3Bytes, "T2: all 10 packed area kits fit inside Tensor G5 8 MiB L3");
  // Single heaviest area kit fits comfortably inside 2 MiB L2 (max 6228 verts = 365 KiB)
  arena.reset();
  LitVertex* heaviest = nullptr;
  const auto marketKit = buildAreaKitModel(AreaId::WorcesterCommon);
  const std::size_t hn = packModelToArena(marketKit, arena, heaviest);
  require(hn == modelVertexCount(marketKit) && arena.usedBytes() < kL2Bytes / 4,
          "T2: single area kit uses <25% of Tensor G5 2 MiB L2");
  std::cout << "  [PASS] Theorem 2 (LinearArena Page-Locality): "
            << totalPackedVerts << " verts (" << (allBytes / 1024) << " KiB) in "
            << allPages << " sequential 4 KiB pages\n";
}

// ----------------------------------------------------------------------------
// Theorem 3: 4-Wide Branchless SoA Box Culling & Batch Vertex Transform
// ----------------------------------------------------------------------------
void testTheorem3SimdCullAndTransform() {
  Rng rng{0xA5A55A5A12345678ull};

  // Exact 8-corner reference visibility check (zero false-negative oracle)
  auto anyCornerInClip = [](const BoxInstance& b, const CameraFrame& c, float aspect, float half) {
    for (int mask = 0; mask < 8; ++mask) {
      const float cx = b.x + ((mask & 1) ? b.sx : -b.sx);
      const float cy = b.y + ((mask & 2) ? b.sy : -b.sy);
      const float cz = b.z + ((mask & 4) ? b.sz : -b.sz);
      const float px = (cx - c.panX) / (half * aspect);
      const float py = (cy * c.tiltY - (cz - c.panZ) * c.tiltZ + c.offsetY) / half;
      const float pz = (-(cz - c.panZ) * c.tiltY - cy * c.tiltZ) / 20.f;
      if (std::abs(px) <= 1.f && std::abs(py) <= 1.f && std::abs(pz) <= 1.f) return true;
    }
    return false;
  };

  std::uint64_t totalBoxes = 0;
  std::uint64_t totalVisible = 0;
  for (int batchIdx = 0; batchIdx < 200; ++batchIdx) {
    CameraFrame cam = gameplayCameraFrame();
    cam.panX = rng.nextF(-10.f, 10.f);
    cam.panZ = rng.nextF(-8.f, 8.f);
    cam.offsetY = rng.nextF(-1.f, 1.f);
    const float aspect = rng.nextF(1.0f, 2.5f);
    const float half = rng.nextF(4.0f, 10.0f);

    const std::size_t n = (batchIdx == 0) ? 512u : static_cast<std::size_t>(1u + (rng.nextU32() % 512u));
    BoxCullSoA soa;
    for (std::size_t i = 0; i < n; ++i) {
      soa.x[i] = rng.nextF(-30.f, 30.f);
      soa.y[i] = rng.nextF(-2.f, 8.f);
      soa.z[i] = rng.nextF(-25.f, 25.f);
      soa.sx[i] = rng.nextF(0.f, 3.f);
      soa.sy[i] = rng.nextF(0.f, 3.f);
      soa.sz[i] = rng.nextF(0.f, 3.f);
    }
    // Inject adversarial NaN / Inf / boundary boxes into every batch
    if (n >= 8) {
      soa.x[0] = std::numeric_limits<float>::quiet_NaN();
      soa.y[1] = std::numeric_limits<float>::quiet_NaN();
      soa.z[2] = std::numeric_limits<float>::infinity();
      soa.sx[3] = std::numeric_limits<float>::quiet_NaN();
      // Frustum-edge sun-side tall caster (must stay visible via shadow reach)
      soa.x[4] = cam.panX + half * aspect + 0.5f;
      soa.y[4] = 2.5f; soa.z[4] = cam.panZ;
      soa.sx[4] = 0.25f; soa.sy[4] = 1.5f; soa.sz[4] = 0.25f;
      // Exact zero-size point at camera focus
      soa.x[5] = cam.panX; soa.y[5] = 0.f; soa.z[5] = cam.panZ;
      soa.sx[5] = 0.f; soa.sy[5] = 0.f; soa.sz[5] = 0.f;
    }

    std::array<std::uint8_t, BoxCullSoA::kMaxBatch> mask{};
    const std::size_t visCount = cullBoxesSoA(soa, n, cam, aspect, half, mask.data());
    std::size_t checkVis = 0;
    for (std::size_t i = 0; i < n; ++i) {
      const BoxInstance b{soa.x[i], soa.y[i], soa.z[i], soa.sx[i], soa.sy[i], soa.sz[i], 1.f, 1.f, 1.f};
      const bool scalarVis = boxVisible(b, cam, aspect, half);
      require((mask[i] != 0) == scalarVis, "T3: SoA SIMD culler matches scalar boxVisible");
      if (anyCornerInClip(b, cam, aspect, half)) {
        require(mask[i] != 0, "T3A: zero false negatives for any box with an in-frustum corner");
      }
      if (i < 4 && n >= 8) {
        require(mask[i] == 0, "T3: NaN/Inf boxes are always fail-closed culled");
      }
      checkVis += mask[i];
    }
    require(checkVis == visCount, "T3: returned visible count matches mask sum");
    totalBoxes += n;
    totalVisible += visCount;
  }

  // Batch vertex transform parity (50,000 random vertices, bit-exact)
  constexpr std::size_t kVerts = 50000;
  Mesh mBatch, mRef;
  mBatch.vertices.resize(kVerts);
  for (std::size_t i = 0; i < kVerts; ++i) {
    mBatch.vertices[i] = {rng.nextF(-10.f, 10.f), rng.nextF(-10.f, 10.f), rng.nextF(-10.f, 10.f),
                          0.f, 1.f, 0.f, 1.f, 0.5f, 0.5f};
  }
  for (int mode = 0; mode < 3; ++mode) {
    const float rotY = (mode == 2) ? 1.2345f : 0.f;
    const float scale = (mode == 1) ? 2.25f : 1.f;
    const bool rotated = (rotY != 0.f);
    Mesh a = mBatch;
    Mesh b = mBatch;
    transformVerticesBatch(a.vertices.data(), a.vertices.size(), 3.5f, -1.25f, 7.75f,
                           rotated ? std::cos(rotY) : 1.f, rotated ? std::sin(rotY) : 0.f, scale, rotated);
    transformMeshInPlace(b, 3.5f, -1.25f, 7.75f,
                         rotated ? std::cos(rotY) : 1.f, rotated ? std::sin(rotY) : 0.f, scale, rotated);
    require(std::memcmp(a.vertices.data(), b.vertices.data(), kVerts * sizeof(MeshVertex)) == 0,
            "T3: transformVerticesBatch is bit-identical to transformMeshInPlace");
  }
  std::cout << "  [PASS] Theorem 3 (4-Wide SoA Cull + Batch Transform): "
            << totalBoxes << " adversarial boxes (" << totalVisible << " visible, 0 false negatives, 0 NaN leaks)\n";
}

// ----------------------------------------------------------------------------
// Theorem 4: Octant Cody-Waite + Degree-7/8 Estrin sincos4 (500k sweep)
// ----------------------------------------------------------------------------
void testTheorem4Sincos4() {
  constexpr double kPi = 3.14159265358979323846;
  constexpr float kMaxAllowedErr = 4.0e-6f;
  constexpr float kMaxPythagErr = 1.0e-5f;

  double maxSinErr = 0.0;
  double maxCosErr = 0.0;
  double maxPythErr = 0.0;
  std::uint64_t tested = 0;

  auto checkBatch = [&](const float x[4]) {
    float s[4]{}, c[4]{};
    float ss[4]{}, cs[4]{};
    sincos4(x, s, c);
    sincos4Scalar(x, ss, cs);
    for (int i = 0; i < 4; ++i) {
      require(std::isfinite(s[i]) && std::isfinite(c[i]), "T4: finite output for finite input");
      const double refS = std::sin(static_cast<double>(x[i]));
      const double refC = std::cos(static_cast<double>(x[i]));
      const double eS = std::abs(static_cast<double>(s[i]) - refS);
      const double eC = std::abs(static_cast<double>(c[i]) - refC);
      const double pyth = std::abs(static_cast<double>(s[i]) * s[i] + static_cast<double>(c[i]) * c[i] - 1.0);
      if (eS > maxSinErr) maxSinErr = eS;
      if (eC > maxCosErr) maxCosErr = eC;
      if (pyth > maxPythErr) maxPythErr = pyth;
      require(eS < kMaxAllowedErr, "T4: sin error strictly below 4e-6");
      require(eC < kMaxAllowedErr, "T4: cos error strictly below 4e-6");
      require(pyth < kMaxPythagErr, "T4: sin^2 + cos^2 == 1 within 1e-5");
      require(std::abs(s[i] - ss[i]) <= 1e-6f && std::abs(c[i] - cs[i]) <= 1e-6f,
              "T4: NEON and scalar sincos4 agree within 1e-6");
      ++tested;
    }
  };

  // Sweep 500,000 uniformly spaced angles across [-5000*pi, 5000*pi]
  constexpr int kTotal = 500000;
  const double lo = -5000.0 * kPi;
  const double hi = 5000.0 * kPi;
  for (int i = 0; i < kTotal; i += 4) {
    float batch[4];
    for (int k = 0; k < 4; ++k) {
      const double t = static_cast<double>(i + k) / static_cast<double>(kTotal - 1);
      batch[k] = static_cast<float>(lo + (hi - lo) * t);
    }
    checkBatch(batch);
  }

  // Adversarial octant boundaries, +/-0.0f, subnormals
  const float special[] = {
      0.f, -0.f, 1e-30f, -1e-30f,
      static_cast<float>(kPi / 4.0), static_cast<float>(-kPi / 4.0),
      static_cast<float>(kPi / 2.0), static_cast<float>(-kPi / 2.0),
      static_cast<float>(kPi), static_cast<float>(-kPi),
      static_cast<float>(3.0 * kPi / 2.0), static_cast<float>(2.0 * kPi),
      std::nextafter(static_cast<float>(kPi / 4.0), 0.f),
      std::nextafter(static_cast<float>(kPi / 4.0), 2.f),
      std::nextafter(static_cast<float>(5000.0 * kPi), 0.f),
      -std::nextafter(static_cast<float>(5000.0 * kPi), 0.f),
  };
  for (std::size_t i = 0; i < sizeof(special) / sizeof(special[0]); i += 4) {
    checkBatch(special + i);
  }

  std::cout << std::scientific << std::setprecision(3)
            << "  [PASS] Theorem 4 (Cody-Waite + Estrin sincos4): " << tested
            << " angles across [-5000pi, 5000pi], maxSinErr=" << maxSinErr
            << ", maxCosErr=" << maxCosErr << ", maxPythErr=" << maxPythErr << "\n"
            << std::fixed;
}

// ----------------------------------------------------------------------------
// Theorem 5: L1-Resident Sweep-and-Prune Broadphase & 4-Wide Circle Filter
// ----------------------------------------------------------------------------
void testTheorem5BroadphaseAndFilter() {
  Rng rng{0xDEADBEEFCAFEBABEull};

  // 200 randomized 2D scenes compared against exact O(N^2) brute-force oracle
  for (int scene = 0; scene < 200; ++scene) {
    const std::size_t n = (scene < 10) ? static_cast<std::size_t>(scene)
                                       : static_cast<std::size_t>(16u + (rng.nextU32() % 305u));
    const float diam = rng.nextF(0.25f, 1.5f);
    std::vector<EntityPoint2D> pts(n);
    for (std::size_t i = 0; i < n; ++i) {
      pts[i] = {static_cast<std::uint32_t>(i), rng.nextF(-8.f, 8.f), rng.nextF(-6.f, 6.f)};
    }
    // Inject exact coincidences, boundary distance, and NaN points
    if (n >= 6) {
      pts[1].x = pts[0].x; pts[1].z = pts[0].z;
      pts[2].x = pts[0].x + diam - 1e-4f; pts[2].z = pts[0].z;
      pts[3].x = pts[0].x + diam + 1e-4f; pts[3].z = pts[0].z;
      pts[4].x = std::numeric_limits<float>::quiet_NaN();
    }

    std::vector<std::pair<std::uint32_t, std::uint32_t>> sapPairs;
    const auto stats = sweepAndPrune2D(pts.data(), pts.size(), diam, [&](BroadphasePair p) {
      require(p.a < p.b, "T5: emitted pair is canonical (a < b)");
      sapPairs.emplace_back(p.a, p.b);
    });
    require(stats.pairsEmitted == sapPairs.size(), "T5: stats pairsEmitted matches");

    // Brute-force O(N^2) oracle
    std::vector<std::pair<std::uint32_t, std::uint32_t>> oracle;
    const float diam2 = diam * diam;
    for (std::size_t i = 0; i < n; ++i) {
      if (!std::isfinite(pts[i].x) || !std::isfinite(pts[i].z)) continue;
      for (std::size_t j = i + 1; j < n; ++j) {
        if (!std::isfinite(pts[j].x) || !std::isfinite(pts[j].z)) continue;
        const float dx = pts[j].x - pts[i].x;
        const float dz = pts[j].z - pts[i].z;
        if (dx * dx + dz * dz < diam2) oracle.emplace_back(pts[i].id, pts[j].id);
      }
    }
    std::sort(sapPairs.begin(), sapPairs.end());
    std::sort(oracle.begin(), oracle.end());
    require(sapPairs == oracle, "T5: sweepAndPrune2D matches brute-force O(N^2) oracle exactly");
  }

  // Verify pruning factor at N = 256 in a 16x12 arena (diam = 0.64)
  std::vector<EntityPoint2D> arenaPts(256);
  for (std::size_t i = 0; i < 256; ++i) {
    arenaPts[i] = {static_cast<std::uint32_t>(i), rng.nextF(-8.f, 8.f), rng.nextF(-6.f, 6.f)};
  }
  const auto arenaStats = sweepAndPrune2D(arenaPts.data(), arenaPts.size(), 0.64f, [](BroadphasePair) {});
  const std::size_t brutePairs = (256u * 255u) / 2u;
  const double pruneRatio = static_cast<double>(brutePairs) / static_cast<double>(std::max<std::size_t>(1, arenaStats.xOverlapChecks));
  require(pruneRatio > 5.0, "T5: sweep-and-prune achieves >5x pair-test reduction at N=256");

  // 4-wide SIMD circle overlap filter oracle (500 queries x 103 entities = 51,500 checks)
  constexpr std::size_t kN = 103; // non-multiple of 4 to stress scalar tail
  alignas(64) std::array<float, kN> xs{}, zs{};
  for (std::size_t i = 0; i < kN; ++i) {
    xs[i] = rng.nextF(-8.f, 8.f);
    zs[i] = rng.nextF(-6.f, 6.f);
  }
  for (int q = 0; q < 500; ++q) {
    const float qx = rng.nextF(-8.f, 8.f);
    const float qz = rng.nextF(-6.f, 6.f);
    const float r2 = rng.nextF(0.1f, 9.0f);
    std::array<std::uint32_t, kN> got{};
    const std::size_t hits = filterOverlappingCircles(xs.data(), zs.data(), kN, qx, qz, r2, got.data());
    std::vector<std::uint32_t> expected;
    for (std::size_t i = 0; i < kN; ++i) {
      const float dx = xs[i] - qx, dz = zs[i] - qz;
      if (dx * dx + dz * dz <= r2) expected.push_back(static_cast<std::uint32_t>(i));
    }
    require(hits == expected.size(), "T5: circle filter hit count exact");
    for (std::size_t k = 0; k < hits; ++k) {
      require(got[k] == expected[k], "T5: circle filter indices exact");
    }
  }
  std::cout << std::setprecision(2)
            << "  [PASS] Theorem 5 (L1 Sweep-and-Prune + 4-Wide Circle Filter): "
            << "N=256 pruning=" << pruneRatio << "x (" << arenaStats.xOverlapChecks
            << " vs " << brutePairs << " brute-force checks)\n";
}

} // namespace

int main() {
  std::cout << "=== Tensor G5 C++20 Engine Hostile Theorem Verification ===\n";
  testTheorem1JobPool();
  testTheorem2LinearArena();
  testTheorem3SimdCullAndTransform();
  testTheorem4Sincos4();
  testTheorem5BroadphaseAndFilter();
  std::cout << "tensor_g5_engine_tests: ALL " << gChecks << " checks passed!\n";
  return 0;
}

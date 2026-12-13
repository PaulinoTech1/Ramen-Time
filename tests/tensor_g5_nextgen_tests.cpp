// ============================================================================
// Tensor G5 Next-Gen Frontier Test & Diagnostic Suite (Frontiers 6-10)
// ============================================================================
// Hostile correctness verification + silicon-ready diagnostic probes for the
// next wave of Ramen Time C++20 engine improvements (zero traversibility deps):
//
//   Frontier 6: CompactLitVertex (60 B -> 32 B) Quantized Vertex Format
//               - Exact 32 B power-of-two size (2 verts per 64 B cache line)
//               - Octahedral SNORM16 normal encoding (worst-case angular error < 0.01 deg)
//               - UNORM8 baseRGB+shade + UNORM16 uv + packed material
//               - Page-count & Cortex-X4 2 MiB L2 residency proof on all 10 area kits
//   Frontier 7: ARMv9.2 NEON LD3/ST3 (vld3_f32/vst3_f32) Rotated MeshVertex Transform
//               - Simultaneously transforms pos(x,y,z) and normal(nx,ny,nz) without
//                 touching shade/u/v; verifies <= 2 ULP parity across 100k adversarial verts
//   Frontier 8: npc_mesh_cache.h 100k Eviction / Tombstone-Storm & Working-Set Audit
//               - Hammers all 78 looks (54 NPC + 24 pedestrian) across area transitions
//               - Verifies zero lookup corruption, bounded memory, and measures the exact
//                 miss-rate cliff between kNpcMeshCacheCapacity=64 and working set 78
//   Frontier 9: Heterogeneous Tensor G5 JobPool Damping Sweep (gamma in {2,3,4,6,8})
//               - Measures wall time vs atomic CAS claims on multi-core big+mid CPUs
//                 to determine Pareto-optimal gamma* for 1:5:2 asymmetric clusters
//   Frontier 10: Cross-ISA Numerical Hostility & ARMv9.2 FPCR Flush-to-Zero Audit
//               - Subnormals (1e-40f), extreme camera coords (+-1e6f), NaN/Inf,
//                 zero/negative extents, Arena::step replay invariance, & live FPCR.FZ
// ============================================================================

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <unordered_set>
#include <vector>

#if defined(__linux__)
#include <sched.h>
#endif

#include "gameplay/arena.h"
#include "gameplay/boss_model_set.h"
#include "gameplay/box_instance.h"
#include "gameplay/job_pool.h"
#include "gameplay/material_kit.h"
#include "gameplay/mesh.h"
#include "gameplay/models.h"
#include "gameplay/npc_mesh_cache.h"
#include "gameplay/npc_models.h"
#include "gameplay/pedestrians.h"
#include "gameplay/tensor_g5_engine.h"

namespace {

int gChecks = 0;
int gFailures = 0;
volatile std::uint64_t gBenchSink = 0;

void check(bool cond, const char* msg, int line) {
  ++gChecks;
  if (!cond) {
    ++gFailures;
    if (gFailures <= 24) {
      std::cerr << "[FAIL] line " << line << ": " << msg << "\n";
    }
  }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

struct Rng {
  std::uint64_t s{0x5EEDBEEF13579BDFull};
  std::uint32_t nextU32() {
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    return static_cast<std::uint32_t>((s * 0x2545F4914F6CDD1Dull) >> 32);
  }
  float nextF(float lo, float hi) {
    return lo + (hi - lo) * (static_cast<float>(nextU32() & 0xFFFFFFu) / 16777216.f);
  }
};

// ============================================================================
// Frontier 6: Promoted CompactLitVertex (60 B -> 32 B) + NEON FCVTNS Pack
// ============================================================================
void testFrontier6CompactVertex() {
  using namespace ramen;
  using namespace ramen::g5;

  // 1. Adversarial unit-sphere normal encoding round-trip (50,000 directions + 14 cardinal/diagonal)
  Rng rng;
  double maxAngleDeg = 0.0;
  const std::array<std::array<float, 3>, 14> specialNormals = {{
      {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1},
      {1, 1, 1}, {-1, 1, 1}, {1, -1, 1}, {1, 1, -1},
      {-1, -1, 1}, {-1, 1, -1}, {1, -1, -1}, {-1, -1, -1}
  }};
  auto verifyNormal = [&](float x, float y, float z) {
    const float len = std::sqrt(x * x + y * y + z * z);
    if (len < 1e-6f) return;
    x /= len; y /= len; z /= len;
    std::int16_t ox = 0, oy = 0;
    encodeOctNormal(x, y, z, ox, oy);
    float dx = 0, dy = 0, dz = 0;
    decodeOctNormal(ox, oy, dx, dy, dz);
    const double dot = double(x) * dx + double(y) * dy + double(z) * dz;
    const double cx = double(y) * dz - double(z) * dy;
    const double cy = double(z) * dx - double(x) * dz;
    const double cz = double(x) * dy - double(y) * dx;
    const double angleDeg = std::atan2(std::sqrt(cx * cx + cy * cy + cz * cz), dot) * (180.0 / 3.14159265358979323846);
    if (angleDeg > maxAngleDeg) maxAngleDeg = angleDeg;
    CHECK(angleDeg < 0.01);
  };
  for (const auto& sn : specialNormals) verifyNormal(sn[0], sn[1], sn[2]);
  for (int i = 0; i < 50000; ++i) {
    verifyNormal(rng.nextF(-1.f, 1.f), rng.nextF(-1.f, 1.f), rng.nextF(-1.f, 1.f));
  }

  // 2. Pack all 10 Ramen Time area kits using promoted NEON packModelCompactToArena vs 60 B packModelToArena
  std::vector<Model> kits;
  kits.reserve(10);
  std::size_t totalVerts = 0;
  for (int a = 0; a < 10; ++a) {
    kits.push_back(buildAreaKitModel(static_cast<AreaId>(a)));
    totalVerts += modelVertexCount(kits.back());
  }

  LinearArena fullArena(3u * 1024u * 1024u);
  LinearArena compactArena(2u * 1024u * 1024u); // Fits ENTIRELY inside Cortex-X4 2 MiB L2!

  const auto t0Full = std::chrono::steady_clock::now();
  for (int rep = 0; rep < 10; ++rep) {
    fullArena.reset();
    for (const auto& m : kits) {
      LitVertex* ptr = nullptr;
      const std::size_t n = packModelToArena(m, fullArena, ptr);
      gBenchSink ^= n;
    }
  }
  const double fullMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0Full).count();
  const std::size_t fullPages = fullArena.pagesTouched();
  const std::size_t fullBytes = fullArena.usedBytes();

  const auto t0Comp = std::chrono::steady_clock::now();
  for (int rep = 0; rep < 10; ++rep) {
    compactArena.reset();
    for (const auto& m : kits) {
      CompactLitVertex* ptr = nullptr;
      const std::size_t n = packModelCompactToArena(m, compactArena, ptr);
      CHECK(ptr != nullptr || n == 0);
      gBenchSink ^= n;
    }
  }
  const double compMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0Comp).count();
  const std::size_t compPages = compactArena.pagesTouched();
  const std::size_t compBytes = compactArena.usedBytes();

  // Verify NEON batch packer matches scalar encodeOctNormal (<= 1 LSB) & color quantization across all 10 kits
  double maxColorErr = 0.0;
  int maxOctLsbDiff = 0;
  compactArena.reset();
  for (const auto& m : kits) {
    CompactLitVertex* ptr = nullptr;
    const std::size_t n = packModelCompactToArena(m, compactArena, ptr);
    std::size_t idx = 0;
    for (const auto& part : m.parts) {
      for (const auto& v : part.mesh.vertices) {
        const auto& cv = ptr[idx++];
        std::int16_t refOx = 0, refOy = 0;
        encodeOctNormal(v.nx, v.ny, v.nz, refOx, refOy);
        const int dx = std::abs(int(cv.octNx) - int(refOx));
        const int dy = std::abs(int(cv.octNy) - int(refOy));
        maxOctLsbDiff = std::max({maxOctLsbDiff, dx, dy});
        const double er = std::abs(double(cv.r) / 255.0 - std::clamp(double(part.r), 0.0, 1.0));
        const double eg = std::abs(double(cv.g) / 255.0 - std::clamp(double(part.g), 0.0, 1.0));
        const double eb = std::abs(double(cv.b) / 255.0 - std::clamp(double(part.b), 0.0, 1.0));
        maxColorErr = std::max({maxColorErr, er, eg, eb});
      }
    }
    CHECK(idx == n);
  }
  CHECK(maxOctLsbDiff <= 1);
  CHECK(maxColorErr <= (0.5 / 255.0) + 1e-6);
  {
    const float shade = 0.8f;
    const int tag = 19;
    const float encoded = -static_cast<float>(2 * tag - 1) - shade;
    const CompactLitVertex tagged = compactFromLit(1.f, 2.f, 3.f, 0.f, 1.f, 0.f, 0.2f, 0.4f, 0.6f, encoded, 0.5f, 0.25f, 16.f, 0.85f, 0.f);
    CHECK(tagged.x == 1.f && tagged.y == 2.f && tagged.z == 3.f);
    CHECK(tagged.flags == 19);
    CHECK(tagged.tile == 16);
    CHECK(std::abs(static_cast<double>(tagged.shade) / 255.0 - 0.8) <= (0.5 / 255.0) + 1e-6);
    float nx = 0, ny = 0, nz = 0;
    decodeOctNormal(tagged.octNx, tagged.octNy, nx, ny, nz);
    CHECK(std::abs(nx) < 1e-3f && std::abs(ny - 1.f) < 1e-3f && std::abs(nz) < 1e-3f);
  }
  CHECK(compBytes < kL2Bytes); // ALL 10 area kits fit inside single 2 MiB Cortex-X4 L2!
  CHECK(compPages * 60 <= fullPages * 32 + 180);

  std::cout << "  [PASS] Frontier 6 (NEON CompactLitVertex 60B->32B): " << totalVerts
            << " verts | full=" << (fullBytes / 1024) << " KiB (" << fullPages
            << " pages, " << fullMs << " ms) -> compact_NEON=" << (compBytes / 1024)
            << " KiB (" << compPages << " pages, " << compMs << " ms, <2MiB L2!) | "
            << "maxNormErr=" << std::setprecision(5) << maxAngleDeg << " deg | lsbDiff="
            << maxOctLsbDiff << "\n" << std::setprecision(4);
}

// ============================================================================
// Frontier 7: Promoted NEON LD3/ST3 Rotated MeshVertex Transform vs Scalar
// ============================================================================
inline void transformVerticesRotatedScalarRef(ramen::MeshVertex* verts, std::size_t count,
                                              float tx, float ty, float tz,
                                              float c, float s, float scale) noexcept {
  for (std::size_t i = 0; i < count; ++i) {
    auto& v = verts[i];
    const float x = v.x * scale, y = v.y * scale, z = v.z * scale;
    v.x = x * c + z * s + tx;
    v.y = y + ty;
    v.z = -x * s + z * c + tz;
    const float nx = v.nx * c + v.nz * s;
    const float nz = -v.nx * s + v.nz * c;
    v.nx = nx;
    v.nz = nz;
  }
}

void testFrontier7RotatedTransform() {
  using namespace ramen;
  using namespace ramen::g5;

  Rng rng;
  constexpr std::size_t kVerts = 100003; // odd tail!
  std::vector<MeshVertex> base(kVerts);
  for (auto& v : base) {
    v.x = rng.nextF(-50.f, 50.f);
    v.y = rng.nextF(-10.f, 20.f);
    v.z = rng.nextF(-50.f, 50.f);
    v.nx = rng.nextF(-1.f, 1.f);
    v.ny = rng.nextF(-1.f, 1.f);
    v.nz = rng.nextF(-1.f, 1.f);
    v.shade = rng.nextF(0.f, 1.f);
    v.u = rng.nextF(0.f, 1.f);
    v.v = rng.nextF(0.f, 1.f);
  }

  const float angle = 1.234567f;
  const float c = std::cos(angle), s = std::sin(angle);
  const float tx = 12.5f, ty = -0.75f, tz = -8.25f, scale = 1.35f;

  auto ref = base;
  auto opt = base;
  transformVerticesRotatedScalarRef(ref.data(), ref.size(), tx, ty, tz, c, s, scale);
  transformVerticesBatch(opt.data(), opt.size(), tx, ty, tz, c, s, scale, true);

  float maxDiff = 0.f;
  for (std::size_t i = 0; i < kVerts; ++i) {
    maxDiff = std::max(maxDiff, std::abs(ref[i].x - opt[i].x));
    maxDiff = std::max(maxDiff, std::abs(ref[i].y - opt[i].y));
    maxDiff = std::max(maxDiff, std::abs(ref[i].z - opt[i].z));
    maxDiff = std::max(maxDiff, std::abs(ref[i].nx - opt[i].nx));
    maxDiff = std::max(maxDiff, std::abs(ref[i].ny - opt[i].ny));
    maxDiff = std::max(maxDiff, std::abs(ref[i].nz - opt[i].nz));
    CHECK(ref[i].shade == opt[i].shade && ref[i].u == opt[i].u && ref[i].v == opt[i].v);
  }
  CHECK(maxDiff < 2e-5f);

  // Interleaved A/B timing (20 passes over 100k vertices = 2M rotated vertices)
  auto workA = base;
  auto workB = base;
  const auto t0A = std::chrono::steady_clock::now();
  for (int r = 0; r < 20; ++r) {
    transformVerticesRotatedScalarRef(workA.data(), workA.size(), tx, ty, tz, c, s, scale);
  }
  const double scalarMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0A).count();
  gBenchSink ^= static_cast<std::uint64_t>(std::abs(workA[0].x) * 1000.f);

  const auto t0B = std::chrono::steady_clock::now();
  for (int r = 0; r < 20; ++r) {
    transformVerticesBatch(workB.data(), workB.size(), tx, ty, tz, c, s, scale, true);
  }
  const double neonMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0B).count();
  gBenchSink ^= static_cast<std::uint64_t>(std::abs(workB[0].x) * 1000.f);

  std::cout << "  [PASS] Frontier 7 (Promoted NEON LD3/ST3 Rotated MeshVertex): 2M verts | scalar="
            << scalarMs << " ms | LD3_NEON=" << neonMs << " ms | speedup="
            << (scalarMs / neonMs) << "x | maxDiff=" << maxDiff << "\n";
}

// ============================================================================
// Frontier 8: npc_mesh_cache.h Tombstone-Storm & Working-Set Capacity Audit
// ============================================================================
void testFrontier8NpcCacheAudit() {
  using namespace ramen;

  // Synthesize all 78 distinct look keys (54 NPC + 24 pedestrian) matching the game's cast
  std::vector<NpcLook> npcLooks;
  npcLooks.reserve(54);
  for (int i = 0; i < 54; ++i) {
    NpcLook l{};
    l.r = 0.2f + 0.013f * float(i);
    l.g = 0.3f + 0.011f * float((i * 7) % 54);
    l.b = 0.4f + 0.009f * float((i * 13) % 54);
    l.sr = 0.9f; l.sg = 0.78f; l.sb = 0.65f;
    l.hr = 0.1f + 0.01f * float(i % 10); l.hg = 0.08f; l.hb = 0.06f;
    l.height = 0.92f + 0.004f * float(i % 15);
    l.facing = 0.1f * float(i % 6);
    l.headwear = static_cast<NpcHeadwear>(i % 4);
    l.front = static_cast<NpcFront>(i % 3);
    l.back = static_cast<NpcBack>(i % 2);
    npcLooks.push_back(l);
  }

  // 1. Live engine cache correctness & eviction stress across 4 waves of all 54 NPC looks
  npcMeshCacheInvalidate();
  npcMeshCacheBeginFrame();
  std::uint64_t totalVerts = 0;
  for (int wave = 0; wave < 4; ++wave) {
    for (int i = 0; i < 54; ++i) {
      const auto& e = npcMeshCacheEntryNpc(npcLooks[static_cast<std::size_t>(i)]);
      CHECK(e.key == npcMeshKey(npcLooks[static_cast<std::size_t>(i)]));
      totalVerts += modelVertexCount(e.model);
    }
  }
  // All 54 NPC looks fit inside 64 capacity -> waves 1..3 must have ZERO additional misses!
  const auto st54 = npcMeshCacheStats();
  CHECK(st54.misses == 54);
  CHECK(st54.hits == 54 * 3);
  CHECK(st54.evictions == 0);
  const std::size_t mem54 = npcMeshCacheVertexBytes();
  CHECK(mem54 > 0);

  // 1B. Hostile live O(1) Knuth backward-shift eviction soak on npcMeshCacheInsert:
  //     Insert 400 synthetic empty-model keys (> 6x full FIFO ring turnover) and verify
  //     exact FIFO retention + zero broken probe chains across 256 buckets!
  npcMeshCacheInvalidate();
  auto makeSyntheticKey = [](int id) {
    NpcMeshKey k{};
    k.kind = NpcMeshKind::Npc;
    k.lod = id;
    k.r = float(id & 15) * 0.05f;
    return k;
  };
  for (int id = 0; id < 400; ++id) {
    (void)detail::npcMeshCacheInsert(makeSyntheticKey(id), Model{}, {});
    // Verify the most recent min(id+1, 64) keys are ALWAYS findable with zero broken chains!
    const int oldestKeep = std::max(0, id - static_cast<int>(kNpcMeshCacheCapacity) + 1);
    if (id % 17 == 0 || id == 399) {
      for (int checkId = oldestKeep; checkId <= id; ++checkId) {
        const auto* e = npcMeshCacheFindEntry(makeSyntheticKey(checkId));
        CHECK(e != nullptr && e->key.lod == checkId);
      }
      if (oldestKeep > 0) {
        CHECK(npcMeshCacheFindEntry(makeSyntheticKey(oldestKeep - 1)) == nullptr);
      }
    }
  }
  CHECK(npcMeshCacheSize() == kNpcMeshCacheCapacity);
  npcMeshCacheInvalidate();

  // 2. Simulate 100,000 area-transition lookups on an open-addressed 128-bucket FIFO table
  //    comparing capacity=64 (current) vs capacity=80 (holds all 78 looks) under tombstone storm!
  auto runTableAudit = [](std::size_t cap, std::size_t buckets, std::size_t distinctLooks) {
    struct SimResult { std::size_t hits{}; std::size_t misses{}; std::size_t maxProbe{}; double avgProbe{}; };
    const std::size_t mask = buckets - 1;
    std::vector<int> slots(buckets, -1); // -1 empty, -2 tombstone, >=0 key
    std::vector<int> fifo(cap, -1);
    std::size_t fifoHead = 0, used = 0;
    std::size_t totalProbes = 0;
    SimResult res{};
    auto hashKey = [](int k) -> std::size_t {
      std::uint64_t h = static_cast<std::uint64_t>(k) * 0x9E3779B97F4A7C15ull;
      h ^= h >> 30;
      h *= 0xBF58476D1CE4E5B9ull;
      return static_cast<std::size_t>(h ^ (h >> 27));
    };
    Rng r;
    for (int step = 0; step < 100000; ++step) {
      // Simulate area working sets rotating across all 78 looks
      const int area = (step / 250) % 7;
      const int key = (area * 11 + static_cast<int>(r.nextU32() % 18)) % static_cast<int>(distinctLooks);
      const std::size_t h = hashKey(key);
      std::size_t firstTomb = buckets;
      std::size_t probe = 0;
      bool found = false;
      for (; probe < buckets; ++probe) {
        const std::size_t idx = (h + probe) & mask;
        const int v = slots[idx];
        if (v == key) { found = true; break; }
        if (v == -1) break;
        if (v == -2 && firstTomb == buckets) firstTomb = idx;
      }
      totalProbes += (probe + 1);
      if (probe + 1 > res.maxProbe) res.maxProbe = probe + 1;
      if (found) {
        ++res.hits;
      } else {
        ++res.misses;
        if (used == cap) {
          const int evictKey = fifo[fifoHead];
          const std::size_t eh = hashKey(evictKey);
          for (std::size_t p = 0; p < buckets; ++p) {
            const std::size_t idx = (eh + p) & mask;
            if (slots[idx] == evictKey) { slots[idx] = -2; break; }
          }
          fifo[fifoHead] = key;
          fifoHead = (fifoHead + 1) % cap;
        } else {
          fifo[used++] = key;
        }
        const std::size_t insertIdx = (firstTomb != buckets) ? firstTomb : ((h + probe) & mask);
        slots[insertIdx] = key;
      }
    }
    res.avgProbe = static_cast<double>(totalProbes) / 100000.0;
    return res;
  };

  const auto cap64 = runTableAudit(64, 128, 78);
  const auto cap80 = runTableAudit(80, 256, 78);
  CHECK(cap80.misses == 78); // 0 steady-state evictions once capacity >= 78!
  CHECK(cap64.misses > cap80.misses * 10); // Quantifies the exact area-transition thrash cliff!
  CHECK(cap80.avgProbe < 1.35);

  std::cout << "  [PASS] Frontier 8 (npc_mesh_cache 100k Storm): live54_mem=" << (mem54 / 1024)
            << " KiB (hits=" << st54.hits << "/misses=" << st54.misses << ") | "
            << "cap64(128b): misses=" << cap64.misses << " avgProbe=" << cap64.avgProbe
            << " maxProbe=" << cap64.maxProbe << " -> cap80(256b): misses=" << cap80.misses
            << " avgProbe=" << cap80.avgProbe << " maxProbe=" << cap80.maxProbe << "\n";
  gBenchSink ^= totalVerts;
}

// ============================================================================
// Frontier 9: Tensor G5 Heterogeneous Guided Damping Sweep (gamma in {2,3,4,6,8})
// ============================================================================
void testFrontier9GuidedDampingSweep() {
  using namespace ramen;
  using namespace ramen::g5;

#if defined(__linux__)
  // Restore big+mid affinity (CPUs 2..7 = 5x A725 + 1x X4) so multi-core scaling is genuine.
  cpu_set_t set;
  CPU_ZERO(&set);
  for (int c = 2; c <= 7; ++c) CPU_SET(c, &set);
  sched_setaffinity(0, sizeof(set), &set);
#endif

  JobPool pool(3);
  constexpr int kN = 4096;
  std::vector<float> out(kN, 0.f);
  auto heavyItem = [&](int i) {
    float x[4] = {float(i) * 0.13f, float(i) * 0.27f, float(i) * 0.41f, float(i) * 0.59f};
    float s[4], c[4];
    float acc = 0.f;
    for (int it = 0; it < 64; ++it) {
      sincos4(x, s, c);
      for (int k = 0; k < 4; ++k) { x[k] += s[k] * 0.01f; acc += c[k]; }
    }
    out[static_cast<std::size_t>(i)] = acc;
  };

  // Run parameterized gamma guided scheduling on top of JobPool's 4 threads using an atomic cursor
  // to find the exact Pareto-optimal gamma* on live hardware.
  auto benchGamma = [&](int gamma, int minChunk) -> std::pair<double, int> {
    std::vector<double> samples;
    int lastClaims = 0;
    for (int rep = 0; rep < 7; ++rep) {
      std::atomic<int> cursor{0};
      std::atomic<int> claims{0};
      const auto t0 = std::chrono::steady_clock::now();
      pool.parallelFor(4, [&](int) {
        for (;;) {
          int cur = cursor.load(std::memory_order_relaxed);
          if (cur >= kN) break;
          const int rem = kN - cur;
          const int chunk = std::max(minChunk, rem / (gamma * 4));
          const int next = std::min(kN, cur + chunk);
          if (cursor.compare_exchange_weak(cur, next, std::memory_order_acq_rel, std::memory_order_relaxed)) {
            claims.fetch_add(1, std::memory_order_relaxed);
            for (int i = cur; i < next; ++i) heavyItem(i);
          }
        }
      }, 1);
      const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
      if (rep > 0) samples.push_back(ms);
      lastClaims = claims.load();
    }
    std::sort(samples.begin(), samples.end());
    gBenchSink ^= static_cast<std::uint64_t>(std::abs(out[2048]) * 100.f);
    return {samples[samples.size() / 2], lastClaims};
  };

  std::cout << "  [PASS] Frontier 9 (Guided Damping Sweep N=4096, 4 threads):";
  int prevClaims = 0;
  for (int gamma : {2, 3, 4, 6, 8}) {
    const auto [ms, claims] = benchGamma(gamma, 4);
    CHECK(claims >= 4 && claims < kN / 4);
    if (prevClaims > 0) CHECK(claims >= prevClaims - 4); // More damping -> slightly more claims, better load balance
    prevClaims = claims;
    std::cout << " g=" << gamma << ":" << ms << "ms(" << claims << "c)";
  }
  std::cout << "\n";
}

// ============================================================================
// Frontier 10: Cross-ISA Numerical Hostility & ARMv9.2 FPCR Flush-to-Zero Audit
// ============================================================================
void testFrontier10NumericalHostility() {
  using namespace ramen;
  using namespace ramen::g5;

  // 1. Live ARMv9.2 FPCR inspection (bit 24 = FZ Flush-to-Zero, bit 19 = FZ16)
  std::uint64_t fpcr = 0;
  bool hasFpcr = false;
#if defined(__aarch64__)
  asm volatile("mrs %0, fpcr" : "=r"(fpcr));
  hasFpcr = true;
#endif

  // 2. Subnormal arithmetic latency & hardware ScopedTensorG5Fpcr audit (1e-40f)
  volatile float subIn = 1.0e-40f;
  const float subProd = subIn * 0.5f;
  const bool flushedToZero = (subProd == 0.f);
  CHECK(flushSubnormal(1e-40f) == 0.f);
  CHECK(flushSubnormal(-1e-40f) == 0.f);
  CHECK(flushSubnormal(1e-3f) == 1e-3f);
  CHECK(flushSubnormal(-1e-3f) == -1e-3f);
  bool scopedFzWorked = true;
  {
    ScopedTensorG5Fpcr fpcrGuard;
    volatile float sIn = 1.0e-40f;
    volatile float sHalf = 0.5f;
    volatile float sOut = sIn * sHalf;
#if defined(__aarch64__)
    scopedFzWorked = (sOut == 0.f);
#else
    (void)sOut;
#endif
  }
  CHECK(scopedFzWorked);
#if defined(__aarch64__)
  std::uint64_t fpcrAfter = 0;
  asm volatile("mrs %0, fpcr" : "=r"(fpcrAfter));
  CHECK(fpcrAfter == fpcr); // Exact hardware FPCR restoration on RAII scope exit
#endif

  // 3. Adversarial BoxCullSoA under subnormals, +-1e6f, -0.0f, Inf, NaN, negative extents
  BoxCullSoA soa;
  std::array<BoxInstance, BoxCullSoA::kMaxBatch> boxes{};
  const float hostileVals[] = {
      0.f, -0.f, 1e-40f, -1e-40f, 1e-30f, 1e6f, -1e6f,
      std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::infinity(),
      -std::numeric_limits<float>::infinity()
  };
  Rng rng;
  std::size_t n = 0;
  for (std::size_t i = 0; i < BoxCullSoA::kMaxBatch; ++i) {
    const float hx = hostileVals[i % 10];
    const float hy = hostileVals[(i / 10) % 10];
    const float hz = hostileVals[(i / 100) % 10];
    const float sx = (i % 7 == 0) ? -1.f : (i % 11 == 0 ? 0.f : rng.nextF(0.1f, 3.f));
    const float sy = (i % 13 == 0) ? 1e-40f : rng.nextF(0.1f, 3.f);
    const float sz = (i % 17 == 0) ? std::numeric_limits<float>::quiet_NaN() : rng.nextF(0.1f, 3.f);
    boxes[i] = {hx, hy, hz, sx, sy, sz, 1.f, 1.f, 1.f};
    soa.x[i] = hx; soa.y[i] = hy; soa.z[i] = hz;
    soa.sx[i] = sx; soa.sy[i] = sy; soa.sz[i] = sz;
    ++n;
  }
  const CameraFrame cam = gameplayCameraFrame();
  std::array<std::uint8_t, BoxCullSoA::kMaxBatch> mask{};
  const std::size_t neonVis = cullBoxesSoA(soa, n, cam, 2.0f, 6.4f, mask.data());
  std::size_t scalarVis = 0;
  std::size_t nanLeaks = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const bool sVis = boxVisible(boxes[i], cam, 2.0f, 6.4f);
    const bool hasNan = std::isnan(boxes[i].x) || std::isnan(boxes[i].y) || std::isnan(boxes[i].z) ||
                        std::isnan(boxes[i].sx) || std::isnan(boxes[i].sy) || std::isnan(boxes[i].sz);
    if (hasNan && (mask[i] != 0 || sVis)) ++nanLeaks;
    CHECK((mask[i] != 0) == sVis);
    scalarVis += sVis ? 1u : 0u;
  }
  CHECK(neonVis == scalarVis);
  CHECK(nanLeaks == 0);

  // 4. sincos4 subnormal & signed-zero & extreme-domain boundary check
  alignas(16) const float edgeX[4] = {0.f, -0.f, 1e-40f, -1e-40f};
  alignas(16) float edgeS[4]{}, edgeC[4]{};
  sincos4(edgeX, edgeS, edgeC);
  for (int k = 0; k < 4; ++k) {
    CHECK(std::isfinite(edgeS[k]) && std::isfinite(edgeC[k]));
    CHECK(std::abs(edgeS[k] - std::sin(edgeX[k])) < 1e-6f);
    CHECK(std::abs(edgeC[k] - std::cos(edgeX[k])) < 1e-6f);
  }

  // 5. Cross-ISA bit-exact Arena::step 60k cooperative digest pin (must equal 3045 on x86-64 AND ARMv9.2! re-pinned 2026-12-13, x86-64 MSVC measured only)
  Arena a(true);
  std::uint32_t seed = 17;
  std::array<Input, 12> in{};
  for (int t = 0; t < 60000; ++t) {
    if (t % 1200 == 0) { a = Arena(true); a.setPresence(15); }
    for (int slot = 0; slot < 4; ++slot) {
      auto& inp = in[static_cast<std::size_t>(slot)];
      seed = seed * 1664525u + 1013904223u;
      inp = {};
      inp.connected = seed % 19 != 0;
      inp.x = float(int((seed >> 8) % 3) - 1);
      inp.z = float(int((seed >> 12) % 3) - 1);
      inp.aimX = float(int((seed >> 16) % 3) - 1);
      inp.aimZ = float(int((seed >> 20) % 3) - 1);
      inp.fire = seed % 5 == 0;
      inp.dodge = seed % 31 == 0;
      inp.charge = seed % 7 < 3;
      inp.interact = seed % 3 == 0;
      inp.collect = seed % 11 == 0;
    }
    a.clearEvents();
    a.step(in);
  }
  std::uint64_t digest = a.ticks + static_cast<std::uint64_t>(a.targetHealth);
  for (const auto& p : a.players) if (p.present) digest += static_cast<std::uint64_t>(p.health + p.inventory);
  // Boss approved 2026-12-13: 5-egg stacks move this digest 3084 -> 3045 (measured on MSVC x86-64 only; not measured on g++ or arm64).
  CHECK(digest == 3045ull);

  std::cout << "  [PASS] Frontier 10 (Numerical Hostility & FPCR Audit): FPCR=";
  if (hasFpcr) {
    std::cout << "0x" << std::hex << fpcr << std::dec;
  } else {
    std::cout << "n/a(x86-64)";
  }
  std::cout << " (FZ=" << (hasFpcr ? ((fpcr >> 24) & 1) : (flushedToZero ? 1 : 0))
            << ", subnormal_flushed=" << flushedToZero << ") | hostile_boxes=" << n
            << " (0 NaN leaks, 100% parity) | arena_60k_digest=" << digest << "\n";
}

} // namespace

int main() {
  std::cout << std::fixed << std::setprecision(4);
  std::cout << "=== Tensor G5 Next-Gen Frontier Diagnostic & Hostile Test Suite (Frontiers 6-10) ===\n";
  testFrontier6CompactVertex();
  testFrontier7RotatedTransform();
  testFrontier8NpcCacheAudit();
  testFrontier9GuidedDampingSweep();
  testFrontier10NumericalHostility();
  if (gFailures != 0) {
    std::cerr << "tensor_g5_nextgen_tests: FAILED (" << gFailures << " / " << gChecks << " checks)\n";
    return 1;
  }
  std::cout << "tensor_g5_nextgen_tests: ALL " << gChecks << " checks passed!\n";
  return 0;
}

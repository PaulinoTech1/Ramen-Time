// Operation Mathematical Advantage, Phase 1: GPU-resident hierarchical
// animation, design plus isolated experiment.
//
// This suite verifies the experiment in gameplay/experiments/
// gpu_resident_npc.h against the LIVE builders and caches. It changes
// no production behavior: no production file includes the experiment
// header, and every assertion here compares the proposed shader-side
// pose against the current CPU pose (poseNpcModel /
// posePedestrianModel) or measures the slot-table simulation.
//
// Sections:
//  1. Tag scheme: encode/decode round-trip, tag-7 semantics, the
//     tag-0 trap (the naive 0/1 mapping provably fails).
//  2. Look properties: shade range and bob-weight values across all
//     78 looks (the tag encoding's preconditions).
//  3. Pose equivalence: the shader mirror vs the CPU pose for every
//     look, facing, and tick sample. Bounds are pinned from the
//     measured maxima with margin; the maxima are printed.
//  4. Bob behavior: planted vertices are bit-identical across a bob
//     sweep; bobbing vertices track the bob uniform.
//  5. Skeletal collapse: the two-joint blend equals the rigid result
//     at binary weights, at strictly higher arithmetic cost.
//  6. Crowd equivalence: per-figure resident draws reproduce the
//     merged crowd model vertex for vertex.
//  7. Slot budget: per-look vertex counts, residency bytes for the
//     full cast, and a capacity sweep over the 78-look sequence.
//  8. Frame simulation: scenarios B and E, current vs resident, over
//     60 frames: cumulative upload, steady upload, command counts,
//     and pose-time benchmarks. Timings are host medians, printed,
//     never asserted. GPU time is unmeasured and never claimed.
//  9. Boss tick-dependence probe: which boss builders read ticks,
//     and how much geometry moves per tick. Grounds the boss
//     caching section of the design doc.
//
// Deterministic: identical runs print identical counts. Timings vary
// and are never asserted.
#include <array>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>

#include "gameplay/bosses/regional_models_a.h"
#include "gameplay/bosses/regional_models_b.h"
#include "gameplay/bosses/regional_models_c.h"
#include "gameplay/bosses/susano_model.h"
#include "gameplay/experiments/gpu_resident_npc.h"
#include "gameplay/models.h"
#include "gameplay/npc_benchmark.h"
#include "gameplay/npc_mesh_cache.h"
#include "gameplay/npc_models.h"
#include "gameplay/opening.h"
#include "gameplay/pedestrians.h"
#include "gameplay/walkup_speakers.h"
#include "gameplay/worcester_npcs.h"

namespace {
using namespace ramen;
using namespace ramen::experiment;

long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "mathadv_phase1 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
volatile std::uint64_t sink = 0;

constexpr int kTicks = 600;
constexpr std::size_t kScratchCapacity = 8190;  // GpuScene::capacity

std::size_t modelVerts(const Model& m) {
  std::size_t n = 0;
  for (const auto& p : m.parts) n += p.mesh.vertices.size();
  return n;
}
std::uint64_t modelDigest(const Model& m) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&](std::uint32_t v) {
    h ^= v;
    h *= 1099511628211ull;
  };
  auto mixf = [&](float f) {
    std::uint32_t b = 0;
    std::memcpy(&b, &f, sizeof(b));
    mix(b);
  };
  for (const auto& p : m.parts) {
    mixf(p.r);
    mixf(p.g);
    mixf(p.b);
    for (const auto& v : p.mesh.vertices) {
      mixf(v.x);
      mixf(v.y);
      mixf(v.z);
      mixf(v.nx);
      mixf(v.ny);
      mixf(v.nz);
      mixf(v.shade);
    }
  }
  return h;
}
template <typename F>
double benchPerIter(F&& body, int reps, std::uint64_t& digestOut) {
  for (int i = 0; i < 5; i++) digestOut ^= body(i);  // warmup
  double best = 1e9;
  for (int r = 0; r < 5; r++) {
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < reps; i++) digestOut ^= body(i);
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / reps;
    if (ms < best) best = ms;
  }
  return best;
}

// All 54 NPC/walk-up looks, the Phase 0 capacity-probe enumeration.
std::vector<NpcLook> allNpcLooks() {
  std::vector<NpcLook> looks;
  for (int i = 0; i < kNpcCount; i++) looks.push_back(npcLook(static_cast<NpcId>(i)));
  for (int i = 0; i < 4; i++) looks.push_back(southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)));
  looks.push_back(marketRegularLook());
  looks.push_back(marketCookLook());
  looks.push_back(couplePartnerLook());
  for (int i = 0; i < kWalkupSpeakerCount; i++) looks.push_back(walkupLook(i));
  return looks;
}

// ---- Section 1: the tag scheme ------------------------------------
void tagSchemeTests() {
  std::cout << "--- 1: tag scheme (encode/decode, tag-7 semantics, tag-0 trap) ---\n";
  // Encode/decode round-trip for every tag the shader can see and a
  // shade sweep: the mirror must recover the tag and the shade.
  const float shades[] = {0.f, 0.125f, 0.5f, 0.85f, 0.999f, 1.f};
  float maxShadeErr = 0.f;
  for (int tag = 1; tag <= 7; tag++) {
    for (float s : shades) {
      const float enc = actorShade(s, tag);
      LitVertex v{};
      v.shade = enc;
      const auto posed = residentShaderPose(v, 0.f, 0.f, 0.f, 0.f, 1.f);
      // Decode check via the recovered material shade: the mirror
      // recomputes it from the encoded value exactly as the shader.
      const float err = std::fabs(posed.materialShade - s);
      if (err > maxShadeErr) maxShadeErr = err;
      require(err < 1e-5f, "tag round-trip: material shade recovers within 1e-5");
    }
  }
  std::cout << "MATHADV P1 tag_roundtrip max_shade_decode_err=" << maxShadeErr << "\n";
  require(residentTagForWeight(0) == 7, "planted weight maps to tag 7");
  require(residentTagForWeight(1) == 1, "bobbing weight maps to tag 1");

  // Tag 7 semantics on one vertex: rotates with facing, translates,
  // never bobs, never swings. Facing 90 degrees, bob 0.05.
  LitVertex v{};
  v.x = 1.f;
  v.z = 0.f;
  v.nx = 1.f;
  v.shade = residentShade(0.8f, 0);
  const auto p7 = residentShaderPose(v, 10.f, 20.f, 0.05f, 1.f, 0.f);
  require(std::fabs(p7.x - 10.f) < 1e-6f && std::fabs(p7.z - 19.f) < 1e-6f,
          "tag 7: (1,0) rotated 90deg about Y lands at (0,-1) + translation");
  require(std::fabs(p7.y - 0.f) < 1e-6f, "tag 7: no bob added");
  require(std::fabs(p7.nx - 0.f) < 1e-6f && std::fabs(p7.nz + 1.f) < 1e-6f,
          "tag 7: normal rotates with the vertex");
  // Tag 1 on the same vertex: same rotation, plus the bob.
  v.shade = residentShade(0.8f, 1);
  const auto p1 = residentShaderPose(v, 10.f, 20.f, 0.05f, 1.f, 0.f);
  require(std::fabs(p1.x - p7.x) < 1e-6f && std::fabs(p1.z - p7.z) < 1e-6f,
          "tag 1: same rotation and translation as tag 7");
  require(std::fabs(p1.y - 0.05f) < 1e-6f, "tag 1: bob added to y");

  // The tag-0 trap: the naive mapping (weight 0 -> tag 0) does NOT
  // rotate, so it disagrees with the CPU pose at any nonzero facing.
  // Pin the failure so no future reader "simplifies" tag 7 away.
  v.shade = 0.8f;  // tag 0, flat shade
  const auto p0 = residentShaderPose(v, 10.f, 20.f, 0.05f, 1.f, 0.f);
  require(std::fabs(p0.x - 11.f) < 1e-6f && std::fabs(p0.z - 20.f) < 1e-6f,
          "tag 0: translation only, no rotation (the trap)");
  require(std::fabs(p0.x - p7.x) > 0.5f, "tag 0 disagrees with tag 7 at facing 90deg");
}

// ---- Section 2: look properties -----------------------------------
void lookPropertyTests() {
  std::cout << "--- 2: look properties (shade range, bob weights, all 78 looks) ---\n";
  npcMeshCacheInvalidate();
  const auto npcLooks = allNpcLooks();
  require(npcLooks.size() == 54, "54 NPC/walk-up looks enumerated");
  require(kPedestrianLooks.size() == 24, "24 pedestrian looks enumerated");
  float shadeMin = 1e9f, shadeMax = -1e9f;
  std::size_t vertsChecked = 0, weightOnes = 0, weightOther = 0;
  std::size_t maxLookVerts = 0, minLookVerts = 1u << 30, totalLookVerts = 0;
  auto scanEntry = [&](const NpcMeshCacheEntry& e) {
    const std::size_t verts = npcMeshModelVertexCount(e.model);
    if (verts > maxLookVerts) maxLookVerts = verts;
    if (verts < minLookVerts) minLookVerts = verts;
    totalLookVerts += verts;
    for (std::size_t i = 0; i < e.model.parts.size(); i++) {
      const auto& part = e.model.parts[i];
      const auto& w = i < e.bobWeights.size() ? e.bobWeights[i] : std::vector<std::uint8_t>{};
      require(w.size() == part.mesh.vertices.size(), "bob weights cover every vertex");
      for (std::size_t k = 0; k < part.mesh.vertices.size(); k++) {
        const float s = part.mesh.vertices[k].shade;
        if (s < shadeMin) shadeMin = s;
        if (s > shadeMax) shadeMax = s;
        ++vertsChecked;
        if (w[k] == 1) ++weightOnes;
        if (w[k] != 0 && w[k] != 1) ++weightOther;
      }
    }
  };
  for (const auto& look : npcLooks) scanEntry(npcMeshCacheEntryNpc(look));
  for (const auto& look : kPedestrianLooks) scanEntry(npcMeshCacheEntryPedestrian(look));
  require(weightOther == 0, "every bob weight is exactly 0 or 1");
  require(weightOnes > 0 && weightOnes < vertsChecked, "both weights occur across the cast");
  require(shadeMin >= 0.f && shadeMax <= 1.f, "every cached vertex shade is in [0,1]");
  std::cout << "MATHADV P1 looks verts_checked=" << vertsChecked << " shade_min=" << shadeMin
            << " shade_max=" << shadeMax << " weight_ones=" << weightOnes << " min_look_verts="
            << minLookVerts << " max_look_verts=" << maxLookVerts << " total_look_verts="
            << totalLookVerts << " total_look_bytes=" << totalLookVerts * 60 << "\n";
}

// ---- Sections 3-4: pose equivalence -------------------------------
// Compare the mirror against the CPU pose for one posed figure.
// Returns the max position/normal deviation and the max shade-decode
// deviation. The CPU pose output and the cached local model share
// part/vertex order by construction (pose is a per-vertex map).
struct PoseDeviation {
  float pos = 0.f;
  float shade = 0.f;
};
PoseDeviation comparePosed(const Model& posed, const Model& local,
                           const std::vector<std::vector<std::uint8_t>>& weights, float tx,
                           float bobY, float tz, float facing) {
  PoseDeviation dev;
  const float fx = std::sin(facing), fz = std::cos(facing);
  require(posed.parts.size() == local.parts.size(), "posed and local part counts agree");
  for (std::size_t i = 0; i < local.parts.size(); i++) {
    const auto& lp = local.parts[i];
    const auto& pp = posed.parts[i];
    require(pp.mesh.vertices.size() == lp.mesh.vertices.size(), "posed and local vertex counts agree");
    const auto& w = i < weights.size() ? weights[i] : std::vector<std::uint8_t>{};
    for (std::size_t k = 0; k < lp.mesh.vertices.size(); k++) {
      const auto& lv = lp.mesh.vertices[k];
      LitVertex packed = litVertex(lv, lp);
      packed.shade = residentShade(lv.shade, k < w.size() ? w[k] : 0);
      const auto m = residentShaderPose(packed, tx, tz, bobY, fx, fz);
      const auto& pv = pp.mesh.vertices[k];
      const float d = std::max({std::fabs(m.x - pv.x), std::fabs(m.y - pv.y),
                                std::fabs(m.z - pv.z), std::fabs(m.nx - pv.nx),
                                std::fabs(m.ny - pv.ny), std::fabs(m.nz - pv.nz)});
      if (d > dev.pos) dev.pos = d;
      const float ds = std::fabs(m.materialShade - lv.shade);
      if (ds > dev.shade) dev.shade = ds;
    }
  }
  return dev;
}

void poseEquivalenceTests() {
  std::cout << "--- 3: pose equivalence (shader mirror vs CPU pose, all looks) ---\n";
  const float facings[] = {0.f, 1.5707963f, -1.5707963f, 3.14159265f, 0.7f, -2.1f, 0.03f};
  const int ticksSet[] = {0, 13, 600, 601, 599};
  PoseDeviation worst;
  std::size_t figures = 0;
  const auto npcLooks = allNpcLooks();
  for (const auto& base : npcLooks) {
    const auto& entry = npcMeshCacheEntryNpc(base);
    for (float facing : facings) {
      NpcLook look = base;
      look.facing = facing;
      for (int ticks : ticksSet) {
        const Model posed = poseNpcModel(entry, look, 3.25f, -1.5f, ticks);
        const float bobY = npcIdleBob(ticks) * look.height;
        const PoseDeviation d =
            comparePosed(posed, entry.model, entry.bobWeights, 3.25f, bobY, -1.5f, facing);
        if (d.pos > worst.pos) worst.pos = d.pos;
        if (d.shade > worst.shade) worst.shade = d.shade;
        ++figures;
      }
    }
  }
  std::cout << "MATHADV P1 npc_equivalence figures=" << figures << " max_pos_dev=" << worst.pos
            << " max_shade_dev=" << worst.shade << "\n";
  require(worst.pos < 1e-5f, "NPC mirror matches the CPU pose within 1e-5");
  require(worst.shade < 1e-5f, "NPC shade decode matches within 1e-5");

  PoseDeviation worstPed;
  figures = 0;
  const int pauseStates[] = {0, 5};
  for (const auto& look : kPedestrianLooks) {
    const auto& entry = npcMeshCacheEntryPedestrian(look);
    for (int pause : pauseStates) {
      AmbientPedestrian p;
      p.x = -2.5f;
      p.z = 1.75f;
      p.pauseTicks = pause;
      for (int ticks : ticksSet) {
        const Model posed = posePedestrianModel(entry, p, ticks);
        const float bobY = pedestrianBob(p, ticks);
        const PoseDeviation d =
            comparePosed(posed, entry.model, entry.bobWeights, p.x, bobY, p.z, 0.f);
        if (d.pos > worstPed.pos) worstPed.pos = d.pos;
        if (d.shade > worstPed.shade) worstPed.shade = d.shade;
        ++figures;
      }
    }
  }
  std::cout << "MATHADV P1 pedestrian_equivalence figures=" << figures
            << " max_pos_dev=" << worstPed.pos << " max_shade_dev=" << worstPed.shade << "\n";
  require(worstPed.pos < 1e-5f, "pedestrian mirror matches the CPU pose within 1e-5");
  require(worstPed.shade < 1e-5f, "pedestrian shade decode matches within 1e-5");
}

void bobBehaviorTests() {
  std::cout << "--- 4: bob behavior (planted invariance, bob tracking) ---\n";
  // Planted vertices are bit-identical across a bob sweep: the bob
  // uniform never enters the tag-7 computation.
  const auto& entry = npcMeshCacheEntryNpc(npcLook(NpcId::Geno));
  bool foundPlanted = false, foundBobbing = false;
  for (std::size_t i = 0; i < entry.model.parts.size() && (!foundPlanted || !foundBobbing); i++) {
    const auto& part = entry.model.parts[i];
    const auto& w = entry.bobWeights[i];
    for (std::size_t k = 0; k < part.mesh.vertices.size(); k++) {
      LitVertex packed = litVertex(part.mesh.vertices[k], part);
      if (w[k] == 0 && !foundPlanted) {
        foundPlanted = true;
        packed.shade = residentShade(packed.shade, 0);
        const auto a = residentShaderPose(packed, 1.f, 2.f, 0.f, 0.3f, 0.95f);
        const auto b = residentShaderPose(packed, 1.f, 2.f, 0.05f, 0.3f, 0.95f);
        const auto c = residentShaderPose(packed, 1.f, 2.f, -0.05f, 0.3f, 0.95f);
        require(a.x == b.x && a.x == c.x && a.y == b.y && a.y == c.y && a.z == b.z &&
                    a.z == c.z,
                "planted vertex is bit-identical across the bob sweep");
      }
      if (w[k] == 1 && !foundBobbing) {
        foundBobbing = true;
        packed.shade = residentShade(packed.shade, 1);
        const auto a = residentShaderPose(packed, 1.f, 2.f, 0.f, 0.3f, 0.95f);
        const auto b = residentShaderPose(packed, 1.f, 2.f, 0.05f, 0.3f, 0.95f);
        require(std::fabs((b.y - a.y) - 0.05f) < 1e-6f, "bobbing vertex tracks the bob uniform");
        require(a.x == b.x && a.z == b.z, "bob moves y only");
      }
    }
  }
  require(foundPlanted && foundBobbing, "Geno has both planted and bobbing vertices");
}

// ---- Section 5: skeletal collapse ---------------------------------
void skeletalCollapseTests() {
  std::cout << "--- 5: skeletal collapse (binary weights reduce to rigid) ---\n";
  // At w = 0 and w = 1 the two-joint blend is bit-identical to the
  // rigid mirror for the corresponding tag, across a vertex sweep.
  const auto& entry = npcMeshCacheEntryNpc(npcLook(NpcId::KindEmployee));
  std::size_t checked = 0;
  for (const auto& part : entry.model.parts) {
    for (const auto& v : part.mesh.vertices) {
      LitVertex packed = litVertex(v, part);
      const float fx = 0.6f, fz = 0.8f;
      packed.shade = residentShade(v.shade, 0);
      const auto rigidPlanted = residentShaderPose(packed, 1.f, 2.f, 0.04f, fx, fz);
      const auto skelPlanted = residentSkeletalPose(packed, 0.f, 1.f, 2.f, 0.04f, fx, fz);
      require(rigidPlanted.x == skelPlanted.x && rigidPlanted.y == skelPlanted.y &&
                  rigidPlanted.z == skelPlanted.z,
              "skeletal w=0 equals rigid planted, bit-identical");
      packed.shade = residentShade(v.shade, 1);
      const auto rigidBob = residentShaderPose(packed, 1.f, 2.f, 0.04f, fx, fz);
      const auto skelBob = residentSkeletalPose(packed, 1.f, 1.f, 2.f, 0.04f, fx, fz);
      require(rigidBob.x == skelBob.x && rigidBob.y == skelBob.y && rigidBob.z == skelBob.z,
              "skeletal w=1 equals rigid bobbing, bit-identical");
      ++checked;
    }
  }
  std::cout << "MATHADV P1 skeletal_collapse verts_checked=" << checked << "\n";
  // Arithmetic: rigid = 8 mul + 5 add per vertex (rotate pos+normal,
  // translate, conditional bob); the general two-joint blend = 16
  // mul + 11 add (two rigid transforms + a 3-component lerp). The
  // blend buys nothing when every weight is 0 or 1, which section 2
  // proves for the whole cast. Skeletal skinning is not recommended.
}

// ---- Section 6: crowd equivalence ---------------------------------
void crowdEquivalenceTests() {
  std::cout << "--- 6: crowd equivalence (per-figure draws vs merged crowd) ---\n";
  const BenchmarkCrowd crowd = makeBenchmarkCrowd(AreaId::Market, 1);
  require(crowd.ambient.count == kBenchmarkAmbientCount, "benchmark crowd holds 20 ambient");
  const Model merged = cachedPedestrianCrowdModel(crowd.ambient, kTicks);
  // Concatenate the per-figure mirror draws in crowd order and
  // compare against the merged model vertex for vertex. The merged
  // model is a part concatenation in the same order, so the vertex
  // sequences must agree within the equivalence tolerance.
  float maxDev = 0.f;
  std::size_t vertexIndex = 0;
  auto mergedAt = [&](std::size_t idx) -> const MeshVertex& {
    std::size_t at = idx;
    for (const auto& p : merged.parts) {
      if (at < p.mesh.vertices.size()) return p.mesh.vertices[at];
      at -= p.mesh.vertices.size();
    }
    std::abort();
  };
  for (int i = 0; i < crowd.ambient.count; i++) {
    const auto& p = crowd.ambient.pedestrians[static_cast<std::size_t>(i)];
    const auto& look = crowd.ambient.looks[static_cast<std::size_t>(i)];
    const auto& entry = npcMeshCacheEntryPedestrian(look);
    const float bobY = pedestrianBob(p, kTicks);
    for (std::size_t pi = 0; pi < entry.model.parts.size(); pi++) {
      const auto& part = entry.model.parts[pi];
      const auto& w = entry.bobWeights[pi];
      for (std::size_t k = 0; k < part.mesh.vertices.size(); k++) {
        LitVertex packed = litVertex(part.mesh.vertices[k], part);
        packed.shade = residentShade(packed.shade, w[k]);
        const auto m = residentShaderPose(packed, p.x, p.z, bobY, 0.f, 1.f);
        const auto& mv = mergedAt(vertexIndex++);
        const float d = std::max({std::fabs(m.x - mv.x), std::fabs(m.y - mv.y),
                                  std::fabs(m.z - mv.z), std::fabs(m.nx - mv.nx),
                                  std::fabs(m.ny - mv.ny), std::fabs(m.nz - mv.nz)});
        if (d > maxDev) maxDev = d;
      }
    }
  }
  require(vertexIndex == modelVerts(merged), "per-figure draws cover every merged vertex");
  std::cout << "MATHADV P1 crowd_equivalence verts=" << vertexIndex << " max_dev=" << maxDev << "\n";
  require(maxDev < 1e-5f, "per-figure resident draws reproduce the merged crowd within 1e-5");
}

// ---- Section 7: slot budget ---------------------------------------
void slotBudgetTests() {
  std::cout << "--- 7: slot budget (residency bytes, capacity sweep) ---\n";
  const auto npcLooks = allNpcLooks();
  struct LookInfo {
    NpcMeshKey key;
    std::size_t verts;
  };
  std::vector<LookInfo> looks;
  for (const auto& look : npcLooks)
    looks.push_back(LookInfo{npcMeshKey(look), npcMeshModelVertexCount(npcMeshCacheEntryNpc(look).model)});
  for (const auto& look : kPedestrianLooks)
    looks.push_back(
        LookInfo{pedestrianMeshKey(look), npcMeshModelVertexCount(npcMeshCacheEntryPedestrian(look).model)});
  require(looks.size() == 78, "78 distinct looks in the budget table");
  std::size_t totalVerts = 0, maxVerts = 0;
  for (const auto& l : looks) {
    totalVerts += l.verts;
    if (l.verts > maxVerts) maxVerts = l.verts;
    require(l.verts < 65536, "every look fits one 65,536-vertex slot");
  }
  std::cout << "MATHADV P1 slot_budget total_look_verts=" << totalVerts
            << " full_cast_resident_bytes=" << totalVerts * 60 << " max_look_verts=" << maxVerts
            << " max_look_bytes=" << maxVerts * 60 << "\n";
  // Capacity sweep: present all 78 looks once (cold), then re-present
  // the first 10 (the Phase 0 capacity-probe sequence). Report
  // uploads and evictions per capacity; the recommendation (32
  // slots) must hold the scenario-E working set with zero steady
  // evictions, verified in section 8.
  const std::size_t capacities[] = {12, 16, 24, 32, 64, 78};
  for (std::size_t cap : capacities) {
    ResidentSlotTable table(cap);
    for (const auto& l : looks) table.draw(l.key, l.verts);
    const auto afterCold = table.stats();
    for (int i = 0; i < 10; i++) table.draw(looks[static_cast<std::size_t>(i)].key, looks[static_cast<std::size_t>(i)].verts);
    const auto& s = table.stats();
    std::cout << "MATHADV P1 slot_capacity cap=" << cap << " cold_uploads=" << afterCold.uploads
              << " cold_bytes=" << afterCold.uploadBytes << " evictions=" << s.evictions
              << " re-present_uploads=" << (s.uploads - afterCold.uploads)
              << " resident_bytes=" << table.residentBytes() << "\n";
  }
  ResidentSlotTable t64(64);
  for (const auto& l : looks) t64.draw(l.key, l.verts);
  require(t64.stats().evictions == 14, "64 slots evict 14 on the 78-look sequence, like the CPU cache");
  ResidentSlotTable t78(78);
  for (const auto& l : looks) t78.draw(l.key, l.verts);
  require(t78.stats().evictions == 0, "78 slots hold the full cast with zero evictions");
}

// ---- Section 8: frame simulation ----------------------------------
// One drawn figure in a scenario draw list.
struct DrawFigure {
  NpcMeshKey key;
  std::size_t verts;
  float x, z, bobY, facing;
  bool pedestrian;
  AmbientPedestrian ped;
  PedestrianLook pedLook;
  NpcLook look;
};
std::vector<DrawFigure> scenarioBDraws() {
  std::vector<DrawFigure> draws;
  std::array<NpcId, kNpcCount> ids{};
  const int n = benchmarkRosterIds(AreaId::Market, kBenchmarkHour, ids);
  require(n == 5, "B: hour 11 has 5 Market roster NPCs");
  for (int i = 0; i < n; i++) {
    const NpcId id = ids[static_cast<std::size_t>(i)];
    const auto& def = npcDef(id);
    const NpcLook look = npcLook(id);
    const auto& e = npcMeshCacheEntryNpc(look);
    draws.push_back(DrawFigure{npcMeshKey(look), npcMeshModelVertexCount(e.model), def.x, def.z,
                               npcIdleBob(kTicks) * look.height, look.facing, false, AmbientPedestrian{},
                               PedestrianLook{}, look});
  }
  PedestrianCrowd crowd = makePedestrianCrowd(AreaId::Market, 1);
  require(crowd.count == 4, "B: normal Market crowd is 4 pedestrians");
  for (int i = 0; i < crowd.count; i++) {
    const auto& p = crowd.pedestrians[static_cast<std::size_t>(i)];
    const auto& look = crowd.looks[static_cast<std::size_t>(i)];
    const auto& e = npcMeshCacheEntryPedestrian(look);
    draws.push_back(DrawFigure{pedestrianMeshKey(look), npcMeshModelVertexCount(e.model), p.x, p.z,
                               pedestrianBob(p, kTicks), 0.f, true, p, look, NpcLook{}});
  }
  return draws;
}
std::vector<DrawFigure> scenarioEDraws() {
  std::vector<DrawFigure> draws;
  const BenchmarkCrowd crowd = makeBenchmarkCrowd(AreaId::Market, 1);
  for (int i = kBenchmarkAmbientCount; i < crowd.count; i++) {
    const auto& e = crowd.npcs[static_cast<std::size_t>(i)];
    const NpcLook look = npcLook(e.rosterId);
    const auto& entry = npcMeshCacheEntryNpc(look);
    draws.push_back(DrawFigure{npcMeshKey(look), npcMeshModelVertexCount(entry.model), e.x, e.z,
                               npcIdleBob(kTicks) * look.height, look.facing, false,
                               AmbientPedestrian{}, PedestrianLook{}, look});
  }
  for (int i = 0; i < crowd.ambient.count; i++) {
    const auto& p = crowd.ambient.pedestrians[static_cast<std::size_t>(i)];
    const auto& look = crowd.ambient.looks[static_cast<std::size_t>(i)];
    const auto& e = npcMeshCacheEntryPedestrian(look);
    draws.push_back(DrawFigure{pedestrianMeshKey(look), npcMeshModelVertexCount(e.model), p.x, p.z,
                               pedestrianBob(p, kTicks), 0.f, true, p, look, NpcLook{}});
  }
  return draws;
}
// Current path, one frame: pose every figure (real pose calls, so
// the CPU cost is real), upload posed verts, chunk-split commands at
// the scratch limit. Roster figures draw one model() call each; the
// crowd draws as ONE merged model() call (the live path).
struct FrameCost {
  unsigned long long uploadBytes = 0;
  unsigned long long commands = 0;
  unsigned long long posedVerts = 0;
};
FrameCost currentPathFrame(const std::vector<DrawFigure>& draws) {
  FrameCost cost;
  std::size_t crowdVerts = 0;
  for (const auto& d : draws) {
    if (d.pedestrian) {
      const Model posed = posePedestrianModel(npcMeshCacheEntryPedestrian(d.pedLook), d.ped, kTicks);
      (void)posed;
      crowdVerts += d.verts;
    } else {
      const Model posed = poseNpcModel(npcMeshCacheEntryNpc(d.look), d.look, d.x, d.z, kTicks);
      const std::size_t v = modelVerts(posed);
      cost.posedVerts += v;
      cost.uploadBytes += v * 60;
      cost.commands += (v + kScratchCapacity - 1) / kScratchCapacity;
    }
  }
  cost.posedVerts += crowdVerts;
  cost.uploadBytes += crowdVerts * 60;
  cost.commands += (crowdVerts + kScratchCapacity - 1) / kScratchCapacity;
  return cost;
}

// Resident path, one frame: one slot-table draw per figure (the crowd
// merge cannot survive residency: each pedestrian carries its own
// position/bob uniforms). Uploads happen only on slot misses.
FrameCost residentPathFrame(const std::vector<DrawFigure>& draws, ResidentSlotTable& table) {
  FrameCost cost;
  for (const auto& d : draws) {
    cost.uploadBytes += table.draw(d.key, d.verts);
    cost.commands += 1;
  }
  return cost;
}

void frameSimulationTests() {
  std::cout << "--- 8: frame simulation (scenarios B and E, 60 frames, current vs resident) ---\n";
  npcMeshCacheInvalidate();
  const auto drawsB = scenarioBDraws();
  const auto drawsE = scenarioEDraws();
  require(drawsB.size() == 9, "B draw list: 5 roster + 4 pedestrians");
  require(drawsE.size() == 25, "E draw list: 5 roster + 20 pedestrians");
  for (const char* name : {"B", "E"}) {
    const auto& draws = name[0] == 'B' ? drawsB : drawsE;
    // Current path over 60 steady frames (cache warm: pose + upload
    // every frame). The first frame warms the CPU cache.
    (void)currentPathFrame(draws);
    unsigned long long curUpload = 0, curCommands = 0;
    for (int f = 0; f < 60; f++) {
      const FrameCost c = currentPathFrame(draws);
      curUpload += c.uploadBytes;
      curCommands += c.commands;
    }
    const FrameCost curSteady = currentPathFrame(draws);
    // Resident path, 32 slots, over 60 frames from a cold table.
    ResidentSlotTable table(32);
    unsigned long long resUpload = 0, resCommands = 0;
    FrameCost resFirst, resSteady;
    for (int f = 0; f < 60; f++) {
      const FrameCost c = residentPathFrame(draws, table);
      if (f == 0) resFirst = c;
      if (f == 59) resSteady = c;
      resUpload += c.uploadBytes;
      resCommands += c.commands;
    }
    std::cout << "MATHADV P1 sim scenario=" << name << " figures=" << draws.size()
              << " current_steady_upload=" << curSteady.uploadBytes
              << " current_steady_commands=" << curSteady.commands
              << " current_60f_upload=" << curUpload
              << " resident_first_upload=" << resFirst.uploadBytes
              << " resident_steady_upload=" << resSteady.uploadBytes
              << " resident_steady_commands=" << resSteady.commands
              << " resident_60f_upload=" << resUpload
              << " resident_evictions=" << table.stats().evictions
              << " resident_slots_used=" << table.size() << "\n";
    require(resSteady.uploadBytes == 0, "resident steady frame uploads zero NPC bytes");
    require(table.stats().evictions == 0, "32 slots hold the scenario working set, zero evictions");
    require(resFirst.uploadBytes <= curSteady.uploadBytes,
            "resident cold frame uploads at most one posed frame (distinct looks only)");
  }
  // Pose-time benchmark: the real CPU pose over the E draw list vs
  // the resident draw loop (slot lookup + uniform record, no
  // per-vertex work). Printed, never asserted.
  ResidentSlotTable warm(32);
  for (const auto& d : drawsE) warm.draw(d.key, d.verts);
  std::uint64_t digest = 0;
  const double poseMs = benchPerIter(
      [&](int) {
        std::uint64_t h = 0;
        for (const auto& d : drawsE) {
          if (d.pedestrian) {
            h ^= modelDigest(posePedestrianModel(npcMeshCacheEntryPedestrian(d.pedLook), d.ped, kTicks));
          } else {
            h ^= modelDigest(poseNpcModel(npcMeshCacheEntryNpc(d.look), d.look, d.x, d.z, kTicks));
          }
        }
        return h;
      },
      50, digest);
  // The exact Phase 0 expression: merged crowd + 5 roster + digest.
  // Phase 0 reported 0.71 ms (median of 5); this bench reports best
  // of 5. The gap between poseMs and mergedMs is the crowd merge
  // (part concatenation + copies), which residency also eliminates
  // because per-figure draws need no merged model.
  const BenchmarkCrowd crowdE = makeBenchmarkCrowd(AreaId::Market, 1);
  const double mergedMs = benchPerIter(
      [&](int) {
        std::uint64_t dd = modelDigest(cachedPedestrianCrowdModel(crowdE.ambient, kTicks));
        for (int i = kBenchmarkAmbientCount; i < crowdE.count; i++) {
          const auto& e = crowdE.npcs[static_cast<std::size_t>(i)];
          dd ^= modelDigest(cachedNpcModel(e.x, e.z, npcLook(e.rosterId), kTicks));
        }
        return dd;
      },
      50, digest);
  const double residentMs = benchPerIter(
      [&](int) {
        std::uint64_t h = 0;
        for (const auto& d : drawsE) {
          h ^= warm.draw(d.key, d.verts);
          // The uniform record the real path would queue: 5 floats.
          sink ^= static_cast<std::uint64_t>(d.x * 1000.f) + static_cast<std::uint64_t>(d.bobY * 1000.f);
        }
        return h;
      },
      200, digest);
  std::cout << "MATHADV P1 bench scenario=E pose_ms_per_frame=" << poseMs
            << " merged_pose_ms_per_frame=" << mergedMs
            << " resident_draw_loop_ms_per_frame=" << residentMs << "\n";
  (void)digest;
}

// ---- Section 9: boss tick-dependence probe ------------------------
// Build each boss at ticks 600 and 601 with identical state and count
// the vertices and parts that move. A boss whose model is tick-free
// is a direct slot-caching candidate; a boss with tick-driven parts
// needs those parts on uniforms (or a quantized-phase key).
struct BossTickDiff {
  std::size_t vertsMoved = 0;
  std::size_t partsMoved = 0;
  std::size_t vertsTotal = 0;
};
BossTickDiff bossTickDiff(const Model& a, const Model& b) {
  BossTickDiff d;
  require(a.parts.size() == b.parts.size(), "boss part layout is stable across ticks");
  for (std::size_t i = 0; i < a.parts.size(); i++) {
    const auto& pa = a.parts[i];
    const auto& pb = b.parts[i];
    require(pa.mesh.vertices.size() == pb.mesh.vertices.size(), "boss part vertex counts stable");
    bool moved = false;
    for (std::size_t k = 0; k < pa.mesh.vertices.size(); k++) {
      const auto& va = pa.mesh.vertices[k];
      const auto& vb = pb.mesh.vertices[k];
      d.vertsTotal++;
      if (va.x != vb.x || va.y != vb.y || va.z != vb.z || va.nx != vb.nx || va.ny != vb.ny ||
          va.nz != vb.nz) {
        d.vertsMoved++;
        moved = true;
      }
    }
    if (moved) d.partsMoved++;
  }
  return d;
}
template <typename Boss, typename Builder>
void bossTickRow(const char* name, Builder build) {
  Boss b{};
  const Model m600 = build(b, 600);
  const Model m601 = build(b, 601);
  const BossTickDiff d = bossTickDiff(m600, m601);
  std::cout << "MATHADV P1 boss_tick name=" << name << " parts=" << m600.parts.size()
            << " verts=" << d.vertsTotal << " verts_moved=" << d.vertsMoved
            << " parts_moved=" << d.partsMoved << "\n";
}
void bossTickProbeTests() {
  std::cout << "--- 9: boss tick-dependence probe ---\n";
  Arena a = makeOpeningFight();
  for (int phase = 1; phase <= 3; phase++) {
    a.boss.phase = phase;
    const Model m600 = buildChickenModel(a.boss, 600, 600, 0.f, true, 600);
    const Model m601 = buildChickenModel(a.boss, 600, 601, 0.f, true, 600);
    const BossTickDiff d = bossTickDiff(m600, m601);
    std::cout << "MATHADV P1 boss_tick name=golden_phase" << phase << " parts=" << m600.parts.size()
              << " verts=" << d.vertsTotal << " verts_moved=" << d.vertsMoved
              << " parts_moved=" << d.partsMoved << "\n";
    // Phases 1-2 carry tick-driven parts (wing flap, phoenix flames)
    // in the opening-fight state; phase 3 (Poltriumph) is tick-free
    // in this state (flap is zeroed for Poltriumph, no ember parts).
    // The phase-3 pin is state-scoped: other fight states may move.
    if (phase == 3) {
      require(d.vertsMoved == 0, "Golden phase 3 is tick-free in the opening-fight state");
    } else {
      require(d.partsMoved > 0, "Golden phases 1-2 move geometry every tick (flap/flames)");
    }
  }
  bossTickRow<KettleWarden>("kettle_warden",
                            [](const KettleWarden& b, int t) { return buildKettleWardenModel(b, t); });
  bossTickRow<CensusHen>("census_hen",
                         [](const CensusHen& b, int t) { return buildCensusHenModel(b, t); });
  bossTickRow<Glassbeak>("glassbeak",
                         [](const Glassbeak& b, int t) { return buildGlassbeakModel(b, t); });
  bossTickRow<RailConductor>(
      "rail_conductor", [](const RailConductor& b, int t) { return buildRailConductorModel(b, t); });
  bossTickRow<BrineMatriarch>(
      "brine_matriarch", [](const BrineMatriarch& b, int t) { return buildBrineMatriarchModel(b, t); });
  bossTickRow<ChalkComb>("chalk_comb",
                         [](const ChalkComb& b, int t) { return buildChalkCombModel(b, t); });
  bossTickRow<LatticeBantam>(
      "lattice_bantam", [](const LatticeBantam& b, int t) { return buildLatticeBantamModel(b, t); });
  bossTickRow<BlizzardBroody>(
      "blizzard_broody", [](const BlizzardBroody& b, int t) { return buildBlizzardBroodyModel(b, t); });
  bossTickRow<OrchardHen>("orchard_hen",
                          [](const OrchardHen& b, int t) { return buildOrchardHenModel(b, t); });
  bossTickRow<ChimneyRooster>(
      "chimney_rooster", [](const ChimneyRooster& b, int t) { return buildChimneyRoosterModel(b, t); });
  bossTickRow<Bellringer>(
      "bellringer", [](const Bellringer& b, int t) { return regionalModelsC::buildBellringerModel(b, t); });
  bossTickRow<ArchivistChick>("archivist_chick", [](const ArchivistChick& b, int t) {
    return regionalModelsC::buildArchivistChickModel(b, t);
  });
  bossTickRow<BrothBroker>("broth_broker", [](const BrothBroker& b, int t) {
    return regionalModelsC::buildBrothBrokerModel(b, t);
  });
  bossTickRow<LanternFowl>("lantern_fowl", [](const LanternFowl& b, int t) {
    return regionalModelsC::buildLanternFowlModel(b, t);
  });
  bossTickRow<ChashuEmperor>("chashu_emperor", [](const ChashuEmperor& b, int t) {
    return regionalModelsC::buildChashuEmperorModel(b, t);
  });
  bossTickRow<TonkotsuTitan>("tonkotsu_titan", [](const TonkotsuTitan& b, int t) {
    return regionalModelsC::buildTonkotsuTitanModel(b, t);
  });
  bossTickRow<TruffleTyrant>("truffle_tyrant", [](const TruffleTyrant& b, int t) {
    return regionalModelsC::buildTruffleTyrantModel(b, t);
  });
  for (int stage = 1; stage <= 5; stage++) {
    SusanoChicken s;
    s.stage = stage;
    s.enraged = (stage == 5);
    const Model m600 = buildSusanoModel(s, 600);
    const Model m601 = buildSusanoModel(s, 601);
    const BossTickDiff d = bossTickDiff(m600, m601);
    std::cout << "MATHADV P1 boss_tick name=susano_stage" << stage << " parts=" << m600.parts.size()
              << " verts=" << d.vertsTotal << " verts_moved=" << d.vertsMoved
              << " parts_moved=" << d.partsMoved << "\n";
    require(d.vertsMoved == 0, "Susano geometry is tick-free in every stage");
  }
  // Hit-flash probe on one regional: flash moves part colors, never
  // vertices, so a slot key must carry the flash state (or the flash
  // must force a re-upload). Kettle at flash 0 vs 0.5, same ticks.
  {
    KettleWarden b{};
    const Model f0 = buildKettleWardenModel(b, 600, 0.f);
    const Model f5 = buildKettleWardenModel(b, 600, 0.5f);
    std::size_t colorParts = 0;
    for (std::size_t i = 0; i < f0.parts.size(); i++) {
      if (f0.parts[i].r != f5.parts[i].r || f0.parts[i].g != f5.parts[i].g ||
          f0.parts[i].b != f5.parts[i].b)
        colorParts++;
    }
    std::cout << "MATHADV P1 boss_flash name=kettle_warden color_parts_moved=" << colorParts
              << " of_parts=" << f0.parts.size() << "\n";
    require(colorParts == f0.parts.size(), "hit flash recolors every part (key must carry flash)");
  }
}
}  // namespace

int main() {
  tagSchemeTests();
  lookPropertyTests();
  poseEquivalenceTests();
  bobBehaviorTests();
  skeletalCollapseTests();
  crowdEquivalenceTests();
  slotBudgetTests();
  frameSimulationTests();
  bossTickProbeTests();
  std::cout << "mathadv_phase1: " << checks << " checks passed\n";
  return 0;
}

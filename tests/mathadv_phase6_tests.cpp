// Operation Mathematical Advantage, Phase 6 research track.
//
// Six hypotheses, investigated as hypotheses only. Every assertion here
// compares builder outputs against each other, against the experiment
// header's mirrors, or against measured bounds. Nothing here changes
// production behavior: no production file includes the experiment
// header, no suite output feeds the renderer, and no verdict below
// marks any hypothesis adopted. The report is the authority:
// docs/validation/mathadv-phase6-research.md.
//
// Sections:
//  1. Hypothesis A: dual-quaternion vs affine Y-rotation. The DQ for
//     the exact pose family is built, its translation extraction is
//     verified, and DQ vs affine equivalence is proven over the real
//     cast vertices at 7 facings. Op counts are printed from the
//     header constants (counted from the implementations).
//  2. Hypothesis B: vertex quantization. Attribute ranges are measured
//     over all 78 NPC/pedestrian looks, all 19 bosses, the hall, and
//     all 9 district scenes + vistas. Round-trip error is measured
//     for positions (per-model and global bounds), octahedral-8/16 and
//     byte normals (angular error + sun-band flips), half UVs, packed
//     colors, the tag-encoded shade (through the Phase 1 shader
//     mirror), and packed material. Pack/decode host timings are
//     printed, never asserted.
//  3. Hypothesis C: hierarchical visibility. The real figure positions
//     (38 walk-up spots + per-area pedestrian crowds) and the real
//     scene bounds (hall, 9 scenes, vistas, neighbor offsets) are
//     tested over a zoom/pan grid at both candidate aspects. The
//     output is a rejection-rate table: what a hierarchy could reject
//     that the existing per-figure/per-box tests do not already.
//  4. Hypothesis D: lighting bases. Normal-direction census over the
//     cast + bosses + scenes, sun-band census, and a least-squares
//     SH-9 fit to the 3-step band function over a sphere grid: RMS/max
//     error and Gibbs overshoot. ALU counts printed from the header.
//  5. Hypothesis E: analytic representations. The radial-geometry
//     inventory is counted from the live builders (telegraph rings,
//     rain batch) and the SDF-quad fragment/vertex tradeoff is
//     computed with the game's projection.
//  6. Hypothesis F: precomputation. shadowFit determinism and matrix
//     stability under a pan sweep (texel snapping), the static share
//     of the depth pass from the real builders vs the Phase 0 depth
//     totals, and the storage arithmetic for impostors and baked
//     lighting.
//
// Deterministic: identical runs print identical counts and tables.
// Host timings are printed, never asserted. GPU time is unmeasured
// and never claimed.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "gameplay/actor_pose.h"
#include "gameplay/bosses/regional_models_a.h"
#include "gameplay/bosses/regional_models_b.h"
#include "gameplay/bosses/regional_models_c.h"
#include "gameplay/bosses/susano_model.h"
#include "gameplay/box_instance.h"
#include "gameplay/environment.h"
#include "gameplay/experiments/gpu_resident_npc.h"
#include "gameplay/experiments/mathadv_phase6_probes.h"
#include "gameplay/models.h"
#include "gameplay/npc_lod.h"
#include "gameplay/npc_mesh_cache.h"
#include "gameplay/npc_models.h"
#include "gameplay/opening.h"
#include "gameplay/pedestrians.h"
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/technocopia_scene.h"
#include "gameplay/shadow_map.h"
#include "gameplay/telegraph_ring.h"
#include "gameplay/vistas.h"
#include "gameplay/walkup_speakers.h"
#include "gameplay/weather.h"
#include "gameplay/worcester_npcs.h"
#include "gameplay/world.h"

namespace {
using namespace ramen;
using namespace ramen::experiment;

long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "mathadv_phase6 assertion failed: " << what << "\n";
    std::exit(1);
  }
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

// All 54 NPC/walk-up looks, the Phase 0/1 enumeration.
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

// ---- Canonical boss models (all 19, default fight state) ----------
// Compact wrappers: default struct, Approach state, ticks 600, no
// flash, origin, facing +z, Golden phase 1, Susano stage 1. The boss
// sweep suite owns the full input-surface harness; this track needs
// only one canonical model per boss for attribute/error measurement.
struct BossModel {
  const char* name;
  Model model;
};
Model p6Kettle() {
  KettleWarden b{};
  b.state = BossState::Approach;
  return buildKettleWardenModel(b, 600, 0.f);
}
Model p6Census() {
  CensusHen b{};
  b.state = BossState::Approach;
  return buildCensusHenModel(b, 600, 0.f);
}
Model p6Glassbeak() {
  Glassbeak b{};
  b.state = BossState::Approach;
  return buildGlassbeakModel(b, 600, 0.f);
}
Model p6Rail() {
  RailConductor b{};
  b.state = BossState::Approach;
  return buildRailConductorModel(b, 600, 0.f);
}
Model p6Brine() {
  BrineMatriarch b{};
  b.state = BossState::Approach;
  return buildBrineMatriarchModel(b, 600, 0.f);
}
Model p6Chalk() {
  ChalkComb b{};
  b.state = BossState::Approach;
  return buildChalkCombModel(b, 600, 0.f);
}
Model p6Lattice() {
  LatticeBantam b{};
  b.state = BossState::Approach;
  return buildLatticeBantamModel(b, 600, 0.f);
}
Model p6Blizzard() {
  BlizzardBroody b{};
  b.state = BossState::Approach;
  return buildBlizzardBroodyModel(b, 600, 0.f);
}
Model p6Orchard() {
  OrchardHen b{};
  b.state = BossState::Approach;
  return buildOrchardHenModel(b, 600, 0.f);
}
Model p6Chimney() {
  ChimneyRooster b{};
  b.state = BossState::Approach;
  return buildChimneyRoosterModel(b, 600, 0.f);
}
Model p6Bellringer() {
  Bellringer b{};
  b.state = BossState::Approach;
  return regionalModelsC::buildBellringerModel(b, 600, 0.f);
}
Model p6Archivist() {
  ArchivistChick b{};
  b.state = BossState::Approach;
  return regionalModelsC::buildArchivistChickModel(b, 600, 0.f);
}
Model p6Broker() {
  BrothBroker b{};
  b.state = BossState::Approach;
  return regionalModelsC::buildBrothBrokerModel(b, 600, 0.f);
}
Model p6Lantern() {
  LanternFowl b{};
  b.state = BossState::Approach;
  return regionalModelsC::buildLanternFowlModel(b, 600, 0.f);
}
Model p6Chashu() {
  ChashuEmperor b{};
  b.state = BossState::Approach;
  return regionalModelsC::buildChashuEmperorModel(b, 600, 0.f);
}
Model p6Tonkotsu() {
  TonkotsuTitan b{};
  b.state = BossState::Approach;
  return regionalModelsC::buildTonkotsuTitanModel(b, 600, 0.f);
}
Model p6Truffle() {
  TruffleTyrant b{};
  b.state = BossState::Approach;
  return regionalModelsC::buildTruffleTyrantModel(b, 600, 0.f);
}
Model p6Golden() {
  GoldenChicken b{};
  b.state = BossState::Approach;
  b.phase = 1;
  return buildChickenModel(b, 600, 600, 0.f, false, 600);
}
Model p6Susano() {
  SusanoChicken b{};
  b.state = BossState::Approach;
  b.stage = 1;
  return buildSusanoModel(b, 600, 0.f);
}
std::vector<BossModel> allBossModels() {
  return {{"Kettle", p6Kettle()},     {"Census", p6Census()},
          {"Glassbeak", p6Glassbeak()}, {"Rail", p6Rail()},
          {"Brine", p6Brine()},       {"Chalk", p6Chalk()},
          {"Lattice", p6Lattice()},   {"Blizzard", p6Blizzard()},
          {"Orchard", p6Orchard()},   {"Chimney", p6Chimney()},
          {"Bellringer", p6Bellringer()}, {"Archivist", p6Archivist()},
          {"Broker", p6Broker()},     {"Lantern", p6Lantern()},
          {"Chashu", p6Chashu()},     {"Tonkotsu", p6Tonkotsu()},
          {"Truffle", p6Truffle()},   {"Golden", p6Golden()},
          {"Susano", p6Susano()}};
}

// Model helpers.
std::size_t p6ModelVertexCount(const Model& m) {
  std::size_t n = 0;
  for (const auto& p : m.parts) n += p.mesh.vertices.size();
  return n;
}
struct Bounds3 {
  float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f, minZ = 1e9f, maxZ = -1e9f;
};
Bounds3 p6ModelBounds(const Model& m) {
  Bounds3 b;
  for (const auto& p : m.parts)
    for (const auto& v : p.mesh.vertices) {
      if (v.x < b.minX) b.minX = v.x;
      if (v.x > b.maxX) b.maxX = v.x;
      if (v.y < b.minY) b.minY = v.y;
      if (v.y > b.maxY) b.maxY = v.y;
      if (v.z < b.minZ) b.minZ = v.z;
      if (v.z > b.maxZ) b.maxZ = v.z;
    }
  return b;
}
P6QuantBounds toQuantBounds(const Bounds3& b) {
  return {b.minX, b.maxX, b.minY, b.maxY, b.minZ, b.maxZ};
}

// The 9 district scenes, built with exactly the calls native.cpp's
// buildAreaSceneModel makes (wet 0, highDetail true on the cached path).
Model districtScene(AreaId area) {
  switch (area) {
    case AreaId::Canal: return buildCanalSceneModel();
    case AreaId::KelleySquare: return buildKelleySceneModel();
    case AreaId::WorcesterCommon: return buildCommonSceneModel();
    case AreaId::PortlandStreet: return buildPortlandSceneModel();
    case AreaId::SouthbridgeStreet: return buildSouthbridgeScene();
    case AreaId::NorwichStreet: return buildNorwichSceneModel(true);
    case AreaId::QuinsigamondLake: return buildLakeSceneModel(0.f);
    case AreaId::TechnocopiaLobby: return buildTechnocopiaLobbyModel();
    case AreaId::TechnocopiaResearch: return buildTechnocopiaFloor6Model(true);
    case AreaId::Market:
    case AreaId::Count: return Model{};
  }
  return Model{};
}
Model marketHall() {
  std::array<float, kMarketHallTiles.size()> tileWet{};
  tileWet.fill(0.f);
  return buildMarketHallModel(0.f, tileWet);
}

// ---- Section 1: hypothesis A ---------------------------------------
void dualQuaternionTests() {
  std::cout << "--- 1: hypothesis A (dual quaternion vs affine) ---\n";
  // Construction: the extracted translation recovers (tx, 0, tz) and
  // the real part is unit, over a facing/translation sweep.
  const float facings[] = {0.f, 1.5707963f, -1.5707963f, 3.14159265f, 0.7f, -2.1f, 0.03f, 5.9f};
  float maxTransErr = 0.f, maxUnitErr = 0.f;
  for (float f : facings) {
    for (float tx : {-8.f, 0.f, 3.25f}) {
      for (float tz : {-6.f, 0.f, 2.5f}) {
        const auto q = p6DualQuatFromYRotTrans(f, tx, tz);
        const auto t = p6DualQuatTranslation(q);
        maxTransErr = std::max({maxTransErr, std::fabs(t.x - tx), std::fabs(t.y),
                                std::fabs(t.z - tz)});
        const float n2 = q.rw * q.rw + q.rx * q.rx + q.ry * q.ry + q.rz * q.rz;
        maxUnitErr = std::max(maxUnitErr, std::fabs(n2 - 1.f));
      }
    }
  }
  require(maxTransErr < 1e-5f, "DQ translation extraction recovers (tx,0,tz) within 1e-5");
  require(maxUnitErr < 1e-6f, "DQ real part is unit within 1e-6");
  std::cout << "MATHADV P6 dq_construct max_trans_err=" << maxTransErr
            << " max_unit_err=" << maxUnitErr << "\n";

  // Equivalence: DQ vs affine over EVERY vertex of the 78 cached looks
  // plus all 19 canonical boss models, at every sweep facing, with a
  // translation. Same 1e-5 bound as the Phase 1 pose equivalence.
  npcMeshCacheInvalidate();
  float maxPosDev = 0.f, maxNormDev = 0.f;
  std::size_t vertsChecked = 0;
  auto checkModel = [&](const Model& m) {
    for (const auto& part : m.parts) {
      for (const auto& v : part.mesh.vertices) {
        const P6Vec3 p{v.x, v.y, v.z};
        const P6Vec3 n{v.nx, v.ny, v.nz};
        for (float f : facings) {
          const float c = std::cos(f), s = std::sin(f);
          const auto q = p6DualQuatFromYRotTrans(f, 3.25f, -2.5f);
          const auto dp = p6DualQuatTransform(q, p);
          const auto ap = p6AffineYRotTrans(c, s, 3.25f, -2.5f, p);
          const auto dn = p6DualQuatRotate(q, n);
          const auto an = p6AffineRotateY(c, s, n);
          maxPosDev = std::max({maxPosDev, std::fabs(dp.x - ap.x), std::fabs(dp.y - ap.y),
                                std::fabs(dp.z - ap.z)});
          maxNormDev = std::max({maxNormDev, std::fabs(dn.x - an.x), std::fabs(dn.y - an.y),
                                 std::fabs(dn.z - an.z)});
        }
        ++vertsChecked;
      }
    }
  };
  for (const auto& look : allNpcLooks()) checkModel(npcMeshCacheEntryNpc(look).model);
  for (const auto& look : kPedestrianLooks) checkModel(npcMeshCacheEntryPedestrian(look).model);
  for (const auto& bm : allBossModels()) checkModel(bm.model);
  require(maxPosDev < 1e-5f, "DQ vs affine positions agree within 1e-5 over the cast");
  require(maxNormDev < 1e-5f, "DQ vs affine normals agree within 1e-5 over the cast");
  std::cout << "MATHADV P6 dq_affine verts_checked=" << vertsChecked << " max_pos_dev=" << maxPosDev
            << " max_normal_dev=" << maxNormDev << " affine_ops=" << kP6AffinePoseOps.mul << "mul+"
            << kP6AffinePoseOps.add << "add dq_ops=" << kP6DualQuatPoseOps.mul << "mul+"
            << kP6DualQuatPoseOps.add << "add dq_blend_ops=" << kP6DualQuatBlendPoseOps.mul
            << "mul+" << kP6DualQuatBlendPoseOps.add << "add+" << kP6DualQuatBlendPoseOps.special
            << "special uniforms_affine=5 uniforms_dq=8\n";
}

// ---- Section 2: hypothesis B ---------------------------------------
// Attribute census + quantization round-trip over the real geometry:
// 78 cached looks, 19 canonical bosses, the Market hall, 9 district
// scenes, and all vistas.
struct CensusModel {
  const char* group;
  Model model;
};
std::vector<CensusModel> censusModels() {
  std::vector<CensusModel> out;
  npcMeshCacheInvalidate();
  for (const auto& look : allNpcLooks())
    out.push_back({"npc", npcMeshCacheEntryNpc(look).model});
  for (const auto& look : kPedestrianLooks)
    out.push_back({"pedestrian", npcMeshCacheEntryPedestrian(look).model});
  for (const auto& bm : allBossModels()) out.push_back({"boss", bm.model});
  out.push_back({"hall", marketHall()});
  for (int a = 0; a < static_cast<int>(AreaId::Count); a++) {
    const auto area = static_cast<AreaId>(a);
    Model scene = districtScene(area);
    if (!scene.parts.empty()) out.push_back({"scene", scene});
    Model vista = buildAreaVistaModel(area);
    if (!vista.parts.empty()) out.push_back({"vista", vista});
  }
  return out;
}

void quantizationTests() {
  std::cout << "--- 2: hypothesis B (vertex quantization) ---\n";
  static_assert(sizeof(LitVertex) == 60, "LitVertex is 15 floats / 60 bytes");
  static_assert(sizeof(MeshVertex) == 36, "MeshVertex is 9 floats / 36 bytes");
  static_assert(sizeof(P6QuantVertex) == 24, "compact layout is 24 bytes");
  static_assert(sizeof(BoxInstance) == 36, "BoxInstance is 9 floats / 36 bytes");
  const auto models = censusModels();
  require(models.size() >= 78 + 19 + 1 + 9, "census covers looks + bosses + hall + scenes");

  // Range census.
  Bounds3 global;
  float shadeMin = 1e9f, shadeMax = -1e9f, uMin = 1e9f, uMax = -1e9f, vMin = 1e9f, vMax = -1e9f;
  float nMin = 1e9f, nMax = -1e9f, nLenMin = 1e9f, nLenMax = -1e9f;
  float cMin = 1e9f, cMax = -1e9f, roughMin = 1e9f, roughMax = -1e9f, metalMin = 1e9f,
        metalMax = -1e9f;
  float tileMin = 1e9f, tileMax = -1e9f;
  std::size_t verts = 0, parts = 0;
  // Per-group position extents (local models vs world-space scenes).
  std::map<std::string, Bounds3> groupBounds;
  for (const auto& cm : models) {
    const Bounds3 b = p6ModelBounds(cm.model);
    auto& gb = groupBounds[cm.group];
    gb.minX = std::min(gb.minX, b.minX);
    gb.maxX = std::max(gb.maxX, b.maxX);
    gb.minY = std::min(gb.minY, b.minY);
    gb.maxY = std::max(gb.maxY, b.maxY);
    gb.minZ = std::min(gb.minZ, b.minZ);
    gb.maxZ = std::max(gb.maxZ, b.maxZ);
    global.minX = std::min(global.minX, b.minX);
    global.maxX = std::max(global.maxX, b.maxX);
    global.minY = std::min(global.minY, b.minY);
    global.maxY = std::max(global.maxY, b.maxY);
    global.minZ = std::min(global.minZ, b.minZ);
    global.maxZ = std::max(global.maxZ, b.maxZ);
    for (const auto& part : cm.model.parts) {
      ++parts;
      cMin = std::min({cMin, part.r, part.g, part.b});
      cMax = std::max({cMax, part.r, part.g, part.b});
      roughMin = std::min(roughMin, part.roughness);
      roughMax = std::max(roughMax, part.roughness);
      metalMin = std::min(metalMin, part.metalness);
      metalMax = std::max(metalMax, part.metalness);
      tileMin = std::min(tileMin, static_cast<float>(part.textureSlot));
      tileMax = std::max(tileMax, static_cast<float>(part.textureSlot));
      for (const auto& v : part.mesh.vertices) {
        ++verts;
        shadeMin = std::min(shadeMin, v.shade);
        shadeMax = std::max(shadeMax, v.shade);
        uMin = std::min(uMin, v.u);
        uMax = std::max(uMax, v.u);
        vMin = std::min(vMin, v.v);
        vMax = std::max(vMax, v.v);
        nMin = std::min({nMin, v.nx, v.ny, v.nz});
        nMax = std::max({nMax, v.nx, v.ny, v.nz});
        const float len = std::sqrt(v.nx * v.nx + v.ny * v.ny + v.nz * v.nz);
        nLenMin = std::min(nLenMin, len);
        nLenMax = std::max(nLenMax, len);
      }
    }
  }
  require(shadeMin >= 0.f && shadeMax <= 1.f, "mesh shades in [0,1]");
  require(uMin >= 0.f && uMax <= 1.f && vMin >= 0.f && vMax <= 1.f, "UVs in [0,1]");
  require(nMin >= -1.f && nMax <= 1.f, "normal components in [-1,1]");
  require(tileMin >= -1.f && tileMax <= 16.f, "texture tiles in [-1,16]");
  require(cMin >= 0.f && cMax <= 1.f, "part colors in [0,1]");
  require(roughMin >= 0.f && roughMax <= 1.f && metalMin >= 0.f && metalMax <= 1.f,
          "roughness/metalness in [0,1]");
  std::cout << "MATHADV P6 census models=" << models.size() << " parts=" << parts
            << " verts=" << verts << " global_bounds=[" << global.minX << "," << global.maxX
            << "]x[" << global.minY << "," << global.maxY << "]x[" << global.minZ << ","
            << global.maxZ << "] shade=[" << shadeMin << "," << shadeMax << "] uv=[" << uMin << ","
            << uMax << "]x[" << vMin << "," << vMax << "] normal_len=[" << nLenMin << ","
            << nLenMax << "] tile=[" << tileMin << "," << tileMax << "] rough=[" << roughMin
            << "," << roughMax << "] metal=[" << metalMin << "," << metalMax << "]\n";
  for (const auto& kv : groupBounds) {
    const auto& b = kv.second;
    std::cout << "MATHADV P6 group_bounds " << kv.first << " x[" << b.minX << "," << b.maxX
              << "] y[" << b.minY << "," << b.maxY << "] z[" << b.minZ << "," << b.maxZ << "]\n";
  }

  // Round-trip errors. Sun direction: the single source of truth.
  const float sunLen = std::sqrt(kShadowSunDir[0] * kShadowSunDir[0] +
                                 kShadowSunDir[1] * kShadowSunDir[1] +
                                 kShadowSunDir[2] * kShadowSunDir[2]);
  const P6Vec3 sun{kShadowSunDir[0] / sunLen, kShadowSunDir[1] / sunLen,
                   kShadowSunDir[2] / sunLen};
  float maxPosErrPerModel = 0.f, maxPosErrGlobal = 0.f;
  std::map<std::string, float> groupPosErrModel, groupPosErrGlobal;
  float maxAngOct8 = 0.f, maxAngOct16 = 0.f, maxAngByte = 0.f;
  std::size_t flipsOct8 = 0, flipsOct16 = 0, flipsByte = 0, normalsChecked = 0;
  float maxUvErr = 0.f, maxColorErr = 0.f, maxRoughErr = 0.f, maxMetalErr = 0.f;
  const P6QuantBounds globalQ = toQuantBounds(global);
  auto bandOf = [&](P6Vec3 n) {
    const float ndl = std::max(0.f, n.x * sun.x + n.y * sun.y + n.z * sun.z);
    return p6BandDirect(ndl);
  };
  auto angErr = [](P6Vec3 a, P6Vec3 b) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z;
    d = d < -1.f ? -1.f : (d > 1.f ? 1.f : d);
    return std::acos(d) * 57.2957795f;
  };
  for (const auto& cm : models) {
    const P6QuantBounds perModel = toQuantBounds(p6ModelBounds(cm.model));
    for (const auto& part : cm.model.parts) {
      maxColorErr = std::max({maxColorErr, std::fabs(p6DequantU8(p6QuantU8(part.r)) - part.r),
                              std::fabs(p6DequantU8(p6QuantU8(part.g)) - part.g),
                              std::fabs(p6DequantU8(p6QuantU8(part.b)) - part.b)});
      maxRoughErr = std::max(maxRoughErr,
                             std::fabs(p6DequantU8(p6QuantU8(part.roughness)) - part.roughness));
      maxMetalErr = std::max(maxMetalErr,
                             std::fabs(p6DequantU8(p6QuantU8(part.metalness)) - part.metalness));
      for (const auto& v : part.mesh.vertices) {
        const P6Vec3 p{v.x, v.y, v.z};
        const auto qp = p6QuantizePos16(p, perModel);
        const auto dp = p6DequantizePos16(qp, perModel);
        maxPosErrPerModel = std::max({maxPosErrPerModel, std::fabs(dp.x - p.x),
                                      std::fabs(dp.y - p.y), std::fabs(dp.z - p.z)});
        const auto qg = p6QuantizePos16(p, globalQ);
        const auto dg = p6DequantizePos16(qg, globalQ);
        maxPosErrGlobal = std::max({maxPosErrGlobal, std::fabs(dg.x - p.x), std::fabs(dg.y - p.y),
                                    std::fabs(dg.z - p.z)});
        float& geM = groupPosErrModel[cm.group];
        geM = std::max({geM, std::fabs(dp.x - p.x), std::fabs(dp.y - p.y),
                        std::fabs(dp.z - p.z)});
        float& geG = groupPosErrGlobal[cm.group];
        geG = std::max({geG, std::fabs(dg.x - p.x), std::fabs(dg.y - p.y),
                        std::fabs(dg.z - p.z)});
        const P6Vec3 n{v.nx, v.ny, v.nz};
        const float nLen = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        if (nLen > 1e-6f) {
          const P6Vec3 nu{n.x / nLen, n.y / nLen, n.z / nLen};
          const float baseBand = bandOf(nu);
          const P6Vec3 o8 = p6OctDecode8(p6OctEncode8(nu));
          const P6Vec3 o16 = p6OctDecode16(p6OctEncode16(nu));
          const P6Vec3 by = p6ByteDecodeNormal(p6ByteEncodeNormal(nu));
          maxAngOct8 = std::max(maxAngOct8, angErr(nu, o8));
          maxAngOct16 = std::max(maxAngOct16, angErr(nu, o16));
          maxAngByte = std::max(maxAngByte, angErr(nu, by));
          if (bandOf(o8) != baseBand) ++flipsOct8;
          if (bandOf(o16) != baseBand) ++flipsOct16;
          if (bandOf(by) != baseBand) ++flipsByte;
          ++normalsChecked;
        }
        maxUvErr = std::max({maxUvErr, std::fabs(p6HalfToFloat(p6FloatToHalf(v.u)) - v.u),
                             std::fabs(p6HalfToFloat(p6FloatToHalf(v.v)) - v.v)});
      }
    }
  }
  // Pixel scale at the computed target: 900 px over 2*halfH=12.8 units.
  constexpr float pxPerUnit = 900.f / 12.8f;
  require(maxPosErrPerModel < 0.001f, "per-model uint16 positions within 0.001 world units");
  std::cout << "MATHADV P6 quant pos_err_per_model=" << maxPosErrPerModel << " ("
            << maxPosErrPerModel * pxPerUnit << " px) pos_err_global=" << maxPosErrGlobal << " ("
            << maxPosErrGlobal * pxPerUnit << " px) ang_oct8_deg=" << maxAngOct8
            << " ang_oct16_deg=" << maxAngOct16 << " ang_byte_deg=" << maxAngByte
            << " band_flips_oct8=" << flipsOct8 << " band_flips_oct16=" << flipsOct16
            << " band_flips_byte=" << flipsByte << " normals=" << normalsChecked
            << " uv_half_err=" << maxUvErr << " color_u8_err=" << maxColorErr
            << " rough_u8_err=" << maxRoughErr << " metal_u8_err=" << maxMetalErr << "\n";
  for (const auto& kv : groupPosErrModel) {
    std::cout << "MATHADV P6 quant_group " << kv.first << " pos_err_per_model=" << kv.second
              << " pos_err_global=" << groupPosErrGlobal[kv.first] << "\n";
  }

  // The tag-encoded shade through uint16 over [-16, 1]: the tag must
  // decode exactly and the material shade must recover, for every tag
  // and the full shade sweep INCLUDING s=0, through the Phase 1
  // shader mirror. At s=0 the encoded shade sits exactly on a decode
  // boundary (-(2t-1)); it survives because the width 17 divides
  // 65535 exactly (3855 steps per unit), so every integer boundary is
  // exactly representable. That exactness is pinned: dq == enc at
  // s=0. (The cast's shades are all exactly 1.0; the sweep proves the
  // quantizer, not just the current data.)
  float maxShadeErr = 0.f;
  std::size_t tagCases = 0;
  for (int tag = 1; tag <= 7; tag++) {
    for (int si = 0; si <= 100; si++) {
      const float s = static_cast<float>(si) / 100.f;
      const float enc = actorShade(s, tag);
      require(enc <= -1.f, "tag-encoded shade is <= -1");
      const float dq = p6DequantShade16(p6QuantShade16(enc));
      if (si == 0) require(dq == enc, "s=0 boundary shade is bit-exact after quantization");
      require(dq <= -1.f, "quantized tag-encoded shade stays <= -1");
      const int decoded = static_cast<int>(-dq - 1.f) / 2 + 1;
      require(decoded == tag, "tag decodes exactly after uint16 quantization");
      LitVertex v{};
      v.shade = dq;
      const auto posed = residentShaderPose(v, 0.f, 0.f, 0.f, 0.f, 1.f);
      maxShadeErr = std::max(maxShadeErr, std::fabs(posed.materialShade - s));
      ++tagCases;
    }
  }
  require(maxShadeErr < 1e-3f, "material shade recovers within 1e-3 after uint16 quantization");
  // The split representation (tag bits + shade uint16 over [0,1]) has
  // no boundary hazard: exact over the full sweep including s=0, and
  // the re-encoded float recovers through the shader mirror.
  float maxSplitErr = 0.f;
  std::size_t splitCases = 0;
  for (int tag = 0; tag <= 7; tag++) {
    for (int si = 0; si <= 100; si++) {
      const float s = static_cast<float>(si) / 100.f;
      const auto q = p6SplitEncode(s, tag);
      require(q.tag == tag, "split tag is exact");
      const float ds = p6SplitDecodeShade(q);
      require(std::fabs(ds - s) < 1e-4f, "split shade recovers within 1e-4");
      LitVertex v{};
      v.shade = actorShade(ds, tag);
      const auto posed = residentShaderPose(v, 0.f, 0.f, 0.f, 0.f, 1.f);
      maxSplitErr = std::max(maxSplitErr, std::fabs(posed.materialShade - s));
      ++splitCases;
    }
  }
  require(maxSplitErr < 1e-4f, "split shade recovers through the mirror within 1e-4");
  std::cout << "MATHADV P6 quant shade_tag_cases=" << tagCases << " max_shade_err=" << maxShadeErr
            << " shade_resolution=" << (17.f / 65535.f)
            << " split_cases=" << splitCases << " max_split_err=" << maxSplitErr << "\n";

  // Host pack/decode timings (printed, never asserted): the 78-look
  // vertex set, current pack vs quantized pack vs dequantize.
  std::vector<MeshVertex> flatVerts;
  std::vector<ModelPart> flatParts;
  for (const auto& look : allNpcLooks()) {
    const auto& m = npcMeshCacheEntryNpc(look).model;
    for (const auto& part : m.parts)
      for (const auto& v : part.mesh.vertices) {
        flatVerts.push_back(v);
        flatParts.push_back(part);
      }
  }
  for (const auto& look : kPedestrianLooks) {
    const auto& m = npcMeshCacheEntryPedestrian(look).model;
    for (const auto& part : m.parts)
      for (const auto& v : part.mesh.vertices) {
        flatVerts.push_back(v);
        flatParts.push_back(part);
      }
  }
  const std::size_t flatN = flatVerts.size();
  require(flatN > 100000, "timing set covers the full cast");
  std::vector<LitVertex> packed(flatN);
  std::vector<P6QuantVertex> qpacked(flatN);
  std::vector<P6Vec3> decoded(flatN);
  std::uint64_t digest = 0;
  const double packMs = benchPerIter(
      [&](int) {
        std::uint64_t h = 0;
        for (std::size_t i = 0; i < flatN; i++) {
          packed[i] = litVertex(flatVerts[i], flatParts[i]);
          h ^= static_cast<std::uint64_t>(packed[i].x * 1000.f) + i;
        }
        return h;
      },
      20, digest);
  const double qpackMs = benchPerIter(
      [&](int) {
        std::uint64_t h = 0;
        for (std::size_t i = 0; i < flatN; i++) {
          const auto& v = flatVerts[i];
          const auto& part = flatParts[i];
          const auto qp = p6QuantizePos16({v.x, v.y, v.z}, globalQ);
          const auto qn = p6OctEncode16({v.nx, v.ny, v.nz});
          P6QuantVertex q{};
          q.px = qp.x;
          q.py = qp.y;
          q.pz = qp.z;
          q.nx = qn.x;
          q.ny = qn.y;
          q.r = p6QuantU8(part.r);
          q.g = p6QuantU8(part.g);
          q.b = p6QuantU8(part.b);
          q.shade = p6QuantShade16(v.shade);
          q.u = p6FloatToHalf(v.u);
          q.v = p6FloatToHalf(v.v);
          q.tilePlus1 = static_cast<std::uint8_t>(part.textureSlot + 1);
          q.roughness = p6QuantU8(part.roughness);
          q.metalness = p6QuantU8(part.metalness);
          qpacked[i] = q;
          h ^= static_cast<std::uint64_t>(q.px) + (static_cast<std::uint64_t>(q.nx) << 16) + i;
        }
        return h;
      },
      20, digest);
  const double decodeMs = benchPerIter(
      [&](int) {
        std::uint64_t h = 0;
        for (std::size_t i = 0; i < flatN; i++) {
          const auto& q = qpacked[i];
          const P6Vec3 p = p6DequantizePos16({q.px, q.py, q.pz}, globalQ);
          const P6Vec3 n = p6OctDecode16({q.nx, q.ny});
          decoded[i] = {p.x + n.x, p.y + n.y, p.z + n.z};
          h ^= static_cast<std::uint64_t>(decoded[i].x * 1000.f) + i;
        }
        return h;
      },
      20, digest);
  std::cout << "MATHADV P6 quant_timing verts=" << flatN << " pack_ms=" << packMs << " ("
            << packMs * 1e6 / static_cast<double>(flatN) << " ns/vert) qpack_ms=" << qpackMs
            << " (" << qpackMs * 1e6 / static_cast<double>(flatN)
            << " ns/vert) decode_ms=" << decodeMs << " ("
            << decodeMs * 1e6 / static_cast<double>(flatN)
            << " ns/vert) digest=" << digest << " (host only; GPU decode cost device-owed)\n";
}

// ---- Section 3: hypothesis C ---------------------------------------
// What could a hierarchy reject that the existing per-figure
// (npcVisible) and per-box (boxVisible) tests do not already? The
// grid runs the REAL tests over the REAL figure positions and the
// REAL scene bounds. The untested draws are the cached slots (area
// scene, hall, neighbors, vistas) and the fight draws (bosses at
// arena center, players, eggs): the probe tests the cached slots.
void visibilityTests() {
  std::cout << "--- 3: hypothesis C (hierarchical visibility) ---\n";
  // Figures per area: the 38 walk-up spots (real positions) plus the
  // per-area pedestrian crowd at day 1 (real positions, 0 ticks).
  struct Figure {
    AreaId area;
    float x, z;
  };
  std::vector<Figure> figures;
  for (const auto& spot : kWalkupSpots) figures.push_back({spot.area, spot.x, spot.z});
  for (int a = 0; a < static_cast<int>(AreaId::Count); a++) {
    const auto area = static_cast<AreaId>(a);
    const auto crowd = makePedestrianCrowd(area, 1);
    for (int i = 0; i < crowd.count; i++) {
      const auto& p = crowd.pedestrians[static_cast<std::size_t>(i)];
      figures.push_back({area, p.x, p.z});
    }
  }
  require(figures.size() >= 38, "figure set covers all walk-up spots");
  // Scene bounds per area: district scene merged with vista (the
  // neighbor cache entry), plus the Market hall.
  struct SceneEntry {
    AreaId area;
    Bounds3 bounds;
    std::size_t verts;
  };
  std::vector<SceneEntry> scenes;
  for (int a = 0; a < static_cast<int>(AreaId::Count); a++) {
    const auto area = static_cast<AreaId>(a);
    Model merged = districtScene(area);
    Model vista = buildAreaVistaModel(area);
    for (auto& part : vista.parts) merged.parts.push_back(part);
    if (area == AreaId::Market) {
      Model hall = marketHall();
      for (auto& part : hall.parts) merged.parts.push_back(part);
    }
    if (merged.parts.empty()) continue;
    scenes.push_back({area, p6ModelBounds(merged), p6ModelVertexCount(merged)});
  }
  require(scenes.size() == 10, "scene set covers all 10 areas");

  const float zooms[] = {1.0f, 1.5f, 2.0f};
  const float pansX[] = {-8.f, 0.f, 8.f};
  const float pansZ[] = {-6.f, 0.f, 6.f};
  const float aspects[] = {2.2267f, 2.0769f};  // computed target, observed surface
  // At zoom 1, pan 0: NOTHING may be rejected. This pins the Phase 0
  // finding (outdoor culling at zoom 1 never fires) for the figure
  // set and the scene set alike.
  for (float aspect : aspects) {
    CameraFrame frame;
    frame.panX = 0.f;
    frame.panZ = 0.f;
    frame.tiltY = 0.8f;
    frame.tiltZ = 0.55f;
    frame.offsetY = -1.6f;
    frame.zoom = 1.f;
    std::size_t culledFigures = 0;
    for (const auto& f : figures) {
      if (!npcVisible(f.x, f.z, 1.0f, frame, aspect, f.area == AreaId::Market)) ++culledFigures;
    }
    require(culledFigures == 0, "zoom 1 pan 0: no figure is culled");
    std::size_t culledScenes = 0;
    for (const auto& s : scenes) {
      const float half = 6.4f / frame.zoom;
      if (!p6BoundsVisible(s.bounds.minX, s.bounds.maxX, s.bounds.minY, s.bounds.maxY,
                           s.bounds.minZ, s.bounds.maxZ, frame, aspect, half))
        ++culledScenes;
    }
    require(culledScenes == 0, "zoom 1 pan 0: no area scene is rejected");
    std::cout << "MATHADV P6 vis aspect=" << aspect
              << " zoom1_pan0 culled_figures=0 culled_scenes=0\n";
  }
  // The full grid: per (zoom, pan, aspect), the figures the existing
  // test rejects, the neighbor draws a hierarchy could reject, and
  // the vertices those neighbor draws carry. Neighbor scenes are
  // tested at their real offsets for every current area.
  for (float aspect : aspects) {
    for (float zoom : zooms) {
      for (float panX : pansX) {
        for (float panZ : pansZ) {
          CameraFrame frame;
          frame.panX = panX;
          frame.panZ = panZ;
          frame.tiltY = 0.8f;
          frame.tiltZ = 0.55f;
          frame.offsetY = -1.6f;
          frame.zoom = zoom;
          const float half = 6.4f / zoom;
          std::size_t culledFigures = 0;
          for (const auto& f : figures) {
            if (!npcVisible(f.x, f.z, 1.0f, frame, aspect, f.area == AreaId::Market))
              ++culledFigures;
          }
          // Neighbor rejection: for each current area, each loaded
          // neighbor's merged scene at its real offset. Reported as
          // the worst single frame (max over current areas): per
          // frame only one area is current with at most 4 neighbors.
          std::size_t maxRejectedNeighbors = 0, maxRejectedVerts = 0;
          std::size_t maxCulledInArea = 0, maxFiguresInArea = 0;
          for (const auto& cur : scenes) {
            const auto& def = kAreas[static_cast<std::size_t>(cur.area)];
            const AreaId nb[4] = {def.west, def.east, def.south, def.north};
            std::size_t rejectedHere = 0, vertsHere = 0;
            for (AreaId n : nb) {
              if (n == AreaId::Count) continue;
              const SceneEntry* entry = nullptr;
              for (const auto& s : scenes)
                if (s.area == n) entry = &s;
              if (entry == nullptr) continue;
              const auto off = areaNeighborOffset(cur.area, n);
              if (!p6BoundsVisible(entry->bounds.minX + off.first, entry->bounds.maxX + off.first,
                                   entry->bounds.minY, entry->bounds.maxY,
                                   entry->bounds.minZ + off.second,
                                   entry->bounds.maxZ + off.second, frame, aspect, half)) {
                ++rejectedHere;
                vertsHere += entry->verts;
              }
            }
            if (rejectedHere > maxRejectedNeighbors ||
                (rejectedHere == maxRejectedNeighbors && vertsHere > maxRejectedVerts)) {
              maxRejectedNeighbors = rejectedHere;
              maxRejectedVerts = vertsHere;
            }
            std::size_t culledHere = 0, figuresHere = 0;
            for (const auto& f : figures) {
              if (f.area != cur.area) continue;
              ++figuresHere;
              if (!npcVisible(f.x, f.z, 1.0f, frame, aspect, f.area == AreaId::Market))
                ++culledHere;
            }
            if (culledHere > maxCulledInArea) {
              maxCulledInArea = culledHere;
              maxFiguresInArea = figuresHere;
            }
          }
          std::cout << "MATHADV P6 vis_grid aspect=" << aspect << " zoom=" << zoom << " panX="
                    << panX << " panZ=" << panZ << " figures_culled_all_areas=" << culledFigures
                    << "/" << figures.size() << " worst_frame_figures_culled=" << maxCulledInArea
                    << "/" << maxFiguresInArea << " worst_frame_neighbors_rejected="
                    << maxRejectedNeighbors << " worst_frame_rejected_neighbor_verts="
                    << maxRejectedVerts << "\n";
        }
      }
    }
  }
  // The existing per-box test, over a uniform synthetic grid of boxes
  // spanning the arena (labeled synthetic: the district detail boxes
  // are emitted in native.cpp and are not enumerable on host). This
  // bounds what boxVisible already rejects at each zoom.
  for (float zoom : zooms) {
    CameraFrame frame;
    frame.panX = 0.f;
    frame.panZ = 0.f;
    frame.tiltY = 0.8f;
    frame.tiltZ = 0.55f;
    frame.offsetY = -1.6f;
    frame.zoom = zoom;
    const float half = 6.4f / zoom;
    std::size_t total = 0, culled = 0;
    for (float x = -14.f; x <= 14.f; x += 1.f) {
      for (float z = -10.f; z <= 10.f; z += 1.f) {
        BoxInstance b{x, 0.5f, z, 0.5f, 0.5f, 0.5f, 1.f, 1.f, 1.f};
        ++total;
        if (!boxVisible(b, frame, aspects[0], half)) ++culled;
      }
    }
    std::cout << "MATHADV P6 vis_boxes zoom=" << zoom << " synthetic_grid culled=" << culled
              << "/" << total << "\n";
  }
}

// ---- Section 4: hypothesis D ---------------------------------------
// Normal census, band census, and the SH-9 fit to the band function.
void lightingBasisTests() {
  std::cout << "--- 4: hypothesis D (lighting bases) ---\n";
  const auto models = censusModels();
  std::set<std::array<int, 3>> distinctNormals;
  std::size_t axisAligned = 0, totalNormals = 0;
  std::size_t bandHi = 0, bandMid = 0, bandLo = 0, nearBoundary = 0;
  const float sunLen = std::sqrt(kShadowSunDir[0] * kShadowSunDir[0] +
                                 kShadowSunDir[1] * kShadowSunDir[1] +
                                 kShadowSunDir[2] * kShadowSunDir[2]);
  const P6Vec3 sun{kShadowSunDir[0] / sunLen, kShadowSunDir[1] / sunLen,
                   kShadowSunDir[2] / sunLen};
  for (const auto& cm : models) {
    for (const auto& part : cm.model.parts) {
      for (const auto& v : part.mesh.vertices) {
        const float len = std::sqrt(v.nx * v.nx + v.ny * v.ny + v.nz * v.nz);
        if (len < 1e-6f) continue;
        const P6Vec3 n{v.nx / len, v.ny / len, v.nz / len};
        distinctNormals.insert({static_cast<int>(std::lround(n.x * 1000.f)),
                                static_cast<int>(std::lround(n.y * 1000.f)),
                                static_cast<int>(std::lround(n.z * 1000.f))});
        const float m = std::max({std::fabs(n.x), std::fabs(n.y), std::fabs(n.z)});
        if (m > 0.999f) ++axisAligned;
        ++totalNormals;
        const float ndl = std::max(0.f, n.x * sun.x + n.y * sun.y + n.z * sun.z);
        const float band = p6BandDirect(ndl);
        if (band > 0.9f)
          ++bandHi;
        else if (band > 0.5f)
          ++bandMid;
        else
          ++bandLo;
        if (std::fabs(ndl - 0.30f) < 0.01f || std::fabs(ndl - 0.62f) < 0.01f) ++nearBoundary;
      }
    }
  }
  require(totalNormals > 100000, "normal census covers the cast + scenes");
  std::cout << "MATHADV P6 lighting normals=" << totalNormals
            << " distinct_1e3=" << distinctNormals.size() << " axis_aligned=" << axisAligned
            << " band_hi=" << bandHi << " band_mid=" << bandMid << " band_lo=" << bandLo
            << " near_boundary=" << nearBoundary << " diffuse_ops_current=" << kP6CurrentDiffuseOps.mul
            << "mul+" << kP6CurrentDiffuseOps.add << "add+" << kP6CurrentDiffuseOps.special
            << "special sh9_ops=" << kP6Sh9Ops.mul << "mul+" << kP6Sh9Ops.add
            << "add probe_ops=" << kP6ProbeOps.mul << "mul+" << kP6ProbeOps.add
            << "add baked_ops=0\n";

  // Least-squares SH-9 fit to the band function over a Fibonacci
  // sphere grid (N=4000). If SH-9 could reproduce the look, the fit
  // error would be ~0; the band's discontinuities guarantee Gibbs
  // ringing. Double precision for the normal equations.
  constexpr int kSamples = 4000;
  double ata[9][9] = {};
  double atb[9] = {};
  std::vector<std::array<float, 9>> basis(kSamples);
  std::vector<float> target(kSamples);
  const double golden = 2.39996322972865332;
  for (int i = 0; i < kSamples; i++) {
    const double y = 1.0 - 2.0 * (static_cast<double>(i) + 0.5) / kSamples;
    const double r = std::sqrt(std::max(0.0, 1.0 - y * y));
    const double th = golden * i;
    const P6Vec3 n{static_cast<float>(r * std::cos(th)), static_cast<float>(y),
                   static_cast<float>(r * std::sin(th))};
    float b[9];
    p6ShBasis9(n, b);
    for (int k = 0; k < 9; k++) basis[static_cast<std::size_t>(i)][k] = b[k];
    const float ndl = std::max(0.f, n.x * sun.x + n.y * sun.y + n.z * sun.z);
    target[static_cast<std::size_t>(i)] = p6BandDirect(ndl);
    for (int a = 0; a < 9; a++) {
      atb[a] += static_cast<double>(b[a]) * target[static_cast<std::size_t>(i)];
      for (int c = 0; c < 9; c++)
        ata[a][c] += static_cast<double>(b[a]) * static_cast<double>(b[c]);
    }
  }
  // Gaussian elimination with partial pivoting on the 9x9 system.
  double aug[9][10] = {};
  for (int a = 0; a < 9; a++) {
    for (int c = 0; c < 9; c++) aug[a][c] = ata[a][c];
    aug[a][9] = atb[a];
  }
  for (int col = 0; col < 9; col++) {
    int piv = col;
    for (int row = col + 1; row < 9; row++)
      if (std::fabs(aug[row][col]) > std::fabs(aug[piv][col])) piv = row;
    require(std::fabs(aug[piv][col]) > 1e-9, "SH normal equations are non-singular");
    if (piv != col)
      for (int c = 0; c < 10; c++) std::swap(aug[piv][c], aug[col][c]);
    const double d = aug[col][col];
    for (int c = col; c < 10; c++) aug[col][c] /= d;
    for (int row = 0; row < 9; row++) {
      if (row == col) continue;
      const double f = aug[row][col];
      for (int c = col; c < 10; c++) aug[row][c] -= f * aug[col][c];
    }
  }
  float coeffs[9];
  for (int k = 0; k < 9; k++) coeffs[k] = static_cast<float>(aug[k][9]);
  double sqErr = 0.0;
  float maxErr = 0.f, fitMin = 1e9f, fitMax = -1e9f;
  for (int i = 0; i < kSamples; i++) {
    const float fit = p6ShEval9(basis[static_cast<std::size_t>(i)].data(), coeffs);
    const float err = fit - target[static_cast<std::size_t>(i)];
    sqErr += static_cast<double>(err) * err;
    maxErr = std::max(maxErr, std::fabs(err));
    fitMin = std::min(fitMin, fit);
    fitMax = std::max(fitMax, fit);
  }
  const double rms = std::sqrt(sqErr / kSamples);
  // The band takes values in [0.42, 1.0]; a fit that overshoots that
  // range is ringing. Pin the structural finding: SH-9 cannot
  // reproduce the 3-step band.
  require(maxErr > 0.02, "SH-9 fit to the band function has material error (Gibbs)");
  std::cout << "MATHADV P6 sh_fit samples=" << kSamples << " rms_err=" << rms
            << " max_err=" << maxErr << " fit_range=[" << fitMin << "," << fitMax
            << "] band_range=[0.42,1.0] overshoot_lo=" << std::max(0.f, 0.42f - fitMin)
            << " overshoot_hi=" << std::max(0.f, fitMax - 1.0f) << "\n";
  // Probe interpolation sanity: corners reproduce, center averages.
  const float probes[8][3] = {{0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 1.f, 0.f},
                              {0.f, 0.f, 1.f}, {1.f, 0.f, 1.f}, {0.f, 1.f, 1.f}, {1.f, 1.f, 1.f}};
  float out[3] = {};
  p6ProbeTrilinear(probes, 0.f, 0.f, 0.f, out);
  require(out[0] == 0.f && out[1] == 0.f && out[2] == 0.f, "probe corner 000 reproduces");
  p6ProbeTrilinear(probes, 1.f, 1.f, 1.f, out);
  require(out[0] == 1.f && out[1] == 1.f && out[2] == 1.f, "probe corner 111 reproduces");
  p6ProbeTrilinear(probes, 0.5f, 0.5f, 0.5f, out);
  require(std::fabs(out[0] - 0.5f) < 1e-6f && std::fabs(out[1] - 0.5f) < 1e-6f &&
              std::fabs(out[2] - 0.5f) < 1e-6f,
          "probe center averages");
}

// ---- Section 5: hypothesis E ---------------------------------------
// The radial-geometry inventory from the live builders, and the
// SDF-quad tradeoff arithmetic under the game's projection.
void analyticRepresentationTests() {
  std::cout << "--- 5: hypothesis E (analytic procedural representations) ---\n";
  // Telegraph rings: 32 segments x 6 verts = 192 per ring; at most 2
  // rings per boss (executing draws the inner ring too).
  static_assert(kRingSegments == 32, "ring segment count");
  const auto ring = telegraphRing(0.f, 0.f, 1.5f);
  require(ring.size() == 192, "one telegraph ring is 192 vertices");
  require(stateRings(true, false).count == 1, "telegraphing draws 1 ring");
  require(stateRings(false, true).count == 2, "executing draws 2 rings");
  require(stateRings(false, false).count == 0, "idle draws no ring");
  // Rain is already analytic: a fixed pool, closed-form positions, no
  // spawn allocations. Max batch: 96 drops x 2 ends x 4 floats.
  Weather rain;
  rain.phase = WeatherPhase::Rain;
  rain.phaseTicks = 0;
  rain.wetness = 1000;
  rain.particleTick = 0;
  require(rain.particleCount() == 96, "full rain is 96 drops");
  const auto batch = rainBatch(rain, 2.2267f);
  require(batch.count == 192, "rain batch is 192 vertices at full rain");
  require(batch.vertices.size() == static_cast<std::size_t>(kRainMax * 8),
          "rain batch storage is kRainMax x 8 floats");
  const std::size_t rainBytes = static_cast<std::size_t>(batch.count) * 4 * sizeof(float);
  require(rainBytes == 3072, "rain batch is 3072 bytes maximum");
  std::cout << "MATHADV P6 analytic ring_verts=192 max_rings_per_boss=2 rain_verts=192 "
               "rain_bytes=3072 contact_shadow_verts=60 (gfx.h shadow(): 20 segments x 3)\n";

  // SDF-quad tradeoff for one telegraph ring (radius 1.5, band half-
  // width 0.075) at the computed target 2004x900, halfH 6.4, aspect
  // 2.2267, tiltZ 0.55. The quad spans the ring's outer diameter in
  // both axes; every quad pixel pays the SDF evaluation.
  const float outer = 1.5f + 0.075f, inner = 1.5f - 0.075f;
  const float quadW = 2.f * outer, quadD = 2.f * outer;
  const float pxPerUnitX = 2004.f / (2.f * 6.4f * 2.2267f);
  const float pxPerUnitY = 900.f / (2.f * 6.4f);
  const float quadPxW = quadW * pxPerUnitX;
  const float quadPxH = quadD * 0.55f * pxPerUnitY;  // flat ring: z extent compressed by tiltZ
  const float quadPixels = quadPxW * quadPxH;
  const float bandArea = 3.14159265f * (outer * outer - inner * inner);
  const float bandPixels = bandArea * pxPerUnitX * pxPerUnitY * 0.55f;
  require(quadPixels > 10.f * 192.f, "SDF quad evaluates >10x more fragments than ring vertices");
  std::cout << "MATHADV P6 sdf_ring quad_px=" << quadPixels << " band_px=" << bandPixels
            << " overdraw_ratio=" << quadPixels / bandPixels << " ring_verts=192"
            << " frag_per_vert=" << quadPixels / 192.f << "\n";
}

// ---- Section 6: hypothesis F ---------------------------------------
// shadowFit stability, the static depth share, and precomputation
// storage arithmetic.
void precomputationTests() {
  std::cout << "--- 6: hypothesis F (precomputation vs runtime) ---\n";
  // Determinism: identical inputs give bit-identical matrices.
  CameraFrame frame;
  frame.panX = 0.f;
  frame.panZ = 0.f;
  frame.tiltY = 0.8f;
  frame.tiltZ = 0.55f;
  frame.offsetY = -1.6f;
  frame.zoom = 1.f;
  const auto fitA = shadowFit(frame, 2.2267f, 6.4f, 1024);
  const auto fitB = shadowFit(frame, 2.2267f, 6.4f, 1024);
  require(fitA.valid && fitB.valid, "shadowFit valid at the gameplay frame");
  require(std::memcmp(fitA.matrix.m, fitB.matrix.m, sizeof(fitA.matrix.m)) == 0,
          "shadowFit is bit-deterministic for identical inputs");
  // Stability under pan: texel snapping means small pans keep the same
  // matrix. Sweep panX across the full clamp range in 0.05 steps and
  // count distinct matrices; repeat for panZ and zoom.
  auto countDistinct = [](float panX0, float panX1, float panZ0, float panZ1, float half) {
    int distinct = 0;
    ShadowMatrix prev{};
    bool first = true;
    for (float px = panX0; px <= panX1 + 1e-6f; px += 0.05f) {
      for (float pz = panZ0; pz <= panZ1 + 1e-6f; pz += 0.05f) {
        CameraFrame f;
        f.panX = px;
        f.panZ = pz;
        f.tiltY = 0.8f;
        f.tiltZ = 0.55f;
        f.offsetY = -1.6f;
        f.zoom = 1.f;
        const auto fit = shadowFit(f, 2.2267f, half, 1024);
        require(fit.valid, "shadowFit valid across the pan sweep");
        if (first || std::memcmp(fit.matrix.m, prev.m, sizeof(prev.m)) != 0) {
          ++distinct;
          prev = fit.matrix;
          first = false;
        }
      }
    }
    return distinct;
  };
  const int distinctPanX = countDistinct(-8.f, 8.f, 0.f, 0.f, 6.4f);
  const int distinctPanZ = countDistinct(0.f, 0.f, -6.f, 6.f, 6.4f);
  const int distinctZoom15 = countDistinct(-8.f, 8.f, 0.f, 0.f, 6.4f / 1.5f);
  const int distinctZoom2 = countDistinct(-8.f, 8.f, 0.f, 0.f, 6.4f / 2.f);
  std::cout << "MATHADV P6 shadowfit panX_steps=321 distinct=" << distinctPanX
            << " panZ_steps=241 distinct=" << distinctPanZ << " zoom1.5_panX_distinct="
            << distinctZoom15 << " zoom2_panX_distinct=" << distinctZoom2
            << " texel_world_x=" << fitA.texelWorldX << " texel_world_y=" << fitA.texelWorldY
            << " (frustum tracks the camera in whole-texel steps; identical inputs reuse "
               "bit-identically, any pan past one texel changes the matrix)\n";

  // Static depth share: the static set (hall + district scenes +
  // vistas, at neighbor offsets where applicable) vs the Phase 0
  // measured depth totals for the Market scenarios B and F.
  std::size_t staticVertsMarket = p6ModelVertexCount(marketHall());
  const auto& marketDef = kAreas[static_cast<std::size_t>(AreaId::Market)];
  const AreaId marketNb[4] = {marketDef.west, marketDef.east, marketDef.south, marketDef.north};
  for (AreaId n : marketNb) {
    if (n == AreaId::Count) continue;
    staticVertsMarket += p6ModelVertexCount(districtScene(n));
    staticVertsMarket += p6ModelVertexCount(buildAreaVistaModel(n));
  }
  // Phase 0 depth totals (docs/validation/mathadv-phase0-baseline.md):
  // B 115440, F 46626, E 146922.
  const double shareB = static_cast<double>(staticVertsMarket) / 115440.0;
  const double shareF = static_cast<double>(staticVertsMarket) / 46626.0;
  std::cout << "MATHADV P6 static_depth market_static_verts=" << staticVertsMarket
            << " share_of_B=" << shareB << " share_of_F=" << shareF
            << " (Phase 0 depth totals B=115440 F=46626)\n";

  // Storage arithmetic. Current cached-vertex storage: hall + all
  // scenes + all vistas at 60 bytes/vertex, plus the NPC slot budget
  // (Phase 1: 199704 verts). Impostors: 10 static sets x 18 views
  // (3x3 pan grid x 2 zooms, stated assumption) x 256x256 RGBA.
  // Baked ambient: 12 bytes/vertex extra on the same cached verts,
  // x2 for the indoor/outdoor variants.
  std::size_t cachedVerts = p6ModelVertexCount(marketHall());
  for (int a = 0; a < static_cast<int>(AreaId::Count); a++) {
    cachedVerts += p6ModelVertexCount(districtScene(static_cast<AreaId>(a)));
    cachedVerts += p6ModelVertexCount(buildAreaVistaModel(static_cast<AreaId>(a)));
  }
  const std::size_t cachedBytes = cachedVerts * 60;
  const std::size_t npcSlotBytes = 199704u * 60;
  const std::size_t impostorBytes = 10u * 18u * 256u * 256u * 4u;
  const std::size_t bakedBytes = (cachedVerts + 199704u) * 12u;
  std::cout << "MATHADV P6 storage cached_verts=" << cachedVerts
            << " cached_bytes=" << cachedBytes << " npc_slot_bytes=" << npcSlotBytes
            << " impostor_bytes_10x18x256=" << impostorBytes
            << " baked_ambient_bytes=" << bakedBytes
            << " baked_ambient_x2_indoor=" << bakedBytes * 2 << "\n";
}

}  // namespace

int main() {
  dualQuaternionTests();
  quantizationTests();
  visibilityTests();
  lightingBasisTests();
  analyticRepresentationTests();
  precomputationTests();
  std::cout << "MATHADV P6 DONE checks=" << checks << "\n";
  return 0;
}

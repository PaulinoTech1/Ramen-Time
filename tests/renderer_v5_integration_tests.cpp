// ============================================================================
// tests/renderer_v5_integration_tests.cpp
// ============================================================================
// Contract & Integration Verification Suite for Ramen Time Renderer V5.
// Compiles DIRECTLY against Ramen Time's real gameplay/ headers and verifies:
//   1. Exact ABI struct sizes & alignment (8B/16B split stream, 48B BoxRec, 32B Meshlet)
//   2. Live Ramen Time player models (slots 0..11, bars 17..19) & Golden Chicken
//      boss models (phases 1..3, tags 7..16) pack cleanly with 0 tag collisions
//   3. NaN / +-Inf / subnormal invariance of shadowBiasCvxSafe()
//   4. Range-reduced grout I(x) max per-pixel error < 0.01 across +-100k & tiny fw
//   5. AgeTrackedDirtyTileRing = 0 errors across 10,000 out-of-order N=3 & N=4 frames
//   6. CPU-stamped VrsTileMap, DynamicShadowMask64, and GLES3/Vulkan shader contracts
// ============================================================================

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "app/src/main/cpp/renderer_v5/switches_v5.h"
#include "app/src/main/cpp/renderer_v5/v5_gles3_shaders.h"
#include "gameplay/actor_pose.h"
#include "gameplay/boss_resident.h"
#include "gameplay/models.h"
#include "gameplay/render_cache.h"
#include "gameplay/renderer_v5_types.h"
#include "gameplay/wayfinding_arrow_mesh.h"

namespace {

long gChecks = 0;
void require(bool cond, const char* what) {
  ++gChecks;
  if (!cond) {
    std::cerr << "FAILED: " << what << "\n";
    std::exit(1);
  }
}

double groutExactD(double x, double h) {
  const double u = x + 0.5;
  const double fl = std::floor(u);
  return 2.0 * h * fl + std::clamp((u - fl) - 0.5, -h, h);
}

ramen::Player makePlayer(int hp) {
  ramen::Player p;
  p.present = true;
  p.connected = true;
  p.x = 0.0f;
  p.z = 3.5f;
  p.health = hp;
  p.facingX = 0.0f;
  p.facingZ = -1.0f;
  return p;
}

} // namespace

int main() {
  using namespace ramen::v5;

  // Draws share one dispatch. Each keeps a disjoint command slice and counter,
  // including a draw that spans a full workgroup and a partial workgroup.
  {
    std::array<MeshletCullGroup,3> groups{};
    const uint32_t a = appendMeshletCullGroups(groups, 0, kMeshletCullGroupSize + 1, 2);
    const uint32_t b = appendMeshletCullGroups(std::span(groups).subspan(a), kMeshletCullGroupSize + 1, 17, 4);
    require(a == 2 && b == 1, "workgroups cover two draws in one dispatch");
    require(groups[0].firstMeshlet == 0 && groups[0].meshletCount == kMeshletCullGroupSize &&
            groups[1].firstMeshlet == kMeshletCullGroupSize && groups[1].meshletCount == 1,
            "full and partial groups cover each meshlet once");
    require(groups[0].firstCommand == 0 && groups[1].firstCommand == 0 &&
            groups[0].drawIndex == 2 && groups[1].drawIndex == 2,
            "groups of the same draw share the command range and counter");
    require(groups[2].firstMeshlet == kMeshletCullGroupSize + 1 && groups[2].meshletCount == 17 &&
            groups[2].firstCommand == kMeshletCullGroupSize + 1 && groups[2].drawIndex == 4,
            "the second draw starts after the first command slice");
    require(appendMeshletCullGroups(std::span(groups).last(1), 90, kMeshletCullGroupSize + 1, 6) == 0 &&
            groups[2].drawIndex == 4, "overflow leaves existing groups intact for direct-draw fallback");
  }

  // The resident arrow must carry the rotation tag on every vertex and retain
  // its authored colors and pose when the backend uses a local-space mesh.
  for (const auto& color : ramen::kWayfindingArrowColors) {
    const auto local = ramen::buildWayfindingArrowMesh(color);
    const auto packed = packModelSplitStream(local);
    require(packed.indices.size() == 288, "arrow keeps its eight boxes");
    for (const auto& vertex : packed.pos) require(vertex.poseTag == 1, "arrow vertex rotates with heading");
    const auto matchesColor = [&](const AttrVertex16& attr) {
      return attr.r == toUnorm8(color[0]) && attr.g == toUnorm8(color[1]) && attr.b == toUnorm8(color[2]);
    };
    require(std::any_of(packed.attr.begin(), packed.attr.end(), matchesColor), "arrow keeps the intent fill color");
    for (const auto& heading : {std::array{0.f, 1.f}, std::array{1.f, 0.f}, std::array{0.f, -1.f}, std::array{-2.f, 3.f}}) {
      constexpr float x = 4.25f, z = -6.5f;
      const auto world = ramen::transformModel(local, x, 0.f, z, std::atan2(heading[0], heading[1]));
      const float length = std::hypot(heading[0], heading[1]);
      const float s = heading[0] / length, c = heading[1] / length;
      for (std::size_t i = 0; i < local.parts.size(); ++i) {
        require(world.parts[i].poseTag == 0, "CPU fallback strips the rotation tag");
        for (std::size_t j = 0; j < local.parts[i].mesh.vertices.size(); ++j) {
          const auto& v = local.parts[i].mesh.vertices[j];
          const auto& expected = world.parts[i].mesh.vertices[j];
          require(std::abs(x + v.x*c + v.z*s - expected.x) < 2e-6f &&
                  std::abs(z - v.x*s + v.z*c - expected.z) < 2e-6f && v.y == expected.y,
                  "resident position matches CPU fallback");
          require(std::abs(v.nx*c + v.nz*s - expected.nx) < 2e-6f &&
                  std::abs(-v.nx*s + v.nz*c - expected.nz) < 2e-6f && v.ny == expected.ny,
                  "resident normal matches CPU fallback");
        }
      }
    }
  }

  // 1. Live Ramen Time Player Models (slots 0..11 x 5 states, including bars 17..19)
  for (int slot = 0; slot < 12; ++slot) {
    for (int st = 0; st < 5; ++st) {
      ramen::Player p = makePlayer(st == 1 ? 20 : st == 4 ? 0 : 100);
      if (st == 2) { p.charging = true; p.chargeTime = 0.5f; }
      if (st == 3) { p.reviveTicks = 45; }
      const bool living = p.health > 0;
      const bool anime = ramen::usesAnimeFigure(slot);
      const ramen::Model m = ramen::buildPlayerModel(slot, p, 0, true, false, 0, true);
      const SplitMesh sm = packModelSplitStream(m, TagSource::ResidentPlayer, living, anime, 1, static_cast<uint16_t>(slot + 1));
      require(!sm.pos.empty() && sm.pos.size() == sm.attr.size(), "player split mesh populated");
      require(!sm.indices.empty() && (sm.indices.size() % 3 == 0), "player indices valid triangles");
      require(!sm.meshlets.empty(), "player meshlets generated");

      bool sawHealth = false, sawCharge = false, sawRevive = false;
      for (const auto& pv : sm.pos) {
        require(pv.poseTag <= 19u, "player poseTag in [0..19]");
        require(pv.poseTag < 7u || pv.poseTag > 16u, "player never carries boss tag 7..16");
        if (pv.poseTag == 17u) sawHealth = true;
        if (pv.poseTag == 18u) sawCharge = true;
        if (pv.poseTag == 19u) sawRevive = true;
      }
      if (living) require(sawHealth, "living player preserves health bar tag 17");
      if (st == 2) require(sawCharge, "charging player preserves charge bar tag 18");
      if (st == 3) require(sawRevive, "reviving player preserves revive bar tag 19");

      // Check quantization accuracy on vertex positions & normals
      const Vec3 ext = sm.bounds.extent();
      require(ext.x > 0.0f && ext.y > 0.0f && ext.z > 0.0f, "valid AABB extent");
      for (size_t i = 0; i < sm.attr.size(); ++i) {
        const Vec3 dn = decodeOct16(sm.attr[i].octX, sm.attr[i].octY);
        const float len = std::sqrt(dot3(dn, dn));
        require(std::abs(len - 1.0f) < 1e-4f, "decoded oct16 normal is unit length");
      }
    }
  }

  // 2. Live Ramen Time Golden Chicken Boss Models (Phases 1..3, tags 7..16)
  for (int phase = 1; phase <= 3; ++phase) {
    ramen::GoldenChicken boss;
    boss.x = 0.0f; boss.z = 0.0f; boss.directionX = 0.0f; boss.directionZ = 1.0f;
    const ramen::Model bm = ramen::bossCanonicalModel(boss, 500, 500, phase, false);
    const SplitMesh sm = packModelSplitStream(bm, TagSource::ResidentBoss, true, false, phase, 99u);
    require(!sm.pos.empty() && !sm.indices.empty(), "boss split mesh populated");
    for (const auto& pv : sm.pos) {
      require(pv.poseTag >= 7u && pv.poseTag <= 16u, "boss tags stay strictly inside 7..16");
    }
    const double acmr = computeAcmr(sm.indices, 32);
    require(acmr > 0.0 && acmr <= 2.2, "Forsyth ACMR bounded");
  }

  // 3. NaN / +-Inf / Subnormal CVX-Bias Verification (R5-08)
  {
    const float qnan = std::numeric_limits<float>::quiet_NaN();
    const float snan = std::numeric_limits<float>::signaling_NaN();
    const float pinf = std::numeric_limits<float>::infinity();
    const float ninf = -std::numeric_limits<float>::infinity();
    const float dmin = std::numeric_limits<float>::denorm_min();
    const float bMax = ramen::kShadowBiasBase + ramen::kShadowBiasSlope * ramen::kShadowBiasTanCap;
    const float inputs[] = {qnan, snan, ninf, pinf, -2.0f, -0.0f, +0.0f, dmin, 1e-7f, 0.2316f, 0.5f, 1.0f, 2.0f};
    for (float x : inputs) {
      const float b = shadowBiasCvxSafe(x);
      require(std::isfinite(b), "shadowBiasCvxSafe always finite");
      require(b >= ramen::kShadowBiasBase - 1e-6f && b <= bMax + 1e-6f, "shadowBiasCvxSafe within [b0, bMax]");
    }
  }

  // 4. Range-Reduced Grout Precision Across +-100,000 and tiny fw (R5-08)
  {
    double maxErr = 0.0;
    const float h = 0.015f;
    for (float off : {-100000.0f, -10000.0f, 0.0f, 10000.0f, 100000.0f}) {
      for (float fw : {1e-5f, 1e-4f, 1e-3f, 0.015f, 0.085f, 1.0f, 3.7f, 25.0f}) {
        for (int i = 0; i < 128; ++i) {
          const float xf = static_cast<float>(double(off) + (double(i) + 0.5) / 128.0);
          const double ref = (groutExactD(double(xf) + 0.5 * double(fw), h) -
                              groutExactD(double(xf) - 0.5 * double(fw), h)) / double(fw);
          const float got = groutCoverageRangeReduced(xf, fw, h);
          require(std::isfinite(got) && got >= 0.0f && got <= 1.0f, "grout finite and in [0,1]");
          maxErr = std::max(maxErr, std::abs(double(got) - ref));
        }
      }
    }
    require(maxErr < 0.01, "range-reduced grout max per-pixel error < 0.01 across +-100k");
  }

  // 5. Out-of-Order Swapchain AgeTrackedDirtyTileRing (N=3 and N=4, 10,000 frames)
  for (int swapN : {3, 4}) {
    AgeTrackedDirtyTileRing ring;
    ring.reset();
    std::vector<std::vector<uint32_t>> swapImg(static_cast<size_t>(swapN),
                                               std::vector<uint32_t>(AgeTrackedDirtyTileRing::kTotalTiles, 0u));
    std::vector<uint32_t> truth(AgeTrackedDirtyTileRing::kTotalTiles, 0u);
    std::mt19937 rng(9999), acqRng(424242);
    int heldSlot = 0;
    int errs = 0;
    for (int f = 1; f <= 10000; ++f) {
      const bool pan = (f % 173 == 0);
      ring.beginFrame(pan ? static_cast<float>(f) : 0.0f, 0.0f, 6.4f);
      if (pan) {
        std::fill(truth.begin(), truth.end(), static_cast<uint32_t>(f));
      } else {
        for (int a = 0; a < 5; ++a) {
          const int tx = static_cast<int>(rng() % AgeTrackedDirtyTileRing::kTilesX);
          const int ty = static_cast<int>(rng() % AgeTrackedDirtyTileRing::kTilesY);
          ring.markDirtyPixelRect(tx * 32, ty * 32, tx * 32 + 31, ty * 32 + 31);
          truth[static_cast<size_t>(ty * AgeTrackedDirtyTileRing::kTilesX + tx)] = static_cast<uint32_t>(f);
        }
      }
      int imgIdx = 0;
      if (f % 37 == 0) heldSlot = static_cast<int>(acqRng() % swapN);
      if ((f % 37) < 6) imgIdx = (heldSlot + 1 + (f % (swapN - 1))) % swapN;
      else if ((f % 37) == 6) imgIdx = heldSlot;
      else imgIdx = static_cast<int>(acqRng() % swapN);

      const auto mask = ring.acquireImageDirtyMask(static_cast<uint32_t>(imgIdx));
      auto& dst = swapImg[static_cast<size_t>(imgIdx)];
      for (int i = 0; i < AgeTrackedDirtyTileRing::kTotalTiles; ++i) {
        if ((mask[static_cast<size_t>(i >> 6)] & (1ULL << (i & 63))) != 0ULL) dst[static_cast<size_t>(i)] = truth[static_cast<size_t>(i)];
        if (dst[static_cast<size_t>(i)] != truth[static_cast<size_t>(i)]) ++errs;
      }
      ring.commitImagePainted(static_cast<uint32_t>(imgIdx));
    }
    require(errs == 0, "AgeTrackedDirtyTileRing has zero errors under out-of-order acquire");
  }

  // 6. VrsTileMap, DynamicShadowMask64, BoxRecordPre32, Switches & GLES3 Shader Builder
  {
    VrsTileMap vrs;
    vrs.clear(kVrs2x2);
    vrs.stampFinePixelRect(800, 300, 1200, 600);
    const double red = vrs.fragmentReductionFraction();
    require(red > 0.50 && red < 0.75, "CPU-stamped VrsTileMap achieves expected fragment reduction");

    DynamicShadowMask64 dsm;
    dsm.clear();
    dsm.stampUvRect(0.25f, 0.25f, 0.35f, 0.35f);
    require(dsm.needsDynamicSample(0.30f, 0.30f), "DynamicShadowMask64 marks stamped tile");
    require(!dsm.needsDynamicSample(0.90f, 0.90f), "DynamicShadowMask64 skips untouched tile");

    ramen::BoxInstance bi{1.0f, 2.0f, -3.0f, 0.5f, 1.0f, 0.75f, 0.8f, 0.4f, 0.2f};
    const BoxRecordPre32 rec = packBoxInstance(bi, 0.0f);
    require(rec.cosYaw == 1.0f && rec.sinYaw == 0.0f && rec.cx == 1.0f, "BoxRecordPre32 packs BoxInstance");

    const RendererV5Switches sw = RendererV5Switches::loadFromProps();
    require(sw.splitStream && sw.box3Face && sw.groutRangeReduced && sw.shadowCvxBias, "V5 switches default on");
    require(!sw.specSphGauss, "specSphGauss defaults OFF per R5-06 (native pow wins)");
    require(!sw.vulkanBackend, "vulkan_backend defaults OFF: GLES ships; Vulkan is opt-in research (owner decision 2026-12-09, after the Pixel A/B)");

    // Batch B contact-shadow disc: two rings at the GLES blob height,
    // bounds matching the requested ellipse, darker center than edge.
    const ramen::Model disc = buildContactShadowModel(2.0f, -1.0f, 0.48f, 0.32f, 0.22f);
    require(disc.parts.size() == 2, "contact disc has inner and outer rings");
    require(disc.parts[0].mesh.vertices.size() == 60, "contact disc inner ring is 20 triangles");
    require(disc.parts[1].mesh.vertices.size() == 120, "contact disc outer ring is 40 triangles");
    require(disc.parts[0].r < disc.parts[1].r, "contact disc center is darker than edge");
    float minX = 1e9f, maxX = -1e9f, minZ = 1e9f, maxZ = -1e9f;
    bool allBlobHeight = true;
    for (const auto& part : disc.parts)
      for (const auto& v : part.mesh.vertices) {
        minX = std::min(minX, v.x); maxX = std::max(maxX, v.x);
        minZ = std::min(minZ, v.z); maxZ = std::max(maxZ, v.z);
        allBlobHeight = allBlobHeight && v.y == 0.035f && v.ny == 1.0f;
      }
    require(allBlobHeight, "contact disc sits at the GLES blob height with up normals");
    require(std::abs(minX - 1.52f) < 1e-4f && std::abs(maxX - 2.48f) < 1e-4f, "contact disc x bounds match rx");
    require(std::abs(minZ + 1.32f) < 1e-4f && std::abs(maxZ + 0.68f) < 1e-4f, "contact disc z bounds match rz");
    require(buildContactShadowModel(0.0f, 0.0f, 0.0f, 1.0f, 0.22f).parts.empty(), "contact disc rejects degenerate radii");

    const std::string fs = buildGles3LitFragmentShader(true, true);
    require(fs.find("V5_CVX_BIAS_HOIST") != std::string::npos, "GLES3 shader has CVX hoist");
    require(fs.find("V5_GROUT_RANGE_REDUCED") != std::string::npos, "GLES3 shader has range-reduced grout");
  }

  // Batch C: Vulkan resident slot layout. The R1 hall Layer A slot
  // must not collide with any GLES render-cache index range the
  // Vulkan mirrors reuse (static counter/weather, actors, districts,
  // NPCs) or the boss resident base.
  require(ramen::v5::kVkHallLayerASlot >= 4096u + 1024u,
          "hall Layer A slot clears the boss resident range");
  require(ramen::npcCacheIndex(63) < 4096u, "NPC slots clear the boss base");
  require(ramen::districtCacheIndex(11) < static_cast<unsigned>(ramen::kRenderCacheNpcIndexBase),
          "district slots clear the NPC range");
  require(ramen::actorCacheIndex(11) < ramen::districtCacheIndex(0),
          "actor slots clear the district range");

  // Batch C: the Vulkan pack path preserves every part of a
  // multi-part static model (the R1 hall draws the same Model object
  // as GLES; 81 dress parts must survive packing as 81 triangles).
  {
    ramen::Model hall;
    for (int i = 0; i < 81; ++i) {
      ramen::ModelPart part;
      part.r = 0.5f; part.g = 0.4f; part.b = 0.3f;
      const float x = static_cast<float>(i) * 0.1f;
      part.mesh.vertices = {{x, 0.f, 0.f, 0.f, 1.f, 0.f, 0.5f, 0.f, 0.f},
                            {x + 0.05f, 0.05f, 0.f, 0.f, 1.f, 0.f, 0.5f, 0.f, 0.f},
                            {x, 0.f, 0.05f, 0.f, 1.f, 0.f, 0.5f, 0.f, 0.f}};
      hall.parts.push_back(part);
    }
    const auto packed = ramen::v5::packModelSplitStream(hall);
    const auto direct = ramen::v5::packIndexedModelSplitStream(hall);
    require(packed.indices.size() == 81u * 3u,
            "81-part static model packs to 81 triangles");
    require(packed.pos.size() == 81u * 3u,
            "81-part static model keeps every vertex");
    require(direct.meshlets.empty() && !packed.meshlets.empty(), "direct geometry omits culling metadata");
    require(direct.indices == packed.indices, "direct geometry keeps triangle order and indices");
    require(direct.pos.size() == packed.pos.size() && direct.attr.size() == packed.attr.size() &&
            std::memcmp(direct.pos.data(), packed.pos.data(), packed.pos.size() * sizeof(packed.pos[0])) == 0 &&
            std::memcmp(direct.attr.data(), packed.attr.data(), packed.attr.size() * sizeof(packed.attr[0])) == 0,
            "direct and resident geometry have identical vertex streams");
  }

  // Batch E host helpers: mip chains, VRS resampling, contact discs, meshlet frustum.
  {
    require(ramen::v5::mipLevelsFor(256, 256) == 9u, "256 atlas has 9 mip levels");
    require(ramen::v5::mipLevelsFor(1024, 512) == 11u, "1024 logo has 11 mip levels");
    require(ramen::v5::mipLevelsFor(1, 1) == 1u, "1x1 has one mip level");
    require(ramen::v5::mipLevelsFor(100, 50) == 7u, "100x50 has 7 mip levels");

    ramen::v5::VrsTileMap map{};
    map.clear(ramen::v5::kVrs2x2);
    map.stampFinePixelRect(0, 0, 64, 64);
    require(ramen::v5::vrsRateAtPixel(map, 16, 16) == ramen::v5::kVrs1x1,
            "dynamic rect stamps fine rate");
    require(ramen::v5::vrsRateAtPixel(map, 1200, 540) == ramen::v5::kVrs2x2,
            "static area keeps coarse rate");

    const auto disc = ramen::v5::buildContactDiscVerts(1.0f, 2.0f, 0.5f, 0.25f, 0.8f);
    require(disc.size() == 60u, "contact disc is a 20-segment fan");
    require(disc[0].alpha == 0.8f && disc[1].alpha == 0.0f,
            "contact disc fades center to rim");
    require(ramen::v5::buildContactDiscVerts(0.0f, 0.0f, 0.0f, 1.0f, 0.5f).empty(),
            "degenerate contact disc is empty");

    require(ramen::v5::meshletFrustumVisible(0.0f, 0.0f, 1.0f, -5.0f, 5.0f, -5.0f, 5.0f),
            "centered meshlet is visible");
    require(!ramen::v5::meshletFrustumVisible(20.0f, 0.0f, 1.0f, -5.0f, 5.0f, -5.0f, 5.0f),
            "off-screen meshlet is culled");
    require(ramen::v5::meshletFrustumVisible(5.5f, 0.0f, 1.0f, -5.0f, 5.0f, -5.0f, 5.0f),
            "edge-overlapping meshlet stays visible");
  }

  // Surface pre-transform fix (device defect 2026-12-04): the Pixel
  // landscape surface (2404x1080 logical, ROTATION_90) presented the
  // Vulkan scene rotated 90 degrees because the swapchain claimed the
  // surface rotation as pre-applied while shaders emitted upright
  // logical clip. The choice helper must pick IDENTITY when the fixed
  // extent already matches the logical window, and the inverse clip
  // rotation when the fixed extent is the swapped (natural) size.
  {
    using namespace ramen::v5;
    const uint32_t all = kSurfaceTransformIdentity | kSurfaceTransformRotate90 |
                         kSurfaceTransformRotate180 | kSurfaceTransformRotate270;
    const auto logical = chooseSurfaceTransform(all, kSurfaceTransformRotate90,
                                                true, 2404, 1080, 2404, 1080);
    require(logical.preTransform == kSurfaceTransformIdentity && !logical.naturalExtent,
            "logical extent chooses IDENTITY pre-transform");
    require(logical.clipRotation.m00 == 1.0f && logical.clipRotation.m11 == 1.0f &&
            logical.clipRotation.m01 == 0.0f && logical.clipRotation.m10 == 0.0f,
            "logical extent keeps identity clip rotation");

    const auto natural = chooseSurfaceTransform(all, kSurfaceTransformRotate90,
                                                true, 1080, 2404, 2404, 1080);
    require(natural.preTransform == kSurfaceTransformRotate90 && natural.naturalExtent,
            "swapped extent keeps the surface transform");
    // Logical right (1,0) must land on framebuffer down (0,1): the
    // ROTATE_90 surface maps framebuffer down to display right.
    const float fx = natural.clipRotation.m00 * 1.0f + natural.clipRotation.m01 * 0.0f;
    const float fy = natural.clipRotation.m10 * 1.0f + natural.clipRotation.m11 * 0.0f;
    require(fx == 0.0f && fy == 1.0f, "ROTATE_90 clip rotation maps logical right to framebuffer down");
    // Logical down (0,1) must land on framebuffer left (-1,0).
    const float gx = natural.clipRotation.m00 * 0.0f + natural.clipRotation.m01 * 1.0f;
    const float gy = natural.clipRotation.m10 * 0.0f + natural.clipRotation.m11 * 1.0f;
    require(gx == -1.0f && gy == 0.0f, "ROTATE_90 clip rotation maps logical down to framebuffer left");

    const auto r270 = clipRotationForSurfaceTransform(kSurfaceTransformRotate270);
    require(r270.m00 == 0.0f && r270.m01 == 1.0f && r270.m10 == -1.0f && r270.m11 == 0.0f,
            "ROTATE_270 clip rotation is the inverse rotation");
    const auto r180 = clipRotationForSurfaceTransform(kSurfaceTransformRotate180);
    require(r180.m00 == -1.0f && r180.m11 == -1.0f, "ROTATE_180 clip rotation flips both axes");
    const auto noIdentity = chooseSurfaceTransform(kSurfaceTransformRotate90,
                                                   kSurfaceTransformRotate90,
                                                   true, 2404, 1080, 2404, 1080);
    require(noIdentity.preTransform == kSurfaceTransformRotate90,
            "missing IDENTITY support falls back to the surface transform");
    const auto square = chooseSurfaceTransform(all, kSurfaceTransformRotate90,
                                               true, 1080, 1080, 1080, 1080);
    require(square.preTransform == kSurfaceTransformIdentity && !square.naturalExtent,
            "square extent is never treated as swapped");
  }

  // Exterior ground defect (device 2026-12-04): Vulkan rendered the
  // Market exterior black while lit models drew. Every missing
  // surface (district ground, guide bar, district marks) is box()
  // geometry; the box shader negates clip Y, so its emitted top and
  // front faces wind counter-clockwise in framebuffer coordinates
  // (negative signed area) and the box pipelines must pair backface
  // culling with VK_FRONT_FACE_COUNTER_CLOCKWISE. Pin both halves:
  // the district ground/guide boxes pass the emission gate, and the
  // shader face winding is counter-clockwise.
  {
    const ramen::CameraFrame cam = ramen::gameplayCameraFrame();
    const float aspect = 2243.0f / 1080.0f;
    const float half = 6.4f;
    const ramen::BoxInstance ground{0.f, -.22f, 0.f, 8.f, .2f, 10.78f, .3f, .3f, .3f};
    require(ramen::boxVisible(ground, cam, aspect, half),
            "district ground box passes the Vulkan emission gate");
    const ramen::BoxInstance guideStrip{0.f, .1f, 0.f, 6.f, .02f, .12f, .9f, .7f, .1f};
    require(ramen::boxVisible(guideStrip, cam, aspect, half),
            "guide strip box passes the Vulkan emission gate");

    // Replicate v5_box_3face.vert for the first triangle of the top
    // face (lp = (uv.x, +1, -uv.y)) and front face (lp = (uv.x,
    // uv.y, +1)) at unit half-extents, identity clip rotation.
    const float q[3][2] = {{-1.f, -1.f}, {1.f, -1.f}, {1.f, 1.f}};
    auto signedArea = [&](bool topFace) {
      float px[3], py[3];
      for (int i = 0; i < 3; ++i) {
        const float wx = q[i][0];
        const float wy = topFace ? 1.f : q[i][1];
        const float wz = topFace ? -q[i][1] : 1.f;
        px[i] = (wx - cam.panX) / (half * aspect);
        py[i] = -((wy * cam.tiltY - (wz - cam.panZ) * cam.tiltZ + cam.offsetY) / half);
      }
      float area = 0.f;
      for (int i = 0; i < 3; ++i) {
        const int j = (i + 1) % 3;
        area += px[i] * py[j] - px[j] * py[i];
      }
      return area * 0.5f;
    };
    require(signedArea(true) < 0.f,
            "box top face winds counter-clockwise in framebuffer coordinates");
    require(signedArea(false) < 0.f,
            "box front face winds counter-clockwise in framebuffer coordinates");
  }

  std::cout << "renderer_v5_integration_tests: ALL " << gChecks << " checks passed!\n";
  return 0;
}

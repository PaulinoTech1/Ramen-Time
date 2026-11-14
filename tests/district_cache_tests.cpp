// District cache geometry invariants (Engine Round 1, Finding 1).
// Host-side proof for the per-district GPU cache in native.cpp
// (drawCachedNeighborScene): every district's neighbour model (the
// low-detail scene merged with its vista) packs to tag-0 vertices
// under the 65536-vertex cache bound, the merge is exactly
// scene-then-vista, the CPU transform is a pure offset add (so the
// GPU uniform translation renders identically), and the cache-key
// rule is exact: only the lake's geometry depends on wetness.
// The builder switch below mirrors native.cpp buildAreaSceneModel
// exactly (low detail, as the neighbour path calls it); the switch
// itself stays single-sourced in native.cpp.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "gameplay/material_kit.h"
#include "gameplay/mesh.h"
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/technocopia_scene.h"
#include "gameplay/vistas.h"
#include "gameplay/visuals.h"
#include "gameplay/world.h"

static int checks;
static void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::printf("FAIL: %s\n", what);
    std::fflush(stdout);
    std::abort();
  }
}

using namespace ramen;

static Model sceneFor(AreaId area, float wet) {
  switch (area) {
    case AreaId::Canal: return buildCanalSceneModel();
    case AreaId::KelleySquare: return buildKelleySceneModel();
    case AreaId::WorcesterCommon: return buildCommonSceneModel();
    case AreaId::PortlandStreet: return buildPortlandSceneModel();
    case AreaId::SouthbridgeStreet: return buildSouthbridgeScene();
    case AreaId::NorwichStreet: return buildNorwichSceneModel(true);
    case AreaId::QuinsigamondLake: return buildLakeSceneModel(wet);
    case AreaId::TechnocopiaLobby: return buildTechnocopiaLobbyModel();
    case AreaId::TechnocopiaResearch: return buildTechnocopiaFloor6Model(false);
    case AreaId::Market: return Model{};
    case AreaId::Count: return Model{};
  }
  return Model{};
}

static std::vector<LitVertex> packModel(const Model& m) {
  std::vector<LitVertex> out;
  for (const auto& part : m.parts)
    for (const auto& v : part.mesh.vertices) out.push_back(litVertex(v, part));
  return out;
}

static std::uint64_t hashVerts(const std::vector<LitVertex>& v) {
  std::uint64_t h = 1469598103934665603ull;
  const auto* p = reinterpret_cast<const unsigned char*>(v.data());
  for (std::size_t i = 0; i < v.size() * sizeof(LitVertex); i++) {
    h ^= p[i];
    h *= 1099511628211ull;
  }
  return h;
}

static const char* areaName(AreaId a) {
  switch (a) {
    case AreaId::Market: return "Market";
    case AreaId::Canal: return "Canal";
    case AreaId::KelleySquare: return "KelleySquare";
    case AreaId::WorcesterCommon: return "WorcesterCommon";
    case AreaId::PortlandStreet: return "PortlandStreet";
    case AreaId::TechnocopiaLobby: return "TechnocopiaLobby";
    case AreaId::TechnocopiaResearch: return "TechnocopiaResearch";
    case AreaId::SouthbridgeStreet: return "SouthbridgeStreet";
    case AreaId::NorwichStreet: return "NorwichStreet";
    case AreaId::QuinsigamondLake: return "QuinsigamondLake";
    case AreaId::Count: return "Count";
  }
  return "?";
}

int main() {
  // The Market has no neighbour model: the scene builder returns
  // empty and drawAreaSceneAt returns early, so no district slot is
  // ever used for it.
  require(sceneFor(AreaId::Market, 0.f).parts.empty(), "Market scene is empty");
  require(sceneFor(AreaId::Count, 0.f).parts.empty(), "Count scene is empty");

  const float offsets[4][2] = {{8.f, 0.f}, {-8.f, 0.f}, {0.f, 6.f}, {0.f, -6.f}};
  std::size_t totalVerts = 0;
  for (int ai = 0; ai < 10; ai++) {
    const auto area = static_cast<AreaId>(ai);
    if (area == AreaId::Market || area == AreaId::Count) continue;
    const Model scene = sceneFor(area, 0.f);
    const Model vista = buildAreaVistaModel(area);
    const Model merged = mergeModels(scene, vista);
    const std::vector<LitVertex> packed = packModel(merged);
    require(!scene.parts.empty(), "district scene is non-empty");
    require(modelMeshesValid(merged), "merged district model has valid meshes");
    // Tag-0 invariant: the GPU transform decodes a pose tag from any
    // shade <= -1. Every packed vertex must sit in the flat-shade
    // range [0,1] with finite position, normal, and shade.
    bool tag0 = true, finite = true;
    for (const auto& v : packed) {
      if (!(v.shade >= 0.f && v.shade <= 1.f)) tag0 = false;
      if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
          !std::isfinite(v.nx) || !std::isfinite(v.ny) || !std::isfinite(v.nz) ||
          !std::isfinite(v.shade))
        finite = false;
    }
    require(tag0, "district packs tag-0 (shade in [0,1])");
    require(finite, "district packs finite vertices");
    // Cache bound: GpuScene::cached throws at 65536 vertices.
    require(packed.size() < 65536, "district fits the cache bound");
    totalVerts += packed.size();
    // Merge equivalence: the merged model is exactly the scene parts
    // followed by the vista parts, with identical packed bytes.
    const std::vector<LitVertex> ps = packModel(scene);
    const std::vector<LitVertex> pv = packModel(vista);
    require(merged.parts.size() == scene.parts.size() + vista.parts.size(),
            "merge concatenates parts");
    require(packed.size() == ps.size() + pv.size(), "merge adds vertex counts");
    require(ps.empty() || std::memcmp(packed.data(), ps.data(), ps.size() * sizeof(LitVertex)) == 0,
            "merge starts with the scene bytes");
    require(pv.empty() || std::memcmp(packed.data() + ps.size(), pv.data(),
                                      pv.size() * sizeof(LitVertex)) == 0,
            "merge ends with the vista bytes");
    // Transform equivalence: at rotY 0 the CPU transform is a pure
    // offset add on x/z; normals, shade, and UVs are untouched. The
    // GPU uniform translation (pos.xz += actor.xy) is the identical
    // operation, so the cached draw renders the same vertices.
    for (const auto& off : offsets) {
      const Model moved = transformModel(merged, off[0], 0.f, off[1], 0.f);
      bool same = moved.parts.size() == merged.parts.size();
      for (std::size_t pi = 0; same && pi < merged.parts.size(); pi++) {
        const auto& a = merged.parts[pi].mesh.vertices;
        const auto& b = moved.parts[pi].mesh.vertices;
        if (a.size() != b.size()) {
          same = false;
          break;
        }
        for (std::size_t vi = 0; vi < a.size(); vi++) {
          if (b[vi].x != a[vi].x + off[0] || b[vi].z != a[vi].z + off[1] || b[vi].y != a[vi].y ||
              b[vi].nx != a[vi].nx || b[vi].ny != a[vi].ny || b[vi].nz != a[vi].nz ||
              b[vi].shade != a[vi].shade || b[vi].u != a[vi].u || b[vi].v != a[vi].v) {
            same = false;
            break;
          }
        }
      }
      require(same, "CPU transform is a pure offset add");
    }
    // Cache-key rule: the key carries wetness only for the lake. Any
    // other district whose geometry depended on wetness would render
    // stale under that key; the lake must depend on it, or the key
    // would rebuild pointlessly (correct but wasteful: still pinned,
    // because a silently wet-independent lake would mean the water
    // colour regressed).
    const std::uint64_t h0 = hashVerts(packModel(sceneFor(area, 0.f)));
    const std::uint64_t hHalf = hashVerts(packModel(sceneFor(area, 0.5f)));
    const std::uint64_t h1 = hashVerts(packModel(sceneFor(area, 1.f)));
    if (area == AreaId::QuinsigamondLake) {
      require(h0 != h1, "lake geometry depends on wetness (key must carry it)");
    } else {
      require(h0 == hHalf && h0 == h1, "non-lake geometry ignores wetness (key omits it)");
    }
    std::printf("%-20s parts=%3zu verts=%5zu tris=%4zu bytes=%6zu\n", areaName(area),
                merged.parts.size(), packed.size(), modelTriangleCount(merged),
                packed.size() * sizeof(LitVertex));
  }
  std::printf("district total: %zu verts (%zu bytes across all 9 cached districts)\n", totalVerts,
              totalVerts * sizeof(LitVertex));
  std::printf("district_cache_tests: %d checks passed\n", checks);
  return 0;
}

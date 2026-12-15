// Host performance budget pins (autonomous refinement run,
// 2026-12-09). Deterministic counts only: scene model parts/verts
// per district, boss arena venue boxes per fight frame, and the
// transition-prefetch margin (chunk-upload frames vs approach
// frames). Timings are never asserted here; host wall time says
// nothing about Pixel frame pacing (docs/performance.md). The
// ceilings are the measured 2026-12-09 values plus headroom, so a
// scene that grows past its budget fails loudly instead of
// silently eating the frame. Raising a ceiling is a deliberate
// act: update the table in docs/performance.md in the same change.
#include <array>
#include <cstdio>
#include <cstdlib>

#include "gameplay/arena_mechanics.h"
#include "gameplay/boss_arenas.h"
#include "gameplay/boss_shops.h"
#include "gameplay/environment.h"
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/technocopia_scene.h"
#include "gameplay/transition_residency.h"
#include "gameplay/vistas.h"

static int checks;
static void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::printf("FAIL: %s\n", what);
    std::fflush(stdout);
    std::abort();
  }
}

namespace {
struct Budget {
  const char* name;
  std::size_t maxParts;
  std::size_t maxVerts;
};

void checkModel(const Budget& b, const ramen::Model& m) {
  std::size_t verts = 0;
  for (const auto& p : m.parts) verts += p.mesh.vertices.size();
  std::printf("budget %-26s parts=%zu/%zu verts=%zu/%zu\n", b.name,
              m.parts.size(), b.maxParts, verts, b.maxVerts);
  require(m.parts.size() <= b.maxParts, b.name);
  require(verts <= b.maxVerts, b.name);
  // Prefetch margin: chunk-upload frames at the per-frame budget
  // must stay far inside the ~75-frame gate approach (3 units at
  // 2.4 units/s, transition_residency.h). 8 frames is the ceiling;
  // the largest district today needs 4.
  const std::size_t chunkFrames =
      (verts + ramen::kTransitionPrefetchChunkVerts - 1) /
      ramen::kTransitionPrefetchChunkVerts;
  require(chunkFrames <= 8, "prefetch chunk frames within approach margin");
}
}  // namespace

int main() {
  using namespace ramen;
  // Measured 2026-12-09 on main 5fc7522d; ceilings ~25% headroom.
  checkModel({"Market hall layerA", 280, 14200},
             mergeModels(buildMarketHallStaticModel(), buildMarketSceneModel()));
  checkModel({"Market hall weather wet", 48, 1700},
             buildMarketHallWeatherModel(1.f, 1.f));
  checkModel({"Market counter 12p", 200, 7100},
             buildCounterModel(Restaurant{}, 0xFFFu));
  checkModel({"Canal", 340, 12700}, buildCanalSceneModel());
  checkModel({"Kelley", 260, 9700}, buildKelleySceneModel());
  checkModel({"Common", 230, 10800}, buildCommonSceneModel());
  checkModel({"Portland", 225, 8100}, buildPortlandSceneModel());
  // Living Worcester PR4 entrance frame at the Miss Ramen trigger
  // measured 117 parts / 4296 verts; ceiling raised with headroom,
  // same practice as the Canal facade budget in PR3. Remaining-items
  // Betty entrance frame measured 133 parts / 4872 verts.
  checkModel({"Southbridge", 140, 5100}, buildSouthbridgeScene());
  checkModel({"Norwich hi", 190, 6800}, buildNorwichSceneModel(true));
  checkModel({"Norwich lo", 185, 6700}, buildNorwichSceneModel(false));
  checkModel({"Lake wet", 82, 4000}, buildLakeSceneModel(1.f));
  checkModel({"Technocopia lobby", 64, 2300}, buildTechnocopiaLobbyModel());
  checkModel({"Technocopia F6 hi", 145, 5600}, buildTechnocopiaFloor6Model(true));
  checkModel({"Technocopia F6 lo", 90, 3200}, buildTechnocopiaFloor6Model(false));
  for (int a = 0; a < static_cast<int>(AreaId::Count); ++a) {
    char name[64];
    std::snprintf(name, sizeof name, "vista area %d", a);
    checkModel({name, 34, 1650}, buildAreaVistaModel(static_cast<AreaId>(a)));
  }

  // Boss arena venue: floor/trim + structures + shop interior
  // (chef as 3 boxes, steam wisps 2 per pot) + differential props
  // + worst hazard boxes over a 10-minute tick sweep + 4 boundary
  // rails. Measured 42-43 boxes for every boss; ceiling 52.
  for (int b = 0; b < static_cast<int>(BossId::Count); ++b) {
    const auto id = static_cast<BossId>(b);
    const auto& spec = bossArenaSpec(id);
    int boxes = 3 + spec.structureCount;
    for (const auto& bx : bossShopInterior(id)) {
      if (bx.kind == ShopInteriorKind::Shopkeeper) boxes += 3;
      else {
        boxes += 1;
        if (bx.kind == ShopInteriorKind::SteamPot) boxes += 2;
      }
    }
    boxes += static_cast<int>(bossShopDifferentialProps(id).size());
    int maxZones = 0;
    for (std::uint64_t t = 0; t < 36000; t += 30) {
      const auto mech = evaluateArenaMechanics(id, t);
      int z = mech.icePatchActive ? 1 : 0;
      for (int zi = 0; zi < mech.zoneCount; ++zi)
        if (mech.zones[static_cast<std::size_t>(zi)].phase !=
            ArenaHazardPhase::Idle)
          ++z;
      if (z > maxZones) maxZones = z;
    }
    const int total = boxes + maxZones + 4;
    std::printf("budget arena boss=%2d venueBoxes=%d maxHazard=%d total=%d/52\n",
                b, boxes, maxZones, total);
    require(total <= 52, "boss arena venue boxes within budget");
  }

  std::printf("perf_budget_tests: %d checks passed\n", checks);
  return 0;
}

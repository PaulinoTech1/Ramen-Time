// PROTOTYPE ONLY. Do not land as tests/render_cost_tests.cpp without coordinator review.
// Render-cost reconciliation prototype (worker g01, visual re-haul).
//
// What it does: builds every real scene model (gameplay/scenes/), the
// vistas (gameplay/vistas.h) and the Market polish kit
// (gameplay/polish_kit.h), sums triangles per area, and checks each area
// total against its contract cap from 03-scene-contract.md (the same caps
// the harness carries as kSceneAreaBudgets). It prints a per-area table:
// real total vs cap vs the synthetic figure the current harness asserts
// in its frame-budget section.
//
// How to build (single TU only, no cmake, no test suite):
//   g++ -std=c++20 -I ~/workspace/ramen-time-workers/integrated \
//       -fsyntax-only docs/visual/render-cost-real-model-prototype.cpp
//   g++ -std=c++20 -I ~/workspace/ramen-time-workers/integrated \
//       -o /tmp/render-cost-real-model-prototype \
//       docs/visual/render-cost-real-model-prototype.cpp
// The scene headers do not exist in this copy (base main 10db7c0f), so the
// include path MUST point at the coordinator integrated tree. That tree is
// read-only for this worker; this file edits nothing in it. The harness
// file tests/render_cost_tests.cpp is untouched.
//
// Composition rules (the whole point of this prototype is that the three
// accountings disagree, so the rules are stated here, not assumed):
// - Scene: the one combined static model per area each stream delivered
//   (build*SceneModel, buildSouthbridgeScene, buildTechnocopiaLobbyModel,
//   buildTechnocopiaFloor6Model). For Market that is the shell
//   (buildMarketSceneModel) plus the w07 counter props
//   (buildMarketCounterPropsModel); the old hall and counter are listed
//   under Extras, not inside Scene.
// - Vista: buildAreaVistaModel(area); zero for areas with no vista.
// - Extras: real geometry that belongs to the area but lives outside the
//   combined scene builder. Market: the existing hall (684, dry) and
//   counter (540) from environment.h, the polish kit (2088), and the
//   interior dressing (456). Southbridge: the lunch car (252), which
//   buildSouthbridgeScene omits even though the contract counts it
//   against the area. Common and the other areas: no extras in the total.
// - Gated, NOT in the total, printed separately: the Common Convergence
//   disc (264, unlocked only), the Norwich film stand is IN the total
//   (default true; the without-stand figure is printed in the breakdown),
//   the floor 6 low-detail variant, and the lake wet variant.
// - Market hall stack: hall (684) + scene shell + polish (2088) is
//   compared against the 2500 hall-shell slot budget, not the 3300 area
//   cap. That stack is 4068, an ACCEPTED OVERRUN (see below); it is
//   reported, not failed.
//
// Accepted overrun, recorded not failed: the Market hall stack breaks its
// 2500 planning target (4068 vs 2500) and the Market area total therefore
// breaks its 3300 area cap. The polish kit comment says merging the whole
// polish model into the hall passes 2500 only if the hall stays under
// about 400 triangles; the hall is 684 and the shell adds its own mass,
// so the overrun is structural, not a measurement error. Any OTHER area
// breaking its cap fails this prototype (exit 1).
// No em dashes in this file.
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/environment.h"
#include "gameplay/material_kit.h"
#include "gameplay/models.h"
#include "gameplay/polish_kit.h"
#include "gameplay/vistas.h"
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/market_interior.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/technocopia_scene.h"
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"real-model prototype assertion failed: "<<what<<"\n"; std::exit(1); } }
// Contract area caps (kSceneAreaBudgets in the harness) and the synthetic
// per-area figures the harness frame-budget section asserts.
struct AreaRow {
 const char* area;
 std::size_t cap;
 std::size_t synthetic;
 std::size_t scene;
 std::size_t vista;
 std::size_t extras;
 const char* extrasLabel;
};
std::size_t totalOf(const AreaRow& r) { return r.scene+r.vista+r.extras; }
void printRow(const AreaRow& r) {
 const std::size_t real=totalOf(r);
 const long delta=static_cast<long>(real)-static_cast<long>(r.synthetic);
 std::cout<<"  "<<r.area<<" | scene "<<r.scene<<" | vista "<<r.vista
  <<" | extras "<<r.extras<<" | REAL "<<real<<" | cap "<<r.cap
  <<" | synthetic "<<r.synthetic<<" | delta "<<(delta>=0?"+":"")<<delta
  <<" | "<<(real<=r.cap?"PASS":"OVER")<<"\n";
}
} // namespace
int main() {
 // --- Pin the components to the numbers the streams' own tests assert ---
 // If any of these fail, the measurement below is not the scene the
 // streams claim to have built, and the doc must say so.
 std::array<float,kMarketHallTiles.size()> dry{}; dry.fill(0);
 const auto hall=buildMarketHallModel(0,dry);
 require(modelTriangleCount(hall)==684,"the dry market hall is 684 triangles");
 Restaurant r;
 const auto counter=buildCounterModel(r,15);
 require(modelTriangleCount(counter)==540,"a full counter is 540 triangles");
 const auto polish=buildMarketPolishModel();
 require(modelTriangleCount(polish)==2088,"the Market polish model is 2088 triangles");
 const auto interior=buildMarketInteriorModel();
 require(modelTriangleCount(interior)==456,"the Market interior dressing is 456 triangles");
 const auto marketShell=buildMarketSceneModel();
 const auto marketProps=buildMarketCounterPropsModel();
 require(modelTriangleCount(marketShell)<kMarketSceneShellBudget,"the Market shell is under its 2500 slot budget");
 require(modelTriangleCount(marketProps)<kMarketScenePropsBudget,"the Market counter props are under their 800 slot budget");
 const auto canal=buildCanalSceneModel();
 require(modelTriangleCount(canal)==3368,"the Canal scene is 3368 triangles");
 const auto lake=buildLakeSceneModel(0.f);
 require(modelTriangleCount(lake)==1120,"the lake scene is 1120 triangles");
 const auto southbridge=buildSouthbridgeScene();
 require(modelTriangleCount(southbridge)==1108,"the Southbridge scene is 1108 triangles");
 const auto lunchCar=buildSouthbridgeLunchCar();
 require(modelTriangleCount(lunchCar)==252,"the Southbridge lunch car is 252 triangles");
 const auto norwich=buildNorwichSceneModel(true);
 require(modelTriangleCount(norwich)==1800,"the Norwich scene is 1800 triangles with the film stand");
 const auto lobby=buildTechnocopiaLobbyModel();
 require(modelTriangleCount(lobby)==612,"the Technocopia lobby is 612 triangles");
 const auto floor6=buildTechnocopiaFloor6Model(true);
 require(modelTriangleCount(floor6)==1472,"Technocopia floor 6 is 1472 triangles at high detail");
 const auto disc=buildCommonConvergenceDisc(true);
 require(modelTriangleCount(disc)==264,"the unlocked Convergence disc is 264 triangles");
 std::size_t vistaTotal=0;
 for(int i=0;i<kVistaCount;i++) vistaTotal+=modelTriangleCount(vistaModel(static_cast<VistaId>(i)));
 require(vistaTotal==864,"all five vistas total 864 triangles");
 // Determinism: every combined scene model rebuilds identically.
 require(modelTriangleCount(buildMarketSceneModel())==modelTriangleCount(marketShell),"the Market shell rebuilds identically");
 require(modelTriangleCount(buildCanalSceneModel())==modelTriangleCount(canal),"the Canal scene rebuilds identically");
 require(modelTriangleCount(buildCommonSceneModel())==modelTriangleCount(buildCommonSceneModel()),"the Common scene rebuilds identically");
 require(modelTriangleCount(buildKelleySceneModel())==modelTriangleCount(buildKelleySceneModel()),"the Kelley scene rebuilds identically");
 require(modelTriangleCount(buildLakeSceneModel(0.f))==modelTriangleCount(lake),"the lake scene rebuilds identically");
 require(modelTriangleCount(buildNorwichSceneModel(true))==modelTriangleCount(norwich),"the Norwich scene rebuilds identically");
 require(modelTriangleCount(buildPortlandSceneModel())==modelTriangleCount(buildPortlandSceneModel()),"the Portland scene rebuilds identically");
 require(modelTriangleCount(buildSouthbridgeScene())==modelTriangleCount(southbridge),"the Southbridge scene rebuilds identically");
 require(modelTriangleCount(buildTechnocopiaLobbyModel())==modelTriangleCount(lobby),"the lobby rebuilds identically");
 require(modelTriangleCount(buildTechnocopiaFloor6Model(true))==modelTriangleCount(floor6),"floor 6 rebuilds identically");
 // --- Breakdown figures printed for the reconciliation doc ---
 std::cout<<"real-model breakdown (triangles):\n";
 std::cout<<"  Market shell "<<modelTriangleCount(marketShell)<<" + w07 counter props "<<modelTriangleCount(marketProps)
  <<" + interior "<<modelTriangleCount(interior)<<" + hall "<<modelTriangleCount(hall)
  <<" + counter "<<modelTriangleCount(counter)<<" + polish "<<modelTriangleCount(polish)
  <<" + Green Hill vista "<<modelTriangleCount(buildAreaVistaModel(AreaId::Market))<<"\n";
 std::cout<<"  Market hall stack (hall + shell + polish) "
  <<(modelTriangleCount(hall)+modelTriangleCount(marketShell)+modelTriangleCount(polish))
  <<" vs hall-shell slot budget 2500\n";
 std::cout<<"  Canal facades "<<modelTriangleCount(buildCanalFacadesModel())
  <<" + pressure house "<<modelTriangleCount(buildCanalPressureHouseModel())
  <<" + broth lab "<<modelTriangleCount(buildCanalBrothLabModel())
  <<" + micro-props "<<modelTriangleCount(buildCanalMicroPropsModel())<<"\n";
 std::cout<<"  Common fountain+City Hall "<<modelTriangleCount(buildCommonFountainCityHallModel())
  <<" + paths/monuments/trees "<<modelTriangleCount(buildCommonPathsMonumentsTreesModel())
  <<" + vistas "<<modelTriangleCount(buildAreaVistaModel(AreaId::WorcesterCommon))
  <<" + Convergence disc (gated, not in total) "<<modelTriangleCount(disc)<<"\n";
 std::cout<<"  Kelley peanut "<<modelTriangleCount(buildKelleyPeanutModel())
  <<" + shopfronts "<<modelTriangleCount(buildKelleyShopfrontModel())
  <<" + three-decker "<<modelTriangleCount(buildKelleyThreeDeckerModel())<<"\n";
 std::cout<<"  Portland Printers "<<modelTriangleCount(buildPrintersBuildingModel())
  <<" + Union Station vista "<<modelTriangleCount(buildUnionStationVistaModel())
  <<" + dressing "<<modelTriangleCount(buildPortlandDressingModel())<<"\n";
 std::cout<<"  Technocopia lobby shell "<<modelTriangleCount(buildTechnocopiaLobbyShellModel())
  <<" + 5 props "<<modelTriangleCount(lobby) - modelTriangleCount(buildTechnocopiaLobbyShellModel())
  <<"; floor 6 shell "<<modelTriangleCount(buildTechnocopiaFloor6ShellModel())
  <<" + stations high "<<(modelTriangleCount(floor6)-modelTriangleCount(buildTechnocopiaFloor6ShellModel()))
  <<" (low-detail floor 6 total "<<modelTriangleCount(buildTechnocopiaFloor6Model(false))<<")\n";
 std::cout<<"  Lake water "<<modelTriangleCount(buildLakeWaterModel(0.f))
  <<" + bank "<<modelTriangleCount(buildLakeBankModel())
  <<" + brine "<<modelTriangleCount(buildLakeBrineModel())
  <<" (wet lake total "<<modelTriangleCount(buildLakeSceneModel(1.f))<<")\n";
 std::cout<<"  Norwich without film stand "<<modelTriangleCount(buildNorwichSceneModel(false))<<"\n";
 std::cout<<"  Southbridge facades+chimney+parapet "<<modelTriangleCount(southbridge)
  <<" + lunch car (separate builder) "<<modelTriangleCount(lunchCar)<<"\n";
 // --- Per-area table: real vs cap vs synthetic ---
 const std::array<AreaRow,10> rows{{
  {"Market",3300,2496,
   modelTriangleCount(marketShell)+modelTriangleCount(marketProps),
   modelTriangleCount(buildAreaVistaModel(AreaId::Market)),
   modelTriangleCount(hall)+modelTriangleCount(counter)+modelTriangleCount(polish)+modelTriangleCount(interior),
   "hall 684 + counter 540 + polish 2088 + interior 456"},
  {"Canal District",3900,3000,modelTriangleCount(canal),0,0,"none"},
  {"Kelley Square",3800,3000,modelTriangleCount(buildKelleySceneModel()),0,0,"none"},
  {"Worcester Common",4100,3192,modelTriangleCount(buildCommonSceneModel()),
   modelTriangleCount(buildAreaVistaModel(AreaId::WorcesterCommon)),0,"none (disc 264 gated, excluded)"},
  {"Portland Street",3000,2400,modelTriangleCount(buildPortlandSceneModel()),0,0,"none"},
  {"Technocopia lobby",2100,1692,modelTriangleCount(lobby),0,0,"none"},
  {"Technocopia floor 6",3000,2400,modelTriangleCount(floor6),0,0,"none (high detail)"},
  {"Southbridge Street",3000,2400,modelTriangleCount(southbridge),0,
   modelTriangleCount(lunchCar),"lunch car 252 (builder omits it)"},
  {"Norwich Street",2000,1608,modelTriangleCount(norwich),
   modelTriangleCount(buildAreaVistaModel(AreaId::NorwichStreet)),0,"none (film stand included)"},
  {"Quinsigamond Lake",2300,1800,modelTriangleCount(lake),0,0,"none (dry)"},
 }};
 std::cout<<"real-model per-area table (triangles):\n";
 std::size_t realTotal=0, syntheticTotal=0, capSum=0;
 bool failed=false;
 for(const auto& row:rows) {
  printRow(row);
  realTotal+=totalOf(row); syntheticTotal+=row.synthetic; capSum+=row.cap;
  if(std::string(row.area)=="Market") {
   if(totalOf(row)>row.cap)
    std::cout<<"  Market: OVER its "<<row.cap<<" area cap. ACCEPTED OVERRUN (hall stack "
     <<(modelTriangleCount(hall)+modelTriangleCount(marketShell)+modelTriangleCount(polish))
     <<" vs the 2500 hall-shell slot budget). Recorded, not failed.\n";
  } else if(totalOf(row)>row.cap) {
   std::cerr<<"real-model prototype: "<<row.area<<" real total "<<totalOf(row)
    <<" breaks its cap "<<row.cap<<"\n";
   failed=true;
  }
 }
 std::cout<<"  TOTAL real "<<realTotal<<" | caps sum "<<capSum<<" | synthetic "<<syntheticTotal
  <<" | cross-area budget 25000 | real delta vs synthetic "
  <<(static_cast<long>(realTotal)-static_cast<long>(syntheticTotal))<<"\n";
 // Material-kit accounting for the same ten areas, for comparison.
 std::size_t kitTotal=0;
 std::cout<<"material-kit per-area totals (buildAreaKitModel):\n";
 for(int a=0;a<10;a++) {
  const auto m=buildAreaKitModel(static_cast<AreaId>(a));
  kitTotal+=modelTriangleCount(m);
  std::cout<<"  area "<<a<<" kit "<<modelTriangleCount(m)<<" vs kit budget "<<kKitAreaBudgets[static_cast<std::size_t>(a)]<<"\n";
 }
 std::cout<<"  kit TOTAL "<<kitTotal<<" (harness asserts 12652)\n";
 require(kitTotal==12652,"the ten area kits total 12652 triangles");
 require(realTotal<=25000,"the ten real area totals are under the 25000 cross-area budget");
 if(failed) { std::cerr<<"real-model prototype: a non-Market area broke its cap\n"; return 1; }
 std::cout<<"real-model prototype: "<<checks<<" checks passed; real total "<<realTotal
  <<" vs synthetic "<<syntheticTotal<<" vs kit "<<kitTotal<<"\n";
 return 0;
}

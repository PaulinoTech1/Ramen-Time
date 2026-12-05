// PROTOTYPE ONLY. Do not land as tests/render_cost_tests.cpp without coordinator review.
// 3-way merge of tests/render_cost_tests.cpp. Merged total: 3152 checks (verified, see below).
//   (1) Renderer kit harness (d03 copy, identical to main 10db7c0f): 2844 checks.
//   (2) w21 scene/model section (pure addition, +282 checks): 3126 checks.
//   (3) w03 stream 3 snippet 5 (maxPlayerVerts is the max over all four players, 1728 vertices,
//       worstDynamic 6708; +26 checks from the flat-path per-part loops on the new player
//       models): 3152 checks.
// This file is the w21 file plus the w03 snippet, nothing else changed. No helpers or tests duplicated.
// LANDING GATE: this prototype FAILS in a tree with the old buildPlayerModel. In this d03 copy it
// compiles but aborts at the 1728 assertion, exit 1. It passes (3152 checks, exit 0) only with
// w03 gameplay/models.h landed alongside it; verified by compiling this exact file against the
// w03 header tree in /tmp/pose_check. No em dashes in this file.
// Render-cost harness (Sprint A, visual re-haul).
// Host side: builds the material kit's heaviest composition plus the current
// district composition and asserts part/triangle counts and estimated draw
// cost stay inside the budgets in 03-scene-contract.md, against the 30 FPS
// (33.33 ms) frame budget. Device side (Pixel, Boss's hand) is separate:
// tools/gfx-probe.py scenes per area, RamenProfile cpu_render_submission
// P95/P99, warmup 60 s, measure 120 s, repeat 3 times. GPU execution time
// stays UNAVAILABLE and is reported as null, never zero (docs/performance.md).
// Baseline quoted from docs/gfx.md, not measured here: a 5-minute
// render-only fixture (4 player models, phase-2 chicken, 240 eggs,
// simulation frozen) recorded 17,759 samples at 14.653 ms mean submission
// wall time, 13 draws, 216,960 dynamic-upload bytes. Against the 33.33 ms
// budget that leaves about 18.68 ms of headroom in that one frozen scene.
// The kit is static cached geometry, so it adds one draw and zero per-frame
// dynamic upload bytes; this test asserts exactly that.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/environment.h"
#include "gameplay/material_kit.h"
#include "gameplay/models.h"
#include "gameplay/procedural_textures.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/shadow_map.h"
#include "gameplay/visuals.h"
#include "gameplay/render_cache.h"
#include <vector>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"render_cost assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
  for(std::size_t k=0;k<a.parts[i].mesh.vertices.size();k++) {
   const auto& x=a.parts[i].mesh.vertices[k]; const auto& y=b.parts[i].mesh.vertices[k];
   if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.u!=y.u || x.v!=y.v) return false;
  }
 }
 return true;
}
bool modelDiffers(const Model& a,const Model& b) { return !modelIdentical(a,b); }
// --- R1 residency upload accounting (Market hall Layer A / Layer B) ---
// Host mirror of the GpuScene counters in gfx.h: Layer A uploads once
// per GL context (constant revision), Layer B uploads once per weather
// key change. cacheNeedsUpload is the shared policy (render_cache.h),
// so this replay exercises the same decision cached() makes on device.
struct HallUploadSim {
 bool layerAValid{}; unsigned long long layerARevision{};
 bool layerBValid{}; unsigned long long layerBRevision{};
 std::size_t layerAUploads{}, layerABytes{};
 std::size_t layerBUploads{}, layerBBytes{}, lastLayerBBytes{};
 void present(const Model& layerA,const Model& layerB,unsigned long long weatherKey) {
  constexpr unsigned long long kLayerARevision=1; // weather-independent: never bumps
  if(cacheNeedsUpload(layerAValid,layerARevision,kLayerARevision)) {
   ++layerAUploads; layerABytes+=modelVertexCount(layerA)*sizeof(LitVertex);
   layerAValid=true; layerARevision=kLayerARevision;
  }
  if(cacheNeedsUpload(layerBValid,layerBRevision,weatherKey)) {
   const std::size_t bytes=modelVertexCount(layerB)*sizeof(LitVertex);
   ++layerBUploads; layerBBytes+=bytes; lastLayerBBytes=bytes;
   layerBValid=true; layerBRevision=weatherKey;
  }
 }
};
Model weatherLayer(float wet) {
 std::array<float,kMarketHallTiles.size()> tiles{}; tiles.fill(wet);
 return buildMarketHallWeatherModel(wet,tiles);
}
bool packedStreamIdentical(const Model& a,const Model& b) {
 std::vector<LitVertex> pa, pb;
 for(const auto& part:a.parts) for(const auto& v:part.mesh.vertices) pa.push_back(litVertex(v,part));
 for(const auto& part:b.parts) for(const auto& v:part.mesh.vertices) pb.push_back(litVertex(v,part));
 if(pa.size()!=pb.size()) return false;
 for(std::size_t i=0;i<pa.size();i++) {
  const auto& x=pa[i]; const auto& y=pb[i];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.r!=y.r || x.g!=y.g || x.b!=y.b || x.shade!=y.shade || x.u!=y.u || x.v!=y.v || x.texSlot!=y.texSlot || x.roughness!=y.roughness || x.metalness!=y.metalness) return false;
 }
 return true;
}

// --- Scene and model budgets (w21, streams 3-20 deliverables) ---
// This section is the SCENE and MODEL harness. It does not duplicate the
// kit harness above: it takes a Model as input and checks it against a
// named slot budget from 03-scene-contract.md, using synthetic Models
// built here. The other streams' scene and model code does not exist in
// this copy, so the coordinator wires real scene counts at integration
// by calling checkSceneModelBudget with the real Model and its slot.
// Budgets are planning targets, not measured caps (03, citing PDF p. 4:
// set actual limits only after profiling). No em dashes in this section.
// Per-slot static cached triangle budgets, 03-scene-contract.md sections 1-10.
struct SceneSlotBudget { const char* slot; const char* area; std::size_t maxTriangles; };
inline constexpr std::array<SceneSlotBudget,23> kSceneSlotBudgets{{
 {"hall shell and stalls","Market",2500},
 {"counter props","Market",800},
 {"industrial facades","Canal District",3500},
 {"micro-props","Canal District",400},
 {"peanut floor and islands","Kelley Square",1500},
 {"perimeter shopfronts","Kelley Square",2000},
 {"three-decker silhouette","Kelley Square",300},
 {"fountain and City Hall","Worcester Common",1200},
 {"paths monuments and trees","Worcester Common",2500},
 {"convergence disc","Worcester Common",400},
 {"Printers Building","Portland Street",2000},
 {"Union Station vista","Portland Street",400},
 {"ledger office and platform","Portland Street",600},
 {"shell door and elevator","Technocopia lobby",1800},
 {"interior props","Technocopia lobby",300},
 {"research stations total","Technocopia floor 6",3000},
 {"research station each","Technocopia floor 6",800},
 {"facades total","Southbridge Street",3000},
 {"lunch car","Southbridge Street",800},
 {"facades alley placard and stand","Norwich Street",2000},
 {"water and shore","Quinsigamond Lake",1000},
 {"bank kit and buoys","Quinsigamond Lake",800},
 {"brine platform dressing","Quinsigamond Lake",500},
}};
struct SceneAreaBudget { const char* area; std::size_t maxTriangles; };
inline constexpr std::array<SceneAreaBudget,10> kSceneAreaBudgets{{
 {"Market",3300},
 {"Canal District",3900},
 {"Kelley Square",3800},
 {"Worcester Common",4100},
 {"Portland Street",3000},
 {"Technocopia lobby",2100},
 {"Technocopia floor 6",3000},
 {"Southbridge Street",3000},
 {"Norwich Street",2000},
 {"Quinsigamond Lake",2300},
}};
inline constexpr std::size_t kSceneTotalBudget=25000;
inline constexpr int kSceneTargetFps=30;
inline constexpr double kSceneFrameBudgetMs=33.33;
// Per-model vertex budgets, 04-sprint-a-plan.md section 4 Cost. A player
// model goes from about 750 vertices to about 1500 vertices; a boss model
// from 36 vertices (one box) to about 800-1200 vertices, one boss at a time.
inline constexpr std::size_t kPlayerModelVertexBaseline=750;
inline constexpr std::size_t kPlayerModelVertexTarget=1500;
inline constexpr std::size_t kBossModelVertexMin=800;
inline constexpr std::size_t kBossModelVertexMax=1200;
inline constexpr std::size_t kRainVertices=192; // docs/performance.md Phase 12: 96 streaks, 192 vertices
inline constexpr std::size_t kBossBoxVertices=36; // one box, 12 triangles
struct ModelBudgetResult {
 std::size_t triangles{}; std::size_t parts{}; std::size_t vertices{};
 bool withinTriangles{}; bool withinVertices{};
 bool within() const { return withinTriangles && withinVertices; }
};
// Counting helper (b): takes a Model, counts its parts, triangles and
// vertices, and checks it against the budget for its named slot. Triangle
// count is gated by the slot budget; vertex count is gated by the static
// cache bound (65536 packed vertices, cached() throws past it, gfx.h).
// Static cached models are uploaded once per GL context, not through the
// 8190-vertex scratch flush, so scratch is not the static bound; pass
// kKitScratchVertices explicitly when checking a dynamic flush instead.
// Part count is counted and reported, never invented:
// 03-scene-contract.md sets no per-slot part cap, so parts are not gated.
inline ModelBudgetResult checkSceneModelBudget(const Model& m,const SceneSlotBudget& budget,std::size_t maxVertices=kKitStaticCacheVertexLimit) {
 ModelBudgetResult r;
 r.triangles=modelTriangleCount(m); r.parts=m.parts.size(); r.vertices=modelVertexCount(m);
 r.withinTriangles=r.triangles<=budget.maxTriangles;
 r.withinVertices=r.vertices<=maxVertices;
 return r;
}
// Vertex-only check for dynamic models (players, bosses): the budget is a
// vertex count, so withinTriangles is left true (not gated here).
inline ModelBudgetResult checkModelVertexBudget(const Model& m,std::size_t maxVertices) {
 ModelBudgetResult r;
 r.triangles=modelTriangleCount(m); r.parts=m.parts.size(); r.vertices=modelVertexCount(m);
 r.withinTriangles=true;
 r.withinVertices=r.vertices<=maxVertices;
 return r;
}
// Synthetic Model builder for standalone verification: one box part is
// 12 triangles and 36 vertices, so a request for N triangles builds
// N/12 boxes (N must be a multiple of 12; anything else floors).
inline Model makeSyntheticModel(std::size_t triangles) {
 Model m;
 for(std::size_t i=0;i<triangles/12;i++) m.parts.push_back(ModelPart{boxMesh(1,1,1),1.f,1.f,1.f});
 return m;
}
// Cache-slot accounting (d): GpuScene has 6 static slots (gfx.h:24).
// native.cpp assigns slot 0 to the counter, slot 1 to the wet hall, and
// slots 2-5 to the four players (index + 2). No slot is free.
struct CacheSlot { const char* occupant; int slot; };
inline constexpr std::array<CacheSlot,6> kSceneCacheSlots{{
 {"counter",0},{"wet hall",1},{"player 0",2},{"player 1",3},{"player 2",4},{"player 3",5},
}};
inline constexpr int kSceneGpuStaticSlots=6;
// The per-area facade swap decision is OPEN. Options in 03-scene-contract.md:
// more slots, a per-area swap on gate travel (the existing detail-slot
// pattern), or one combined static model per area. Do not grow the slot
// count without profiling the memory cost. Note: gameplay/material_kit.h
// header comment describes one scheme (one combined model per area swapped
// into slot 0 outside the Market, merged into the hall in the Market); that
// scheme is a proposal, not the decision, so this harness does not assert it.
inline constexpr const char* kSceneFacadeSlotDecision="OPEN";
} // namespace
int main() {
 // --- Mesh UVs: every primitive builder emits UVs in 0..1, vertex counts unchanged ---
 {
  const auto box=boxMesh(1,1,1);
  require(box.vertices.size()==36,"a box mesh has 36 vertices (12 triangles)");
  require(validMesh(box),"a box mesh is valid");
  require(near(box.vertices[0].u,0) && near(box.vertices[0].v,0),"the first box vertex sits at UV (0,0)");
  for(const auto& v:box.vertices) require(v.u>=0 && v.u<=1 && v.v>=0 && v.v<=1,"every box UV is in 0..1");
  const auto sphere=sphereMesh(1,8,12);
  require(sphere.vertices.size()==12*(6*8-6),"a sphere mesh has lon*(6*lat-6) vertices (pole fans, no degenerate pole triangles)");
  require(validMesh(sphere),"a sphere mesh is valid");
  float minV=1, maxV=0;
  for(const auto& v:sphere.vertices) { require(v.u>=0 && v.u<=1 && v.v>=0 && v.v<=1,"every sphere UV is in 0..1"); minV=std::min(minV,v.v); maxV=std::max(maxV,v.v); }
  require(near(minV,0) && near(maxV,1),"sphere V spans pole to pole");
  const auto cyl=cylinderMesh(1,2,12);
  require(cyl.vertices.size()==12*12,"a cylinder mesh has segments*12 vertices");
  require(validMesh(cyl),"a cylinder mesh is valid");
  minV=1; maxV=0;
  for(const auto& v:cyl.vertices) { require(v.u>=0 && v.u<=1 && v.v>=0 && v.v<=1,"every cylinder UV is in 0..1"); minV=std::min(minV,v.v); maxV=std::max(maxV,v.v); }
  require(near(minV,0) && near(maxV,1),"cylinder V spans its height");
  const auto cone=coneMesh(1,2,12);
  require(cone.vertices.size()==12*6,"a cone mesh has segments*6 vertices");
  require(validMesh(cone),"a cone mesh is valid");
  for(const auto& v:cone.vertices) require(v.u>=0 && v.u<=1 && v.v>=0 && v.v<=1,"every cone UV is in 0..1");
 }
 // --- ModelPart materials: flat by default, explicit when asked ---
 {
  ModelPart flat;
  require(flat.textureSlot==-1 && near(flat.roughness,0.85f) && near(flat.metalness,0),"a default part is flat, rough, dielectric");
  ModelPart steel;
  steel.textureSlot=3; steel.roughness=0.35f; steel.metalness=0.9f;
  require(steel.textureSlot==3 && near(steel.roughness,0.35f) && near(steel.metalness,0.9f),"an explicit part carries its material");
  const auto v=litVertex(boxMesh(1,1,1).vertices[0],steel);
  require(sizeof(LitVertex)==15*sizeof(float),"a GPU vertex is 15 floats, 60 bytes");
  require(near(v.texSlot,3) && near(v.roughness,0.35f) && near(v.metalness,0.9f),"litVertex packs the material");
  require(v.u>=0 && v.u<=1 && v.v>=0 && v.v<=1,"litVertex packs the UV");
  const auto plain=litVertex(boxMesh(1,1,1).vertices[0],1,1,1);
  require(near(plain.texSlot,-1) && near(plain.roughness,0.85f) && near(plain.metalness,0),"the flat litVertex overload keeps the old defaults");
 }
 // --- Procedural atlas: dims, determinism, tile content, tile UVs ---
 {
  const auto atlas=buildAlbedoAtlas();
  require(atlas.width==256 && atlas.height==256,"the atlas is 256x256");
  require(atlas.rgba.size()==256u*256u*4u,"the atlas holds 256x256 RGBA bytes");
  const auto again=buildAlbedoAtlas();
  require(atlas.rgba==again.rgba,"the atlas is deterministic");
  for(std::size_t i=0;i<atlas.rgba.size();i+=997*4) require(atlas.rgba[i+3]==255,"atlas alpha is opaque");
  auto px=[&](int x,int y) { const std::size_t at=(static_cast<std::size_t>(y)*256+static_cast<std::size_t>(x))*4; return atlas.rgba[at]; };
  require(px(5,0)+40<px(5,4),"a brick mortar row is darker than the brick face");
  require(px(64+10,64+10)>0 && atlas.rgba[(static_cast<std::size_t>(74)*256+74)*4+2]>atlas.rgba[(static_cast<std::size_t>(74)*256+74)*4],"the water tile is blue-dominant");
  require(atlas.rgba[(static_cast<std::size_t>(69)*256+133)*4+1]>atlas.rgba[(static_cast<std::size_t>(69)*256+133)*4],"the foliage tile is green-dominant");
  float tu=0, tv=0;
  atlasTileUv(5,0,0,tu,tv); require(near(tu,0.25f) && near(tv,0.25f),"tile 5 starts at atlas (0.25,0.25)");
  atlasTileUv(0,1,1,tu,tv); require(near(tu,0.25f) && near(tv,0.25f),"tile 0 ends at atlas (0.25,0.25)");
  atlasTileUv(7,0.5f,0.5f,tu,tv); require(near(tu,0.875f) && near(tv,0.375f),"tile 7 centres at atlas (0.875,0.375)");
 }
 // --- Kit palette and inventory: colours in range, no vehicle builders ---
 {
  for(const auto* name:kKitBuilders) {
   const std::string n=name;
   // No vehicle builders. buildLunchCar is the contract-required
   // Southbridge diner wagon (03-scene-contract.md section 8), not an
   // automobile; the no-cars canon bans automobiles, not the lunch wagon.
   require(n.find("vehicle")==std::string::npos && n.find("traffic")==std::string::npos && n.find("automobile")==std::string::npos && n.find("sedan")==std::string::npos,"no kit builder names a vehicle");
  }
  require(kKitBuilders.size()==33,"the kit inventory lists 33 builders");
  const auto demo=buildFullKitDemo();
  for(const auto& p:demo.parts) {
   require(p.r>=0 && p.r<=1 && p.g>=0 && p.g<=1 && p.b>=0 && p.b<=1,"every kit part colour is in 0..1");
   require(p.textureSlot>=-1 && p.textureSlot<kAtlasTileCount,"every kit texture slot is -1 or a real atlas tile");
   require(p.roughness>=0 && p.roughness<=1 && p.metalness>=0 && p.metalness<=1,"every kit roughness and metalness is in 0..1");
  }
 }
 // --- Kit primitives: valid, deterministic, seed-varied, in bounds ---
 {
  const auto facade=buildBrickFacade(4,2,BrickVariant::Patched,7);
  require(modelMeshesValid(facade),"the brick facade meshes are valid");
  require(modelIdentical(facade,buildBrickFacade(4,2,BrickVariant::Patched,7)),"the same seed builds the same facade");
  require(modelDiffers(facade,buildBrickFacade(4,2,BrickVariant::Patched,8)),"a different seed moves the patch");
  const auto stones=buildShoreStones(19);
  require(modelMeshesValid(stones) && modelDiffers(stones,buildShoreStones(20)),"shore stones vary by seed");
  const auto tree=buildTreePlanter();
  require(modelMeshesValid(tree) && modelTriangleCount(tree)==216,"the tree planter is valid at 216 triangles");
  for(const auto& builder:{buildBrickFacade(6,3,BrickVariant::AgeLight,11),buildCivicFacade(4,3,101),buildSidewalkSlab(6),buildSteelSashWindow(),buildSillCoping(3),buildRecessedDoorway(),buildAwning(3),buildLowWallPlanter(3),buildDrainGrille(),buildSignageBracket(),buildTreePlanter(),buildLoadingSillHoist(),buildStairStoop(),buildMarketStool(),buildMenuBoard(),buildWarmLantern(),buildConduitRun(),buildCableTray(3),buildFloorPlate(),buildLowDock(),buildReeds(),buildRowingBuoy(),buildHistoryPedestal(),buildBladeSign(),buildFoggedKitchenWindow(),buildVent(),buildGutter(3),buildFountainBasin(),buildLunchCar(),buildClapboardFacade(4,2,201),buildPaverCrosswalk(3),buildNeonTower()}) {
   require(modelMeshesValid(builder),"every kit primitive is valid");
   const auto b=modelBounds(builder);
   // The awning is wall-mounted: its front edge dips 0.3 below its mount
   // origin, and compositions place it at y>=1.1, so it never goes below
   // ground in world space. Everything else sits on the ground.
   require(b.minY>=-0.35f && b.maxY<=5.f,"every kit primitive stays near the ground and under 5 units tall");
  }
 }
 // --- Pack-driven builders (reference/areas.md, reference/manifest.md) ---
 {
  const auto clap=buildClapboardFacade(4,2,201);
  require(modelMeshesValid(clap),"the clapboard facade meshes are valid");
  require(modelTriangleCount(clap)==276,"the 4x2 clapboard facade is 276 triangles, same as the brick facade it mirrors");
  require(!clap.parts.empty() && near(static_cast<float>(clap.parts[0].textureSlot),2),"the clapboard panel uses the wood atlas tile");
  require(modelIdentical(clap,buildClapboardFacade(4,2,201)),"the clapboard facade is deterministic");
  const auto cross=buildPaverCrosswalk(3);
  require(modelMeshesValid(cross) && modelTriangleCount(cross)==36,"the paver crosswalk is valid at 36 triangles");
  const auto tower=buildNeonTower();
  require(modelMeshesValid(tower) && modelTriangleCount(tower)==76,"the neon tower is valid at 76 triangles");
  const auto tb=modelBounds(tower);
  require(tb.minY>=0 && tb.maxY<=5.f,"the neon tower stands under 5 units tall");
  require(near(tb.maxY,4.3f,0.01f),"the neon tower finial tops out at 4.3 units");
  const auto car=buildLunchCar();
  require(modelMeshesValid(car) && modelTriangleCount(car)==144,"the cream lunch car is valid at 144 triangles");
  bool cream=false, blue=false;
  for(const auto& p:car.parts) {
   if(p.r==kKitDinerCream[0] && p.g==kKitDinerCream[1] && p.b==kKitDinerCream[2]) cream=true;
   if(p.r==kKitDinerBlue[0] && p.g==kKitDinerBlue[1] && p.b==kKitDinerBlue[2]) blue=true;
  }
  require(cream && blue,"the lunch car has a cream body and blue pillar and stripes");
  const auto yellow=buildAwning(3);
  require(!yellow.parts.empty() && yellow.parts[0].r==kKitMarketYellow[0] && yellow.parts[0].g==kKitMarketYellow[1],"the default awning canopy is Market yellow");
  const auto black=buildAwning(2.5f,kKitAwningBlack);
  require(!black.parts.empty() && black.parts[0].r==kKitAwningBlack[0],"a Kelley awning canopy is black");
 }
 // --- Pink granite is reserved for the fountain basin only ---
 {
  bool pinkInBasin=false;
  for(const auto& p:buildFountainBasin().parts)
   if(p.r==kKitPinkGranite[0] && p.g==kKitPinkGranite[1] && p.b==kKitPinkGranite[2]) pinkInBasin=true;
  require(pinkInBasin,"the fountain basin uses pink granite");
  const auto demo=buildFullKitDemo();
  for(const auto& p:demo.parts)
   require(!(p.r==kKitPinkGranite[0] && p.g==kKitPinkGranite[1] && p.b==kKitPinkGranite[2]),"no demo part uses pink granite");
  for(int a=0;a<10;a++) {
   if(static_cast<AreaId>(a)==AreaId::WorcesterCommon) continue; // the Common holds the basin
   for(const auto& p:buildAreaKitModel(static_cast<AreaId>(a)).parts)
    require(!(p.r==kKitPinkGranite[0] && p.g==kKitPinkGranite[1] && p.b==kKitPinkGranite[2]),"no non-Common area uses pink granite");
  }
 }
 // --- Full-kit demo fits one scratch flush ---
 {
  const auto demo=buildFullKitDemo();
  require(modelMeshesValid(demo),"the demo meshes are valid");
  require(modelTriangleCount(demo)==2400,"the demo is 2400 triangles");
  require(modelVertexCount(demo)==7200,"the demo is 7200 vertices");
  require(modelVertexCount(demo)<=kKitScratchVertices,"the demo fits the 8190-vertex scratch capacity");
  require(modelVertexCount(demo)<kKitStaticCacheVertexLimit,"the demo is far below the cached() throw bound");
 }
 // --- Per-area budgets from 03-scene-contract.md, plus the total ---
 {
  std::size_t total=0;
  for(int a=0;a<10;a++) {
   const auto area=static_cast<AreaId>(a);
   const auto m=buildAreaKitModel(area);
   require(modelMeshesValid(m),"every area kit model is valid");
   require(modelIdentical(m,buildAreaKitModel(area)),"an area kit model is deterministic");
   require(modelTriangleCount(m)<=kKitAreaBudgets[static_cast<std::size_t>(a)],"the area kit is inside its contract budget");
   require(modelVertexCount(m)<=kKitScratchVertices,"every area kit fits one scratch flush");
   require(modelVertexCount(m)<kKitStaticCacheVertexLimit,"every area kit is below the cached() throw bound");
   total+=modelTriangleCount(m);
  }
  require(total==12448,"all ten area kits total 12448 triangles");
  require(total<=kKitTotalBudget,"the ten area kits total under the 25000-triangle budget");
  const auto disc=buildConvergenceDisc();
  require(modelTriangleCount(disc)==264 && modelTriangleCount(disc)<=kKitConvergenceDiscBudget,"the Convergence disc is 264 triangles, under its 400 budget");
 }
 // --- Current district composition, for the before/after comparison ---
 {
  std::array<float,kMarketHallTiles.size()> dry{}; dry.fill(0);
  const auto hall=buildMarketHallModel(0,dry);
  require(modelTriangleCount(hall)==2158,"the dry market hall is 2158 triangles (Stage F sculpted stall cores + the 12-triangle Kuru Kuru logo plaque + 972 triangles of R1 Layer A marketDress)");
  require(modelTriangleCount(hall)<=2500,"the market hall is inside its 2500-triangle budget");
  Restaurant r;
  const auto counter=buildCounterModel(r,15);
  require(modelTriangleCount(counter)==660,"a full counter is 660 triangles");
  require(modelTriangleCount(counter)<=800,"the counter is inside its 800-triangle budget");
  // drawDistrict makes 28 box() calls (audit 01, section 2); two detail
  // slots hold at most 8 props each. All are one box, 12 triangles.
  const std::size_t districtBoxes=(28+16)*12;
  require(modelTriangleCount(hall)+modelTriangleCount(counter)+districtBoxes==3346,"the current district composition is 3346 triangles (Stage F + the Kuru Kuru logo plaque + the player-number glyphs + R1 Layer A marketDress)");
  require(modelTriangleCount(buildAreaKitModel(AreaId::Market))<=3300,"the kit Market composition is inside its 3300-triangle budget");
 }
 // --- Flat-path preservation: existing geometry does not opt into textures ---
 {
  for(int i=0;i<4;i++) {
   Player p; p.connected=true; p.health=100; p.x=0; p.z=0; p.facingX=1;
   const auto m=buildPlayerModel(i,p,10,true);
   for(std::size_t part=0;part<m.parts.size();++part) {
    const bool textured=m.parts[part].textureSlot>=0;
    require(textured==(part==0||part==2||part==3||part==7),"only the authored clothing and shoe surfaces use atlas detail");
   }
  }
  Player downed; downed.health=0;
  for(const auto& part:buildPlayerModel(0,downed,10,true).parts) require(part.textureSlot==-1,"a downed player model part stays flat");
  std::array<float,kMarketHallTiles.size()> dry{}; dry.fill(0);
  int logoParts=0, ceramicParts=0;
  for(const auto& part:buildMarketHallModel(0,dry).parts) {
   if(part.textureSlot==kLogoTextureSlot) { logoParts++; require(part.r==1.f && part.g==1.f && part.b==1.f,"the logo plaque keeps a white base"); }
   else if(part.textureSlot==static_cast<int>(AtlasTile::Ceramic)) ++ceramicParts;
   else require(part.textureSlot==-1,"other dry hall parts keep their authored materials");
  }
  require(logoParts==1,"the hall carries exactly one logo plaque part");
  require(ceramicParts==static_cast<int>(kMarketHallTiles.size()),"checker tiles use the ceramic atlas tile");
  // Market-front milestone: the scene shell carries exactly one
  // textured part, the front plaque above the entrance doorway
  // (slot 16, white base). The shell's other parts are not
  // flat-pinned here (glass/steel carry atlas materials by design);
  // only the logo-slot count is pinned, mirroring the hall rule.
  int shellLogoParts=0;
  for(const auto& part:buildMarketSceneModel().parts) {
   if(part.textureSlot==kLogoTextureSlot) { shellLogoParts++; require(part.r==1.f && part.g==1.f && part.b==1.f,"the front plaque keeps a white base"); }
  }
  require(shellLogoParts==1,"the scene shell carries exactly one logo plaque part");
  Restaurant r;
  for(const auto& part:buildCounterModel(r,15).parts) require(part.textureSlot==-1,"a counter part stays flat");
  for(const auto& part:marketDress().parts) require(part.textureSlot==-1,"a market dress part stays flat");
  const auto chicken=buildChickenModel(GoldenChicken{},600,10);
  // Model transformation milestone (2026-11-12): the Golden Chicken is the
  // deliberate exception to flatness: its phase-1 body opts into the Metal
  // atlas tile (brushed near-white lines, a safe albedo multiplier). Every
  // other Golden part stays flat, as do the players, hall, counter, and dress.
  require(chicken.parts[0].textureSlot==static_cast<int>(AtlasTile::Metal),"the Golden body uses the Metal atlas tile");
  for(std::size_t i=1;i<chicken.parts.size();i++) require(chicken.parts[i].textureSlot==-1,"every other Golden Chicken part stays flat");
 }
 // --- Per-frame cost model: one cached draw, zero per-frame upload ---
 {
  require(kKitDrawsPerFrame==1,"the kit adds one cached draw per frame");
  require(kKitPerFrameUploadBytes==0,"the kit adds zero per-frame dynamic upload bytes");
  require(kKitStaticSlotsNeeded==1 && kKitSlotIndex==0 && kKitGpuStaticSlots==6,"the kit needs one slot, slot 0, of the 6 in GpuScene");
  // Worst-case dynamic models (2026-12-01 re-pin: the charge and revive
  // progress bars gained 36-vertex backdrop tracks, +72 in this state):
  // a max-part legacy player (charging,
  // poison 3, revive, dodge, slot 2 with the "3" glyph) is 1704
  // vertices. A max-part anime-figure player (June, slot 0, Stage B,
  // trimmed in Stage F, number glyph since the dots-to-numbers fix)
  // is 4692 vertices in this state (Determined expression, after the
  // G1 pole-fan sphere savings): the
  // sculpted figure sets the new precedent for what a character costs
  // (style guide section 11.2), capped at the decided 5100-vertex
  // player budget in the anime-figure suite (player-numbers re-pin of
  // the 5000 precedent, which was itself the Stage F re-pin of 5400;
  // the 5000 figure was Boss-decided 2026-11-14 and the re-pin needs
  // Boss's word). The 1500-vertex sprint target below remains the
  // legacy planning target; it never gated the anime figure.
  Player p;
  p.connected=true; p.health=100; p.charging=true; p.chargeTime=1.0f;
  p.poisonDoses=3; p.reviveTicks=45; p.dodgeTime=5; p.dodgeX=1; p.dodgeZ=0;
  p.x=0; p.z=0; p.facingX=1; p.facingZ=0;
  // w03 (stream 3) snippet 5: max over the legacy players, not player 3 alone.
  // The legacy builder is called directly: buildPlayerModel now
  // returns anime figures for every slot (Stage F), and this loop
  // pins the fallback path.
  std::size_t maxLegacyVerts=0;
  for(int i=1;i<4;i++) maxLegacyVerts=std::max(maxLegacyVerts,modelVertexCount(buildLegacyPlayerModel(i,p,10,true)));
  require(maxLegacyVerts==1704,"a max-part legacy player model is 1704 vertices");
  const std::size_t animeVerts=modelVertexCount(buildPlayerModel(0,p,10,true));
  require(animeVerts==4692,"a max-part anime-figure player model is 4692 vertices");
  require(animeVerts<=5100,"the anime figure fits its 5100-vertex budget");
  require(animeVerts<=kKitScratchVertices,"one anime-figure model fits one scratch flush");
  // 1 anime + 3 legacy-fallback players + 1 boss box (36 vertices)
  // + rain (192 vertices). The old one-flush assertion (6708
  // vertices) assumed all four models at the legacy size; the
  // anime figure outgrows one 8190-vertex flush for the
  // four-model scene. That is not a regression: GpuScene::model
  // chunks at scratch capacity (gfx.h), so a scene larger than one
  // flush renders in two draws, and the 12-player game already
  // spanned chunks in the fallback path before Stage B (12 legacy
  // models alone are 19440 vertices). Production (mode 2) caches
  // every actor, so the binding bound is the 65536-vertex
  // cached-slot throw, and the anime figure uses 8% of it. The
  // mixed fallback scene must fit two chunks.
  const std::size_t worstDynamic=animeVerts+3*maxLegacyVerts+36+192;
  require(worstDynamic==10032,"the worst dynamic scene is 10032 vertices (1 anime + 3 legacy + boss + rain)");
  require(worstDynamic<=2*kKitScratchVertices,"the worst dynamic scene fits two scratch chunks");
  // All-anime scene (Stage F: every slot is an anime figure): four
  // max-part anime models + boss + rain. It spans three scratch
  // chunks in the dynamic path; production caches every actor, so
  // the binding bound stays the 65536-vertex cached-slot throw.
  std::size_t animeScene=36+192;
  for(int i=0;i<4;i++) animeScene+=modelVertexCount(buildPlayerModel(i,p,10,true));
  require(animeScene==17622,"the all-anime scene is 17622 vertices (4 anime + boss + rain)");
  require(animeScene<=3*kKitScratchVertices,"the all-anime scene fits three scratch chunks");
  // Heaviest area kit as a static upload: 6228 vertices x 60 bytes.
  std::size_t heaviest=0;
  for(int a=0;a<10;a++) heaviest=std::max(heaviest,modelVertexCount(buildAreaKitModel(static_cast<AreaId>(a))));
  require(heaviest==6228,"the heaviest area kit is 6228 vertices");
  require(heaviest*kKitLitVertexBytes==373680,"the heaviest area kit uploads 373680 static bytes, once per GL context");
  require(heaviest*kKitLitVertexBytes<=kKitScratchVertices*kKitLitVertexBytes,"the heaviest static upload fits the scratch byte capacity");
  // Kit build time on host, reported not gated (host timing is not device timing).
  const auto start=std::chrono::steady_clock::now();
  for(int a=0;a<10;a++) { const auto m=buildAreaKitModel(static_cast<AreaId>(a)); require(!m.parts.empty(),"the timed build produced a model"); }
  const auto built=buildFullKitDemo();
  const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
  std::cout<<"render_cost: built 10 area kits + demo ("<<modelTriangleCount(built)<<" demo triangles) in "<<ms<<" ms on host\n";
  std::cout<<"render_cost baseline (docs/gfx.md, frozen counter fixture): 14.653 ms mean submission, 33.33 ms frame budget, 18.68 ms headroom; GPU execution time UNAVAILABLE, never zero\n";
 }
 // --- Scene slot budgets: table sanity, and the caps do not sum to the total ---
 {
  require(kSceneSlotBudgets.size()==23,"the scene slot table lists 23 named slots");
  require(kSceneAreaBudgets.size()==10,"the scene area table lists 10 areas");
  require(kSceneTotalBudget==25000,"the cross-area static total budget is 25000 triangles");
  require(kSceneTargetFps==30 && near(static_cast<float>(kSceneFrameBudgetMs),33.33f,0.01f),"the frame budget is 30 FPS, 33.33 ms");
  std::size_t capSum=0;
  for(const auto& a:kSceneAreaBudgets) { require(a.maxTriangles>0,"every area cap is positive"); capSum+=a.maxTriangles; }
  require(capSum==30500,"the ten per-area caps sum to 30500 triangles");
  require(capSum>kSceneTotalBudget,"the per-area caps sum above the 25000 total, so the total binds and no area may max out at once");
  // Slot budgets per area match the area cap, except where the contract
  // sub-budgets exceed it and the area total binds instead: floor 6 has
  // 5 stations at 800 each (4000) against a 3000 total, and Southbridge
  // has 3000 of facades plus an 800-triangle lunch car against a 3000 total.
  for(const auto& a:kSceneAreaBudgets) {
   std::size_t slotSum=0;
   for(const auto& s:kSceneSlotBudgets) if(std::string(s.area)==a.area) slotSum+=s.maxTriangles;
   if(std::string(a.area)=="Technocopia floor 6") require(slotSum==3800 && slotSum>a.maxTriangles,"floor 6 slot budgets sum to 3800, above its 3000 area total");
   else if(std::string(a.area)=="Southbridge Street") require(slotSum==3800 && slotSum>a.maxTriangles,"Southbridge slot budgets sum to 3800, above its 3000 area total");
   else require(slotSum==a.maxTriangles,"the slot budgets for an area sum to its area cap");
  }
  for(const auto& s:kSceneSlotBudgets) require(s.maxTriangles>0 && s.maxTriangles<=4100,"every slot budget is positive and no larger than the largest area cap");
 }
 // --- Counting helper: synthetic Models against their named slot budgets ---
 {
  for(const auto& budget:kSceneSlotBudgets) {
   const std::size_t atBudget=(budget.maxTriangles/12)*12; // largest multiple of 12 inside the budget
   const auto inside=makeSyntheticModel(atBudget);
   require(modelMeshesValid(inside),"a synthetic slot model is valid");
   const auto ok=checkSceneModelBudget(inside,budget);
   require(ok.triangles==atBudget && ok.parts==atBudget/12,"the counting helper counts parts and triangles of a synthetic model");
   require(ok.vertices==atBudget*3,"the counting helper counts vertices of a synthetic model");
   require(ok.within() && ok.withinTriangles && ok.withinVertices,"a synthetic model inside its slot budget passes");
   const auto over=makeSyntheticModel(atBudget+12); // one box over the budget
   const auto bad=checkSceneModelBudget(over,budget);
   require(!bad.within() && !bad.withinTriangles,"a synthetic model one box over its slot budget fails");
   require(bad.triangles==atBudget+12 && bad.parts==atBudget/12+1,"the counting helper counts the over-budget model too");
  }
  const auto empty=makeSyntheticModel(0);
  const auto emptyOk=checkSceneModelBudget(empty,kSceneSlotBudgets[0]);
  require(emptyOk.triangles==0 && emptyOk.parts==0 && emptyOk.within(),"an empty model passes any slot budget");
  // A dynamic flush that fits its triangle budget but exceeds the scratch
  // capacity fails on vertices when scratch is passed explicitly:
  // 8190 vertices is 227 boxes, 228 boxes is 8208.
  const auto scratchInside=makeSyntheticModel(227*12);
  require(checkSceneModelBudget(scratchInside,{"scratch probe","Test",100000},kKitScratchVertices).withinVertices,"227 boxes (8172 vertices) fit the 8190-vertex scratch capacity");
  const auto scratchOver=makeSyntheticModel(228*12);
  require(!checkSceneModelBudget(scratchOver,{"scratch probe","Test",100000},kKitScratchVertices).withinVertices,"228 boxes (8208 vertices) exceed the 8190-vertex scratch capacity");
 }
 // --- Per-model vertex budgets: target player and boss models ---
 {
  const auto playerAt=makeSyntheticModel(41*12); // 41 boxes, 1476 vertices
  const auto playerOk=checkModelVertexBudget(playerAt,kPlayerModelVertexTarget);
  require(playerOk.vertices==1476 && playerOk.within(),"a 1476-vertex synthetic player model is inside the 1500-vertex target");
  const auto playerOver=makeSyntheticModel(42*12); // 42 boxes, 1512 vertices
  require(!checkModelVertexBudget(playerOver,kPlayerModelVertexTarget).within(),"a 1512-vertex synthetic player model exceeds the 1500-vertex target");
  require(kPlayerModelVertexBaseline==750,"the current player model baseline is about 750 vertices");
  const auto bossAt=makeSyntheticModel(33*12); // 33 boxes, 1188 vertices
  const auto bossOk=checkModelVertexBudget(bossAt,kBossModelVertexMax);
  require(bossOk.vertices==1188 && bossOk.within(),"a 1188-vertex synthetic boss model is inside the 1200-vertex upper bound");
  const auto bossOver=makeSyntheticModel(34*12); // 34 boxes, 1224 vertices
  require(!checkModelVertexBudget(bossOver,kBossModelVertexMax).within(),"a 1224-vertex synthetic boss model exceeds the 1200-vertex upper bound");
  require(kBossModelVertexMin==800 && kBossModelVertexMax==1200,"the boss model vertex range is 800 to 1200");
  // Worst dynamic flush at target sizes: 4 players at 1500 vertices, one
  // boss at 1200, rain at 192, fits the 8190-vertex scratch capacity.
  const std::size_t worstDynamic=4*kPlayerModelVertexTarget+kBossModelVertexMax+kRainVertices;
  require(worstDynamic==7392 && worstDynamic<=kKitScratchVertices,"the worst target dynamic flush is 7392 vertices, inside scratch");
  const auto bossBox=makeSyntheticModel(12); // one box, 36 vertices
  require(modelVertexCount(bossBox)==kBossBoxVertices,"the generic boss box is 36 vertices");
 }
 // --- Frame-budget check (c): synthetic area totals sum under 25000 ---
 {
  // Synthetic per-area totals, each a multiple of 12 and under its area
  // cap. These stand in for the streams 3-20 scene Models, which do not
  // exist in this copy; the coordinator replaces each synthetic Model
  // with the real area Model and re-runs this same sum.
  const std::array<std::pair<const char*,std::size_t>,10> syntheticAreas{{
   {"Market",2496},{"Canal District",3000},{"Kelley Square",3000},
   {"Worcester Common",3192},{"Portland Street",2400},{"Technocopia lobby",1692},
   {"Technocopia floor 6",2400},{"Southbridge Street",2400},
   {"Norwich Street",1608},{"Quinsigamond Lake",1800},
  }};
  std::size_t total=0;
  for(std::size_t i=0;i<syntheticAreas.size();i++) {
   const auto m=makeSyntheticModel(syntheticAreas[i].second);
   require(modelMeshesValid(m),"a synthetic area model is valid");
   const auto ok=checkSceneModelBudget(m,{"area total",syntheticAreas[i].first,kSceneAreaBudgets[i].maxTriangles});
   require(ok.withinTriangles,"a synthetic area model is inside its area cap");
   require(syntheticAreas[i].second<=kSceneAreaBudgets[i].maxTriangles,"the synthetic area total is at or under its area cap");
   total+=syntheticAreas[i].second;
  }
  require(total==23988,"the ten synthetic area totals sum to 23988 triangles");
  require(total<=kSceneTotalBudget,"the ten synthetic area totals are under the 25000-triangle cross-area budget");
  require(total<kSceneTotalBudget,"the synthetic total leaves 1012 triangles of headroom under the 25000 budget");
 }
 // --- Cache-slot accounting (d): 6 slots, all occupied, decision OPEN ---
 {
  require(kSceneGpuStaticSlots==6 && kKitGpuStaticSlots==6,"GpuScene has 6 static slots");
  require(kSceneCacheSlots.size()==6,"the cache-slot table lists 6 occupants");
  std::size_t occupied=0;
  for(const auto& entry:kSceneCacheSlots) {
   require(entry.slot>=0 && entry.slot<kSceneGpuStaticSlots,"every cache slot index is in 0..5");
   for(const auto& other:kSceneCacheSlots)
    if(other.occupant!=entry.occupant) require(other.slot!=entry.slot,"no two occupants share a cache slot");
   occupied++;
  }
  require(occupied==6,"all 6 static slots are occupied: counter, wet hall, 4 players");
  const std::size_t freeSlots=static_cast<std::size_t>(kSceneGpuStaticSlots)-occupied;
  require(freeSlots==0,"no static slot is free for a per-area facade cache");
  require(std::string(kSceneFacadeSlotDecision)=="OPEN","the per-area facade swap decision is OPEN");
  std::cout<<"render_cost scene: cache slots 6/6 occupied (counter 0, hall 1, players 2-5); per-area facade swap decision OPEN; no free slot for a facade cache\n";
  std::cout<<"render_cost scene: synthetic area total 23988 triangles under the 25000 budget; per-area caps sum to 30500, so the total binds\n";
 }
 // --- Scene build time on host, reported not gated ---
 {
  const auto start=std::chrono::steady_clock::now();
  std::size_t builtTriangles=0;
  for(const auto& a:kSceneAreaBudgets) { const auto m=makeSyntheticModel((a.maxTriangles/12)*12); builtTriangles+=modelTriangleCount(m); require(!m.parts.empty(),"the timed synthetic build produced a model"); }
  const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
  std::cout<<"render_cost scene: built 10 synthetic area models at their caps ("<<builtTriangles<<" triangles) in "<<ms<<" ms on host; host timing is not device timing\n";
 }
 // --- Shadow map math (AAA lighting, Phase 1A) ---
 {
  const ShadowVec3 sun{kShadowSunDir[0], kShadowSunDir[1], kShadowSunDir[2]};
  const ShadowVec3 sunN = shadowNormalize(sun);
  require(near(shadowLength(sunN), 1.0f, 0.001f), "shadow: sun direction normalizes to unit length");
  require(kShadowSunDir[0] == 0.35f && kShadowSunDir[1] == 1.0f && kShadowSunDir[2] == 0.65f, "shadow: sun direction matches the shader literal");
  require(near(shadowBias(1.0f), kShadowBiasBase), "shadow: bias at full facing is the base");
  require(near(shadowBias(0.0f), kShadowBiasBase + kShadowBiasSlope * kShadowBiasTanCap), "shadow: bias at zero facing is base+slope*cap");
  require(shadowBias(0.0f) > shadowBias(0.5f) && shadowBias(0.5f) > shadowBias(1.0f), "shadow: bias decreases as surfaces face the sun");
  require(shadowBias(2.0f) == shadowBias(1.0f) && shadowBias(-1.0f) == shadowBias(0.0f), "shadow: bias clamps its input");
  require(kShadowBiasBase > 0.0f && kShadowBiasBase + kShadowBiasSlope * kShadowBiasTanCap < 0.01f, "shadow: bias stays in a sane band");
  // Bias calibration (A2): the depth error a receiver sees across the
  // PCF footprint grows with tan(angle to sun), not linearly with
  // (1-ndl). Measured on the gameplay fit: texel ~0.045 world units,
  // depth range ~42.3, so the 1.5-texel footprint needs ~0.0016*tan
  // of normalized-depth bias. A linear (1-ndl) term under-covers
  // below ndl ~0.4, the grazing band where boss flank striping was
  // seen on device (cause unconfirmed; device screenshots still owed).
  {
   const ShadowFit calFit = shadowFit(gameplayCameraFrame(), 2.22f, 6.4f, kShadowMapSize);
   require(calFit.valid, "shadow: calibration fit is valid");
   const float calRange = calFit.farPlane - calFit.nearPlane;
   const float calTexel = std::max(calFit.texelWorldX, calFit.texelWorldY);
   const float needPerTan = 1.5f * calTexel / calRange;
   require(kShadowBiasSlope >= needPerTan, "shadow: slope coefficient covers the 1.5-texel footprint per unit tan");
   for(float ndl : {0.25f, 0.3f, 0.4f, 0.5f, 0.7f}) {
    const float tanT = std::sqrt(1.0f - ndl * ndl) / ndl;
    require(shadowBias(ndl) >= needPerTan * tanT, "shadow: bias covers the PCF footprint at grazing angles");
   }
   require(shadowBias(0.0f) < 0.01f, "shadow: capped bias stays under the peter-pan bound");
   require(shadowBias(sunN.y) <= 0.0035f, "shadow: ground contact bias stays small (no detached contact shadows)");
  }
  require(kShadowFloor > 0.0f && kShadowFloor < 1.0f, "shadow: floor is a partial keep");
  require(kShadowMapSize == 1024 && near(shadowTexelSize(kShadowMapSize), 1.0f / 1024.0f, 0.000001f), "shadow: map size and texel size agree");
  require(kShadowPcfTaps == 4, "shadow: PCF tap count is 4");
  // The GLSL preamble carries the same constants, so the shaders and
  // this header cannot disagree about the sun, the bias, or the floor.
  const std::string defines = shadowShaderDefines();
  require(defines.find("SHADOW_SUN_DIR vec3(0.35,1.0,0.65)") != std::string::npos, "shadow: shader defines carry the sun direction");
  require(defines.find("SHADOW_BIAS_BASE 0.0015") != std::string::npos, "shadow: shader defines carry the base bias");
  require(defines.find("SHADOW_BIAS_SLOPE 0.0019") != std::string::npos, "shadow: shader defines carry the tan slope bias");
  require(defines.find("SHADOW_BIAS_TAN_CAP 4.2") != std::string::npos, "shadow: shader defines carry the tan cap");
  require(defines.find("SHADOW_FLOOR 0.2") != std::string::npos, "shadow: shader defines carry the shadow floor");
  require(defines.find("SHADOW_PCF_RADIUS 1.0") != std::string::npos, "shadow: shader defines carry the PCF radius");
  // LookAt: orthonormal basis (rows are the axes), target in front,
  // degenerate straight-down light falls back and stays finite.
  {
   const ShadowMatrix v = shadowLookAt(ShadowVec3{5, 8, 4}, ShadowVec3{0, 0, 0}, ShadowVec3{0, 1, 0});
   const ShadowVec3 r{v.m[0], v.m[4], v.m[8]}, u{v.m[1], v.m[5], v.m[9]}, b{v.m[2], v.m[6], v.m[10]};
   require(near(shadowLength(r), 1.0f) && near(shadowLength(u), 1.0f) && near(shadowLength(b), 1.0f), "shadow: lookAt axes are unit length");
   require(near(shadowDot(r, u), 0.0f) && near(shadowDot(r, b), 0.0f) && near(shadowDot(u, b), 0.0f), "shadow: lookAt axes are perpendicular");
   require(shadowTransformPoint(v, ShadowVec3{0, 0, 0}).z < 0.0f, "shadow: target is in front of the eye");
   const ShadowMatrix down = shadowLookAt(ShadowVec3{0, 10, 0}, ShadowVec3{0, 0, 0}, ShadowVec3{0, 1, 0});
   bool finite = true; for(float f : down.m) finite = finite && std::isfinite(f);
   require(finite, "shadow: straight-down light uses the fallback up and stays finite");
   require(near(shadowLength(ShadowVec3{down.m[0], down.m[4], down.m[8]}), 1.0f), "shadow: fallback basis stays orthonormal");
  }
  // Ortho: no perspective row, near maps to -1, far to +1, edges to -1/+1.
  {
   const ShadowMatrix o = shadowOrtho(-10, 10, -5, 5, 1, 50);
   require(o.m[3] == 0.0f && o.m[7] == 0.0f && o.m[11] == 0.0f && o.m[15] == 1.0f, "shadow: ortho has no perspective row");
   require(near(shadowTransformPoint(o, ShadowVec3{0, 0, -1}).z, -1.0f), "shadow: ortho maps near to -1");
   require(near(shadowTransformPoint(o, ShadowVec3{0, 0, -50}).z, 1.0f), "shadow: ortho maps far to +1");
   require(near(shadowTransformPoint(o, ShadowVec3{-10, -5, -1}).x, -1.0f) && near(shadowTransformPoint(o, ShadowVec3{10, 5, -1}).x, 1.0f), "shadow: ortho maps left/right to -1/+1");
  }
  // Fit: gameplay frame covers the view; all fitted-box corners land in NDC.
  {
   const CameraFrame frame = gameplayCameraFrame();
   const ShadowFit fit = shadowFit(frame, 2.22f, 6.4f, kShadowMapSize);
   require(fit.valid, "shadow: gameplay fit is valid");
   require(fit.nearPlane > 0.0f && fit.farPlane > fit.nearPlane, "shadow: fit near/far are ordered and positive");
   require(fit.xMin <= frame.panX - 6.4f * 2.22f && fit.xMax >= frame.panX + 6.4f * 2.22f, "shadow: fit box covers the visible width");
   const float zLo = frame.panZ + (frame.offsetY - 6.4f) / 0.55f, zHi = frame.panZ + (frame.offsetY + 6.4f) / 0.55f;
   require(fit.zMin <= zLo && fit.zMax >= zHi, "shadow: fit box covers the ground band");
   for(int i = 0; i < 8; i++) {
    const ShadowVec3 corner{(i & 1) ? fit.xMax : fit.xMin, (i & 2) ? kShadowMaxHeight : kShadowMinHeight, (i & 4) ? fit.zMax : fit.zMin};
    const ShadowVec3 ndc = shadowTransformPoint(fit.matrix, corner);
    require(std::fabs(ndc.x) <= 1.001f && std::fabs(ndc.y) <= 1.001f && std::fabs(ndc.z) <= 1.001f, "shadow: fitted-box corner lands inside NDC");
   }
   const ShadowVec3 center = shadowTransformPoint(fit.matrix, ShadowVec3{frame.panX, 0.0f, frame.panZ});
   require(std::fabs(center.x) <= 1.0f && std::fabs(center.y) <= 1.0f && std::fabs(center.z) <= 1.0f, "shadow: view center maps inside NDC");
   // Depth-range tightening (A1): the tallest measured caster is the
   // backdrop wall top at y=10.0 (native.cpp box y=4, sy=6); the next
   // tallest are the opening drop-in (8.21), the egg arc top (7.00),
   // and the Portland scene (6.85). kShadowMaxHeight covers the wall
   // with a 0.5 margin, and the height span is pinned so a future
   // taller caster must re-derive it instead of silently clipping.
   require(kShadowMaxHeight == 10.5f && near(kShadowMaxHeight - kShadowMinHeight, 11.5f), "shadow: height span is the tightened 11.5");
   require(kShadowMaxHeight > 10.0f, "shadow: max height covers the tallest measured caster (wall top 10.0)");
   const ShadowVec3 wallTop = shadowTransformPoint(fit.matrix, ShadowVec3{frame.panX, 10.0f, -8.0f});
   require(std::fabs(wallTop.x) <= 1.001f && std::fabs(wallTop.y) <= 1.001f && std::fabs(wallTop.z) <= 1.001f, "shadow: tallest caster top (wall, y=10) lands inside NDC");
  }
  // Texel snapping: bounds stay texel-aligned and stepwise over a pan sweep.
  {
   float distinctLeft[16]{}; int distinct = 0;
   for(int step = 0; step <= 40; step++) {
    CameraFrame frame = gameplayCameraFrame();
    frame.panX += static_cast<float>(step) * 0.002f;
    const ShadowFit fit = shadowFit(frame, 2.22f, 6.4f, kShadowMapSize);
    require(fit.valid, "shadow: sweep fit is valid");
    require(near(fit.left / fit.texelWorldX, std::round(fit.left / fit.texelWorldX), 0.01f), "shadow: left bound is texel-aligned");
    require(near(fit.bottom / fit.texelWorldY, std::round(fit.bottom / fit.texelWorldY), 0.01f), "shadow: bottom bound is texel-aligned");
    bool seen = false;
    for(int i = 0; i < distinct; i++) seen = seen || (distinctLeft[i] == fit.left);
    if(!seen && distinct < 16) distinctLeft[distinct++] = fit.left;
   }
   require(distinct <= 8, "shadow: frustum position steps by whole texels, not smoothly");
   CameraFrame far = gameplayCameraFrame(); far.panX += 5.0f;
   const ShadowFit moved = shadowFit(far, 2.22f, 6.4f, kShadowMapSize);
   const ShadowFit base = shadowFit(gameplayCameraFrame(), 2.22f, 6.4f, kShadowMapSize);
   require(moved.left != base.left || moved.bottom != base.bottom, "shadow: a large pan moves the frustum");
  }
  // Static-point UV pin (Grok G-021): snapping the bounds alone let a
  // fixed world point's shadow UV crawl 1.51 texels over this sweep,
  // because the view matrix tracks the pan continuously. With the
  // light-space translation snapped, the UV of a fixed point is
  // bit-stable between whole-texel steps: consecutive texel-coordinate
  // changes are either ~0 (stable) or a discrete jump, never a drift.
  {
   float prevU = 0.0f, prevV = 0.0f;
   for(int step = 0; step <= 40; step++) {
    CameraFrame frame = gameplayCameraFrame();
    frame.panX += static_cast<float>(step) * 0.002f;
    const ShadowFit fit = shadowFit(frame, 2.22f, 6.4f, kShadowMapSize);
    require(fit.valid, "shadow: UV-pin fit is valid");
    const ShadowVec3 ndc = shadowTransformPoint(fit.matrix, ShadowVec3{0.0f, 0.0f, 0.0f});
    const float u = (ndc.x * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
    const float v = (ndc.y * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
    if(step > 0) {
     const float du = std::fabs(u - prevU), dv = std::fabs(v - prevV);
     require((du < 0.001f || du > 0.25f) && (dv < 0.001f || dv > 0.25f), "shadow: static-point UV moves only in whole-texel steps, never drifts");
    }
    prevU = u; prevV = v;
   }
  }
  // Widened pin sweep (Grok G-028 A-M3): the pin property must hold
  // across the cinematic zoom/tilt range, not only at the default
  // frame, and on both pan axes (panZ exercises the light-space Y
  // snap; a pure panX sweep leaves V still). halfHeight carries zoom
  // (6.4/zoom at aspect 2.22; zoom clamps to [0.5, 2]); tiltY clamps
  // to [0.5, 1.0], tiltZ to [0.2, 0.8] (camera.h). The default setting
  // is covered by the block above and skipped in the panX grid.
  {
   const float halfHeights[3] = {12.8f, 6.4f, 3.2f};
   const float tilts[3][2] = {{0.5f, 0.2f}, {0.8f, 0.55f}, {1.0f, 0.8f}};
   for(float hh : halfHeights) for(auto& tilt : tilts) {
    if(hh == 6.4f && tilt[0] == 0.8f && tilt[1] == 0.55f) continue; // default frame: covered above
    float prevU = 0.0f, prevV = 0.0f;
    for(int step = 0; step <= 40; step++) {
     CameraFrame frame = gameplayCameraFrame();
     frame.tiltY = tilt[0]; frame.tiltZ = tilt[1];
     frame.panX += static_cast<float>(step) * 0.002f;
     const ShadowFit fit = shadowFit(frame, 2.22f, hh, kShadowMapSize);
     require(fit.valid, "shadow: zoom/tilt pin fit is valid");
     const ShadowVec3 ndc = shadowTransformPoint(fit.matrix, ShadowVec3{0.0f, 0.0f, 0.0f});
     const float u = (ndc.x * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     const float v = (ndc.y * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     if(step > 0) {
      const float du = std::fabs(u - prevU), dv = std::fabs(v - prevV);
      require((du < 0.001f || du > 0.25f) && (dv < 0.001f || dv > 0.25f), "shadow: zoom/tilt pin moves only in whole-texel steps, never drifts");
     }
     prevU = u; prevV = v;
    }
   }
   // PanZ sweep at every setting, including the default frame: the
   // panX blocks never move V, so only this sweep pins the
   // light-space Y translation snap.
   for(float hh : halfHeights) for(auto& tilt : tilts) {
    float prevU = 0.0f, prevV = 0.0f;
    for(int step = 0; step <= 40; step++) {
     CameraFrame frame = gameplayCameraFrame();
     frame.tiltY = tilt[0]; frame.tiltZ = tilt[1];
     frame.panZ += static_cast<float>(step) * 0.002f;
     const ShadowFit fit = shadowFit(frame, 2.22f, hh, kShadowMapSize);
     require(fit.valid, "shadow: panZ pin fit is valid");
     const ShadowVec3 ndc = shadowTransformPoint(fit.matrix, ShadowVec3{0.0f, 0.0f, 0.0f});
     const float u = (ndc.x * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     const float v = (ndc.y * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     if(step > 0) {
      const float du = std::fabs(u - prevU), dv = std::fabs(v - prevV);
      require((du < 0.001f || du > 0.25f) && (dv < 0.001f || dv > 0.25f), "shadow: panZ pin moves only in whole-texel steps, never drifts");
     }
     prevU = u; prevV = v;
    }
   }
  }
  // Rescale smoothness (Grok G-028 A-M3): cinematic zoom and tilt
  // change the texel size every tick, so a fixed point's UV legitimately
  // moves as the frustum rescales; what must NOT happen is erratic
  // snap-induced jumping. The 4-texel bound is a TRIPWIRE, not a
  // stability proof: it is calibration just above the observed maxima
  // (2.65 zoom / 2.23 tilt over five probe points) and is
  // geometry-dependent (Grok G-033 L-B1: a port measured 4.41-4.67
  // texels per step at far-world points with nothing wrong). Per-step
  // means per TEST step (0.05 halfHeight units), not per game tick; a
  // cinematic zoom that moves faster per tick scales the per-tick UV
  // motion proportionally. Monotonicity is deliberately NOT asserted:
  // off-center points legitimately reverse as the fitted box
  // recenters under rescale.
  {
   const ShadowVec3 points[2] = {{0.0f, 0.0f, 0.0f}, {3.0f, 0.0f, 2.0f}};
   for(const auto& point : points) {
    float prevU = 0.0f, prevV = 0.0f;
    for(int step = 0; step <= 64; step++) {
     const float hh = 6.4f - static_cast<float>(step) * (3.2f / 64.0f); // zoom 1.0 to 2.0
     const ShadowFit fit = shadowFit(gameplayCameraFrame(), 2.22f, hh, kShadowMapSize);
     require(fit.valid, "shadow: zoom sweep fit is valid");
     const ShadowVec3 ndc = shadowTransformPoint(fit.matrix, point);
     const float u = (ndc.x * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     const float v = (ndc.y * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     if(step > 0) require(std::fabs(u - prevU) < 4.0f && std::fabs(v - prevV) < 4.0f, "shadow: zoom rescale moves the UV smoothly, never jumps");
     prevU = u; prevV = v;
    }
    // Zoom-out walk (Grok G-033 L-B2): zoom 0.5 to 1.0 (halfHeight
    // 12.8 to 6.4), where the world clamp engages around hh 9.6. Same
    // 0.05 halfHeight test step as the zoom-in walk above.
    prevU = 0.0f; prevV = 0.0f;
    for(int step = 0; step <= 128; step++) {
     const float hh = 12.8f - static_cast<float>(step) * 0.05f; // zoom 0.5 to 1.0
     const ShadowFit fit = shadowFit(gameplayCameraFrame(), 2.22f, hh, kShadowMapSize);
     require(fit.valid, "shadow: zoom-out sweep fit is valid");
     const ShadowVec3 ndc = shadowTransformPoint(fit.matrix, point);
     const float u = (ndc.x * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     const float v = (ndc.y * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     if(step > 0) require(std::fabs(u - prevU) < 4.0f && std::fabs(v - prevV) < 4.0f, "shadow: zoom-out rescale moves the UV smoothly, never jumps");
     prevU = u; prevV = v;
    }
    prevU = 0.0f; prevV = 0.0f;
    for(int step = 0; step <= 64; step++) {
     CameraFrame frame = gameplayCameraFrame();
     const float f = static_cast<float>(step) / 64.0f;
     frame.tiltZ = 0.55f - 0.35f * f; frame.tiltY = 0.8f - 0.3f * f;
     const ShadowFit fit = shadowFit(frame, 2.22f, 6.4f, kShadowMapSize);
     require(fit.valid, "shadow: tilt sweep fit is valid");
     const ShadowVec3 ndc = shadowTransformPoint(fit.matrix, point);
     const float u = (ndc.x * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     const float v = (ndc.y * 0.5f + 0.5f) * static_cast<float>(kShadowMapSize);
     if(step > 0) require(std::fabs(u - prevU) < 4.0f && std::fabs(v - prevV) < 4.0f, "shadow: tilt rescale moves the UV smoothly, never jumps");
     prevU = u; prevV = v;
    }
   }
  }
  // Texel-size monotonicity (Grok G-033 L-B3): an exact invariant,
  // not a trajectory assertion. At a fixed frame, the texel world
  // size must not grow as halfHeight decreases (zooming in refines
  // the grid); a fit that reverses its scale is broken, and
  // per-point UV smoothness cannot catch it. The snapped frustum
  // must also contain every fitted-box corner at each setting.
  {
   const float halfHeights[5] = {12.8f, 9.6f, 6.4f, 4.8f, 3.2f};
   float prevTexelX = 0.0f, prevTexelY = 0.0f;
   for(int s = 0; s < 5; s++) {
    const ShadowFit fit = shadowFit(gameplayCameraFrame(), 2.22f, halfHeights[s], kShadowMapSize);
    require(fit.valid, "shadow: texel monotonicity fit is valid");
    if(s > 0) {
     require(fit.texelWorldX <= prevTexelX + 1e-6f, "shadow: texel world X does not grow as halfHeight decreases");
     require(fit.texelWorldY <= prevTexelY + 1e-6f, "shadow: texel world Y does not grow as halfHeight decreases");
    }
    prevTexelX = fit.texelWorldX; prevTexelY = fit.texelWorldY;
    for(int i = 0; i < 8; i++) {
     const ShadowVec3 corner{(i & 1) ? fit.xMax : fit.xMin, (i & 2) ? kShadowMaxHeight : kShadowMinHeight, (i & 4) ? fit.zMax : fit.zMin};
     const ShadowVec3 ndc = shadowTransformPoint(fit.matrix, corner);
     require(std::fabs(ndc.x) <= 1.001f && std::fabs(ndc.y) <= 1.001f && std::fabs(ndc.z) <= 1.001f, "shadow: snapped frustum contains the fitted-box corner");
    }
   }
  }
  // Zoom-out texel monotonicity + clamp engagement (Grok G-037 A-B4,
  // strengthening the G-033 L-B2 walk): across the same 129-step
  // zoom-out walk (halfHeight 12.8 to 6.4), the texel world size must
  // not grow at any step (nested fitted boxes under a fixed light
  // direction; texelWorld is computed pre-snap), and the walk must
  // actually pass through the world-clamp regime: the fitted box
  // touches +-kShadowWorldX at the wide end and leaves it by the
  // narrow end. Without the engagement assertion the walk could pass
  // vacuously in an unclamped regime.
  {
   float prevTexelX = 0.0f, prevTexelY = 0.0f;
   bool clampEngaged = false;
   ShadowFit firstFit{}, lastFit{};
   for(int step = 0; step <= 128; step++) {
    const float hh = 12.8f - static_cast<float>(step) * 0.05f; // zoom 0.5 to 1.0
    const ShadowFit fit = shadowFit(gameplayCameraFrame(), 2.22f, hh, kShadowMapSize);
    require(fit.valid, "shadow: zoom-out texel walk fit is valid");
    if(step == 0) firstFit = fit;
    if(step == 128) lastFit = fit;
    if(step > 0) {
     require(fit.texelWorldX <= prevTexelX + 1e-6f, "shadow: zoom-out texel world X does not grow as halfHeight decreases");
     require(fit.texelWorldY <= prevTexelY + 1e-6f, "shadow: zoom-out texel world Y does not grow as halfHeight decreases");
    }
    prevTexelX = fit.texelWorldX; prevTexelY = fit.texelWorldY;
    if(fit.xMin <= -kShadowWorldX + 1e-4f && fit.xMax >= kShadowWorldX - 1e-4f) clampEngaged = true;
   }
   require(clampEngaged, "shadow: the zoom-out walk engages the world clamp");
   require(firstFit.xMin <= -kShadowWorldX + 1e-4f && firstFit.xMax >= kShadowWorldX - 1e-4f, "shadow: the world clamp engages at the wide end (hh 12.8)");
   require(lastFit.xMin > -kShadowWorldX + 1e-4f && lastFit.xMax < kShadowWorldX - 1e-4f, "shadow: the world clamp releases by the narrow end (hh 6.4)");
  }
  // Cinematic extremes stay finite; invalid inputs are rejected.
  {
   CameraFrame cine = gameplayCameraFrame();
   cine.zoom = 2.0f; cine.tiltZ = 0.2f; cine.panX = 8.0f; cine.panZ = 6.0f;
   const ShadowFit f = shadowFit(cine, 2.22f, 3.2f, kShadowMapSize);
   require(f.valid, "shadow: cinematic extreme fit is valid");
   bool finite = true; for(float v : f.matrix.m) finite = finite && std::isfinite(v);
   require(finite, "shadow: cinematic extreme matrix is finite");
   require(!shadowFit(gameplayCameraFrame(), 0.0f, 6.4f, kShadowMapSize).valid, "shadow: zero aspect is invalid");
   require(!shadowFit(gameplayCameraFrame(), 2.22f, 0.0f, kShadowMapSize).valid, "shadow: zero half-height is invalid");
   require(!shadowFit(gameplayCameraFrame(), 2.22f, 6.4f, 0).valid, "shadow: zero map size is invalid");
   require(!shadowFit(gameplayCameraFrame(), -1.0f, 6.4f, kShadowMapSize).valid, "shadow: negative aspect is invalid");
  }
  std::cout<<"render_cost shadow: fit/bias/snap checks passed\n";
 }
 // --- R1 residency: upload accounting over a weather replay ---
 {
  constexpr std::size_t kOldWetHallUploadBytes=1019520; // audit: 16992 vertices x 60 bytes at 50 percent wetness
  require(sizeof(LitVertex)==60,"a GPU vertex is 60 bytes for upload accounting");
  const auto layerA=buildMarketHallStaticModel();
  const std::size_t layerABytes=modelVertexCount(layerA)*sizeof(LitVertex);
  require(layerABytes>0,"Layer A has upload bytes to record");
  HallUploadSim sim;
  // Replay dry -> damp -> wet -> wet (same key) -> dry. Keys stand in
  // for quantized wetness revisions: a repeated key must not re-upload.
  struct Step { float wet; unsigned long long key; const char* name; };
  const Step replay[5]={{0.f,1,"dry"},{0.25f,2,"damp"},{0.5f,3,"wet"},{0.5f,3,"wet again"},{0.f,4,"dry again"}};
  std::size_t expectedLayerBUploads=0; unsigned long long seenKey=0; bool seenAny=false;
  for(const auto& step:replay) {
   const auto layerB=weatherLayer(step.wet);
   const std::size_t layerBBytes=modelVertexCount(layerB)*sizeof(LitVertex);
   require(layerBBytes<kOldWetHallUploadBytes,"Layer B bytes per key change stay strictly below the old 1019520-byte wet hall upload");
   const bool keyChange=!seenAny || step.key!=seenKey;
   sim.present(layerA,layerB,step.key);
   if(keyChange) { ++expectedLayerBUploads; require(sim.lastLayerBBytes==layerBBytes,"the recorded Layer B bytes match the uploaded weather layer"); }
   require(sim.layerAUploads==1,"Layer A upload count stays 1 per GL context across the replay");
   seenKey=step.key; seenAny=true;
   std::cout<<"render_cost r1: "<<step.name<<" key "<<step.key<<" layerB "<<layerBBytes<<" bytes, layerA uploads "<<sim.layerAUploads<<"\n";
  }
  require(sim.layerAUploads==1,"Layer A uploads exactly once per GL context across the whole replay");
  require(sim.layerABytes==layerABytes,"Layer A recorded bytes equal one Layer A upload");
  require(sim.layerBUploads==expectedLayerBUploads && sim.layerBUploads==4,"Layer B uploads once per distinct key change (4 of 5 replay steps)");
  require(sim.layerBBytes<4*kOldWetHallUploadBytes,"total Layer B replay bytes stay below four old wet hall uploads");
  require(sim.lastLayerBBytes==modelVertexCount(weatherLayer(0.f))*sizeof(LitVertex),"the last recorded Layer B bytes are the final dry key change");
  // A fresh GL context re-uploads Layer A once, then holds again.
  HallUploadSim fresh;
  fresh.present(layerA,weatherLayer(0.5f),3);
  fresh.present(layerA,weatherLayer(0.f),4);
  require(fresh.layerAUploads==1 && fresh.layerBUploads==2,"a fresh context uploads Layer A once and Layer B per key change");
  // Layer A packed triangle stream is bit-identical across the cycle.
  require(packedStreamIdentical(layerA,buildMarketHallStaticModel()),"the Layer A packed triangle stream is identical before and after a weather cycle");
  require(modelVertexCount(weatherLayer(0.5f))>0,"the wet Layer B carries weather geometry");
 }
 std::cout<<"render_cost: "<<checks<<" checks passed\n";
 return 0;
}

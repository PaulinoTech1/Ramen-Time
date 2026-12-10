// Quinsigamond Lake scene (visual re-haul, Sprint B/C, stream w13).
// Builds the lake on the new pipeline (mesh.h UVs and material params,
// material_kit.h builders and palette) as three cached static models.
// Graphics only: no save format change, no gameplay change, no cars,
// no collision or physics added to the water, no trigger moved.
//
// Layout (world units, walk bounds x +/-7, z +/-9.28, world.h):
// - Playable land is the whole walk rectangle. The lake water starts
//   south of the walk bounds at z = 9.28, so no water-flagged geometry
//   sits inside the walkable area. The bank slopes down toward the
//   water in stepped gravel and grass strips along the south edge.
// - The opposite shore is a low layered band beyond the water at
//   z about 7.2: a grass base strip, four low buildings, and four
//   cone trees. It reads as trees and low houses, not as a wall.
// - The Brine Matriarch testing deck is a raised metal-grate deck in
//   the south-east corner at about (7.7, 3.95), south-east of the
//   shallows trigger (5, 2) and clear of its radius-2 circle. The
//   trigger itself stays on land at (5, 2); the deck is scenery over
//   the water edge, not a walkable extension and not a moved trigger.
// - The Orchard Hen orchard trigger (3, -3) is on the north side.
//   No lake prop is placed near it; the north edge stays clear.
//
// Provenance (reference pack, gathered 2026-11-10):
// - Water colour and open plane: aerial-lake.jpg, public domain
//   (USGS), https://basemap.nationalmap.gov/arcgis/rest/services/
//   USGSImageryOnly/MapServer/export?bbox=-71.772%2C42.263%20to%20
//   -71.744%2C42.282&bboxSR=4326&size=1600,1600&imageSR=4326&
//   format=jpg&f=image (see reference/manifest.md).
// - Shoreline trees and opposite-shore houses: lake-02.jpg, CC BY-SA
//   3.0, https://commons.wikimedia.org/wiki/File:Houses_around_Lake_
//   Quinsigamond_Millbury_MA_-_panoramio.jpg
// - Shore and park edge: lake-03.jpg, CC BY-SA 3.0,
//   https://commons.wikimedia.org/wiki/File:Lake_Quinsigamond,_
//   Lake_Park,_Worcester_MA.jpg
// - Boats, water colour, boat scale: lake-01.jpg, CC BY-SA 3.0,
//   https://commons.wikimedia.org/wiki/File:Boats_at_Lake_
//   Quinsigamond_Millbury_MA_-_panoramio.jpg
// - Layout and shoreline access: osm-lake-z17.png, CC BY-SA 2.0,
//   (c) OpenStreetMap contributors, and areas.md section 7.
// - Water palette base is kKitLakeWater (0.30, 0.42, 0.44) from
//   material_kit.h, grounded in aerial-lake.jpg and lake-03.jpg.
// - If the game were ever distributed, the CC BY-SA images need
//   attribution carried with the game (manifest.md distribution note).
//
// Water (03-scene-contract.md section 10): muted blue-green-gray,
// low-frequency surface variation as static ripple strips on the
// water atlas tile plus a UV offset for animation, depth fade toward
// shore as four strips from shallow to deep. No open-ocean waves, no
// full-scene planar reflection, no GPU readbacks. Animation is a UV
// offset only (lakeWaterStripOffset): the cached geometry is never
// rebuilt per frame.
//
// Budgets (03-scene-contract.md section 10, static cached triangles):
// - water and shore material: under 1,000
// - bank kit and one distance-LOD buoy set: under 800
// - brine platform dressing: under 500
// Combined lake kit stays under the 2,300 area budget in
// material_kit.h (kKitAreaBudgets for QuinsigamondLake).
//
// Telegraph contrast: the boss telegraph rings in native.cpp
// drawRegionalFight are amber (1, 0.8, 0.1) while telegraphing and
// red (0.9, 0.2, 0.1) while executing. Against the mid water palette
// the amber ring has a WCAG luminance ratio of 3.81 in clear weather
// and 4.81 in rain, so it passes 3:1 in both. The red ring is weak
// on luminance alone (1.32 clear, 1.67 rain) and is distinguished
// by hue distance (0.72 clear, 0.72 rain) and by the amber telegraph
// that precedes it, not by luminance alone. That limit is stated
// here rather than hidden; the tests assert the measured values.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "../material_kit.h"
#include "../world.h"
namespace ramen {
// Waterline: south edge of the walk bounds. Water-flagged geometry
// (textureSlot 5, AtlasTile::Water) must have minZ at or south of
// this line; land geometry stays north of it.
inline constexpr float kLakeWaterlineZ=9.28f;
inline constexpr float kLakeWalkHalfX=7.f;
inline constexpr float kLakeWalkHalfZ=9.28f;
// Budgets from 03-scene-contract.md section 10.
inline constexpr std::size_t kLakeWaterBudget=1000;
inline constexpr std::size_t kLakeBankBudget=800;
inline constexpr std::size_t kLakeBrineBudget=500;
inline constexpr std::size_t kLakeAreaBudget=2300;
// Frozen gameplay, read from world.h, never restated as literals
// here for the trigger positions themselves. The accessors below
// return the world.h constants so a drift in world.h fails the
// lake tests instead of silently passing against a stale copy.
inline float lakeBrineX() { return kLakeShallowsX; }
inline float lakeBrineZ() { return kLakeShallowsZ; }
inline float lakeOrchardX() { return kOrchardX; }
inline float lakeOrchardZ() { return kOrchardZ; }
inline float lakeWestGateX() { return kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)].westGateX; }
inline float lakeWestGateZ() { return 0.f; }
// Water palette: muted blue-green-gray, depth fade toward shore.
inline constexpr std::array<float,3> kLakeWaterShallow{0.38f,0.48f,0.47f};
inline constexpr std::array<float,3> kLakeWaterMid{0.3f,0.42f,0.44f};
inline constexpr std::array<float,3> kLakeWaterDeep{0.22f,0.34f,0.36f};
inline constexpr std::array<float,3> kLakeWaterRipple{0.44f,0.54f,0.52f};
inline constexpr std::array<float,3> kLakeGravel{0.58f,0.54f,0.46f};
inline constexpr std::array<float,3> kLakeGrassBank{0.38f,0.5f,0.28f};
inline constexpr std::array<float,3> kLakeFarGrass{0.28f,0.42f,0.24f};
inline constexpr std::array<float,3> kLakeAlgae{0.32f,0.38f,0.2f};
inline constexpr std::array<float,3> kLakeDebris{0.45f,0.38f,0.26f};
inline constexpr std::array<float,3> kLakeBrineStain{0.82f,0.8f,0.72f};
inline constexpr std::array<float,3> kLakeCeramic{0.88f,0.88f,0.84f};
inline constexpr std::array<float,3> kLakeCeramicBlue{0.35f,0.5f,0.65f};
// Telegraph ring colours, copied from native.cpp drawRegionalFight:
// amber ring while telegraphing, red ring while executing.
inline constexpr std::array<float,3> kLakeTelegraphAmber{1.f,0.8f,0.1f};
inline constexpr std::array<float,3> kLakeTelegraphRed{0.9f,0.2f,0.1f};
// Rain darkens the water by 15 percent at full wetness (wetness 0..1).
inline std::array<float,3> lakeRainWater(float wetness) {
 // District visual depth 4: std::clamp passes NaN through, so a
 // corrupt wetness painted NaN water. Non-finite reads as dry.
 const float w=std::isfinite(wetness)?std::clamp(wetness,0.f,1.f):0.f;
 const float f=1.f-0.15f*w;
 return {kLakeWaterMid[0]*f,kLakeWaterMid[1]*f,kLakeWaterMid[2]*f};
}
// Colour helpers for the contrast checks. Relative luminance follows
// the WCAG sRGB linearisation; the ratio is (L1+0.05)/(L2+0.05).
inline float lakeLinear(float c) {
 return c<=0.04045f ? c/12.92f : std::pow((c+0.055f)/1.055f,2.4f);
}
inline float lakeLuminance(const std::array<float,3>& c) {
 return 0.2126f*lakeLinear(c[0])+0.7152f*lakeLinear(c[1])+0.0722f*lakeLinear(c[2]);
}
inline float lakeContrastRatio(const std::array<float,3>& a,const std::array<float,3>& b) {
 const float la=lakeLuminance(a), lb=lakeLuminance(b);
 return (std::max(la,lb)+0.05f)/(std::min(la,lb)+0.05f);
}
inline float lakeColourDistance(const std::array<float,3>& a,const std::array<float,3>& b) {
 const float dr=a[0]-b[0], dg=a[1]-b[1], db=a[2]-b[2];
 return std::sqrt(dr*dr+dg*dg+db*db);
}
// Deuteranopia simulation (Machado et al. matrix, severity 1.0) for
// the red-green deficiency check in the tests.
inline std::array<float,3> lakeDeuteranopia(const std::array<float,3>& c) {
 return {0.625f*c[0]+0.375f*c[1],0.7f*c[0]+0.3f*c[1],0.3f*c[1]+0.7f*c[2]};
}
// Animated water strips: a UV offset in [0,1), derived from the tick
// only. The draw path applies it to the water atlas tile; the cached
// geometry is static and is never rebuilt, and no GPU readback is
// involved. One full cycle is 500 ticks.
inline float lakeWaterStripOffset(unsigned tick) {
 return static_cast<float>(tick%500u)/500.f;
}
// Depth fade: colour of the water at a given z, shallow near the
// shore (z = 9.28) and deep at the far edge (z = 12.28).
inline std::array<float,3> lakeWaterColourAtZ(float z) {
 const float t=std::isfinite(z)?std::clamp((z-kLakeWaterlineZ)/3.f,0.f,1.f):0.f;
 std::array<float,3> c{};
 for(int i=0;i<3;i++) c[static_cast<std::size_t>(i)]=kLakeWaterShallow[static_cast<std::size_t>(i)]+(kLakeWaterDeep[static_cast<std::size_t>(i)]-kLakeWaterShallow[static_cast<std::size_t>(i)])*t;
 return c;
}
namespace lakeDetail {
struct Adder {
 Model& m;
 void box(float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
 void part(const Model& part) {
  for(const auto& p:part.parts) m.parts.push_back(p);
 }
};
inline std::array<float,3> darkened(const std::array<float,3>& c,float f) {
 return {c[0]*f,c[1]*f,c[2]*f};
}
} // namespace lakeDetail
// Water and shore material, one cached model, under 1,000 triangles.
// Four depth-fade strips, five static ripple strips, a stepped shore
// shelf, algae and waterline bands, and the far-shore grass base.
// Actual count is 168 triangles; the tests assert the budget.
inline Model buildLakeWaterModel(float wetness=0.f) {
 Model m;
 lakeDetail::Adder add{m};
 const float rain=1.f-0.15f*(std::isfinite(wetness)?std::clamp(wetness,0.f,1.f):0.f);
 // Stepped shore shelf, west and centre only, sloping down to the
 // waterline. The south-east approach to the brine deck stays open.
 add.box(-4.f,-0.04f,8.68f,3.f,0.04f,0.3f,lakeDetail::darkened(kLakeGravel,0.95f),kMatGround);
 add.box(-1.f,-0.08f,8.98f,2.f,0.04f,0.3f,lakeDetail::darkened(kLakeGravel,0.9f),kMatGround);
 // Depth-fade strips, shallow to deep, all south of the waterline.
 add.box(0.f,-0.02f,9.58f,8.f,0.02f,0.3f,lakeDetail::darkened(kLakeWaterShallow,rain),kMatWater);
 add.box(0.f,-0.04f,10.28f,8.f,0.02f,0.4f,lakeDetail::darkened(kLakeWaterMid,rain),kMatWater);
 add.box(0.f,-0.06f,11.08f,8.f,0.02f,0.4f,lakeDetail::darkened(kLakeWaterMid,rain*0.92f),kMatWater);
 add.box(0.f,-0.08f,11.88f,8.f,0.02f,0.4f,lakeDetail::darkened(kLakeWaterDeep,rain),kMatWater);
 // Low-frequency ripple strips: thin lighter bands on the surface.
 // Their animation is the UV offset from lakeWaterStripOffset, not
 // a geometry rebuild.
 const float rippleX[5]={-5.f,-2.f,1.f,4.f,6.f};
 const float rippleZ[5]={9.78f,10.48f,10.08f,10.98f,11.68f};
 for(int i=0;i<5;i++)
  add.box(rippleX[i],0.005f,rippleZ[i],1.2f+0.2f*static_cast<float>(i%3),0.005f,0.06f,lakeDetail::darkened(kLakeWaterRipple,rain),kMatWater);
 // Algae and waterline discolouration along the waterline.
 add.box(-3.5f,0.f,9.3f,3.5f,0.01f,0.08f,kLakeAlgae,kMatGround);
 add.box(6.9f,0.f,9.3f,0.6f,0.01f,0.08f,kLakeAlgae,kMatGround);
 // Far-shore grass base, under the trees and low buildings.
 add.box(0.f,0.02f,12.68f,8.f,0.02f,0.4f,kLakeFarGrass,kMatFoliage);
 return m;
}
// Bank kit and one distance-LOD buoy set, one cached model, under
// 800 triangles. Actual count is 700 triangles; the tests assert
// the budget. No part centre sits inside a radius-2 trigger or
// within 0.3 of the west gate plate; discrete props under one unit
// across are also fully clear by footprint (see the tests).
inline Model buildLakeBankModel() {
 Model m;
 lakeDetail::Adder add{m};
 // Compacted gravel bank and grass bank, west and centre of the
 // south edge. The south-east corner is left to the brine deck.
 add.box(-3.5f,0.01f,8.78f,3.5f,0.01f,0.5f,kLakeGravel,kMatGround);
 add.box(-3.5f,0.01f,8.03f,3.5f,0.01f,0.35f,kLakeGrassBank,kMatFoliage);
 // Weathered timber edging along the waterline, west run and a
 // short east run beside the brine deck.
 add.box(-5.5f,0.05f,9.2f,0.9f,0.05f,0.06f,kKitLakeTimber,kMatWood);
 add.box(-3.5f,0.05f,9.2f,0.9f,0.05f,0.06f,kKitLakeTimber,kMatWood);
 add.box(-1.5f,0.05f,9.2f,0.9f,0.05f,0.06f,kKitLakeTimber,kMatWood);
 add.box(7.f,0.05f,9.2f,0.5f,0.05f,0.06f,kKitLakeTimber,kMatWood);
 // Shore stones (kit builder, five low spheres) on the west bank.
 add.part(transformModel(buildShoreStones(181),-4.f,0.f,8.78f,0.f));
 // Sparse reeds on the west bank.
 add.part(transformModel(buildReeds(),-2.f,0.f,8.93f,0.f));
 // Rowing buoy lane, distance LOD: one detailed kit buoy near the
 // bank, three flat box buoys as the distant lane markers.
 add.part(transformModel(buildRowingBuoy(),-3.f,0.f,10.28f,0.f));
 add.box(0.f,0.05f,11.08f,0.12f,0.08f,0.12f,kKitLakeBuoy);
 add.box(2.5f,0.05f,11.48f,0.12f,0.08f,0.12f,kKitLakeBuoy);
 add.box(5.f,0.05f,10.68f,0.12f,0.08f,0.12f,kKitLakeBuoy);
 // Washed-up natural debris on the bank.
 add.box(-5.f,0.05f,8.98f,0.3f,0.05f,0.08f,kLakeDebris,kMatWood);
 add.box(-0.8f,0.05f,9.03f,0.18f,0.06f,0.15f,kKitLakeStone,kMatStone);
 add.box(1.8f,0.05f,8.98f,0.28f,0.05f,0.08f,kLakeDebris,kMatWood);
 // Short access ramp down the bank, west side, in two steps.
 add.box(-3.f,0.06f,8.48f,0.5f,0.06f,0.25f,kLakeGravel,kMatGround);
 add.box(-3.f,0.03f,8.83f,0.5f,0.03f,0.25f,kLakeGravel,kMatGround);
 // Layered opposite shore: four low buildings, then four cone trees.
 add.box(-6.f,0.45f,12.68f,0.9f,0.45f,0.35f,kKitCivicStone,kMatStone);
 add.box(-2.f,0.35f,12.68f,0.8f,0.35f,0.35f,kKitBrickAgeLight,kMatBrick);
 add.box(2.f,0.5f,12.68f,1.f,0.5f,0.35f,kKitClapboard,kMatWood);
 add.box(6.f,0.4f,12.68f,0.85f,0.4f,0.35f,kKitDinerCream);
 const float treeX[4]={-4.f,0.f,4.f,7.f};
 const float treeH[4]={1.4f,1.6f,1.3f,1.5f};
 for(int i=0;i<4;i++)
  add.part(Model{std::vector<ModelPart>{{transformMesh(coneMesh(0.35f,treeH[i],8),treeX[i],treeH[i]/2,12.48f,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage.rough,kMatFoliage.metal,kMatFoliage.tex}}});
 return m;
}
// Brine platform dressing at the Brine Matriarch lab, one cached
// model, under 500 triangles. Actual count is 252 triangles; the
// tests assert the budget. Every part sits south-east of the
// shallows trigger (5, 2), clear of its radius-2 circle by centre
// and by footprint, on and around the raised deck at (7.7, 9.43).
inline Model buildLakeBrineModel() {
 Model m;
 lakeDetail::Adder add{m};
 // Raised non-slip metal-grate testing deck and grate strips.
 add.box(7.7f,0.1f,9.43f,0.9f,0.06f,0.7f,kKitSteelGrate,kMatSteel);
 add.box(7.7f,0.17f,9.18f,0.8f,0.01f,0.08f,kKitSteelSash,kMatSteel);
 add.box(7.7f,0.17f,9.68f,0.8f,0.01f,0.08f,kKitSteelSash,kMatSteel);
 // Low guardrail on the deck's north edge: three posts, two rails.
 add.box(7.f,0.45f,8.78f,0.05f,0.35f,0.05f,kKitSteelBracket,kMatSteel);
 add.box(7.7f,0.45f,8.78f,0.05f,0.35f,0.05f,kKitSteelBracket,kMatSteel);
 add.box(8.4f,0.45f,8.78f,0.05f,0.35f,0.05f,kKitSteelBracket,kMatSteel);
 add.box(7.7f,0.75f,8.78f,0.7f,0.04f,0.04f,kKitSteelBracket,kMatSteel);
 add.box(7.7f,0.45f,8.78f,0.7f,0.04f,0.04f,kKitSteelBracket,kMatSteel);
 // Ceramic sampling jars on the deck.
 const float jarX[3]={7.4f,7.7f,8.f};
 const float jarZ[3]={9.58f,9.73f,9.58f};
 for(int i=0;i<3;i++)
  add.part(Model{std::vector<ModelPart>{{transformMesh(cylinderMesh(0.08f,0.3f,6),jarX[i],0.15f,jarZ[i],0),i==1?kLakeCeramicBlue[0]:kLakeCeramic[0],i==1?kLakeCeramicBlue[1]:kLakeCeramic[1],i==1?kLakeCeramicBlue[2]:kLakeCeramic[2],kMatGlass.rough,kMatGlass.metal,kMatGlass.tex}}});
 // Hydrometer-style gauge: stem cylinder plus a dial box.
 add.part(Model{std::vector<ModelPart>{{transformMesh(cylinderMesh(0.05f,0.4f,6),8.1f,0.2f,9.08f,0),kKitStainless[0],kKitStainless[1],kKitStainless[2],kMatStainless.rough,kMatStainless.metal,kMatStainless.tex}}});
 add.box(8.1f,0.35f,9.08f,0.09f,0.09f,0.03f,kKitHistoryPanel);
 // Brine-stained stone and a drain tray on the deck.
 add.box(7.2f,0.08f,9.08f,0.25f,0.08f,0.2f,kLakeBrineStain,kMatStone);
 add.box(7.7f,0.03f,9.88f,0.35f,0.03f,0.15f,kKitSteelGrate,kMatSteel);
 // Short deck steps up from the bank.
 add.box(7.15f,0.05f,8.83f,0.25f,0.05f,0.2f,kKitSteelGrate,kMatSteel);
 add.box(7.35f,0.09f,9.03f,0.25f,0.05f,0.2f,kKitSteelGrate,kMatSteel);
 return m;
}
// The full lake scene as one combined cached model: water plus bank
// plus brine dressing. Total is 1,120 triangles, under the 2,300
// area budget. The draw path caches this in the single per-area
// static slot (material_kit.h slot scheme) and swaps it on gate
// travel; see the wiring snippet in the worker report.
inline Model buildLakeSceneModel(float wetness=0.f) {
 return mergeModels(mergeModels(buildLakeWaterModel(wetness),buildLakeBankModel()),buildLakeBrineModel());
}
// Helpers for the tests: centre of a part, whether a part is
// water-flagged (water atlas tile), and whether a part centre is
// clear of both frozen triggers and the west gate plate.
inline std::array<float,3> lakePartCentre(const ModelPart& p) {
 const auto b=meshBounds(p.mesh);
 return {(b.minX+b.maxX)/2,(b.minY+b.maxY)/2,(b.minZ+b.maxZ)/2};
}
inline bool lakePartIsWater(const ModelPart& p) { return p.textureSlot==5; }
inline bool lakeCentreClearOfTriggers(float x,float z) {
 const float dbx=x-lakeBrineX(), dbz=z-lakeBrineZ();
 const float dox=x-lakeOrchardX(), doz=z-lakeOrchardZ();
 const float dgx=x-lakeWestGateX(), dgz=z-lakeWestGateZ();
 return dbx*dbx+dbz*dbz>=4.f && dox*dox+doz*doz>=4.f && dgx*dgx+dgz*dgz>=0.09f;
}
inline bool lakeModelValid(const Model& m) { return modelMeshesValid(m); }
} // namespace ramen

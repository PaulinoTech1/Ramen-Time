// Kelley Square scene rebuild (visual re-haul, Sprint B, stream 9, P1).
// Builds Kelley Square on the new pipeline from gameplay/material_kit.h
// builders and gameplay/mesh.h primitives only. No asset files, no cars,
// no save-format change, no gameplay change.
//
// Recognition (03-scene-contract.md section 3, reference/areas.md
// section 3, reference/manifest.md):
// - The peanut: two joined irregular oval plaza islands with a narrow
//   waist, a pedestrian cut-through, short curved curbs, converging
//   routes. It must read instantly from the default fixed oblique
//   camera, with no vehicles.
// - Perimeter compact brick and wood neighbourhood shops with
//   projecting awnings and inset restaurant windows, stacked food
//   crates, red enamel and ceramic trim at the pork house, utility
//   conduits, overhead sign mounts, a scooter rack and rail.
// - Background only: one three-decker silhouette with stacked porches,
//   a side-entry stair, and a roof eave.
// - Green highway signs (I-290, Route 122A) overhead on the north side.
//
// Provenance (recorded per image, see reference/manifest.md):
// - Granite block median walls with ornamental grasses, red brick
//   paver crosswalk with yellow tactile strip, red brick mill with
//   painted KELLEY SQ. PIZZA wall sign, CHEF EMPANADA and GOLDEN
//   POCKETS storefronts, gray clapboard three-decker, green I-290 and
//   122A signs: kelley-02.jpg, CC BY-SA 4.0,
//   https://commons.wikimedia.org/wiki/File:Kelley_Square,_Worcester,_September_2024.jpg
// - Peanut junction layout and street names: kelley-01.png, ODbL,
//   https://commons.wikimedia.org/wiki/File:Kelley-square.png
// - Storefront and junction character: kelley-03.jpg, CC BY 2.0,
//   https://commons.wikimedia.org/wiki/File:Kelley_Square_(Worcester,_Massachusetts).jpg
// - No real trademarked wording is rendered: shop signs are colour
//   panels only, never lettering. The painted wall sign is a red
//   brick panel, not copied text.
// - Private build only per Boss direction 2026-11-10; if the game
//   were ever distributed these texture and palette bases would need
//   re-sourcing. See reference/manifest.md.
//
// Frozen gameplay (world.h constants, never moved here):
// - Chashu Emperor pork house (-5,-2), Archivist Chick library
//   stacks (3,-3), Ana and Ben (0,0), Stuggle Brother afternoon
//   wander, west gate (-6.5,0), east gate (6.5,0), north gate to the
//   Common (0,-9.28, Main Street).
// - The peanut geometry must not block the north gate. The central
//   cut-through corridor x in [-0.9,0.9] carries the north gate path
//   from z=-9.28 to the centre, and Ana and Ben stand in it at (0,0).
//   Nothing taller than a flat paver (0.05) sits in that corridor.
//
// Clearance rule, stated exactly so the test can enforce it:
// - The peanut floor and island kit is LOW ground kit: granite walls
//   at most 0.42 high, grass tops at most 0.44, curved curbs at most
//   0.40, flat pavers at most 0.05. It is the plaza floor, not an
//   opaque prop, and the two islands flank the cut-through instead
//   of covering it. A strict radius-2 footprint rule cannot apply
//   to it: the pork house (-5,-2) and Ana and Ben (0,0) are only 5.39
//   apart, so any central plaza floor would sit inside one of those
//   circles. The radius-2 rule below applies to UPRIGHT props
//   (kKelleyUprightProps): every upright prop footprint stays at
//   least 2.0 from every frozen trigger and NPC point, and at least
//   0.3 from every gate plate.
// - Facades, awnings, conduits, sign mounts, crates, and the scooter
//   rack sit on the sidewalk strips at z about +/-9.68 to +/-10.28,
//   outside the walk bounds (x +/-7, z +/-9.28), per the contract.
//   The three-decker sits further back at z=-11.08, background only.
//
// Budgets (03-scene-contract.md section 3, static cached triangles):
// - Peanut floor and island kit: under 1,500.
// - Perimeter shopfronts: under 2,000.
// - Three-decker background silhouette: under 300.
// - Combined scene: under 3,800, matching kKitAreaBudgets for
//   KelleySquare in material_kit.h.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "../material_kit.h"
#include "../stuggle_brother.h"
#include "../worcester_npcs.h"
#include "../world.h"
namespace ramen {
// Budget caps (triangles, static cached).
inline constexpr std::size_t kKelleyPeanutBudget=1500;
inline constexpr std::size_t kKelleyShopfrontBudget=2000;
inline constexpr std::size_t kKelleyThreeDeckerBudget=300;
inline constexpr std::size_t kKelleySceneBudget=3800;
// Frozen Kelley Square points, restated from world.h and
// worcester_npcs.h so the scene file names what it must not move.
// The tests assert these against the world.h constants directly.
inline constexpr float kKelleyPorkHouseX=-5.f;
inline constexpr float kKelleyPorkHouseZ=-2.f;
inline constexpr float kKelleyLibraryX=3.f;
inline constexpr float kKelleyLibraryZ=-3.f;
inline constexpr float kKelleyAnaBenX=0.f;
inline constexpr float kKelleyAnaBenZ=0.f;
inline constexpr float kKelleyWestGateX=-6.f;
inline constexpr float kKelleyEastGateX=6.f;
inline constexpr float kKelleyNorthGateX=0.f;
inline constexpr float kKelleyNorthGateZ=-8.78f;
// South gate (Grafton Street to Shrewsbury Street), added with the
// open-world cross-street gates (4607abd).
inline constexpr float kKelleySouthGateX=0.f;
inline constexpr float kKelleySouthGateZ=8.78f;
// Central pedestrian cut-through and north gate path: half width 0.9
// in x. Nothing taller than a flat paver sits inside it.
inline constexpr float kKelleyCutThroughHalfWidth=0.9f;
inline constexpr float kKelleyFlatMaxHeight=0.05f;
// An upright prop: a free-standing prop taller than the low island
// kit, with an XZ footprint. Every entry must clear the radius-2
// trigger rule and the 0.3 gate-plate rule (see the header comment).
struct KelleyProp {
  const char* name;
  float x{}, z{};    // footprint centre
  float hx{}, hz{};  // footprint half extents
  float height{};    // top height above the ground
};
inline constexpr std::array<KelleyProp,9> kKelleyUprightProps{{
  {"north food crates", -3.6f, -9.83f, 0.6f, 0.3f, 0.9f},
  {"south food crates", 3.6f, 9.83f, 0.6f, 0.3f, 0.9f},
  {"scooter rack and rail", 5.5f, 9.68f, 1.0f, 0.05f, 0.7f},
  {"north sign gantry post west", -1.2f, -9.88f, 0.06f, 0.06f, 2.8f},
  {"north sign gantry post east", 1.2f, -9.88f, 0.06f, 0.06f, 2.8f},
  {"north utility conduit", -3.2f, -10.08f, 0.06f, 0.06f, 2.0f},
  {"south utility conduit", 3.8f, 10.08f, 0.06f, 0.06f, 2.0f},
  {"north overhead sign mount", -4.0f, -10.03f, 0.4f, 0.04f, 1.1f},
  {"south overhead sign mount", 4.0f, 10.03f, 0.4f, 0.04f, 1.1f},
}};
// Frozen trigger and NPC points for the clearance audit: pork house,
// library stacks, and Ana and Ben. Stuggle Brother waypoints are
// checked separately: they must stay outside radius 2 of the origin,
// per stuggle_brother.h.
inline constexpr std::array<std::array<float,2>,3> kKelleyFrozenPoints{{
  {{kKelleyPorkHouseX, kKelleyPorkHouseZ}},
  {{kKelleyLibraryX, kKelleyLibraryZ}},
  {{kKelleyAnaBenX, kKelleyAnaBenZ}},
}};
// Gate plates: centre x,z and half extents. West and east plates are
// 0.5 by 0.8 (x by z); the north and south plates are 0.8 by 0.5.
inline constexpr std::array<std::array<float,4>,4> kKelleyGatePlates{{
  {{kKelleyWestGateX, 0.f, 0.5f, 0.8f}},
  {{kKelleyEastGateX, 0.f, 0.5f, 0.8f}},
  {{kKelleyNorthGateX, kKelleyNorthGateZ, 0.8f, 0.5f}},
  {{kKelleySouthGateX, kKelleySouthGateZ, 0.8f, 0.5f}},
}};
// Distance from a point to an axis-aligned rectangle (0 when inside).
inline float kelleyRectDistance(float px,float pz,float cx,float cz,float hx,float hz) {
  const float dx=std::max(std::fabs(px-cx)-hx,0.f);
  const float dz=std::max(std::fabs(pz-cz)-hz,0.f);
  return std::sqrt(dx*dx+dz*dz);
}
// Distance from a prop footprint rectangle to a point.
inline float kelleyPropPointDistance(const KelleyProp& p,float x,float z) {
  return kelleyRectDistance(x,z,p.x,p.z,p.hx,p.hz);
}
// Distance from a prop footprint rectangle to a gate plate rectangle.
inline float kelleyPropGateDistance(const KelleyProp& p,const std::array<float,4>& gate) {
  const float dx=std::max(std::fabs(p.x-gate[0])-(p.hx+gate[2]),0.f);
  const float dz=std::max(std::fabs(p.z-gate[1])-(p.hz+gate[3]),0.f);
  return std::sqrt(dx*dx+dz*dz);
}
namespace kelleyDetail {
inline void addRotatedBox(Model& m,float x,float y,float z,float hx,float hy,float hz,float rotY,
                          const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,rotY),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
}
inline void place(Model& out,const Model& part,float x,float y,float z,float rotY=0.f) {
  for(const auto& p:transformModel(part,x,y,z,rotY).parts) out.parts.push_back(p);
}
} // namespace kelleyDetail
// Peanut floor and island kit: one cached model, under 1,500 triangles.
// Two granite-walled oval islands (west at (-2.7,0.2), east at
// (2.7,-0.2)) flank the central cut-through. A flat red paver waist
// strip joins them at the centre without blocking Ana and Ben, and
// flat waist ties at z +/-1.35 join their north and south edges.
// Short curved curbs (rotated boxes) round the island ends, grass
// tufts sit on the island tops, and red brick paver crosswalks with
// yellow tactile strips cross north and south of the peanut.
inline Model buildKelleyPeanutModel() {
  Model m;
  kitDetail::Adder add{m};
  // Worn hardscape centre and pale tactile-style edge bands.
  add.box(0,0.01f,0,6.f,0.01f,1.8f,kKitGroundPaving,kMatGround);
  add.box(0,0.025f,-1.85f,6.f,0.005f,0.12f,kKitTactileYellow,kMatGround);
  add.box(0,0.025f,1.85f,6.f,0.005f,0.12f,kKitTactileYellow,kMatGround);
  // West island: granite wall, grass top, oval end cap.
  add.box(-2.7f,0.175f,0.2f,1.6f,0.175f,1.0f,kKitGraniteCurb,kMatStone);
  add.box(-2.7f,0.38f,0.2f,1.4f,0.03f,0.85f,kKitTreeCanopy,kMatFoliage);
  add.mesh(transformMesh(cylinderMesh(0.95f,0.35f,8),-4.1f,0.175f,0.2f,0),kKitGraniteCurb[0],kKitGraniteCurb[1],kKitGraniteCurb[2],kMatStone);
  // East island: granite wall, grass top, oval end cap.
  add.box(2.7f,0.175f,-0.2f,1.6f,0.175f,1.0f,kKitGraniteCurb,kMatStone);
  add.box(2.7f,0.38f,-0.2f,1.4f,0.03f,0.85f,kKitTreeCanopy,kMatFoliage);
  add.mesh(transformMesh(cylinderMesh(0.95f,0.35f,8),4.1f,0.175f,-0.2f,0),kKitGraniteCurb[0],kKitGraniteCurb[1],kKitGraniteCurb[2],kMatStone);
  // Narrow waist: flat red paver strip joining the islands at the
  // centre (0.04 high, so Ana and Ben at (0,0) stand on it, not
  // behind it), plus flat ties at the north and south edges.
  add.box(0,0.02f,0,1.1f,0.02f,0.45f,kKitPaverRed,kMatGround);
  add.box(0,0.02f,-1.35f,2.7f,0.02f,0.25f,kKitPaverRed,kMatGround);
  add.box(0,0.02f,1.35f,2.7f,0.02f,0.25f,kKitPaverRed,kMatGround);
  // Short curved curbs: rotated granite boxes at the island ends.
  kelleyDetail::addRotatedBox(m,-4.25f,0.2f,0.9f,0.5f,0.2f,0.12f,0.6f,kKitGraniteCurb,kMatStone);
  kelleyDetail::addRotatedBox(m,-4.25f,0.2f,-0.5f,0.5f,0.2f,0.12f,-0.6f,kKitGraniteCurb,kMatStone);
  kelleyDetail::addRotatedBox(m,-1.3f,0.2f,-0.7f,0.5f,0.2f,0.12f,0.5f,kKitGraniteCurb,kMatStone);
  kelleyDetail::addRotatedBox(m,-1.3f,0.2f,1.1f,0.5f,0.2f,0.12f,-0.5f,kKitGraniteCurb,kMatStone);
  kelleyDetail::addRotatedBox(m,4.25f,0.2f,-0.9f,0.5f,0.2f,0.12f,-0.6f,kKitGraniteCurb,kMatStone);
  kelleyDetail::addRotatedBox(m,4.25f,0.2f,0.5f,0.5f,0.2f,0.12f,0.6f,kKitGraniteCurb,kMatStone);
  kelleyDetail::addRotatedBox(m,1.3f,0.2f,0.7f,0.5f,0.2f,0.12f,-0.5f,kKitGraniteCurb,kMatStone);
  kelleyDetail::addRotatedBox(m,1.3f,0.2f,-1.1f,0.5f,0.2f,0.12f,0.5f,kKitGraniteCurb,kMatStone);
  // Ornamental grasses on the island tops (kelley-02.jpg).
  for(const auto& tuft:std::array<std::array<float,2>,6>{{
      {{-3.6f,0.6f}},{{-2.7f,-0.3f}},{{-1.8f,0.8f}},
      {{1.8f,-0.8f}},{{2.7f,0.3f}},{{3.6f,-0.6f}}}}) {
    const float y=0.61f;
    const float x=tuft[0];
    const float z=tuft[0]<0.f?(tuft[1]+0.2f):(tuft[1]-0.2f);
    add.mesh(transformMesh(coneMesh(0.16f,0.4f,6),x,y,z,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
  }
  // Red brick paver crosswalks with yellow tactile strips, north and
  // south of the peanut, crossing the converging routes.
  kelleyDetail::place(m,buildPaverCrosswalk(5.f),0,0,-2.6f);
  kelleyDetail::place(m,buildPaverCrosswalk(5.f),0,0,2.6f);
  // One drain grille, flat on the ground, clear of every trigger.
  kelleyDetail::place(m,buildDrainGrille(),-5.8f,0,2.8f);
  return m;
}
// Perimeter shopfronts: one cached model, under 2,000 triangles.
// Three compact brick shops per side at z +/-10.28 (outside walk
// bounds), black projecting awnings, inset fogged restaurant windows,
// stacked food crates against the facades, red enamel trim at the
// pork house (west north shop), utility conduits, overhead sign
// mounts, a scooter rack and rail on the south-east sidewalk, and a
// green highway sign gantry (I-290, Route 122A) over the north side.
inline Model buildKelleyShopfrontModel() {
  Model m;
  kitDetail::Adder add{m};
  // North row, front toward +z (into the square).
  kelleyDetail::place(m,buildBrickFacade(3.2f,2,BrickVariant::AgeDark,71),-5.f,0,-10.28f);
  kelleyDetail::place(m,buildBrickFacade(3.2f,2,BrickVariant::AgeLight,83),-1.4f,0,-10.28f);
  kelleyDetail::place(m,buildBrickFacade(3.2f,2,BrickVariant::Patched,89),2.2f,0,-10.28f);
  // South row, front toward -z (into the square), rotated pi.
  kelleyDetail::place(m,buildBrickFacade(3.2f,2,BrickVariant::AgeLight,101),-5.f,0,10.28f,3.14159f);
  kelleyDetail::place(m,buildBrickFacade(3.2f,2,BrickVariant::AgeDark,103),-1.4f,0,10.28f,3.14159f);
  kelleyDetail::place(m,buildBrickFacade(3.2f,2,BrickVariant::Patched,107),2.2f,0,10.28f,3.14159f);
  // Projecting black awnings (kelley-02.jpg: CHEF EMPANADA black
  // awning, yellow letters; the kit renders no lettering).
  kelleyDetail::place(m,buildAwning(2.5f,kKitAwningBlack),-5.f,1.6f,-10.03f);
  kelleyDetail::place(m,buildAwning(2.5f,kKitAwningBlack),-1.4f,1.6f,-10.03f);
  kelleyDetail::place(m,buildAwning(2.5f,kKitAwningBlack),-5.f,1.6f,10.03f,3.14159f);
  kelleyDetail::place(m,buildAwning(2.5f,kKitAwningBlack),2.2f,1.6f,10.03f,3.14159f);
  // Inset restaurant windows (fogged kitchen glass).
  kelleyDetail::place(m,buildFoggedKitchenWindow(),-1.4f,0.9f,-10.03f);
  kelleyDetail::place(m,buildFoggedKitchenWindow(),2.2f,0.9f,10.03f,3.14159f);
  // Red enamel and ceramic trim at the pork house (west north shop).
  add.box(-5.f,1.05f,-10.03f,1.6f,0.06f,0.04f,kKitSignBlade);
  add.box(-6.55f,1.05f,-10.03f,0.06f,0.5f,0.04f,kKitSignBlade);
  add.box(-3.45f,1.05f,-10.03f,0.06f,0.5f,0.04f,kKitSignBlade);
  // Stacked food crates against the facades (three per stack).
  add.box(-3.9f,0.15f,-9.83f,0.3f,0.15f,0.3f,kKitMarketWood,kMatWood);
  add.box(-3.3f,0.15f,-9.83f,0.3f,0.15f,0.3f,kKitMarketWood,kMatWood);
  add.box(-3.6f,0.45f,-9.83f,0.3f,0.15f,0.3f,kKitMarketWood,kMatWood);
  add.box(3.3f,0.15f,9.83f,0.3f,0.15f,0.3f,kKitMarketWood,kMatWood);
  add.box(3.9f,0.15f,9.83f,0.3f,0.15f,0.3f,kKitMarketWood,kMatWood);
  add.box(3.6f,0.45f,9.83f,0.3f,0.15f,0.3f,kKitMarketWood,kMatWood);
  // Utility conduits on the facades.
  kelleyDetail::place(m,buildConduitRun(),-3.2f,0,-10.08f);
  kelleyDetail::place(m,buildConduitRun(),3.8f,0,10.08f,3.14159f);
  // Overhead sign mounts (structural brackets with hung signs).
  kelleyDetail::place(m,buildSignageBracket(),-4.0f,0,-10.03f);
  kelleyDetail::place(m,buildSignageBracket(),4.0f,0,10.03f,3.14159f);
  // Scooter rack and rail, south-east sidewalk (no cars; scooters
  // are the fast travel, see scooter.h).
  add.box(5.5f,0.35f,9.68f,1.0f,0.05f,0.05f,kKitSteelBracket,kMatSteel);
  add.box(5.5f,0.1f,9.68f,1.0f,0.1f,0.05f,kKitSteelBracket,kMatSteel);
  add.box(4.7f,0.35f,9.68f,0.04f,0.35f,0.04f,kKitSteelBracket,kMatSteel);
  add.box(5.5f,0.35f,9.68f,0.04f,0.35f,0.04f,kKitSteelBracket,kMatSteel);
  add.box(6.3f,0.35f,9.68f,0.04f,0.35f,0.04f,kKitSteelBracket,kMatSteel);
  // Green highway sign gantry over the north side (I-290, Route
  // 122A, kelley-02.jpg). Posts stand outside the walk bounds; the
  // panels hang overhead, clear of the north gate path.
  add.box(-1.2f,1.4f,-9.88f,0.06f,1.4f,0.06f,kKitSteelBracket,kMatSteel);
  add.box(1.2f,1.4f,-9.88f,0.06f,1.4f,0.06f,kKitSteelBracket,kMatSteel);
  add.box(0,2.9f,-9.88f,0.9f,0.35f,0.04f,std::array<float,3>{0.1f,0.45f,0.25f});
  add.box(0,2.35f,-9.88f,0.6f,0.2f,0.04f,std::array<float,3>{0.1f,0.45f,0.25f});
  return m;
}
// Three-decker background silhouette: one cached model, under 300
// triangles. Gray clapboard (kelley-02.jpg), stacked porches,
// side-entry stair, roof eave. Background only: it sits at z=-5.6,
// behind the north shop row, and rises above the two-story shops.
inline Model buildKelleyThreeDeckerModel() {
  Model m;
  kitDetail::Adder add{m};
  // Main clapboard mass, three stories.
  add.box(0,1.65f,0,1.3f,1.65f,0.15f,kKitClapboard,kMatWood);
  // Roof eave.
  add.box(0,3.38f,0,1.5f,0.08f,0.25f,kKitMarketWood,kMatWood);
  // Stacked porches on the front, three slabs.
  add.box(-0.55f,0.95f,0.28f,0.5f,0.04f,0.18f,kKitMarketWood,kMatWood);
  add.box(-0.55f,1.95f,0.28f,0.5f,0.04f,0.18f,kKitMarketWood,kMatWood);
  add.box(-0.55f,2.95f,0.28f,0.5f,0.04f,0.18f,kKitMarketWood,kMatWood);
  // Porch posts, two tall posts spanning the porches.
  add.box(-1.0f,1.65f,0.4f,0.04f,1.65f,0.04f,kKitMarketWood,kMatWood);
  add.box(-0.1f,1.65f,0.4f,0.04f,1.65f,0.04f,kKitMarketWood,kMatWood);
  // Side-entry stair, three steps rising toward the door side.
  add.box(1.55f,0.075f,0.3f,0.35f,0.075f,0.2f,kKitGroundSidewalk,kMatGround);
  add.box(1.55f,0.225f,0.1f,0.35f,0.075f,0.2f,kKitGroundSidewalk,kMatGround);
  add.box(1.55f,0.375f,-0.1f,0.35f,0.075f,0.2f,kKitGroundSidewalk,kMatGround);
  // Windows: two per upper floor, one ground-floor window, plus the
  // side-entry door on the ground floor.
  add.box(0.6f,1.65f,0.18f,0.22f,0.35f,0.02f,kKitGlassStorefront,kMatGlass);
  add.box(0.6f,2.75f,0.18f,0.22f,0.35f,0.02f,kKitGlassStorefront,kMatGlass);
  add.box(-0.9f,1.65f,0.18f,0.22f,0.35f,0.02f,kKitGlassStorefront,kMatGlass);
  add.box(-0.9f,2.75f,0.18f,0.22f,0.35f,0.02f,kKitGlassStorefront,kMatGlass);
  add.box(-0.9f,0.55f,0.18f,0.22f,0.35f,0.02f,kKitGlassStorefront,kMatGlass);
  add.box(0.6f,0.55f,0.18f,0.25f,0.55f,0.03f,kKitMarketWood,kMatWood);
  // Black shutters beside the top windows (kelley-02.jpg).
  add.box(0.25f,2.75f,0.18f,0.08f,0.35f,0.02f,kKitAwningBlack);
  add.box(0.95f,2.75f,0.18f,0.08f,0.35f,0.02f,kKitAwningBlack);
  return m;
}
// Full Kelley Square scene: peanut plus shopfronts plus the
// three-decker placed behind the north row. One combined static
// model per area, swapped into the kit slot on gate travel (see
// material_kit.h cache slot scheme). Under 3,800 triangles.
inline Model buildKelleySceneModel() {
  Model m=buildKelleyPeanutModel();
  for(const auto& p:buildKelleyShopfrontModel().parts) m.parts.push_back(p);
  for(const auto& p:transformModel(buildKelleyThreeDeckerModel(),5.5f,0,-11.08f,0).parts) m.parts.push_back(p);
  return m;
}
// Placement helpers for the draw path: the three cached models, in
// the order the renderer draws them (peanut floor first, then
// shopfronts, then the background silhouette).
inline Model buildKelleyPeanutPlaced() { return buildKelleyPeanutModel(); }
inline Model buildKelleyShopfrontPlaced() { return buildKelleyShopfrontModel(); }
inline Model buildKelleyThreeDeckerPlaced() {
  return transformModel(buildKelleyThreeDeckerModel(),5.5f,0,-11.08f,0);
}
} // namespace ramen

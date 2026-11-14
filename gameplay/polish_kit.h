// Polish kit (visual re-haul, worker w24, polish pass).
// Small high-leverage polish builders for the Market hall. Every mesh is
// generated from the mesh.h primitives (box, cylinder, cone), never loaded
// from a file, so the game stays offline-first and about 5 MB. The kit
// consumes the material kit read-only (palette, KitMaterial, transformModel,
// modelTriangleCount); it does not extend material_kit.h.
//
// Conventions:
// - Builders return a Model in world space for the position given, base at
//   y=0 unless the builder takes a centre height (lantern cap). The stall
//   builders assume the environment.h stall layout: five counters centred
//   at x = -8, -4, 0, 4, 8, z = -5, counter 3.2 wide, 1.2 deep, 1.3 high,
//   lantern box centred at (x, 3.5, -5.3).
// - No cars anywhere. Graphics only: no save-format change, no gameplay
//   change, no trigger, gate, NPC, or collision move.
// - Contract placement (03-scene-contract.md): no prop inside a radius-2
//   trigger or within 0.3 of a gate plate, and primary walking lanes keep
//   at least 2.4 units clear. polishSpotClear checks the Market trigger
//   and gate list; the freestanding bench builder is standalone on purpose
//   so the coordinator places it only where that check passes. The
//   combined Market model places nothing in a walking lane: framing,
//   slatting, brass, and lantern caps sit on or behind the stall fronts
//   at z about -5, tile seams and shadow discs are flat on the floor.
// - Contact-shadow discs are the static-model analogue of the GPU
//   contactShadow in native.cpp (dark ellipse, opacity about 0.22). A
//   ModelPart carries RGB only, no alpha, so the disc is a very dark flat
//   cylinder at ground level; it reads as a soft shadow under the prop,
//   it is not a true translucent disc.
// - Per-builder triangle budgets are stated below and asserted in
//   tests/polish_kit_tests.cpp. A box is 12 triangles, a 12-segment
//   cylinder is 48, a 12-segment cone is 24, a 6-segment cylinder is 24.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "environment.h"
#include "material_kit.h"
#include "mesh.h"
namespace ramen {
// Per-builder triangle budgets. Actual counts are in the builder comments.
inline constexpr std::size_t kPolishStallFramingBudget=120; // actual 96
inline constexpr std::size_t kPolishWoodSlatsBudget=96; // actual 84
inline constexpr std::size_t kPolishWoodSlatPanelBudget=96; // actual 84
inline constexpr std::size_t kPolishBrassTrimBudget=120; // actual 108 (Stage F: lathe rim)
inline constexpr std::size_t kPolishLanternCapBudget=110; // actual 100 (Stage F: lathe dome)
inline constexpr std::size_t kPolishTileSeamsBudget=240; // actual 228
inline constexpr std::size_t kPolishContactShadowBudget=48; // actual 48
inline constexpr std::size_t kPolishMarketStallBudget=450; // actual 436 (Stage F)
inline constexpr std::size_t kPolishMarketModelBudget=2500; // actual 2408 (Stage F)
// Palette. Brass and grout are new here; wood, steel, and lantern colours
// are the material kit palette, reused, not redefined.
inline constexpr std::array<float,3> kPolishBrass{0.78f,0.60f,0.28f};
inline constexpr std::array<float,3> kPolishBrassDark{0.60f,0.45f,0.20f};
inline constexpr std::array<float,3> kPolishGrout{0.62f,0.60f,0.56f};
inline constexpr std::array<float,3> kPolishShadow{0.07f,0.07f,0.08f};
inline constexpr std::array<float,3> kPolishWoodDark{0.30f,0.19f,0.10f};
// Brass: metal atlas tile, low roughness, high metalness. Wood slats use
// the kit wood material; grout and shadow discs are flat and matte.
inline constexpr KitMaterial kPolishMatBrass{3,0.35f,0.9f};
inline constexpr KitMaterial kPolishMatGrout{4,1.0f,0.f};
inline constexpr KitMaterial kPolishMatShadow{-1,1.0f,0.f};
// Builder inventory. The harness pattern in render_cost_tests.cpp asserts
// no builder names a vehicle; none of these does.
inline constexpr std::array<const char*,9> kPolishBuilders{{
 "buildStallFraming","buildWoodSlats","buildWoodSlatPanel","buildBrassTrim",
 "buildLanternCap","buildTileSeamPatch","buildTileSeams",
 "buildContactShadowDisc","buildMarketPolishModel"}};
// Market trigger and gate list (03-scene-contract.md section 1) used by
// polishSpotClear: Golden rematch (-5,-2), Broth Broker (5,3), Green Hill
// Park examine (2,0), smiley plaque (0,2), valentine plaque (3,2), west
// gate (-6.5,0), east gate (6.5,0). A spot is clear when it is not inside
// any radius-2 trigger and not within 0.3 of a gate plate. This checks
// triggers and gates only; lane clearance stays a placement check.
inline bool polishSpotClear(float x,float z) {
 static constexpr float triggers[5][2]={{-5.f,-2.f},{5.f,3.f},{2.f,0.f},{0.f,2.f},{3.f,2.f}};
 for(const auto& t:triggers) {
  const float dx=x-t[0], dz=z-t[1];
  if(dx*dx+dz*dz<4.f) return false;
 }
 static constexpr float gates[2][2]={{-6.5f,0.f},{6.5f,0.f}};
 for(const auto& g:gates) {
  const float dx=x-g[0], dz=z-g[1];
  if(dx*dx+dz*dz<0.09f) return false;
 }
 return true;
}
namespace polishDetail {
struct Adder {
 Model& m;
 void box(float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
 void cyl(float x,float y,float z,float r,float h,int seg,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(r,h,seg),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
 void cone(float x,float y,float z,float r,float h,int seg,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(coneMesh(r,h,seg),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
 void mesh(const Mesh& mesh,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{mesh,c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
};
} // namespace polishDetail
// Stall framing: four corner posts, a top rail on the front and back, and
// a kick plate on the front and back. 8 boxes, 96 triangles. The frame
// wraps the existing stall counter (width 3.2, depth 1.2, height 1.3) so
// the five stalls read as separate bays instead of one long counter.
inline Model buildStallFraming(float cx,float cz,float width=3.2f,float depth=1.2f) {
 Model m; polishDetail::Adder add{m};
 const float hw=width/2, hd=depth/2;
 for(float sx:{-1.f,1.f}) for(float sz:{-1.f,1.f})
  add.box(cx+sx*(hw-0.05f),0.65f,cz+sz*(hd-0.05f),0.05f,0.65f,0.05f,kPolishWoodDark,kMatWood);
 for(float sz:{-1.f,1.f}) {
  add.box(cx,1.28f,cz+sz*(hd-0.05f),hw,0.04f,0.04f,kKitMarketWood,kMatWood);
  add.box(cx,0.07f,cz+sz*(hd+0.01f),hw,0.07f,0.02f,kPolishWoodDark,kMatWood);
 }
 return m;
}
// Wood slats, bench top: five slats laid flat with a 0.04 gap between
// neighbours, on two low supports. 7 boxes, 84 triangles. Standalone:
// place only where polishSpotClear passes and the 2.4 lane stays clear.
inline Model buildWoodSlats(float cx,float cz,float width=1.6f,float depth=0.9f) {
 Model m; polishDetail::Adder add{m};
 const float step=depth/5.f;
 for(int i=0;i<5;i++) {
  const float z=cz-depth/2+step*(static_cast<float>(i)+0.5f);
  add.box(cx,0.45f,z,width/2,0.03f,step/2-0.02f,kKitMarketWood,kMatWood);
 }
 for(float sx:{-1.f,1.f})
  add.box(cx+sx*(width/2-0.1f),0.225f,cz,0.05f,0.225f,depth/2,kPolishWoodDark,kMatWood);
 return m;
}
// Wood slats, stall front panel: five horizontal slats with gaps, held by
// two vertical side rails, on the stall front face at z = cz. 7 boxes,
// 84 triangles. cy is the panel centre height.
inline Model buildWoodSlatPanel(float cx,float cy,float cz,float width=3.0f,float height=1.0f) {
 Model m; polishDetail::Adder add{m};
 for(int i=0;i<5;i++) {
  const float y=cy-height/2+0.18f+0.18f*static_cast<float>(i);
  add.box(cx,y,cz,width/2,0.07f,0.03f,kKitMarketWood,kMatWood);
 }
 for(float sx:{-1.f,1.f})
  add.box(cx+sx*(width/2-0.05f),cy,cz,0.05f,height/2,0.03f,kPolishWoodDark,kMatWood);
 return m;
}
// Brass trim for one stall counter: a counter-top edging strip along the
// front edge, two label slots on the front face, and a lantern rim under
// the stall lantern at (cx, 3.5, cz-0.3) from environment.h. 2 boxes plus
// 1 box plus 1 lathe-turned rim ring, 108 triangles (Stage F: the rim
// is a lathe ring swelling to 0.20 at the centre, inside the legacy
// cylinder envelope). Brass uses the metal atlas tile with low
// roughness and high metalness.
inline Model buildBrassTrim(float cx,float cz,float width=3.2f) {
 Model m; polishDetail::Adder add{m};
 add.box(cx,1.32f,cz+0.6f,width/2,0.03f,0.03f,kPolishBrass,kPolishMatBrass);
 for(float sx:{-1.f,1.f})
  add.box(cx+sx*width/4,0.85f,cz+0.62f,0.25f,0.06f,0.02f,kPolishBrassDark,kPolishMatBrass);
 add.mesh(transformMesh(latheMesh({{-0.015f,0.16f},{0.f,0.20f},{0.015f,0.16f}},12),cx,3.24f,cz-0.3f,0),kPolishBrass,kPolishMatBrass);
 return m;
}
// Lantern cap and suspension: a lathe-turned domed cap, a thin chain
// box above it, and a small hook cylinder at the top. 1 lathe dome
// (64) plus 1 box (12) plus 1 6-segment cylinder (24), 100 triangles
// (Stage F: the cone cap is a dome with a rounded crown, inside the
// legacy cone envelope). cy is the cap centre; the cap spans cy-0.07
// to cy+0.07, the chain reaches cy+0.44, the hook cy+0.56.
inline Model buildLanternCap(float cx,float cy,float cz) {
 Model m; polishDetail::Adder add{m};
 add.mesh(transformMesh(latheMesh({{-0.07f,0.24f},{-0.02f,0.22f},{0.03f,0.16f},{0.06f,0.08f},{0.07f,0.f}},8),cx,cy,cz,0),kPolishBrassDark,kPolishMatBrass);
 add.box(cx,cy+0.24f,cz,0.015f,0.20f,0.015f,kKitSteelBracket,kMatSteel);
 add.cyl(cx,cy+0.50f,cz,0.04f,0.12f,6,kKitSteelBracket,kMatSteel);
 return m;
}
// Procedural tile seams for a patch of the market hall floor: grout lines
// along every tile edge. A patch covers tilesX by tilesZ tiles of 2 units
// each, centred at (cx, cz). Vertical seams sit at x = cx-tilesX+2*i,
// horizontal seams at z = cz-tilesZ+2*j, so every seam lands exactly on a
// tile edge from kMarketHallTiles (tile centres are even x, odd z; edges
// are odd x, even z). Seams are 0.04 wide, 0.004 tall, top at y=0.018,
// just above the hall tiles whose top is y=0.015. Triangle count is
// 12*(tilesX+1+tilesZ+1).
inline Model buildTileSeamPatch(float cx,float cz,int tilesX,int tilesZ) {
 Model m; polishDetail::Adder add{m};
 for(int i=0;i<=tilesX;i++)
  add.box(cx-static_cast<float>(tilesX)+2.f*static_cast<float>(i),0.016f,cz,0.02f,0.002f,static_cast<float>(tilesZ),kPolishGrout,kPolishMatGrout);
 for(int j=0;j<=tilesZ;j++)
  add.box(cx,0.016f,cz-static_cast<float>(tilesZ)+2.f*static_cast<float>(j),static_cast<float>(tilesX),0.002f,0.02f,kPolishGrout,kPolishMatGrout);
 return m;
}
// Procedural tile seams for the whole market hall floor: 11 tiles wide
// (x -11 to 11) by 6 tiles deep (z -6 to 6), matching the floor in
// environment.h. 19 boxes, 228 triangles.
inline Model buildTileSeams() { return buildTileSeamPatch(0,0,11,6); }
// Soft contact-shadow disc: a very dark flat cylinder at ground level,
// centre (cx, cz), radius given. 1 12-segment cylinder, 48 triangles.
// The disc spans y 0 to 0.01, so it sits under its prop without lifting
// it and without adding collision. Colour is near black, roughness 1.
inline Model buildContactShadowDisc(float cx,float cz,float radius=0.6f) {
 Model m; polishDetail::Adder add{m};
 add.cyl(cx,0.005f,cz,radius,0.01f,12,kPolishShadow,kPolishMatShadow);
 return m;
}
// One stall, fully polished: framing, front slat panel, brass trim,
// lantern cap above the stall lantern, and a shadow disc under the stall.
// 436 triangles (Stage F: the brass rim and lantern cap sculpt; the
// framing, slats, seams, and discs stay verbatim flat trim). The slat
// panel sits on the stall front face at z+0.60; the lantern cap centre
// is 3.82, on top of the lantern box (top 3.75).
inline Model buildMarketStallPolish(float cx,float cz) {
 Model m;
 auto addModel=[&](const Model& part) {
  for(const auto& p:part.parts) m.parts.push_back(p);
 };
 addModel(buildStallFraming(cx,cz));
 addModel(buildWoodSlatPanel(cx,0.56f,cz+0.60f));
 addModel(buildBrassTrim(cx,cz));
 addModel(buildLanternCap(cx,3.82f,cz-0.3f));
 addModel(buildContactShadowDisc(cx,cz,1.0f));
 return m;
}
// Combined Market polish model: all five stalls plus the hall tile seams.
// 5*436 + 228 = 2408 triangles (Stage F; the model budget rises 2200
// to 2500 deliberately, recorded in DECISIONS.md). No bench: buildWoodSlats stays standalone
// for coordinator placement against the trigger audit. Merging this whole
// model into the hall model would pass the 2500 hall-plus-stalls target
// only if the hall itself stays under about 400 triangles, so the
// coordinator should merge it as the hall replacement or keep it as the
// one combined static model for the Market slot, not add it on top of a
// full separate hall copy.
inline Model buildMarketPolishModel() {
 Model m;
 auto addModel=[&](const Model& part) {
  for(const auto& p:part.parts) m.parts.push_back(p);
 };
 for(float x:{-8.f,-4.f,0.f,4.f,8.f}) addModel(buildMarketStallPolish(x,-5.f));
 addModel(buildTileSeams());
 return m;
}
} // namespace ramen

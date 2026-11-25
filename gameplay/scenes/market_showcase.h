// Market showcase (Operation Anime Worcester, Stage D). Sculpted
// geometry for the Worcester Public Market, through the existing
// Mesh/Model representation, following the Stage B/C pattern:
// hand-authored procedural geometry, deterministic pure builders,
// production integration with a verbatim legacy fallback, never
// blank. Every builder here is a pure function of its inputs
// (local or world space as noted, no save change, no cars).
//
// What is sculpted, and where it lands (all inside the existing
// shell/props budgets in gameplay/scenes/market_scene.h, all at
// the frozen positions the scene contract pins):
// - The Green Street doorway awning: a true curved canopy with a
//   scalloped valance and the four vegetable tabs, replacing the
//   stepped-box curve. The signature element of market-04.jpg.
// - The two red flanking awnings: curved canopies.
// - The three glazed bays: arched glass panels with an arch strip
//   following the arch, inside the existing steel frames.
// - The three ceiling lanterns: lathe-turned paper lanterns with
//   a cap, cord, and tassel, at the buildWarmLantern anchors.
// - The two planters: lathe-turned granite urns with shrub masses.
// - The roof trusses: king posts and diagonal struts (additive).
// - A scalloped valance under each stall fascia band (additive).
// - The six counter bottles: lathe-turned bottles with necks.
// Deliberately NOT sculpted here: the five stall cores (counter,
// awning, sign, lantern boxes) live in buildMarketHallModel,
// whose 684-triangle pin the render-cost harness holds; the
// stall polish (framing, slats, brass) in polish_kit.h, pinned
// at 2088; the interior dressing in market_interior.h, pinned
// part for part. Those are Stage F items with deliberate pin
// updates, not silent changes. The showcase composes around
// them: Batch C identity marks (district_look.h), walk-up
// speakers, Bellringer zones, and guarded-gate barriers are
// untouched by this header.
//
// Fallback contract: every element builder is gated by
// showcaseValid at its call site in market_scene.h. A failed
// validation uses the verbatim legacy boxes (replacements) or
// omits the element (additive dressing), so the Market can
// never render blank or worse than the legacy scene. The gate
// checks validMesh per part, finite bounds, and the per-element
// triangle budget below.
//
// Provenance: all geometry here is original, authored in code
// for this game; no copied or proprietary art. The awning and
// palette follow market-04.jpg/market-05.jpg as private-build
// references only, per the provenance note in market_scene.h.
// No lettering is rendered: sign panels stay flat colour.
//
// Cache plan (style guide section 12): no new cache slot. The
// showcase reuses the existing Market static slot (hall, slot
// 1) and counter slot (slot 0) through the existing builders,
// so the per-area facade swap decision is not needed for
// Stage D. The Market never draws as a neighbour
// (buildAreaSceneModel returns empty for Market), so the
// neighbour-rebuild multiplier in engine Finding 1 does not
// apply to this geometry: it is built once into the cached
// static model. Vertex cost is still recorded per element.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>
#include "../anime_kit.h"
#include "../material_kit.h"
#include "../mesh.h"
namespace ramen {
// Per-element triangle budgets. The shell budget
// (kMarketSceneShellBudget, 2500) and the props budget
// (kMarketScenePropsBudget, 800) still bind the integrated
// models; these caps keep any single element from eating them
// and are enforced by the market_showcase suite.
inline constexpr std::size_t kShowcaseDoorAwningBudget=180;
inline constexpr std::size_t kShowcaseFlankAwningBudget=30;
inline constexpr std::size_t kShowcaseBayArchBudget=60;
inline constexpr std::size_t kShowcaseLanternBudget=110;
inline constexpr std::size_t kShowcasePlanterBudget=120;
inline constexpr std::size_t kShowcaseTrussBudget=180;
inline constexpr std::size_t kShowcaseValanceBudget=70;
inline constexpr std::size_t kShowcaseBottleBudget=70;
// Stage F stall-core budgets. The counter box stays verbatim
// (furniture flatness is correct, and the polish slat panel
// dresses its front); the awning, sign, and lantern sculpt.
inline constexpr std::size_t kShowcaseStallAwningBudget=80;
inline constexpr std::size_t kShowcaseStallSignBudget=30;
inline constexpr std::size_t kShowcaseStallLanternBudget=90;
inline constexpr std::size_t kShowcaseLogoPlaqueBudget=12;
// --- Sculpted-geometry vocabulary (environment) ---
// A curved canopy sheet: an elliptical quarter-arc profile in the
// (z, y) plane, extruded along x. Local space: x in [-width/2,
// width/2], z in [0, depth] (0 is the wall side), y in [0, rise]
// (rise is the wall-top height, 0 is the front lip). Both faces
// are emitted (top + underside), so the sheet reads whether or
// not culling is enabled; the open ends are closed by the
// caller's side drops, as the legacy awning does. Normals follow
// the ellipse gradient, so the curve shades smoothly.
inline Mesh canopyMesh(float width,float rise,float depth,int segments) {
 Mesh m;
 if(segments<2 || width<=0.f || rise<=0.f || depth<=0.f) return m;
 const float pi=3.14159265f;
 const float hw=width/2;
 for(int i=0;i<segments;i++) {
  const float t0=(pi/2)*static_cast<float>(i)/static_cast<float>(segments);
  const float t1=(pi/2)*static_cast<float>(i+1)/static_cast<float>(segments);
  auto prof=[&](float t,float& y,float& z,float& ny,float& nz) {
   y=rise*std::cos(t); z=depth*std::sin(t);
   const float gz=std::sin(t)/depth, gy=std::cos(t)/rise;
   const float len=std::sqrt(gz*gz+gy*gy);
   nz=gz/len; ny=gy/len;
  };
  float y0=0.f,z0=0.f,ny0=0.f,nz0=0.f,y1=0.f,z1=0.f,ny1=0.f,nz1=0.f;
  prof(t0,y0,z0,ny0,nz0); prof(t1,y1,z1,ny1,nz1);
  const float v0=static_cast<float>(i)/static_cast<float>(segments);
  const float v1=static_cast<float>(i+1)/static_cast<float>(segments);
  const MeshVertex a{-hw,y0,z0,0.f,ny0,nz0,1.f,0.f,v0};
  const MeshVertex b{hw,y0,z0,0.f,ny0,nz0,1.f,1.f,v0};
  const MeshVertex c{-hw,y1,z1,0.f,ny1,nz1,1.f,0.f,v1};
  const MeshVertex d{hw,y1,z1,0.f,ny1,nz1,1.f,1.f,v1};
  m.vertices.insert(m.vertices.end(),{a,c,b,b,c,d});
  const MeshVertex a2{-hw,y0,z0,0.f,-ny0,-nz0,1.f,0.f,v0};
  const MeshVertex b2{hw,y0,z0,0.f,-ny0,-nz0,1.f,1.f,v0};
  const MeshVertex c2{-hw,y1,z1,0.f,-ny1,-nz1,1.f,0.f,v1};
  const MeshVertex d2{hw,y1,z1,0.f,-ny1,-nz1,1.f,1.f,v1};
  m.vertices.insert(m.vertices.end(),{a2,b2,c2,b2,d2,c2});
 }
 return m;
}
// A hanging strip with a scalloped bottom edge: a valance. Local
// space: x in [-width/2, width/2], top edge straight at y=0,
// bottom edge dipping to -height-drop at each scallop centre and
// rising to -height at the scallop boundaries. Front and back
// faces, depth thick. The wave is sampled, not stepped: three
// samples per scallop keep the curve smooth at the camera
// distance without spending box-per-scallop triangles.
inline Mesh scallopStripMesh(float width,float height,float drop,int scallops,int samplesPerScallop,float depth) {
 Mesh m;
 if(scallops<1 || samplesPerScallop<1 || width<=0.f || height<=0.f) return m;
 const int n=scallops*samplesPerScallop;
 const float hw=width/2, pi=3.14159265f;
 auto bottomY=[&](float x) {
  const float u=(x+hw)/width;
  return -height-drop*(0.5f-0.5f*std::cos(2.f*pi*static_cast<float>(scallops)*u));
 };
 for(int i=0;i<n;i++) {
  const float x0=-hw+width*static_cast<float>(i)/static_cast<float>(n);
  const float x1=-hw+width*static_cast<float>(i+1)/static_cast<float>(n);
  const float b0=bottomY(x0), b1=bottomY(x1);
  const float u0=static_cast<float>(i)/static_cast<float>(n), u1=static_cast<float>(i+1)/static_cast<float>(n);
  const float zf=depth/2, zb=-depth/2;
  const MeshVertex tl{x0,0.f,zf,0.f,0.f,1.f,1.f,u0,1.f};
  const MeshVertex bl{x0,b0,zf,0.f,0.f,1.f,1.f,u0,0.f};
  const MeshVertex tr{x1,0.f,zf,0.f,0.f,1.f,1.f,u1,1.f};
  const MeshVertex br{x1,b1,zf,0.f,0.f,1.f,1.f,u1,0.f};
  m.vertices.insert(m.vertices.end(),{tl,bl,tr,tr,bl,br});
  const MeshVertex tl2{x0,0.f,zb,0.f,0.f,-1.f,1.f,u0,1.f};
  const MeshVertex bl2{x0,b0,zb,0.f,0.f,-1.f,1.f,u0,0.f};
  const MeshVertex tr2{x1,0.f,zb,0.f,0.f,-1.f,1.f,u1,1.f};
  const MeshVertex br2{x1,b1,zb,0.f,0.f,-1.f,1.f,u1,0.f};
  m.vertices.insert(m.vertices.end(),{tl2,tr2,bl2,tr2,br2,bl2});
 }
 return m;
}
// A flat panel with an arched top: a rectangle plus an elliptical
// cap, in the XY plane facing +z. Local space: x in [-width/2,
// width/2], y in [0, rectHeight+archRise]. Front and back faces,
// depth thick, fan-triangulated from the panel centre (the shape
// is convex, so the fan is exact).
inline Mesh archPanelMesh(float width,float rectHeight,float archRise,int segments,float depth) {
 Mesh m;
 if(segments<2 || width<=0.f || rectHeight<=0.f || archRise<=0.f) return m;
 const float hw=width/2, pi=3.14159265f;
 const float totalH=rectHeight+archRise;
 std::vector<std::array<float,2>> per;
 per.push_back({-hw,0.f});
 per.push_back({hw,0.f});
 per.push_back({hw,rectHeight});
 for(int k=1;k<=segments;k++) {
  const float phi=pi*static_cast<float>(k)/static_cast<float>(segments);
  per.push_back({hw*std::cos(phi),rectHeight+archRise*std::sin(phi)});
 }
 const float cx=0.f, cy=rectHeight/2;
 auto mk=[&](float x,float y,float z,float nz) {
  return MeshVertex{x,y,z,0.f,0.f,nz,1.f,(x+hw)/width,y/totalH};
 };
 const std::size_t n=per.size();
 for(std::size_t i=0;i<n;i++) {
  const auto& a=per[i];
  const auto& b=per[(i+1)%n];
  m.vertices.insert(m.vertices.end(),{mk(cx,cy,depth/2,1.f),mk(a[0],a[1],depth/2,1.f),mk(b[0],b[1],depth/2,1.f)});
  m.vertices.insert(m.vertices.end(),{mk(cx,cy,-depth/2,-1.f),mk(b[0],b[1],-depth/2,-1.f),mk(a[0],a[1],-depth/2,-1.f)});
 }
 return m;
}
// --- Fallback validation ---
// The gate every sculpted element passes before it reaches the
// renderer: every part a valid mesh, finite bounds, inside its
// triangle budget. A failed validation falls back to the legacy
// boxes (replacements) or omits the element (additive dressing),
// so the Market can never render blank.
inline bool showcaseValid(const Model& m,std::size_t maxTris) {
 if(m.parts.empty()) return false;
 if(modelTriangleCount(m)>maxTris) return false;
 if(!modelPartsValid(m)) return false;
 const auto b=modelBounds(m);
 if(!std::isfinite(b.minX) || !std::isfinite(b.maxX) || !std::isfinite(b.minY) || !std::isfinite(b.maxY) || !std::isfinite(b.minZ) || !std::isfinite(b.maxZ)) return false;
 return true;
}
// --- Sculpted elements (world space unless noted) ---
// The Green Street doorway awning: curved yellow canopy, side
// drops, scalloped valance, four vegetable tabs. Same doorway,
// same footprint as the legacy stepped boxes it replaces:
// canopy wall top (2.80, -5.65) to front lip (2.45, -5.05),
// valance hanging to 2.27, tabs appliqued on the valance front.
// 8 parts, 160 triangles.
inline Model buildShowcaseDoorAwning() {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(canopyMesh(1.8f,0.35f,0.6f,6),6.f,2.45f,-11.13f,0),kKitMarketYellow[0],kKitMarketYellow[1],kKitMarketYellow[2]);
 add.box(5.15f,2.45f,-11.03f,0.15f,0.2f,0.35f,kKitMarketYellow); // side drops, as legacy
 add.box(6.85f,2.45f,-11.03f,0.15f,0.2f,0.35f,kKitMarketYellow);
 add.mesh(transformMesh(scallopStripMesh(1.8f,0.10f,0.08f,4,4,0.02f),6.f,2.45f,-10.52f,0),kKitMarketYellow[0],kKitMarketYellow[1],kKitMarketYellow[2]);
 const std::array<std::array<float,3>,4> tabs{{
  {{0.95f,0.55f,0.15f}},{{0.35f,0.60f,0.25f}},{{0.45f,0.30f,0.55f}},{{0.85f,0.25f,0.15f}}}};
 const std::array<float,4> tabX{{5.4f,5.8f,6.2f,6.6f}};
 for(int i=0;i<4;i++) {
  const auto& c=tabs[static_cast<std::size_t>(i)];
  add.box(tabX[static_cast<std::size_t>(i)],2.36f,-10.495f,0.12f,0.1f,0.02f,c); // carrot, pepper, eggplant, tomato
 }
 return m;
}
// One red flanking awning: a curved canopy over a glazed bay, no
// valance, no tabs. Same position and extent as the legacy slab.
// 1 part, 20 triangles.
inline Model buildShowcaseFlankAwning(float x) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(canopyMesh(1.7f,0.2f,0.6f,5),x,3.15f,-11.23f,0),kKitMarketRedAwning[0],kKitMarketRedAwning[1],kKitMarketRedAwning[2]);
 return m;
}
// One glazed bay, sculpted: arched glass panel recessed in the
// existing steel frame, plus an arch strip following the arch,
// proud of the frame front. The frame and mullion boxes stay in
// the scene builder. 2 parts, 38 triangles.
inline Model buildShowcaseBayArch(float bx) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(archPanelMesh(1.4f,2.25f,0.4f,6,0.04f),bx,0.4f,-10.78f,0),kKitGlassStorefront[0],kKitGlassStorefront[1],kKitGlassStorefront[2],kMatGlass);
 const float pi=3.14159265f;
 add.mesh(arcStripMesh(bx,2.65f,-10.54f,0.7f,0.4f,0.f,pi,5,0.08f,0.03f),kKitSteelSash[0],kKitSteelSash[1],kKitSteelSash[2],kMatSteel);
 return m;
}
// A hanging paper lantern: lathe-turned body with pole ends, cap,
// cord, and a red tassel. Local space, the same anchor as
// buildWarmLantern (body about 0.5..0.9, cord reaching 1.05, so
// it hangs from the truss line when placed at the w07 height).
// The bright flat body is the emissive look the style guide
// allows until a later stage implements the emissive convention:
// no fake bloom. 4 parts, 96 triangles.
inline Model buildShowcaseLantern() {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(latheMesh({{0.50f,0.f},{0.54f,0.10f},{0.66f,0.16f},{0.76f,0.16f},{0.86f,0.10f},{0.90f,0.f}},6),kKitLanternWarm[0],kKitLanternWarm[1],kKitLanternWarm[2]);
 add.mesh(transformMesh(coneMesh(0.10f,0.10f,6),0.f,0.93f,0.f,0),kKitSteelBracket[0],kKitSteelBracket[1],kKitSteelBracket[2],kMatSteel);
 add.box(0.f,1.0f,0.f,0.01f,0.05f,0.01f,kKitSteelBracket,kMatSteel); // cord
 add.mesh(latheMesh({{0.30f,0.f},{0.34f,0.035f},{0.44f,0.04f},{0.48f,0.02f},{0.50f,0.f}},4),kKitMarketRedAwning[0],kKitMarketRedAwning[1],kKitMarketRedAwning[2]);
 return m;
}
// A planter: lathe-turned granite urn, the legacy cone shrub, and
// a small offset shrub mass. Same centres and footprint radius
// (0.31 worst) as the legacy planters, inside the listed 0.45.
// 3 parts, 108 triangles.
inline Model buildShowcasePlanter(float x,float z) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(latheMesh({{0.f,0.20f},{0.10f,0.28f},{0.26f,0.30f},{0.40f,0.24f},{0.48f,0.28f}},6),x,0.f,z,0),kKitGraniteCurb[0],kKitGraniteCurb[1],kKitGraniteCurb[2],kMatStone);
 add.mesh(transformMesh(coneMesh(0.28f,0.5f,6),x,0.75f,z,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 add.mesh(transformMesh(ellipsoidMesh(0.16f,0.14f,0.16f,3,4),x+0.15f,0.85f,z+0.08f,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage);
 return m;
}
// Roof truss dressing (additive): a king post under each cross
// beam plus diagonal struts from the post foot to the beam. The
// centre beam skips its -z diagonal: the centre lantern hangs
// through that diagonal's line, and the lantern occludes the gap
// from the camera. 14 parts, 168 triangles.
inline Model buildShowcaseTrussDressing() {
 Model m;
 kitDetail::Adder add{m};
 for(float tx:{-8.f,-4.f,0.f,4.f,8.f}) {
  add.box(tx,4.05f,0.f,0.06f,0.25f,0.06f,kKitSteelBracket,kMatSteel); // king post
  for(float sz:{-1.f,1.f}) {
   if(tx==0.f && sz<0.f) continue;
   add.mesh(transformMesh(rotateMeshX(boxMesh(0.05f,0.675f,0.05f),sz*1.19f),tx,4.05f,sz*0.625f,0),kKitSteelBracket[0],kKitSteelBracket[1],kKitSteelBracket[2],kMatSteel);
  }
 }
 return m;
}
// A scalloped valance hanging under one stall fascia band, proud
// of the slat panel front (-4.37) and of the fascia front
// (-4.35). Same stall colour as the fascia band above it.
// 1 part, 64 triangles.
inline Model buildShowcaseStallValance(float x,const std::array<float,3>& colour) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(scallopStripMesh(3.2f,0.16f,0.10f,4,4,0.02f),x,0.56f,-9.81f,0),colour[0],colour[1],colour[2]);
 return m;
}
// A counter bottle: lathe-turned body, shoulder, neck, and lip.
// Base at (x, y, z); same footprint and height as the legacy
// cylinder it replaces. 1 part, 60 triangles.
inline Model buildShowcaseBottle(float x,float y,float z,const std::array<float,3>& colour) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(latheMesh({{0.f,0.065f},{0.10f,0.075f},{0.17f,0.05f},{0.24f,0.028f},{0.28f,0.034f}},6),x,y,z,0),colour[0],colour[1],colour[2],kMatGlass);
 return m;
}
// --- Stage F: sculpted stall cores (environment.h) ---
// One stall awning: a curved canopy in the legacy gold, inside
// the legacy slab envelope (y 1.27..1.43, z -5.7..-4.3), plus a
// scalloped valance hanging from the front lip, clear of the
// counter face and the Stage D fascia valance below. Flat
// materials: the hall model stays untextured. 2 parts, 68
// triangles (canopy 20, valance 48).
inline Model buildShowcaseStallAwning(float x) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(canopyMesh(3.4f,0.16f,1.4f,5),x,1.27f,-11.18f,0),0.8f,0.62f,0.35f);
 add.mesh(transformMesh(scallopStripMesh(3.4f,0.08f,0.05f,4,3,0.02f),x,1.27f,-9.8f,0),0.8f,0.62f,0.35f);
 return m;
}
// One stall sign: an arched-top panel in the legacy red, inside
// the legacy sign envelope (y 2.3..2.9, z -5.52..-5.28). No
// lettering is rendered: the panel stays flat colour. 1 part,
// 18 triangles.
inline Model buildShowcaseStallSign(float x) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(archPanelMesh(3.0f,0.45f,0.15f,6,0.24f),x,2.3f,-10.88f,0),0.55f,0.12f,0.1f);
 return m;
}
// The Kuru Kuru logo plaque: a square plaque on the CENTER stall sign
// only, carrying the real Kuru Kuru logo texture (slot
// kLogoTextureSlot, GL_TEXTURE2) on a white base so the logo shows
// true colours. The plaque is a thin box, 0.58 x 0.58, centred on the
// sign front (sign envelope y 2.3..2.9, front z -5.28): its front face
// sits at z -5.26, just proud of the sign, its back embedded in the
// panel. 0.58 is the largest square strictly inside the arched panel
// silhouette (the arch chord clears the plaque's top corners); the
// sign envelope, not the texture, caps this plaque's size, so the
// Market-front plaque below carries the large read. The sign panel
// itself stays flat red and untextured (a 5:1 panel would stretch
// the square logo); the other four stalls get no plaque. If the
// logo texture never uploads, the shader fallback renders this part
// in the exact legacy sign red (0.55, 0.12, 0.10), so the plaque
// vanishes into the sign instead of showing a white square. UV
// orientation is probe-verified (kk-probe-log.txt): boxMesh +z UVs
// are unmirrored and the Java pack flips rows for GL order.
// 1 part, 12 triangles.
inline Model buildKuruKuruLogoPlaque() {
 Model m;
 kitDetail::Adder add{m};
 add.box(0.f,2.6f,-10.755f,0.29f,0.29f,0.015f,std::array<float,3>{1.f,1.f,1.f},kMatLogo);
 return m;
}
// The Kuru Kuru Market-front plaque: the same logo, large, above the
// entrance doorway on the Green Street face (the north wall IS the
// Market front: market_scene.h). A square plaque, 0.95 x 0.95,
// centred on the doorway axis (x 6) at y 3.33, its front face at
// z -11.21, just proud of the brick panel face (z -11.23), its back
// embedded in the panel. The site is the only large clear square on
// the face: it clears the door awning top (y 2.80) below, the
// clerestory rail (y 3.86) above, and the neighbouring stall signs
// (edges x 5.5 and 6.5) on both sides, and no stall lantern hangs
// at x 6. Same texture, same slot, same white base, same
// probe-verified UV orientation as the stall plaque; if the logo
// texture never uploads, the shader fallback renders this part in
// the exact legacy sign red, which reads on the tan brick as a flat
// red sign panel in the Market's red awning/sign palette. Square
// aspect is kept (no distortion); the oblique projection's uniform
// 0.8 vertical compression applies to the whole scene alike.
// 1 part, 12 triangles. Gated by showcaseValid at its call site in
// buildMarketSceneModel, like the stall plaque: omission is the
// fallback, so a failed gate leaves the brick face bare.
inline Model buildKuruKuruFrontPlaque() {
 Model m;
 kitDetail::Adder add{m};
 add.box(6.f,3.33f,-11.225f,0.475f,0.475f,0.015f,std::array<float,3>{1.f,1.f,1.f},kMatLogo);
 return m;
}
// One stall lantern: a lathe-turned lantern in the legacy warm
// colour, inside the legacy lantern-box envelope (y 3.25..3.75,
// radius 0.16). The brass rim below (3.24) and the polish
// lantern cap above (3.75) still meet it exactly. 1 part, 48
// triangles.
inline Model buildShowcaseStallLantern(float x) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(latheMesh({{3.25f,0.f},{3.30f,0.10f},{3.42f,0.16f},{3.58f,0.16f},{3.70f,0.10f},{3.75f,0.f}},6),x,0.f,-10.78f,0),1.f,0.72f,0.3f);
 return m;
}
} // namespace ramen

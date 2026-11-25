// Street furniture and signage kit (Sprint B, visual re-haul, worker w19).
// Reusable builders for lanterns, awnings, signs, benches, planters,
// crosswalk strips, bollards, and utility pole bases. Graphics only: no
// save-format change, no gameplay change, no cars anywhere (canon).
//
// Conventions (same as gameplay/material_kit.h, consumed read-only):
// - Every builder returns a Model in LOCAL space, base at y=0, front
//   toward +z. Place a builder with ramen::transformModel (translate,
//   rotate about Y, optional scale). Repeats are instanced by calling the
//   same builder again with a different colour, scale, or placement; the
//   builders are deterministic, so a repeat never changes after a save
//   restore or an LOD churn.
// - Colours and materials come from the material kit palette only
//   (kKit* constants, KitMaterial). This file adds no new palette and no
//   new material; it does not extend material_kit.h.
// - Sign lettering is invented only: lettering is abstract pale bars, never
//   rendered text, never copied trademarked wording, never a real shop
//   name, never a year. The neon palette is a colour reference only.
// - Pink granite is reserved for the Burnside Fountain basin only
//   (03-scene-contract.md). No builder in this file emits it.
//
// Provenance (reference pack, ~/workspace/ramen-time-visual-rehaul/
// reference/manifest.md and areas.md; record kept here per the task):
// - Lantern warm glow: the market hall lantern boxes in
//   gameplay/environment.h; warm core colour from the kit palette.
// - Market awning, yellow: market-04.jpg,
//   https://stirmgroup.com/worcester-public-market-thrives-four-years-after-riding-out-pandemic-opening/
//   (Web photo, no CC license, private-build use per Boss direction).
//   Red flanking awnings and gray planters: same source, plus
//   market-05.jpg, https://www.commonmoves.com/hopkinton/mia-fisher/cid-1106987/ma/160-green-street-tg1-worcester-01604/pid-385370863
// - Shopfront awning, black: kelley-02.jpg (CHEF EMPANADA black awning),
//   https://commons.wikimedia.org/wiki/File:Kelley_Square,_Worcester,_September_2024.jpg
//   (CC BY-SA 4.0).
// - Blade and wall signs, painted wall-sign character: kelley-02.jpg
//   (painted KELLEY SQ. PIZZA wall sign, same URL as above). Neon trim
//   palette: southbridge-03.jpg and southbridge-04.jpg,
//   https://blog.bluefintechnologypartners.com/tag/worcester and
//   https://fineartamerica.com/featured/coney-island-hot-dogs-peter-bates.html
//   (Web photos, no CC license, private-build use per Boss direction).
//   Lettering is invented; no wording or graphics are copied from them.
// - Bench and planter: gray planters at the market entrance
//   (market-04.jpg, market-05.jpg); granite median walls with grasses
//   (kelley-02.jpg).
// - Crosswalk strips and tactile edges: kelley-02.jpg (red brick paver
//   crosswalk, yellow tactile strip, same URL as above).
// - Bollards: yellow bollards at the market entrance (market-05.jpg);
//   bollards listed in 03-scene-contract.md section 8 (Southbridge).
// - Utility pole bases: 03-scene-contract.md section 8 WRS_GROUND_A
//   (utility pole bases) and section 2 WRS_GROUND_A (utility lids).
// - Diner awning stripes (not built here, palette reference only):
//   southbridge-02.jpg,
//   https://commons.wikimedia.org/wiki/File:Miss_worcester.jpg (CC BY-SA 3.0).
//
// Per-prop triangle budgets (static cached geometry; box = 12 triangles,
// cylinder = 4 per segment, cone = 2 per segment, sphere = 2 per
// lat/lon quad). Budgets are stated here and asserted in
// tests/street_kit_tests.cpp. A scene stream that repeats a prop pays the
// per-prop cost once per placed copy in the combined static model.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include "material_kit.h"
namespace ramen {
// --- Per-prop triangle budgets ---
inline constexpr std::size_t kStreetPostLanternBudget=120;
inline constexpr std::size_t kStreetHangingLanternBudget=84;
inline constexpr std::size_t kStreetMarketAwningBudget=84;
inline constexpr std::size_t kStreetShopfrontAwningBudget=96;
inline constexpr std::size_t kStreetBladeSignBudget=120;
inline constexpr std::size_t kStreetBladeSignTallBudget=144;
inline constexpr std::size_t kStreetWallSignBudget=84;
inline constexpr std::size_t kStreetBenchBudget=96;
inline constexpr std::size_t kStreetPlanterBudget=120;
inline constexpr std::size_t kStreetCrosswalkStripBudget=24;
inline constexpr std::size_t kStreetCrosswalkBudget=96;
inline constexpr std::size_t kStreetBollardBudget=72;
inline constexpr std::size_t kStreetUtilityPoleBaseBudget=120;
inline constexpr std::size_t kStreetKitDemoBudget=1100;
// --- Placement rules (03-scene-contract.md, global rules) ---
inline constexpr float kStreetTriggerRadius=2.0f;
inline constexpr float kStreetGateClearance=0.3f;
inline constexpr float kStreetWalkHalfX=7.0f;
inline constexpr float kStreetWalkHalfZ=9.28f;
inline constexpr float kStreetPrimaryLaneHalfWidth=1.2f; // 2.4 unit lane, centred on z=0
inline constexpr float kStreetFacadeMinOut=9.28f; // facades sit outside walk bounds

// --- Lanterns ---
// Freestanding post lantern: concrete base, steel post, side arm, warm
// core in a dark housing, cone cap, finial. 108 triangles. Total height
// about 2.66. Place at a walk edge, never in the primary lane.
inline Model buildPostLantern() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.1f,0,0.18f,0.1f,0.18f,kKitSteelBracket,kMatSteel); // base
 add.mesh(transformMesh(cylinderMesh(0.05f,2.2f,8),0,1.2f,0,0),kKitSteelSash[0],kKitSteelSash[1],kKitSteelSash[2],kMatSteel); // post
 add.box(0.2f,2.3f,0,0.25f,0.04f,0.04f,kKitSteelBracket,kMatSteel); // arm
 add.box(0.4f,2.15f,0,0.16f,0.2f,0.16f,kKitSignBacking); // housing
 add.box(0.4f,2.15f,0,0.11f,0.14f,0.11f,kKitLanternWarm); // warm core
 add.mesh(transformMesh(coneMesh(0.2f,0.25f,8),0.4f,2.45f,0,0),kKitSignBacking[0],kKitSignBacking[1],kKitSignBacking[2]); // cap
 add.box(0.4f,2.62f,0,0.04f,0.04f,0.04f,kKitSteelBracket,kMatSteel); // finial
 return m;
}
// Hanging lantern: wall bracket, drop line, warm core in a dark housing,
// cone cap, finial. 72 triangles. Origin is the bottom of the housing;
// the bracket top is at y=0.95, so place it at y about 1.8 against a
// facade and it hangs clear of the walk. No post, no base.
inline Model buildHangingLantern() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.9f,-0.1f,0.05f,0.05f,0.5f,kKitSteelBracket,kMatSteel); // bracket arm
 add.box(0,0.7f,0.25f,0.015f,0.2f,0.015f,kKitSteelBracket,kMatSteel); // drop line
 add.box(0,0.45f,0.25f,0.16f,0.2f,0.16f,kKitSignBacking); // housing
 add.box(0,0.45f,0.25f,0.11f,0.14f,0.11f,kKitLanternWarm); // warm core
 add.mesh(transformMesh(coneMesh(0.2f,0.2f,6),0,0.72f,0.25f,0),kKitSignBacking[0],kKitSignBacking[1],kKitSignBacking[2]); // cap
 add.box(0,0.2f,0.25f,0.04f,0.04f,0.04f,kKitSteelBracket,kMatSteel); // finial
 return m;
}
// Generic lantern entry point for instanced repeats: same builder, varied
// by kind, scale, and placement via transformModel at the call site.
enum class StreetLanternKind { Post, Hanging };
inline Model buildStreetLantern(StreetLanternKind kind) {
 return kind==StreetLanternKind::Post ? buildPostLantern() : buildHangingLantern();
}

// --- Awnings ---
// Market awning: flat yellow canopy, three-piece scalloped valance, two
// brackets. 72 triangles. Width runs along x. Default canopy is Market
// yellow (market-04.jpg); pass kKitMarketRedAwning for a flanking
// storefront, kKitAwningBlack for a Kelley shopfront.
inline Model buildMarketAwning(float width=3.0f,const std::array<float,3>& canopy=kKitMarketYellow) {
 Model m; kitDetail::Adder add{m};
 const float w=std::max(0.6f,width);
 add.box(0,0,0.25f,w/2,0.05f,0.5f,canopy); // canopy
 for(int i=0;i<3;i++) {
  const float x=-w/3+static_cast<float>(i)*w/3;
  add.box(x,-0.12f,0.72f,w/6-0.02f,0.07f,0.02f,canopy); // scalloped valance
 }
 add.box(-w/2+0.15f,-0.15f,0.1f,0.05f,0.15f,0.05f,kKitSteelBracket,kMatSteel); // brackets
 add.box(w/2-0.15f,-0.15f,0.1f,0.05f,0.15f,0.05f,kKitSteelBracket,kMatSteel);
 return m;
}
// Shopfront awning: stepped two-box sloped canopy, long valance, two
// brackets, two side cheeks. 84 triangles. The stepped canopy reads as a
// slope from the fixed oblique camera without any X rotation, which the
// kit does not have. Default canopy is black (kelley-02.jpg).
inline Model buildShopfrontAwning(float width=2.5f,const std::array<float,3>& canopy=kKitAwningBlack) {
 Model m; kitDetail::Adder add{m};
 const float w=std::max(0.6f,width);
 add.box(0,0.08f,0.1f,w/2,0.05f,0.35f,canopy); // upper canopy step
 add.box(0,-0.08f,0.35f,w/2,0.05f,0.35f,canopy); // lower canopy step
 add.box(0,-0.2f,0.68f,w/2,0.07f,0.02f,canopy); // valance
 add.box(-w/2+0.15f,-0.15f,0.1f,0.05f,0.15f,0.05f,kKitSteelBracket,kMatSteel); // brackets
 add.box(w/2-0.15f,-0.15f,0.1f,0.05f,0.15f,0.05f,kKitSteelBracket,kMatSteel);
 add.box(-w/2,-0.05f,0.3f,0.03f,0.15f,0.3f,canopy); // side cheeks
 add.box(w/2,-0.05f,0.3f,0.03f,0.15f,0.3f,canopy);
 return m;
}

// --- Signs (invented lettering only: abstract pale bars, no text) ---
// Projecting blade sign: dark backing, top and bottom trim, two abstract
// lettering bars per face, bracket arm and diagonal. 108 triangles. The
// panel is thin in x and wide in z, so its faces point along the street
// (visible from either walking direction). Mount at a facade, bracket
// toward the wall (negative z in local space).
inline Model buildStreetBladeSign() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.9f,0,0.05f,0.38f,0.25f,kKitSignBacking); // backing
 add.box(0,1.28f,0,0.06f,0.04f,0.27f,kKitSignNeon); // trim, warm neon-look
 add.box(0,0.52f,0,0.06f,0.04f,0.27f,kKitSignNeon);
 for(float sx:{-1.f,1.f}) for(float y:{0.8f,1.0f})
  add.box(sx*0.06f,y,0,0.01f,0.03f,0.18f,kKitHistoryPanel); // invented lettering bars
 add.box(0,1.32f,-0.15f,0.04f,0.04f,0.35f,kKitSteelBracket,kMatSteel); // bracket arm
 add.box(0,1.15f,-0.3f,0.03f,0.03f,0.3f,kKitSteelBracket,kMatSteel); // diagonal
 return m;
}
// Tall blade sign variant: taller backing, three lettering bars per face.
// 132 triangles. Differs from buildStreetBladeSign in height, bar count, and
// triangle count; it is not the same model rescaled.
inline Model buildStreetBladeSignTall() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.95f,0,0.05f,0.55f,0.25f,kKitSignBacking); // backing
 add.box(0,1.5f,0,0.06f,0.04f,0.27f,kKitSignNeon); // trim
 add.box(0,0.4f,0,0.06f,0.04f,0.27f,kKitSignNeon);
 for(float sx:{-1.f,1.f}) for(float y:{0.65f,0.9f,1.15f})
  add.box(sx*0.06f,y,0,0.01f,0.03f,0.18f,kKitHistoryPanel); // invented lettering bars
 add.box(0,1.54f,-0.15f,0.04f,0.04f,0.35f,kKitSteelBracket,kMatSteel); // bracket arm
 add.box(0,1.35f,-0.3f,0.03f,0.03f,0.3f,kKitSteelBracket,kMatSteel); // diagonal
 return m;
}
// Wall sign: flat fascia panel on a facade, border trim top and bottom,
// three abstract lettering bars on the front face. 72 triangles. Width
// runs along x. Default backing is dark fascia; pass a colour to vary a
// storefront (for example kKitSignBlade for a red fascia).
inline Model buildWallSign(float width=2.0f,const std::array<float,3>& backing=kKitSignFascia) {
 Model m; kitDetail::Adder add{m};
 const float w=std::max(0.6f,width);
 add.box(0,0.5f,0,w/2,0.5f,0.04f,backing); // fascia panel
 add.box(0,0.96f,0.05f,w/2,0.04f,0.02f,kKitSignNeon); // border trim
 add.box(0,0.04f,0.05f,w/2,0.04f,0.02f,kKitSignNeon);
 for(float y:{0.35f,0.5f,0.65f})
  add.box(0,y,0.05f,w/2-0.2f,0.03f,0.01f,kKitHistoryPanel); // invented lettering bars
 return m;
}

// --- Benches ---
enum class StreetBenchStyle { WithBack, Backless };
// Bench: wood seat, two steel leg frames, two armrests, and (WithBack)
// a back panel plus top rail. 84 triangles with back, 60 without.
// Seat height 0.45, seat depth 0.7, width 1.8.
inline Model buildBench(StreetBenchStyle style=StreetBenchStyle::WithBack) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.45f,0,0.9f,0.06f,0.35f,kKitMarketWood,kMatWood); // seat
 add.box(-0.75f,0.22f,0,0.06f,0.22f,0.3f,kKitSteelBracket,kMatSteel); // leg frames
 add.box(0.75f,0.22f,0,0.06f,0.22f,0.3f,kKitSteelBracket,kMatSteel);
 add.box(-0.88f,0.7f,0,0.04f,0.04f,0.35f,kKitSteelBracket,kMatSteel); // armrests
 add.box(0.88f,0.7f,0,0.04f,0.04f,0.35f,kKitSteelBracket,kMatSteel);
 if(style==StreetBenchStyle::WithBack) {
  add.box(0,0.85f,-0.32f,0.9f,0.35f,0.05f,kKitMarketWood,kMatWood); // back panel
  add.box(0,1.18f,-0.32f,0.9f,0.04f,0.06f,kKitMarketWood,kMatWood); // top rail
 }
 return m;
}

// --- Planters ---
// Street planter box: granite box, stone rim, soil, three clipped shrubs
// (low-segment spheres). 108 triangles. Length runs along x. Distinct
// from the kit low wall planter (longer, taller, soil at grade) and the
// tree planter (no trunk, no tall canopy).
inline Model buildPlanter(float length=1.6f) {
 Model m; kitDetail::Adder add{m};
 const float l=std::max(0.6f,length);
 add.box(0,0.25f,0,l/2,0.25f,0.3f,kKitGraniteCurb,kMatStone); // planter box
 add.box(0,0.52f,0,l/2,0.03f,0.32f,kKitCivicStone,kMatStone); // rim
 add.box(0,0.5f,0,l/2-0.08f,0.03f,0.24f,kKitTreeSoil); // soil
 for(float x:{-0.25f,0.f,0.25f})
  add.mesh(transformMesh(sphereMesh(0.22f,3,4),x*l*0.5f,0.72f,0,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage); // shrubs
 return m;
}

// --- Crosswalks ---
// One crosswalk strip: a single pale transverse bar, flat on the ground.
// 12 triangles. Length runs along x.
inline Model buildCrosswalkStrip(float length=1.0f) {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.02f,0,std::max(0.2f,length)/2,0.02f,0.3f,kKitHistoryPanel,kMatGround);
 return m;
}
// Full crosswalk: stripes transverse bars along x plus a yellow tactile
// edge bar at each end (kelley-02.jpg). 12 triangles per stripe plus 24
// for the two tactile edges; 5 stripes is 84 triangles, 6 stripes is 96.
// Flat (0.05 tall at most), like the kit paver crosswalk, so it is ground
// dressing and never blocks a walk lane by height.
inline Model buildCrosswalk(float length=3.0f,int stripes=5) {
 Model m; kitDetail::Adder add{m};
 const float l=std::max(1.0f,length);
 const int n=std::max(1,std::min(6,stripes));
 for(int i=0;i<n;i++) {
  const float x=-l/2+(static_cast<float>(i)+0.5f)*l/static_cast<float>(n);
  add.box(x,0.02f,0,0.18f,0.02f,0.5f,kKitHistoryPanel,kMatGround); // stripe
 }
 add.box(-l/2+0.15f,0.045f,0,0.15f,0.005f,0.5f,kKitTactileYellow,kMatGround); // tactile edges
 add.box(l/2-0.15f,0.045f,0,0.15f,0.005f,0.5f,kKitTactileYellow,kMatGround);
 return m;
}

// --- Bollards ---
// One bollard: square base, steel body, yellow reflective band, cone cap.
// 60 triangles. Height about 0.82.
inline Model buildBollard() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.05f,0,0.14f,0.05f,0.14f,kKitSteelGrate,kMatSteel); // base
 add.mesh(transformMesh(cylinderMesh(0.09f,0.6f,6),0,0.4f,0,0),kKitSteelBracket[0],kKitSteelBracket[1],kKitSteelBracket[2],kMatSteel); // body
 add.box(0,0.55f,0,0.1f,0.04f,0.1f,kKitSafetyYellow); // reflective band
 add.mesh(transformMesh(coneMesh(0.1f,0.12f,6),0,0.76f,0,0),kKitSteelSash[0],kKitSteelSash[1],kKitSteelSash[2],kMatSteel); // cap
 return m;
}
// A row of bollards: the same builder repeated with spacing along x, for
// instanced repeats. Count is clamped to 1..6. Cost is count * 60.
inline Model buildBollardRow(int count=4,float spacing=0.9f) {
 Model m;
 const int n=std::max(1,std::min(6,count));
 const float s=std::max(0.4f,spacing);
 for(int i=0;i<n;i++) {
  const float x=(static_cast<float>(i)-static_cast<float>(n-1)/2)*s;
  for(const auto& p:transformModel(buildBollard(),x,0,0,0).parts) m.parts.push_back(p);
 }
 return m;
}

// --- Utility pole bases ---
// Utility pole base: concrete base, steel base plate, wood pole stub to
// 1.55, conduit, crossarm, two glass insulators. 104 triangles. This is
// the base and lower pole only, not a full pole, so it never occludes the
// HUD or a boss telegraph from the fixed oblique camera.
inline Model buildUtilityPoleBase() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.15f,0,0.3f,0.15f,0.3f,kKitGroundSidewalk,kMatGround); // concrete base
 add.box(0,0.32f,0,0.2f,0.02f,0.2f,kKitSteelGrate,kMatSteel); // base plate
 add.mesh(transformMesh(cylinderMesh(0.09f,1.2f,8),0,0.95f,0,0),kKitTreeTrunk[0],kKitTreeTrunk[1],kKitTreeTrunk[2],kMatWood); // pole stub
 add.box(0.12f,0.7f,0,0.04f,0.5f,0.04f,kKitIndustryConduit); // conduit
 add.box(0,1.5f,0,0.45f,0.05f,0.05f,kKitTreeTrunk,kMatWood); // crossarm
 add.box(-0.35f,1.58f,0,0.05f,0.06f,0.05f,kKitGlassStorefront,kMatGlass); // insulators
 add.box(0.35f,1.58f,0,0.05f,0.06f,0.05f,kKitGlassStorefront,kMatGlass);
 return m;
}

// One of every street prop, for the budget and validity check. 956
// triangles (see tests/street_kit_tests.cpp for the exact count).
inline Model buildStreetKitDemo() {
 Model m;
 auto addModel=[&](const Model& part) {
  for(const auto& p:part.parts) m.parts.push_back(p);
 };
 addModel(buildPostLantern());
 addModel(buildHangingLantern());
 addModel(buildMarketAwning(3.0f));
 addModel(buildShopfrontAwning(2.5f));
 addModel(buildStreetBladeSign());
 addModel(buildWallSign(2.0f));
 addModel(buildBench(StreetBenchStyle::WithBack));
 addModel(buildPlanter(1.6f));
 addModel(buildCrosswalk(3.0f,5));
 addModel(buildBollard());
 addModel(buildUtilityPoleBase());
 return m;
}

// --- Placement validation (03-scene-contract.md, global rules) ---
// A clearance point is a trigger (radius 2.0) or a gate plate (radius
// 0.3). A prop clears a point when the centre distance exceeds the point
// radius plus the prop radius. Scene streams pass the area trigger and
// gate coordinates from world.h; this header does not hardcode any area
// trigger list, so it cannot drift from world.h.
struct StreetClearancePoint { float x; float z; float radius; };
inline float streetDistance(float ax,float az,float bx,float bz) {
 const float dx=ax-bx, dz=az-bz;
 return std::sqrt(dx*dx+dz*dz);
}
inline bool streetClearsPoint(float px,float pz,float propRadius,const StreetClearancePoint& point) {
 return streetDistance(px,pz,point.x,point.z)>point.radius+propRadius;
}
inline bool streetClearsPoints(float px,float pz,float propRadius,const StreetClearancePoint* points,std::size_t count) {
 if(points==nullptr) return count==0;
 for(std::size_t i=0;i<count;i++) if(!streetClearsPoint(px,pz,propRadius,points[i])) return false;
 return true;
}
// The primary walking lane is 2.4 units wide, centred on z=0. A prop
// keeps it clear when its z interval does not enter [-1.2, 1.2].
inline bool streetKeepsPrimaryLaneClear(float z,float halfDepth) {
 return (z+halfDepth<=-kStreetPrimaryLaneHalfWidth)||(z-halfDepth>=kStreetPrimaryLaneHalfWidth);
}
// A street prop sits inside the walk bounds when its whole footprint
// radius fits in x +/-7, z +/-9.28.
inline bool streetWithinWalkBounds(float x,float z,float propRadius) {
 return x-propRadius>=-kStreetWalkHalfX && x+propRadius<=kStreetWalkHalfX &&
        z-propRadius>=-kStreetWalkHalfZ && z+propRadius<=kStreetWalkHalfZ;
}
// A facade sits outside the walk bounds when its z face clears z +/-9.28.
inline bool streetFacadeOutsideWalkBounds(float z,float halfDepth) {
 return std::fabs(z)-halfDepth>=kStreetFacadeMinOut;
}
// Horizontal footprint radius of a built model: half the larger of its
// x and z extents. Scene streams use it as the propRadius argument.
inline float streetPropRadius(const Model& m) {
 const auto b=modelBounds(m);
 if(m.parts.empty()) return 0.f;
 const float ex=b.maxX-b.minX, ez=b.maxZ-b.minZ;
 return std::max(ex,ez)/2;
}
struct StreetPlacementCheck {
 bool clearsTriggers;
 bool clearsGates;
 bool keepsLaneClear;
 bool withinWalkBounds;
 bool valid() const { return clearsTriggers && clearsGates && keepsLaneClear && withinWalkBounds; }
};
inline StreetPlacementCheck streetValidatePlacement(float px,float pz,float propRadius,float propHalfDepth,
 const StreetClearancePoint* triggers,std::size_t triggerCount,
 const StreetClearancePoint* gates,std::size_t gateCount) {
 StreetPlacementCheck c{};
 c.clearsTriggers=streetClearsPoints(px,pz,propRadius,triggers,triggerCount);
 c.clearsGates=streetClearsPoints(px,pz,propRadius,gates,gateCount);
 c.keepsLaneClear=streetKeepsPrimaryLaneClear(pz,propHalfDepth);
 c.withinWalkBounds=streetWithinWalkBounds(px,pz,propRadius);
 return c;
}
inline bool streetPlacementValid(float px,float pz,float propRadius,float propHalfDepth,
 const StreetClearancePoint* triggers,std::size_t triggerCount,
 const StreetClearancePoint* gates,std::size_t gateCount) {
 return streetValidatePlacement(px,pz,propRadius,propHalfDepth,triggers,triggerCount,gates,gateCount).valid();
}
// Full builder inventory for this kit. The harness asserts no entry names
// a vehicle.
inline constexpr std::array<const char*,15> kStreetKitBuilders{{
 "buildPostLantern","buildHangingLantern","buildStreetLantern",
 "buildMarketAwning","buildShopfrontAwning","buildStreetBladeSign",
 "buildStreetBladeSignTall","buildWallSign","buildBench","buildPlanter",
 "buildCrosswalkStrip","buildCrosswalk","buildBollard","buildBollardRow",
 "buildUtilityPoleBase"}};
} // namespace ramen

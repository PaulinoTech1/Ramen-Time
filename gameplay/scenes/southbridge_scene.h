// Southbridge Street scene rebuild (visual re-haul, Sprint B, stream w12).
//
// A narrow food corridor of mixed brick storefronts and projecting signs,
// built on the new pipeline (mesh.h primitives plus material_kit.h builders
// and palette, consumed read-only). Three sites, each identifiable from a
// 900p screenshot without reading labels:
//   1. a warm neon-inspired tower fixture beside the center wall,
//   2. a compact stainless-sided lunch car (Miss Ramen, west),
//   3. a wide mural-bearing wall (Totality wall, center).
// The third facade is Hurricane Betty's (east): an understated fictional
// facade with a generic awning and opaque glazing, deliberate privacy, and
// no interior view. No gratuitous sexualised visual assets anywhere.
//
// Signage uses invented lettering only: coloured bars and panels, never
// words. No trademarked wording and no exact sign graphics from the
// real-world reference photos are copied; the photos ground recognition
// shapes and neon character only (tall vertical tower, warm tube-like
// trim, flame finial, cream lunch-car body with a blue pillar and a
// striped awning).
//
// Provenance (see ~/workspace/ramen-time-visual-rehaul/reference/
// manifest.md and areas.md, section 6):
//   - Neon tower palette and shape: southbridge-03.jpg (web photo, no CC
//     license, private-build use per Boss direction),
//     https://blog.bluefintechnologypartners.com/tag/worcester, and
//     southbridge-04.jpg (web photo, no CC license, private-build use),
//     https://fineartamerica.com/featured/coney-island-hot-dogs-peter-bates.html
//   - Lunch car body, blue pillar, striped awning: southbridge-02.jpg
//     (CC BY-SA 3.0),
//     https://commons.wikimedia.org/wiki/File:Miss_worcester.jpg, and
//     southbridge-01.jpg (CC BY 2.0),
//     https://commons.wikimedia.org/wiki/File:Miss_Woo_Diner_inside_-_Flickr_-_Muffet.jpg
//   - Mural: ORIGINAL geometric placeholder art (bars, squares, steps; no
//     faces, no figures). The protected original mural is never reproduced
//     and its rights are NOT cleared; see kSouthbridgeMuralAsset below.
//     No year is asserted in-game (the reference photos disagree on it).
//
// Budgets (03-scene-contract.md section 8): three independent facade
// silhouettes, each under 1,200 triangles; under 3,000 total cached. The
// lunch car (rounded roof corners via a stepped narrower roof, strip
// windows, flush entry steps) is the most complex single prop; keep it
// under 800 triangles.
//
// Frozen gameplay (world.h constants, asserted in the tests; nothing here
// moves a trigger, a gate, an NPC, or a collision boundary):
//   Miss Ramen (-5,-2, interior entry), Totality wall (0,-2),
//   Hurricane Betty's (5,-2, interior entry), Chimney Rooster
//   chimneyworks (0,3), west gate (-6.5,0), east gate (6.5,0), north gate
//   to Portland Street (0,-9.28, Green Street and Franklin Street).
// Facades sit outside the walk bounds at z about -10.28 (north row) and
// +10.28 (south dressing), staggered a little per storefront. No prop
// sits inside a radius-2 trigger or within 0.3 of a gate plate. No cars.
// Graphics only: no save-format changes, no gameplay changes.
#pragma once
#include <cstddef>
#include "../material_kit.h"
namespace ramen {
// Budgets, in static cached triangles (03-scene-contract.md section 8).
inline constexpr std::size_t kSouthbridgeFacadeBudget=1200;
inline constexpr std::size_t kSouthbridgeSceneBudget=3000;
inline constexpr std::size_t kSouthbridgeLunchCarBudget=800;
// Placement, in world space. Facades face +z (toward the street); the
// south dressing faces -z. Setbacks are staggered per storefront.
inline constexpr float kSouthbridgeMissX=-5.f;
inline constexpr float kSouthbridgeMissZ=-10.43f;
inline constexpr float kSouthbridgeTotalityX=0.f;
inline constexpr float kSouthbridgeTotalityZ=-10.33f;
inline constexpr float kSouthbridgeBettysX=5.f;
inline constexpr float kSouthbridgeBettysZ=-10.28f;
inline constexpr float kSouthbridgeChimneyX=2.5f;
inline constexpr float kSouthbridgeChimneyZ=10.28f;
inline constexpr float kSouthbridgeSouthWallX=-3.5f;
inline constexpr float kSouthbridgeSouthWallZ=10.28f;
// Mural rights status, tracked as an asset field. The placeholder is
// original geometric art, never the protected original.
enum class MuralRightsStatus { OriginalPlaceholder, LicensedReproduction, RightsNotCleared };
struct SouthbridgeMuralAsset {
 const char* title;
 const char* art;
 MuralRightsStatus rights;
 const char* rightsNote;
 const char* provenance;
};
inline constexpr SouthbridgeMuralAsset kSouthbridgeMuralAsset{
 "Southbridge geometric placeholder",
 "Original abstract geometry: bars, squares, and steps. No faces, no figures.",
 MuralRightsStatus::OriginalPlaceholder,
 "Original placeholder art only. The protected Totality mural is never reproduced; its rights are not cleared.",
 "Palette grounded in southbridge-04.jpg twilight neon (web photo, no CC license, private-build use per Boss direction) and southbridge-03.jpg night neon."};
// Southbridge-only palette additions (flat RGB per part, [0,1]).
inline constexpr std::array<float,3> kSouthMuralTeal{0.12f,0.45f,0.48f};
inline constexpr std::array<float,3> kSouthMuralMustard{0.95f,0.70f,0.15f};
inline constexpr std::array<float,3> kSouthMuralOrange{0.90f,0.45f,0.15f};
inline constexpr std::array<float,3> kSouthMuralCream{0.92f,0.88f,0.78f};
inline constexpr std::array<float,3> kSouthMuralCharcoal{0.16f,0.15f,0.14f};
inline constexpr std::array<float,3> kSouthMuralPink{0.90f,0.55f,0.60f};
inline constexpr std::array<float,3> kSouthPrimer{0.70f,0.68f,0.62f}; // painted primer on the Totality wall
inline constexpr std::array<float,3> kSouthOpaqueGlazing{0.25f,0.23f,0.22f}; // Betty's: opaque, no interior view
inline constexpr std::array<float,3> kSouthAwningMuted{0.22f,0.28f,0.24f}; // Betty's: generic muted awning
inline constexpr std::array<float,3> kSouthLampDim{0.60f,0.50f,0.35f}; // Betty's: one dim wall light
// Compact stainless-sided lunch car (Miss Ramen). Local space, base y=0,
// front +z. Rounded roof corners are a stepped
// narrower roof and crown; the riveted edge seam is four small steel
// boxes along the body top edge; entry steps sit flush at the front.
inline Model buildSouthbridgeLunchCar() {
 Model m; kitDetail::Adder add{m};
 add.box(0,0.08f,0,1.45f,0.08f,0.55f,kKitSteelBracket,kMatSteel); // base skirt
 add.box(0,0.8f,0,1.5f,0.8f,0.6f,kKitDinerCream); // cream body
 add.box(0,1.65f,0,1.4f,0.08f,0.55f,kKitSteelBracket,kMatSteel); // roof, narrower than the body
 add.box(0,1.76f,0,1.2f,0.05f,0.45f,kKitStainless,kMatStainless); // roof crown, still narrower
 add.box(0.9f,1.86f,0,0.12f,0.08f,0.12f,kKitSteelBracket,kMatSteel); // roof vent
 add.box(0,0.38f,0.615f,1.5f,0.10f,0.02f,kKitDinerBlue,kMatSteel);
 for(float x:{-1.13f,-0.66f,0.66f,1.13f}) {
  add.box(x,1.1f,0.62f,0.22f,0.30f,0.025f,kKitSteelSash,kMatSteel);
  add.box(x,1.1f,0.65f,0.19f,0.26f,0.012f,kKitGlassStorefront,kMatGlass);
 }
 add.box(0,0.78f,0.65f,0.36f,0.68f,0.035f,kKitSteelBracket,kMatSteel); // glazed entrance
 add.box(0,1.05f,0.69f,0.30f,0.34f,0.015f,kKitGlassStorefront,kMatGlass);
 add.box(0.25f,0.66f,0.695f,0.022f,0.08f,0.025f,kKitStainless,kMatStainless); // handle
 add.box(-1.45f,0.8f,0.62f,0.06f,0.8f,0.04f,kKitDinerBlue,kMatSteel); // blue corner pillar
 for(int i=0;i<4;i++) add.box(-0.45f+0.3f*static_cast<float>(i),1.52f,0.62f,0.15f,0.03f,0.15f,i%2==0?kKitDinerBlue:kSouthMuralCream,kMatGround); // striped awning
 add.box(0,0.05f,0.68f,0.5f,0.05f,0.1f,kKitIndustryPlate,kMatSteel); // flush entry steps
 add.box(0,0.12f,0.64f,0.5f,0.04f,0.08f,kKitGroundSidewalk,kMatGround);
 for(float x:{-1.2f,-0.4f,0.4f,1.2f}) add.box(x,1.56f,0.61f,0.05f,0.05f,0.02f,kKitSteelBracket,kMatSteel); // riveted edge seam
 return m;
}
// Miss Ramen facade (west). Local space, base y=0, front +z.
// Brick piers and header frame the lunch car; a blade
// sign, a menu board, a warm lantern, and a threshold mat dress it.
inline Model buildMissRamenFacade() {
 Model m; kitDetail::Adder add{m};
 for(float x:{-1.75f,1.75f}) add.box(x,1.1f,0,0.15f,1.1f,0.15f,kKitBrickAgeLight,kMatBrick); // brick piers
 add.box(0,2.05f,0,1.9f,0.25f,0.15f,kKitBrickAgeDark,kMatBrick); // header band
 add.box(0,2.45f,0,1.9f,0.15f,0.18f,kKitGraniteCurb,kMatStone); // parapet
 for(const auto& p:buildSouthbridgeLunchCar().parts) m.parts.push_back(p); // lunch car
 for(const auto& p:transformModel(buildBladeSign(),-1.7f,1.2f,0.2f,0).parts) m.parts.push_back(p); // projecting blade sign
 for(const auto& p:transformModel(buildMenuBoard(),1.4f,0,0.2f,0).parts) m.parts.push_back(p); // menu board
 for(const auto& p:transformModel(buildWarmLantern(),-1.2f,1.4f,0.2f,0).parts) m.parts.push_back(p); // warm lantern
 add.box(0,0.02f,0.7f,0.7f,0.02f,0.12f,kKitGroundAsphalt); // threshold mat
 return m;
}
// Totality wall facade (center). Local space, base y=0, front +z,
// 26 parts, 316 triangles. Wide brick wall with a painted primer band,
// the original geometric placeholder mural, the warm neon tower with
// tube-like trim, a basement grate, and two bollards.
inline Model buildTotalityWallFacade() {
 Model m; kitDetail::Adder add{m};
 add.box(0,1.6f,0,2.9f,1.6f,0.15f,kKitBrickAgeLight,kMatBrick); // wide wall panel
 add.box(0,3.3f,0,2.9f,0.15f,0.18f,kKitGraniteCurb,kMatStone); // parapet
 add.box(0,2.95f,0.1f,2.6f,0.25f,0.1f,kKitBrickPatched,kMatBrick); // set-back top band
 add.box(0,0.9f,0.16f,2.9f,0.5f,0.02f,kSouthPrimer); // painted primer band
 for(float x:{-2.8f,2.8f}) add.box(x,1.6f,0,0.1f,1.6f,0.25f,kKitGraniteCurb,kMatStone); // corner returns
 // Original geometric placeholder mural (see kSouthbridgeMuralAsset).
 add.box(-0.9f,1.5f,0.17f,1.3f,0.8f,0.02f,kSouthMuralTeal); // mural backing
 add.box(-1.5f,2.0f,0.19f,0.175f,0.175f,0.01f,kSouthMuralMustard); // mustard square
 add.box(-0.9f,1.6f,0.19f,0.09f,0.35f,0.01f,kSouthMuralOrange); // orange vertical bar
 add.box(-0.4f,1.9f,0.19f,0.15f,0.15f,0.01f,kSouthMuralCream); // cream square
 add.box(-0.9f,1.05f,0.19f,0.5f,0.075f,0.01f,kSouthMuralCharcoal); // charcoal band
 add.box(-1.4f,1.15f,0.19f,0.11f,0.11f,0.01f,kSouthMuralPink); // pink square
 add.box(0.1f,1.0f,0.19f,0.25f,0.06f,0.01f,kSouthMuralCream); // stepped blocks
 add.box(0.1f,1.12f,0.19f,0.175f,0.06f,0.01f,kSouthMuralMustard);
 add.box(0.1f,1.24f,0.19f,0.1f,0.06f,0.01f,kSouthMuralOrange);
 for(const auto& p:transformModel(buildNeonTower(),2.2f,0,0.15f,0).parts) m.parts.push_back(p); // warm neon tower
 for(float x:{1.88f,2.52f}) add.box(x,2.6f,0.44f,0.02f,0.5f,0.02f,kKitSignNeon); // warm tube-like trim
 add.box(-2.0f,0.02f,0.3f,0.5f,0.02f,0.3f,kKitSteelGrate,kMatSteel); // basement grate
 for(float x:{-2.0f,2.0f}) add.box(x,0.15f,0.35f,0.08f,0.15f,0.08f,kKitSteelBracket,kMatSteel); // bollards
 return m;
}
// Hurricane Betty's facade (east). Local space, base y=0, front +z,
// 17 parts, 204 triangles. Understated fictional facade: dark brick,
// opaque glazing (no interior view), a generic muted awning, a plain
// door, and a fascia band with abstract bars instead of words.
inline Model buildHurricaneBettysFacade() {
 Model m; kitDetail::Adder add{m};
 add.box(0,1.0f,0,1.9f,1.0f,0.15f,kKitBrickAgeDark,kMatBrick); // dark brick panel
 add.box(0,2.08f,0,1.9f,0.12f,0.18f,kKitGraniteCurb,kMatStone); // parapet
 add.box(0,1.85f,0.16f,1.9f,0.25f,0.02f,kKitSignFascia); // plain fascia band
 add.box(-0.6f,1.85f,0.18f,0.5f,0.06f,0.01f,kKitHistoryPanel); // abstract fascia bars, no words
 add.box(0.5f,1.85f,0.18f,0.3f,0.06f,0.01f,kKitHistoryPanel);
 for(float x:{-1.25f,1.25f}) { // opaque windows: frame plus opaque panel
  add.box(x,1.1f,0.16f,0.4f,0.5f,0.03f,kKitSteelSash,kMatSteel);
  add.box(x,1.1f,0.17f,0.33f,0.43f,0.02f,kSouthOpaqueGlazing);
 }
 add.box(0,0.9f,0.1f,0.45f,0.9f,0.05f,kKitMarketWood,kMatWood); // plain door
 add.box(0,0.95f,0.16f,0.3f,0.04f,0.02f,kKitSteelSash,kMatSteel); // push bar
 add.box(0,0.05f,0.3f,0.55f,0.05f,0.15f,kKitGroundSidewalk,kMatGround); // door step
 for(const auto& p:transformModel(buildAwning(2.0f,kSouthAwningMuted),0,1.95f,-0.1f,0).parts) m.parts.push_back(p); // generic muted awning
 add.box(0,0.02f,0.45f,0.6f,0.02f,0.12f,kKitGroundAsphalt); // threshold mat
 add.box(1.7f,1.9f,0.18f,0.08f,0.12f,0.05f,kSouthLampDim); // one dim wall light
 return m;
}
// Chimney Rooster chimneyworks (south side). Local space, base y=0,
// front +z, 9 parts, 132 triangles. Brick stack with a soot band and
// cap, two flue pipes, and a vent hood. Placed rotated pi so the vent
// faces the street.
inline Model buildSouthbridgeChimneyworks() {
 Model m; kitDetail::Adder add{m};
 add.box(0,1.8f,0,0.4f,1.8f,0.4f,kKitBrickAgeDark,kMatBrick); // brick stack
 add.box(0,2.6f,0,0.42f,0.4f,0.42f,kKitBrickSoot); // soot band
 add.box(0,3.68f,0,0.5f,0.15f,0.5f,kKitGraniteCurb,kMatStone); // cap
 for(float x:{-0.25f,0.25f}) add.mesh(transformMesh(cylinderMesh(0.08f,0.6f,6),x,4.0f,0,0),kKitSteelSash[0],kKitSteelSash[1],kKitSteelSash[2],kMatSteel); // flue pipes
 for(const auto& p:transformModel(buildVent(),0.9f,0,0.1f,0).parts) m.parts.push_back(p); // vent hood
 return m;
}
// Living Worcester PR4: the functional diner entrance at the real
// trigger (-5,-2). The lunch-car facade sits 8 units north outside
// the walk bounds; this open entrance frame is where the prompt,
// the Confirm press, and the return all happen. Cream posts, blue
// pillar, striped awning tabs (alternating shape), #812 sign panel
// with three bars, menu board, entry steps, threshold mat. Long
// cue: striped awning and sign. Medium: cream/blue frame. Short:
// steps, mat, menu board, prompt. Shape and text, never colour
// alone. Visual only, no collision; approach lane stays open.
// This geometry intentionally sits inside the diner trigger
// radius (visible door = interaction zone, Boss doc section 8.2),
// the one documented exception to the clearance audit.
inline Model buildMissRamenEntrance() {
 Model m; kitDetail::Adder add{m};
 for(float px:{-5.85f,-4.15f})
  add.box(px,1.1f,-2.9f,0.09f,1.1f,0.09f,kKitDinerCream); // cream posts
 add.box(-6.05f,1.1f,-2.9f,0.07f,1.1f,0.07f,kKitDinerBlue,kMatSteel); // blue pillar
 add.box(-5.f,2.28f,-2.9f,0.95f,0.10f,0.09f,kKitDinerCream); // lintel
 for(int i=0;i<6;i++) // striped awning tabs
  add.box(-5.75f+0.3f*static_cast<float>(i),2.05f,-2.72f,0.15f,0.05f,0.18f,i%2==0?kKitDinerBlue:kSouthMuralCream,kMatGround);
 add.box(-5.f,2.58f,-2.9f,0.7f,0.18f,0.04f,kKitSignPlaque); // #812 sign panel
 for(int i=0;i<3;i++)
  add.box(-5.3f+0.3f*static_cast<float>(i),2.58f,-2.85f,0.09f,0.11f,0.02f,kKitBrickSoot); // three bars: 812
 add.box(-3.65f,0.75f,-2.9f,0.34f,0.55f,0.04f,kKitMenuBoard); // menu board
 add.box(-3.65f,0.95f,-2.85f,0.24f,0.03f,0.02f,kKitHistoryPanel);
 add.box(-3.65f,0.75f,-2.85f,0.24f,0.03f,0.02f,kKitHistoryPanel);
 add.box(-3.65f,0.55f,-2.85f,0.24f,0.03f,0.02f,kKitHistoryPanel);
 add.box(-5.f,0.05f,-2.55f,0.55f,0.05f,0.14f,kKitIndustryPlate,kMatSteel); // entry step
 add.box(-5.f,0.02f,-2.f,0.6f,0.02f,0.35f,kKitGroundAsphalt); // threshold mat at trigger
 return m;
}
// Living Worcester remaining-items: Hurricane Betty's entrance
// frame at the functional trigger (5,-2), matching the Miss Ramen
// precedent. The facade sits 8 units north outside the walk
// bounds; this frame is where the prompt, the Confirm press, and
// the five physical inspection features live: sign panel on the
// west post, address plaque on the east post, wide door in the
// middle, chalkboard board east of the frame, threshold mat at
// the trigger. Shape and text, never colour alone. Visual only,
// no collision; approach lane stays open.
inline Model buildHurricaneBettysEntrance() {
 Model m; kitDetail::Adder add{m};
 for(float px:{4.15f,5.85f})
  add.box(px,1.1f,-2.9f,0.09f,1.1f,0.09f,kKitMarketWood,kMatWood); // timber posts
 add.box(5.f,2.28f,-2.9f,0.95f,0.10f,0.09f,kKitMarketWood,kMatWood); // lintel
 add.box(4.3f,2.58f,-2.9f,0.55f,0.18f,0.04f,kKitSignPlaque); // sign panel, west
 for(int i=0;i<3;i++)
  add.box(4.05f+0.25f*static_cast<float>(i),2.58f,-2.85f,0.08f,0.11f,0.02f,kKitBrickSoot); // sign bars
 add.box(5.85f,1.55f,-2.82f,0.16f,0.22f,0.03f,kKitSignPlaque); // address plaque, east post
 add.box(5.85f,1.55f,-2.79f,0.10f,0.03f,0.02f,kKitBrickSoot); // address bar
 add.box(5.f,0.95f,-2.92f,0.45f,0.95f,0.05f,kSouthAwningMuted); // wide door, middle
 add.box(5.f,1.0f,-2.86f,0.32f,0.04f,0.02f,kKitSteelSash,kMatSteel); // push bar
 add.box(3.55f,0.85f,-2.9f,0.34f,0.60f,0.04f,kKitMenuBoard); // chalkboard board, west
 add.box(3.55f,1.05f,-2.85f,0.24f,0.03f,0.02f,kKitHistoryPanel); // chalk line
 add.box(3.55f,0.85f,-2.85f,0.24f,0.03f,0.02f,kKitHistoryPanel); // chalk line
 add.box(5.f,0.05f,-2.55f,0.55f,0.05f,0.14f,kKitIndustryPlate,kMatSteel); // entry step
 add.box(5.f,0.02f,-2.f,0.6f,0.02f,0.35f,kKitGroundAsphalt); // threshold mat at trigger
 return m;
}
// The full Southbridge Street scene, in world space for
// AreaId::SouthbridgeStreet. 90 parts, 1,108 triangles, inside the
// 3,000-triangle budget. One combined static model per area, per the
// material kit cache scheme (slot 0 outside the Market).
inline Model buildSouthbridgeScene() {
 Model m;
 auto place=[&](const Model& part,float x,float y,float z,float rotY=0.f) {
  for(const auto& p:transformModel(part,x,y,z,rotY).parts) m.parts.push_back(p);
 };
 place(buildMissRamenFacade(),kSouthbridgeMissX,0,kSouthbridgeMissZ);
 for(const auto& p:buildMissRamenEntrance().parts) m.parts.push_back(p); // PR4 entrance at the trigger
 place(buildTotalityWallFacade(),kSouthbridgeTotalityX,0,kSouthbridgeTotalityZ);
 place(buildHurricaneBettysFacade(),kSouthbridgeBettysX,0,kSouthbridgeBettysZ);
 for(const auto& p:buildHurricaneBettysEntrance().parts) m.parts.push_back(p); // entrance frame at the trigger
 place(buildSouthbridgeChimneyworks(),kSouthbridgeChimneyX,0,kSouthbridgeChimneyZ,3.14159f);
 kitDetail::Adder add{m};
 add.box(kSouthbridgeSouthWallX,0.25f,kSouthbridgeSouthWallZ,1.4f,0.25f,0.15f,kKitBrickAgeLight,kMatBrick); // south parapet
 add.box(kSouthbridgeSouthWallX,0.55f,kSouthbridgeSouthWallZ,1.4f,0.06f,0.18f,kKitGraniteCurb,kMatStone); // coping
 return m;
}
} // namespace ramen

// Market scene (Sprint B, visual re-haul, stream w07).
// Green Street food hall face for the Market area, built on the Sprint A
// pipeline (gameplay/mesh.h UVs and material params, gameplay/material_kit.h).
// This file only ADDS geometry; it never moves gameplay. Frozen Market
// gameplay (03-scene-contract.md section 1, gameplay/world.h, gameplay/
// worcester_npcs.h, gameplay/historical_easter_eggs.h): the counter AABB
// (blocks |x| < 2.95 at z < -8.38), Golden rematch trigger (-5,-2), Broth
// Broker trading floor (5,3), Green Hill Park examine (2,0), smiley plaque
// (0,2), valentine plaque (3,2), NPCs Mara (0,-2), Okafor (3,-2),
// Abernathy (-4,2), Silas (5,0), Geno (-3,4), the Cook and Mabel at the
// counter, west gate (-6.5,0), east gate (6.5,0), the 240 eggs, the 5
// stalls. No cars. No save format change. Graphics only.
//
// Recognition, grounded in the reference pack
// (~/workspace/ramen-time-visual-rehaul/reference/):
// - market-04.jpg: tan/gray brick, yellow window trim, curved yellow awning
//   reading WORCESTER PUBLIC MARKET with vegetable illustrations, 160 GREEN
//   STREET in orange on the transom, red flanking awnings.
//   Source: https://stirmgroup.com/worcester-public-market-thrives-four-years-after-riding-out-pandemic-opening/
// - market-05.jpg: wet-day entrance, yellow-trimmed windows, yellow awning,
//   gray planters, red flanking awnings.
//   Source: https://www.commonmoves.com/hopkinton/mia-fisher/cid-1106987/ma/160-green-street-tg1-worcester-01604/pid-385370863
// Both are web photos with no CC license: private-build texture and palette
// bases only, per Boss direction 2026-11-10. They must be re-sourced before
// any distribution. No lettering is rendered in 3D: sign boards are flat
// colour panels, so no real wording is copied. Shop names below are
// fictional, in comments only.
//
// Sightline decisions (fixed oblique camera, south foreground, north far
// wall; see 01-audit.md section 1):
// - No tall south wall: the south side stays open, as in the current hall,
//   or it would occlude the interior from the camera. The pedestrian-scale
//   doorway sits in the north wall between stalls, with the yellow awning,
//   gold transom band, and vegetable tabs above it.
// - No solid roof slab: a slab over the hall would hide the stalls and the
//   counter from above. The roof span is shallow trusses and beams only,
//   plus clerestory glazing on the north wall and warm light pools on the
//   floor, so the interior stays readable.
// - The north wall is the Green Street face: staggered brick mass (recessed
//   panel, projecting glazed bays, stall fronts), yellow trim, red flanking
//   awnings, a vertical stack of fictional shop signs, and a LOFTS band
//   above the clerestory.
// - The five stalls keep the positions of buildMarketHallModel (x -8, -4,
//   0, 4, 8, z -7.3). This model does NOT rebuild their counter, awning,
//   sign, or lantern boxes; it gives each bay identity with a coloured
//   fascia band proud of the stall front, side posts, and a flat threshold
//   strip, so nothing is double-drawn.
// - Counter props sit on the restaurant counter only (z -9.98..-8.78,
//   y >= 1.1): menu rails, bottles, tissue boxes, a customer-side ticket
//   machine, a condiment tray, chopstick holders, a napkin dispenser, and
//   a back-bar shelf. Nothing in either model sits on the walkable floor
//   except the listed floor props and flat dressing (height at most 0.05).
//
// Stage D (Anime Worcester) sculpts within this builder: the doorway
// awning, the red flanking awnings, the glazed bays, the ceiling
// lanterns, the planters, the truss dressing, the stall valances,
// and the counter bottles come from gameplay/scenes/market_showcase.h,
// each gated by showcaseValid with the verbatim legacy boxes as the
// fallback (additive dressing is omitted on failure). Positions,
// footprints, budgets, and bounds are unchanged; the stall cores,
// the polish model, and the interior dressing are untouched.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "../market_space.h"
#include "../mesh.h"
#include "../material_kit.h"
#include "market_showcase.h"
namespace ramen {
// Budgets from 03-scene-contract.md section 1 (triangles, static cached).
inline constexpr std::size_t kMarketSceneShellBudget=2500;
inline constexpr std::size_t kMarketScenePropsBudget=800;
// The 5 stalls stay where buildMarketHallModel puts them.
inline constexpr std::size_t kMarketSceneStallCount=5;
inline constexpr std::array<float,5> kMarketSceneStallX{{-8.f,-4.f,0.f,4.f,8.f}};
// Market palette. Tan/gray brick and the yellow/red awning colours come
// from market-04.jpg and market-05.jpg (see the provenance note above);
// the stall colours are fictional shop identities, not real branding.
inline constexpr std::array<float,3> kMarketBrickTan{0.62f,0.57f,0.47f};
inline constexpr std::array<float,3> kMarketBrickGray{0.55f,0.55f,0.53f};
inline constexpr std::array<float,3> kMarketVegetableOrange{0.95f,0.55f,0.15f};
inline constexpr std::array<float,3> kMarketVegetableGreen{0.35f,0.60f,0.25f};
inline constexpr std::array<float,3> kMarketVegetablePurple{0.45f,0.30f,0.55f};
inline constexpr std::array<float,3> kMarketVegetableRed{0.85f,0.25f,0.15f};
inline constexpr std::array<float,3> kMarketLightPool{1.0f,0.85f,0.55f};
inline constexpr std::array<float,3> kMarketEntranceMat{0.20f,0.20f,0.22f};
inline constexpr std::array<float,3> kMarketTilePale{0.78f,0.76f,0.70f};
inline constexpr std::array<float,3> kMarketBottleGreen{0.25f,0.50f,0.30f};
inline constexpr std::array<float,3> kMarketBottleBrown{0.45f,0.30f,0.15f};
inline constexpr std::array<float,3> kMarketBottleAmber{0.80f,0.55f,0.20f};
inline constexpr std::array<float,3> kMarketPaperWhite{0.92f,0.90f,0.84f};
// One colour per stall bay, in kMarketSceneStallX order. Fictional.
inline constexpr std::array<std::array<float,3>,5> kMarketStallColours{{
 {0.95f,0.78f,0.15f},{0.75f,0.15f,0.10f},{0.30f,0.55f,0.25f},
 {0.20f,0.45f,0.75f},{0.95f,0.55f,0.15f}}};
// Opaque prop footprint: plan-view centre and radius. Floor props stand
// on walkable floor and must clear every radius-2 trigger, every gate
// plate plus 0.3, and every Market NPC talk radius (2). Wall props sit
// outside the walk bounds (x +/-7, z +/-9.28) and are listed separately.
inline constexpr std::array<MarketPropFootprint,6> kMarketSceneWallProps{{
 {-6.f,-10.93f,1.0f}, // projecting glazed bay
 {-2.f,-10.93f,1.0f}, // projecting glazed bay
 {2.f,-10.93f,1.0f}, // projecting glazed bay
 {6.f,-11.28f,1.0f}, // pedestrian doorway in the north wall
 {-10.f,-11.18f,0.8f}, // vertical stack of fictional shop signs
 {-6.5f,-9.88f,0.45f}, // granite planter, north wall strip
}};
// Flat floor dressing: centre, half extents, height 0.02, never a blocker.
// Light pools sit under the hanging lanterns; threshold strips mark each
// stall bay; the mat sits at the north doorway.
struct MarketFlatDressing { float x{}, z{}, hx{}, hz{}; };
inline constexpr std::array<MarketFlatDressing,9> kMarketSceneFlatDressing{{
 {-5.5f,1.0f,1.1f,0.8f}, // warm light pool
 {-1.0f,-1.0f,1.1f,0.8f}, // warm light pool
 {5.5f,-1.0f,1.1f,0.8f}, // warm light pool
 {-8.f,-9.48f,1.5f,0.35f}, // stall threshold strip
 {-4.f,-9.48f,1.5f,0.35f}, // stall threshold strip
 {0.f,-9.48f,1.5f,0.35f}, // stall threshold strip
 {4.f,-9.48f,1.5f,0.35f}, // stall threshold strip
 {8.f,-9.48f,1.5f,0.35f}, // stall threshold strip
 {-4.f,7.8f,1.2f,0.6f}, // rubber entrance mat at the functional Green Street front door
}};
inline constexpr float kMarketSceneFlatHeight=0.02f;
// Hall shell and stalls as one cached static model. World space, base
// y=0. Merges into the hall model (see the wiring snippet in the test
// report); it does not replace buildMarketHallModel.
inline Model buildMarketSceneModel() {
 Model m;
 kitDetail::Adder add{m};
 // North wall: staggered brick storefront mass, front face z=-11.23.
 add.box(0,1.95f,-11.38f,11.f,1.95f,0.15f,kMarketBrickTan,kMatBrick); // brick panel
 add.box(0,3.97f,-11.38f,11.f,0.08f,0.2f,kKitGraniteCurb,kMatStone); // stone coping
 // Clerestory glazing above the stalls, y 3.9..4.6.
 for(float cx:{-7.33f,0.f,7.33f})
  add.box(cx,4.25f,-11.2f,3.67f,0.35f,0.02f,kKitGlassStorefront,kMatGlass);
 add.box(0,3.92f,-11.18f,11.f,0.06f,0.06f,kKitSteelSash,kMatSteel); // clerestory rails
 add.box(0,4.58f,-11.18f,11.f,0.06f,0.06f,kKitSteelSash,kMatSteel);
 add.box(-3.67f,4.25f,-11.18f,0.08f,0.35f,0.06f,kKitSteelSash,kMatSteel); // mullions
 add.box(3.67f,4.25f,-11.18f,0.08f,0.35f,0.06f,kKitSteelSash,kMatSteel);
 // LOFTS band above the clerestory, y 4.6..5.6 (market-04.jpg).
 add.box(0,5.1f,-11.38f,11.f,0.5f,0.15f,kMarketBrickGray,kMatBrick);
 for(float wx:{-8.25f,-2.75f,2.75f,8.25f}) {
  add.box(wx,5.1f,-11.18f,0.5f,0.4f,0.04f,kKitSteelSash,kMatSteel); // loft window frame
  add.box(wx,5.1f,-11.18f,0.4f,0.32f,0.02f,kKitGlassUpperSash,kMatGlass); // loft glass
 }
 // Projecting metal-framed glazed bays between the stalls, x -6, -2, 2.
 // Each bay: glass, steel frame, mullions. Front z=-5.07. Stage D
 // sculpts the glass into an arched panel with an arch strip; the
 // frame and mullions stay, and the flat glass box below is the
 // verbatim legacy fallback.
 for(float bx:{-6.f,-2.f,2.f}) {
  const auto bayArch=buildShowcaseBayArch(bx);
  if(showcaseValid(bayArch,kShowcaseBayArchBudget)) {
   for(const auto& p:bayArch.parts) m.parts.push_back(p);
  } else {
   add.box(bx,1.7f,-10.93f,0.7f,1.3f,0.35f,kKitGlassStorefront,kMatGlass); // bay glass
  }
  add.box(bx,3.05f,-10.93f,0.75f,0.08f,0.38f,kKitSteelSash,kMatSteel); // frame top
  add.box(bx,0.35f,-10.93f,0.75f,0.08f,0.38f,kKitSteelSash,kMatSteel); // frame bottom
  add.box(bx-0.71f,1.7f,-10.93f,0.08f,1.35f,0.38f,kKitSteelSash,kMatSteel); // frame left
  add.box(bx+0.71f,1.7f,-10.93f,0.08f,1.35f,0.38f,kKitSteelSash,kMatSteel); // frame right
  add.box(bx,1.7f,-10.575f,0.05f,1.3f,0.015f,kKitSteelSash,kMatSteel); // mullion vertical
  add.box(bx,1.7f,-10.575f,0.7f,0.05f,0.015f,kKitSteelSash,kMatSteel); // mullion horizontal
 }
 // Pedestrian-scale doorway in the north wall at x=6, between stalls.
 // Double glass doors with yellow trim, steel jambs and lintel, gold
 // transom band for 160 GREEN STREET (market-04.jpg). The band is a flat
 // gold panel; no lettering is rendered.
 add.box(5.65f,1.05f,-11.16f,0.32f,1.05f,0.04f,kKitGlassStorefront,kMatGlass); // door left
 add.box(6.35f,1.05f,-11.16f,0.32f,1.05f,0.04f,kKitGlassStorefront,kMatGlass); // door right
 add.box(5.25f,1.15f,-11.18f,0.1f,1.15f,0.08f,kKitMarketYellow); // yellow trim jambs
 add.box(6.75f,1.15f,-11.18f,0.1f,1.15f,0.08f,kKitMarketYellow);
 add.box(6.f,2.32f,-11.18f,0.85f,0.1f,0.08f,kKitSteelSash,kMatSteel); // lintel
 add.box(6.f,2.05f,-11.14f,0.7f,0.09f,0.03f,kKitMarketGold); // gold transom band
 // Curved yellow awning over the doorway, stepped boxes suggesting the
 // curve, with vegetable illustration tabs on its front edge
 // (market-04.jpg: carrots, peppers, eggplant, tomato). Stage D
 // replaces the stepped boxes with a true curved canopy and a
 // scalloped valance; the stepped boxes below are the verbatim
 // legacy fallback.
 const auto doorAwning=buildShowcaseDoorAwning();
 if(showcaseValid(doorAwning,kShowcaseDoorAwningBudget)) {
  for(const auto& p:doorAwning.parts) m.parts.push_back(p);
 } else {
  add.box(6.f,2.6f,-10.98f,0.9f,0.05f,0.4f,kKitMarketYellow); // canopy
  add.box(5.15f,2.45f,-11.03f,0.15f,0.2f,0.35f,kKitMarketYellow); // side drops
  add.box(6.85f,2.45f,-11.03f,0.15f,0.2f,0.35f,kKitMarketYellow);
  add.box(5.4f,2.62f,-10.56f,0.12f,0.1f,0.02f,kMarketVegetableOrange); // carrot tab
  add.box(5.8f,2.62f,-10.56f,0.12f,0.1f,0.02f,kMarketVegetableGreen); // pepper tab
  add.box(6.2f,2.62f,-10.56f,0.12f,0.1f,0.02f,kMarketVegetablePurple); // eggplant tab
  add.box(6.6f,2.62f,-10.56f,0.12f,0.1f,0.02f,kMarketVegetableRed); // tomato tab
 }
 // Kuru Kuru Market-front plaque: the same logo, large, above the
 // entrance doorway on the Green Street face (Boss device finding
 // 2026-11-15: the stall plaque alone is not visible enough, and
 // the logo belongs at the front of the Market). Gated like the
 // stall plaque; a failed gate omits it and the brick face stays bare.
 // Living Worcester PR2: the north-wall doorway is decorative
 // frontage, not an entrance. Closed shutter slats across its
 // glass (shape, not colour) say so; the functional Green Street
 // front door at (-4,7.8) below carries the open frame, mat, and
 // prompt. A decorative door must never be more door-like than
 // the door that works (Boss doc section 8.1).
 for(int s=0;s<5;s++)
  add.box(6.f,0.35f+0.38f*static_cast<float>(s),-11.08f,0.72f,0.07f,0.03f,kKitSteelBracket,kMatSteel); // shutter slat
 add.box(6.f,1.05f,-11.06f,0.08f,1.05f,0.03f,kKitSteelBracket,kMatSteel); // shutter centre bar
 const auto frontPlaque=buildKuruKuruFrontPlaque();
 if(showcaseValid(frontPlaque,kShowcaseLogoPlaqueBudget)) {
  for(const auto& p:frontPlaque.parts) m.parts.push_back(p);
 }
 // Red flanking awnings over the outer bays (market-04.jpg). Stage D
 // curves them; the flat slab is the verbatim legacy fallback.
 for(float ax:{-6.f,2.f}) {
  const auto flank=buildShowcaseFlankAwning(ax);
  if(showcaseValid(flank,kShowcaseFlankAwningBudget)) {
   for(const auto& p:flank.parts) m.parts.push_back(p);
  } else {
   add.box(ax,3.25f,-10.93f,0.85f,0.05f,0.4f,kKitMarketRedAwning);
  }
 }
 // Vertical stack of five fictional shop signs on the north wall, x=-10.
 for(int i=0;i<5;i++)
  add.box(-10.f,0.9f+0.65f*static_cast<float>(i),-11.18f,0.6f,0.26f,0.04f,kMarketStallColours[static_cast<std::size_t>(i)]);
 add.box(-10.65f,2.2f,-11.18f,0.05f,1.7f,0.05f,kKitSteelBracket,kMatSteel); // sign spine
 // Roof span removed (Boss play-test 2026-11-16): the truss beams, long
 // beams, and Stage D truss dressing sat between the oblique camera and
 // the arena floor, drawing dark stripes across the first boss fight.
 // The hall is open above; buildShowcaseTrussDressing is no longer placed.
 // Warm ceiling lanterns, with light pools below.
 // Stage D hangs sculpted paper lanterns; buildWarmLantern is the
 // verbatim legacy fallback.
 for(const auto& lanternPos : std::array<std::array<float,3>,3>{{
   {{-5.5f,3.35f,0.5f}},{{0.f,3.35f,-1.f}},{{5.5f,3.35f,0.5f}}}}) {
  const auto sculptedLantern=buildShowcaseLantern();
  const auto lantern=showcaseValid(sculptedLantern,kShowcaseLanternBudget)
   ?transformModel(sculptedLantern,lanternPos[0],lanternPos[1],lanternPos[2],0.f)
   :transformModel(buildWarmLantern(),lanternPos[0],lanternPos[1],lanternPos[2],0.f);
  for(const auto& p:lantern.parts) m.parts.push_back(p);
 }
 // Warm ceiling light pools on the floor (flat, height 0.02).
 add.box(-5.5f,0.02f,1.0f,1.1f,0.02f,0.8f,kMarketLightPool);
 add.box(-1.0f,0.02f,-1.0f,1.1f,0.02f,0.8f,kMarketLightPool);
 add.box(5.5f,0.02f,-1.0f,1.1f,0.02f,0.8f,kMarketLightPool);
 // Rubber entrance mat at the functional front door (flat, 0.02).
 add.box(-4.f,0.02f,7.8f,1.2f,0.02f,0.6f,kMarketEntranceMat);
 // Five visibly separate counter bays: coloured fascia band proud of
 // each stall front, side posts, and a flat threshold strip.
 for(int i=0;i<5;i++) {
  const float x=kMarketSceneStallX[static_cast<std::size_t>(i)];
  const auto& c=kMarketStallColours[static_cast<std::size_t>(i)];
  add.box(x,0.65f,-9.86f,1.6f,0.09f,0.03f,c); // fascia band
  add.box(x-1.68f,0.7f,-9.9f,0.07f,0.7f,0.07f,kKitMarketWood); // side posts
  add.box(x+1.68f,0.7f,-9.9f,0.07f,0.7f,0.07f,kKitMarketWood);
  add.box(x,0.02f,-9.48f,1.5f,0.02f,0.35f,kMarketTilePale); // threshold strip
  // Stage D stall valance (additive): a scalloped strip hanging
  // under the fascia band. Omitted if it ever fails validation.
  const auto valance=buildShowcaseStallValance(x,c);
  if(showcaseValid(valance,kShowcaseValanceBudget)) {
   for(const auto& p:valance.parts) m.parts.push_back(p);
  }
 }
 // Living Worcester PR2: multi-establishment hall, honest states.
 // The four decorative stalls are shuttered (horizontal slats, a
 // closed shape); the centre stall is the open Kuru Kuru counter
 // with a hanging sign panel and menu rails, so functional and
 // decorative frontage differ by shape and text, never colour
 // alone. Decorative stalls get no prompt and no threshold claim.
 for(int i=0;i<5;i++) {
  const float x=kMarketSceneStallX[static_cast<std::size_t>(i)];
  if(i==2) {
   add.box(x,1.55f,-9.82f,1.1f,0.28f,0.04f,kKitMarketYellow); // centre sign panel
   add.box(x,1.55f,-9.77f,0.8f,0.05f,0.02f,kKitSignBacking); // sign bar, abstract
   add.box(x-0.9f,0.95f,-9.80f,0.35f,0.04f,0.03f,kKitMenuBoard); // menu rail left
   add.box(x+0.9f,0.95f,-9.80f,0.35f,0.04f,0.03f,kKitMenuBoard); // menu rail right
  } else {
   for(int s=0;s<4;s++)
    add.box(x,0.30f+0.30f*static_cast<float>(s),-9.80f,1.45f,0.06f,0.03f,kKitSteelBracket,kMatSteel); // shutter slat
  }
 }
 // The functional Green Street front door at (-4,7.8): open
 // doorframe, lintel sign panel, threshold mat (flat dressing
 // above), and a menu board beside it. The visible door, the
 // approach, the Confirm prompt, and the exterior return all
 // describe this one spot (entrance contract, section 8.2).
 for(float px:{-4.85f,-3.15f})
  add.box(px,1.1f,7.8f,0.09f,1.1f,0.09f,kKitMarketWood,kMatWood); // door posts
 add.box(-4.f,2.28f,7.8f,0.95f,0.10f,0.09f,kKitMarketWood,kMatWood); // lintel
 add.box(-4.f,2.55f,7.8f,0.85f,0.16f,0.04f,kKitMarketYellow); // sign panel
 add.box(-4.f,2.55f,7.85f,0.6f,0.04f,0.02f,kKitSignBacking); // sign bar, abstract
 add.box(-2.55f,0.75f,7.8f,0.34f,0.55f,0.04f,kKitMenuBoard); // menu board
 add.box(-2.55f,0.95f,7.85f,0.24f,0.03f,0.02f,kKitHistoryPanel); // menu bars
 add.box(-2.55f,0.75f,7.85f,0.24f,0.03f,0.02f,kKitHistoryPanel);
 add.box(-2.55f,0.55f,7.85f,0.24f,0.03f,0.02f,kKitHistoryPanel);
 // Planters with greenery (market-05.jpg gray planters) and bollards.
 // Stage D sculpts the planters into granite urns; the box + cone
 // below is the verbatim legacy fallback.
 auto planter=[&](float x,float z) {
  const auto sculpted=buildShowcasePlanter(x,z);
  if(showcaseValid(sculpted,kShowcasePlanterBudget)) {
   for(const auto& p:sculpted.parts) m.parts.push_back(p);
   return;
  }
  add.box(x,0.25f,z,0.3f,0.25f,0.3f,kKitGraniteCurb,kMatStone);
  m.parts.push_back(ModelPart{transformMesh(coneMesh(0.28f,0.5f,6),x,0.75f,z,0),
   kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage.rough,kMatFoliage.metal,kMatFoliage.tex});
 };
 planter(kMarketSceneFloorProps[0].x,kMarketSceneFloorProps[0].z);
 planter(-6.5f,-9.88f);
 auto bollard=[&](float x,float z) {
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.12f,0.6f,6),x,0.3f,z,0),
   kKitMarketYellow[0],kKitMarketYellow[1],kKitMarketYellow[2],kMatSteel.rough,kMatSteel.metal,kMatSteel.tex});
 };
 for(std::size_t i=1;i<kMarketSceneFloorProps.size();++i)
  bollard(kMarketSceneFloorProps[i].x,kMarketSceneFloorProps[i].z);
 return m;
}
// Counter props as a second cached static model: menu rails, bottles,
// tissue boxes, ticket machine, condiment tray, chopstick holders,
// napkin dispenser, back-bar shelf. All parts sit on the restaurant
// counter (z -4.5..-3.3, y >= 1.1); nothing touches the walkable floor.
inline Model buildMarketCounterPropsModel() {
 Model m;
 kitDetail::Adder add{m};
 // Menu rails along the counter top.
 add.box(-1.5f,1.22f,-8.98f,0.6f,0.03f,0.04f,kKitStainless,kMatStainless);
 add.box(1.5f,1.22f,-8.98f,0.6f,0.03f,0.04f,kKitStainless,kMatStainless);
 // Bottles on the counter top. Stage D sculpts them into
 // lathe-turned bottles with necks; the cylinder below is the
 // verbatim legacy fallback.
 const std::array<std::array<float,3>,6> bottleColours{{
  kMarketBottleGreen,kMarketBottleBrown,kKitGlassStorefront,
  kMarketBottleAmber,kMarketVegetableRed,kMarketBottleGreen}};
 const std::array<float,6> bottleX{{-2.2f,-1.4f,-0.6f,0.6f,1.4f,2.2f}};
 for(int i=0;i<6;i++) {
  const auto& c=bottleColours[static_cast<std::size_t>(i)];
  const auto bottle=buildShowcaseBottle(bottleX[static_cast<std::size_t>(i)],1.18f,-8.98f,c);
  if(showcaseValid(bottle,kShowcaseBottleBudget)) {
   for(const auto& p:bottle.parts) m.parts.push_back(p);
  } else {
   m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.07f,0.3f,6),bottleX[static_cast<std::size_t>(i)],1.33f,-8.98f,0),
    c[0],c[1],c[2],kMatGlass.rough,kMatGlass.metal,kMatGlass.tex});
  }
 }
 // Tissue boxes.
 for(float tx:{-1.8f,0.f,1.8f})
  add.box(tx,1.25f,-9.23f,0.28f,0.14f,0.18f,kMarketPaperWhite);
 // Customer-side ticket machine on the counter top.
 add.box(2.4f,1.4f,-9.08f,0.18f,0.22f,0.15f,kKitStainless,kMatStainless); // body
 add.box(2.4f,1.5f,-8.92f,0.12f,0.03f,0.02f,kKitSignBacking); // ticket slot
 add.box(2.4f,1.32f,-8.92f,0.05f,0.05f,0.02f,kMarketVegetableRed); // button
 // Condiment tray with two jars.
 add.box(-0.9f,1.22f,-9.33f,0.35f,0.03f,0.12f,kKitMarketWood,kMatWood); // tray
 for(float jx:{-1.1f,-0.7f})
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.06f,0.16f,6),jx,1.32f,-9.33f,0),
   kMarketBottleAmber[0],kMarketBottleAmber[1],kMarketBottleAmber[2],kMatGlass.rough,kMatGlass.metal,kMatGlass.tex});
 // Chopstick holders.
 for(float hx:{0.9f,1.15f})
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.05f,0.18f,6),hx,1.27f,-8.98f,0),
   kKitMarketWood[0],kKitMarketWood[1],kKitMarketWood[2],kMatWood.rough,kMatWood.metal,kMatWood.tex});
 // Napkin dispenser.
 add.box(-2.4f,1.28f,-9.18f,0.12f,0.1f,0.18f,kKitStainless,kMatStainless);
 // Back-bar shelf rails with jars, clear of the menu board (y 2.0..2.5)
 // and the counter ticket machine (x +/-0.3, y 0.4..1.94).
 add.box(-1.95f,1.85f,-9.68f,0.25f,0.03f,0.12f,kKitSteelBracket,kMatSteel); // shelves
 add.box(1.95f,1.85f,-9.68f,0.25f,0.03f,0.12f,kKitSteelBracket,kMatSteel);
 for(float jx:{-2.15f,-1.75f,1.75f,2.15f})
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.07f,0.2f,6),jx,1.95f,-9.68f,0),
   kKitGlassStorefront[0],kKitGlassStorefront[1],kKitGlassStorefront[2],kMatGlass.rough,kMatGlass.metal,kMatGlass.tex});
 return m;
}
} // namespace ramen

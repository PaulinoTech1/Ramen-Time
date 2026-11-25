// Market interior detail props (Sprint B, visual re-haul, stream c02).
// Companion to the w07 Market scene shell (gameplay/scenes/market_scene.h,
// read, not copied): the shell owns the hall, the north Green Street face,
// the five stall bays, and the counter-top props. This header owns the
// customer-side interior dressing only. It only ADDS geometry; it never
// moves gameplay. Frozen Market gameplay (03-scene-contract.md section 1,
// gameplay/world.h, gameplay/worcester_npcs.h): the counter AABB (blocks
// |x| < 2.95 at z < -8.38), Golden rematch trigger (-5,-2), Broth Broker
// trading floor (5,3), Green Hill Park examine (2,0), smiley plaque (0,2),
// valentine plaque (3,2), NPCs Mara (0,-2), Okafor (3,-2), Abernathy
// (-4,2), Silas (5,0), Geno (-3,4), the Cook and Mabel at the counter,
// west gate (-6.5,0), east gate (6.5,0), the 240 eggs, the 5 stalls.
// The Cook, Mabel, fortune panel, and cat panel have no fixed world
// trigger coordinates in the headers; they live at the counter (z < -8.38),
// so every prop here, at z >= -8.38, is clear of them by construction.
// No cars. No save format change. Graphics only.
//
// Reference gap (areas.md section 1): no Market interior photo exists.
// No CC-licensed interior photo was found on Commons. The design below
// is built from the Market exterior photos (market-04.jpg, market-05.jpg:
// curved yellow awning, vegetable illustrations, yellow window trim,
// gray planters, red flanking awnings), the audit, and the Kuru Kuru
// stall description in the Instagram Reel (chefs in white coats, broth
// ladled into paper bowls, toppings, torch-seared slices; social link in
// manifest.md, not downloaded). The interior is therefore an authored
// space in the exterior palette, not a photo reconstruction. If a
// reusable interior photo surfaces, the crate and lantern dressing is
// the part to re-check first.
//
// Placement rules (03-scene-contract.md global rules, and the placement
// rules in tests/visual_test_util.h, w22 copy, read-only):
// - Every prop vertex sits at z >= -8.38, clear of the counter zone.
//   The counter top and front face are w07 territory; nothing here
//   touches the counter, its top, or the diner row at z -7.78.
// - Every prop vertex sits at plan distance >= 2.0 from every radius-2
//   trigger and every NPC talk spot (talk radius 2), and >= 0.3 from
//   every gate plate. The test asserts this per vertex, not just per
//   prop center, so a wide prop cannot lean into a trigger ring.
// - Floor props stay out of the central gate-to-gate lane (z -1.2..1.2
//   below y 2.3), so the primary walking lane keeps its 2.4 clearance.
//   Floor props line the counter front (north strip, z about -7.93)
//   or the south and east edges, where the floor is clear.
// - Hanging lanterns hang at w07 lantern height (y 3.35, suspension
//   line to y 4.4, the truss line) above the crate stacks, at plan
//   positions that also clear every trigger and NPC.
// - The diner row (buildCounterModel: seated diners at x -1.8, -0.6,
//   0.6, 1.8, z -7.78) rules out stools at the counter: a stool under a
//   diner seat would sit inside Mara's and Okafor's talk radii. No
//   stools are built here.
// - Stall frames: the five stall fronts themselves are the w07 shell
//   (fascia bands at z -9.86). These frames stand on the customer side
//   of the counter as approach arches, because the counter zone plus
//   the Mara, Okafor, and Golden trigger rings leave no legal floor
//   for a frame at a stall front itself. Only two approach spots are
//   clear: (-2.5,-7.93) and (5.7,-7.93).
// - Menu board: a floor-standing easel, not the counter menu board
//   (buildCounterModel already has one at (0,2.25,-9.63)). Abstract
//   pale bars only; no readable real text is rendered anywhere.
// - Steam wisps are small pale boxes, an abstract steam marker, not
//   particles: the pipeline has no alpha or particle path for them.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "../mesh.h"
#include "../material_kit.h"
#include "market_showcase.h"
namespace ramen {
// Budget from 03-scene-contract.md section 1: counter props as a second
// cached model, target under 800 triangles. Stage F sculpts the
// dressing (turned posts, arched panels, lathe pot, sculpted lanterns)
// and the budget rises to 900 deliberately, recorded in DECISIONS.md;
// the combined model is 826 triangles, still far inside the cached
// vertex bound. This combined model is the counter-props companion
// to the w07 shell, not a second copy of it.
inline constexpr std::size_t kMarketInteriorBudget=900;
inline constexpr std::size_t kMarketInteriorMaxParts=48;
// Market interior palette. The vegetable colours are grounded in
// market-04.jpg (areas.md section 1: carrots, peppers, eggplant,
// tomato, radish, beet on the yellow awning). The steam pale is an
// invented abstract, not a photo colour.
inline constexpr std::array<float,3> kMarketInteriorCarrot{0.95f,0.55f,0.15f};
inline constexpr std::array<float,3> kMarketInteriorPepper{0.35f,0.60f,0.25f};
inline constexpr std::array<float,3> kMarketInteriorEggplant{0.45f,0.30f,0.55f};
inline constexpr std::array<float,3> kMarketInteriorTomato{0.85f,0.25f,0.15f};
inline constexpr std::array<float,3> kMarketInteriorSteam{0.88f,0.89f,0.88f};
// Frozen Market positions, for the placement test (03-scene-contract.md
// section 1, gameplay/world.h, gameplay/worcester_npcs.h). Radius-2
// triggers and NPC talk spots (talk radius 2) share one list here
// because the clearance rule is the same for both.
inline constexpr std::array<std::array<float,2>,5> kMarketInteriorTriggers{{
 {{-5.f,-2.f}}, // Golden rematch
 {{5.f,3.f}}, // Broth Broker trading floor
 {{2.f,0.f}}, // Green Hill Park examine
 {{0.f,2.f}}, // smiley plaque
 {{3.f,2.f}}, // valentine plaque
}};
inline constexpr std::array<std::array<float,2>,5> kMarketInteriorNpcTalkSpots{{
 {{0.f,-2.f}}, // Mara
 {{3.f,-2.f}}, // Okafor
 {{-4.f,2.f}}, // Abernathy
 {{5.f,0.f}}, // Silas
 {{-3.f,4.f}}, // Geno
}};
inline constexpr std::array<std::array<float,2>,2> kMarketInteriorGates{{
 {{-6.5f,0.f}}, // west gate
 {{6.5f,0.f}}, // east gate
}};
// Plan centres of the seven prop groups in the combined model, for the
// centre-based clearance check. The steam wisps share the hot crate
// stack centre, so they add no eighth centre.
inline constexpr std::array<std::array<float,2>,7> kMarketInteriorPropCentres{{
 {{-2.5f,-7.93f}}, // stall approach arch A
 {{5.7f,-7.93f}}, // stall approach arch B
 {{6.9f,-7.98f}}, // floor menu board easel
 {{-6.6f,2.5f}}, // produce crate stack, south-west
 {{7.f,1.5f}}, // hot crate stack, south-east
 {{-6.6f,2.5f}}, // hanging lantern over the produce stack
 {{7.f,1.5f}}, // hanging lantern over the hot stack
}};
// One stall approach arch: two turned posts, a crossbar along z, an
// arched south-facing sign panel hung from the crossbar, two hangers.
// The panel is a flat colour block; no lettering is rendered. Local
// space, base at y=0, front toward +z; place with the (x, z) centre.
// Stage F: the posts are lathe-turned (foot and capital swelling to
// 0.04, inside the legacy box envelope, so the north post still clears
// z -8.38) and the sign is an arched panel inside the legacy envelope.
// 6 parts, 146 triangles.
inline Model buildMarketStallFrame(float x,float z,const std::array<float,3>& signColour) {
 Model m;
 kitDetail::Adder add{m};
 // Posts at z -0.4 and +0.4 relative to the arch centre: the north
 // post stays clear of z -8.38 (its north face is at z -8.37).
 const auto post=latheMesh({{0.f,0.03f},{0.08f,0.04f},{0.15f,0.03f},{0.75f,0.03f},{0.82f,0.04f},{0.90f,0.03f}},4);
 add.mesh(transformMesh(post,x,0.f,z-0.4f,0),kKitMarketWood[0],kKitMarketWood[1],kKitMarketWood[2],kMatWood); // north post
 add.mesh(transformMesh(post,x,0.f,z+0.4f,0),kKitMarketWood[0],kKitMarketWood[1],kKitMarketWood[2],kMatWood); // south post
 add.box(x,1.8f,z,0.04f,0.04f,0.44f,kKitMarketWood,kMatWood); // crossbar
 add.mesh(transformMesh(archPanelMesh(0.5f,0.22f,0.08f,4,0.02f),x,1.35f,z,0),signColour[0],signColour[1],signColour[2]); // sign panel, flat colour
 add.box(x-0.2f,1.72f,z,0.01f,0.075f,0.01f,kKitSteelBracket,kMatSteel); // hangers
 add.box(x+0.2f,1.72f,z,0.01f,0.075f,0.01f,kKitSteelBracket,kMatSteel);
 return m;
}
// Produce crate stack: a bottom crate, a smaller top crate, and three
// sculpted vegetable tops on the upper crate (a carrot cone, a pepper
// ellipsoid, a tomato ellipsoid, inside the legacy box envelopes).
// With hot=true the top crate carries a lidded lathe-turned stainless
// pot instead of the vegetable tops; the steam wisps go above it
// separately. Cold stack: 84 triangles. Hot stack: 96 triangles.
inline Model buildMarketProduceCrates(float x,float z,bool hot) {
 Model m;
 kitDetail::Adder add{m};
 add.box(x,0.175f,z,0.25f,0.175f,0.2f,kKitMarketWood,kMatWood); // bottom crate
 add.box(x-0.05f,0.5f,z+0.05f,0.22f,0.15f,0.18f,kKitMarketWood,kMatWood); // top crate
 if(hot) {
  add.mesh(transformMesh(latheMesh({{0.f,0.10f},{0.03f,0.15f},{0.17f,0.16f},{0.21f,0.13f},{0.22f,0.13f}},6),x-0.05f,0.65f,z+0.05f,0),
   kKitStainless[0],kKitStainless[1],kKitStainless[2],kMatStainless); // pot
  add.box(x-0.05f,0.89f,z+0.05f,0.11f,0.02f,0.11f,kKitMarketWood,kMatWood); // lid
 } else {
  add.mesh(transformMesh(coneMesh(0.06f,0.08f,6),x-0.15f,0.69f,z+0.05f,0),kMarketInteriorCarrot[0],kMarketInteriorCarrot[1],kMarketInteriorCarrot[2]); // carrot top
  add.mesh(transformMesh(ellipsoidMesh(0.06f,0.04f,0.06f,3,4),x-0.05f,0.69f,z+0.05f,0),kMarketInteriorPepper[0],kMarketInteriorPepper[1],kMarketInteriorPepper[2]); // pepper top
  add.mesh(transformMesh(ellipsoidMesh(0.06f,0.04f,0.06f,3,4),x+0.05f,0.69f,z+0.05f,0),kMarketInteriorTomato[0],kMarketInteriorTomato[1],kMarketInteriorTomato[2]); // tomato top
 }
 return m;
}
// Steam wisps: three small pale ellipsoids rising with slight offsets,
// an abstract steam marker above the hot crate pot. 3 parts, 72
// triangles (Stage F: ellipsoids, inside the legacy box envelopes).
inline Model buildMarketSteamWisps(float x,float y,float z) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(ellipsoidMesh(0.06f,0.09f,0.06f,3,4),x,y,z,0),kMarketInteriorSteam[0],kMarketInteriorSteam[1],kMarketInteriorSteam[2]);
 add.mesh(transformMesh(ellipsoidMesh(0.06f,0.09f,0.06f,3,4),x-0.05f,y+0.2f,z+0.05f,0),kMarketInteriorSteam[0],kMarketInteriorSteam[1],kMarketInteriorSteam[2]);
 add.mesh(transformMesh(ellipsoidMesh(0.06f,0.09f,0.06f,3,4),x+0.05f,y+0.4f,z-0.05f,0),kMarketInteriorSteam[0],kMarketInteriorSteam[1],kMarketInteriorSteam[2]);
 return m;
}
// Floor-standing menu board easel: an arched-top dark board, three
// abstract pale bars on its south face, two legs, a base bar. No
// readable real text. 7 parts, 90 triangles (Stage F: the board is
// an arched panel inside the legacy box envelope).
inline Model buildMarketMenuBoard(float x,float z) {
 Model m;
 kitDetail::Adder add{m};
 add.mesh(transformMesh(archPanelMesh(0.9f,0.85f,0.15f,6,0.04f),x,0.35f,z,0),kKitMenuBoard[0],kKitMenuBoard[1],kKitMenuBoard[2]); // board
 add.box(x,1.1f,z+0.035f,0.3f,0.03f,0.0075f,kKitHistoryPanel); // pale bars
 add.box(x,0.85f,z+0.035f,0.25f,0.03f,0.0075f,kKitHistoryPanel);
 add.box(x,0.6f,z+0.035f,0.2f,0.03f,0.0075f,kKitHistoryPanel);
 add.box(x-0.35f,0.45f,z-0.05f,0.03f,0.45f,0.03f,kKitMarketWood,kMatWood); // legs
 add.box(x+0.35f,0.45f,z-0.05f,0.03f,0.45f,0.03f,kKitMarketWood,kMatWood);
 add.box(x,0.025f,z,0.4f,0.025f,0.075f,kKitMarketWood,kMatWood); // base bar
 return m;
}
// Hanging lantern over a crate stack: the sculpted showcase paper
// lantern (Stage D vocabulary), the same design as the w07 hall
// lanterns, gated by showcaseValid with the legacy warm lantern as
// the fallback. 4 parts, 96 triangles.
inline Model buildMarketHangingLantern(float x,float z) {
 const auto sculpted=buildShowcaseLantern();
 if(showcaseValid(sculpted,kShowcaseLanternBudget)) return transformModel(sculpted,x,3.35f,z,0.f);
 return transformModel(buildWarmLantern(),x,3.35f,z,0.f);
}
// Customer-side counter dressing: the two stall approach arches and
// the floor menu board easel. This is the dressing that can legally
// exist on the customer side of the counter: the counter top, the
// counter front face, and the diner row are w07 and base geometry, and
// the Mara, Okafor, and Golden rings leave no other floor for it.
// 19 parts, 382 triangles (Stage F: turned posts and arched panels).
inline Model buildMarketCounterDressing() {
 Model m;
 auto addModel=[&](const Model& part) {
  for(const auto& p:part.parts) m.parts.push_back(p);
 };
 addModel(buildMarketStallFrame(-2.5f,-7.93f,kKitMarketYellow)); // arch A, yellow
 addModel(buildMarketStallFrame(5.7f,-7.93f,kKitMarketRedAwning)); // arch B, red
 addModel(buildMarketMenuBoard(6.9f,-7.98f));
 return m;
}
// Combined Market interior detail props as one cached static model:
// counter dressing, two crate stacks, steam wisps above the hot pot,
// and two hanging lanterns over the stacks. 39 parts, 826 triangles,
// under the 900 counter-props budget (Stage F; the budget rises 800
// to 900 deliberately, recorded in DECISIONS.md). Merge into the counter-props
// cache slot beside the w07 counter props model (see the wiring
// snippet in the test report); it does not replace it.
inline Model buildMarketInteriorModel() {
 Model m;
 auto addModel=[&](const Model& part) {
  for(const auto& p:part.parts) m.parts.push_back(p);
 };
 addModel(buildMarketCounterDressing());
 addModel(buildMarketProduceCrates(-6.6f,2.5f,false)); // produce stack, south-west
 addModel(buildMarketProduceCrates(7.f,1.5f,true)); // hot stack, south-east
 addModel(buildMarketSteamWisps(7.f,1.05f,1.5f)); // steam above the hot pot
 addModel(buildMarketHangingLantern(-6.6f,2.5f));
 addModel(buildMarketHangingLantern(7.f,1.5f));
 return m;
}
} // namespace ramen

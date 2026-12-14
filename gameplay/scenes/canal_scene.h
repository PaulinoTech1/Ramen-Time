// Canal District scene (visual re-haul, Sprint B, stream w08).
// Builds the Blackstone Canal district on the new pipeline: a tight mill
// street canyon on the material kit (material_kit.h, read-only here).
// Recognition, from 03-scene-contract.md section 2 and
// reference/areas.md section 2: heavy brick mill frontage, narrow service
// passages, regular multi-pane steel window grids, staggered parapets,
// older 3-4 story masses, sporadic newer retail glazing at street level.
// The buried canal reads as a blue stone inlay tracing the canal alignment
// in the paving, not open water. There is no open water here.
//
// Provenance (reference/manifest.md): brick and steel palette from
// canal-02.jpg (CC BY 3.0,
// https://commons.wikimedia.org/wiki/File:BlackstoneCanal_082.jpg, canal
// stonework and towpath character) and canal-01.jpg (CC BY-SA 4.0,
// https://commons.wikimedia.org/wiki/File:Blackstone-Canal-Flood.jpg,
// canal water, stonework, flood character); street layout from
// osm-canal-z17.png (CC BY-SA 2.0, (c) OpenStreetMap contributors) and the
// public-domain USGS downtown aerial aerial-downtown.jpg. No Harding
// Street street-level photo exists in the pack; the canyon is built from
// the contract and the canal stonework photos, not from a street photo.
// All geometry is procedural (mesh.h primitives); no image is embedded.
//
// FACT CONFLICT, NOT RESOLVED HERE: the repo registry and the in-game
// Canal marker text state one lock count, the visual guide PDF states
// that NPS reports a different count (see 02-fact-register.md, Blackstone
// Canal). This scene picks no number: no plaque, sign, or comment in this
// file states a lock count. The pressure placard and the schematic signs
// below are blank coloured panels; their wording lives in examine text,
// never in rendered geometry.
//
// Frozen gameplay (world.h, worcester_npcs.h, historical_easter_eggs.h):
// nothing here moves a trigger, a gate, an NPC, or a collision boundary.
// Kettle Warden pressure house (5,-2), Tonkotsu Titan broth lab (-5,-2),
// Blackstone Canal examine (-5,2), canal marker egg (0,-2), NPCs Dev
// (-3,0), Vance (3,2), Priya (0,2), gates (-6.5,0) and (6.5,0). The canal
// examine stays west: Vance at (3,2) is exactly 2.0 from the old east
// canal spot (5,2), inside a radius-2 trigger, which is why the examine
// moved. Every opaque prop in this scene clears every radius-2 trigger
// by its bounding box and clears both gate plates by 0.3 or more; flat
// ground dressing (max height 0.05: the canal inlay, puddle stains, the
// access lid, drain grates) is paving, not an occluding prop, and is
// exempt from the trigger audit exactly like the existing blue paving in
// drawDistrict. No cars anywhere (canon). Graphics only: no save-format
// change, no gameplay change.
//
// Budgets (03-scene-contract.md section 2): facades plus storefront plus
// dressing plus inlay, one cached model per area, under 3,500 triangles;
// the 8 micro-prop kinds as instanced repeats, under 400 triangles.
// Cache: one combined static model per area, swapped into slot 0 on gate
// travel outside the Market (material_kit.h cache scheme); the draw path
// is a coordinator-applied native.cpp change, not part of this header.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "../material_kit.h"
namespace ramen {
// Budget caps from 03-scene-contract.md section 2 (triangles, static).
// Living Worcester PR3 raises this from 3,500: the Harding Kettle
// entrance porch at the functional trigger (section 8.2 entrance
// contract) plus shuttering the decorative doorway adds about 350
// triangles of static geometry. The porch is the venue's readable
// entrance; trimming it to fit the old cap would recreate the
// invisible-door defect. Static, cached, one model per area.
inline constexpr std::size_t kCanalSceneFacadeBudget=3900;
inline constexpr std::size_t kCanalSceneMicroPropsBudget=400;
inline constexpr std::size_t kCanalSceneMicroPropKinds=8;
// Facade planes sit outside the walk bounds (walk bounds x +/-7,
// z +/-9.28; facades at z about +/-10.28, DistrictWorld::buildingZ).
inline constexpr float kCanalSceneNorthZ=-10.28f;
inline constexpr float kCanalSceneSouthZ=10.28f;
// The buried canal trace in the paving runs along x at z=-2, through the
// canal marker egg (0,-2) and between the two boss houses, as flat blue
// stone. It is a design device, not a real street marking.
inline constexpr float kCanalSceneInlayZ=-2.f;
inline constexpr float kCanalSceneTriggerRadius=2.f;
inline constexpr float kCanalSceneGateClearance=0.3f;
// Blue stone inlay hue, grounded in the canal water and stonework of
// canal-01.jpg and canal-02.jpg (see provenance above).
inline constexpr std::array<float,3> kCanalInlayBlue{0.2f,0.42f,0.62f};
// Dark stain below a drain, for the puddle stains under the pressure
// house drain run.
inline constexpr std::array<float,3> kCanalStain{0.16f,0.17f,0.18f};
// Audit record: centre of every opaque prop in the scene, for the
// trigger and gate clearance tests. Flat ground dressing is not listed:
// it is paving, and the bounds check in the tests covers it by height.
struct CanalPropPlacement { float x; float z; const char* kind; };
inline constexpr std::array<CanalPropPlacement,30> kCanalScenePropPlacements{{
 // Micro-props, 8 kinds, 13 repeats.
 {5.5f,-9.48f,"drain"}, {-2.f,9.38f,"drain"},
 {-4.f,-10.08f,"meter"}, {4.f,10.08f,"meter"},
 {1.f,-10.08f,"plaque"}, {-1.f,10.08f,"plaque"},
 {-5.5f,-10.08f,"conduit"},
 {5.5f,-9.98f,"loading sill"},
 {2.f,-10.08f,"vent"},
 {1.f,-10.08f,"gutter"}, {-1.f,10.08f,"gutter"},
 {4.5f,-10.08f,"patched brick"}, {-4.5f,10.08f,"patched brick"},
 // Kettle Warden pressure house dressing, east facade face.
 {5.f,-10.03f,"vent hood"}, {5.f,-10.08f,"hood vent"},
 {4.2f,-10.03f,"gauge"}, {4.7f,-10.03f,"gauge"},
 {5.8f,-10.03f,"pipe"}, {6.1f,-10.03f,"pipe"},
 {3.6f,-10.03f,"lockwheel"}, {6.4f,-10.03f,"placard"},
 // Tonkotsu Titan broth lab dressing, west facade face.
 {-5.f,-10.03f,"service stair"}, {-6.2f,-9.78f,"access lid"},
 {-4.3f,-10.08f,"schematic signs"},
 // Facades and the service passage between the north mills.
 {-3.75f,-10.28f,"mill facade"}, {3.75f,-10.28f,"mill facade"},
 {0.f,10.28f,"storefront"}, {-4.5f,10.28f,"brick flank"}, {4.5f,10.28f,"brick flank"},
 {0.f,-10.18f,"service passage"},
}};
// The 8 micro-prop kinds, each present at least once in the placements.
inline constexpr std::array<const char*,kCanalSceneMicroPropKinds> kCanalMicroPropKinds{{
 "drain","meter","plaque","conduit","loading sill","vent","gutter","patched brick",
}};
namespace canalDetail {
inline void addBox(Model& m,float x,float y,float z,float hx,float hy,float hz,
                   const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
 m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
}
} // namespace canalDetail
// Two reusable industrial facades plus one storefront variant, with the
// service passage, the canal inlay, and granite curbs. The north mills
// are 6.5 wide each, centred at x -3.75 and 3.75, leaving a 1.0 wide
// service passage at x 0; the passage holds a recessed doorway. The south
// side is the storefront variant (5 wide, 2 stories, patched brick, new
// retail glazing band, projecting awning) flanked by 4-wide brick panels.
inline Model buildCanalFacadesModel() {
 Model m;
 auto place=[&](const Model& part,float x,float y,float z,float rotY=0.f) {
  for(const auto& p:transformModel(part,x,y,z,rotY).parts) m.parts.push_back(p);
 };
 // North mills: 4-story dark mill, 3-story soot-stained mill.
 place(buildBrickFacade(6.5f,4,BrickVariant::AgeDark,31),-3.75f,0,kCanalSceneNorthZ);
 place(buildBrickFacade(6.5f,3,BrickVariant::Soot,47),3.75f,0,kCanalSceneNorthZ);
 // Service passage doorway, recessed into the gap between the mills.
 place(buildRecessedDoorway(),0,0,-10.18f);
 // Living Worcester PR3: that recessed doorway is decorative
 // frontage, not an entrance. Closed shutter slats across it (a
 // closed shape, not colour) keep it from outranking the
 // functional Harding Kettle entrance porch at the trigger.
 for(int s=0;s<5;s++)
  canalDetail::addBox(m,0,0.35f+0.38f*static_cast<float>(s),-10.02f,0.42f,0.07f,0.03f,kKitSteelBracket,kMatSteel);
 // South storefront variant plus brick flanks, facing the street.
 place(buildBrickFacade(5.f,2,BrickVariant::Patched,59),0,0,kCanalSceneSouthZ,3.14159f);
 place(buildBrickFacade(4.f,2,BrickVariant::AgeLight,71),-4.5f,0,kCanalSceneSouthZ,3.14159f);
 place(buildBrickFacade(4.f,2,BrickVariant::AgeDark,83),4.5f,0,kCanalSceneSouthZ,3.14159f);
 // Newer retail glazing at street level on the storefront, with a
 // projecting awning over it.
 canalDetail::addBox(m,0,1.0f,10.1f,2.2f,0.55f,0.03f,kKitGlassStorefront,kMatGlass);
 place(buildAwning(3.f),0,1.6f,10.13f);
 // Buried canal trace: flat blue stone inlay with granite edge strips.
 canalDetail::addBox(m,0,0.01f,kCanalSceneInlayZ,7.f,0.01f,0.25f,kCanalInlayBlue,kMatStone);
 canalDetail::addBox(m,0,0.008f,kCanalSceneInlayZ-0.3f,7.f,0.008f,0.05f,kKitGraniteCurb,kMatStone);
 canalDetail::addBox(m,0,0.008f,kCanalSceneInlayZ+0.3f,7.f,0.008f,0.05f,kKitGraniteCurb,kMatStone);
 // Granite curbs along both facade bases, split at the passage gap.
 for(float side:{-1.f,1.f}) {
  canalDetail::addBox(m,side*3.75f,0.06f,-10.03f,3.25f,0.06f,0.06f,kKitGraniteCurb,kMatStone);
  canalDetail::addBox(m,side*3.75f,0.06f,10.03f,3.25f,0.06f,0.06f,kKitGraniteCurb,kMatStone);
 }
 return m;
}
// Kettle Warden pressure house dressing, east end of the north facade
// face (z about -10.03, 8.03 or more from the pressure house trigger at
// (5,-2)): thermally stained vent hood, boiler gauges, jacketed pipes,
// lockwheel, pressure placard, puddle stains below the drain run. The
// placard is a blank panel; its wording lives in examine text.
// Living Worcester PR3: the functional entrance of The Harding
// Kettle at its real trigger (5,-2), which the east gate guards.
// An open industrial porch: steel posts, lintel, hanging kettle
// silhouette sign, gauge dials on the posts, a menu board beside
// the approach, threshold mat, and steam puffs over the lintel.
// Long cue: kettle silhouette and steam. Medium: porch frame and
// sign panel. Short: mat, menu board, and the Confirm prompt at
// the same spot. The frame is open (visual only, no collision);
// the approach lane between the posts stays clear. This geometry
// intentionally sits inside the pressure-house trigger radius:
// the visible door and the interaction zone are the same place
// (Boss doc section 8.2), which is the one documented exception
// to the prop-clearance audit in the tests.
inline Model buildCanalKettleEntranceModel() {
 Model m;
 kitDetail::Adder add{m};
 for(float px:{4.1f,5.9f}) {
  add.box(px,1.15f,-2.9f,0.09f,1.15f,0.09f,kKitSteelBracket,kMatSteel); // porch posts
  add.box(px,1.35f,-2.79f,0.11f,0.11f,0.02f,kKitHistoryPanel); // gauge dial
  add.box(px,1.35f,-2.76f,0.06f,0.012f,0.01f,kKitBrickSoot); // gauge needle
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.05f,2.3f,8),px+(px<5.f?-0.22f:0.22f),1.15f,-2.9f,0),
   kKitIndustryConduit[0],kKitIndustryConduit[1],kKitIndustryConduit[2],kMatSteel.rough,kMatSteel.metal,kMatSteel.tex}); // side pipes
 }
 add.box(5.f,2.38f,-2.9f,1.0f,0.10f,0.09f,kKitSteelBracket,kMatSteel); // lintel
 add.box(5.f,2.72f,-2.9f,0.85f,0.20f,0.04f,kKitSignPlaque); // sign panel
 // Hanging kettle silhouette under the lintel: body, lid, spout,
 // handle bar. Shape reads in grayscale; no colour claim.
 add.box(5.f,1.98f,-2.9f,0.30f,0.24f,0.05f,kKitBrickSoot);
 add.box(5.f,2.26f,-2.9f,0.16f,0.05f,0.05f,kKitBrickSoot);
 add.box(5.38f,2.05f,-2.9f,0.12f,0.05f,0.05f,kKitBrickSoot);
 add.box(5.f,2.16f,-2.9f,0.34f,0.03f,0.03f,kKitSteelBracket,kMatSteel);
 // Menu board beside the approach, east of the porch.
 add.box(6.45f,0.75f,-2.9f,0.34f,0.55f,0.04f,kKitMenuBoard);
 add.box(6.45f,0.95f,-2.85f,0.24f,0.03f,0.02f,kKitHistoryPanel);
 add.box(6.45f,0.75f,-2.85f,0.24f,0.03f,0.02f,kKitHistoryPanel);
 add.box(6.45f,0.55f,-2.85f,0.24f,0.03f,0.02f,kKitHistoryPanel);
 // Threshold mat at the trigger centre, flat paving.
 add.box(5.f,0.02f,-2.f,0.6f,0.02f,0.35f,kCanalStain);
 // Steam puffs over the lintel, staggered heights.
 add.box(4.7f,3.05f,-2.9f,0.16f,0.12f,0.16f,kKitHistoryPanel);
 add.box(5.05f,3.28f,-2.9f,0.20f,0.14f,0.20f,kKitHistoryPanel);
 add.box(5.42f,3.02f,-2.9f,0.14f,0.10f,0.14f,kKitHistoryPanel);
 return m;
}
inline Model buildCanalPressureHouseModel() {
 Model m;
 kitDetail::Adder add{m};
 // Thermally stained vent hood with a slatted vent below it.
 add.box(5.f,1.9f,-10.03f,0.6f,0.35f,0.15f,kKitBrickSoot);
 add.box(5.f,1.55f,-9.98f,0.65f,0.05f,0.2f,kKitSteelBracket,kMatSteel);
 auto vent=buildVent();
 for(const auto& p:transformModel(vent,5.f,1.2f,-10.08f,0.f).parts) m.parts.push_back(p);
 // Boiler gauges: two dial faces with needles.
 for(float gx:{4.2f,4.7f}) {
  add.box(gx,1.0f,-10.03f,0.09f,0.09f,0.03f,kKitHistoryPanel);
  add.box(gx,1.0f,-9.99f,0.05f,0.01f,0.02f,kKitBrickSoot);
 }
 // Jacketed pipes with bands, running up the facade face.
 for(float px:{5.8f,6.1f}) {
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.07f,2.2f,8),px,1.1f,-10.03f,0),
   kKitIndustryConduit[0],kKitIndustryConduit[1],kKitIndustryConduit[2],kMatSteel.rough,kMatSteel.metal,kMatSteel.tex});
  add.box(px,0.6f,-10.03f,0.1f,0.025f,0.1f,kKitSteelBracket,kMatSteel);
  add.box(px,1.6f,-10.03f,0.1f,0.025f,0.1f,kKitSteelBracket,kMatSteel);
 }
 // Lockwheel: rim, hub, two spokes, flat against the facade face.
 add.box(3.6f,1.0f,-10.03f,0.225f,0.225f,0.02f,kKitSteelSash,kMatSteel);
 add.box(3.6f,1.0f,-10.0f,0.05f,0.05f,0.02f,kKitSteelBracket,kMatSteel);
 add.box(3.6f,1.0f,-10.01f,0.2f,0.025f,0.02f,kKitSteelBracket,kMatSteel);
 add.box(3.6f,1.0f,-10.01f,0.025f,0.2f,0.02f,kKitSteelBracket,kMatSteel);
 // Pressure placard, blank panel (see the lock-count note above).
 add.box(6.4f,1.3f,-10.03f,0.2f,0.25f,0.03f,kKitSignPlaque);
 // Puddle stains below the drain run, flat on the paving.
 add.box(4.9f,0.006f,-9.53f,0.35f,0.006f,0.25f,kCanalStain);
 add.box(6.1f,0.006f,-9.53f,0.3f,0.006f,0.2f,kCanalStain);
 return m;
}
// Tonkotsu Titan broth lab dressing, west end of the north facade face
// (2.05 or more from the broth lab trigger at (-5,-2)): battered lower
// service stair, riveted access lid, schematic signs. The signs are
// blank panels; their wording lives in examine text.
inline Model buildCanalBrothLabModel() {
 Model m;
 kitDetail::Adder add{m};
 // Battered lower service stair, steps descending toward the street.
 auto stair=buildStairStoop();
 for(const auto& p:transformModel(stair,-5.f,0,-10.03f,0.f).parts) m.parts.push_back(p);
 // Riveted access lid, flat on the paving west of the stair.
 m.parts.push_back(ModelPart{transformMesh(cylinderMesh(0.35f,0.04f,8),-6.2f,0.02f,-9.78f,0),
  kKitSteelGrate[0],kKitSteelGrate[1],kKitSteelGrate[2],kMatSteel.rough,kMatSteel.metal,kMatSteel.tex});
 for(float rx:{-1.f,1.f}) for(float rz:{-1.f,1.f})
  add.box(-6.2f+rx*0.25f,0.04f,-9.78f+rz*0.25f,0.03f,0.005f,0.03f,kKitSteelSash,kMatSteel);
 // Schematic signs, two blank panels stacked on the facade face.
 add.box(-4.3f,1.2f,-10.08f,0.3f,0.35f,0.02f,kKitHistoryPanel);
 add.box(-4.3f,1.7f,-10.08f,0.3f,0.25f,0.02f,kKitHistoryPanel);
 return m;
}
// The 8 micro-props as instanced repeats: drain, meter, plaque, conduit,
// loading sill, vent, gutter, patched brick. Every repeat sits on a
// facade face or flat on the paving, clear of every radius-2 trigger and
// both gate plates (see kCanalScenePropPlacements).
inline Model buildCanalMicroPropsModel() {
 Model m;
 auto place=[&](const Model& part,float x,float y,float z,float rotY=0.f) {
  for(const auto& p:transformModel(part,x,y,z,rotY).parts) m.parts.push_back(p);
 };
 // Drain grates, flat on the paving.
 place(buildDrainGrille(),5.5f,0,-9.48f);
 place(buildDrainGrille(),-2.f,0,9.38f);
 // Meters on the facade faces.
 canalDetail::addBox(m,-4.f,0.3f,-10.08f,0.12f,0.3f,0.03f,kKitSteelBracket,kMatSteel);
 canalDetail::addBox(m,4.f,0.3f,10.08f,0.12f,0.3f,0.03f,kKitSteelBracket,kMatSteel);
 // Wall plaques, blank panels.
 canalDetail::addBox(m,1.f,0.4f,-10.08f,0.2f,0.25f,0.015f,kKitSignPlaque);
 canalDetail::addBox(m,-1.f,0.4f,10.08f,0.2f,0.25f,0.015f,kKitSignPlaque);
 // Conduit run up the west facade face.
 place(buildConduitRun(),-5.5f,0,-10.08f);
 // Loading sill and hoist on the east facade face.
 place(buildLoadingSillHoist(),5.5f,0,-9.98f);
 // Vent on the north facade face.
 place(buildVent(),2.f,1.5f,-10.08f);
 // Gutters along both facade faces.
 place(buildGutter(4.f),1.f,0.05f,-10.08f);
 place(buildGutter(4.f),-1.f,0.05f,10.08f);
 // Patched brick on both facade faces.
 canalDetail::addBox(m,4.5f,0.5f,-10.08f,0.3f,0.25f,0.03f,kKitBrickPatched,kMatBrick);
 canalDetail::addBox(m,-4.5f,0.5f,10.08f,0.3f,0.25f,0.03f,kKitBrickPatched,kMatBrick);
 return m;
}
// One combined static model per area: facades, both boss dressings, and
// the micro-props. Cached per area, swapped into slot 0 on gate travel
// outside the Market (see the cache scheme in material_kit.h).
inline Model buildCanalSceneModel() {
 Model m=buildCanalFacadesModel();
 for(const auto& part:{buildCanalPressureHouseModel(),buildCanalBrothLabModel(),buildCanalMicroPropsModel(),buildCanalKettleEntranceModel()})
  for(const auto& p:part.parts) m.parts.push_back(p);
 return m;
}
} // namespace ramen

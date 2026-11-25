// Portland Street scene (visual re-haul, Sprint B, stream 11, P1).
// Builds Portland Street on the new pipeline (mesh.h UVs, material_kit.h
// PBR-lite params) as three cached static models: the Printers Building
// side elevation, the Union Station vista, and the ledger office plus
// rail platform dressing. Graphics only: no save format change, no
// gameplay change, no moved trigger, gate, NPC, or walk bound.
//
// Recognition (03-scene-contract.md section 5, reference areas.md
// section 5): contrast. A deep red-brown seven-story brick printing
// block with a repetitive steel-sash rhythm on the north side, a bright
// pale classical Union Station vista in the distance on the south-east
// side. The street stays compact; the station is a reduced silhouette
// at a believable distance, never a full facade across the street.
//
// Provenance (reference/manifest.md, gathered 2026-11-10):
// - Printers Building brick, window rhythm, concrete frame, recessed
//   loading bay, street-level entrance: portland-04.jpg, CC BY-SA 4.0,
//   https://commons.wikimedia.org/wiki/File:WorcesterMA_PrintersBuilding.jpg
// - Union Station pale white terra-cotta classical mass, twin towers,
//   plaza: portland-02.jpg, CC BY 3.0,
//   https://commons.wikimedia.org/wiki/File:Union_Station,_Worcester_MA.jpg
//   and portland-06.jpg, public domain (Library of Congress),
//   https://commons.wikimedia.org/wiki/File:Union_Station,_Worcester_MA_-_LOC_4a24291a.jpg
// - Printers Building entrance glass doors: portland-05.webp, web photo
//   with no CC license, private-build use only per Boss direction; it
//   must be re-sourced before any distribution.
// - Street layout: osm-portland-z17.png, CC BY-SA 2.0, (c)
//   OpenStreetMap contributors.
// Colours below are flat RGB per part (the kit convention); the base
// colour carries the hue and the atlas tile carries the detail. No
// texture is loaded from a file, so the game stays offline-first.
//
// Placement rules, all enforced by tests/portland_scene_tests.cpp:
// - Facades sit outside the walk bounds (z about +/-10.28, world.h
//   DistrictWorld::buildingZ). The vista sits further out (z 11.08) so
//   it reads as distant, behind the south facade line.
// - No prop footprint sits inside a radius-2 trigger, and no prop
//   sits within 0.3 of a gate plate. The south sidewalk is split
//   around the south gate plate (x -1..1, z 8.68..9.88 in native.cpp
//   drawDistrict), leaving a 0.2 gap on each side.
// - The Union examine (5,-2) and the rail platform (5,2) are 4.0
//   apart and the east gate (6.5,0) is 2.5 from the Union examine;
//   the platform dressing hugs the south facade (z 9.73 and out),
//   at least 7.73 from the rail platform trigger.
// - No cars, parked cars, traffic, or car props anywhere (canon).
// - The Technocopia entrance (44 Portland Street) is the recessed
//   glass doorway in the Printers Building north facade at x 2,
//   with a low stoop at (2,-9.98). It does not move: entry stays an
//   interaction, world.h enterTechnocopiaLobby.
#pragma once
#include <array>
#include <cstddef>
#include "../material_kit.h"
#include "../world.h"
namespace ramen {
// Budgets from 03-scene-contract.md section 5 (triangles, static cached).
inline constexpr std::size_t kPortlandPrintersBudget=2000;
inline constexpr std::size_t kPortlandStationBudget=400;
inline constexpr std::size_t kPortlandDressingBudget=600;
inline constexpr std::size_t kPortlandTotalBudget=3000; // matches kKitAreaBudgets[PortlandStreet]
// Portland palette. Brick and station colours are grounded in the
// pack images listed above; the rest reuse the kit palette.
inline constexpr std::array<float,3> kPortlandBrickDeep{0.38f,0.18f,0.13f}; // deep red-brown brick, portland-04.jpg
inline constexpr std::array<float,3> kPortlandBrick{0.45f,0.22f,0.17f}; // red-brown brick, portland-04.jpg (kKitBrickAgeDark)
inline constexpr std::array<float,3> kPortlandConcrete{0.62f,0.60f,0.56f}; // concrete structural frame, portland-04.jpg
inline constexpr std::array<float,3> kPortlandStationPale{0.88f,0.86f,0.80f}; // pale white terra-cotta, portland-02.jpg
inline constexpr std::array<float,3> kPortlandStationDark{0.25f,0.22f,0.20f}; // station entry shadow, portland-02.jpg
inline constexpr std::array<float,3> kPortlandBrass{0.75f,0.60f,0.25f}; // brass label slots
inline constexpr std::array<float,3> kPortlandLedgerPaper{0.88f,0.84f,0.70f}; // ledger pages behind glass
inline constexpr std::array<float,3> kPortlandLedgerSpineA{0.45f,0.20f,0.15f}; // ledger spines
inline constexpr std::array<float,3> kPortlandLedgerSpineB{0.20f,0.30f,0.25f};
inline constexpr std::array<float,3> kPortlandLedgerSpineC{0.30f,0.25f,0.45f};
inline constexpr std::array<float,3> kPortlandDrawerWood{0.45f,0.30f,0.16f}; // municipal file drawers (kKitMarketWood)
// Printers Building geometry: 14 wide (x -7..7), 7 stories, plinth
// 0.6 plus 7 stories of 0.85, parapet to 6.85. North facade, z -10.28,
// front toward +z (the street).
inline constexpr float kPortlandPrintersWidth=14.f;
inline constexpr float kPortlandPrintersPlinth=0.6f;
inline constexpr float kPortlandPrintersStoryH=0.85f;
inline constexpr int kPortlandPrintersStories=7;
inline constexpr float kPortlandPrintersFacadeZ=-10.28f;
inline constexpr float kPortlandEntranceX=2.f; // Technocopia entrance, 44 Portland Street
inline constexpr float kPortlandLoadingBayX=-3.5f;
// Union Station vista geometry: reduced silhouette, centre x 4,
// z 11.08 (behind the south facade line), 5 wide, under 3 high.
inline constexpr float kPortlandStationX=4.f;
inline constexpr float kPortlandStationZ=11.08f;
// A placed prop footprint (ground rect) for the clearance audit.
// Every part of the scene that reaches the ground is listed here;
// facade parts share their facade footprint. The tests check each
// rect against every radius-2 trigger and every gate plate.
struct PortlandPropFootprint { const char* name; float x; float z; float hx; float hz; };
inline constexpr std::array<PortlandPropFootprint,15> kPortlandPropFootprints{{
 {"printers facade",0.f,-10.28f,7.f,0.25f},
 {"technocopia entrance stoop",2.f,-9.98f,0.7f,0.25f},
 {"loading bay",-3.5f,-10.28f,1.2f,0.3f},
 {"union station vista",4.f,11.08f,2.5f,0.25f},
 {"ledger office window",-5.f,10.28f,1.1f,0.2f},
 {"ledger file drawers",-3.6f,10.03f,0.6f,0.3f},
 {"south sidewalk west",-4.1f,9.98f,2.9f,0.25f},
 {"south sidewalk east",4.1f,9.98f,2.9f,0.25f},
 {"north sidewalk",0.f,-9.98f,7.f,0.25f},
 {"rail platform metal strip",5.f,9.98f,2.f,0.12f},
 {"platform warning marker west",3.4f,9.98f,0.15f,0.15f},
 {"platform warning marker east",6.3f,9.98f,0.15f,0.15f},
 {"platform wayfinding sign west",4.f,10.08f,0.4f,0.1f},
 {"platform wayfinding sign east",6.f,10.08f,0.4f,0.1f},
 {"platform stair edge",5.f,9.83f,0.9f,0.1f},
}};
namespace portlandDetail {
struct Adder {
 Model& m;
 void box(float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
};
} // namespace portlandDetail
// The Printers Building side elevation as one cached model, under
// 2,000 triangles. The window rhythm uses 2 to 3 repeated module
// variants across 7 bays and 6 window rows (42 windows): variant A is
// frame plus glass, variant B adds a vertical mullion, variant C adds
// a sill. The variant is (bay + row) % 3, so the rhythm repeats
// without a per-window bespoke part. Ground floor holds the recessed
// loading bay (west) and the Technocopia entrance (east); window rows
// start at story 1, so neither ground-floor opening breaks the rhythm.
inline Model buildPrintersBuildingModel() {
 Model m;
 portlandDetail::Adder add{m};
 const float z=kPortlandPrintersFacadeZ;
 const float h=kPortlandPrintersPlinth+static_cast<float>(kPortlandPrintersStories)*kPortlandPrintersStoryH; // 6.55
 const float cy=kPortlandPrintersPlinth+h/2.f-kPortlandPrintersPlinth/2.f; // panel centre y, 3.575
 // Brick shell: main panel, parapet, cornice, plinth.
 add.box(0,cy,z,7.f,(h-kPortlandPrintersPlinth)/2.f,0.15f,kPortlandBrickDeep,kMatBrick); // main panel
 add.box(0,h+0.15f,z,7.f,0.15f,0.18f,kPortlandConcrete,kMatStone); // parapet
 add.box(0,h-0.2f,z-0.0f,7.f,0.08f,0.22f,kPortlandConcrete,kMatStone); // cornice
 add.box(0,0.3f,z,7.f,0.3f,0.2f,kPortlandConcrete,kMatStone); // plinth
 // Concrete structural frame: 8 piers at the bay boundaries, proud
 // of the brick face, plus 6 floor bands at the story boundaries.
 for(int i=0;i<8;i++) {
  const float x=-7.f+2.f*static_cast<float>(i);
  add.box(x,cy,z+0.18f,0.12f,(h-kPortlandPrintersPlinth)/2.f,0.06f,kPortlandConcrete,kMatStone); // piers
 }
 for(int s=1;s<7;s++) add.box(0,kPortlandPrintersPlinth+static_cast<float>(s)*kPortlandPrintersStoryH,z+0.18f,7.f,0.06f,0.06f,kPortlandConcrete,kMatStone); // floor bands
 // Recessed loading bay (west ground floor): dark recess, steel door, lintel.
 add.box(kPortlandLoadingBayX,0.9f,z+0.1f,1.1f,0.9f,0.1f,kKitSteelSash,kMatSteel); // recess, dark
 add.box(kPortlandLoadingBayX,0.85f,z+0.18f,0.8f,0.85f,0.05f,kKitSteelBracket,kMatSteel); // door
 add.box(kPortlandLoadingBayX,1.85f,z+0.18f,1.2f,0.08f,0.08f,kPortlandConcrete,kMatStone); // lintel
 // Technocopia entrance (44 Portland Street, east ground floor):
 // recessed glass doorway with concrete jambs and a low stoop.
 add.box(kPortlandEntranceX,0.9f,z+0.1f,0.9f,0.9f,0.1f,kKitSteelSash,kMatSteel); // recess, dark
 add.box(kPortlandEntranceX-0.95f,0.9f,z+0.18f,0.1f,0.9f,0.08f,kPortlandConcrete,kMatStone); // jambs
 add.box(kPortlandEntranceX+0.95f,0.9f,z+0.18f,0.1f,0.9f,0.08f,kPortlandConcrete,kMatStone);
 add.box(kPortlandEntranceX,0.85f,z+0.18f,0.65f,0.85f,0.05f,kKitGlassStorefront,kMatGlass); // glass door, portland-05.webp
 add.box(kPortlandEntranceX,0.075f,-9.98f,0.7f,0.075f,0.25f,kPortlandConcrete,kMatStone); // stoop
 // Window rhythm: 7 bays (x -6..6 step 2), 6 rows (stories 1..6).
 for(int row=1;row<7;row++) {
  const float y=kPortlandPrintersPlinth+static_cast<float>(row)*kPortlandPrintersStoryH+kPortlandPrintersStoryH/2.f;
  for(int bay=0;bay<7;bay++) {
   const float x=-6.f+2.f*static_cast<float>(bay);
   const int variant=(bay+row)%3;
   add.box(x,y,z+0.16f,0.55f,0.38f,0.03f,kKitSteelSash,kMatSteel); // steel-sash frame
   add.box(x,y,z+0.17f,0.47f,0.31f,0.02f,kKitGlassUpperSash,kMatGlass); // glass
   if(variant==1) add.box(x,y,z+0.19f,0.03f,0.31f,0.02f,kKitSteelSash,kMatSteel); // vertical mullion
   if(variant==2) add.box(x,y-0.41f,z+0.19f,0.6f,0.04f,0.06f,kKitSteelGrate,kMatSteel); // sill with flashing
  }
 }
 return m;
}
// The Union Station vista as a background silhouette, under 400
// triangles. Pale classical mass with a central pediment, twin towers,
// an arched entry, and a five-column colonnade, all at a reduced
// scale (5 wide, under 3 high) behind the south facade line. It is a
// vista, not a building the player can enter or walk to.
inline Model buildUnionStationVistaModel() {
 Model m;
 portlandDetail::Adder add{m};
 const float x=kPortlandStationX, z=kPortlandStationZ;
 add.box(x,0.15f,z,2.5f,0.15f,0.2f,kPortlandStationPale,kMatStone); // base
 add.box(x,1.15f,z,2.5f,1.0f,0.2f,kPortlandStationPale,kMatStone); // main mass
 add.box(x,2.3f,z,0.9f,0.15f,0.22f,kPortlandStationPale,kMatStone); // central pediment
 add.box(x-2.f,1.9f,z,0.45f,0.9f,0.22f,kPortlandStationPale,kMatStone); // twin towers
 add.box(x+2.f,1.9f,z,0.45f,0.9f,0.22f,kPortlandStationPale,kMatStone);
 add.box(x-2.f,2.85f,z,0.5f,0.1f,0.24f,kPortlandStationPale,kMatStone); // tower caps
 add.box(x+2.f,2.85f,z,0.5f,0.1f,0.24f,kPortlandStationPale,kMatStone);
 add.box(x,0.75f,z-0.18f,0.5f,0.6f,0.05f,kPortlandStationDark); // arched entry, street side
 add.box(x,2.15f,z,2.5f,0.08f,0.22f,kPortlandStationPale,kMatStone); // cornice
 add.box(x,1.9f,z-0.18f,0.25f,0.25f,0.03f,kPortlandStationDark); // clock disc
 for(int i=0;i<5;i++) add.box(x-1.8f+0.9f*static_cast<float>(i),1.0f,z-0.18f,0.08f,0.85f,0.05f,kPortlandStationPale,kMatStone); // colonnade
 return m;
}
// Ledger office and rail platform dressing as one cached model,
// under 600 triangles. The ledger dressing hugs the south facade at
// the west end (framed window with ledgers behind glass, brass label
// slots, municipal file drawers); the platform dressing hugs the
// south facade at the east end (sidewalk split around the south gate,
// rail platform metal strip, low warning markers, wayfinding signs,
// concrete stair edge). A north sidewalk runs along the Printers
// Building. Every dressing piece sits at z 4.25 or further out, so
// none enters a radius-2 trigger.
inline Model buildPortlandDressingModel() {
 Model m;
 portlandDetail::Adder add{m};
 // Ledger office window: frame, fogged glass, three ledger spines
 // behind the glass, three brass label slots, sill.
 add.box(-5.f,1.1f,10.28f,1.1f,0.9f,0.1f,kKitSteelSash,kMatSteel); // frame
 add.box(-5.f,1.1f,10.16f,0.95f,0.75f,0.03f,kKitGlassFogged,kMatGlass); // glass
 const std::array<std::array<float,3>,3> spines{{kPortlandLedgerSpineA,kPortlandLedgerSpineB,kPortlandLedgerSpineC}};
 for(int i=0;i<3;i++) {
  const float x=-5.6f+0.6f*static_cast<float>(i);
  add.box(x,0.9f,10.2f,0.18f,0.35f,0.05f,spines[static_cast<std::size_t>(i)]); // ledger spines
  add.box(x,0.55f,10.14f,0.15f,0.04f,0.02f,kPortlandBrass); // brass label slots
 }
 add.box(-5.f,0.18f,10.18f,1.15f,0.05f,0.12f,kKitGraniteCurb,kMatStone); // sill
 // Municipal file drawers: cabinet plus four drawer fronts.
 add.box(-3.6f,0.5f,10.03f,0.6f,0.5f,0.3f,kPortlandDrawerWood,kMatWood); // cabinet
 for(int i=0;i<4;i++) add.box(-3.6f,0.15f+0.23f*static_cast<float>(i),9.74f,0.5f,0.18f,0.03f,kPortlandLedgerPaper); // drawer fronts
 // Sidewalks: south split around the south gate plate, north along
 // the Printers Building. All flat (0.04 high), like the kit paver
 // crosswalk, so they never block a walking lane.
 add.box(-4.1f,0.02f,9.98f,2.9f,0.02f,0.25f,kKitGroundSidewalk,kMatGround); // south sidewalk west
 add.box(4.1f,0.02f,9.98f,2.9f,0.02f,0.25f,kKitGroundSidewalk,kMatGround); // south sidewalk east
 add.box(0.f,0.02f,-9.98f,7.f,0.02f,0.25f,kKitGroundSidewalk,kMatGround); // north sidewalk
 // Rail platform: metal strip, low warning markers, wayfinding
 // signs, concrete stair edge.
 add.box(5.f,0.045f,9.98f,2.f,0.025f,0.12f,kKitStainless,kMatStainless); // platform metal strip
 add.box(3.4f,0.06f,9.98f,0.15f,0.06f,0.15f,kKitSafetyYellow); // low warning markers
 add.box(6.3f,0.06f,9.98f,0.15f,0.06f,0.15f,kKitSafetyYellow);
 add.box(4.f,0.7f,10.08f,0.05f,0.7f,0.05f,kKitSteelBracket,kMatSteel); // wayfinding sign posts
 add.box(6.f,0.7f,10.08f,0.05f,0.7f,0.05f,kKitSteelBracket,kMatSteel);
 add.box(4.f,1.35f,10.08f,0.4f,0.25f,0.03f,kKitHistoryPanel); // wayfinding sign boards
 add.box(6.f,1.35f,10.08f,0.4f,0.25f,0.03f,kKitHistoryPanel);
 add.box(5.f,0.08f,9.83f,0.9f,0.08f,0.1f,kPortlandConcrete,kMatStone); // concrete stair edge
 return m;
}
// The whole Portland Street scene: one combined static model per
// area, swapped into the static slot on gate travel (material_kit.h
// cache slot scheme). Triangle budget 3,000 total.
inline Model buildPortlandSceneModel() {
 Model out=buildPrintersBuildingModel();
 for(const auto& p:buildUnionStationVistaModel().parts) out.parts.push_back(p);
 for(const auto& p:buildPortlandDressingModel().parts) out.parts.push_back(p);
 return out;
}
} // namespace ramen

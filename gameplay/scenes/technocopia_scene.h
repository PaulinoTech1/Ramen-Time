// Technocopia scenes (visual re-haul, Sprint B, P1): the lobby and the
// floor 6 research floor at 44 Portland Street, built on the new pipeline
// (gameplay/mesh.h UV primitives plus gameplay/material_kit.h palette and
// PBR-lite materials). Graphics only: no save format change, no gameplay
// change, no trigger moved, no car, no scooter geometry, no rain or wet
// surface indoors.
//
// Provenance: no photo of the sixth-floor workfloor was found; the
// interior is an authored space per 02-fact-register.md and
// reference/areas.md section 8, and the real lobby layout is unverified.
// No photo texture is used directly: every part is a flat kit colour, so
// nothing here needs re-sourcing if the game were ever distributed. The
// palette is grounded in the reference pack: the Printers Building brick
// and steel-sash rhythm in portland-04.jpg (CC BY-SA 4.0,
// https://commons.wikimedia.org/wiki/File:WorcesterMA_PrintersBuilding.jpg)
// and the glass-door entry character in portland-05.webp (web photo, no CC
// license, private-build use only, https://carissalyn.com/), plus the
// authored interior palette in areas.md section 8 (concrete gray, steel,
// aluminium extrusion, warm wood benches, matte black mats, safety yellow
// accents, white glazing). The directory board carries fictional names
// only; no real member information is rendered.
//
// Frozen gameplay (world.h, worldText, takeElevator, enter/exit
// Technocopia): the lobby elevator trigger is on the right at (5, 0) and
// the exit to Portland Street is on the left at (-5, 0); entering the
// lobby spawns the party at x = -5, taking the elevator spawns the party
// at x = 5 in the destination area. Triggers are radius 2 throughout
// world.h. The five research stations are named in 03-scene-contract.md
// sections 6-7 only; no station coordinate exists in world.h or
// technocopia.h, so this header freezes their bench centres (electronics
// -6, fabrication -3, cooling 0, broth 3, notebook 6, all at z = -3) and
// the pH panel on the broth bench and the ratio panel on the notebook
// bench. The pH and ratio mini-game logic itself (technocopia.h:
// PhMiniGame target 6.0 to 6.5, RatioParams, ratioScore) is untouched.
//
// Colour coding never relies on hue alone: the pH kit uses three sample
// vials of distinct heights plus a five-tick scale strip, and the ratio
// panel uses four tick strips; the numeric values live in the existing
// mini-game text (PhMiniGame::measure returns e.g. "6.2 +/- 0.1"), never
// in a hue. The pressure pot carries a gauge. Interiors stay dry: this
// kit adds no rain draw mask, puddle, or wet actor; the draw path must
// keep drawRain outdoors only (Session::inInterior).
//
// Budgets (03-scene-contract.md sections 6-7, static cached triangles):
// lobby shell plus door kit plus elevator under 1,800; five reusable
// interior props as instanced repeats under 300 total; each research
// station under 800 per station (low and high variants); floor 6 total
// cached under 3,000. Workbench tops are 0.95 high (contract 0.9-1.0),
// tabletop props rise at most 0.25 above the bench top, overhead ducts
// and cable tray sit at least 2.3 above the floor, and the clear band
// between the bench fronts and the south columns is at least 2.4 wide.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "../mesh.h"
#include "../material_kit.h"
#include "../technocopia.h"
#include "../world.h"
namespace ramen {
// Frozen trigger centres. They live in world.h now (single source of
// truth: the near* predicates in world.h and this header must agree,
// and the scene tests assert the frozen values against world.h
// behaviour): kTechnocopiaEntranceX/Z (the doorway stoop),
// kTechnocopiaLobbyExitX/Z, kTechnocopiaElevatorX/Z (shared by the lobby
// and floor 6; kTechnocopiaLobbyElevatorX/Z and
// kTechnocopiaFloor6ElevatorX/Z are aliases). Entering the lobby spawns
// walkers at x = -5, taking the elevator spawns walkers at x = 5 in the
// destination area, worldText puts the elevator on the right and the
// exit on the left in the lobby.
inline constexpr float kTechnocopiaTriggerRadius=2.f;
// Sight-line and clearance rules (03-scene-contract.md section 7).
inline constexpr float kTechnocopiaBenchTopY=0.95f;
inline constexpr float kTechnocopiaTabletopPropMaxHeight=0.25f;
inline constexpr float kTechnocopiaOverheadMinY=2.3f;
inline constexpr float kTechnocopiaAisleMinWidth=2.4f;
// Triangle budgets (03-scene-contract.md sections 6-7).
inline constexpr std::size_t kTechnocopiaLobbyBudget=1800;
inline constexpr std::size_t kTechnocopiaLobbyPropsBudget=300;
inline constexpr std::size_t kTechnocopiaStationBudget=800;
inline constexpr std::size_t kTechnocopiaFloor6Budget=3000;
// The five research stations, in west to east bench order. Bench centres
// are frozen by this header (see the file comment: no coordinate exists
// in world.h or technocopia.h).
enum class ResearchStation { Electronics, Fabrication, Cooling, Broth, Notebook, Count };
inline constexpr std::array<const char*,5> kTechnocopiaStationNames{{"electronics","fabrication","cooling","broth","notebook"}};
inline constexpr std::array<float,5> kTechnocopiaStationX{{-6.f,-3.f,0.f,3.f,6.f}};
inline constexpr float kTechnocopiaStationZ=-3.f;
inline constexpr float kTechnocopiaPhPanelX=3.f; // pH panel: broth bench
inline constexpr float kTechnocopiaPhPanelZ=-3.f;
inline constexpr float kTechnocopiaRatioPanelX=6.f; // ratio panel: notebook bench
inline constexpr float kTechnocopiaRatioPanelZ=-3.f;
// Five reusable lobby props, built once in local space (base y = 0,
// front toward +z) and instanced into the lobby model.
enum class LobbyProp { DeliveryTote, CardboardStack, FoldedSign, RollingStool, BulletinBoard, Count };
// A freestanding placement: footprint rectangle, top height, and whether
// it blocks walking. Flat floor dressings (walk-off mat, zone tape) are
// not placements: they are walkable and never block a path. Trigger
// furniture (the elevator shaft and well, the exit door panel, wall
// glazing) is also not listed: it is the trigger's own geometry, placed
// against the wall it belongs to, and the approach corridors below are
// measured up to its face.
struct TechnocopiaPlacement {
 float x{}, z{}; // footprint centre
 float halfX{}, halfZ{}; // footprint half extents
 float topY{}; // highest point of the prop
 const char* name{};
};
inline constexpr std::array<TechnocopiaPlacement,7> kTechnocopiaLobbyPlacements{{
 {0.f,-2.6f,1.1f,0.35f,1.02f,"reception table"},
 {-3.f,2.5f,0.25f,0.25f,2.5f,"lobby column west"},
 {3.f,2.5f,0.25f,0.25f,2.5f,"lobby column east"},
 {-4.f,2.8f,0.35f,0.3f,0.3f,"delivery tote"},
 {4.f,2.8f,0.4f,0.35f,0.6f,"cardboard stack"},
 {-2.f,2.8f,0.4f,0.15f,0.8f,"folded event sign"},
 {2.f,2.2f,0.25f,0.25f,0.48f,"rolling stool"},
}};
// The bulletin board is wall mounted on the south wall, so it is listed
// separately from the floor placements above.
inline constexpr TechnocopiaPlacement kTechnocopiaBulletinPlacement{0.f,3.7f,0.7f,0.04f,1.9f,"bulletin board"};
// Floor 6 blocking placements: five bench footprints plus five square
// columns. Zone tape is flat floor dressing, not a placement.
inline constexpr std::array<TechnocopiaPlacement,10> kTechnocopiaFloor6Placements{{
 {-6.f,-3.f,0.9f,0.4f,1.f,"electronics bench"},
 {-3.f,-3.f,0.9f,0.4f,1.f,"fabrication bench"},
 {0.f,-3.f,0.9f,0.4f,1.f,"cooling bench"},
 {3.f,-3.f,0.9f,0.4f,1.f,"broth bench"},
 {6.f,-3.f,0.9f,0.4f,1.f,"notebook bench"},
 {-6.8f,2.f,0.25f,0.25f,2.5f,"floor 6 column west wall"},
 {-5.5f,2.8f,0.25f,0.25f,2.5f,"floor 6 column south west"},
 {0.f,2.8f,0.25f,0.25f,2.5f,"floor 6 column south centre"},
 {5.5f,2.8f,0.25f,0.25f,2.5f,"floor 6 column south east"},
 {6.8f,2.f,0.25f,0.25f,2.5f,"floor 6 column east wall"},
}};
// Approach corridors, kept clear of blocking placements. The elevator
// corridor ends at the shaft face (x = 5.9); the shaft itself is trigger
// furniture. The entry corridor ends at the west wall face.
inline constexpr float kTechnocopiaEntryCorridorMinX=-6.5f;
inline constexpr float kTechnocopiaEntryCorridorMaxX=-3.f;
inline constexpr float kTechnocopiaElevatorCorridorMinX=2.5f;
inline constexpr float kTechnocopiaElevatorCorridorMaxX=5.9f;
inline constexpr float kTechnocopiaCorridorHalfZ=1.f;
namespace technocopiaDetail {
inline constexpr std::array<float,3> kTechPegboard{0.55f,0.42f,0.28f};
inline constexpr std::array<float,3> kTechEsdMat{0.15f,0.25f,0.20f};
inline constexpr std::array<float,3> kTechDarkPanel{0.16f,0.16f,0.17f};
inline constexpr std::array<float,3> kTechVialGlass{0.62f,0.66f,0.66f};
struct Adder {
 Model& m;
 void box(float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
 void cyl(float x,float y,float z,float r,float h,int segments,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(r,h,segments),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
 }
};
// Shared elevator shaft, well, and call furniture for both interiors.
// The shaft front sits against the east wall (x about 6.6); the doors
// face west toward the trigger at (5, 0). This is trigger furniture, not
// a freestanding prop: the approach corridor is measured up to its face.
inline void addElevator(Model& m) {
 technocopiaDetail::Adder add{m};
 add.box(6.6f,1.6f,0,0.4f,1.6f,1.1f,kKitSteelBracket,kMatSteel); // shaft front
 add.box(6.18f,1.f,-0.45f,0.06f,1.f,0.45f,kKitStainless,kMatStainless); // left door
 add.box(6.18f,1.f,0.45f,0.06f,1.f,0.45f,kKitStainless,kMatStainless); // right door
 add.box(6.16f,1.f,0,0.05f,1.f,0.03f,kKitSteelSash,kMatSteel); // door seam
 add.box(6.18f,2.15f,0,0.06f,0.15f,1.15f,kKitSteelBracket,kMatSteel); // jamb header
 add.box(6.18f,1.3f,1.35f,0.05f,0.12f,0.08f,technocopiaDetail::kTechDarkPanel,kMatSteel); // call button
 add.box(6.18f,2.45f,0,0.05f,0.06f,0.15f,kKitSafetyYellow); // indicator strip, bottom at 2.39
 add.box(5.6f,0.01f,0,0.5f,0.01f,1.f,kKitIndustryPlate,kMatSteel); // well plate, flat
 add.box(5.1f,0.012f,0,0.05f,0.012f,1.f,kKitSafetyYellow); // safety edge, flat
}
// Shared interior shell: floor, four walls. Walls sit outside the walk
// bounds (x +/-7, z +/-9.28); the floor spans the full 16 by 18.56.
inline void addInteriorShell(Model& m) {
 technocopiaDetail::Adder add{m};
 add.box(0,-0.02f,0,8.f,0.02f,9.28f,kKitGroundIndoor,kMatGround); // cementitious floor
 add.box(0,2.f,-9.43f,8.f,2.f,0.15f,kKitGroundSidewalk,kMatStone); // north wall
 add.box(0,2.f,9.43f,8.f,2.f,0.15f,kKitGroundSidewalk,kMatStone); // south wall
 add.box(-8.f,2.f,0,0.15f,2.f,9.28f,kKitGroundSidewalk,kMatStone); // west wall
 add.box(8.f,2.f,0,0.15f,2.f,9.28f,kKitGroundSidewalk,kMatStone); // east wall
}
} // namespace technocopiaDetail
// One reusable lobby prop, local space, base at y = 0, front toward +z.
inline Model buildTechnocopiaLobbyProp(LobbyProp prop) {
 Model m;
 technocopiaDetail::Adder add{m};
 switch(prop) {
 case LobbyProp::DeliveryTote:
  add.box(0,0.15f,0,0.35f,0.15f,0.3f,kKitSafetyYellow); // closed delivery tote
  break;
 case LobbyProp::CardboardStack:
  add.box(0,0.15f,0,0.4f,0.15f,0.35f,kKitHistoryPanel); // spare cardboard, lower box
  add.box(0.05f,0.45f,0,0.3f,0.15f,0.25f,kKitHistoryPanel); // spare cardboard, upper box
  break;
 case LobbyProp::FoldedSign:
  add.box(0,0.4f,-0.12f,0.4f,0.4f,0.03f,kKitHistoryPanel); // folded event sign, front leaf
  add.box(0,0.4f,0.12f,0.4f,0.4f,0.03f,kKitHistoryPanel); // folded event sign, back leaf
  break;
 case LobbyProp::RollingStool:
  add.box(0,0.45f,0,0.22f,0.03f,0.22f,kKitMarketWood,kMatWood); // seat
  add.box(0,0.22f,0,0.04f,0.22f,0.04f,kKitSteelBracket,kMatSteel); // post
  add.box(0,0.03f,0,0.25f,0.03f,0.25f,kKitSteelBracket,kMatSteel); // base
  break;
 case LobbyProp::BulletinBoard:
  add.box(0,1.4f,0,0.7f,0.5f,0.04f,kKitMarketWood,kMatWood); // board
  add.box(-0.3f,1.45f,0.05f,0.2f,0.25f,0.01f,kKitHistoryPanel); // fictional workshop flyer
  add.box(0.3f,1.35f,0.05f,0.2f,0.2f,0.01f,kKitHistoryPanel); // fictional workshop flyer
  break;
 case LobbyProp::Count:
  break;
 }
 return m;
}
// Lobby shell, door kit, and elevator as one cached model (without the
// five instanced props): floor, walk-off mat, walls, dark stair-core
// door, modern reception table, wall directory with fictional names,
// high glazing band, sprinkler pipe with clips, ventilation register,
// electrical outlet, ceiling beams, two square columns, elevator.
inline Model buildTechnocopiaLobbyShellModel() {
 Model m;
 technocopiaDetail::Adder add{m};
 technocopiaDetail::addInteriorShell(m);
 add.box(-5.f,0.01f,0,1.f,0.01f,0.6f,kKitSteelSash); // rubber walk-off mat, flat
 add.box(-7.8f,1.f,-2.5f,0.06f,1.f,0.6f,kKitSteelSash,kMatSteel); // dark stair-core door
 add.box(-7.72f,1.f,-2.5f,0.04f,0.04f,0.4f,kKitStainless,kMatStainless); // door push bar
 add.box(0,0.97f,-2.6f,1.1f,0.05f,0.35f,kKitMarketWood,kMatWood); // reception table top
 add.box(0,0.46f,-2.6f,1.f,0.46f,0.3f,kKitCivicStone,kMatStone); // reception table body
 add.box(2.5f,1.6f,-3.78f,0.8f,0.6f,0.04f,kKitHistoryPanel); // wall directory board
 add.box(2.5f,1.85f,-3.73f,0.6f,0.04f,0.02f,kKitSignFascia); // directory lines, fictional names
 add.box(2.5f,1.6f,-3.73f,0.5f,0.04f,0.02f,kKitSignFascia);
 add.box(2.5f,1.35f,-3.73f,0.55f,0.04f,0.02f,kKitSignFascia);
 add.box(0,3.f,-9.33f,5.f,0.6f,0.04f,kKitGlassStorefront,kMatGlass); // high glazing band
 for(float x:{-2.5f,0.f,2.5f}) add.box(x,3.f,-9.33f,0.05f,0.6f,0.05f,kKitSteelSash,kMatSteel); // glazing mullions
 add.box(0,3.2f,-3.f,7.f,0.06f,0.06f,kKitIndustryConduit,kMatSteel); // sprinkler pipe
 for(float x:{-4.f,0.f,4.f}) add.box(x,3.2f,-2.94f,0.08f,0.08f,0.04f,kKitSteelBracket,kMatSteel); // pipe clips
 add.box(-2.f,2.8f,3.78f,0.4f,0.25f,0.04f,kKitIndustryVent,kMatSteel); // ventilation register
 add.box(-2.f,2.65f,9.3f,0.3f,0.03f,0.02f,kKitSteelGrate,kMatSteel); // register slat
 add.box(-2.f,2.95f,9.3f,0.3f,0.03f,0.02f,kKitSteelGrate,kMatSteel); // register slat
 add.box(3.f,0.4f,3.78f,0.12f,0.12f,0.03f,kKitHistoryPanel); // electrical outlet
 add.box(3.f,0.4f,9.3f,0.08f,0.08f,0.02f,kKitSteelBracket,kMatSteel); // outlet cover plate
 for(float x:{-3.f,3.f}) add.box(x,3.85f,0,0.15f,0.15f,9.28f,kKitSteelBracket,kMatSteel); // ceiling beams
 add.box(-3.f,1.25f,2.5f,0.25f,1.25f,0.25f,kKitCivicStone,kMatStone); // square column west
 add.box(3.f,1.25f,2.5f,0.25f,1.25f,0.25f,kKitCivicStone,kMatStone); // square column east
 technocopiaDetail::addElevator(m);
 return m;
}
// Full lobby model: shell plus the five reusable props instanced at
// their placements. No scooter geometry, no rain, no wet surface.
inline Model buildTechnocopiaLobbyModel() {
 Model m=buildTechnocopiaLobbyShellModel();
 auto place=[&](const Model& part,float x,float z) {
  for(const auto& p:transformModel(part,x,0,z,0).parts) m.parts.push_back(p);
 };
 place(buildTechnocopiaLobbyProp(LobbyProp::DeliveryTote),-4.f,2.8f);
 place(buildTechnocopiaLobbyProp(LobbyProp::CardboardStack),4.f,2.8f);
 place(buildTechnocopiaLobbyProp(LobbyProp::FoldedSign),-2.f,2.8f);
 place(buildTechnocopiaLobbyProp(LobbyProp::RollingStool),2.f,2.2f);
 place(buildTechnocopiaLobbyProp(LobbyProp::BulletinBoard),0.f,3.7f);
 return m;
}
// One research station, already placed at its frozen bench centre.
// Local origin is the bench centre: bench top at y 0.95, bench front
// toward +z (the players gather on the +z side). The low variant is the
// bench, ESD mat, shelf, and the station's primary tabletop prop. The
// high variant adds the pegboard, the low desk lamp, and the full
// station prop set. Every tabletop prop rises at most 0.25 above the
// bench top (top at most 1.25); the shelf and pegboard sit behind the
// bench back edge, so they are wall furniture, not tabletop props.
inline Model buildResearchStationModel(ResearchStation station,bool highDetail) {
 Model m;
 technocopiaDetail::Adder add{m};
 const float x=kTechnocopiaStationX[static_cast<std::size_t>(station)];
 add.box(0,0.95f,0,0.9f,0.05f,0.4f,kKitMarketWood,kMatWood); // bench top, 0.95 high
 add.box(0,0.45f,0,0.85f,0.45f,0.35f,kKitIndustryPlate,kMatSteel); // bench body
 add.box(0,1.01f,0,0.6f,0.01f,0.3f,technocopiaDetail::kTechEsdMat); // ESD-style matte mat, flat
 add.box(0,1.6f,-0.55f,0.9f,0.03f,0.2f,kKitIndustryTray,kMatSteel); // shelf, behind the bench
 switch(station) {
 case ResearchStation::Electronics:
  add.box(-0.4f,1.04f,0.1f,0.15f,0.04f,0.1f,kKitSteelSash,kMatSteel); // multimeter
  if(highDetail) {
   add.box(0.3f,1.1f,-0.1f,0.3f,0.1f,0.05f,technocopiaDetail::kTechDarkPanel); // oscilloscope-style screen body
   add.box(0.3f,1.1f,-0.04f,0.25f,0.07f,0.01f,kKitGlassStorefront,kMatGlass); // fictional waveform screen
   add.box(0,1.02f,0.25f,0.25f,0.01f,0.02f,kKitSteelSash,kMatSteel); // clipped wire leads
   add.box(0,1.02f,-0.25f,0.25f,0.01f,0.02f,kKitSteelSash,kMatSteel);
  }
  break;
 case ResearchStation::Fabrication:
  add.box(-0.4f,1.03f,0.1f,0.25f,0.03f,0.15f,kKitIndustryTray,kMatSteel); // parts tray
  if(highDetail) {
   add.box(0.35f,1.03f,-0.1f,0.2f,0.03f,0.12f,kKitMarketWood,kMatWood); // offcuts stack, lower
   add.box(0.35f,1.09f,-0.1f,0.15f,0.03f,0.1f,kKitMarketWood,kMatWood); // offcuts stack, upper
   add.box(0.f,1.09f,0.2f,0.12f,0.09f,0.08f,kKitSteelBracket,kMatSteel); // small vice
  }
  break;
 case ResearchStation::Cooling:
  // Fan grille: flat on the bench in the low variant, on top of the
  // cooling unit in the high variant. Never floating.
  add.box(-0.3f,highDetail?1.21f:1.01f,0,0.2f,0.01f,0.12f,kKitSteelGrate,kMatSteel); // fan grille, flat
  if(highDetail) {
   add.box(-0.3f,1.1f,0,0.3f,0.1f,0.2f,kKitStainless,kMatStainless); // cooling unit
   add.box(0.4f,1.02f,0.2f,0.3f,0.02f,0.04f,kKitIndustryConduit); // dust collection hose, flat
   add.cyl(0.05f,1.15f,0.15f,0.05f,0.04f,6,kKitStainless,kMatStainless); // cooling gauge
  }
  break;
 case ResearchStation::Broth:
  add.box(-0.55f,1.025f,0.1f,0.25f,0.025f,0.2f,technocopiaDetail::kTechDarkPanel); // hot plate, flat
  if(highDetail) {
   add.box(0.25f,1.01f,0.05f,0.28f,0.01f,0.25f,kKitSteelGrate,kMatSteel); // tiled spill tray, flat
   add.cyl(0.3f,1.11f,0.05f,0.18f,0.22f,8,kKitStainless,kMatStainless); // pressure-rated pot silhouette
   add.cyl(0.3f,1.16f,0.24f,0.05f,0.05f,6,kKitStainless,kMatStainless); // pot gauge
   add.box(0.f,1.015f,0.28f,0.25f,0.015f,0.02f,kKitStainless,kMatStainless); // stainless thermometer probe
   add.box(0.65f,1.005f,-0.3f,0.2f,0.005f,0.1f,kKitHistoryPanel); // laminated ratio chart, flat
   // pH-testing kit: three sample vials of distinct heights (pattern,
   // not hue) plus a five-tick scale strip. Numbers live in the
   // PhMiniGame text, never in a colour.
   add.cyl(-0.7f,1.06f,-0.3f,0.045f,0.12f,6,technocopiaDetail::kTechVialGlass,kMatGlass);
   add.cyl(-0.55f,1.075f,-0.3f,0.045f,0.15f,6,technocopiaDetail::kTechVialGlass,kMatGlass);
   add.cyl(-0.4f,1.09f,-0.3f,0.045f,0.18f,6,technocopiaDetail::kTechVialGlass,kMatGlass);
   for(float tx:{-0.75f,-0.6f,-0.45f,-0.3f,-0.15f}) add.box(tx,1.005f,-0.15f,0.015f,0.005f,0.06f,kKitSignFascia); // tick scale
  }
  break;
 case ResearchStation::Notebook:
  add.box(-0.4f,1.015f,0,0.25f,0.015f,0.18f,kKitHistoryPanel); // notebook, lower
  if(highDetail) {
   add.box(-0.38f,1.045f,0,0.22f,0.015f,0.16f,kKitHistoryPanel); // notebook, upper
   add.box(0.35f,1.01f,0,0.35f,0.01f,0.25f,kKitHistoryPanel); // ratio mini-game panel, flat
   for(float tx:{0.15f,0.3f,0.45f,0.6f}) add.box(tx,1.025f,-0.15f,0.02f,0.005f,0.1f,kKitSignFascia); // ratio tick strips
   add.box(0.35f,1.03f,0.28f,0.15f,0.01f,0.015f,kKitSteelSash,kMatSteel); // pencil
  }
  break;
 case ResearchStation::Count:
  break;
 }
 if(highDetail) {
  add.box(0,1.9f,-0.7f,0.8f,0.5f,0.03f,technocopiaDetail::kTechPegboard,kMatWood); // pegboard, behind the bench
  add.box(0.7f,1.08f,-0.25f,0.04f,0.08f,0.04f,kKitSteelBracket,kMatSteel); // desk lamp post
  add.box(0.7f,1.18f,-0.25f,0.12f,0.04f,0.06f,kKitLanternWarm); // desk lamp head
 }
 return transformModel(m,x,0,kTechnocopiaStationZ,0);
}
// Floor 6 shell (without stations): interior shell, elevator, high
// industrial glazing on both long walls, five robust square columns,
// overhead cable tray with drops, overhead ducts, and flat zone tape
// bounding each station's task zone on the floor.
inline Model buildTechnocopiaFloor6ShellModel() {
 Model m;
 technocopiaDetail::Adder add{m};
 technocopiaDetail::addInteriorShell(m);
 technocopiaDetail::addElevator(m);
 add.box(0,2.7f,-9.33f,6.f,0.8f,0.04f,kKitGlassStorefront,kMatGlass); // high glazing, north
 for(float x:{-4.8f,-2.4f,0.f,2.4f,4.8f}) add.box(x,2.7f,-9.33f,0.05f,0.8f,0.05f,kKitSteelSash,kMatSteel); // glazing mullions
 add.box(0,2.7f,9.33f,6.f,0.8f,0.04f,kKitGlassStorefront,kMatGlass); // high glazing, south
 for(float x:{-3.f,0.f,3.f}) add.box(x,2.7f,9.33f,0.05f,0.8f,0.05f,kKitSteelSash,kMatSteel);
 for(const auto& c:kTechnocopiaFloor6Placements) {
  if(c.topY!=2.5f) continue; // columns only; benches are stations, not shell
  add.box(c.x,1.25f,c.z,0.25f,1.25f,0.25f,kKitCivicStone,kMatStone); // robust square column
 }
 add.box(0,2.5f,-1.f,6.f,0.03f,0.15f,kKitIndustryTray,kMatSteel); // overhead cable tray
 add.box(0,2.53f,-0.86f,6.f,0.03f,0.02f,kKitIndustryTray,kMatSteel); // tray rails
 add.box(0,2.53f,-1.14f,6.f,0.03f,0.02f,kKitIndustryTray,kMatSteel);
 for(float x:{-4.f,4.f}) add.box(x,1.9f,-1.f,0.05f,0.6f,0.05f,kKitIndustryConduit); // tray drops
 add.box(-3.f,2.6f,1.5f,1.5f,0.05f,0.3f,kKitIndustryVent,kMatSteel); // overhead duct west
 add.box(3.f,2.6f,1.5f,1.5f,0.05f,0.3f,kKitIndustryVent,kMatSteel); // overhead duct east
 for(float sx:kTechnocopiaStationX) { // flat zone tape per station task zone
  add.box(sx-0.95f,0.01f,-2.1f,0.03f,0.01f,0.6f,kKitSafetyYellow);
  add.box(sx+0.95f,0.01f,-2.1f,0.03f,0.01f,0.6f,kKitSafetyYellow);
 }
 return m;
}
// Full floor 6 model: shell plus the five stations. highDetail selects
// the high variant of every station; the low variant is used for the
// per-station budget and LOD checks.
inline Model buildTechnocopiaFloor6Model(bool highDetail=true) {
 Model m=buildTechnocopiaFloor6ShellModel();
 for(int i=0;i<5;i++) {
  const auto station=buildResearchStationModel(static_cast<ResearchStation>(i),highDetail);
  for(const auto& p:station.parts) m.parts.push_back(p);
 }
 return m;
}
// Distance from a point to a placement footprint rectangle (0 when the
// point is inside the rectangle). Used by the trigger clearance checks.
inline float technocopiaRectDistance(float px,float pz,const TechnocopiaPlacement& p) {
 const float dx=std::max(std::fabs(px-p.x)-p.halfX,0.f);
 const float dz=std::max(std::fabs(pz-p.z)-p.halfZ,0.f);
 return std::sqrt(dx*dx+dz*dz);
}
// True when a placement footprint intersects a corridor rectangle.
inline bool technocopiaIntersectsCorridor(const TechnocopiaPlacement& p,float minX,float maxX,float halfZ) {
 if(p.x+p.halfX<minX || p.x-p.halfX>maxX) return false;
 if(p.z+p.halfZ<-halfZ || p.z-p.halfZ>halfZ) return false;
 return true;
}
} // namespace ramen

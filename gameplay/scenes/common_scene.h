// Worcester Common scene rebuild (visual re-haul, Sprint B, stream w10).
// Builds the Common on the new pipeline (mesh.h UVs plus material kit):
// civic lawn and paved oval bordered by mature trees, a tall City Hall
// mass beyond the west edge, low stone monument forms, and the Burnside
// Fountain at (0,0) as a boy on a turtle atop a rectangular pink-granite
// basin. No cars anywhere (canon). Graphics only: no save-format change,
// no gameplay change, no trigger, gate, NPC, or walk-bound move.
//
// Provenance (reference pack, ~/workspace/ramen-time-visual-rehaul/
// reference/): lawn, tree line, and City Hall mass from common-01.jpg,
// common-02.jpg, common-03.jpg (CC BY-SA 4.0,
// https://commons.wikimedia.org/wiki/File:20180527_-_34_-_Worcester,_MA_-_%22Three_Heights_at_Worcester_Common,_No._1%22.jpg
// and the matching panorama / No. 2 files); layout from osm-common-z17.png
// (CC BY-SA 2.0, (c) OpenStreetMap contributors); Bancroft Tower relief
// from bancroft-01.jpg (CC BY-SA 3.0,
// https://commons.wikimedia.org/wiki/File:Bancroft_Tower,_October_13_2013.jpg);
// Mechanics Hall elevation from mechanics-03.jpg (CC BY-SA 4.0, Great Hall
// photo). The pack has NO close-up of the Burnside Fountain figure: the
// basin is documented as pink granite in 02-fact-register.md, and the
// boy-on-turtle silhouette follows the areas.md recognition note plus the
// verified fountain facts in gameplay/historical_landmarks.h (installed
// 1912, basin by Henry Bacon). Pink granite is used for the basin only.
// If the game were ever distributed, the CC BY-SA images above need their
// attribution carried with it.
//
// Placement rule (03-scene-contract.md section 4): the Common is the
// densest area, 5 boss triggers plus 4 landmark examines plus 3 plaques
// in one 16 by 18.56 space. Every raised part (maxY above 0.1) is either
// owned by a trigger, meaning its XZ centre sits within that trigger's
// marker radius (1.5 for the fountain basin, 1.6 for the Convergence
// disc, 0.6 elsewhere), or clear, meaning its XZ centre sits at least
// 2.0 from every trigger centre. Flat ground dressing (maxY at most 0.1: the paved oval,
// City Hall paving, path strips, the brass star, the snowfield disc) is
// exempt from the ring rule but still keeps 0.3 from every gate plate.
// Nothing is placed between the triggers that sit 2.24 apart (truffle
// house to Bancroft Tower, Common examine to Bancroft Tower): the gap
// midpoints (-4.5,1) and (-4.5,-1) stay clear of every part centre.
// City Hall, the bell tower, and the monuments sit outside the walk
// bounds, in the facade band, like the existing detail buildings.
//
// Budgets (03-scene-contract.md section 4): fountain plus City Hall as
// one cached model under 1,200 triangles; paths, monuments, and tree
// canopies as a second cached model under 2,500 triangles; Convergence
// disc as a separate gated model under 400 triangles, hidden until
// unlocked. The kit area budget for the Common is 4,100 triangles.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "../material_kit.h"
namespace ramen {
// Triangle budgets for the three cached models.
inline constexpr std::size_t kCommonSceneFountainCityHallBudget=1200;
inline constexpr std::size_t kCommonScenePathsBudget=2500;
inline constexpr std::size_t kCommonSceneConvergenceBudget=400;
// Frozen trigger coordinates, taken from gameplay/world.h constants (the
// bosses, the Convergence, the examines) and from the documented plaque
// positions in world.h (1850 convention marker (-2,-2), Burnside plaque
// (2,1), Elm Park marker (-2,2)). Turtle Boy stands at the centre (0,0).
inline constexpr float kCommonSceneTurtleBoyX=0.f,kCommonSceneTurtleBoyZ=0.f;
inline constexpr float kCommonSceneConvention1850X=-2.f,kCommonSceneConvention1850Z=-2.f;
inline constexpr float kCommonSceneBurnsidePlaqueX=2.f,kCommonSceneBurnsidePlaqueZ=1.f;
inline constexpr float kCommonSceneElmParkMarkerX=-2.f,kCommonSceneElmParkMarkerZ=2.f;
struct CommonSceneTrigger { const char* name; float x; float z; };
inline constexpr std::array<CommonSceneTrigger,13> kCommonSceneTriggers{{
 {"Turtle Boy",kCommonSceneTurtleBoyX,kCommonSceneTurtleBoyZ},
 {"Glassbeak glass garden",kGlassGardenX,kGlassGardenZ},
 {"Truffle Tyrant truffle house",kTruffleHouseX,kTruffleHouseZ},
 {"Chalk Comb geometry hall",kGeometryHallX,kGeometryHallZ},
 {"Blizzard Broody snowfield",kElmParkX,kElmParkZ},
 {"Bellringer bell tower",kBellTowerX,kBellTowerZ},
 {"Convergence circle",kConvergenceX,kConvergenceZ},
 {"Worcester Common examine",kWorcesterCommonX,kWorcesterCommonZ},
 {"Mechanics Hall examine",kMechanicsHallX,kMechanicsHallZ},
 {"Bancroft Tower examine",kBancroftTowerX,kBancroftTowerZ},
 {"1850 convention marker",kCommonSceneConvention1850X,kCommonSceneConvention1850Z},
 {"Burnside plaque",kCommonSceneBurnsidePlaqueX,kCommonSceneBurnsidePlaqueZ},
 {"Elm Park marker",kCommonSceneElmParkMarkerX,kCommonSceneElmParkMarkerZ},
}};
struct CommonSceneGate { const char* name; float x; float z; };
// RT-13 grid: the Common has no west gate (Norwich Street lies south,
// by Foster Street).
inline constexpr std::array<CommonSceneGate,2> kCommonSceneGates{{
 {"east gate",6.f,0.f},
 {"south gate to Norwich Street",0.f,8.78f},
}};
// Local palette additions, grounded in the reference pack.
inline constexpr std::array<float,3> kCommonSnow{0.92f,0.94f,0.97f};
inline constexpr std::array<float,3> kCommonSnowMound{0.88f,0.90f,0.94f};
inline constexpr std::array<float,3> kCommonBrass{0.85f,0.65f,0.25f}; // brass star, worcester_common.h
inline constexpr std::array<float,3> kCommonTurtleBronze{0.45f,0.36f,0.22f}; // dark bronze turtle
namespace commonSceneDetail {
inline void addTree(Model& m,float x,float z,float outX,float outZ) {
 kitDetail::Adder add{m};
 add.box(x,0.2f,z,0.5f,0.2f,0.5f,kKitGraniteCurb,kMatStone); // planter
 add.box(x,0.41f,z,0.45f,0.02f,0.45f,kKitTreeSoil); // soil
 add.mesh(transformMesh(cylinderMesh(0.09f,1.2f,8),x,1.0f,z,0),kKitTreeTrunk[0],kKitTreeTrunk[1],kKitTreeTrunk[2],kMatWood); // trunk
 add.mesh(transformMesh(sphereMesh(0.55f,4,6),x,2.0f,z,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage); // main canopy
 add.mesh(transformMesh(sphereMesh(0.4f,4,6),x+outX,1.7f,z+outZ,0),kKitTreeCanopy[0],kKitTreeCanopy[1],kKitTreeCanopy[2],kMatFoliage); // second canopy, outward
}
inline void addMonument(Model& m,float x,float z) {
 kitDetail::Adder add{m};
 add.box(x,0.075f,z,0.55f,0.075f,0.4f,kKitHistoryPedestal,kMatStone); // base
 add.box(x,0.5f,z,0.35f,0.35f,0.25f,kKitCivicStone,kMatStone); // shaft
 add.box(x,0.9f,z,0.45f,0.08f,0.32f,kKitGraniteCurb,kMatStone); // cap
}
} // namespace commonSceneDetail
// Model A: Burnside Fountain at (0,0) plus the City Hall mass beyond the
// west edge. Budget under 1,200 triangles. The fountain reads as a boy on
// a turtle atop a rectangular pink-granite basin: four pink-granite rim
// walls with corner posts, a water plane, a plinth, a dark bronze turtle
// (shell, head, legs, tail), and a pale boy standing on the shell (legs,
// torso, head, arms). The boy is pale against the dark turtle so the two
// figures read apart from the fixed oblique camera. City Hall is the kit
// civic facade, 7 wide and 3 stories, rotated to face east from x -8.3,
// with a clock tower, clock face, door, and steps.
inline Model buildCommonFountainCityHallModel() {
 Model m;
 kitDetail::Adder add{m};
 // --- Burnside Fountain, Turtle Boy at (0,0) ---
 add.box(0,0.25f,0.75f,1.1f,0.25f,0.15f,kKitPinkGranite,kMatStone); // long rim walls
 add.box(0,0.25f,-0.75f,1.1f,0.25f,0.15f,kKitPinkGranite,kMatStone);
 add.box(1.1f,0.25f,0,0.15f,0.25f,0.6f,kKitPinkGranite,kMatStone); // short rim walls
 add.box(-1.1f,0.25f,0,0.15f,0.25f,0.6f,kKitPinkGranite,kMatStone);
 for(float sx:{-1.f,1.f}) for(float sz:{-1.f,1.f})
  add.box(sx*1.1f,0.3f,sz*0.75f,0.18f,0.3f,0.18f,kKitPinkGranite,kMatStone); // corner posts
 add.box(0,0.32f,0,1.0f,0.04f,0.65f,kKitLakeWater,kMatWater); // basin water
 add.box(0,0.06f,0,1.0f,0.04f,0.65f,kKitGraniteCurb,kMatStone); // basin floor
 add.box(0,0.55f,0,0.35f,0.175f,0.45f,kKitCivicStone,kMatStone); // plinth
 add.mesh(transformMesh(cylinderMesh(0.45f,0.18f,8),0,0.85f,0,0),kCommonTurtleBronze[0],kCommonTurtleBronze[1],kCommonTurtleBronze[2],kMatStone); // turtle shell
 add.mesh(transformMesh(sphereMesh(0.14f,4,6),0,0.9f,0.5f,0),kCommonTurtleBronze[0],kCommonTurtleBronze[1],kCommonTurtleBronze[2],kMatStone); // turtle head
 for(float sx:{-1.f,1.f}) for(float sz:{-1.f,1.f})
  add.box(sx*0.35f,0.78f,sz*0.25f,0.05f,0.06f,0.05f,kCommonTurtleBronze); // turtle legs
 add.mesh(transformMesh(coneMesh(0.08f,0.25f,6),0,0.85f,-0.55f,0),kCommonTurtleBronze[0],kCommonTurtleBronze[1],kCommonTurtleBronze[2],kMatStone); // turtle tail
 add.box(-0.09f,1.08f,0,0.045f,0.15f,0.045f,kKitCivicStone,kMatStone); // boy legs
 add.box(0.09f,1.08f,0,0.045f,0.15f,0.045f,kKitCivicStone,kMatStone);
 add.box(0,1.42f,0,0.14f,0.2f,0.08f,kKitCivicStone,kMatStone); // boy torso
 add.mesh(transformMesh(sphereMesh(0.13f,4,6),0,1.74f,0,0),kKitCivicStone[0],kKitCivicStone[1],kKitCivicStone[2],kMatStone); // boy head
 add.box(-0.2f,1.42f,0,0.035f,0.16f,0.035f,kKitCivicStone,kMatStone); // boy arms
 add.box(0.2f,1.42f,0,0.035f,0.16f,0.035f,kKitCivicStone,kMatStone);
 add.box(0,1.85f,0,0.1f,0.03f,0.1f,kKitCivicStone,kMatStone); // boy cap
 // --- City Hall, beyond the west edge, front facing east ---
 for(const auto& p:transformModel(buildCivicFacade(7,3,101),-8.3f,0,0,1.5708f).parts) m.parts.push_back(p);
 add.box(-8.0f,3.9f,0,0.45f,0.6f,0.45f,kKitCivicStone,kMatStone); // clock tower
 add.mesh(transformMesh(coneMesh(0.6f,0.7f,8),-8.0f,4.85f,0,0),kKitSteelSash[0],kKitSteelSash[1],kKitSteelSash[2],kMatSteel); // tower roof
 add.box(-7.54f,4.0f,0,0.02f,0.25f,0.25f,kKitSteelSash,kMatSteel); // clock backing
 add.box(-7.51f,4.0f,0,0.02f,0.2f,0.2f,kKitHistoryPanel); // clock face
 add.box(-8.1f,0.9f,0,0.03f,0.9f,0.45f,kKitSteelSash,kMatSteel); // door
 add.box(-7.9f,0.07f,0,0.25f,0.07f,0.7f,kKitGroundSidewalk,kMatGround); // steps
 return m;
}
// Model B: paths, monuments, tree canopies, trigger-owned markers, and
// plaques. Budget under 2,500 triangles. Trees are low-poly canopies on
// trunks, not billboards. The seven trees sit in the corners and on the
// north and south edges, each at least 2.0 from every trigger centre.
// The oval is flat paving around the fountain. Monuments are low stone
// forms in the facade band outside the walk bounds. Each boss trigger and
// each examine gets its own small marker at its own coordinates: glass
// panes for the Glassbeak garden, a truffle house, a geometry hall, a
// snowfield, a bell tower beyond the south edge, a miniature Bancroft
// Tower (56 feet of boulders, cobblestones, and rock-faced granite, 1900),
// a small Mechanics Hall elevation (1857, arched windows), a brass star
// for the Common examine, and history pedestals for the three plaques.
inline Model buildCommonPathsMonumentsTreesModel() {
 Model m;
 kitDetail::Adder add{m};
 // --- Paved oval around the fountain: flat segments on an ellipse ---
 const float pi=3.14159265f;
 for(int k=0;k<8;k++) {
  const float a=static_cast<float>(k)*pi/4.f;
  const float x=2.7f*std::cos(a), z=2.0f*std::sin(a);
  m.parts.push_back(ModelPart{transformMesh(boxMesh(0.75f,0.02f,0.35f),x,0.02f,z,a-pi/2.f),kKitGroundPaving[0],kKitGroundPaving[1],kKitGroundPaving[2],kMatGround.rough,kMatGround.metal,kMatGround.tex});
 }
 add.box(-7.55f,0.02f,0,0.55f,0.02f,2.5f,kKitGroundSidewalk,kMatGround); // rectangular paving near City Hall
 add.box(-2.5f,0.02f,-3.55f,1.0f,0.02f,0.25f,kKitGroundSidewalk,kMatGround); // north path strips
 add.box(2.5f,0.02f,-3.55f,1.0f,0.02f,0.25f,kKitGroundSidewalk,kMatGround);
 // --- Seven mature trees: canopy spheres on trunks, outward second canopy ---
 commonSceneDetail::addTree(m,-6.8f,3.4f,-0.31f,0.16f);
 commonSceneDetail::addTree(m,6.8f,3.4f,0.31f,0.16f);
 commonSceneDetail::addTree(m,-6.8f,-3.4f,-0.31f,-0.16f);
 commonSceneDetail::addTree(m,6.8f,-3.4f,0.31f,-0.16f);
 commonSceneDetail::addTree(m,-3.5f,-3.5f,-0.25f,-0.25f);
 commonSceneDetail::addTree(m,3.5f,-3.5f,0.25f,-0.25f);
 commonSceneDetail::addTree(m,2.5f,3.5f,0.20f,0.28f);
 // --- Low stone monument forms, outside the walk bounds ---
 commonSceneDetail::addMonument(m,-3.f,-9.78f);
 commonSceneDetail::addMonument(m,3.f,-9.78f);
 commonSceneDetail::addMonument(m,3.f,9.78f);
 commonSceneDetail::addMonument(m,5.5f,9.78f);
 // --- Iron rail segments flanking the City Hall paving ---
 for(float rz:{-2.f,2.f}) {
  add.box(-7.5f,0.25f,rz-0.5f,0.03f,0.25f,0.03f,kKitSteelBracket,kMatSteel);
  add.box(-7.5f,0.25f,rz+0.5f,0.03f,0.25f,0.03f,kKitSteelBracket,kMatSteel);
  add.box(-7.5f,0.5f,rz,0.03f,0.025f,0.6f,kKitSteelBracket,kMatSteel);
 }
 // --- Glassbeak glass garden at (5,2): low glass panes around the trigger ---
 add.box(kGlassGardenX,0.05f,kGlassGardenZ,0.6f,0.05f,0.6f,kKitGroundPaving,kMatGround);
 m.parts.push_back(ModelPart{transformMesh(boxMesh(0.25f,0.45f,0.02f),5.f,0.55f,2.55f,3.14159f),kKitGlassStorefront[0],kKitGlassStorefront[1],kKitGlassStorefront[2],kMatGlass.rough,kMatGlass.metal,kMatGlass.tex});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(0.25f,0.45f,0.02f),4.52f,0.55f,1.72f,1.04f),kKitGlassStorefront[0],kKitGlassStorefront[1],kKitGlassStorefront[2],kMatGlass.rough,kMatGlass.metal,kMatGlass.tex});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(0.25f,0.45f,0.02f),5.48f,0.55f,1.72f,-1.04f),kKitGlassStorefront[0],kKitGlassStorefront[1],kKitGlassStorefront[2],kMatGlass.rough,kMatGlass.metal,kMatGlass.tex});
 // --- Truffle Tyrant truffle house at (-5,2) ---
 add.box(kTruffleHouseX,0.35f,kTruffleHouseZ,0.35f,0.25f,0.3f,kKitMarketWood,kMatWood);
 add.mesh(transformMesh(coneMesh(0.55f,0.4f,4),kTruffleHouseX,0.8f,kTruffleHouseZ,0),kKitBrickSoot[0],kKitBrickSoot[1],kKitBrickSoot[2]);
 add.box(kTruffleHouseX,0.28f,kTruffleHouseZ+0.32f,0.1f,0.18f,0.03f,kKitSteelSash,kMatSteel);
 // --- Chalk Comb geometry hall at the south gate ---
 add.box(kGeometryHallX,0.4f,kGeometryHallZ,0.4f,0.3f,0.25f,kKitCivicStone,kMatStone);
 add.mesh(transformMesh(coneMesh(0.45f,0.35f,4),kGeometryHallX,0.9f,kGeometryHallZ,0),kKitGraniteCurb[0],kKitGraniteCurb[1],kKitGraniteCurb[2],kMatStone);
 add.box(-0.3f,0.4f,8.76f,0.04f,0.3f,0.04f,kKitHistoryPedestal,kMatStone);
 add.box(0.3f,0.4f,8.76f,0.04f,0.3f,0.04f,kKitHistoryPedestal,kMatStone);
 // --- Blizzard Broody snowfield at (0,-3.5) ---
 add.mesh(transformMesh(cylinderMesh(0.8f,0.04f,12),kElmParkX,0.02f,kElmParkZ,0),kCommonSnow[0],kCommonSnow[1],kCommonSnow[2],kMatGround);
 add.mesh(transformMesh(sphereMesh(0.25f,4,6),-0.3f,0.25f,kElmParkZ,0),kCommonSnowMound[0],kCommonSnowMound[1],kCommonSnowMound[2],kMatGround);
 add.mesh(transformMesh(sphereMesh(0.25f,4,6),0.3f,0.25f,kElmParkZ,0),kCommonSnowMound[0],kCommonSnowMound[1],kCommonSnowMound[2],kMatGround);
 // --- Bellringer bell tower at the Bell Chamber trigger (-4,8.9) ---
 add.box(kBellTowerX,0.075f,kBellTowerZ,0.35f,0.075f,0.35f,kKitHistoryPedestal,kMatStone);
 add.box(kBellTowerX,1.0f,kBellTowerZ,0.25f,0.8f,0.25f,kKitBrickAgeDark,kMatBrick);
 add.mesh(transformMesh(coneMesh(0.45f,0.5f,8),kBellTowerX,2.05f,kBellTowerZ,0),kKitSteelSash[0],kKitSteelSash[1],kKitSteelSash[2],kMatSteel);
 add.box(kBellTowerX,1.5f,kBellTowerZ-0.28f,0.1f,0.13f,0.05f,kCommonBrass);
 // --- Bancroft Tower miniature at (-4,0): tapering rough-stone tower ---
 add.box(kBancroftTowerX,0.25f,kBancroftTowerZ,0.3f,0.25f,0.3f,kKitGraniteCurb,kMatStone);
 add.box(kBancroftTowerX,0.725f,kBancroftTowerZ,0.225f,0.225f,0.225f,kKitGraniteCurb,kMatStone);
 add.box(kBancroftTowerX,1.15f,kBancroftTowerZ,0.175f,0.2f,0.175f,kKitGraniteCurb,kMatStone);
 for(float sx:{-1.f,1.f}) for(float sz:{-1.f,1.f})
  add.box(kBancroftTowerX+sx*0.13f,1.4f,kBancroftTowerZ+sz*0.13f,0.045f,0.06f,0.045f,kKitGraniteCurb,kMatStone);
 add.box(kBancroftTowerX,0.2f,kBancroftTowerZ+0.31f,0.075f,0.125f,0.02f,kKitSteelSash,kMatSteel);
 // --- Mechanics Hall elevation at (2,-2): brick hall, arched windows ---
 add.box(kMechanicsHallX,0.45f,kMechanicsHallZ,0.45f,0.35f,0.25f,kKitBrickAgeLight,kMatBrick);
 add.box(kMechanicsHallX,0.86f,kMechanicsHallZ,0.5f,0.06f,0.3f,kKitGraniteCurb,kMatStone);
 for(float wx:{-0.3f,0.f,0.3f})
  add.box(kMechanicsHallX+wx,0.5f,kMechanicsHallZ+0.27f,0.075f,0.175f,0.02f,kKitGlassStorefront,kMatGlass);
 add.box(kMechanicsHallX,0.3f,kMechanicsHallZ+0.27f,0.1f,0.2f,0.02f,kKitMarketWood,kMatWood);
 // --- Brass star for the Common examine at (-5,-2) ---
 add.mesh(transformMesh(cylinderMesh(0.3f,0.02f,8),kWorcesterCommonX,0.01f,kWorcesterCommonZ,0),kCommonBrass[0],kCommonBrass[1],kCommonBrass[2]);
 // --- Plaques: history pedestals at the three documented positions ---
 for(const auto& p:transformModel(buildHistoryPedestal(),kCommonSceneConvention1850X,0,kCommonSceneConvention1850Z,0).parts) m.parts.push_back(p);
 for(const auto& p:transformModel(buildHistoryPedestal(),kCommonSceneBurnsidePlaqueX,0,kCommonSceneBurnsidePlaqueZ,0).parts) m.parts.push_back(p);
 for(const auto& p:transformModel(buildHistoryPedestal(),kCommonSceneElmParkMarkerX,0,kCommonSceneElmParkMarkerZ,0).parts) m.parts.push_back(p);
 return m;
}
// Convergence disc: seven recessed bowl seats in a stone and bronze
// ritual disc at (5,-2). Gated: when unlocked is false the model is
// empty, so the disc and its iconography stay hidden until the
// Convergence is legitimately discovered. Budget under 400 triangles.
inline Model buildCommonConvergenceDisc(bool unlocked) {
 if(!unlocked) return Model{};
 return transformModel(buildConvergenceDisc(),kConvergenceX,0,kConvergenceZ,0);
}
// One combined static model for the slot-0 per-area cache scheme: the
// fountain plus City Hall merged with the paths, monuments, and trees.
// The Convergence disc stays separate and gated.
inline Model buildCommonSceneModel() {
 return mergeModels(buildCommonFountainCityHallModel(),buildCommonPathsMonumentsTreesModel());
}
} // namespace ramen

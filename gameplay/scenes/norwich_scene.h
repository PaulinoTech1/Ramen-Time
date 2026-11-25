// Norwich Street scene (visual re-haul, Sprint C, P2, lowest priority).
// A short older downtown side street: restrained brick and stone
// facades, narrow sidewalk, service doors, daylight slicing into the
// corridor, a closing vista toward broader Main Street. It reads like a
// normal street, not a permanent zombie set.
//
// Pipeline: built only from gameplay/mesh.h primitives and the Sprint A
// kit in gameplay/material_kit.h (read-only here). One combined static
// Model, cached once per GL context, one draw per frame, zero per-frame
// upload. No save-format change, no gameplay change.
//
// Provenance (reference pack, ~/workspace/ramen-time-visual-rehaul/
// reference/): no photo of Norwich Street itself exists, so downtown
// Worcester facades stand in. Palette and brick from norwich-03.jpg
// (Hadley Furniture Building, Worcester, CC BY-SA 3.0,
// https://commons.wikimedia.org/wiki/File:Hadley_Furniture_Bldg.jpg)
// and norwich-02.jpg (Guaranty Bank Building, Worcester, CC BY-SA 4.0,
// https://commons.wikimedia.org/wiki/File:Guaranty_Bank_Building,_Worcester,_Massachusetts.jpg).
// Layout from osm-norwich-z17.png (OSM tile, CC BY-SA 2.0, (c)
// OpenStreetMap contributors) and aerial-downtown.jpg (public domain,
// USGS). AAS facts from gameplay/historical_landmarks.h entry
// "antiquarian_society": founded October 24, 1812; Antiquarian Hall at
// 185 Salisbury Street, begun October 1909, completed late 1910,
// Georgian Revival, U.S. National Historic Landmark. If the game were
// ever distributed, the CC BY-SA images above need their attribution
// carried with it.
//
// Frozen gameplay (gameplay/world.h, unchanged by this file): the
// American Antiquarian Society examine stays at (0,-2), the Lattice
// Bantam machine shop stays at (3,3), the east gate to the Common stays
// at (6.5,0). The west endpoint is closed (no west gate). The AAS
// marker's radius-2 trigger stays uncontested: every opaque prop in
// kNorwichSceneProps keeps its whole footprint outside both radius-2
// trigger circles and at least 0.3 from the east gate plate. Flat
// ground dressing (sidewalk, drains, trench, sunlit band) is at most
// 0.1 tall and walkable; its centres also clear both triggers. No cars.
//
// Deliberate negatives, per 03-scene-contract.md section 9: no permanent
// subway entrance, no barricade, no fictional NY signage, no permanent
// zombie set dressing. The 2024 filming is only a discreet removable
// interpretive stand with a torn fictional production notice, and the
// AAS placard is a museum-style framed panel explicitly labelled with
// the hall's true 185 Salisbury Street location, never presented as a
// relocated building on Norwich Street.
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include "../material_kit.h"
namespace ramen {
// Static cached triangle budget for this scene (03-scene-contract.md
// section 9): under 2,000 triangles total.
inline constexpr std::size_t kNorwichSceneTriangleBudget=2000;
// AAS placard copy. The panel is a museum-style framed historical
// drawing or map panel for the 1910 Antiquarian Hall. The location line
// is the hall's true address, not the street the marker stands on.
// Content lives in examine text; the kit renders no lettering.
inline constexpr const char* kNorwichAasPlacardTitle="American Antiquarian Society";
inline constexpr const char* kNorwichAasPlacardDetail="Antiquarian Hall, completed 1910, Georgian Revival, National Historic Landmark";
inline constexpr const char* kNorwichAasPlacardLocation="185 Salisbury Street, Worcester, Massachusetts";
inline constexpr const char* kNorwichAasPlacardNote="Founded October 24, 1812. The hall stands on Salisbury Street; this panel is a condensed-map stand-in on Norwich Street.";
// Film easter egg copy. A discreet removable interpretive stand with a
// torn fictional production notice. It names the 2024 temporary
// production and says plainly that the set is gone and the street is
// itself again.
inline constexpr const char* kNorwichFilmNoticeTitle="Temporary production notice, 2024";
inline constexpr const char* kNorwichFilmNoticeDetail="A filmed street set for Dead City stood here for a season in 2024 and was struck. No set dressing remains; this is a normal street.";
// One scene module per contract line, plus the Main Street closing
// vista and the flat ground dressing. No module names a subway, a
// barricade, or fictional NY signage.
inline constexpr std::array<const char*,7> kNorwichSceneModules{{
 "north facade","south facade","alley module","AAS placard",
 "film stand","Main Street vista","ground dressing"}};
// Audit record for one prop footprint in plan view (x right/east,
// z south positive). hx/hz are the plan half extents. flatGround marks
// walkable dressing at most 0.1 tall; every other prop is opaque.
struct NorwichSceneProp {
 const char* name;
 float x{}, z{}, hx{}, hz{};
 bool flatGround{false};
};
// Every prop footprint in the scene, for the trigger and gate audit in
// tests/norwich_scene_tests.cpp. Facade walls sit at z about +/-10.28,
// outside the walk bounds (x +/-7, z +/-9.28); the two facade bodies are
// the street boundary itself and are audited as the north and south
// facade entries below, not as walk-space props.
inline constexpr std::array<NorwichSceneProp,19> kNorwichSceneProps{{
 {"north facade",0.f,-10.28f,3.5f,0.15f,false},
 {"south facade",0.f,10.28f,3.5f,0.15f,false},
 {"repaired stone band",0.f,-10.1f,3.f,0.1f,false},
 {"north service door",-4.5f,-10.03f,1.15f,0.15f,false},
 {"iron fire escape",4.5f,-9.98f,0.75f,0.4f,false},
 {"north wall light west",-2.f,-10.06f,0.1f,0.1f,false},
 {"north wall light east",2.f,-10.06f,0.1f,0.1f,false},
 {"south service door",-5.f,10.03f,1.15f,0.15f,false},
 {"mail and notice slots",-5.f,9.9f,0.2f,0.05f,false},
 {"basement window well west",-3.2f,10.03f,0.4f,0.1f,false},
 {"basement window well east",-1.8f,10.03f,0.4f,0.1f,false},
 {"south wall light",0.5f,10.06f,0.1f,0.1f,false},
 {"alley module",-5.9f,-9.98f,0.65f,0.35f,false},
 {"AAS placard",-1.5f,-9.78f,0.4f,0.25f,false},
 {"film stand",5.4f,3.5f,0.35f,0.1f,false},
 {"Main Street vista",8.5f,0.1f,0.3f,1.75f,false},
 {"north sidewalk slab",0.f,-9.68f,6.f,0.6f,true},
 {"south sidewalk slab",0.f,9.68f,6.f,0.6f,true},
 {"patched utility trench",-2.f,3.9f,2.f,0.25f,true},
}};
// Diagonal drainage: two thin rotated ground strips near the north
// curb. angle is the Y rotation in radians, halfLength the plan half
// length. Endpoints are audited in the tests, not just centres.
struct NorwichDrainSegment { float x{}, z{}, angle{}, halfLength{}; };
inline constexpr std::array<NorwichDrainSegment,2> kNorwichSceneDrains{{
 {-4.f,-3.f,0.3f,2.5f},
 {4.5f,-3.4f,0.3f,2.5f},
}};
inline constexpr float kNorwichSceneSunlitBandX=-5.5f;
inline constexpr float kNorwichSceneSunlitBandZ=-9.43f;
namespace norwichDetail {
inline void addBox(Model& m,float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
 m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
}
inline void addPlaced(Model& m,const Model& part,float x,float y,float z,float rotY=0.f) {
 for(const auto& p:transformModel(part,x,y,z,rotY).parts) m.parts.push_back(p);
}
} // namespace norwichDetail
// The full Norwich Street scene as one combined static Model.
// includeFilmStand=false drops the optional removable film stand only;
// every other module is always present. Part count is 150 with the
// stand and 147 without, so 1,800 triangles with it and 1,764 without
// (12 triangles per box part; the kit facades are 50 parts each).
inline Model buildNorwichSceneModel(bool includeFilmStand=true) {
 Model m;
 using namespace norwichDetail;
 // Two facades. Width 7 keeps the kit bay count at 5, the same part
 // count as width 6, so the wider street wall costs nothing. North is
 // the lighter aged brick, south the darker aged brick.
 addPlaced(m,buildBrickFacade(7,3,BrickVariant::AgeLight,163),0,0,-10.28f);
 addPlaced(m,buildBrickFacade(7,3,BrickVariant::AgeDark,173),0,0,10.28f,3.14159f);
 // North facade dressing: repaired stone band, service door, iron
 // fire-escape suggestion, low-profile wall lights.
 addBox(m,0,2.6f,-10.1f,3.f,0.06f,0.04f,kKitCivicStone,kMatStone); // repaired stone band
 addPlaced(m,buildRecessedDoorway(),-4.5f,0,-10.03f); // service door
 addBox(m,4.5f,2.2f,-9.98f,0.7f,0.06f,0.35f,kKitSteelBracket,kMatSteel); // fire-escape platform
 addBox(m,4.5f,2.9f,-10.3f,0.7f,0.04f,0.04f,kKitSteelBracket,kMatSteel); // top rail
 addBox(m,4.5f,2.55f,-10.3f,0.7f,0.04f,0.04f,kKitSteelBracket,kMatSteel); // mid rail
 addBox(m,3.85f,2.55f,-10.3f,0.05f,0.35f,0.05f,kKitSteelBracket,kMatSteel); // rail posts
 addBox(m,5.15f,2.55f,-10.3f,0.05f,0.35f,0.05f,kKitSteelBracket,kMatSteel);
 addBox(m,-2.f,2.f,-10.06f,0.08f,0.12f,0.06f,kKitLanternWarm); // low-profile wall lights
 addBox(m,2.f,2.f,-10.06f,0.08f,0.12f,0.06f,kKitLanternWarm);
 // South facade dressing: service door (west half, clear of the machine
 // shop trigger), mail and notice slots on it, basement window wells,
 // one low-profile wall light.
 addPlaced(m,buildRecessedDoorway(),-5.f,0,10.03f,3.14159f); // service door
 addBox(m,-5.f,1.f,9.9f,0.18f,0.04f,0.02f,kKitSteelGrate,kMatSteel); // mail slot
 addBox(m,-5.f,1.3f,9.9f,0.18f,0.06f,0.02f,kKitSignPlaque); // notice slot
 addBox(m,-3.2f,0.15f,10.03f,0.4f,0.15f,0.1f,kKitSteelSash,kMatSteel); // basement window wells
 addBox(m,-1.8f,0.15f,10.03f,0.4f,0.15f,0.1f,kKitGlassUpperSash,kMatGlass);
 addBox(m,0.5f,2.f,10.06f,0.08f,0.12f,0.06f,kKitLanternWarm); // low-profile wall light
 // Ground dressing, all flat and walkable: narrow sidewalk slabs with
 // curb stone seams on both curbs, diagonal drainage near the north
 // curb, a patched utility trench on the south curb, and a pale sunlit
 // band where daylight slices in at the west end.
 addPlaced(m,buildSidewalkSlab(12),0,0,-9.68f);
 addPlaced(m,buildSidewalkSlab(12),0,0,9.68f,3.14159f);
 for(const auto& d:kNorwichSceneDrains) {
  Model strip;
  addBox(strip,0,0.02f,0,d.halfLength,0.01f,0.08f,kKitGroundAsphalt,kMatGround);
  addPlaced(m,strip,d.x,0,d.z,d.angle);
 }
 addBox(m,-2.f,0.015f,3.9f,2.f,0.015f,0.25f,kKitGroundAsphalt,kMatGround); // patched utility trench
 addBox(m,kNorwichSceneSunlitBandX,0.02f,kNorwichSceneSunlitBandZ,2.f,0.01f,0.3f,kKitHistoryPanel); // daylight band
 // Alley module: a shallow threshold at the closed west end, a dark
 // recessed opening in the north facade line, and one stone jamb.
 // A threshold, not a gate: the west endpoint stays closed.
 addBox(m,-6.f,0.03f,-9.83f,0.5f,0.03f,0.35f,kKitGroundSidewalk,kMatGround); // shallow alley threshold
 addBox(m,-6.f,0.9f,-10.16f,0.45f,0.9f,0.06f,kKitSignBacking); // dark recessed opening
 addBox(m,-5.45f,0.9f,-10.08f,0.08f,0.9f,0.12f,kKitCivicStone,kMatStone); // stone jamb
 // AAS placard: museum-style framed panel on a freestanding pedestal
 // against the north facade, labelled with the true 185 Salisbury
 // Street location (see kNorwichAasPlacardLocation).
 addPlaced(m,buildHistoryPedestal(),-1.5f,0,-9.78f);
 addBox(m,-1.5f,0.92f,-9.68f,0.3f,0.04f,0.02f,kKitSignPlaque); // brass label strip
 // Optional film stand: discreet removable interpretive stand with a
 // torn fictional production notice for the 2024 temporary production.
 if(includeFilmStand) {
  addBox(m,5.4f,0.9f,3.5f,0.3f,0.45f,0.03f,kKitHistoryPanel); // stand panel
  addBox(m,5.4f,0.25f,3.5f,0.04f,0.25f,0.04f,kKitSteelBracket,kMatSteel); // stand leg
  addBox(m,5.4f,1.15f,3.52f,0.22f,0.12f,0.02f,kKitCivicStone); // torn notice strip
 }
 // Closing vista toward broader Main Street: two pale masses beyond the
 // east gate, a reduced silhouette, never a full facade across the street.
 addBox(m,8.5f,1.f,0,0.25f,1.f,1.6f,kKitCivicStone,kMatStone);
 addBox(m,8.6f,0.7f,1.4f,0.25f,0.7f,0.9f,kKitBrickAgeLight,kMatBrick);
 return m;
}
inline std::size_t norwichSceneTriangleCount(const Model& m) { return modelTriangleCount(m); }
} // namespace ramen

// Wave 2 district scenes: Shrewsbury Street and Elm Park (district
// visual identity audit, 2026-12-09).
//
// Audit finding: these were the only two of the twelve districts with
// no scene model at all. Every other district draws a handcrafted
// scene of 51 to 273 parts; Shrewsbury Street and Elm Park drew four
// districtLook marks plus the generic chunk storefront detail that is
// identical in every district (same red awning, tan sign band, and
// lantern colours), so Restaurant Row and the park read as the same
// generic street as everywhere else, and Elm Park got shop fronts.
//
// These scenes follow the Norwich contract: opaque props sit outside
// the walk bounds (x +/-7, z +/-9.28) on the facade line or the side
// edges, flat ground dressing inside is at most 0.1 tall and walkable,
// and every prop footprint clears the radius-2 trigger discs (boss
// spot, district shop, WooBox) and the gate mouths. No new colliders:
// nothing opaque stands in walk space, so nothing needs one. No cars.
// No save-format change, no gameplay change. The kit renders no
// lettering; sign text lives in examine and guide text, and the anchor
// lines below are the copy those surfaces can quote.
//
// Worcester anchors: Shrewsbury Street is Restaurant Row (the area
// name in world.h kAreas); Elm Park is the Highland Street park with
// twin ponds and red footbridges, park land since 1854 (district_look.h
// and kAreas). The ponds, footbridge, tasting counter, and kiosk are
// the existing districtLook marks; these scenes dress around them and
// never overlap them.
#pragma once
#include <array>
#include <cstddef>
#include "../material_kit.h"
namespace ramen {
// Static cached triangle budget per Wave 2 scene, the Norwich budget.
// Both scenes measure well under the heaviest existing districts
// (Canal 3,368 triangles, Kelley Square 2,576).
inline constexpr std::size_t kWave2SceneTriangleBudget=2000;
inline constexpr const char* kShrewsburySceneAnchor=
 "Shrewsbury Street, Restaurant Row, Worcester: red awnings, blade signs, patio tables.";
inline constexpr const char* kElmParkSceneAnchor=
 "Elm Park, Highland Street, Worcester: twin ponds and red footbridges, park land since 1854.";
inline constexpr std::array<const char*,6> kShrewsburySceneModules{{
 "north restaurant facades","south restaurant facades","red awnings and blade signs",
 "menu boards and lanterns","east griffin gateposts","paver tasting lane"}};
inline constexpr std::array<const char*,6> kElmParkSceneModules{{
 "perimeter elms","Highland Street stone walls","south gateposts",
 "1854 history pedestal","north pavilion silhouette","gravel paths"}};
// Audit record for one prop footprint in plan view (x right/east,
// z south positive). hx/hz are the plan half extents. flatGround marks
// walkable dressing at most 0.1 tall; every other prop is opaque and
// stands outside the walk bounds.
struct Wave2SceneProp {
 const char* name;
 float x{}, z{}, hx{}, hz{};
 bool flatGround{false};
};
inline constexpr std::array<Wave2SceneProp,14> kShrewsburySceneProps{{
 {"north facades",0.f,-10.28f,3.5f,0.15f,false},
 {"south facades",0.f,10.28f,3.5f,0.15f,false},
 {"north red awnings",0.f,-10.03f,3.4f,0.35f,false},
 {"south red awnings",0.f,10.03f,2.4f,0.35f,false},
 {"blade signs",0.f,-10.08f,4.6f,0.1f,false},
 {"menu boards",0.f,-9.98f,2.6f,0.1f,false},
 {"warm lanterns",0.f,-9.98f,4.6f,0.1f,false},
 {"sidewalk slabs north",0.f,-9.68f,6.f,0.6f,true},
 {"sidewalk slabs south",0.f,9.68f,6.f,0.6f,true},
 {"east griffin gatepost north",7.6f,-1.2f,0.3f,0.3f,false},
 {"east griffin gatepost south",7.6f,1.2f,0.3f,0.3f,false},
 {"west planter wall",-7.6f,3.5f,0.3f,1.6f,false},
 {"paver tasting lane",0.f,6.5f,5.f,0.4f,true},
 {"paver crosswalk",-3.f,0.f,0.4f,3.f,true},
}};
inline constexpr std::array<Wave2SceneProp,12> kElmParkSceneProps{{
 {"west perimeter elms",-7.7f,0.f,0.35f,7.4f,false},
 {"east perimeter elms",7.7f,0.f,0.35f,7.4f,false},
 {"south stone wall west",-4.f,9.7f,2.2f,0.25f,false},
 {"south stone wall east",4.f,9.7f,2.2f,0.25f,false},
 {"north stone wall west",-4.f,-9.7f,2.2f,0.25f,false},
 {"north stone wall east",4.f,-9.7f,2.2f,0.25f,false},
 {"south gatepost west",-1.6f,9.55f,0.25f,0.25f,false},
 {"south gatepost east",1.6f,9.55f,0.25f,0.25f,false},
 {"1854 history pedestal",-6.2f,-9.55f,0.4f,0.25f,false},
 {"north pavilion silhouette",0.f,-10.1f,2.2f,0.3f,false},
 {"gravel path south",0.f,7.3f,5.f,0.35f,true},
 {"gravel path north",0.f,-6.5f,5.f,0.35f,true},
}};
namespace wave2Detail {
inline void addBox(Model& m,float x,float y,float z,float hx,float hy,float hz,const std::array<float,3>& c,KitMaterial mat=kMatFlat) {
 m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),c[0],c[1],c[2],mat.rough,mat.metal,mat.tex});
}
inline void addPlaced(Model& m,const Model& part,float x,float y,float z,float rotY=0.f) {
 for(const auto& p:transformModel(part,x,y,z,rotY).parts) m.parts.push_back(p);
}
// One elm: trunk plus two canopy spheres at different heights, so the
// silhouette reads by shape and value, never hue alone. Dark and
// light canopies alternate around the perimeter.
inline void addElm(Model& m,float x,float z,bool light) {
 const std::array<float,3> canopy=light?std::array<float,3>{0.28f,0.52f,0.24f}
                                       :std::array<float,3>{0.15f,0.36f,0.17f};
 addBox(m,x,0.9f,z,0.14f,0.9f,0.14f,kKitMarketWood,kMatWood);
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(0.85f,4,6),x,2.3f,z,0),
  canopy[0],canopy[1],canopy[2],kMatFlat.rough,kMatFlat.metal,kMatFlat.tex});
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(0.6f,4,6),x,3.1f,z,0),
  canopy[0]+0.06f,canopy[1]+0.06f,canopy[2]+0.04f,kMatFlat.rough,kMatFlat.metal,kMatFlat.tex});
}
} // namespace wave2Detail
// Shrewsbury Street: Restaurant Row. Brick restaurant facades north
// and south, red awnings at varied widths, blade signs, menu boards,
// warm lanterns, sidewalk slabs, a flat brick paver tasting lane and
// crosswalk, griffin gateposts closing the east end (the East Park
// griffins the residents argue about), and a planter wall west. The
// tasting counter, golden awning, and patio tables are districtLook
// marks and are not duplicated here.
inline Model buildShrewsburySceneModel() {
 Model m;
 using namespace wave2Detail;
 addPlaced(m,buildBrickFacade(7,2,BrickVariant::AgeLight,191),0,0,-10.28f);
 addPlaced(m,buildBrickFacade(7,2,BrickVariant::Patched,197),0,0,10.28f,3.14159f);
 // Red awnings, the Restaurant Row signature, varied widths so the
 // row reads as separate restaurants, not one repeated storefront.
 addPlaced(m,buildAwning(2.5f,kKitMarketRedAwning),-3.2f,1.6f,-10.03f);
 addPlaced(m,buildAwning(3.f,kKitMarketRedAwning),0.f,1.6f,-10.03f);
 addPlaced(m,buildAwning(2.f,kKitMarketRedAwning),3.2f,1.6f,-10.03f);
 addPlaced(m,buildAwning(2.5f,kKitMarketRedAwning),-2.4f,1.6f,10.03f,3.14159f);
 addPlaced(m,buildAwning(2.5f,kKitMarketRedAwning),2.4f,1.6f,10.03f,3.14159f);
 addPlaced(m,buildBladeSign(),-4.6f,2.0f,-10.08f);
 addPlaced(m,buildBladeSign(),4.6f,2.0f,-10.08f);
 addPlaced(m,buildMenuBoard(),-2.6f,1.2f,-9.98f);
 addPlaced(m,buildMenuBoard(),2.6f,1.2f,-9.98f);
 addPlaced(m,buildWarmLantern(),-4.6f,2.8f,-9.98f);
 addPlaced(m,buildWarmLantern(),4.6f,2.8f,-9.98f);
 addPlaced(m,buildSidewalkSlab(12),0,0,-9.68f);
 addPlaced(m,buildSidewalkSlab(12),0,0,9.68f,3.14159f);
 // East griffin gateposts: stone posts with sphere heads closing the
 // east end, where there is no gate. Shape first, colour redundant.
 for(const float gz:{-1.2f,1.2f}) {
  addBox(m,7.6f,0.9f,gz,0.28f,0.9f,0.28f,kKitCivicStone,kMatStone);
  addBox(m,7.6f,1.85f,gz,0.36f,0.08f,0.36f,kKitGraniteCurb,kMatStone);
  m.parts.push_back(ModelPart{transformMesh(sphereMesh(0.3f,4,6),7.6f,2.25f,gz,0),
   kKitCivicStone[0],kKitCivicStone[1],kKitCivicStone[2],kMatStone.rough,kMatStone.metal,kMatStone.tex});
 }
 // West planter wall south of the west gate mouth.
 addPlaced(m,buildLowWallPlanter(3),-7.6f,0,3.5f,1.5708f);
 // Flat brick paver dressing inside the walk: a tasting lane along
 // the south patio row and a crosswalk west of the counter.
 addBox(m,0,0.02f,6.5f,5.f,0.02f,0.4f,kKitPaverRed,kMatGround);
 addPlaced(m,buildPaverCrosswalk(6),-3.f,0,0,1.5708f);
 return m;
}
// Elm Park: a park, not a street. Perimeter elms east and west (the
// east row leaves the east gate mouth open), Highland Street stone
// walls north and south flanking the south gate, stone gateposts, an
// 1854 history pedestal, a north pavilion silhouette behind the kiosk
// mark, and flat gravel paths. No facades, no awnings, no storefront
// dressing: the ponds and red footbridge are districtLook marks and
// are not duplicated here.
inline Model buildElmParkSceneModel() {
 Model m;
 using namespace wave2Detail;
 const float elmZ[]={-7.f,-3.5f,0.f,3.5f,7.f};
 for(int i=0;i<5;i++) addElm(m,-7.7f,elmZ[i],i%2==0);
 // East row skips z=0: the east gate mouth stays open and readable.
 for(int i=0;i<5;i++) if(elmZ[i]!=0.f) addElm(m,7.7f,elmZ[i],i%2!=0);
 // Stone walls along Highland Street (south) and the north edge,
 // broken at the south gate.
 for(const float wx:{-4.f,4.f}) {
  addBox(m,wx,0.45f,9.7f,2.2f,0.45f,0.25f,kKitGraniteCurb,kMatStone);
  addBox(m,wx,0.95f,9.7f,2.2f,0.06f,0.32f,kKitCivicStone,kMatStone);
  addBox(m,wx,0.45f,-9.7f,2.2f,0.45f,0.25f,kKitGraniteCurb,kMatStone);
  addBox(m,wx,0.95f,-9.7f,2.2f,0.06f,0.32f,kKitCivicStone,kMatStone);
 }
 for(const float gx:{-1.6f,1.6f}) {
  addBox(m,gx,0.8f,9.55f,0.24f,0.8f,0.24f,kKitCivicStone,kMatStone);
  m.parts.push_back(ModelPart{transformMesh(sphereMesh(0.26f,4,6),gx,1.85f,9.55f,0),
   kKitCivicStone[0],kKitCivicStone[1],kKitCivicStone[2],kMatStone.rough,kMatStone.metal,kMatStone.tex});
 }
 // 1854 history pedestal at the north-west corner.
 addPlaced(m,buildHistoryPedestal(),-6.2f,0,-9.55f);
 addBox(m,-6.2f,0.92f,-9.45f,0.3f,0.04f,0.02f,kKitSignPlaque);
 // North pavilion silhouette behind the kiosk mark: posts and a
 // shallow roof on the north edge, a park shelter, not a storefront.
 for(const float px:{-2.f,-0.7f,0.7f,2.f})
  addBox(m,px,1.1f,-10.1f,0.09f,1.1f,0.09f,kKitMarketWood,kMatWood);
 addBox(m,0,2.3f,-10.1f,2.2f,0.09f,0.35f,kKitBrickAgeDark,kMatBrick);
 addBox(m,0,2.05f,-10.1f,2.2f,0.05f,0.28f,kKitMarketWood,kMatWood);
 // Flat gravel paths inside the walk, clear of both ponds (z 0.4 to
 // 3.2) and of every trigger disc.
 addBox(m,0,0.02f,7.3f,5.f,0.02f,0.35f,kKitGroundSidewalk,kMatGround);
 addBox(m,0,0.02f,-6.5f,5.f,0.02f,0.35f,kKitGroundSidewalk,kMatGround);
 return m;
}
} // namespace ramen

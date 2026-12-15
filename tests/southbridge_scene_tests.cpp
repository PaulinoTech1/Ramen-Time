// Southbridge Street scene tests (visual re-haul, Sprint B, stream w12).
// The scene builds on the new pipeline, stays inside the contract budgets,
// keeps the three facades visually distinct, leaves every frozen trigger
// and gate coordinate untouched, and keeps every prop clear of the
// radius-2 triggers and the gate plates.
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "gameplay/scenes/southbridge_scene.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"southbridge scene assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool hasColor(const Model& m,float r,float g,float b) {
 for(const auto& p:m.parts) if(near(p.r,r) && near(p.g,g) && near(p.b,b)) return true;
 return false;
}
float dist2d(float x1,float z1,float x2,float z2) {
 const float dx=x1-x2, dz=z1-z2; return std::sqrt(dx*dx+dz*dz);
}
// Closest distance from a point to an axis-aligned XZ rectangle.
float distToRect(float px,float pz,float minX,float maxX,float minZ,float maxZ) {
 const float cx=std::fmin(std::fmax(px,minX),maxX);
 const float cz=std::fmin(std::fmax(pz,minZ),maxZ);
 return dist2d(px,pz,cx,cz);
}
} // namespace
int main() {
 const auto car=buildSouthbridgeLunchCar();
 const auto miss=buildMissRamenFacade();
 const auto totality=buildTotalityWallFacade();
 const auto bettys=buildHurricaneBettysFacade();
 const auto chimney=buildSouthbridgeChimneyworks();
 const auto scene=buildSouthbridgeScene();
 // --- The scene builds: non-empty, valid meshes, deterministic ---
 {
  require(!car.parts.empty() && !miss.parts.empty() && !totality.parts.empty(),"the lunch car and the west and center facades build");
  require(!bettys.parts.empty() && !chimney.parts.empty() && !scene.parts.empty(),"the east facade, the chimneyworks, and the full scene build");
  require(modelMeshesValid(car) && modelMeshesValid(miss) && modelMeshesValid(totality),"the lunch car and the west and center facades have valid meshes");
  require(modelMeshesValid(bettys) && modelMeshesValid(chimney) && modelMeshesValid(scene),"the east facade, the chimneyworks, and the full scene have valid meshes");
  const auto again=buildSouthbridgeScene();
  require(again.parts.size()==scene.parts.size(),"the scene build is deterministic in part count");
  require(modelTriangleCount(again)==modelTriangleCount(scene),"the scene build is deterministic in triangle count");
  const auto b0=modelBounds(scene), b1=modelBounds(again);
  require(near(b0.minX,b1.minX) && near(b0.maxX,b1.maxX) && near(b0.minZ,b1.minZ) && near(b0.maxZ,b1.maxZ),"the scene build is deterministic in bounds");
 }
 // --- Budgets: each facade under 1,200, the lunch car under 800, the scene under 3,000 ---
 {
  require(car.parts.size()==28,"the lunch car includes sash windows and a glazed entrance");
  require(modelTriangleCount(car)==336,"the lunch car has 336 triangles");
  require(modelTriangleCount(car)<=kSouthbridgeLunchCarBudget,"the lunch car is inside its 800-triangle budget");
  require(miss.parts.size()==43,"the Miss Ramen facade has 43 parts");
  require(modelTriangleCount(miss)==516,"the Miss Ramen facade has 516 triangles");
  require(modelTriangleCount(miss)<=kSouthbridgeFacadeBudget,"the Miss Ramen facade is inside its 1,200-triangle budget");
  require(totality.parts.size()==26,"the Totality wall facade has 26 parts");
  require(modelTriangleCount(totality)==316,"the Totality wall facade has 316 triangles");
  require(modelTriangleCount(totality)<=kSouthbridgeFacadeBudget,"the Totality wall facade is inside its 1,200-triangle budget");
  require(bettys.parts.size()==17,"the Hurricane Betty's facade has 17 parts");
  require(modelTriangleCount(bettys)==204,"the Hurricane Betty's facade has 204 triangles");
  require(modelTriangleCount(bettys)<=kSouthbridgeFacadeBudget,"the Hurricane Betty's facade is inside its 1,200-triangle budget");
  require(modelTriangleCount(chimney)==132,"the chimneyworks has 132 triangles");
  require(scene.parts.size()==133,"the full scene has 133 parts (97 facade/dressing + 20 PR4 entrance + 16 Betty entrance)");
  require(modelTriangleCount(scene)==1624,"the full scene has 1,624 triangles (1,192 + 240 PR4 entrance + 192 Betty entrance)");
  require(modelTriangleCount(scene)<=kSouthbridgeSceneBudget,"the full scene is inside its 3,000-triangle budget");
  require(modelTriangleCount(scene)==modelTriangleCount(miss)+modelTriangleCount(totality)+modelTriangleCount(bettys)+modelTriangleCount(chimney)+456,"the scene total is the facades plus chimneyworks, parapet, PR4 entrance, and Betty entrance");
 }
 // --- The three facades are visually distinct: distinct bounds and palettes ---
 {
  const auto bm=modelBounds(miss), bt=modelBounds(totality), bb=modelBounds(bettys);
  require(near(bm.maxX-bm.minX,3.8f) && near(bt.maxX-bt.minX,5.8f) && near(bb.maxX-bb.minX,3.8f),"the facade widths are 3.8, 5.8, and 3.8");
  require(near(bm.maxY,2.6f) && near(bt.maxY,4.3f) && near(bb.maxY,2.2f),"the facade heights are 2.6, 4.3, and 2.2");
  auto distinct=[&](const MeshBounds& a,const MeshBounds& b) {
   return std::fabs((a.maxX-a.minX)-(b.maxX-b.minX))>=0.2f || std::fabs(a.maxY-b.maxY)>=0.2f;
  };
  require(distinct(bm,bt) && distinct(bm,bb) && distinct(bt,bb),"each facade pair differs in width or height by at least 0.2");
  require(hasColor(miss,kKitDinerCream[0],kKitDinerCream[1],kKitDinerCream[2]),"the Miss Ramen facade carries the cream lunch-car body");
  require(hasColor(miss,kKitDinerBlue[0],kKitDinerBlue[1],kKitDinerBlue[2]),"the Miss Ramen facade carries the blue pillar and awning stripes");
  require(hasColor(totality,kSouthMuralTeal[0],kSouthMuralTeal[1],kSouthMuralTeal[2]),"the Totality wall facade carries the teal mural backing");
  require(hasColor(totality,kKitNeonOrange[0],kKitNeonOrange[1],kKitNeonOrange[2]),"the Totality wall facade carries the warm neon tower panels");
  require(hasColor(bettys,kSouthOpaqueGlazing[0],kSouthOpaqueGlazing[1],kSouthOpaqueGlazing[2]),"the Hurricane Betty's facade carries opaque glazing");
  require(!hasColor(miss,kSouthMuralTeal[0],kSouthMuralTeal[1],kSouthMuralTeal[2]),"the mural teal appears only on the Totality wall facade");
  require(!hasColor(bettys,kKitDinerCream[0],kKitDinerCream[1],kKitDinerCream[2]),"the lunch-car cream appears only on the Miss Ramen facade");
 }
 // --- The mural is original placeholder art, with its rights tracked ---
 {
  require(kSouthbridgeMuralAsset.rights==MuralRightsStatus::OriginalPlaceholder,"the mural rights status is OriginalPlaceholder");
  require(std::strcmp(kSouthbridgeMuralAsset.title,"Southbridge geometric placeholder")==0,"the mural asset carries its title");
  require(hasColor(totality,kSouthMuralMustard[0],kSouthMuralMustard[1],kSouthMuralMustard[2]),"the mural carries original geometric placeholder shapes");
 }
 // --- Frozen gameplay: trigger and gate coordinates are unchanged ---
 {
  require(near(kMissRamenX,-5.f) && near(kMissRamenZ,-2.f),"Miss Ramen stays at (-5,-2)");
  require(near(kTotalityWallX,0.f) && near(kTotalityWallZ,-2.f),"the Totality wall stays at (0,-2)");
  require(near(kHurricaneBettysX,5.f) && near(kHurricaneBettysZ,-2.f),"Hurricane Betty's stays at (5,-2)");
  require(near(kChimneyworksX,0.f) && near(kChimneyworksZ,3.f),"the Chimney Rooster chimneyworks stays at (0,3)");
  const auto& def=kAreas[static_cast<std::size_t>(AreaId::SouthbridgeStreet)];
  require(def.id==AreaId::SouthbridgeStreet,"the Southbridge area definition is itself");
  require(near(def.westGateX,-6.f) && near(def.eastGateX,6.f),"the west and east gates stay at (-6,0) and (6,0)");
  require(def.north==AreaId::PortlandStreet && near(def.northGateZ,-8.78f),"the north gate still leads to Portland Street at (0,-8.78)");
  require(def.northStreet!=nullptr && std::strcmp(def.northStreet,"Green Street and Franklin Street")==0,"the north gate is still Green Street and Franklin Street");
  require(def.south==AreaId::Count,"Southbridge Street still has no south gate");
  require(near(kSouthbridgeMissX,kMissRamenX) && near(kSouthbridgeTotalityX,kTotalityWallX) && near(kSouthbridgeBettysX,kHurricaneBettysX),"each facade is centred on its own trigger x");
 }
 // --- Clearance: no prop inside a radius-2 trigger or within 0.3 of a gate plate ---
 {
  // Triggers, from world.h constants.
  const float triggers[4][2]={{kMissRamenX,kMissRamenZ},{kTotalityWallX,kTotalityWallZ},{kHurricaneBettysX,kHurricaneBettysZ},{kChimneyworksX,kChimneyworksZ}};
  // Gate plates, from native.cpp drawDistrict: west/east plates are 0.5
  // half-wide in x and 0.8 half-deep in z; the north plate is 0.8
  // half-wide in x and 0.5 half-deep in z, centred on the kAreas gate.
  const auto& def=kAreas[static_cast<std::size_t>(AreaId::SouthbridgeStreet)];
  const float plates[3][4]={
   {def.westGateX-0.5f,def.westGateX+0.5f,-0.8f,0.8f},
   {def.eastGateX-0.5f,def.eastGateX+0.5f,-0.8f,0.8f},
   {-0.8f,0.8f,def.northGateZ-0.5f,def.northGateZ+0.5f}};
  for(const auto& part:scene.parts) {
   const auto b=meshBounds(part.mesh);
   // Living Worcester PR4 exception, documented in the scene
   // header: the diner entrance frame stands at its own trigger
   // by design (visible door = interaction zone). Gate-plate
   // clearance below still applies to every part.
   const float cx=(b.minX+b.maxX)/2.f,cz=(b.minZ+b.maxZ)/2.f;
   const bool entrance=(cx>=-6.3f && cx<=-3.4f && cz>=-3.2f && cz<=-1.6f)
    || (cx>=3.3f && cx<=6.1f && cz>=-3.2f && cz<=-1.6f); // Betty entrance frame, same contract
   if(!entrance) for(const auto& t:triggers) {
    const float d=distToRect(t[0],t[1],b.minX,b.maxX,b.minZ,b.maxZ);
    require(d>=2.0f,"no scene part sits inside a radius-2 trigger outside the diner/Betty entrances");
   }
   for(const auto& p:plates) {
    // Distance between two rectangles: zero when they overlap.
    const float dx=std::fmax(p[0]-b.maxX,0.f)+std::fmax(b.minX-p[1],0.f);
    const float dz=std::fmax(p[2]-b.maxZ,0.f)+std::fmax(b.minZ-p[3],0.f);
    const float gap=(dx==0.f && dz==0.f)?0.f:std::sqrt(dx*dx+dz*dz);
    require(gap>=0.3f,"no scene part sits within 0.3 of a gate plate");
   }
  }
 }
 // Entrance contract against actual geometry (PR4).
 {
  const auto entrance=buildMissRamenEntrance();
  require(entrance.parts.size()==20,"the diner entrance is built from real geometry");
  bool mat=false,menu=false,sign=false; int tabs=0;
  for(const auto& part:entrance.parts) {
   const auto b=meshBounds(part.mesh);
   const float cx=(b.minX+b.maxX)/2.f,cz=(b.minZ+b.maxZ)/2.f;
   if(b.maxY<=0.05f && near(cx,kMissRamenX,0.01f) && near(cz,kMissRamenZ,0.01f)) mat=true;
   if(cx>-3.9f && b.maxY>1.f) menu=true;
   if(near(cx,-5.f,0.01f) && b.minY>2.4f) sign=true;
   if(cz>-2.85f && cz<-2.6f && b.minY>1.9f && b.maxY<2.2f) ++tabs;
   if(b.maxY>0.15f && b.minY<1.6f)
    require(!(cx>-5.5f && cx<-4.5f && cz>-3.1f && cz<-2.2f),"the diner approach lane stays open");
  }
  require(mat && menu && sign && tabs==6,"mat, menu board, #812 sign, and striped awning tabs stand at the trigger");
 }
 std::cout<<"southbridge scene tests: "<<checks<<" checks passed\n";
}

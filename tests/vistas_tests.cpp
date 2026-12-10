// Vistas tests (visual re-haul, stream 16).
// Distant marker silhouettes only: Bancroft Tower, Mechanics Hall,
// Elm Park, Green Hill Park, American Antiquarian Society.
// Union Station is NOT in this registry: the Portland scene owns the
// single canonical Union Station vista (e01 dedupe, 2026-11-10).
// Each vista builds, stays under 400 triangles, is flagged background-only
// (not walkable, not a trigger), and renders only from the area the scene
// contract places it in. No vista is placed in a block the fact register
// forbids: no landmark is relocated into the wrong fictional block.
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include "gameplay/procedural_textures.h"
#include "gameplay/vistas.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"vistas assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
} // namespace
int main() {
 require(kVistaCount==5,"five vistas are defined");
 require(validVistas(),"the vista registry is valid");
 // Each vista builds, is valid, deterministic, and inside budget.
 for(int i=0;i<kVistaCount;i++) {
  const auto id=static_cast<VistaId>(i);
  const auto* v=vistaById(id);
  require(v!=nullptr,"every vista id resolves");
  const auto m=vistaModel(id);
  require(!m.parts.empty(),"every vista builds a non-empty model");
  require(modelMeshesValid(m),"every vista mesh is valid");
  require(modelTriangleCount(m)>0 && modelTriangleCount(m)<=kVistaTriangleBudget,"every vista is under the 400-triangle budget");
  require(modelTriangleCount(vistaModel(id))==modelTriangleCount(m),"a vista rebuild is deterministic");
  const auto placed=vistaPlacedModel(id);
  require(modelMeshesValid(placed),"every placed vista mesh is valid");
  require(modelTriangleCount(placed)==modelTriangleCount(m),"placement keeps the triangle count");
  const auto b=modelBounds(placed);
  require(b.minY>=-0.001f,"every placed vista sits on or above the ground");
  require(b.maxY<=5.f,"every placed vista stays under 5 units tall");
  for(const auto& p:placed.parts) {
   require(p.r>=0 && p.r<=1 && p.g>=0 && p.g<=1 && p.b>=0 && p.b<=1,"every vista part colour is in 0..1");
   require(p.textureSlot>=-1 && p.textureSlot<kAtlasTileCount,"every vista texture slot is -1 or a real atlas tile");
   require(p.roughness>=0 && p.roughness<=1 && p.metalness>=0 && p.metalness<=1,"every vista roughness and metalness is in 0..1");
  }
 }
 // Exact triangle counts, so a silent geometry change is caught.
 require(modelTriangleCount(buildBancroftTowerVista())==108,"Bancroft Tower relief is 108 triangles");
 require(modelTriangleCount(buildMechanicsHallVista())==96,"Mechanics Hall relief is 96 triangles");
 require(modelTriangleCount(buildElmParkVista())==228,"Elm Park green mass is 228 triangles");
 require(modelTriangleCount(buildGreenHillParkVista())==236,"Green Hill Park green mass is 236 triangles");
 require(modelTriangleCount(buildAntiquarianSocietyVista())==120,"AAS panel is 120 triangles");
 // Background-only: not walkable, not a trigger.
 for(int i=0;i<kVistaCount;i++) {
  const auto* v=vistaById(static_cast<VistaId>(i));
  require(v->backgroundOnly,"every vista is flagged background-only");
  require(!v->walkable,"no vista is walkable geometry");
  require(!v->trigger,"no vista is a trigger");
 }
 // Placement: each vista renders only from its contract area, and from
 // no other area. This is the no-relocation rule in code form.
 {
  const AreaId areas[10]={AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake};
  for(int i=0;i<kVistaCount;i++) {
   const auto id=static_cast<VistaId>(i);
   const auto* v=vistaById(id);
   for(int a=0;a<10;a++) {
    const bool visible=vistaVisibleInArea(id,areas[a]);
    require(visible==(areas[a]==v->area),"a vista is visible only in its own area");
   }
  }
  require(vistaVisibleInArea(VistaId::BancroftTower,AreaId::WorcesterCommon),"Bancroft Tower relief is on the Common");
  require(vistaVisibleInArea(VistaId::MechanicsHall,AreaId::WorcesterCommon),"Mechanics Hall relief is on the Common");
  require(vistaVisibleInArea(VistaId::ElmPark,AreaId::WorcesterCommon),"Elm Park green mass is from the Common");
  require(vistaVisibleInArea(VistaId::GreenHillPark,AreaId::Market),"Green Hill Park green mass is from the Market");
  require(vistaVisibleInArea(VistaId::AntiquarianSociety,AreaId::NorwichStreet),"AAS panel is on Norwich Street");
  // Forbidden blocks, named explicitly so a relocation is caught by name.
  require(!vistaVisibleInArea(VistaId::BancroftTower,AreaId::Market),"Bancroft Tower is not in the Market");
  require(!vistaVisibleInArea(VistaId::BancroftTower,AreaId::PortlandStreet),"Bancroft Tower is not on Portland Street");
  require(!vistaVisibleInArea(VistaId::MechanicsHall,AreaId::Market),"Mechanics Hall is not in the Market");
  require(!vistaVisibleInArea(VistaId::MechanicsHall,AreaId::PortlandStreet),"Mechanics Hall is not on Portland Street");
  require(!vistaVisibleInArea(VistaId::ElmPark,AreaId::Market),"Elm Park is not a Market area");
  require(!vistaVisibleInArea(VistaId::ElmPark,AreaId::QuinsigamondLake),"Elm Park is not at the lake");
  require(!vistaVisibleInArea(VistaId::GreenHillPark,AreaId::WorcesterCommon),"Green Hill Park is not on the Common");
  require(!vistaVisibleInArea(VistaId::GreenHillPark,AreaId::QuinsigamondLake),"Green Hill Park is not a live park shell at the lake");
  require(!vistaVisibleInArea(VistaId::AntiquarianSociety,AreaId::WorcesterCommon),"the AAS panel is not on the Common");
  require(!vistaVisibleInArea(VistaId::AntiquarianSociety,AreaId::Market),"the AAS panel is not in the Market");
  for(int i=0;i<kVistaCount;i++) {
   const auto id=static_cast<VistaId>(i);
   require(!vistaVisibleInArea(id,AreaId::TechnocopiaLobby),"no vista is inside the Technocopia lobby");
   require(!vistaVisibleInArea(id,AreaId::TechnocopiaResearch),"no vista is on the Technocopia research floor");
   require(!vistaVisibleInArea(id,AreaId::Canal),"no vista is in the Canal District");
   require(!vistaVisibleInArea(id,AreaId::KelleySquare),"no vista is in Kelley Square");
   require(!vistaVisibleInArea(id,AreaId::SouthbridgeStreet),"no vista is on Southbridge Street");
  }
 }
 // Backdrop placement: distant masses sit outside the walk bounds, beyond
 // the facade line at about +/-7.1; reliefs sit at their examine spot and
 // stay narrow enough not to block a walking lane.
 {
  const auto* elm=vistaById(VistaId::ElmPark);
  require(elm->distant && near(elm->backdropX,-2.f) && near(elm->backdropZ,-11.08f),"Elm Park backdrop sits north of the Common, toward the Elm Park district (district visual depth 3)");
  require(near(elm->examineX,-2.f) && near(elm->examineZ,-2.f),"Elm Park examine stays at (-2,-2)");
  const auto* gh=vistaById(VistaId::GreenHillPark);
  require(gh->distant && near(gh->backdropX,2.f) && near(gh->backdropZ,-11.08f),"Green Hill Park backdrop sits beyond the Market facade line");
  require(near(gh->examineX,2.f) && near(gh->examineZ,0.f),"Green Hill Park guide stand stays at (2,0)");
  const auto* banc=vistaById(VistaId::BancroftTower);
  require(!banc->distant && near(banc->backdropX,-4.f) && near(banc->backdropZ,0.f),"Bancroft Tower relief sits at (-4,0)");
  const auto* mech=vistaById(VistaId::MechanicsHall);
  require(!mech->distant && near(mech->backdropX,2.f) && near(mech->backdropZ,-2.f),"Mechanics Hall relief sits at (2,-2)");
  const auto* aas=vistaById(VistaId::AntiquarianSociety);
  require(!aas->distant && near(aas->backdropX,0.f) && near(aas->backdropZ,-2.f),"AAS panel sits at (0,-2)");
  for(int i=0;i<kVistaCount;i++) {
   const auto* v=vistaById(static_cast<VistaId>(i));
   if(v->distant) {
    require(std::fabs(v->backdropX)>7.f || std::fabs(v->backdropZ)>9.28f,"a distant vista backdrop is outside the walk bounds");
   } else {
    const auto b=modelBounds(vistaPlacedModel(static_cast<VistaId>(i)));
    require(b.maxX-b.minX<=1.2f,"a relief vista is at most 1.2 units wide");
   }
  }
 }
 // Fact register: true locations, no disputed numbers, no relocated claim.
 {
  const auto* banc=vistaById(VistaId::BancroftTower);
  require(std::strstr(banc->realLocation,"Salisbury Park")!=nullptr,"Bancroft Tower real location is Salisbury Park");
  require(std::strstr(banc->label,"1900")!=nullptr,"Bancroft Tower label keeps its 1900 date");
  const auto* mech=vistaById(VistaId::MechanicsHall);
  require(std::strstr(mech->realLocation,"321 Main Street")!=nullptr,"Mechanics Hall real location is 321 Main Street");
  const auto* elm=vistaById(VistaId::ElmPark);
  require(std::strstr(elm->label,"One of the first")!=nullptr,"Elm Park is one of the first, not the first");
  const auto* gh=vistaById(VistaId::GreenHillPark);
  require(std::strstr(gh->realLocation,"301 Green Hill Parkway")!=nullptr,"Green Hill Park real location is 301 Green Hill Parkway");
  require(std::strstr(gh->label,"almost 500 acres")!=nullptr,"Green Hill Park under-claims acreage as almost 500");
  require(std::strstr(gh->label,"470")==nullptr && std::strstr(gh->label,"480")==nullptr && std::strstr(gh->label,"482")==nullptr,"Green Hill Park asserts no single disputed acreage number");
  const auto* aas=vistaById(VistaId::AntiquarianSociety);
  require(std::strstr(aas->realLocation,"185 Salisbury Street")!=nullptr,"AAS real location is 185 Salisbury Street");
  require(std::strstr(aas->label,"185 Salisbury Street")!=nullptr,"AAS label states its true 185 Salisbury Street location");
  require(std::strstr(aas->label,"not on Norwich Street")!=nullptr,"AAS label says it is not on Norwich Street");
  for(int i=0;i<kVistaCount;i++) {
   const auto* v=vistaById(static_cast<VistaId>(i));
   require(std::strstr(v->label,"car")==nullptr,"no vista label mentions a car");
   require(v->provenance!=nullptr && *v->provenance!='\0',"every vista records provenance");
  }
  require(vistaById(VistaId::Count)==nullptr,"an out-of-range vista id resolves to null");
 }
 // Per-area combined models: only the areas with vistas get geometry,
 // and the combined total stays cheap.
 {
  std::size_t total=0;
  for(int a=0;a<10;a++) {
   const auto area=static_cast<AreaId>(a);
   const auto m=buildAreaVistaModel(area);
   require(modelMeshesValid(m),"every area vista model is valid");
   total+=modelTriangleCount(m);
   if(area==AreaId::WorcesterCommon) require(modelTriangleCount(m)==108+96+228,"the Common vista total is 432 triangles");
   if(area==AreaId::Market) require(modelTriangleCount(m)==236,"the Market vista total is 236 triangles");
   if(area==AreaId::NorwichStreet) require(modelTriangleCount(m)==120,"the Norwich vista total is 120 triangles");
   if(area!=AreaId::WorcesterCommon && area!=AreaId::Market && area!=AreaId::NorwichStreet)
    require(modelTriangleCount(m)==0,"areas without a vista get no vista geometry");
  }
  require(total==788,"all five vistas total 788 triangles");
 }
 std::cout<<"vistas: "<<checks<<" checks passed\n";
 return 0;
}

// District visual depth pass 3 (2026-12-10): cross-district audit of
// all twelve areas. Pins: signage streets agree across every gate,
// marks separate from their ground without red-green hue, wet
// grounds keep adjacent seams, every district scene model is finite
// and in-gamut, and three gaps found by the audit stay fixed: the
// Elm Park vista sits north of the Common toward the Elm Park
// district (it predated the district and sat south, on the Kelley
// side), the Southbridge banner pair is not a red-vs-green identical
// pair, and the Technocopia interiors carry no districtLook marks
// (the interior branch never draws them; the scene shells own the
// rooms, so the marks were dead data duplicating scene furniture).
#include <cmath>
#include <cstring>
#include <iostream>
#include <string>
#include "gameplay/district_identity.h"
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/technocopia_scene.h"
#include "gameplay/scenes/wave2_scenes.h"
#include "gameplay/vistas.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<"district-visual-depth3 assertion failed: "<<why<<"\n";std::exit(1);}}
static float lum(float r,float g,float b){return 0.299f*r+0.587f*g+0.114f*b;}
static float rgSafe(float ar,float ag,float ab,float br,float bg,float bb){
 return std::fabs(lum(ar,ag,ab)-lum(br,bg,bb))+std::fabs(ab-bb);
}
static float l1(float ar,float ag,float ab,float br,float bg,float bb){
 return std::fabs(ar-br)+std::fabs(ag-bg)+std::fabs(ab-bb);
}
static void sceneSane(const Model& m,const char* why){
 require(!m.parts.empty(),why);
 require(modelTriangleCount(m)>0,why);
 for(const auto& p:m.parts){
  require(p.r>=0.f&&p.r<=1.f&&p.g>=0.f&&p.g<=1.f&&p.b>=0.f&&p.b<=1.f,why);
  for(const auto& v:p.mesh.vertices)
   require(std::isfinite(v.x+v.y+v.z+v.shade),why);
 }
}
int main(){
 // Signage: every gated side names a street, and the reciprocal
 // side of the same gate names the same street.
 int gates=0;
 for(int i=0;i<12;i++){
  const auto& def=kAreas[static_cast<std::size_t>(i)];
  require(!districtSignText(static_cast<AreaId>(i)).empty(),"every district has sign text");
  if(def.south!=AreaId::Count){
   gates++;
   const auto& other=kAreas[static_cast<std::size_t>(def.south)];
   require(other.north==static_cast<AreaId>(i),"south gate is reciprocal");
   require(def.southStreet!=nullptr&&other.northStreet!=nullptr&&
           std::strcmp(def.southStreet,other.northStreet)==0,
           "both sides of a gate name the same street");
  }
  if(def.north!=AreaId::Count){
   const auto& other=kAreas[static_cast<std::size_t>(def.north)];
   require(other.south==static_cast<AreaId>(i),"north gate is reciprocal");
  }
  if(def.west!=AreaId::Count)
   require(kAreas[static_cast<std::size_t>(def.west)].east==static_cast<AreaId>(i),"west gate is reciprocal");
  if(def.east!=AreaId::Count)
   require(kAreas[static_cast<std::size_t>(def.east)].west==static_cast<AreaId>(i),"east gate is reciprocal");
 }
 require(gates==4,"four north-south gate streets audited"); // RT-13 grid: Shrewsbury, Grafton, Foster, Green/Franklin
 // Marks read against their own ground without red-green hue, and
 // wet grounds (native subtracts .08/.06/.03 at full wetness) keep
 // every adjacent seam.
 int marks=0;
 for(int i=0;i<12;i++){
  const auto look=districtLook(static_cast<AreaId>(i));
  for(int m=0;m<look.count;m++){
   marks++;
   const auto& mark=look.marks[static_cast<std::size_t>(m)];
   require(rgSafe(mark.r,mark.g,mark.b,look.groundR,look.groundG,look.groundB)>=0.04f,
           "every district mark separates from its ground without red-green hue");
   require(l1(mark.r,mark.g,mark.b,look.groundR,look.groundG,look.groundB)>=0.10f,
           "every district mark separates from its ground by value");
  }
  const auto& def=kAreas[static_cast<std::size_t>(i)];
  const AreaId neighbours[4]={def.west,def.east,def.south,def.north};
  for(const AreaId other:neighbours){
   if(other==AreaId::Count||static_cast<int>(other)<i) continue;
   const auto b=districtLook(other);
   require(rgSafe(look.groundR-0.08f,look.groundG-0.06f,look.groundB-0.03f,
                  b.groundR-0.08f,b.groundG-0.06f,b.groundB-0.03f)>=0.04f,
           "wet adjacent grounds separate without red-green hue");
  }
 }
 require(marks>=30,"district marks audited across all twelve areas");
 // Gap 1: Elm Park is the Common's north neighbour (Highland
 // Street); its vista backdrop and examine spot sit north too.
 const auto* elm=vistaById(VistaId::ElmPark);
 require(elm!=nullptr&&elm->area==AreaId::WorcesterCommon,"Elm Park vista is seen from the Common");
 require(elm->backdropZ<-9.28f,"Elm Park vista backdrop sits north, toward the Elm Park district");
 require(elm->examineZ<0.f,"Elm Park vista examine spot faces north");
 // Gap 2: the Southbridge hanging banners are a matched pair; they
 // must not differ by red-vs-green hue alone.
 const auto south=districtLook(AreaId::SouthbridgeStreet);
 require(south.count>=2,"Southbridge carries its banner pair");
 require(rgSafe(south.marks[0].r,south.marks[0].g,south.marks[0].b,
                south.marks[1].r,south.marks[1].g,south.marks[1].b)>=0.20f,
         "Southbridge banner pair separates without red-green hue");
 // Gap 3: interiors draw only their scene shells; districtLook
 // marks there are never drawn and must not pose as dressing.
 require(districtLook(AreaId::TechnocopiaLobby).count==0,
         "Technocopia Lobby carries no undrawn district marks");
 require(districtLook(AreaId::TechnocopiaResearch).count==0,
         "Technocopia Research carries no undrawn district marks");
 // Every district scene model builds finite and in gamut (the GLES
 // and Vulkan paths share these CPU derivations).
 sceneSane(buildMarketSceneModel(),"Market scene sane");
 sceneSane(buildCanalSceneModel(),"Canal scene sane");
 sceneSane(buildKelleySceneModel(),"Kelley scene sane");
 sceneSane(buildCommonSceneModel(),"Common scene sane");
 sceneSane(buildPortlandSceneModel(),"Portland scene sane");
 sceneSane(buildSouthbridgeScene(),"Southbridge scene sane");
 sceneSane(buildNorwichSceneModel(true),"Norwich scene sane");
 sceneSane(buildLakeSceneModel(0.f),"Lake dry scene sane");
 sceneSane(buildLakeSceneModel(1.f),"Lake wet scene sane");
 sceneSane(buildTechnocopiaLobbyModel(),"Technocopia lobby scene sane");
 sceneSane(buildTechnocopiaFloor6Model(true),"Technocopia floor 6 high scene sane");
 sceneSane(buildTechnocopiaFloor6Model(false),"Technocopia floor 6 low scene sane");
 sceneSane(buildShrewsburySceneModel(),"Shrewsbury scene sane");
 sceneSane(buildElmParkSceneModel(),"Elm Park scene sane");
 std::cout<<"district-visual-depth3 checks="<<checks<<" marks="<<marks<<" PASS\n";
}

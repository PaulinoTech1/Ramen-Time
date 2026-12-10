// District visual depth pass 4 (2026-12-10): edge representation,
// vista registry, and lake water derivations. Pins: every outdoor
// district's edge palette separates from its own ground without
// red-green hue, corrupt area/segment/walker inputs fail closed
// instead of indexing kAreas out of bounds (segfault on base) or
// casting NaN to int, the vista registry accepts all twelve areas
// (its bound predated Wave 2), and corrupt lake wetness reads as
// dry instead of painting NaN water. Denominator: 10 outdoor edge
// kinds against their grounds, 5 vistas, 16 scene models re-pinned
// finite/in-gamut including corrupt-parameter builds.
#include <cmath>
#include <iostream>
#include <limits>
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
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<"district-visual-depth4 assertion failed: "<<why<<"\n";std::exit(1);}}
static float lum(float r,float g,float b){return 0.299f*r+0.587f*g+0.114f*b;}
static float rgSafe(float ar,float ag,float ab,float br,float bg,float bb){
 return std::fabs(lum(ar,ag,ab)-lum(br,bg,bb))+std::fabs(ab-bb);
}
static void sceneSane(const Model& m,const char* why){
 require(!m.parts.empty(),why);
 for(const auto& p:m.parts){
  require(std::isfinite(p.r+p.g+p.b),why);
  require(p.r>=0.f&&p.r<=1.f&&p.g>=0.f&&p.g<=1.f&&p.b>=0.f&&p.b<=1.f,why);
  for(const auto& v:p.mesh.vertices)
   require(std::isfinite(v.x+v.y+v.z+v.shade),why);
 }
}
int main(){
 const float nan=std::numeric_limits<float>::quiet_NaN();
 const float inf=std::numeric_limits<float>::infinity();
 // Edge palette against the ground it borders, every outdoor
 // district. Storefront edges draw in facade colours, pinned
 // against the ground the same way.
 int outdoor=0;
 for(int i=0;i<12;i++){
  const auto area=static_cast<AreaId>(i);
  if(!areaHasEdgeRepresentation(area)) continue;
  outdoor++;
  const auto look=districtLook(area);
  const auto kind=areaEdgeKind(area);
  if(kind==AreaEdgeKind::Storefront){
   require(rgSafe(look.facadeR,look.facadeG,look.facadeB,
                  look.groundR,look.groundG,look.groundB)>=0.08f,
           "storefront edge separates from its ground without red-green hue");
  }else{
   const auto pal=areaEdgePalette(kind);
   require(rgSafe(pal.bodyR,pal.bodyG,pal.bodyB,
                  look.groundR,look.groundG,look.groundB)>=0.08f,
           "edge body separates from its ground without red-green hue");
   require(rgSafe(pal.topR,pal.topG,pal.topB,
                  look.groundR,look.groundG,look.groundB)>=0.08f,
           "edge top separates from its ground without red-green hue");
  }
 }
 require(outdoor==10,"ten outdoor districts carry edge representation");
 // Pond rim stones against the Elm Park lawn and pond water.
 const auto elm=districtLook(AreaId::ElmPark);
 require(rgSafe(kPondRimColor[0],kPondRimColor[1],kPondRimColor[2],
                elm.groundR,elm.groundG,elm.groundB)>=0.08f,
         "pond rim separates from the lawn without red-green hue");
 // Corrupt area ids fail closed: no segments, no boxes, no kind
 // claim beyond the fence default, and no kAreas read.
 for(const int bad:{-3,-1,12,99}){
  const auto area=static_cast<AreaId>(bad);
  require(!areaHasEdgeRepresentation(area),"corrupt area carries no edge representation");
  require(areaEdgeSegments(area).count==0,"corrupt area yields no edge segments");
  require(areaEdgeBoxCount(area)==0,"corrupt area yields no edge boxes");
 }
 // Corrupt segments: post count never casts NaN/inf to int and
 // saturates; authored segments keep their counts.
 require(areaEdgePostCount({0.f,0.f,nan,nan,AreaEdgeKind::Fence})==1,"NaN segment posts fail closed");
 require(areaEdgePostCount({0.f,0.f,inf,inf,AreaEdgeKind::CanalRail})<=101,"huge segment posts saturate");
 require(areaEdgePostCount({0.f,0.f,-5.f,-5.f,AreaEdgeKind::Fence})==
         areaEdgePostCount({0.f,0.f,5.f,5.f,AreaEdgeKind::Fence}),
         "post count reads extents by magnitude");
 require(areaEdgePostCount({0.f,0.f,0.18f,kWalkBoundZ,AreaEdgeKind::Fence})==7,
         "authored fence run post count unchanged");
 // Deep water: a non-finite walker repairs to its previous spot
 // instead of staying NaN; valid crossings are unchanged.
 {
  float x=nan,z=1.8f;
  resolveDeepWater(AreaId::ElmPark,0.f,1.8f,x,z);
  require(x==0.f&&z==1.8f,"NaN walker repairs to its previous position");
  x=nan;z=nan;
  resolveDeepWater(AreaId::ElmPark,nan,nan,x,z);
  require(x==0.f&&z==0.f,"fully corrupt walker repairs to the origin");
  x=-3.2f;z=0.2f;
  require(resolveDeepWater(AreaId::ElmPark,-3.2f,-0.5f,x,z)&&z==-0.5f,
          "pond entry still blocked axis-separated");
  x=0.f;z=1.8f;
  require(!resolveDeepWater(AreaId::ElmPark,0.f,1.0f,x,z),"footbridge still crossable");
 }
 // Vista registry: valid as authored, and its area bound covers
 // all twelve districts (Wave 2 included).
 require(validVistas(),"vista registry valid");
 require(static_cast<int>(AreaId::Count)==12,"twelve districts in the vista bound");
 for(int i=0;i<kVistaCount;i++){
  const auto* v=vistaById(static_cast<VistaId>(i));
  require(v!=nullptr&&std::isfinite(v->backdropX+v->backdropZ+v->examineX+v->examineZ),
          "vista spots finite");
 }
 require(vistaById(static_cast<VistaId>(99))==nullptr,"corrupt vista id is no vista");
 require(buildAreaVistaModel(static_cast<AreaId>(99)).parts.empty(),
         "corrupt area draws no vista");
 // Lake water: corrupt wetness/z read as dry/shallow, never NaN.
 const auto dry=lakeRainWater(0.f);
 for(const float w:{nan,inf,-inf,-5.f}){
  const auto c=lakeRainWater(w);
  require(std::isfinite(c[0]+c[1]+c[2]),"corrupt wetness paints finite water");
  if(!std::isfinite(w)||w<0.f)
   require(c==dry,"corrupt wetness reads as dry");
 }
 const auto shallow=lakeWaterColourAtZ(kLakeWaterlineZ);
 require(lakeWaterColourAtZ(nan)==shallow,"corrupt depth reads as the waterline");
 sceneSane(buildLakeSceneModel(nan),"lake NaN-wetness scene sane");
 sceneSane(buildLakeSceneModel(inf),"lake infinite-wetness scene sane");
 // Scene denominator re-pin, corrupt-parameter builds included.
 sceneSane(buildMarketSceneModel(),"Market scene sane");
 sceneSane(buildCanalSceneModel(),"Canal scene sane");
 sceneSane(buildKelleySceneModel(),"Kelley scene sane");
 sceneSane(buildCommonSceneModel(),"Common scene sane");
 sceneSane(buildPortlandSceneModel(),"Portland scene sane");
 sceneSane(buildSouthbridgeScene(),"Southbridge scene sane");
 sceneSane(buildNorwichSceneModel(true),"Norwich scene sane");
 sceneSane(buildNorwichSceneModel(false),"Norwich no-film scene sane");
 sceneSane(buildLakeSceneModel(0.f),"Lake dry scene sane");
 sceneSane(buildLakeSceneModel(1.f),"Lake wet scene sane");
 sceneSane(buildTechnocopiaLobbyModel(),"Technocopia lobby scene sane");
 sceneSane(buildTechnocopiaFloor6Model(true),"Technocopia floor 6 high scene sane");
 sceneSane(buildTechnocopiaFloor6Model(false),"Technocopia floor 6 low scene sane");
 sceneSane(buildShrewsburySceneModel(),"Shrewsbury scene sane");
 sceneSane(buildElmParkSceneModel(),"Elm Park scene sane");
 std::cout<<"district-visual-depth4 checks="<<checks<<" outdoor="<<outdoor<<" PASS\n";
}

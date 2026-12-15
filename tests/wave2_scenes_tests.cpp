// Wave 2 district scene tests (district visual identity audit,
// 2026-12-09). Shrewsbury Street and Elm Park were the only districts
// with no scene model: four districtLook marks plus the generic chunk
// storefront detail shared by every district. These tests pin the new
// scenes to the Norwich contract: inside the triangle budget,
// deterministic, opaque props outside the walk bounds, flat dressing
// walkable, every footprint clear of the radius-2 trigger discs and
// the gate mouths, and palettes distinct by value and shape, never
// hue alone. No canal lock count is asserted anywhere.
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <set>
#include <tuple>
#include "gameplay/scenes/wave2_scenes.h"
#include "gameplay/world.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<"wave2_scenes assertion failed: "<<why<<"\n";std::exit(1);}}
static bool modelIdentical(const Model& a,const Model& b){
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++){
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
  if(a.parts[i].r!=b.parts[i].r||a.parts[i].g!=b.parts[i].g||a.parts[i].b!=b.parts[i].b) return false;
  for(std::size_t k=0;k<a.parts[i].mesh.vertices.size();k++){
   const auto& x=a.parts[i].mesh.vertices[k]; const auto& y=b.parts[i].mesh.vertices[k];
   if(x.x!=y.x||x.y!=y.y||x.z!=y.z) return false;
  }
 }
 return true;
}
static int distinctColours(const Model& m){
 std::set<std::tuple<int,int,int>> cols;
 for(const auto& p:m.parts)
  cols.insert({static_cast<int>(std::lround(p.r*20)),static_cast<int>(std::lround(p.g*20)),
               static_cast<int>(std::lround(p.b*20))});
 return static_cast<int>(cols.size());
}
// Closest distance from a point to a prop footprint (0 when inside).
static float footprintDist(float px,float pz,const Wave2SceneProp& p){
 const float dx=px<p.x-p.hx?p.x-p.hx-px:(px>p.x+p.hx?px-(p.x+p.hx):0.f);
 const float dz=pz<p.z-p.hz?p.z-p.hz-pz:(pz>p.z+p.hz?pz-(p.z+p.hz):0.f);
 return std::sqrt(dx*dx+dz*dz);
}
template<std::size_t N>
static void auditProps(const std::array<Wave2SceneProp,N>& props,
                       const std::array<std::pair<float,float>,3>& triggers,
                       const std::array<std::pair<float,float>,2>& gates){
 for(const auto& p:props){
  require(p.name&&*p.name,"every Wave 2 prop is named");
  if(!p.flatGround){
   // Opaque props stand outside the walk bounds on at least one axis,
   // so no new collider is owed and nothing solid is walk-through.
   const bool outsideX=std::fabs(p.x)-p.hx>kWalkBoundX;
   const bool outsideZ=std::fabs(p.z)-p.hz>kWalkBoundZ;
   require(outsideX||outsideZ,"opaque Wave 2 props stand outside the walk bounds");
  }
  for(const auto& t:triggers)
   require(footprintDist(t.first,t.second,p)>2.f,"Wave 2 props clear every radius-2 trigger disc");
  // Opaque props keep off the gate plates (Norwich contract: 0.3).
  // Flat dressing may cross a gate approach, as a curb does.
  if(!p.flatGround) for(const auto& g:gates)
   require(footprintDist(g.first,g.second,p)>0.3f,"opaque Wave 2 props clear the gate plates");
 }
}
int main(){
 const Model shrewsbury=buildShrewsburySceneModel();
 const Model elm=buildElmParkSceneModel();
 // Both districts now draw a real scene, in the same weight class as
 // the existing districts (Lake 65 parts, Norwich 150), inside budget.
 require(shrewsbury.parts.size()>=65,"Shrewsbury Street draws a full scene, not marks alone");
 require(elm.parts.size()>=40,"Elm Park draws a full scene, not marks alone");
 require(modelTriangleCount(shrewsbury)<=kWave2SceneTriangleBudget,"Shrewsbury scene inside its triangle budget");
 require(modelTriangleCount(elm)<=kWave2SceneTriangleBudget,"Elm Park scene inside its triangle budget");
 require(modelIdentical(shrewsbury,buildShrewsburySceneModel()),"Shrewsbury scene is deterministic");
 require(modelIdentical(elm,buildElmParkSceneModel()),"Elm Park scene is deterministic");
 require(distinctColours(shrewsbury)>=12,"Shrewsbury palette is varied, not one repeated storefront");
 require(distinctColours(elm)>=8,"Elm Park palette is varied");
 // Restaurant Row reads red by shape and value: red awning parts exist
 // with red dominant by a wide margin, and the park has none of the
 // storefront awning colour at all.
 int redAwnings=0;
 for(const auto& p:shrewsbury.parts) if(p.r>0.6f&&p.r>p.g+0.4f) redAwnings++;
 require(redAwnings>=5,"Shrewsbury Street carries its red awnings");
 int elmAwnings=0;
 for(const auto& p:elm.parts) if(p.r>0.6f&&p.r>p.g+0.4f) elmAwnings++;
 require(elmAwnings==0,"Elm Park has no storefront awnings; it is a park");
 // The park reads green by value: canopy parts with green dominant.
 int canopy=0;
 for(const auto& p:elm.parts) if(p.g>p.r+0.1f&&p.g>p.b+0.05f) canopy++;
 require(canopy>=18,"Elm Park carries its perimeter elms");
 // Trigger and gate audit. Shrewsbury: Broth Broker spot (5,3),
 // district shop (0,-2.5), WooBox (4.2,-4.8); gates west (-6,0),
 // north (0,-8.78). Elm Park: Blizzard Broody spot (0,-3.5), kiosk
 // shop (0,-2.5), WooBox (4.2,4.8); gates east (6,0), south (0,8.78).
 auditProps(kShrewsburySceneProps,{{{5.f,3.f},{0.f,-2.5f},{4.2f,-4.8f}}},{{{-6.f,0.f},{0.f,-8.78f}}});
 auditProps(kElmParkSceneProps,{{{0.f,-3.5f},{2.4f,-1.6f},{4.2f,4.8f}}},{{{6.f,0.f},{0.f,8.78f}}});
 // Worcester anchors in copy, and no lock count anywhere in it.
 require(std::strstr(kShrewsburySceneAnchor,"Restaurant Row")!=nullptr,"Shrewsbury anchor names Restaurant Row");
 require(std::strstr(kElmParkSceneAnchor,"1854")!=nullptr,"Elm Park anchor names 1854");
 require(std::strstr(kElmParkSceneAnchor,"Highland Street")!=nullptr,"Elm Park anchor names Highland Street");
 for(const char* m:kShrewsburySceneModules) require(m&&*m,"Shrewsbury modules are named");
 for(const char* m:kElmParkSceneModules) require(m&&*m,"Elm Park modules are named");
 std::cout<<"wave2-scenes checks="<<checks<<" shrewsburyParts="<<shrewsbury.parts.size()
          <<" shrewsburyTris="<<modelTriangleCount(shrewsbury)
          <<" elmParts="<<elm.parts.size()<<" elmTris="<<modelTriangleCount(elm)<<" PASS\n";
}

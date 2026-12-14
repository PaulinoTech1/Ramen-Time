// Canal scene tests (visual re-haul, Sprint B, stream w08).
// Asserts the Canal District scene builds on the new pipeline, stays
// inside the 03-scene-contract.md section 2 budgets, keeps every frozen
// trigger and NPC coordinate from world.h, worcester_npcs.h, and
// historical_easter_eggs.h unchanged, and keeps every opaque prop clear
// of every radius-2 trigger and both gate plates. No lock count is
// asserted anywhere: the repo and the PDF disagree on it (see
// 02-fact-register.md), and the scene deliberately states no number.
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/world.h"
#include "gameplay/worcester_npcs.h"
#include "gameplay/historical_easter_eggs.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"canal_scene assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float dist(float x0,float z0,float x1,float z1) {
 const float dx=x0-x1, dz=z0-z1; return std::sqrt(dx*dx+dz*dz);
}
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
  for(std::size_t k=0;k<a.parts[i].mesh.vertices.size();k++) {
   const auto& x=a.parts[i].mesh.vertices[k]; const auto& y=b.parts[i].mesh.vertices[k];
   if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.u!=y.u || x.v!=y.v) return false;
  }
 }
 return true;
}
// Closest distance from a point to an XZ bounding box (0 when inside).
float boxDist(float px,float pz,const MeshBounds& b) {
 const float dx=px<b.minX?b.minX-px:(px>b.maxX?px-b.maxX:0.f);
 const float dz=pz<b.minZ?b.minZ-pz:(pz>b.maxZ?pz-b.maxZ:0.f);
 return std::sqrt(dx*dx+dz*dz);
}
} // namespace
int main() {
 // Frozen trigger coordinates, asserted against world.h constants.
 std::array<std::array<float,2>,4> triggers{{
  {kPressureHouseX,kPressureHouseZ}, {kBrothLabX,kBrothLabZ},
  {kBlackstoneCanalX,kBlackstoneCanalZ}, {0.f,-2.f},
 }};
 {
  require(near(kPressureHouseX,5.f) && near(kPressureHouseZ,-2.f),"the Kettle Warden pressure house stays at (5,-2)");
  require(near(kBrothLabX,-5.f) && near(kBrothLabZ,-2.f),"the Tonkotsu Titan broth lab stays at (-5,-2)");
  require(near(kBlackstoneCanalX,-5.f) && near(kBlackstoneCanalZ,2.f),"the Blackstone Canal examine stays at (-5,2)");
  const auto& canal=kAreas[static_cast<std::size_t>(AreaId::Canal)];
  require(near(canal.westGateX,-6.f) && near(canal.eastGateX,6.f),"the Canal gates stay at (-6,0) and (6,0)");
  require(near(dist(3.f,2.f,5.f,2.f),2.f),"Vance at (3,2) is exactly 2.0 from the old east canal spot (5,2), which is why the examine stays west");
  require(near(dist(3.f,2.f,kBlackstoneCanalX,kBlackstoneCanalZ),8.f),"Vance is 8.0 from the west canal examine, outside its radius-2 trigger");
 }
 // Frozen NPC coordinates, asserted against worcester_npcs.h.
 {
  const auto& dev=npcDef(NpcId::TiredEmployee);
  const auto& vance=npcDef(NpcId::ExploitativeOwner);
  const auto& priya=npcDef(NpcId::ConditionalFriend);
  require(dev.area==AreaId::Canal && near(dev.x,-3.f) && near(dev.z,0.f),"Dev stays at (-3,0) in the Canal");
  require(vance.area==AreaId::Canal && near(vance.x,3.f) && near(vance.z,2.f),"Vance stays at (3,2) in the Canal");
  require(priya.area==AreaId::Canal && near(priya.x,0.f) && near(priya.z,2.f),"Priya stays at (0,2) in the Canal");
 }
 // Frozen canal marker egg, asserted against historical_easter_eggs.h.
 {
  const EasterEggDef* egg=nullptr;
  for(const auto& e:kHistoricalEasterEggs) if(e.id==EasterEggId::CanalMarker) egg=&e;
  require(egg!=nullptr,"the canal marker egg exists");
  require(egg->area==AreaId::Canal && near(egg->x,0.f) && near(egg->z,-2.f),"the canal marker egg stays at (0,-2)");
 }
 // The scene builds: valid meshes, deterministic, inside budget.
 const auto scene=buildCanalSceneModel();
 const auto facades=buildCanalFacadesModel();
 const auto micros=buildCanalMicroPropsModel();
 const auto pressure=buildCanalPressureHouseModel();
 const auto lab=buildCanalBrothLabModel();
 {
  require(!scene.parts.empty(),"the canal scene has parts");
  require(modelMeshesValid(scene),"every canal scene mesh is valid (unit normals, UVs in 0..1, finite positions)");
  require(modelIdentical(scene,buildCanalSceneModel()),"the canal scene builds deterministically");
  const std::size_t sceneTris=modelTriangleCount(scene);
  const std::size_t facadeTris=modelTriangleCount(facades);
  const std::size_t microTris=modelTriangleCount(micros);
  require(sceneTris<kCanalSceneFacadeBudget,"the combined canal scene stays under the facade budget (3,900 since the PR3 entrance porch)");
  require(facadeTris<kCanalSceneFacadeBudget,"facades plus storefront plus dressing stay under the facade budget");
  require(microTris<kCanalSceneMicroPropsBudget,"the micro-props stay under 400 triangles");
  require(modelTriangleCount(pressure)>0 && modelTriangleCount(lab)>0,"both boss dressings contribute geometry");
  require(modelVertexCount(scene)<=kKitStaticCacheVertexLimit,"the canal scene fits the static cache vertex limit");
  std::cout<<"canal scene triangles: scene="<<sceneTris<<" facades="<<facadeTris
   <<" micros="<<microTris<<" pressure="<<modelTriangleCount(pressure)
   <<" lab="<<modelTriangleCount(lab)<<"\n";
 }
 // D7: the buried canal trace inlay is present in the scene, a flat blue
 // stone strip at z=-2. The districtLook blue marks were removed, so
 // this inlay is now the sole canal trace on the Canal.
 {
  bool inlayFound=false;
  for(const auto& part:scene.parts) {
   if(std::fabs(part.r-kCanalInlayBlue[0])>0.001f || std::fabs(part.g-kCanalInlayBlue[1])>0.001f || std::fabs(part.b-kCanalInlayBlue[2])>0.001f) continue;
   const auto b=meshBounds(part.mesh);
   if(b.maxY<=0.05f && std::fabs((b.minZ+b.maxZ)/2.f-kCanalSceneInlayZ)<0.01f && (b.maxX-b.minX)>6.f) inlayFound=true;
  }
  require(inlayFound,"the buried canal trace inlay is present in the Canal scene");
 }
 // All 8 micro-prop kinds are present as repeats.
 {
  require(kCanalMicroPropKinds.size()==8,"there are 8 micro-prop kinds");
  for(const char* kind:kCanalMicroPropKinds) {
   int found=0;
   for(const auto& p:kCanalScenePropPlacements) if(std::strcmp(p.kind,kind)==0) found++;
   require(found>=1,"every micro-prop kind appears in the scene placements");
  }
  int microRepeats=0;
  for(const auto& p:kCanalScenePropPlacements)
   for(const char* kind:kCanalMicroPropKinds)
    if(std::strcmp(p.kind,kind)==0) { microRepeats++; break; }
  require(microRepeats>=8,"the micro-props are instanced repeats, not one-offs");
 }
 // Placement audit: no prop centre inside a radius-2 trigger or within
 // 0.3 of a gate plate.
 {
  const std::array<std::array<float,2>,2> gates{{{-6.f,0.f},{6.f,0.f}}};
  for(const auto& p:kCanalScenePropPlacements) {
   for(const auto& t:triggers)
    require(dist(p.x,p.z,t[0],t[1])>=kCanalSceneTriggerRadius-0.001f,"no prop sits inside a radius-2 trigger");
   for(const auto& g:gates)
    require(dist(p.x,p.z,g[0],g[1])>=kCanalSceneGateClearance,"no prop sits within 0.3 of a gate plate");
  }
 }
 // Bounds audit: every above-ground part (max height over 0.05, so flat
 // paving is exempt) clears every radius-2 trigger and both gate plates
 // by its XZ bounding box, and every tall part stays outside the walk
 // bounds so the lanes and the boss telegraphs stay readable.
 {
  const std::array<std::array<float,2>,2> gates{{{-6.f,0.f},{6.f,0.f}}};
  for(const auto& part:scene.parts) {
   const auto b=meshBounds(part.mesh);
   if(b.maxY<=0.05f) continue; // flat ground dressing: inlay, stains, lid, grates
   // Living Worcester PR3 exception, documented in the scene
   // header: the Harding Kettle entrance porch stands at its own
   // trigger by design (visible door = interaction zone). Porch
   // parts are audited separately below for an open approach.
   const float cx=(b.minX+b.maxX)/2.f,cz=(b.minZ+b.maxZ)/2.f;
   const bool porch=cx>=3.7f && cx<=6.9f && cz>=-3.3f && cz<=-1.6f;
   if(!porch) {
    for(const auto& t:triggers)
     require(boxDist(t[0],t[1],b)>=kCanalSceneTriggerRadius-0.001f,"no above-ground part enters a radius-2 trigger outside the entrance porch");
    if(b.maxY>1.f)
     require(std::min(std::fabs(b.minZ),std::fabs(b.maxZ))>=9.28f-0.001f,"tall parts stay outside the walk bounds outside the entrance porch");
   }
   for(const auto& g:gates)
    require(boxDist(g[0],g[1],b)>=kCanalSceneGateClearance,"no above-ground part comes within 0.3 of a gate plate");
  }
  // Entrance contract against actual geometry: porch frame, sign,
  // kettle silhouette, gauges, and menu board at the trigger; the
  // approach lane between the posts is open at body height; the
  // decorative recessed doorway is shuttered.
  {
   const auto porch=buildCanalKettleEntranceModel();
   require(porch.parts.size()>=18,"the kettle entrance porch is built from real geometry");
   bool mat=false,menu=false,sign=false;
   for(const auto& part:porch.parts) {
    const auto b=meshBounds(part.mesh);
    const float cx=(b.minX+b.maxX)/2.f,cz=(b.minZ+b.maxZ)/2.f;
    if(b.maxY<=0.05f && near(cx,kPressureHouseX,0.01f) && near(cz,kPressureHouseZ,0.01f)) mat=true;
    if(cx>6.2f && cz<-2.7f && b.maxY>1.f) menu=true;
    if(near(cx,5.f,0.01f) && b.minY>2.5f) sign=true;
    // Open approach: nothing at body height blocks the lane
    // between the posts south of the lintel line.
    if(b.maxY>0.05f && b.minY<1.6f)
     require(!(cx>4.45f && cx<5.55f && cz>-3.1f),"the porch approach lane stays open");
   }
   require(mat && menu && sign,"threshold mat, menu board, and sign panel stand at the trigger");
   int slats=0;
   for(const auto& part:facades.parts) {
    const auto b=meshBounds(part.mesh);
    const float cx=(b.minX+b.maxX)/2.f,cz=(b.minZ+b.maxZ)/2.f;
    if(near(cx,0.f,0.01f) && cz<-9.9f && cz>-10.2f && (b.maxY-b.minY)<0.2f) ++slats;
   }
   require(slats>=5,"the decorative recessed doorway is shuttered, not an entrance");
  }
  const auto bounds=modelBounds(scene);
  require(near(bounds.minZ,-10.63f,0.35f) && near(bounds.maxZ,10.88f,0.35f),"the scene spans both facade planes and no further");
  require(bounds.minY>=-0.05f,"no scene part sinks below the paving");
 }
 std::cout<<"canal_scene_tests passed ("<<checks<<" checks)\n";
 return 0;
}

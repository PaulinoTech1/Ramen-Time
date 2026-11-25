// Cutaway (world navigation design, section 1): occluder groups, stubs,
// the oblique blocking test, hysteresis, and composition.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include "../gameplay/cutaway.h"
#include "../gameplay/scenes/portland_scene.h"
#include "../gameplay/scenes/southbridge_scene.h"
#include "../gameplay/scenes/canal_scene.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
// A box from (x0,y0,z0) to (x1,y1,z1) as one model part.
static ModelPart boxPart(float x0,float y0,float z0,float x1,float y1,float z1) {
 return ModelPart{transformMesh(boxMesh((x1-x0)/2,(y1-y0)/2,(z1-z0)/2),(x0+x1)/2,(y0+y1)/2,(z0+z1)/2,0),.5f,.5f,.5f};
}
static OccluderGroup groupOf(float x0,float y0,float z0,float x1,float y1,float z1) {
 OccluderGroup g; g.minX=x0; g.maxX=x1; g.minY=y0; g.maxY=y1; g.minZ=z0; g.maxZ=z1; return g;
}
static std::size_t vertexCount(const Model& m) { std::size_t n=0; for(const auto& p:m.parts) n+=p.mesh.vertices.size(); return n; }
static float maxY(const Model& m) { float y=-1e9f; for(const auto& p:m.parts) for(const auto& v:p.mesh.vertices) y=std::max(y,v.y); return y; }
int main() {
 // --- Splitting ---
 {
  Model m;
  m.parts.push_back(boxPart(-5,0,0,-4,.2f,1)); // kerb, short
  m.parts.push_back(boxPart(0,0,0,1,3,1));     // tall A
  m.parts.push_back(boxPart(4,0,0,5,3,1));     // tall B, 3 units away
  const auto split=splitForCutaway(m);
  std::size_t total=split.base.parts.size(); for(const auto& f:split.full) total+=f.parts.size();
  require(total==3,"splitting keeps every part exactly once");
  require(split.groups.size()==2,"two separate tall boxes form two groups");
  require(split.base.parts.size()==1,"the short kerb stays in base");
  require(split.full.size()==split.groups.size() && split.stub.size()==split.groups.size(),"one full and one stub model per group");
 }
 {
  Model m;
  m.parts.push_back(boxPart(0,0,0,1,3,1));
  m.parts.push_back(boxPart(1.03f,0,0,2,3,1)); // neighbouring facade, only touching
  const auto split=splitForCutaway(m);
  require(split.groups.size()==2,"touching neighbour facades stay separate (review finding: street-long groups)");
 }
 {
  Model m;
  m.parts.push_back(boxPart(0,0,0,2,3,2));
  m.parts.push_back(boxPart(.2f,3,.2f,1.8f,4,1.8f)); // a roof stacked on the same footprint
  const auto split=splitForCutaway(m);
  require(split.groups.size()==1,"overlapping stacked parts of one building cluster");
 }
 // Interiors keep their look (spec section 1; review finding: the Technocopia shell clustered into one room-sized group).
 {
  require(!areaUsesCutaway(AreaId::TechnocopiaLobby) && !areaUsesCutaway(AreaId::TechnocopiaResearch),"Technocopia interiors never use the cutaway");
  require(!areaUsesCutaway(AreaId::Market),"the Market hall is not an area scene");
  require(areaUsesCutaway(AreaId::PortlandStreet) && areaUsesCutaway(AreaId::Canal) && areaUsesCutaway(AreaId::SouthbridgeStreet),"outdoor streets use the cutaway");
 }
 {
  Model m;
  m.parts.push_back(boxPart(0,0,0,2,3,1));      // tall wall
  m.parts.push_back(boxPart(.5f,0,.5f,1.5f,.4f,1.5f)); // short awning base overlapping the wall footprint
  const auto split=splitForCutaway(m);
  require(split.groups.size()==1 && split.full[0].parts.size()==2 && split.base.parts.empty(),"short parts on a tall footprint join it");
 }
 // --- Stubs ---
 {
  Model m; m.parts.push_back(boxPart(0,0,0,1,3,1)); m.parts.push_back(boxPart(0,.8f,0,1,1.4f,1));
  const auto s=stubModel(m);
  require(s.parts.size()==1 && maxY(s)<=kCutawayStubY+1e-6f,"stub clamps and drops");
 }
 {
  Model m; m.parts.push_back(boxPart(0,2,0,1,2.5f,1));
  require(stubModel(m).parts.empty(),"fully-raised group stubs to no parts");
 }
 // --- Blocking ---
 {
  const auto front=groupOf(-1,0,1,1,3,2);
  require(groupBlocksPoint(front,0,0),"building in front blocks");
  require(!groupBlocksPoint(groupOf(-1,0,-3,1,3,-2),0,0),"building behind does not block");
  require(!groupBlocksPoint(front,3,0),"side-by-side does not block");
  require(groupBlocksPoint(front,0,1.5f),"doorway player stubs the building");
 }
 // --- Hysteresis ---
 {
  std::vector<OccluderGroup> groups{groupOf(-1,0,1,1,3,2)};
  CutawayState st; st.reset(1);
  float xs[1]={0},zs[1]={0}; bool present[1]={true};
  require(st.step(groups,xs,zs,present,1) && st.stubbed[0],"a blocked group stubs on the first frame");
  xs[0]=5;
  bool ok=true;
  for(int f=1;f<kCutawayHoldFrames;f++) { const bool changed=st.step(groups,xs,zs,present,1); ok=ok && !changed && st.stubbed[0]; }
  require(ok,"hysteresis holds the stub for 19 clear frames");
  require(st.step(groups,xs,zs,present,1) && !st.stubbed[0],"hysteresis releases on the 20th clear frame");
 }
 {
  std::vector<OccluderGroup> groups{groupOf(-1,0,1,1,3,2)};
  CutawayState st; st.reset(1);
  float xs[2]={0,0},zs[2]={0,0}; bool present[2]={true,true};
  st.step(groups,xs,zs,present,2);
  xs[0]=5; // player 1 leaves; player 2 still behind
  for(int f=0;f<40;f++) st.step(groups,xs,zs,present,2);
  require(st.stubbed[0],"union across players holds the stub");
  xs[1]=5;
  for(int f=0;f<kCutawayHoldFrames;f++) st.step(groups,xs,zs,present,2);
  require(!st.stubbed[0],"the stub releases 20 frames after the last player leaves");
 }
 {
  std::vector<OccluderGroup> groups{groupOf(-1,0,1,1,3,2)};
  CutawayState st; st.reset(1);
  const float nan=std::numeric_limits<float>::quiet_NaN();
  float xs[2]={nan,0},zs[2]={nan,0}; bool present[2]={true,false};
  require(!st.step(groups,xs,zs,present,2) && !st.stubbed[0],"non-finite and absent players are ignored");
 }
 {
  std::vector<OccluderGroup> three{groupOf(-1,0,1,1,3,2),groupOf(4,0,1,5,3,2),groupOf(8,0,1,9,3,2)};
  CutawayState st; st.reset(3);
  float xs[1]={8.5f},zs[1]={0}; bool present[1]={true};
  st.step(three,xs,zs,present,1);
  std::vector<OccluderGroup> two{groupOf(-1,0,1,1,3,2),groupOf(4,0,1,5,3,2)};
  xs[0]=20;
  st.step(two,xs,zs,present,1);
  require(st.stubbed.size()==2 && st.clearFrames.size()==2 && !st.stubbed[0] && !st.stubbed[1],"resize on new group count clears state");
 }
 // --- Composition ---
 {
  Model m;
  m.parts.push_back(boxPart(-5,0,0,-4,.2f,1));
  m.parts.push_back(boxPart(0,0,0,1,3,1));
  m.parts.push_back(boxPart(4,0,0,5,3,1));
  const auto split=splitForCutaway(m);
  const auto none=composeCutaway(split,std::vector<bool>(split.groups.size(),false));
  const auto all=composeCutaway(split,std::vector<bool>(split.groups.size(),true));
  std::size_t fullParts=split.base.parts.size(),fullVerts=vertexCount(split.base),stubParts=split.base.parts.size(),stubVerts=vertexCount(split.base);
  for(std::size_t i=0;i<split.groups.size();i++) { fullParts+=split.full[i].parts.size(); fullVerts+=vertexCount(split.full[i]); stubParts+=split.stub[i].parts.size(); stubVerts+=vertexCount(split.stub[i]); }
  require(none.parts.size()==fullParts && vertexCount(none)==fullVerts,"compose with no stubs is base plus every full group");
  require(all.parts.size()==stubParts && vertexCount(all)==stubVerts,"compose with every stub is base plus every stub group");
  require(stubMask({true,false,true})==5u,"the stub mask packs one bit per group");
 }
 // --- A real scene ---
 {
  const Model scene=buildPortlandSceneModel();
  const auto split=splitForCutaway(scene);
  std::size_t total=split.base.parts.size(); for(const auto& f:split.full) total+=f.parts.size();
  require(!split.groups.empty(),"Portland Street has occluder groups");
  require(total==scene.parts.size(),"Portland splits every part exactly once");
  bool low=true; for(const auto& s:split.stub) for(const auto& p:s.parts) for(const auto& v:p.mesh.vertices) low=low && v.y<=kCutawayStubY+1e-5f;
  require(low,"no Portland stub vertex rises above the stub height");
 }
 // No group that can block a walker (front edge south of the walk area's north edge, z -9.28)
 // spans more than half the 14-unit street (review finding 2). The north back row is behind
 // every walker and never blocks, so its long facades are exempt.
 {
  const Model scenes[]={buildPortlandSceneModel(),buildSouthbridgeScene(),buildCanalSceneModel()};
  for(const auto& scene:scenes) {
   const auto split=splitForCutaway(scene);
   float widest=0.f; for(const auto& g:split.groups) if(g.maxZ>-9.28f) widest=std::max(widest,g.maxX-g.minX);
   require(widest<=7.f,"no group that can block a walker spans more than half the street");
  }
 }
 std::cout<<"cutaway_tests: "<<checks<<" checks passed\n";
 return 0;
}

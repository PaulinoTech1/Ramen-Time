// Worcester Common scene tests (visual re-haul, Sprint B, stream w10):
// the Common builds on the new pipeline, stays inside its triangle
// budgets, keeps every frozen trigger and gate coordinate, keeps a clear
// visual ring around each trigger, and keeps every part clear of the
// gate plates.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/scenes/common_scene.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"common scene assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool sameColour(const ModelPart& p,const std::array<float,3>& c) {
 return near(p.r,c[0]) && near(p.g,c[1]) && near(p.b,c[2]);
}
float partCentreX(const ModelPart& p) { const auto b=meshBounds(p.mesh); return (b.minX+b.maxX)/2; }
float partCentreZ(const ModelPart& p) { const auto b=meshBounds(p.mesh); return (b.minZ+b.maxZ)/2; }
float partMaxY(const ModelPart& p) { return meshBounds(p.mesh).maxY; }
float partMinY(const ModelPart& p) { return meshBounds(p.mesh).minY; }
// Closest XZ distance from a point to a part's XZ bounds rectangle.
float partClosestXZ(const ModelPart& p,float x,float z) {
 const auto b=meshBounds(p.mesh);
 const float dx=x<b.minX?b.minX-x:(x>b.maxX?x-b.maxX:0.f);
 const float dz=z<b.minZ?b.minZ-z:(z>b.maxZ?z-b.maxZ:0.f);
 return std::sqrt(dx*dx+dz*dz);
}
float centreDistXZ(const ModelPart& p,float x,float z) {
 const float dx=partCentreX(p)-x, dz=partCentreZ(p)-z;
 return std::sqrt(dx*dx+dz*dz);
}
// A trigger owns the parts of its own marker: the fountain basin spans
// 1.5 from Turtle Boy, the Convergence disc spans 1.6 from its circle,
// every other marker spans 0.6.
float triggerRadius(const CommonSceneTrigger& t) {
 if(std::string(t.name)=="Turtle Boy") return 1.5f;
 if(std::string(t.name)=="Convergence circle") return 1.6f;
 return 0.6f;
}
bool ownedByAnyTrigger(const ModelPart& p) {
 for(const auto& t:kCommonSceneTriggers) if(centreDistXZ(p,t.x,t.z)<=triggerRadius(t)) return true;
 return false;
}
bool clearOfAllTriggers(const ModelPart& p) {
 for(const auto& t:kCommonSceneTriggers) if(centreDistXZ(p,t.x,t.z)<2.0f) return false;
 return true;
}
void requireModelSound(const Model& m,const char* what) {
 require(modelMeshesValid(m),what);
 for(const auto& p:m.parts) {
  require(p.r>=0.f && p.r<=1.f && p.g>=0.f && p.g<=1.f && p.b>=0.f && p.b<=1.f,"every part colour stays in [0,1]");
  require(p.roughness>=0.f && p.roughness<=1.f && p.metalness>=0.f && p.metalness<=1.f,"every part material stays in [0,1]");
  require(partMinY(p)>=-0.001f,"no part sinks below the ground");
 }
}
// Raised parts only: flat ground dressing (maxY at most 0.1) is exempt
// from the ring rule by design, but still keeps clear of the gates.
void requireRingAndGates(const Model& m) {
 for(const auto& p:m.parts) {
  if(partMaxY(p)>0.1f) require(ownedByAnyTrigger(p)||clearOfAllTriggers(p),"a raised part is owned by a trigger or clear of every trigger");
  for(const auto& g:kCommonSceneGates) {
   // The Chalk Comb geometry hall marker sits on the south gate it
   // guards (full coverage by design), so its own marker parts are
   // exempt from that gate's plate clearance; every other part and
   // gate keeps the 0.3 rule.
   bool guardMarker=false;
   for(const auto& t:kCommonSceneTriggers) {
    const float dx=t.x-g.x,dz=t.z-g.z;
    if(dx*dx+dz*dz<=0.1f && centreDistXZ(p,t.x,t.z)<=triggerRadius(t)) guardMarker=true;
   }
   if(!guardMarker) require(partClosestXZ(p,g.x,g.z)>=0.3f,"no part sits within 0.3 of a gate plate");
  }
 }
}
} // namespace
int main() {
 const auto a=buildCommonFountainCityHallModel();
 const auto b=buildCommonPathsMonumentsTreesModel();
 const auto locked=buildCommonConvergenceDisc(false);
 const auto disc=buildCommonConvergenceDisc(true);
 const auto combined=buildCommonSceneModel();
 // --- The scene builds, and every mesh is sound ---
 require(!a.parts.empty(),"model A (fountain plus City Hall) is not empty");
 require(!b.parts.empty(),"model B (paths, monuments, trees) is not empty");
 require(!disc.parts.empty(),"the unlocked Convergence disc is not empty");
 requireModelSound(a,"model A meshes are valid");
 requireModelSound(b,"model B meshes are valid");
 requireModelSound(disc,"the Convergence disc meshes are valid");
 requireModelSound(combined,"the combined model meshes are valid");
 // --- Triangle budgets ---
 const std::size_t triA=modelTriangleCount(a), triB=modelTriangleCount(b);
 const std::size_t triDisc=modelTriangleCount(disc), triCombined=modelTriangleCount(combined);
 std::cout<<"common scene triangles: fountain+City Hall "<<triA<<", paths+monuments+trees "<<triB<<", disc "<<triDisc<<", combined "<<triCombined<<"\n";
 require(triA<=kCommonSceneFountainCityHallBudget,"fountain plus City Hall stays under 1,200 triangles");
 require(triB<=kCommonScenePathsBudget,"paths, monuments, and trees stay under 2,500 triangles");
 require(triDisc<=kCommonSceneConvergenceBudget,"the Convergence disc stays under 400 triangles");
 require(triCombined<=kKitAreaBudgets[static_cast<std::size_t>(AreaId::WorcesterCommon)],"the combined Common scene stays under the 4,100 kit area budget");
 require(triCombined==triA+triB,"the combined model is exactly A plus B");
 // --- The gated disc is hidden until unlocked ---
 require(locked.parts.empty(),"the locked Convergence disc is empty");
 require(disc.parts.size()==12,"the unlocked disc has 12 parts (disc, 7 bowls, 4 rim markers)");
 require(triDisc==264,"the unlocked disc is 264 triangles");
 int bronzeParts=0; for(const auto& p:disc.parts) if(sameColour(p,kKitSignPlaque)) bronzeParts++;
 require(bronzeParts==11,"the disc has 7 bowl seats plus 4 rim markers in bronze");
 // --- Frozen trigger coordinates, asserted against world.h constants ---
 require(kCommonSceneTriggers.size()==13,"the Common has 13 frozen trigger points");
 require(near(kCommonSceneTriggers[0].x,kCommonSceneTurtleBoyX) && near(kCommonSceneTriggers[0].z,kCommonSceneTurtleBoyZ),"Turtle Boy is at (0,0)");
 require(near(kCommonSceneTriggers[1].x,kGlassGardenX) && near(kCommonSceneTriggers[1].z,kGlassGardenZ),"the glass garden is at the world.h constant");
 require(near(kCommonSceneTriggers[2].x,kTruffleHouseX) && near(kCommonSceneTriggers[2].z,kTruffleHouseZ),"the truffle house is at the world.h constant");
 require(near(kCommonSceneTriggers[3].x,kGeometryHallX) && near(kCommonSceneTriggers[3].z,kGeometryHallZ),"the geometry hall is at the world.h constant");
 require(near(kCommonSceneTriggers[4].x,kElmParkX) && near(kCommonSceneTriggers[4].z,kElmParkZ),"the snowfield is at the world.h constant");
 require(near(kCommonSceneTriggers[5].x,kBellTowerX) && near(kCommonSceneTriggers[5].z,kBellTowerZ),"the bell tower is at the world.h constant");
 require(near(kCommonSceneTriggers[6].x,kConvergenceX) && near(kCommonSceneTriggers[6].z,kConvergenceZ),"the Convergence circle is at the world.h constant");
 require(near(kCommonSceneTriggers[7].x,kWorcesterCommonX) && near(kCommonSceneTriggers[7].z,kWorcesterCommonZ),"the Common examine is at the world.h constant");
 require(near(kCommonSceneTriggers[8].x,kMechanicsHallX) && near(kCommonSceneTriggers[8].z,kMechanicsHallZ),"Mechanics Hall is at the world.h constant");
 require(near(kCommonSceneTriggers[9].x,kBancroftTowerX) && near(kCommonSceneTriggers[9].z,kBancroftTowerZ),"Bancroft Tower is at the world.h constant");
 require(near(kCommonSceneTriggers[10].x,-2.f) && near(kCommonSceneTriggers[10].z,-2.f),"the 1850 convention marker is at (-2,-2)");
 require(near(kCommonSceneTriggers[11].x,2.f) && near(kCommonSceneTriggers[11].z,1.f),"the Burnside plaque is at (2,1)");
 require(near(kCommonSceneTriggers[12].x,-2.f) && near(kCommonSceneTriggers[12].z,2.f),"the Elm Park marker is at (-2,2)");
 // --- Frozen gates, asserted against the area definition ---
 const auto& def=kAreas[static_cast<std::size_t>(AreaId::WorcesterCommon)];
 // RT-13 grid: no west gate; the south gate is Foster Street to Norwich Street.
 require(def.west==AreaId::Count,"the Common has no west gate");
 require(near(kCommonSceneGates[0].x,def.eastGateX) && near(kCommonSceneGates[0].z,0.f),"the east gate is at (6,0)");
 require(near(kCommonSceneGates[1].x,0.f) && near(kCommonSceneGates[1].z,def.southGateZ),"the south gate to Norwich Street is at (0,8.78)");
 require(def.south==AreaId::NorwichStreet,"the south gate leads to Norwich Street");
 require(def.southStreet!=nullptr && std::string(def.southStreet)=="Foster Street","the south gate street is Foster Street");
 // --- Clear rings around triggers, and clear gate plates ---
 requireRingAndGates(a);
 requireRingAndGates(b);
 requireRingAndGates(disc);
 // --- Every trigger has its own marker part ---
 for(std::size_t i=0;i<kCommonSceneTriggers.size();i++) {
  const auto& t=kCommonSceneTriggers[i];
  const Model& home=i==6?disc:combined;
  bool found=false;
  for(const auto& p:home.parts) if(centreDistXZ(p,t.x,t.z)<=0.6f) { found=true; break; }
  require(found,"every trigger has a marker part at its own coordinates");
 }
 // --- Nothing sits between the triggers that are 2.24 apart ---
 for(const auto& m:{a,b}) for(const auto& p:m.parts) {
  require(centreDistXZ(p,-4.5f,1.f)>=0.5f,"no part centre sits between the truffle house and Bancroft Tower");
  require(centreDistXZ(p,-4.5f,-1.f)>=0.5f,"no part centre sits between the Common examine and Bancroft Tower");
 }
 // --- The fountain reads as a boy on a turtle in a pink-granite basin ---
 bool pink=false, water=false, boyHead=false, turtleShell=false;
 for(const auto& p:a.parts) {
  if(sameColour(p,kKitPinkGranite)) pink=true;
  if(sameColour(p,kKitLakeWater)) water=true;
  if(centreDistXZ(p,0.f,0.f)<=0.5f && meshBounds(p.mesh).maxY>1.6f) boyHead=true;
  if(centreDistXZ(p,0.f,0.f)<=0.5f && meshBounds(p.mesh).minY>=0.7f && meshBounds(p.mesh).maxY<=1.0f) turtleShell=true;
 }
 require(pink,"the fountain basin uses pink granite");
 require(water,"the fountain basin holds water");
 require(boyHead,"a boy figure rises above the turtle");
 require(turtleShell,"a turtle shell sits on the plinth");
 const auto fa=modelBounds(a);
 require(fa.minX<-8.f && fa.maxX>-7.4f,"City Hall sits beyond the west edge");
 require(fa.maxY>=3.3f,"City Hall is a tall mass");
 require(fa.maxZ-fa.minZ>6.f,"City Hall spans the west edge");
 // --- Trees are canopies on trunks, not billboards ---
 int canopies=0, trunks=0;
 for(const auto& p:b.parts) {
  if(sameColour(p,kKitTreeCanopy)) { canopies++; require(partMaxY(p)>1.5f,"a canopy sits above its trunk"); }
  if(sameColour(p,kKitTreeTrunk)) trunks++;
 }
 require(canopies==14,"seven trees carry two canopies each");
 require(trunks==7,"seven trees carry one trunk each");
 // --- Plaques and interpretive models are present ---
 int plaquePanels=0, glassParts=0;
 for(const auto& p:b.parts) {
  if(sameColour(p,kKitHistoryPanel)) plaquePanels++;
  if(sameColour(p,kKitGlassStorefront)) glassParts++;
 }
 require(plaquePanels==3,"three plaques stand on the Common");
 require(glassParts==6,"the glass garden has three panes and Mechanics Hall has three windows");
 // --- The builders are deterministic ---
 require(modelTriangleCount(buildCommonFountainCityHallModel())==triA,"model A rebuilds identically");
 require(modelTriangleCount(buildCommonPathsMonumentsTreesModel())==triB,"model B rebuilds identically");
 require(buildCommonConvergenceDisc(true).parts.size()==disc.parts.size(),"the disc rebuilds identically");
 // --- Everything stays inside the scene envelope ---
 for(const auto& m:{a,b,disc}) for(const auto& p:m.parts) {
  const auto bb=meshBounds(p.mesh);
  require(bb.minX>=-9.f && bb.maxX<=8.f && bb.minZ>=-10.48f && bb.maxZ<=10.48f && bb.maxY<=5.5f,"every part stays inside the scene envelope");
 }
 std::cout<<"common scene tests: "<<checks<<" checks passed\n";
}

// Market scene tests (Sprint B, visual re-haul, stream w07).
// Asserts the Market scene builds within budget, the frozen Market
// gameplay coordinates are unchanged, and no prop blocks a trigger, a
// gate plate, an NPC, or the counter AABB. Host only; no device, GPU,
// or FPS measurement here.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "gameplay/scenes/market_scene.h"
#include "gameplay/environment.h"
#include "gameplay/visuals.h"
#include "gameplay/world.h"
#include "gameplay/worcester_npcs.h"
#include "gameplay/historical_easter_eggs.h"
namespace {
int checks{};
void require(bool ok,const char* why) { ++checks; if(!ok) { std::cerr<<"market-scene FAIL: "<<why<<'\n'; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float dist2(float x1,float z1,float x2,float z2) { const float dx=x1-x2,dz=z1-z2; return dx*dx+dz*dz; }
// R1 residency helpers: exact part identity, as in environment_tests.
bool partIdentical(const ModelPart& a,const ModelPart& b) {
 if(a.r!=b.r || a.g!=b.g || a.b!=b.b || a.roughness!=b.roughness || a.metalness!=b.metalness || a.textureSlot!=b.textureSlot) return false;
 if(a.mesh.vertices.size()!=b.mesh.vertices.size()) return false;
 for(std::size_t i=0;i<a.mesh.vertices.size();i++) {
  const auto& x=a.mesh.vertices[i]; const auto& y=b.mesh.vertices[i];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.shade!=y.shade || x.u!=y.u || x.v!=y.v) return false;
 }
 return true;
}
std::size_t matchedParts(const Model& needle,const Model& haystack) {
 std::vector<bool> used(haystack.parts.size(),false);
 std::size_t matched=0;
 for(const auto& part:needle.parts) {
  for(std::size_t i=0;i<haystack.parts.size();i++) {
   if(!used[i] && partIdentical(part,haystack.parts[i])) { used[i]=true; ++matched; break; }
  }
 }
 return matched;
}
Model weatherLayer(float wet) {
 std::array<float,kMarketHallTiles.size()> tiles{}; tiles.fill(wet);
 return buildMarketHallWeatherModel(wet,tiles);
}

} // namespace
int main() {
 const Model shell=buildMarketSceneModel();
 const Model props=buildMarketCounterPropsModel();
 // --- Scene builds, valid meshes, inside budget ---
 require(modelMeshesValid(shell),"shell meshes are valid (unit normals, UVs in 0..1)");
 require(modelMeshesValid(props),"counter props meshes are valid");
 require(!shell.parts.empty(),"shell has parts");
 require(!props.parts.empty(),"counter props have parts");
 const std::size_t shellTris=modelTriangleCount(shell);
 const std::size_t propsTris=modelTriangleCount(props);
 require(shellTris<kMarketSceneShellBudget,"hall shell plus stalls stay under 2500 triangles");
 require(propsTris<kMarketScenePropsBudget,"counter props stay under 800 triangles");
 require(shellTris+propsTris<kMarketSceneShellBudget+kMarketScenePropsBudget,"combined scene stays under the combined budget");
 const Model shellAgain=buildMarketSceneModel();
 require(modelTriangleCount(shellAgain)==shellTris && shellAgain.parts.size()==shell.parts.size(),"shell build is deterministic");
 const auto bounds=modelBounds(shell);
 require(bounds.minX>=-11.f && bounds.maxX<=11.f,"shell stays inside the hall width");
 require(bounds.minY>=0.f && bounds.maxY<=5.6f,"shell stays inside the hall height");
 require(bounds.minZ>=-11.58f && bounds.maxZ<=8.6f,"shell stays inside the hall depth (north wall panel past the floor edge; functional front door frame at z 7.8)");
 // --- Five stalls, distinct identities, frozen positions ---
 require(kMarketSceneStallCount==5,"the 5 stalls stay");
 require(near(kMarketSceneStallX[0],-8.f) && near(kMarketSceneStallX[1],-4.f) && near(kMarketSceneStallX[2],0.f) && near(kMarketSceneStallX[3],4.f) && near(kMarketSceneStallX[4],8.f),"stall x positions are -8, -4, 0, 4, 8 as in buildMarketHallModel");
 for(int i=0;i<5;i++) for(int j=i+1;j<5;j++)
  require(kMarketStallColours[static_cast<std::size_t>(i)]!=kMarketStallColours[static_cast<std::size_t>(j)],"each stall bay has a distinct fascia colour");
 // --- Counter props sit on the counter only, never on the floor ---
 const auto propsBounds=modelBounds(props);
 require(propsBounds.minZ>=-9.98f && propsBounds.maxZ<=-8.78f,"counter props stay behind the counter front, on or behind the counter top");
 require(propsBounds.minY>=1.1f,"counter props sit on the counter top, never on the floor");
 for(const auto& part:props.parts) {
  const auto pb=meshBounds(part.mesh);
  require(pb.minZ>=-9.98f && pb.maxZ<=-8.78f,"every counter prop part stays on the counter");
  require(pb.minY>=1.1f,"every counter prop part stays above the counter top");
 }
 // --- Frozen gameplay coordinates, asserted against world.h constants ---
 require(near(kGoldenRematchX,-5.f) && near(kGoldenRematchZ,-2.f),"Golden rematch trigger stays at (-5,-2)");
 require(near(kTradingFloorX,5.f) && near(kTradingFloorZ,3.f),"Broth Broker floor stays at (5,3)");
 require(near(kGreenHillParkX,2.f) && near(kGreenHillParkZ,0.f),"Green Hill examine stays at (2,0)");
 const auto& marketDef=kAreas[static_cast<std::size_t>(AreaId::Market)];
 require(near(marketDef.westGateX,-6.f) && near(marketDef.eastGateX,6.f),"west gate stays at (-6,0) and east gate at (6,0)");
 const auto& smiley=kHistoricalEasterEggs[static_cast<std::size_t>(EasterEggId::Smiley)];
 const auto& valentines=kHistoricalEasterEggs[static_cast<std::size_t>(EasterEggId::Valentines)];
 require(near(smiley.x,0.f) && near(smiley.z,2.f),"smiley plaque stays at (0,2)");
 require(near(valentines.x,3.f) && near(valentines.z,2.f),"valentine plaque stays at (3,2)");
 // Frozen NPC positions from the roster.
 const std::array<std::array<float,2>,5> expectedNpcs{{
  {{0.f,-2.f}},{{3.f,-2.f}},{{-4.f,2.f}},{{5.f,0.f}},{{-3.f,4.f}}}};
 int marketNpcs=0;
 for(const auto& def:kNpcDefs) {
  if(def.area!=AreaId::Market) continue;
  ++marketNpcs;
  bool found=false;
  for(const auto& e:expectedNpcs) if(near(def.x,e[0]) && near(def.z,e[1])) found=true;
  require(found,"every Market NPC stays at its frozen position (Mara, Okafor, Abernathy, Silas, Geno)");
 }
 require(marketNpcs==5,"exactly the 5 frozen Market NPCs are present");
 require(near(npcDef(NpcId::KindEmployee).x,0.f) && near(npcDef(NpcId::KindEmployee).z,-2.f),"Mara stays at (0,-2)");
 require(near(npcDef(NpcId::UnfriendlyChef).x,3.f) && near(npcDef(NpcId::UnfriendlyChef).z,-2.f),"Okafor stays at (3,-2)");
 require(near(npcDef(NpcId::StubbornRegular).x,-4.f) && near(npcDef(NpcId::StubbornRegular).z,2.f),"Abernathy stays at (-4,2)");
 require(near(npcDef(NpcId::RecipeBroker).x,5.f) && near(npcDef(NpcId::RecipeBroker).z,0.f),"Silas stays at (5,0)");
 require(near(npcDef(NpcId::Geno).x,-3.f) && near(npcDef(NpcId::Geno).z,4.f),"Geno stays at (-3,4)");
 // --- Floor props clear every trigger, gate plate, NPC, and the counter AABB ---
 const std::array<std::array<float,2>,5> triggers{{
  {{kGoldenRematchX,kGoldenRematchZ}},{{kTradingFloorX,kTradingFloorZ}},
  {{kGreenHillParkX,kGreenHillParkZ}},{{smiley.x,smiley.z}},{{valentines.x,valentines.z}}}};
 for(const auto& prop:kMarketSceneFloorProps) {
  for(const auto& t:triggers)
   require(dist2(prop.x,prop.z,t[0],t[1])>=(2.f+prop.radius)*(2.f+prop.radius),"no floor prop sits inside a radius-2 trigger");
  require(dist2(prop.x,prop.z,marketDef.westGateX,0.f)>=(1.f+0.3f+prop.radius)*(1.f+0.3f+prop.radius),"no floor prop sits within 0.3 of the west gate plate");
  require(dist2(prop.x,prop.z,marketDef.eastGateX,0.f)>=(1.f+0.3f+prop.radius)*(1.f+0.3f+prop.radius),"no floor prop sits within 0.3 of the east gate plate");
  for(const auto& e:expectedNpcs)
   require(dist2(prop.x,prop.z,e[0],e[1])>=(2.f+prop.radius)*(2.f+prop.radius),"no floor prop sits inside an NPC talk radius");
  require(!(std::fabs(prop.x)<2.95f && prop.z<-8.38f),"no floor prop sits inside the counter AABB");
 }
 // --- Wall props sit outside the walk bounds ---
 for(const auto& prop:kMarketSceneWallProps)
  require(std::fabs(prop.x)-prop.radius>7.f || std::fabs(prop.z)-prop.radius>9.28f,"every wall prop sits outside the walk bounds");
 // --- Flat dressing is flat and inside the hall ---
 require(kMarketSceneFlatDressing.size()==9,"flat dressing list has 3 light pools, 5 threshold strips, and 1 mat");
 require(near(kMarketSceneFlatHeight,0.02f),"flat dressing is 0.02 high, never a blocker");
 for(const auto& flat:kMarketSceneFlatDressing) {
  require(std::fabs(flat.x)+flat.hx<=11.f && std::fabs(flat.z)+flat.hz<=10.78f,"flat dressing stays inside the hall floor");
  require(flat.hx>0.f && flat.hz>0.f,"flat dressing has a real footprint");
 }
 // --- R1 residency: hall layers compose with the scene, detail persists ---
 {
  const auto layerA=buildMarketHallStaticModel();
  require(modelMeshesValid(layerA),"Layer A meshes are valid (unit normals, UVs in 0..1)");
  const auto layerABounds=modelBounds(layerA);
  require(near(layerABounds.minX,-11.15f) && near(layerABounds.maxX,11.15f) && near(layerABounds.minZ,-11.44f) && near(layerABounds.maxZ,10.78f),"Layer A spans the hall floor (dress beam sets the -11.44 north edge)");
  const auto dress=marketDress();
  require(dress.parts.size()==81,"marketDress has 81 detail parts");
  const float replay[4]={0.f,0.25f,0.5f,0.f};
  for(float wet:replay) {
   const auto layerB=weatherLayer(wet);
   require(modelMeshesValid(layerB),"Layer B meshes are valid in every replay state");
   // Full Market composition: resident hall layers plus the scene shell.
   const auto composed=mergeModels(mergeModels(layerA,layerB),shell);
   require(matchedParts(dress,composed)==81,"all 81 detail parts persist in the composed Market in every replay state");
   require(matchedParts(shell,composed)==shell.parts.size(),"the scene shell persists alongside the hall layers in every replay state");
  }
 }
 // Living Worcester PR2 entrance contract, against actual scene
 // data: a doorframe stands at the functional front-door trigger
 // (-4,7.8), shutter slats close the decorative north doorway and
 // the four decorative stalls, and the centre stall carries the
 // open sign/menu shape instead. Shape, not colour.
 {
  auto partsNear=[&](float x,float z,float r) {
   int n=0;
   for(const auto& part:shell.parts) {
    const auto pb=meshBounds(part.mesh);
    const float cx=(pb.minX+pb.maxX)/2.f,cz=(pb.minZ+pb.maxZ)/2.f;
    if(std::fabs(cx-x)<=r && std::fabs(cz-z)<=r) ++n;
   }
   return n;
  };
  require(partsNear(kMarketFrontDoorX,kMarketFrontDoorZ,1.6f)>=6,"a visible doorframe, sign, and menu board stand at the functional front-door trigger");
  require(partsNear(6.f,-11.08f,0.4f)>=5,"the decorative north doorway is shuttered, not an entrance");
  for(int i=0;i<5;i++) {
   const float x=kMarketSceneStallX[static_cast<std::size_t>(i)];
   if(i==2) require(partsNear(x,-9.82f,1.2f)>=3,"the centre Kuru Kuru stall carries the open sign and menu rails");
   else require(partsNear(x,-9.80f,1.6f)>=4,"each decorative stall is shuttered");
  }
  // The mat sits at the functional door, not the decorative one.
  bool matAtDoor=false,matAtDecorative=false;
  for(const auto& flat:kMarketSceneFlatDressing) {
   if(near(flat.x,kMarketFrontDoorX) && near(flat.z,kMarketFrontDoorZ)) matAtDoor=true;
   if(near(flat.x,6.f) && flat.z<-9.f) matAtDecorative=true;
  }
  require(matAtDoor && !matAtDecorative,"the entrance mat marks the functional door only");
 }
 std::cout<<"market-scene: all "<<checks<<" checks passed (shell "<<shellTris<<" tris, props "<<propsTris<<" tris)\n";
 return 0;
}

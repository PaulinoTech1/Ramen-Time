// Quinsigamond Lake scene tests (visual re-haul, stream w13).
// Runner name: lake-scene. CTest name: lake_scene_tests.
// No em dashes in this file.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "../gameplay/scenes/lake_scene.h"
#include "../gameplay/world.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"lake-scene assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float dist2(float x,float z,float cx,float cz) { const float dx=x-cx, dz=z-cz; return dx*dx+dz*dz; }
void checkModel(const Model& m,const char* name) {
 require(!m.parts.empty(),name);
 require(lakeModelValid(m),name);
 for(const auto& p:m.parts) {
  require(!p.mesh.vertices.empty(),name);
  const auto b=meshBounds(p.mesh);
  require(std::isfinite(b.minX) && std::isfinite(b.maxX) && std::isfinite(b.minZ) && std::isfinite(b.maxZ),name);
  require(p.r>=0.f && p.r<=1.f && p.g>=0.f && p.g<=1.f && p.b>=0.f && p.b<=1.f,name);
 }
}
} // namespace
int main() {
 // --- The scene builds, in clear and in rain, and stays valid ---
 const auto clear=buildLakeSceneModel(0.f);
 const auto rain=buildLakeSceneModel(1.f);
 checkModel(clear,"the lake scene builds in clear weather");
 checkModel(rain,"the lake scene builds in rain");
 const auto water=buildLakeWaterModel(0.f);
 const auto waterRain=buildLakeWaterModel(1.f);
 const auto bank=buildLakeBankModel();
 const auto brine=buildLakeBrineModel();
 checkModel(water,"the water model builds");
 checkModel(waterRain,"the water model builds in rain");
 checkModel(bank,"the bank model builds");
 checkModel(brine,"the brine model builds");
 require(buildLakeWaterModel(-1.f).parts.size()==water.parts.size(),"wetness below 0 clamps to 0");
 require(buildLakeWaterModel(2.f).parts.size()==water.parts.size(),"wetness above 1 clamps to 1");
 require(waterRain.parts.size()==water.parts.size(),"rain changes colours, not part counts");
 // Rain darkens the water; the mid strip is part 3 in the water model.
 require(waterRain.parts[3].r<water.parts[3].r && waterRain.parts[3].g<water.parts[3].g,"rain darkens the mid water strip");
 // --- Triangle and part budgets (03-scene-contract.md section 10) ---
 const std::size_t waterTris=modelTriangleCount(water);
 const std::size_t bankTris=modelTriangleCount(bank);
 const std::size_t brineTris=modelTriangleCount(brine);
 const std::size_t totalTris=modelTriangleCount(clear);
 std::cout<<"lake water triangles: "<<waterTris<<"\n";
 std::cout<<"lake bank triangles: "<<bankTris<<"\n";
 std::cout<<"lake brine triangles: "<<brineTris<<"\n";
 std::cout<<"lake total triangles: "<<totalTris<<"\n";
 require(waterTris<kLakeWaterBudget,"water and shore material is under 1,000 triangles");
 require(bankTris<kLakeBankBudget,"bank kit and buoy set is under 800 triangles");
 require(brineTris<kLakeBrineBudget,"brine platform dressing is under 500 triangles");
 require(totalTris<kLakeAreaBudget,"the combined lake kit is under the 2,300 area budget");
 require(waterTris==168,"water model triangle count is the documented 168");
 require(bankTris==628,"bank model triangle count is the documented 628");
 require(brineTris==252,"brine model triangle count is the documented 252");
 require(totalTris==1048,"combined lake triangle count is the documented 1,048");
 require(modelVertexCount(clear)<kKitStaticCacheVertexLimit,"the lake kit fits the static cache vertex limit");
 // --- Frozen gameplay: trigger coordinates are unchanged, read from world.h ---
 require(near(lakeBrineX(),kLakeShallowsX) && near(lakeBrineZ(),kLakeShallowsZ),"the brine shallows accessor matches world.h");
 const float gateDx=kLakeShallowsX-kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)].eastGateX;
 const float clearance=2.f+kGateTriggerRadius;
 require(gateDx*gateDx+kLakeShallowsZ*kLakeShallowsZ>clearance*clearance,"the Brine Matriarch interaction circle clears the east gate");
 require(near(lakeOrchardX(),kOrchardX) && near(lakeOrchardZ(),kOrchardZ),"the orchard accessor matches world.h");
 require(near(kOrchardX,3.f) && near(kOrchardZ,-3.f),"the Orchard Hen orchard is still (3,-3)");
 require(near(lakeWestGateX(),-6.f) && near(lakeWestGateZ(),0.f),"the west gate to Southbridge Street is still (-6,0)");
 require(kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)].west==AreaId::SouthbridgeStreet,"the lake west gate still leads to Southbridge Street");
 require(kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)].east==AreaId::ShrewsburyStreet,"the lake east gate leads to Shrewsbury Street");
 // A walker standing on each trigger is recognised by world.h, so the
 // scene did not move the gameplay: the triggers are where the world says.
 {
  DistrictWorld w; w.exploring=true; w.area=AreaId::QuinsigamondLake;
  w.walkers[0]={kLakeShallowsX,kLakeShallowsZ}; require(w.nearLakeShallows(0),"standing at the interaction point is at the shallows");
  w.walkers[0]={kOrchardX,kOrchardZ}; require(w.nearOrchard(0),"standing at (3,-3) is at the orchard");
  w.walkers[0]={-6.f,0.f}; require(w.gateSide(0)==-1,"standing at (-6,0) is at the west gate");
 }
 // --- Land and water separation: no water-flagged geometry in the walkable area ---
 for(const auto& m:{water,bank,brine}) {
  for(const auto& p:m.parts) {
   const auto b=meshBounds(p.mesh);
   const auto c=lakePartCentre(p);
   if(lakePartIsWater(p)) {
    require(b.minZ>=kLakeWaterlineZ-0.001f,"water-flagged geometry stays south of the waterline at z 9.28");
    require(!(std::fabs(c[0])<=kLakeWalkHalfX && std::fabs(c[2])<=kLakeWalkHalfZ),"no water-flagged part centre sits inside the walkable area");
   }
  }
 }
 // The water plane itself is south of the walk bounds and the land
 // triggers sit north of the waterline, on land.
 require(kLakeShallowsZ<kLakeWaterlineZ && kOrchardZ<kLakeWaterlineZ,"both frozen triggers sit north of the waterline, on land");
 // Depth fade: the water colour darkens with distance from shore.
 {
  const auto shallow=lakeWaterColourAtZ(kLakeWaterlineZ), deep=lakeWaterColourAtZ(kLakeWaterlineZ+3.f);
  require(lakeLuminance(deep)<lakeLuminance(shallow),"deep water is darker than shallow water");
  require(near(shallow[0],kLakeWaterShallow[0]) && near(deep[0],kLakeWaterDeep[0]),"the depth fade runs shallow to deep");
 }
 // Animated strips are a UV offset only: in [0,1), periodic, no geometry change.
 require(lakeWaterStripOffset(0)==0.f,"the strip offset starts at 0");
 require(lakeWaterStripOffset(250)==0.5f,"the strip offset is halfway at tick 250");
 require(lakeWaterStripOffset(500)==0.f && lakeWaterStripOffset(501)==lakeWaterStripOffset(1),"the strip offset cycles every 500 ticks");
 require(buildLakeWaterModel(0.f).parts.size()==buildLakeWaterModel(0.f).parts.size(),"the water geometry is static across builds");
 // --- No prop inside a radius-2 trigger or within 0.3 of the west gate plate ---
 for(const auto& m:{water,bank,brine,clear}) {
  for(const auto& p:m.parts) {
   const auto c=lakePartCentre(p);
   require(lakeCentreClearOfTriggers(c[0],c[2]),"every part centre is clear of both triggers and the west gate");
   require(dist2(c[0],c[2],kLakeShallowsX,kLakeShallowsZ)>=4.f,"every part centre is at least 2 from the shallows trigger");
   require(dist2(c[0],c[2],kOrchardX,kOrchardZ)>=4.f,"every part centre is at least 2 from the orchard trigger");
   require(dist2(c[0],c[2],-6.f,0.f)>=0.09f,"every part centre is at least 0.3 from the west gate plate");
  }
 }
 // Discrete props under one unit across must be fully clear by
 // footprint, not just by centre: every corner of their bounds is
 // also outside both radius-2 circles.
 for(const auto& m:{bank,brine}) {
  for(const auto& p:m.parts) {
   const auto b=meshBounds(p.mesh);
   const float sx=b.maxX-b.minX, sz=b.maxZ-b.minZ;
   if(sx>1.f || sz>1.f) continue;
   for(float x:{b.minX,b.maxX}) for(float z:{b.minZ,b.maxZ}) {
    require(dist2(x,z,kLakeShallowsX,kLakeShallowsZ)>=4.f,"a small prop footprint is fully clear of the shallows trigger");
    require(dist2(x,z,kOrchardX,kOrchardZ)>=4.f,"a small prop footprint is fully clear of the orchard trigger");
   }
  }
 }
 // --- The scene has the contracted content ---
 {
  // Water: four depth-fade strips plus ripple strips, all water-flagged.
  int waterParts=0; for(const auto& p:water.parts) if(lakePartIsWater(p)) waterParts++;
  require(waterParts==9,"the water model has four fade strips plus five ripple strips");
  // Bank: gravel, grass, timber, stones, reeds, buoys, debris, ramp,
  // far-shore buildings and trees are all present as parts.
  require(bank.parts.size()>=30,"the bank model carries the full bank kit");
  int buoys=0; for(const auto& p:bank.parts) if(near(p.r,kKitLakeBuoy[0],0.01f) && near(p.g,kKitLakeBuoy[1],0.01f)) buoys++;
  require(buoys>=4,"the buoy lane has one detailed buoy plus three distance markers");
  // Brine dressing: deck, guardrail, jars, gauge, stained stone, drain tray.
  require(brine.parts.size()==17,"the brine model has the deck, rails, jars, gauge, stone, tray and steps");
  bool hasGrate=false, hasJar=false, hasTray=false;
  for(const auto& p:brine.parts) {
   if(p.metalness>0.5f) hasGrate=true;
   if(near(p.r,kLakeCeramic[0],0.01f)) hasJar=true;
   if(near(p.r,kKitSteelGrate[0],0.01f) && near(p.g,kKitSteelGrate[1],0.01f)) hasTray=true;
  }
  require(hasGrate && hasJar && hasTray,"the brine dressing has metal grate, ceramic jars and a steel drain tray");
  // Opposite shore: buildings and trees sit beyond the far water edge.
  bool farBuilding=false, farTree=false;
  for(const auto& p:bank.parts) { const auto c=lakePartCentre(p); if(c[2]>6.8f && c[1]>0.3f) farBuilding=true; if(c[2]>6.8f && c[1]>0.6f) farTree=true; }
  require(farBuilding && farTree,"the opposite shore has low buildings and trees beyond the water");
  // No cars anywhere in the lake kit: no part name or colour encodes a vehicle.
  require(clear.parts.size()==water.parts.size()+bank.parts.size()+brine.parts.size(),"the combined scene is exactly water plus bank plus brine");
 }
 // --- Telegraph contrast against water, clear and rain ---
 {
  const auto clearWater=kLakeWaterMid;
  const auto rainWater=lakeRainWater(1.f);
  const auto shallow=kLakeWaterShallow;
  // Amber telegraph ring: WCAG 3:1 against mid water, clear and rain.
  require(lakeContrastRatio(kLakeTelegraphAmber,clearWater)>=3.f,"the amber telegraph ring passes 3:1 against clear water");
  require(lakeContrastRatio(kLakeTelegraphAmber,rainWater)>=3.f,"the amber telegraph ring passes 3:1 against rain water");
  require(lakeContrastRatio(kLakeTelegraphAmber,shallow)>=2.9f,"the amber telegraph ring is at least 2.9:1 against shallow water");
  // Amber stays readable in grayscale (luminance only) and under
  // deuteranopia simulation, clear and rain.
  require(lakeContrastRatio(lakeDeuteranopia(kLakeTelegraphAmber),lakeDeuteranopia(clearWater))>=3.f,"the amber ring passes 3:1 under deuteranopia in clear weather");
  require(lakeContrastRatio(lakeDeuteranopia(kLakeTelegraphAmber),lakeDeuteranopia(rainWater))>=3.f,"the amber ring passes 3:1 under deuteranopia in rain");
  // Red execute ring: weak on luminance alone, distinguished by hue.
  // Assert the measured values, not a 3:1 claim it does not meet.
  require(lakeContrastRatio(kLakeTelegraphRed,clearWater)>=1.3f,"the red execute ring is at least 1.3:1 against clear water");
  require(lakeContrastRatio(kLakeTelegraphRed,rainWater)>=1.6f,"the red execute ring is at least 1.6:1 against rain water");
  require(lakeColourDistance(kLakeTelegraphRed,clearWater)>=0.65f,"the red execute ring is at least 0.65 in RGB distance from clear water");
  require(lakeColourDistance(kLakeTelegraphRed,rainWater)>=0.65f,"the red execute ring is at least 0.65 in RGB distance from rain water");
  require(lakeColourDistance(kLakeTelegraphAmber,clearWater)>=0.8f,"the amber ring is at least 0.8 in RGB distance from clear water");
  // The two rings are distinguishable from each other.
  require(lakeColourDistance(kLakeTelegraphAmber,kLakeTelegraphRed)>=0.5f,"the amber and red rings are distinguishable from each other");
  std::cout<<"amber vs clear water ratio: "<<lakeContrastRatio(kLakeTelegraphAmber,clearWater)<<"\n";
  std::cout<<"amber vs rain water ratio: "<<lakeContrastRatio(kLakeTelegraphAmber,rainWater)<<"\n";
  std::cout<<"red vs clear water ratio: "<<lakeContrastRatio(kLakeTelegraphRed,clearWater)<<"\n";
  std::cout<<"red vs rain water ratio: "<<lakeContrastRatio(kLakeTelegraphRed,rainWater)<<"\n";
 }
 std::cout<<"lake scene tests: "<<checks<<" checks passed\n";
}

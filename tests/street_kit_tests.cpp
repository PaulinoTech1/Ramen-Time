// Street furniture and signage kit tests (Sprint B, visual re-haul, w19).
// Asserts each prop builds, triangle counts match the budgets stated in
// gameplay/street_kit.h, variants differ, and the placement rules are
// checkable through streetValidatePlacement.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/procedural_textures.h"
#include "gameplay/street_kit.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"street_kit assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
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
bool modelDiffers(const Model& a,const Model& b) { return !modelIdentical(a,b); }
bool hasColour(const Model& m,const std::array<float,3>& c) {
 for(const auto& p:m.parts) if(p.r==c[0] && p.g==c[1] && p.b==c[2]) return true;
 return false;
}
void requireProp(const Model& m,std::size_t tris,std::size_t budget,const char* what) {
 require(modelMeshesValid(m),what);
 require(modelTriangleCount(m)==tris,what);
 require(modelTriangleCount(m)<=budget,what);
 for(const auto& p:m.parts) {
  require(p.r>=0 && p.r<=1 && p.g>=0 && p.g<=1 && p.b>=0 && p.b<=1,"every street prop part colour is in 0..1");
  require(p.textureSlot>=-1 && p.textureSlot<kAtlasTileCount,"every street prop texture slot is -1 or a real atlas tile");
  require(p.roughness>=0 && p.roughness<=1 && p.metalness>=0 && p.metalness<=1,"every street prop roughness and metalness is in 0..1");
 }
}
} // namespace
int main() {
 // --- Lanterns: build, exact counts, warm glow, variants differ ---
 {
  const auto post=buildPostLantern();
  requireProp(post,108,kStreetPostLanternBudget,"the post lantern is valid at 108 triangles, under its 120 budget");
  require(hasColour(post,kKitLanternWarm),"the post lantern has a warm glow core");
  const auto pb=modelBounds(post);
  require(near(pb.minY,0) && near(pb.maxY,2.66f,0.01f),"the post lantern stands 2.66 tall from the ground");
  require(modelIdentical(post,buildPostLantern()),"the post lantern is deterministic");
  const auto hang=buildHangingLantern();
  requireProp(hang,72,kStreetHangingLanternBudget,"the hanging lantern is valid at 72 triangles, under its 84 budget");
  require(hasColour(hang,kKitLanternWarm),"the hanging lantern has a warm glow core");
  const auto hb=modelBounds(hang);
  require(near(hb.minY,0.16f,0.01f) && near(hb.maxY,0.95f,0.01f),"the hanging lantern hangs from 0.16 to 0.95 in local space");
  require(modelDiffers(post,hang),"the post and hanging lanterns differ");
  require(modelTriangleCount(post)!=modelTriangleCount(hang),"the two lantern variants have different triangle counts");
  require(modelIdentical(buildStreetLantern(StreetLanternKind::Post),post),"the lantern dispatcher returns the post lantern");
  require(modelIdentical(buildStreetLantern(StreetLanternKind::Hanging),hang),"the lantern dispatcher returns the hanging lantern");
 }
 // --- Awnings: build, exact counts, colours, variants differ ---
 {
  const auto market=buildMarketAwning(3.0f);
  requireProp(market,72,kStreetMarketAwningBudget,"the market awning is valid at 72 triangles, under its 84 budget");
  require(!market.parts.empty() && market.parts[0].r==kKitMarketYellow[0] && market.parts[0].g==kKitMarketYellow[1],"the default market awning canopy is Market yellow");
  const auto mb=modelBounds(market);
  require(mb.minY>=-0.3f,"the market awning dips at most 0.3 below its mount origin");
  const auto red=buildMarketAwning(3.0f,kKitMarketRedAwning);
  require(modelTriangleCount(red)==72 && !red.parts.empty() && red.parts[0].r==kKitMarketRedAwning[0] && market.parts[0].r==kKitMarketYellow[0],"a red market awning differs from the yellow one only in colour");
  const auto shop=buildShopfrontAwning(2.5f);
  requireProp(shop,84,kStreetShopfrontAwningBudget,"the shopfront awning is valid at 84 triangles, under its 96 budget");
  require(!shop.parts.empty() && shop.parts[0].r==kKitAwningBlack[0],"the default shopfront awning canopy is black");
  const auto sb=modelBounds(shop);
  require(sb.minY>=-0.3f,"the shopfront awning dips at most 0.3 below its mount origin");
  require(modelDiffers(market,shop),"the market and shopfront awnings differ");
  require(modelTriangleCount(market)!=modelTriangleCount(shop),"the two awning variants have different triangle counts");
  require(modelIdentical(shop,buildShopfrontAwning(2.5f)),"the shopfront awning is deterministic");
  const auto wide=buildMarketAwning(4.0f);
  require(modelTriangleCount(wide)==72,"awning width changes bounds, not triangle count");
  require(modelBounds(wide).maxX>modelBounds(market).maxX,"a wider market awning spans further");
 }
 // --- Signs: build, exact counts, invented lettering bars, variants differ ---
 {
  const auto blade=buildStreetBladeSign();
  requireProp(blade,108,kStreetBladeSignBudget,"the blade sign is valid at 108 triangles, under its 120 budget");
  require(hasColour(blade,kKitHistoryPanel),"the blade sign carries pale invented lettering bars");
  require(hasColour(blade,kKitSignNeon),"the blade sign has warm neon-look trim");
  const auto tall=buildStreetBladeSignTall();
  requireProp(tall,132,kStreetBladeSignTallBudget,"the tall blade sign is valid at 132 triangles, under its 144 budget");
  require(modelDiffers(blade,tall),"the blade and tall blade signs differ");
  require(modelTriangleCount(blade)!=modelTriangleCount(tall),"the two blade sign variants have different triangle counts");
  require(modelBounds(tall).maxY>modelBounds(blade).maxY,"the tall blade sign is taller");
  const auto wall=buildWallSign(2.0f);
  requireProp(wall,72,kStreetWallSignBudget,"the wall sign is valid at 72 triangles, under its 84 budget");
  require(hasColour(wall,kKitHistoryPanel),"the wall sign carries pale invented lettering bars");
  const auto wb=modelBounds(wall);
  require(near(wb.minY,0) && near(wb.maxY,1.0f,0.01f),"the wall sign spans y 0 to 1 in local space");
  const auto wideRed=buildWallSign(3.0f,kKitSignBlade);
  require(modelTriangleCount(wideRed)==72,"wall sign width and backing colour change bounds and colour, not triangle count");
  require(modelDiffers(wall,wideRed),"a wide red wall sign differs from the default wall sign");
  require(modelBounds(wideRed).maxX>wb.maxX,"a wider wall sign spans further");
  require(modelDiffers(blade,wall),"a blade sign differs from a wall sign");
  require(modelIdentical(blade,buildStreetBladeSign()),"the blade sign is deterministic");
 }
 // --- Bench, planter, crosswalk, bollard, utility pole base ---
 {
  const auto bench=buildBench(StreetBenchStyle::WithBack);
  requireProp(bench,84,kStreetBenchBudget,"the bench with back is valid at 84 triangles, under its 96 budget");
  const auto bb=modelBounds(bench);
  require(near(bb.maxY,1.22f,0.01f),"the bench back tops out at 1.22");
  const auto flat=buildBench(StreetBenchStyle::Backless);
  requireProp(flat,60,kStreetBenchBudget,"the backless bench is valid at 60 triangles, under its 96 budget");
  require(modelDiffers(bench,flat),"the two bench variants differ");
  require(modelTriangleCount(bench)!=modelTriangleCount(flat),"the two bench variants have different triangle counts");
  const auto planter=buildPlanter(1.6f);
  requireProp(planter,108,kStreetPlanterBudget,"the planter is valid at 108 triangles, under its 120 budget");
  require(hasColour(planter,kKitTreeCanopy),"the planter has green shrubs");
  const auto strip=buildCrosswalkStrip(1.0f);
  requireProp(strip,12,kStreetCrosswalkStripBudget,"one crosswalk strip is valid at 12 triangles");
  const auto cross=buildCrosswalk(3.0f,5);
  requireProp(cross,84,kStreetCrosswalkBudget,"a 5-stripe crosswalk is valid at 84 triangles, under its 96 budget");
  const auto cb=modelBounds(cross);
  require(cb.maxY<=0.05f,"the crosswalk is flat ground dressing, at most 0.05 tall");
  const auto cross6=buildCrosswalk(3.0f,6);
  require(modelTriangleCount(cross6)==96 && modelDiffers(cross,cross6),"a 6-stripe crosswalk is 96 triangles and differs from the 5-stripe one");
  const auto cross1=buildCrosswalk(3.0f,1);
  require(modelTriangleCount(cross1)==36,"a 1-stripe crosswalk is 36 triangles");
  const auto bollard=buildBollard();
  requireProp(bollard,60,kStreetBollardBudget,"the bollard is valid at 60 triangles, under its 72 budget");
  require(hasColour(bollard,kKitSafetyYellow),"the bollard has a yellow reflective band");
  const auto row=buildBollardRow(4,0.9f);
  require(modelMeshesValid(row) && modelTriangleCount(row)==240,"a 4-bollard row is 240 triangles");
  require(modelTriangleCount(buildBollardRow(1,0.9f))==60,"a 1-bollard row is one bollard");
  require(modelTriangleCount(buildBollardRow(6,0.9f))==360 && modelTriangleCount(buildBollardRow(6,0.9f))<=6*kStreetBollardBudget,"a 6-bollard row is 360 triangles, inside 6 times the per-bollard budget");
  const auto pole=buildUtilityPoleBase();
  requireProp(pole,104,kStreetUtilityPoleBaseBudget,"the utility pole base is valid at 104 triangles, under its 120 budget");
  const auto pb2=modelBounds(pole);
  require(near(pb2.minY,0) && near(pb2.maxY,1.64f,0.01f),"the utility pole base tops out at 1.64");
 }
 // --- No pink granite, no vehicle builders, inventory size ---
 {
  require(kStreetKitBuilders.size()==15,"the street kit inventory lists 15 builders");
  for(const auto* name:kStreetKitBuilders) {
   const std::string n=name;
   require(n.find("vehicle")==std::string::npos && n.find("traffic")==std::string::npos && n.find("automobile")==std::string::npos && n.find("sedan")==std::string::npos,"no street kit builder names a vehicle");
  }
  for(const auto& m:{buildPostLantern(),buildHangingLantern(),buildMarketAwning(3.0f),buildShopfrontAwning(2.5f),buildStreetBladeSign(),buildStreetBladeSignTall(),buildWallSign(2.0f),buildBench(),buildPlanter(1.6f),buildCrosswalk(3.0f,5),buildBollard(),buildUtilityPoleBase()})
   for(const auto& p:m.parts)
    require(!(p.r==kKitPinkGranite[0] && p.g==kKitPinkGranite[1] && p.b==kKitPinkGranite[2]),"no street prop uses pink granite");
 }
 // --- Placement validation: triggers, gates, lane, walk bounds ---
 {
  // Market example points from 03-scene-contract.md: Golden rematch
  // trigger (-5,-2), west gate (-6.5,0), east gate (6.5,0).
  const std::array<StreetClearancePoint,1> triggers{{{ -5.f,-2.f,kStreetTriggerRadius }}};
  const std::array<StreetClearancePoint,2> gates{{{ -6.5f,0.f,kStreetGateClearance },{ 6.5f,0.f,kStreetGateClearance }}};
  // On the trigger: fails the trigger check, and the check says so.
  {
   const auto c=streetValidatePlacement(-5.f,-2.f,0.3f,0.3f,triggers.data(),triggers.size(),gates.data(),gates.size());
   require(!c.clearsTriggers && !c.valid(),"a prop on a trigger fails the trigger check");
   require(c.clearsGates,"the same prop still clears the gates");
  }
  // On the west gate plate: fails the gate check.
  {
   const auto c=streetValidatePlacement(-6.5f,0.f,0.3f,0.3f,triggers.data(),triggers.size(),gates.data(),gates.size());
   require(!c.clearsGates && !c.valid(),"a prop on a gate plate fails the gate check");
  }
  // In the middle of the primary lane: fails the lane check only.
  {
   const auto c=streetValidatePlacement(0.f,0.f,0.3f,0.3f,triggers.data(),triggers.size(),gates.data(),gates.size());
   require(!c.keepsLaneClear && !c.valid(),"a prop in the primary lane fails the lane check");
   require(c.clearsTriggers && c.clearsGates,"the lane prop still clears triggers and gates");
  }
  // A clear edge spot: (-2,-2) is 3.0 from the trigger and clear of gates.
  {
   const auto c=streetValidatePlacement(-2.f,-2.f,0.3f,0.3f,triggers.data(),triggers.size(),gates.data(),gates.size());
   require(c.valid(),"a prop at (-2,-2) with radius 0.3 passes every check");
   require(streetPlacementValid(-2.f,-2.f,0.3f,0.3f,triggers.data(),triggers.size(),gates.data(),gates.size()),"the valid() wrapper agrees");
  }
  // Gate clearance boundary: 0.3 from the gate plate with radius 0.3 is
  // inside the 0.3 + 0.3 exclusion, 0.61 away is outside it.
  require(!streetClearsPoint(-6.5f,0.6f,0.3f,gates[0]),"a prop 0.6 from a gate plate does not clear it");
  require(streetClearsPoint(-6.5f,0.61f,0.3f,gates[0]),"a prop 0.61 from a gate plate clears it");
  // Trigger clearance boundary is strict: exactly radius + prop radius
  // does not clear, just beyond it does.
  require(!streetClearsPoint(2.3f,0.f,0.3f,StreetClearancePoint{0.f,0.f,2.0f}),"a prop exactly at trigger radius plus prop radius does not clear");
  require(streetClearsPoint(2.31f,0.f,0.3f,StreetClearancePoint{0.f,0.f,2.0f}),"a prop just beyond trigger radius plus prop radius clears");
  // Empty lists clear; a null list with a nonzero count does not.
  require(streetClearsPoints(0.f,0.f,0.3f,nullptr,0),"an empty clearance list clears");
  require(!streetClearsPoints(0.f,0.f,0.3f,nullptr,1),"a null list with a nonzero count does not clear");
  // Walk bounds: a prop radius that would cross x +/-7 or z +/-6.1 fails.
  require(streetWithinWalkBounds(0.f,0.f,0.3f),"a centred prop is inside the walk bounds");
  require(!streetWithinWalkBounds(6.9f,0.f,0.3f),"a prop crossing the east walk edge is outside the walk bounds");
  require(!streetWithinWalkBounds(0.f,9.0f,0.3f),"a prop crossing the south walk edge is outside the walk bounds");
  require(streetWithinWalkBounds(-7.f,9.28f,0.f),"a zero-radius point on the walk corner is inside");
  // Lane edges: a prop whose z interval ends exactly at the lane edge
  // keeps the lane clear; one centred on the lane does not.
  require(streetKeepsPrimaryLaneClear(1.5f,0.3f),"a prop at z 1.5 with half depth 0.3 keeps the lane clear");
  require(streetKeepsPrimaryLaneClear(-3.0f,0.3f),"a prop at z -3.0 with half depth 0.3 keeps the lane clear");
  require(!streetKeepsPrimaryLaneClear(0.f,0.3f),"a prop at z 0 does not keep the lane clear");
  require(!streetKeepsPrimaryLaneClear(1.0f,0.3f),"a prop at z 1.0 with half depth 0.3 does not keep the lane clear");
  // Facades sit outside the walk bounds.
  require(streetFacadeOutsideWalkBounds(10.28f,0.15f),"a facade at z 10.28 sits outside the walk bounds");
  require(streetFacadeOutsideWalkBounds(-10.28f,0.15f),"a facade at z -10.28 sits outside the walk bounds");
  require(!streetFacadeOutsideWalkBounds(9.28f,0.15f),"a facade at z 9.28 does not sit outside the walk bounds");
  // Footprint radius from a built model: bench and bollard.
  require(near(streetPropRadius(buildBollard()),0.14f),"the bollard footprint radius is 0.14");
  require(near(streetPropRadius(buildBench()),0.92f),"the bench footprint radius is 0.92");
  require(near(streetPropRadius(Model{}),0.f),"an empty model has footprint radius 0");
  // End-to-end: a post lantern at the walk edge (-6.0, 3.0) passes.
  {
   const auto lantern=buildPostLantern();
   const float r=streetPropRadius(lantern);
   const auto b=modelBounds(lantern);
   const float halfDepth=(b.maxZ-b.minZ)/2;
   require(streetPlacementValid(-6.f,3.f,r,halfDepth,triggers.data(),triggers.size(),gates.data(),gates.size()),"a post lantern at (-6, 3) passes every placement check");
  }
 }
 // --- Demo: one of every prop, inside budget and scratch ---
 {
  const auto demo=buildStreetKitDemo();
  require(modelMeshesValid(demo),"the street kit demo meshes are valid");
  require(modelTriangleCount(demo)==956,"the street kit demo is 956 triangles");
  require(modelTriangleCount(demo)<=kStreetKitDemoBudget,"the street kit demo is inside its 1100-triangle budget");
  require(modelVertexCount(demo)==2868,"the street kit demo is 2868 vertices");
  require(modelVertexCount(demo)<=kKitScratchVertices,"the street kit demo fits the 8190-vertex scratch capacity");
  require(modelIdentical(demo,buildStreetKitDemo()),"the street kit demo is deterministic");
 }
 std::cout<<"street_kit tests: "<<checks<<" checks passed\n";
 return 0;
}

// Polish kit tests (visual re-haul, worker w24).
// Each builder builds, stays within its stated triangle budget, uses valid
// meshes, and respects the scene contract: tile seams align to the market
// hall tile grid from environment.h, contact-shadow discs sit at ground
// level under their prop, and the Market polish placements clear every
// Market trigger and gate.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/polish_kit.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"polish_kit assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool isOddInt(float v) { return near(v,std::round(v)) && (static_cast<int>(std::round(v))%2!=0); }
bool isEvenInt(float v) { return near(v,std::round(v)) && (static_cast<int>(std::round(v))%2==0); }
void requireValidAndBudget(const Model& m,std::size_t budget,const char* what) {
 require(modelMeshesValid(m),what);
 require(modelTriangleCount(m)<=budget,what);
 require(!m.parts.empty(),what);
 for(const auto& p:m.parts) {
  require(p.r>=0 && p.r<=1 && p.g>=0 && p.g<=1 && p.b>=0 && p.b<=1,what);
  require(p.textureSlot>=-1 && p.textureSlot<8,what);
  require(p.roughness>=0 && p.roughness<=1 && p.metalness>=0 && p.metalness<=1,what);
 }
}
} // namespace
int main() {
 // --- Stall framing: 8 boxes, 96 triangles, wraps the stall counter ---
 {
  const auto m=buildStallFraming(0,-5);
  require(m.parts.size()==8,"stall framing has 8 parts");
  require(modelTriangleCount(m)==96,"stall framing has 96 triangles");
  requireValidAndBudget(m,kPolishStallFramingBudget,"stall framing is valid and within budget");
  const auto b=modelBounds(m);
  require(near(b.minX,-1.6f) && near(b.maxX,1.6f),"stall framing spans the stall width");
  require(near(b.minY,0) && near(b.maxY,1.32f,0.01f),"stall framing runs floor to rail");
  require(near(b.minZ,-5.63f) && near(b.maxZ,-4.37f),"stall framing wraps the stall depth");
  require(polishSpotClear(0,-5),"the centre stall spot clears every trigger and gate");
 }
 // --- Wood slats, bench: 5 slats with gaps on 2 supports, 84 triangles ---
 {
  const auto m=buildWoodSlats(0,0);
  require(m.parts.size()==7,"a slatted bench has 7 parts");
  require(modelTriangleCount(m)==84,"a slatted bench has 84 triangles");
  requireValidAndBudget(m,kPolishWoodSlatsBudget,"a slatted bench is valid and within budget");
  const auto b=modelBounds(m);
  require(near(b.minY,0) && near(b.maxY,0.48f),"a slatted bench sits on the floor");
  float prevMax=-100;
  for(int i=0;i<5;i++) {
   const auto pb=meshBounds(m.parts[static_cast<std::size_t>(i)].mesh);
   require(pb.minZ>prevMax,"bench slats leave a gap between neighbours");
   prevMax=pb.maxZ;
  }
 }
 // --- Wood slats, stall panel: 5 slats with gaps, 2 rails, 84 triangles ---
 {
  const auto m=buildWoodSlatPanel(0,0.56f,-4.4f);
  require(m.parts.size()==7,"a slat panel has 7 parts");
  require(modelTriangleCount(m)==84,"a slat panel has 84 triangles");
  requireValidAndBudget(m,kPolishWoodSlatPanelBudget,"a slat panel is valid and within budget");
  float prevMax=-100;
  for(int i=0;i<5;i++) {
   const auto pb=meshBounds(m.parts[static_cast<std::size_t>(i)].mesh);
   require(pb.minY>prevMax,"panel slats leave a gap between neighbours");
   prevMax=pb.maxY;
  }
 }
 // --- Brass trim: edging, 2 label slots, lantern rim, 84 triangles ---
 {
  const auto m=buildBrassTrim(0,-5);
  require(m.parts.size()==4,"brass trim has 4 parts");
  require(modelTriangleCount(m)==108,"brass trim has 108 triangles (Stage F lathe rim)");
  requireValidAndBudget(m,kPolishBrassTrimBudget,"brass trim is valid and within budget");
  bool brass=false;
  for(const auto& p:m.parts) if(p.metalness>0.8f && p.r>0.5f && p.g>0.4f) brass=true;
  require(brass,"brass trim carries a high-metalness brass part");
  const auto rim=meshBounds(m.parts[3].mesh);
  require(near((rim.minX+rim.maxX)/2,0) && near((rim.minZ+rim.maxZ)/2,-5.3f),"the lantern rim sits under the stall lantern");
  require(near(rim.minY,3.225f,0.01f),"the lantern rim sits at the lantern base");
 }
 // --- Lantern cap and suspension: cone, chain, hook, 60 triangles ---
 {
  const auto m=buildLanternCap(0,3.82f,-5.3f);
  require(m.parts.size()==3,"a lantern cap has 3 parts");
  require(modelTriangleCount(m)==100,"a lantern cap has 100 triangles (Stage F lathe dome)");
  requireValidAndBudget(m,kPolishLanternCapBudget,"a lantern cap is valid and within budget");
  const auto b=modelBounds(m);
  require(near(b.minY,3.75f) && near(b.maxY,4.38f,0.01f),"the cap sits on the lantern and the hook tops the chain");
 }
 // --- Tile seams align to the market hall tile grid ---
 {
  // Every hall tile centre is even x, odd z; every seam must sit on a
  // tile edge, so vertical seams are odd x and horizontal seams even z.
  for(const auto& t:kMarketHallTiles) {
   require(isEvenInt(static_cast<float>(t[0])),"every hall tile centre x is even");
   require(isOddInt(static_cast<float>(t[1])),"every hall tile centre z is odd");
  }
  const auto m=buildTileSeams();
  require(m.parts.size()==19,"hall tile seams have 19 parts");
  require(modelTriangleCount(m)==228,"hall tile seams have 228 triangles");
  requireValidAndBudget(m,kPolishTileSeamsBudget,"hall tile seams are valid and within budget");
  int vertical=0, horizontal=0;
  for(const auto& p:m.parts) {
   const auto b=meshBounds(p.mesh);
   require(near(b.minY,0.014f,0.001f) && near(b.maxY,0.018f,0.001f),"a seam sits just above the hall tile top at y 0.015");
   const float hx=(b.maxX-b.minX)/2, hz=(b.maxZ-b.minZ)/2;
   if(near(hx,0.02f) && hz>1) {
    vertical++;
    require(isOddInt((b.minX+b.maxX)/2),"a vertical seam sits on an odd x tile edge");
    require(near((b.minZ+b.maxZ)/2,0),"a vertical seam runs the hall depth");
   } else if(near(hz,0.02f) && hx>1) {
    horizontal++;
    require(isEvenInt((b.minZ+b.maxZ)/2),"a horizontal seam sits on an even z tile edge");
    require(near((b.minX+b.maxX)/2,0),"a horizontal seam runs the hall width");
   } else {
    require(false,"every seam is a long thin grout line");
   }
  }
  require(vertical==12 && horizontal==7,"hall seams are 12 vertical and 7 horizontal lines");
  // A patch lines up the same way when its centre matches the hall grid
  // parity (odd x, even z for a 2 by 2 patch): seams at tile edges.
  const auto patch=buildTileSeamPatch(1,0,2,2);
  require(patch.parts.size()==6,"a 2 by 2 seam patch has 6 parts");
  require(modelTriangleCount(patch)==72,"a 2 by 2 seam patch has 72 triangles");
  for(const auto& p:patch.parts) {
   const auto b=meshBounds(p.mesh);
   const float hx=(b.maxX-b.minX)/2, hz=(b.maxZ-b.minZ)/2;
   if(near(hx,0.02f)) require(isOddInt((b.minX+b.maxX)/2),"a patch vertical seam sits on a tile edge");
   if(near(hz,0.02f)) require(isEvenInt((b.minZ+b.maxZ)/2),"a patch horizontal seam sits on a tile edge");
  }
 }
 // --- Contact-shadow discs sit at ground level under their prop ---
 {
  const auto m=buildContactShadowDisc(2,0,0.6f);
  require(m.parts.size()==1,"a shadow disc has 1 part");
  require(modelTriangleCount(m)==48,"a shadow disc has 48 triangles");
  requireValidAndBudget(m,kPolishContactShadowBudget,"a shadow disc is valid and within budget");
  const auto b=modelBounds(m);
  require(near(b.minY,0) && near(b.maxY,0.01f),"a shadow disc sits at ground level");
  require(near((b.minX+b.maxX)/2,2) && near((b.minZ+b.maxZ)/2,0),"a shadow disc is centred under its prop");
  require(m.parts[0].r<0.1f && m.parts[0].g<0.1f && m.parts[0].b<0.1f,"a shadow disc is near black");
 }
 // --- Spot clearance: stalls clear, triggers and gates do not ---
 {
  for(float x:{-8.f,-4.f,0.f,4.f,8.f}) require(polishSpotClear(x,-5),"every stall spot clears every trigger and gate");
  require(!polishSpotClear(-5,-2),"the Golden rematch trigger is not clear");
  require(!polishSpotClear(5,3),"the Broth Broker trigger is not clear");
  require(!polishSpotClear(2,0),"the Green Hill Park examine is not clear");
  require(!polishSpotClear(0,2),"the smiley plaque is not clear");
  require(!polishSpotClear(3,2),"the valentine plaque is not clear");
  require(!polishSpotClear(-6.5f,0),"the west gate is not clear");
  require(!polishSpotClear(6.5f,0),"the east gate is not clear");
  require(polishSpotClear(0,-3.5f),"a spot 1.5 from the nearest trigger is clear");
 }
 // --- One stall and the combined Market model ---
 {
  const auto stall=buildMarketStallPolish(0,-5);
  require(modelTriangleCount(stall)==436,"one polished stall has 436 triangles (Stage F)");
  requireValidAndBudget(stall,kPolishMarketStallBudget,"one polished stall is valid and within budget");
  const auto b=modelBounds(stall);
  require(near(b.minY,0) && near(b.maxY,4.38f,0.01f),"one polished stall runs floor to lantern hook");
  const auto m=buildMarketPolishModel();
  require(modelTriangleCount(m)==2408,"the Market polish model has 2408 triangles (Stage F)");
  requireValidAndBudget(m,kPolishMarketModelBudget,"the Market polish model is valid and within budget");
  for(const auto* name:kPolishBuilders) require(name!=nullptr && name[0]!='\0',"every polish builder is named");
  int discs=0;
  for(const auto& p:m.parts) {
   const auto pb=meshBounds(p.mesh);
   if(near(pb.minY,0) && near(pb.maxY,0.01f)) discs++;
  }
  require(discs==5,"the Market polish model has one shadow disc per stall");
 }
 std::cout<<"polish_kit tests: "<<checks<<" checks passed\n";
}

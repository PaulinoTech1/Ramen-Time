// Anime Worcester Stage D: the Market showcase. The sculpted
// vocabulary (canopy, scallop strip, arch panel), the eight
// element builders (validity, structure, shape, budget), the
// fallback gate's rejection behaviour, the integrated shell and
// props (budgets, bounds, determinism, cache bound), and the
// exploration-critical readability pins: frozen triggers, NPCs,
// gates, plaques, the 240 eggs, and the Batch C district marks
// are unchanged, and no solid new part intrudes on a trigger,
// an NPC talk radius, or a gate plate.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/market_interior.h"
#include "gameplay/polish_kit.h"
#include "gameplay/environment.h"
#include "gameplay/egg_scatter.h"
#include "gameplay/world.h"
#include "gameplay/worcester_npcs.h"
#include "gameplay/historical_easter_eggs.h"
namespace {
int checks{};
void require(bool ok,const char* why) { ++checks; if(!ok) { std::cerr<<"market-showcase FAIL: "<<why<<'\n'; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
  for(std::size_t k=0;k<a.parts[i].mesh.vertices.size();k++) {
   const auto& x=a.parts[i].mesh.vertices[k];
   const auto& y=b.parts[i].mesh.vertices[k];
   if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.u!=y.u || x.v!=y.v) return false;
  }
 }
 return true;
}
float maxRadiusInBand(const Mesh& m,float yLo,float yHi,float cx,float cz) {
 float best=0.f;
 for(const auto& v:m.vertices) {
  if(v.y<yLo || v.y>yHi) continue;
  const float dx=v.x-cx, dz=v.z-cz;
  best=std::max(best,std::sqrt(dx*dx+dz*dz));
 }
 return best;
}
float planDistToBounds(const MeshBounds& pb,float px,float pz) {
 float dx=0.f;
 if(px<pb.minX) dx=pb.minX-px; else if(px>pb.maxX) dx=px-pb.maxX;
 float dz=0.f;
 if(pz<pb.minZ) dz=pb.minZ-pz; else if(pz>pb.maxZ) dz=pz-pb.maxZ;
 return std::sqrt(dx*dx+dz*dz);
}
} // namespace
int main() {
 // --- Vocabulary: canopy curves, scallops wave, arches arch ---
 const auto canopy=canopyMesh(1.8f,0.35f,0.6f,6);
 require(validMesh(canopy),"canopy mesh is valid");
 require(canopy.vertices.size()==72,"canopy mesh is 6 segments, 2 faces, 24 triangles");
 {
  // One edge's profile: y strictly falls as z rises, 7 samples.
  // The triangle list duplicates shared profile points, so dedupe.
  std::vector<std::array<float,2>> edge;
  for(const auto& v:canopy.vertices) {
   if(!near(v.x,-0.9f) || v.ny<-0.001f || v.nz<-0.001f) continue; // top face, wall-side edge
   bool seen=false;
   for(const auto& e:edge) if(near(e[0],v.z) && near(e[1],v.y)) seen=true;
   if(!seen) edge.push_back({v.z,v.y});
  }
  require(edge.size()==7,"canopy edge has 7 profile samples");
  for(std::size_t i=1;i<edge.size();i++)
   require(edge[i][0]>edge[i-1][0] && edge[i][1]<edge[i-1][1],"canopy profile curves down and out, monotonically");
  require(near(edge.front()[1],0.35f) && near(edge.back()[1],0.f),"canopy spans wall top to front lip");
  // Normals turn with the curve: up at the wall, out at the lip.
  float nyWall=0.f, nzLip=0.f;
  for(const auto& v:canopy.vertices) {
   if(v.ny<-0.001f || v.nz<-0.001f) continue; // top face only
   if(near(v.z,0.f)) nyWall=std::max(nyWall,v.ny);
   if(near(v.z,0.6f)) nzLip=std::max(nzLip,v.nz);
  }
  require(nyWall>0.9f,"canopy normal points up at the wall end");
  require(nzLip>0.9f,"canopy normal points out at the front lip");
 }
 const auto strip=scallopStripMesh(3.2f,0.16f,0.10f,4,4,0.02f);
 require(validMesh(strip),"scallop strip is valid");
 require(strip.vertices.size()==192,"scallop strip is 16 segments, 2 faces, 64 triangles");
 {
  float minY=0.f;
  std::vector<float> levels;
  for(const auto& v:strip.vertices) {
   minY=std::min(minY,v.y);
   if(v.y<0.f) {
    bool seen=false;
    for(float l:levels) if(near(l,v.y,0.001f)) seen=true;
    if(!seen) levels.push_back(v.y);
   }
  }
  require(near(minY,-0.26f),"scallop strip dips to -height-drop at scallop centres");
  require(levels.size()>=3,"scallop bottom edge has at least 3 levels: a wave, not a straight strip");
  const auto sb=meshBounds(strip);
  require(near(sb.minY,-0.26f) && near(sb.maxY,0.f),"scallop strip hangs from y=0");
 }
 const auto panel=archPanelMesh(1.4f,2.25f,0.4f,6,0.04f);
 require(validMesh(panel),"arch panel is valid");
 require(panel.vertices.size()==54,"arch panel is 9 perimeter points, 2 faces, 18 triangles");
 {
  float topCentre=0.f, topEdge=0.f;
  for(const auto& v:panel.vertices) {
   if(std::fabs(v.x)<0.1f) topCentre=std::max(topCentre,v.y);
   if(std::fabs(v.x)>0.65f) topEdge=std::max(topEdge,v.y); // corners only, not the arch springing
  }
  require(near(topCentre,2.65f),"arch panel crowns at rectHeight+archRise on the centre line");
  require(near(topEdge,2.25f),"arch panel meets the frame at rectHeight on the edges");
  require(topCentre-topEdge>0.3f,"arch panel top is arched, not flat");
 }
 // Degenerate vocabulary inputs stay empty, never invalid.
 require(canopyMesh(1.f,1.f,1.f,1).vertices.empty(),"canopy with too few segments is empty");
 require(scallopStripMesh(1.f,1.f,0.1f,0,4,0.02f).vertices.empty(),"scallop strip with no scallops is empty");
 require(archPanelMesh(1.f,1.f,0.4f,1,0.02f).vertices.empty(),"arch panel with too few segments is empty");
 // --- Element builders: validity, structure, shape, budget ---
 const auto door=buildShowcaseDoorAwning();
 require(door.parts.size()==8,"door awning has 8 parts");
 require(modelTriangleCount(door)==160,"door awning is 160 triangles");
 require(showcaseValid(door,kShowcaseDoorAwningBudget),"door awning passes its budget gate");
 require(modelIdentical(door,buildShowcaseDoorAwning()),"door awning builds deterministically");
 {
  const auto b=modelBounds(door);
  require(near(b.minX,5.0f) && near(b.maxX,7.0f),"door awning spans the doorway including the side drops");
  require(b.maxZ>-10.58f,"door awning front lip sits proud of the wall");
  require(b.minY>=2.2f && b.maxY<=2.85f,"door awning stays above the lintel");
 }
 const auto flank=buildShowcaseFlankAwning(-6.f);
 require(flank.parts.size()==1 && modelTriangleCount(flank)==20,"flank awning is 1 part, 20 triangles");
 require(showcaseValid(flank,kShowcaseFlankAwningBudget),"flank awning passes its budget gate");
 const auto bay=buildShowcaseBayArch(-6.f);
 require(bay.parts.size()==2 && modelTriangleCount(bay)==38,"bay arch is 2 parts, 38 triangles");
 require(showcaseValid(bay,kShowcaseBayArchBudget),"bay arch passes its budget gate");
 {
  const auto glass=meshBounds(bay.parts[0].mesh);
  require(near(glass.maxY,3.05f),"bay glass crowns at the frame top");
  require(near(glass.minY,0.4f),"bay glass meets the frame bottom");
  const auto stripB=meshBounds(bay.parts[1].mesh);
  require(stripB.maxY>2.9f && stripB.minY<2.75f,"bay arch strip follows the arch crown");
  require(stripB.maxZ>-10.53f,"bay arch strip sits proud of the frame front");
 }
 const auto lantern=buildShowcaseLantern();
 require(lantern.parts.size()==4 && modelTriangleCount(lantern)==96,"lantern is 4 parts, 96 triangles");
 require(showcaseValid(lantern,kShowcaseLanternBudget),"lantern passes its budget gate");
 {
  const auto& body=lantern.parts[0].mesh;
  require(maxRadiusInBand(body,0.6f,0.8f,0.f,0.f)>0.14f,"lantern body bulges at mid height");
  require(maxRadiusInBand(body,0.86f,0.9f,0.f,0.f)<0.12f,"lantern body closes toward the top pole");
  const auto b=modelBounds(lantern);
  require(near(b.minY,0.30f) && near(b.maxY,1.05f),"lantern spans tassel tip to cord top, the buildWarmLantern anchor");
 }
 const auto planter=buildShowcasePlanter(-6.5f,3.6f);
 require(planter.parts.size()==3 && modelTriangleCount(planter)==88,"planter is 3 parts, 88 triangles");
 require(showcaseValid(planter,kShowcasePlanterBudget),"planter passes its budget gate");
 {
  const auto& urn=planter.parts[0].mesh;
  require(maxRadiusInBand(urn,0.2f,0.3f,-6.5f,3.6f)>0.28f,"urn belly bulges");
  require(maxRadiusInBand(urn,0.f,0.05f,-6.5f,3.6f)<0.22f,"urn base is narrower than the belly");
  require(maxRadiusInBand(urn,0.38f,0.42f,-6.5f,3.6f)<0.26f,"urn neck pinches below the rim");
  const auto b=modelBounds(planter);
  require(b.minY>=0.f && b.maxY<=1.05f,"planter stays low, under the sight line");
  require(b.maxX-(-6.5f)<=0.45f && -6.5f-b.minX<=0.45f,"planter stays inside its listed 0.45 footprint radius in x");
  require(b.maxZ-3.6f<=0.45f && 3.6f-b.minZ<=0.45f,"planter stays inside its listed 0.45 footprint radius in z");
 }
 const auto truss=buildShowcaseTrussDressing();
 require(truss.parts.size()==14 && modelTriangleCount(truss)==168,"truss dressing is 14 parts, 168 triangles");
 require(showcaseValid(truss,kShowcaseTrussBudget),"truss dressing passes its budget gate");
 {
  int diagonals=0;
  for(const auto& p:truss.parts) {
   const auto pb=meshBounds(p.mesh);
   if(pb.maxY-pb.minY>0.4f && pb.maxZ-pb.minZ>0.4f) ++diagonals;
  }
  require(diagonals==9,"truss dressing has 9 diagonals: 2 per beam except the centre beam's occluded -z diagonal");
  const auto b=modelBounds(truss);
  // Rotated box corners extend past the diagonal endpoints: the
  // dressing spans about y 3.75..4.35, z +/-1.27, tucked under
  // the beams (top 4.42) and clear of the long beams (z +/-3).
  require(b.minY>3.7f && b.minY<3.8f,"truss dressing feet sit just below the king posts");
  require(b.maxY>4.3f && b.maxY<4.4f,"truss dressing tops stay inside the beams");
  require(b.minZ>-1.3f && b.minZ<-1.2f && b.maxZ>1.2f && b.maxZ<1.3f,"truss diagonals reach z about +/-1.27");
 }
 const auto valance=buildShowcaseStallValance(0.f,kMarketStallColours[2]);
 require(valance.parts.size()==1 && modelTriangleCount(valance)==64,"stall valance is 1 part, 64 triangles");
 require(showcaseValid(valance,kShowcaseValanceBudget),"stall valance passes its budget gate");
 {
  const auto b=modelBounds(valance);
  require(near(b.maxZ,-9.8f),"stall valance sits proud of the slat panel and fascia fronts");
  require(near(b.maxY,0.56f) && near(b.minY,0.30f),"stall valance hangs under the fascia band");
 }
 const auto bottle=buildShowcaseBottle(0.f,1.18f,-3.5f,kMarketBottleGreen);
 require(bottle.parts.size()==1 && modelTriangleCount(bottle)==60,"bottle is 1 part, 60 triangles");
 require(showcaseValid(bottle,kShowcaseBottleBudget),"bottle passes its budget gate");
 {
  const auto& mesh=bottle.parts[0].mesh;
  require(maxRadiusInBand(mesh,1.18f,1.31f,0.f,-3.5f)>0.07f,"bottle body is wide at the base");
  require(maxRadiusInBand(mesh,1.38f,1.46f,0.f,-3.5f)<0.04f,"bottle neck is narrow");
  const auto b=modelBounds(bottle);
  require(near(b.minY,1.18f) && near(b.maxY,1.46f),"bottle matches the legacy cylinder's height");
 }
 // --- Stage F stall cores: sculpted awning, sign, lantern ---
 {
  const auto awning=buildShowcaseStallAwning(0.f);
  require(awning.parts.size()==2 && modelTriangleCount(awning)==68,"stall awning is 2 parts, 68 triangles");
  require(showcaseValid(awning,kShowcaseStallAwningBudget),"stall awning passes its budget gate");
  require(modelIdentical(awning,buildShowcaseStallAwning(0.f)),"stall awning builds deterministically");
  const auto ab=modelBounds(awning);
  require(near(ab.maxY,1.43f) && near(ab.minZ,-11.18f) && near(ab.maxZ,-9.78f),"stall awning stays inside the legacy slab envelope");
  require(near(awning.parts[0].r,0.8f) && near(awning.parts[0].g,0.62f),"stall awning keeps the legacy gold");
  for(const auto& p:awning.parts) require(p.textureSlot==-1,"stall awning parts stay flat");
  const auto sign=buildShowcaseStallSign(0.f);
  require(sign.parts.size()==1 && modelTriangleCount(sign)==18,"stall sign is 1 part, 18 triangles");
  require(showcaseValid(sign,kShowcaseStallSignBudget),"stall sign passes its budget gate");
  const auto sb=modelBounds(sign);
  require(near(sb.minY,2.3f) && near(sb.maxY,2.9f) && near(sb.minZ,-11.0f) && near(sb.maxZ,-10.76f),"stall sign stays inside the legacy sign envelope");
  require(near(sign.parts[0].r,0.55f) && near(sign.parts[0].g,0.12f),"stall sign keeps the legacy red");
  require(sign.parts[0].textureSlot==-1,"stall sign stays flat");
  const auto stallLantern=buildShowcaseStallLantern(0.f);
  require(stallLantern.parts.size()==1 && modelTriangleCount(stallLantern)==48,"stall lantern is 1 part, 48 triangles");
  require(showcaseValid(stallLantern,kShowcaseStallLanternBudget),"stall lantern passes its budget gate");
  const auto lb=modelBounds(stallLantern);
  require(near(lb.minY,3.25f) && near(lb.maxY,3.75f) && near(lb.minX,-0.16f) && near(lb.maxX,0.16f),"stall lantern stays inside the legacy lantern-box envelope");
  require(near(stallLantern.parts[0].r,1.f) && near(stallLantern.parts[0].g,0.72f),"stall lantern keeps the legacy warm colour");
  require(stallLantern.parts[0].textureSlot==-1,"stall lantern stays flat");
  // Kuru Kuru logo plaque: square, white, slot 16, on the sign front.
  const auto plaque=buildKuruKuruLogoPlaque();
  require(plaque.parts.size()==1 && modelTriangleCount(plaque)==12,"logo plaque is 1 part, 12 triangles");
  require(showcaseValid(plaque,kShowcaseLogoPlaqueBudget),"logo plaque passes its budget gate");
  require(modelIdentical(plaque,buildKuruKuruLogoPlaque()),"logo plaque builds deterministically");
  const auto qb=modelBounds(plaque);
  require(near(qb.minX,-0.29f) && near(qb.maxX,0.29f) && near(qb.minY,2.31f) && near(qb.maxY,2.89f) && near(qb.minZ,-10.77f) && near(qb.maxZ,-10.74f),"logo plaque is a 0.58 square centred on the sign front, proud of the sign face");
  require(near(plaque.parts[0].r,1.f) && near(plaque.parts[0].g,1.f) && near(plaque.parts[0].b,1.f),"logo plaque keeps a white base");
  require(plaque.parts[0].textureSlot==kLogoTextureSlot,"logo plaque uses the logo texture slot");
  { // The front face spans the full 0..1 UV quad, unmirrored
   // (probe-verified orientation: u tracks +x, v tracks +y).
   float minU=1.f,maxU=0.f,minV=1.f,maxV=0.f; bool frontOk=true;
   for(const auto& v:plaque.parts[0].mesh.vertices) if(v.nz==1.f) {
    if(v.u<minU) minU=v.u; if(v.u>maxU) maxU=v.u; if(v.v<minV) minV=v.v; if(v.v>maxV) maxV=v.v;
    if(!near(v.u,(v.x+0.29f)/0.58f) || !near(v.v,(v.y-2.31f)/0.58f)) frontOk=false;
   }
   require(near(minU,0.f) && near(maxU,1.f) && near(minV,0.f) && near(maxV,1.f),"logo plaque front face spans the full 0..1 UV quad");
   require(frontOk,"logo plaque front-face UVs track position with no mirror");
  }
  // Kuru Kuru Market-front plaque: the same logo, large, above the
  // entrance doorway on the Green Street face. Square, white, slot 16.
  const auto frontPlaque=buildKuruKuruFrontPlaque();
  require(frontPlaque.parts.size()==1 && modelTriangleCount(frontPlaque)==12,"front plaque is 1 part, 12 triangles");
  require(showcaseValid(frontPlaque,kShowcaseLogoPlaqueBudget),"front plaque passes its budget gate");
  require(modelIdentical(frontPlaque,buildKuruKuruFrontPlaque()),"front plaque builds deterministically");
  const auto fb=modelBounds(frontPlaque);
  require(near(fb.minX,5.525f) && near(fb.maxX,6.475f) && near(fb.minY,2.855f) && near(fb.maxY,3.805f) && near(fb.minZ,-11.24f) && near(fb.maxZ,-11.21f),"front plaque is a 0.95 square centred on the doorway axis, proud of the brick face");
  require(near(frontPlaque.parts[0].r,1.f) && near(frontPlaque.parts[0].g,1.f) && near(frontPlaque.parts[0].b,1.f),"front plaque keeps a white base");
  require(frontPlaque.parts[0].textureSlot==kLogoTextureSlot,"front plaque uses the logo texture slot");
  { // Same UV orientation as the stall plaque: full quad, unmirrored.
   float minU=1.f,maxU=0.f,minV=1.f,maxV=0.f; bool frontOk=true;
   for(const auto& v:frontPlaque.parts[0].mesh.vertices) if(v.nz==1.f) {
    if(v.u<minU) minU=v.u; if(v.u>maxU) maxU=v.u; if(v.v<minV) minV=v.v; if(v.v>maxV) maxV=v.v;
    if(!near(v.u,(v.x-5.525f)/0.95f) || !near(v.v,(v.y-2.855f)/0.95f)) frontOk=false;
   }
   require(near(minU,0.f) && near(maxU,1.f) && near(minV,0.f) && near(maxV,1.f),"front plaque front face spans the full 0..1 UV quad");
   require(frontOk,"front plaque front-face UVs track position with no mirror");
  }
  // Front-plaque clearances: it clears the door awning top (y 2.80),
  // the clerestory rail bottom (y 3.86), and the neighbouring stall
  // sign edges (x 5.5 and 6.5), and no stall lantern hangs at x 6.
  require(fb.minY>2.80f && fb.maxY<3.86f,"front plaque clears the door awning below and the clerestory rail above");
  require(fb.minX>5.5f && fb.maxX<6.5f,"front plaque clears the neighbouring stall signs on both sides");
  // Hall integration: the hall model carries the sculpted cores,
  // not the legacy boxes. The centre stall lantern is a 144-vertex
  // lathe at (0, 3.5, -10.78); the legacy box had 36 vertices.
  std::array<float,kMarketHallTiles.size()> dry{}; dry.fill(0);
  const auto hall=buildMarketHallModel(0,dry);
  bool foundLantern=false, foundValance=false;
  for(const auto& p:hall.parts) {
   const auto pb=meshBounds(p.mesh);
   if(p.mesh.vertices.size()==144 && near(pb.minY,3.25f) && near(pb.maxY,3.75f) && near((pb.minX+pb.maxX)/2,0.f)) foundLantern=true;
   if(p.mesh.vertices.size()==144 && near(pb.maxY,1.27f,0.01f) && near((pb.minX+pb.maxX)/2,0.f) && pb.minZ>-9.88f) foundValance=true;
  }
  require(foundLantern,"the hall carries the sculpted stall lantern");
  require(foundValance,"the hall carries the sculpted stall valance");
  // The hall carries exactly one logo plaque, on the center stall.
  int hallPlaques=0;
  for(const auto& p:hall.parts) if(p.textureSlot==kLogoTextureSlot) {
   hallPlaques++;
   const auto pb=meshBounds(p.mesh);
   require(near((pb.minX+pb.maxX)/2,0.f) && near(pb.maxZ,-10.74f),"the hall logo plaque sits on the center stall sign");
  }
  require(hallPlaques==1,"the hall carries exactly one logo plaque");
  // The scene shell carries exactly one logo plaque, the
  // Market-front plaque above the entrance doorway; the merged
  // hall + shell composition carries two logo parts, one per site.
  const auto sceneShell=buildMarketSceneModel();
  int shellPlaques=0;
  for(const auto& p:sceneShell.parts) if(p.textureSlot==kLogoTextureSlot) {
   shellPlaques++;
   const auto pb=meshBounds(p.mesh);
   require(near((pb.minX+pb.maxX)/2,6.f) && near(pb.maxZ,-11.21f),"the scene logo plaque sits above the entrance doorway");
  }
  require(shellPlaques==1,"the scene shell carries exactly one logo plaque");
  require(hallPlaques+shellPlaques==2,"the Market composition carries two logo plaques, stall + front");
 }
 // --- Fallback gate: rejection behaviour ---
 require(!showcaseValid(Model{},kShowcaseLanternBudget),"an empty model fails the gate");
 {
  Model emptyPart;
  emptyPart.parts.push_back(ModelPart{});
  require(!showcaseValid(emptyPart,kShowcaseLanternBudget),"a model with an empty part fails the gate");
 }
 {
  Model nanModel=buildShowcaseLantern();
  nanModel.parts[0].mesh.vertices[0].x=std::nanf("");
  require(!showcaseValid(nanModel,kShowcaseLanternBudget),"a model with a NaN vertex fails the gate");
 }
 {
  Model zeroNormal=buildShowcaseLantern();
  zeroNormal.parts[0].mesh.vertices[0].nx=0.f;
  zeroNormal.parts[0].mesh.vertices[0].ny=0.f;
  zeroNormal.parts[0].mesh.vertices[0].nz=0.f;
  require(!showcaseValid(zeroNormal,kShowcaseLanternBudget),"a model with a zero normal fails the gate");
 }
 require(!showcaseValid(buildShowcaseLantern(),10),"a valid model over a tiny budget fails the gate");
 require(showcaseValid(buildShowcaseLantern(),kShowcaseLanternBudget),"the gate accepts the real lantern build");
 // --- Integrated shell and props ---
 const Model shell=buildMarketSceneModel();
 const Model props=buildMarketCounterPropsModel();
 require(modelMeshesValid(shell),"every shell part is a valid mesh");
 require(modelMeshesValid(props),"every counter prop part is a valid mesh");
 const std::size_t shellTris=modelTriangleCount(shell);
 const std::size_t propsTris=modelTriangleCount(props);
 require(shellTris<kMarketSceneShellBudget,"showcase shell stays under the 2500-triangle budget");
 require(shellTris>2000,"showcase shell carries the sculpted geometry: the legacy shell was 1296, a silent all-fallback build would show here");
 require(propsTris<kMarketScenePropsBudget,"showcase props stay under the 800-triangle budget");
 require(propsTris>600,"showcase props carry the sculpted bottles: the legacy props were 480");
 require(modelIdentical(shell,buildMarketSceneModel()),"shell build is deterministic");
 require(modelIdentical(props,buildMarketCounterPropsModel()),"props build is deterministic");
 {
  const auto b=modelBounds(shell);
  require(b.minX>=-11.f && b.maxX<=11.f,"shell stays inside the hall width");
  require(b.minY>=0.f && b.maxY<=5.6f,"shell stays inside the hall height");
  require(b.minZ>=-11.58f && b.maxZ<=8.6f,"shell stays inside the hall depth (functional front door frame at z 7.8, PR2)");
  const auto pb=modelBounds(props);
  require(pb.minZ>=-9.98f && pb.maxZ<=-8.78f,"counter props stay on the counter");
  require(pb.minY>=1.1f,"counter props sit on the counter top, never on the floor");
 }
 // Cache bound: the merged Market static model (shell + polish)
 // and the counter merge (props + interior) stay far inside the
 // 65536-vertex cached bound; no new cache slot is needed.
 {
  const auto merged=mergeModels(shell,buildMarketPolishModel());
  std::size_t verts=0;
  for(const auto& p:merged.parts) verts+=p.mesh.vertices.size();
  require(verts<65536,"merged Market static model stays inside the cached vertex bound");
  const auto counterMerge=mergeModels(props,buildMarketInteriorModel());
  std::size_t counterVerts=0;
  for(const auto& p:counterMerge.parts) counterVerts+=p.mesh.vertices.size();
  require(counterVerts<65536,"counter props + interior stay inside the cached vertex bound");
  require(modelMeshesValid(merged) && modelMeshesValid(counterMerge),"merged models stay valid");
 }
 // --- Readability: frozen positions, marks, eggs, clearance ---
 require(near(kGoldenRematchX,-5.f) && near(kGoldenRematchZ,-2.f),"Golden rematch trigger stays at (-5,-2)");
 require(near(kTradingFloorX,5.f) && near(kTradingFloorZ,3.f),"Broth Broker floor stays at (5,3)");
 require(near(kGreenHillParkX,2.f) && near(kGreenHillParkZ,0.f),"Green Hill examine stays at (2,0)");
 const auto& marketDef=kAreas[static_cast<std::size_t>(AreaId::Market)];
 require(near(marketDef.westGateX,-6.f) && near(marketDef.eastGateX,6.f),"gates stay at (-6,0) and (6,0)");
 const auto& smiley=kHistoricalEasterEggs[static_cast<std::size_t>(EasterEggId::Smiley)];
 const auto& valentines=kHistoricalEasterEggs[static_cast<std::size_t>(EasterEggId::Valentines)];
 require(near(smiley.x,0.f) && near(smiley.z,2.f),"smiley plaque stays at (0,2)");
 require(near(valentines.x,3.f) && near(valentines.z,2.f),"valentine plaque stays at (3,2)");
 require(near(npcDef(NpcId::KindEmployee).x,0.f) && near(npcDef(NpcId::KindEmployee).z,-2.f),"Mara stays at (0,-2)");
 require(near(npcDef(NpcId::UnfriendlyChef).x,3.f) && near(npcDef(NpcId::UnfriendlyChef).z,-2.f),"Okafor stays at (3,-2)");
 require(near(npcDef(NpcId::StubbornRegular).x,-4.f) && near(npcDef(NpcId::StubbornRegular).z,2.f),"Abernathy stays at (-4,2)");
 require(near(npcDef(NpcId::RecipeBroker).x,5.f) && near(npcDef(NpcId::RecipeBroker).z,0.f),"Silas stays at (5,0)");
 require(near(npcDef(NpcId::Geno).x,-3.f) && near(npcDef(NpcId::Geno).z,4.f),"Geno stays at (-3,4)");
 require(kDecorativeEggs==240,"the 240 decorative eggs are unchanged");
 require(kMarketSceneStallCount==5,"the 5 stalls stay");
 require(near(kMarketSceneStallX[0],-8.f) && near(kMarketSceneStallX[4],8.f),"stall x positions stay -8..8");
 {
  // Batch C Market identity marks, exact: curb line, two
  // planters, awning valance. The showcase composes around
  // them; it never moves them.
  const auto look=districtLook(AreaId::Market);
  require(look.count==4,"Market keeps its 4 Batch C identity marks");
  const std::array<DistrictMark,4> expected{{
   {0.f,0.02f,3.3f, 6.0f,0.02f,0.25f, 0.85f,0.65f,0.15f},
   {-6.0f,0.15f,3.5f, 0.8f,0.15f,0.5f, 0.25f,0.45f,0.25f},
   {6.0f,0.15f,3.5f, 0.8f,0.15f,0.5f, 0.25f,0.45f,0.25f},
   {0.f,2.2f,-8.68f, 5.0f,0.15f,0.3f, 0.9f,0.7f,0.2f}}};
  for(int i=0;i<4;i++) {
   const auto& got=look.marks[static_cast<std::size_t>(i)];
   const auto& want=expected[static_cast<std::size_t>(i)];
   require(near(got.x,want.x) && near(got.y,want.y) && near(got.z,want.z),"Batch C mark position is unchanged");
   require(near(got.sx,want.sx) && near(got.sy,want.sy) && near(got.sz,want.sz),"Batch C mark size is unchanged");
   require(near(got.r,want.r) && near(got.g,want.g) && near(got.b,want.b),"Batch C mark colour is unchanged");
  }
 }
 {
  // Placement rule on the integrated model: every solid part
  // below head height clears every radius-2 trigger and NPC
  // talk radius by 2.0 and every gate plate by 1.3, measured
  // to the part's plan bounds. Flat dressing (height at most
  // 0.05) and hanging parts (minY at least 2.3) are exempt, as
  // in the scene contract. No new trigger spot exists: the
  // showcase adds no gameplay position.
  const std::array<std::array<float,2>,5> triggers{{
   {{kGoldenRematchX,kGoldenRematchZ}},{{kTradingFloorX,kTradingFloorZ}},
   {{kGreenHillParkX,kGreenHillParkZ}},{{smiley.x,smiley.z}},{{valentines.x,valentines.z}}}};
  const std::array<std::array<float,2>,5> npcs{{
   {{0.f,-2.f}},{{3.f,-2.f}},{{-4.f,2.f}},{{5.f,0.f}},{{-3.f,4.f}}}};
  const std::array<std::array<float,2>,2> gates{{
   {{marketDef.westGateX,0.f}},{{marketDef.eastGateX,0.f}}}};
  for(const auto& part:shell.parts) {
   const auto pb=meshBounds(part.mesh);
   if(pb.minY>=2.3f || pb.maxY-pb.minY<=0.05f) continue;
   for(const auto& t:triggers)
    require(planDistToBounds(pb,t[0],t[1])>=2.0f,"no solid low shell part intrudes on a radius-2 trigger");
   for(const auto& n:npcs)
    require(planDistToBounds(pb,n[0],n[1])>=2.0f,"no solid low shell part intrudes on an NPC talk radius");
   for(const auto& g:gates)
    require(planDistToBounds(pb,g[0],g[1])>=1.3f,"no solid low shell part intrudes on a gate plate");
  }
  for(const auto& part:props.parts) {
   const auto pb=meshBounds(part.mesh);
   require(pb.minZ>=-9.98f && pb.maxZ<=-8.78f,"every counter prop part stays on the counter");
   require(pb.minY>=1.1f,"every counter prop part stays above the counter top");
  }
 }
 std::cout<<"market-showcase: all "<<checks<<" checks passed (shell "<<shellTris<<" tris, props "<<propsTris<<" tris)\n";
 return 0;
}

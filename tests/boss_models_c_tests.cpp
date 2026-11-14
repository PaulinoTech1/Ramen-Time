// Regional boss models, group C (visual re-haul, Sprint B): the
// Bellringer, Archivist Chick, Broth Broker, Lantern Fowl, Chashu
// Emperor, Tonkotsu Titan, and Truffle Tyrant each build a distinct
// model with a distinct silhouette, bounds, and palette, inside the
// per-model part budget. Graphics only; no gameplay assertions here.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/bosses/regional_models_c.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss_models_c assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using namespace ramen::regionalModelsC;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float colorDist(const std::array<float,3>& a,const std::array<float,3>& b) {
 const float dx=a[0]-b[0], dy=a[1]-b[1], dz=a[2]-b[2];
 return std::sqrt(dx*dx+dy*dy+dz*dz);
}
bool hasColor(const Model& m,const std::array<float,3>& c,float eps=0.02f) {
 for(const auto& p:m.parts) if(std::fabs(p.r-c[0])<=eps && std::fabs(p.g-c[1])<=eps && std::fabs(p.b-c[2])<=eps) return true;
 return false;
}
bool allMeshesValid(const Model& m) {
 for(const auto& p:m.parts) if(!validMesh(p.mesh)) return false;
 return true;
}
std::size_t triangleCount(const Model& m) {
 std::size_t n=0;
 for(const auto& p:m.parts) n+=p.mesh.vertices.size()/3;
 return n;
}
bool modelsDiffer(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return true;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return true;
  for(std::size_t v=0;v<a.parts[i].mesh.vertices.size();v++) {
   const auto& va=a.parts[i].mesh.vertices[v], vb=b.parts[i].mesh.vertices[v];
   if(!near(va.x,vb.x) || !near(va.y,vb.y) || !near(va.z,vb.z)) return true;
  }
 }
 return false;
}
struct Built {
 const char* name;
 Model model;
 std::array<float,3> signature;
};
bool sameColors(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) if(!near(a.parts[i].r,b.parts[i].r) || !near(a.parts[i].g,b.parts[i].g) || !near(a.parts[i].b,b.parts[i].b)) return false;
 return true;
}
void checkFlash(const Model& plain,const Model& full,const Model& over,const char* name) {
 require(sameColors(full,over),name);
 require(plain.parts.size()==full.parts.size(),name);
 float plainSum=0, fullSum=0;
 for(std::size_t i=0;i<plain.parts.size();i++) {
  require(full.parts[i].r>=plain.parts[i].r && full.parts[i].g>=plain.parts[i].g && full.parts[i].b>=plain.parts[i].b,name);
  plainSum+=plain.parts[i].r+plain.parts[i].g+plain.parts[i].b;
  fullSum+=full.parts[i].r+full.parts[i].g+full.parts[i].b;
 }
 require(fullSum>plainSum,name);
}
} // namespace
int main() {
 Bellringer bell; bell.x=0; bell.z=0; bell.height=0;
 ArchivistChick arch; arch.x=0; arch.z=0; arch.height=0;
 BrothBroker brok; brok.x=0; brok.z=0; brok.height=0;
 LanternFowl lant; lant.x=0; lant.z=0; lant.height=0;
 ChashuEmperor chas; chas.x=0; chas.z=0; chas.height=0;
 TonkotsuTitan tonk; tonk.x=0; tonk.z=0; tonk.height=0;
 TruffleTyrant truf; truf.x=0; truf.z=0; truf.height=0;
 const std::array<Built,7> all{{
  {"bellringer",buildBellringerModel(bell,0),kBellringerBronze},
  {"archivist_chick",buildArchivistChickModel(arch,0),kArchivistGreen},
  {"broth_broker",buildBrothBrokerModel(brok,0),kBrokerTickerGreen},
  {"lantern_fowl",buildLanternFowlModel(lant,0),kLanternOrange},
  {"chashu_emperor",buildChashuEmperorModel(chas,0),kChashuPink},
  {"tonkotsu_titan",buildTonkotsuTitanModel(tonk,0),kTonkotsuBroth},
  {"truffle_tyrant",buildTruffleTyrantModel(truf,0),kTruffleBlack},
 }};
 // --- Every model builds, is non-empty, valid, and inside the budget ---
 for(const auto& b:all) {
  require(!b.model.parts.empty(),b.name);
  require(b.model.parts.size()<=static_cast<std::size_t>(kMaxBossModelPartsC),"part budget");
  require(allMeshesValid(b.model),"every part mesh is valid (unit normals, shade and UVs in range)");
  require(triangleCount(b.model)<=2000,"triangle budget per model");
  const auto bounds=modelBounds(b.model);
  require(std::isfinite(bounds.minX) && std::isfinite(bounds.maxY),"bounds are finite");
  require(bounds.minY>=-0.001f,"the model sits on the floor, never below it");
  require(bounds.maxY<=4.0f,"the model stays under 4 units tall (chicken scale)");
  require(bounds.maxX<=2.0f && bounds.minX>=-2.0f,"the model stays within 2 units of the boss in x");
  require(bounds.maxZ<=2.5f && bounds.minZ>=-2.5f,"the model stays within 2.5 units of the boss in z");
  require(hasColor(b.model,b.signature),"the model carries its signature colour");
 }
 // --- Part counts are pinned so a silent regression is visible ---
 require(all[0].model.parts.size()==12,"bellringer has 12 parts (tower, base, roof, beam, bell, clapper, 3 rings, body, head, beak)");
 require(all[1].model.parts.size()==14,"archivist chick has 14 parts (body, head, spectacles, 8 books, seal)");
 require(all[2].model.parts.size()==13,"broth broker has 13 parts (desk, ticker, 2 segments, body, head, drum, beam, 2 strings, 2 pans, hat)");
 require(all[3].model.parts.size()==12,"lantern fowl has 12 parts (body, 3 ribs, 2 caps, eye, pupil, tongue, flap, 2 side lanterns)");
 require(all[4].model.parts.size()==21,"chashu emperor has 21 parts (body, head, snout, ears, crown, points, platter, rolls, legs, tail)");
 require(all[5].model.parts.size()==16,"tonkotsu titan has 16 parts (vat, broth, body, head, snout, ears, ladle, steam, cage)");
 require(all[6].model.parts.size()==14,"truffle tyrant has 14 parts (mound, body, head, snout, ears, toque, plate, slices, rings, tail)");
 // --- Silhouettes are distinct: every pair differs by more than 0.2
 // in at least one of width, height, or depth ---
 for(std::size_t i=0;i<all.size();i++) for(std::size_t j=i+1;j<all.size();j++) {
  const auto bi=modelBounds(all[i].model), bj=modelBounds(all[j].model);
  const float dw=std::fabs((bi.maxX-bi.minX)-(bj.maxX-bj.minX));
  const float dh=std::fabs((bi.maxY-bi.minY)-(bj.maxY-bj.minY));
  const float dd=std::fabs((bi.maxZ-bi.minZ)-(bj.maxZ-bj.minZ));
  require(dw>0.2f || dh>0.2f || dd>0.2f,"silhouettes differ");
 }
 // --- Palettes are distinct: every pair of signature colours is more
 // than 0.2 apart in RGB space ---
 for(std::size_t i=0;i<all.size();i++) for(std::size_t j=i+1;j<all.size();j++)
  require(colorDist(all[i].signature,all[j].signature)>0.2f,"signature colours differ");
 // --- The Bellringer is the tallest, the Lantern Fowl the shortest ---
 {
  float tallest=0, shortest=1e9f;
  for(const auto& b:all) {
   const auto bounds=modelBounds(b.model);
   tallest=std::max(tallest,bounds.maxY-bounds.minY);
   shortest=std::min(shortest,bounds.maxY-bounds.minY);
  }
  const auto bb=modelBounds(all[0].model), lb=modelBounds(all[3].model);
  require(near(bb.maxY-bb.minY,tallest,0.01f),"the bellringer tower is the tallest model");
  require(near(lb.maxY-lb.minY,shortest,0.01f),"the lantern fowl is the shortest model");
 }
 // --- Telegraph poses change the model: the bell swings, the eye opens ---
 {
  Bellringer t=bell; t.state=BossState::Telegraph;
  require(modelsDiffer(buildBellringerModel(bell,10),buildBellringerModel(t,10)),"a telegraphing bellringer swings its bell");
  LanternFowl lt=lant; lt.state=BossState::Telegraph;
  require(modelsDiffer(buildLanternFowlModel(lant,0),buildLanternFowlModel(lt,0)),"a telegraphing lantern fowl opens its great eye");
 }
 // --- Models follow the boss position and flight height ---
 {
  Bellringer moved=bell; moved.x=2; moved.z=2; moved.height=0.5f;
  const auto b0=modelBounds(buildBellringerModel(bell,0));
  const auto b1=modelBounds(buildBellringerModel(moved,0));
  require(near(b1.minX-b0.minX,2.f,0.01f) && near(b1.minZ-b0.minZ,2.f,0.01f),"the model follows the boss x/z");
  require(near(b1.minY-b0.minY,0.5f,0.01f),"the model follows the boss flight height");
 }
 // --- The pig models are pigs, not chickens: no two share a part count
 // with each other, and each carries its own food prop ---
 {
  require(all[4].model.parts.size()!=all[5].model.parts.size(),"chashu emperor and tonkotsu titan differ in part count");
  require(all[5].model.parts.size()!=all[6].model.parts.size(),"tonkotsu titan and truffle tyrant differ in part count");
  require(hasColor(all[4].model,{0.65f,0.4f,0.2f}),"the chashu emperor carries caramel chashu rolls");
  require(hasColor(all[5].model,{0.7f,0.72f,0.75f}),"the tonkotsu titan carries a steel broth vat");
  require(hasColor(all[6].model,{0.9f,0.7f,0.15f}),"the truffle tyrant carries a gold plate");
 }
 // Hit flash (Batch B/A6): full flash brightens every part without
 // changing the part count; over-range input clamps to full flash;
 // the default is no flash.
 {
  const auto plain=buildBellringerModel(Bellringer{},0,0.f);
  const auto full=buildBellringerModel(Bellringer{},0,1.f);
  const auto over=buildBellringerModel(Bellringer{},0,2.f);
  const auto dflt=buildBellringerModel(Bellringer{},0);
  checkFlash(plain,full,over,"bellringer flash");
  require(sameColors(plain,dflt),"the default flash is no flash");
  checkFlash(buildArchivistChickModel(ArchivistChick{},0,0.f),buildArchivistChickModel(ArchivistChick{},0,1.f),buildArchivistChickModel(ArchivistChick{},0,2.f),"archivist flash");
  checkFlash(buildBrothBrokerModel(BrothBroker{},0,0.f),buildBrothBrokerModel(BrothBroker{},0,1.f),buildBrothBrokerModel(BrothBroker{},0,2.f),"broker flash");
  checkFlash(buildLanternFowlModel(LanternFowl{},0,0.f),buildLanternFowlModel(LanternFowl{},0,1.f),buildLanternFowlModel(LanternFowl{},0,2.f),"lantern flash");
  checkFlash(buildChashuEmperorModel(ChashuEmperor{},0,0.f),buildChashuEmperorModel(ChashuEmperor{},0,1.f),buildChashuEmperorModel(ChashuEmperor{},0,2.f),"chashu flash");
  checkFlash(buildTonkotsuTitanModel(TonkotsuTitan{},0,0.f),buildTonkotsuTitanModel(TonkotsuTitan{},0,1.f),buildTonkotsuTitanModel(TonkotsuTitan{},0,2.f),"tonkotsu flash");
  checkFlash(buildTruffleTyrantModel(TruffleTyrant{},0,0.f),buildTruffleTyrantModel(TruffleTyrant{},0,1.f),buildTruffleTyrantModel(TruffleTyrant{},0,2.f),"truffle flash");
 }
 std::cout<<"boss_models_c tests: "<<checks<<" checks passed\n";
}

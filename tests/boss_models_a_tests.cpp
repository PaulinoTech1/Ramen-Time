// Regional boss models, group A: Kettle Warden, Census Hen, Glassbeak,
// Rail Conductor, Brine Matriarch. Each model must build, stay within
// the per-model part budget, use only valid meshes, sit at the boss
// position, and differ from every other model in silhouette (bounds)
// and palette (a signature colour present only in its own model). The
// telegraph wind-up pose must move the model relative to the approach
// pose. No em dashes in this file.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/bosses/regional_models_a.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss_models_a assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool hasColor(const Model& m,float r,float g,float b) {
 for(const auto& p:m.parts) if(near(p.r,r) && near(p.g,g) && near(p.b,b)) return true;
 return false;
}
bool boundsDiffer(const Model& a,const Model& b) {
 const auto ba=modelBounds(a), bb=modelBounds(b);
 const float wa=ba.maxX-ba.minX, wb=bb.maxX-bb.minX;
 const float ha=ba.maxY-ba.minY, hb=bb.maxY-bb.minY;
 const float da=ba.maxZ-ba.minZ, db=bb.maxZ-bb.minZ;
 return std::fabs(wa-wb)>0.05f || std::fabs(ha-hb)>0.05f || std::fabs(da-db)>0.05f;
}
void checkModel(const Model& m,const char* name) {
 require(!m.parts.empty(),name);
 require(m.parts.size()<=static_cast<std::size_t>(kRegionalModelAPartBudget),name);
 for(const auto& p:m.parts) require(validMesh(p.mesh),name);
 for(const auto& p:m.parts) {
  require(p.r>=0.f && p.r<=1.f && p.g>=0.f && p.g<=1.f && p.b>=0.f && p.b<=1.f,name);
  require(p.roughness>=0.f && p.roughness<=1.f && p.metalness>=0.f && p.metalness<=1.f,name);
 }
 const auto b=modelBounds(m);
 require(b.maxX>b.minX && b.maxY>b.minY && b.maxZ>b.minZ,name);
 require(b.minY>=-0.001f,name);
}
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
 KettleWarden kettle; kettle.x=1.5f; kettle.z=0.5f;
 CensusHen census; census.x=1.5f; census.z=0.5f;
 Glassbeak glass; glass.x=1.5f; glass.z=0.5f;
 RailConductor rail; rail.x=1.5f; rail.z=0.5f;
 BrineMatriarch brine; brine.x=1.5f; brine.z=0.5f;
 const auto km=buildKettleWardenModel(kettle,0);
 const auto cm=buildCensusHenModel(census,0);
 const auto gm=buildGlassbeakModel(glass,0);
 const auto rm=buildRailConductorModel(rail,0);
 const auto bm=buildBrineMatriarchModel(brine,0);
 // Part counts: Kettle 24, Census 26, Glassbeak 22, Rail 25, Brine 27.
 require(km.parts.size()==24,"the Kettle Warden has 24 parts");
 require(cm.parts.size()==26,"the Census Hen has 26 parts");
 require(gm.parts.size()==22,"the Glassbeak has 22 parts");
 require(rm.parts.size()==25,"the Rail Conductor has 25 parts");
 require(bm.parts.size()==27,"the Brine Matriarch has 27 parts");
 checkModel(km,"kettle");
 checkModel(cm,"census");
 checkModel(gm,"glassbeak");
 checkModel(rm,"rail");
 checkModel(bm,"brine");
 // Models sit at the boss position: bounds centre near (1.5, 0.5).
 for(const auto* m:{&km,&cm,&gm,&rm,&bm}) {
  const auto b=modelBounds(*m);
  require(near((b.minX+b.maxX)/2,1.5f,0.4f),"the model is centred on the boss x"); // 0.4 allows asymmetric side props (lantern, board)
  require(near((b.minZ+b.maxZ)/2,0.5f,0.35f),"the model is centred on the boss z");
  require(near(b.minY,0.f,0.05f),"the model stands on the ground");
 }
 // Distinct silhouettes: every pair differs in width, height, or depth.
 const std::array<const Model*,5> models{{&km,&cm,&gm,&rm,&bm}};
 for(std::size_t i=0;i<models.size();i++) for(std::size_t j=i+1;j<models.size();j++)
  require(boundsDiffer(*models[i],*models[j]),"no two boss models share a silhouette");
 // Spot bounds: Census is tallest and narrowest, Brine is widest, Kettle is wide at boiler height.
 {
  const auto kb=modelBounds(km), cb=modelBounds(cm), bb=modelBounds(bm);
  require(cb.maxY-cb.minY>kb.maxY-kb.minY,"the Census Hen is taller than the Kettle Warden");
  require(cb.maxX-cb.minX<kb.maxX-kb.minX,"the Census Hen is narrower than the Kettle Warden");
  require(bb.maxX-bb.minX>kb.maxX-kb.minX,"the Brine Matriarch is wider than the Kettle Warden");
  require(near(kb.maxY,2.39f,0.15f),"the Kettle Warden hood peaks near 2.4");
  require(near(cb.maxY,3.13f,0.15f),"the Census Hen crest peaks near 3.1");
 }
 // Distinct palettes: each signature colour appears only in its own model.
 require(hasColor(km,0.62f,0.35f,0.18f),"the Kettle Warden carries copper");
 require(!hasColor(cm,0.62f,0.35f,0.18f) && !hasColor(gm,0.62f,0.35f,0.18f) && !hasColor(rm,0.62f,0.35f,0.18f) && !hasColor(bm,0.62f,0.35f,0.18f),"copper is unique to the Kettle Warden");
 require(hasColor(cm,0.15f,0.25f,0.55f),"the Census Hen carries ink blue");
 require(!hasColor(km,0.15f,0.25f,0.55f) && !hasColor(gm,0.15f,0.25f,0.55f) && !hasColor(rm,0.15f,0.25f,0.55f) && !hasColor(bm,0.15f,0.25f,0.55f),"ink blue is unique to the Census Hen");
 require(hasColor(gm,0.65f,0.85f,0.9f),"the Glassbeak carries pale glass cyan");
 require(!hasColor(km,0.65f,0.85f,0.9f) && !hasColor(cm,0.65f,0.85f,0.9f) && !hasColor(rm,0.65f,0.85f,0.9f) && !hasColor(bm,0.65f,0.85f,0.9f),"pale glass cyan is unique to the Glassbeak");
 require(hasColor(rm,0.12f,0.16f,0.45f),"the Rail Conductor carries uniform navy");
 require(!hasColor(km,0.12f,0.16f,0.45f) && !hasColor(cm,0.12f,0.16f,0.45f) && !hasColor(gm,0.12f,0.16f,0.45f) && !hasColor(bm,0.12f,0.16f,0.45f),"uniform navy is unique to the Rail Conductor");
 require(hasColor(bm,0.25f,0.5f,0.45f),"the Brine Matriarch carries brine teal");
 require(!hasColor(km,0.25f,0.5f,0.45f) && !hasColor(cm,0.25f,0.5f,0.45f) && !hasColor(gm,0.25f,0.5f,0.45f) && !hasColor(rm,0.25f,0.5f,0.45f),"brine teal is unique to the Brine Matriarch");
 // Telegraph wind-up: the telegraph pose differs from the approach pose.
 {
  KettleWarden tele=kettle; tele.state=BossState::Telegraph;
  const auto tk=buildKettleWardenModel(tele,0);
  require(modelBounds(tk).maxY>modelBounds(km).maxY,"the Kettle Warden rises on telegraph");
  Glassbeak tg=glass; tg.state=BossState::Telegraph;
  const auto tglass=buildGlassbeakModel(tg,0);
  const auto gb=modelBounds(gm), tb=modelBounds(tglass);
  require(std::fabs((tb.maxX-tb.minX)-(gb.maxX-gb.minX))>0.05f,"the Glassbeak orbit widens on telegraph");
  RailConductor tr=rail; tr.state=BossState::Telegraph;
  const auto trm=buildRailConductorModel(tr,0);
  require(modelBounds(trm).maxY>modelBounds(rm).maxY,"the Rail Conductor lantern rises on telegraph");
 }
 // Deterministic: the same boss and tick build the same model twice.
 {
  const auto again=buildBrineMatriarchModel(brine,0);
  require(again.parts.size()==bm.parts.size(),"the Brine Matriarch rebuild is stable");
  for(std::size_t i=0;i<bm.parts.size();i++)
   require(near(again.parts[i].r,bm.parts[i].r) && near(again.parts[i].g,bm.parts[i].g) && near(again.parts[i].b,bm.parts[i].b),"the Brine Matriarch rebuild keeps its colours");
 }
 // Hit flash (Batch B/A6): full flash brightens every part without
 // changing the part count; over-range input clamps to full flash;
 // the default is no flash.
 {
  const auto plain=buildKettleWardenModel(KettleWarden{},0,0.f);
  const auto full=buildKettleWardenModel(KettleWarden{},0,1.f);
  const auto over=buildKettleWardenModel(KettleWarden{},0,2.f);
  const auto dflt=buildKettleWardenModel(KettleWarden{},0);
  checkFlash(plain,full,over,"kettle flash");
  require(sameColors(plain,dflt),"the default flash is no flash");
  checkFlash(buildCensusHenModel(CensusHen{},0,0.f),buildCensusHenModel(CensusHen{},0,1.f),buildCensusHenModel(CensusHen{},0,2.f),"census flash");
  checkFlash(buildGlassbeakModel(Glassbeak{},0,0.f),buildGlassbeakModel(Glassbeak{},0,1.f),buildGlassbeakModel(Glassbeak{},0,2.f),"glassbeak flash");
  checkFlash(buildRailConductorModel(RailConductor{},0,0.f),buildRailConductorModel(RailConductor{},0,1.f),buildRailConductorModel(RailConductor{},0,2.f),"rail flash");
  checkFlash(buildBrineMatriarchModel(BrineMatriarch{},0,0.f),buildBrineMatriarchModel(BrineMatriarch{},0,1.f),buildBrineMatriarchModel(BrineMatriarch{},0,2.f),"brine flash");
 }
 std::cout<<"boss_models_a_tests passed "<<checks<<" checks\n";
 return 0;
}

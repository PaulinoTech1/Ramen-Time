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
 // Anime Worcester Stage F: the public builders dispatch to sculpted
 // models with the verbatim legacy builders as fallback. Sculpted
 // part identity, verbatim prop geometry, colour/material identity,
 // budgets, validator rejection, and legacy identity.
 {
  using namespace regionalModelsA;
  const auto ka=buildAnimeKettleWardenModel(kettle,0), kl=buildLegacyKettleWardenModel(kettle,0);
  const auto ca=buildAnimeCensusHenModel(census,0), cl=buildLegacyCensusHenModel(census,0);
  const auto ga=buildAnimeGlassbeakModel(glass,0), gl=buildLegacyGlassbeakModel(glass,0);
  const auto ra=buildAnimeRailConductorModel(rail,0), rl=buildLegacyRailConductorModel(rail,0);
  const auto ba=buildAnimeBrineMatriarchModel(brine,0), bl=buildLegacyBrineMatriarchModel(brine,0);
  // Sculpted part identity: lathes, heads, beaks, eyes, plumes.
  require(ka.parts[0].mesh.vertices.size()==288 && ka.parts[4].mesh.vertices.size()==144,"the sculpted Kettle boiler and hood are lathes");
  require(ka.parts[13].mesh.vertices.size()==72 && ka.parts[20].mesh.vertices.size()==72,"the sculpted Kettle feathers and crest are plumes");
  require(ka.parts[16].mesh.vertices.size()==564 && ka.parts[17].mesh.vertices.size()==162 && ka.parts[18].mesh.vertices.size()==90,"the sculpted Kettle head, beak, and eye are shaped");
  require(ca.parts[9].mesh.vertices.size()==240 && ca.parts[12].mesh.vertices.size()==144,"the sculpted Census torso and wings are shaped");
  require(ca.parts[14].mesh.vertices.size()==564 && ca.parts[15].mesh.vertices.size()==162 && ca.parts[25].mesh.vertices.size()==72,"the sculpted Census head, beak, and crest are shaped");
  require(ga.parts[0].mesh.vertices.size()==96 && ga.parts[2].mesh.vertices.size()==180,"the sculpted Glassbeak body and head are faceted lathes");
  require(ga.parts[3].mesh.vertices.size()==162 && ga.parts[6].mesh.vertices.size()==48 && ga.parts[11].mesh.vertices.size()==48,"the sculpted Glassbeak beak and shards are shaped");
  require(ra.parts[2].mesh.vertices.size()==192 && ra.parts[4].mesh.vertices.size()==564,"the sculpted Rail body and head are shaped");
  require(ra.parts[8].mesh.vertices.size()==162 && ra.parts[9].mesh.vertices.size()==90,"the sculpted Rail beak and eye are shaped");
  require(ba.parts[3].mesh.vertices.size()==240 && ba.parts[4].mesh.vertices.size()==180 && ba.parts[5].mesh.vertices.size()==564,"the sculpted Brine body, belly, and head are shaped");
  require(ba.parts[10].mesh.vertices.size()==90 && ba.parts[12].mesh.vertices.size()==162,"the sculpted Brine eye and beak are shaped");
  // Verbatim props: identical vertex geometry between legacy and
  // sculpted builds at the same tick and state.
  auto samePart=[&](const Model& a,const Model& b,std::size_t i) {
   if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
   for(std::size_t v=0;v<a.parts[i].mesh.vertices.size();v++) {
    const auto& va=a.parts[i].mesh.vertices[v], vb=b.parts[i].mesh.vertices[v];
    if(!near(va.x,vb.x) || !near(va.y,vb.y) || !near(va.z,vb.z)) return false;
   }
   return true;
  };
  for(std::size_t i:{1u,2u,3u,5u,6u,7u,8u,9u,10u,11u,12u,21u,22u,23u}) require(samePart(ka,kl,i),"a Kettle prop part is verbatim");
  for(std::size_t i:{0u,1u,2u,3u,4u,5u,6u,7u,8u,10u,11u,18u,19u,20u,21u,22u,23u,24u}) require(samePart(ca,cl,i),"a Census prop part is verbatim");
  for(std::size_t i:{1u,9u,10u,14u,15u,16u,17u,18u,19u,20u,21u}) require(samePart(ga,gl,i),"a Glassbeak prop part is verbatim");
  for(std::size_t i:{0u,1u,3u,5u,6u,7u,11u,12u,13u,14u,15u,16u,17u,18u,19u,20u,21u,22u,23u,24u}) require(samePart(ra,rl,i),"a Rail prop part is verbatim");
  for(std::size_t i:{0u,1u,2u,6u,7u,8u,9u,13u,14u,15u,16u,17u,18u,19u,20u,21u,22u,23u,24u,25u,26u}) require(samePart(ba,bl,i),"a Brine prop part is verbatim");
  // Colour/material identity in every state and flash level.
  auto colorMatch=[&](const Model& a,const Model& b) {
   if(a.parts.size()!=b.parts.size()) return false;
   for(std::size_t i=0;i<a.parts.size();i++) {
    if(!near(a.parts[i].r,b.parts[i].r) || !near(a.parts[i].g,b.parts[i].g) || !near(a.parts[i].b,b.parts[i].b)) return false;
    if(!near(a.parts[i].roughness,b.parts[i].roughness) || !near(a.parts[i].metalness,b.parts[i].metalness) || a.parts[i].textureSlot!=b.parts[i].textureSlot) return false;
   }
   return true;
  };
  for(int st=0;st<2;st++) for(float fl:{0.f,1.f}) {
   KettleWarden kb=kettle; kb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeKettleWardenModel(kb,30,fl),buildLegacyKettleWardenModel(kb,30,fl)),"Kettle colours and materials match legacy");
   CensusHen cb=census; cb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeCensusHenModel(cb,30,fl),buildLegacyCensusHenModel(cb,30,fl)),"Census colours and materials match legacy");
   Glassbeak gb=glass; gb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeGlassbeakModel(gb,30,fl),buildLegacyGlassbeakModel(gb,30,fl)),"Glassbeak colours and materials match legacy");
   RailConductor rb=rail; rb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeRailConductorModel(rb,30,fl),buildLegacyRailConductorModel(rb,30,fl)),"Rail colours and materials match legacy");
   BrineMatriarch bb=brine; bb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeBrineMatriarchModel(bb,30,fl),buildLegacyBrineMatriarchModel(bb,30,fl)),"Brine colours and materials match legacy");
  }
  // Budgets: exact totals, all inside the decided 4000-vertex boss
  // budget, and far under the cached-slot bound.
  auto totalVerts=[&](const Model& m) { std::size_t n=0; for(const auto& p:m.parts) n+=p.mesh.vertices.size(); return n; };
  require(totalVerts(ka)==3054 && totalVerts(ca)==2238 && totalVerts(ga)==1578,"sculpted group A totals are pinned (Kettle, Census, Glassbeak)");
  require(totalVerts(ra)==1986 && totalVerts(ba)==3258,"sculpted group A totals are pinned (Rail, Brine)");
  for(const auto* m:{&ka,&ca,&ga,&ra,&ba}) {
   require(totalVerts(*m)<=4000,"a sculpted group A model fits the 4000-vertex boss budget");
   require(totalVerts(*m)<65536,"a sculpted group A model fits the cached-slot bound");
  }
  // Validators accept the sculpted models in every state and tick.
  for(int st=0;st<2;st++) for(int tk:{0,30,59}) {
   KettleWarden kb=kettle; kb.state=st?BossState::Telegraph:BossState::Approach;
   require(kettleWardenValid(buildAnimeKettleWardenModel(kb,tk)),"the sculpted Kettle validates");
   CensusHen cb=census; cb.state=st?BossState::Telegraph:BossState::Approach;
   require(censusHenValid(buildAnimeCensusHenModel(cb,tk)),"the sculpted Census validates");
   Glassbeak gb=glass; gb.state=st?BossState::Telegraph:BossState::Approach;
   require(glassbeakValid(buildAnimeGlassbeakModel(gb,tk)),"the sculpted Glassbeak validates");
   RailConductor rb=rail; rb.state=st?BossState::Telegraph:BossState::Approach;
   require(railConductorValid(buildAnimeRailConductorModel(rb,tk)),"the sculpted Rail validates");
   BrineMatriarch bb=brine; bb.state=st?BossState::Telegraph:BossState::Approach;
   require(brineMatriarchValid(buildAnimeBrineMatriarchModel(bb,tk)),"the sculpted Brine validates");
  }
  // Validators reject corrupted models: empty, truncated, over
  // count, empty part, NaN vertex, over height, sunk below floor.
  auto corruptTests=[&](const Model& good,auto valid,const char* name) {
   Model empty; require(!valid(empty),name);
   Model cut=good; cut.parts.pop_back(); require(!valid(cut),name);
   Model over=good; over.parts.push_back(good.parts[0]); require(!valid(over),name);
   Model hollow=good; hollow.parts[0].mesh.vertices.clear(); require(!valid(hollow),name);
   Model nanm=good; nanm.parts[0].mesh.vertices[0].x=std::nanf(""); require(!valid(nanm),name);
   Model tall=good; for(auto& p:tall.parts) for(auto& v:p.mesh.vertices) v.y*=2.f; require(!valid(tall),name);
   Model sunk=good; for(auto& p:sunk.parts) for(auto& v:p.mesh.vertices) v.y-=1.f; require(!valid(sunk),name);
  };
  corruptTests(ka,kettleWardenValid,"a corrupted Kettle model is rejected");
  corruptTests(ca,censusHenValid,"a corrupted Census model is rejected");
  corruptTests(ga,glassbeakValid,"a corrupted Glassbeak model is rejected");
  corruptTests(ra,railConductorValid,"a corrupted Rail model is rejected");
  corruptTests(ba,brineMatriarchValid,"a corrupted Brine model is rejected");
  // The dispatcher returns the sculpted builder output exactly.
  require(samePart(buildKettleWardenModel(kettle,0),ka,0) && buildKettleWardenModel(kettle,0).parts.size()==ka.parts.size(),"the Kettle dispatcher returns the sculpted model");
  require(samePart(buildCensusHenModel(census,0),ca,9) && buildCensusHenModel(census,0).parts.size()==ca.parts.size(),"the Census dispatcher returns the sculpted model");
  require(samePart(buildGlassbeakModel(glass,0),ga,0) && buildGlassbeakModel(glass,0).parts.size()==ga.parts.size(),"the Glassbeak dispatcher returns the sculpted model");
  require(samePart(buildRailConductorModel(rail,0),ra,2) && buildRailConductorModel(rail,0).parts.size()==ra.parts.size(),"the Rail dispatcher returns the sculpted model");
  require(samePart(buildBrineMatriarchModel(brine,0),ba,3) && buildBrineMatriarchModel(brine,0).parts.size()==ba.parts.size(),"the Brine dispatcher returns the sculpted model");
  // Wind-up moves the sculpted head groups by the legacy amounts.
  {
   KettleWarden kb=kettle; kb.state=BossState::Telegraph;
   require(near(meshBounds(buildAnimeKettleWardenModel(kb,0).parts[16].mesh).minY-meshBounds(ka.parts[16].mesh).minY,0.15f,0.01f),"the sculpted Kettle head rises 0.15 on telegraph");
   CensusHen cb=census; cb.state=BossState::Telegraph;
   require(near(meshBounds(buildAnimeCensusHenModel(cb,0).parts[14].mesh).minY-meshBounds(ca.parts[14].mesh).minY,0.15f,0.01f),"the sculpted Census head rises 0.15 on telegraph");
   RailConductor rb=rail; rb.state=BossState::Telegraph;
   require(near(meshBounds(buildAnimeRailConductorModel(rb,0).parts[4].mesh).minY-meshBounds(ra.parts[4].mesh).minY,0.20f,0.01f),"the sculpted Rail head rises 0.20 on telegraph");
   BrineMatriarch bb=brine; bb.state=BossState::Telegraph;
   require(near(meshBounds(buildAnimeBrineMatriarchModel(bb,0).parts[5].mesh).minY-meshBounds(ba.parts[5].mesh).minY,0.12f,0.01f),"the sculpted Brine head rises 0.12 on telegraph");
  }
  // Legacy identity: the fallback builders keep their exact totals.
  require(totalVerts(kl)==2064 && totalVerts(cl)==1284 && totalVerts(gl)==1356,"legacy group A totals are pinned (Kettle, Census, Glassbeak)");
  require(totalVerts(rl)==1320 && totalVerts(bl)==2904,"legacy group A totals are pinned (Rail, Brine)");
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

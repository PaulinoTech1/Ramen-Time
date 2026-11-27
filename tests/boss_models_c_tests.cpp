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
 // Anime Worcester Stage F: the public builders dispatch to sculpted
 // models with the verbatim legacy builders as fallback. Sculpted
 // part identity, verbatim prop geometry, colour/material identity,
 // budgets, validator rejection, and legacy identity.
 {
  const auto bea=buildAnimeBellringerModel(bell,0), bel=buildLegacyBellringerModel(bell,0);
  const auto ara=buildAnimeArchivistChickModel(arch,0), arl=buildLegacyArchivistChickModel(arch,0);
  const auto bra=buildAnimeBrothBrokerModel(brok,0), brl=buildLegacyBrothBrokerModel(brok,0);
  const auto laa=buildAnimeLanternFowlModel(lant,0), lal=buildLegacyLanternFowlModel(lant,0);
  const auto cha=buildAnimeChashuEmperorModel(chas,0), chl=buildLegacyChashuEmperorModel(chas,0);
  const auto toa=buildAnimeTonkotsuTitanModel(tonk,0), tol=buildLegacyTonkotsuTitanModel(tonk,0);
  const auto tra=buildAnimeTruffleTyrantModel(truf,0), trl=buildLegacyTruffleTyrantModel(truf,0);
  require(bea.parts[4].mesh.vertices.size()==240 && bea.parts[9].mesh.vertices.size()==144,"the sculpted Bellringer bell and chicken body are lathes");
  require(bea.parts[10].mesh.vertices.size()==528 && bea.parts[11].mesh.vertices.size()==162,"the sculpted Bellringer head and beak are shaped");
  require(ara.parts[0].mesh.vertices.size()==240 && ara.parts[1].mesh.vertices.size()==528,"the sculpted Archivist body and head are shaped");
  require(bra.parts[4].mesh.vertices.size()==240 && bra.parts[5].mesh.vertices.size()==528,"the sculpted Broker body and head are shaped");
  require(laa.parts[0].mesh.vertices.size()==432 && laa.parts[10].mesh.vertices.size()==144,"the sculpted Lantern body and side lanterns are ribbed lathes");
  require(cha.parts[0].mesh.vertices.size()==240 && cha.parts[1].mesh.vertices.size()==240 && cha.parts[2].mesh.vertices.size()==108 && cha.parts[3].mesh.vertices.size()==48,"the sculpted Chashu body, head, snout, and ear are shaped");
  require(toa.parts[2].mesh.vertices.size()==240 && toa.parts[3].mesh.vertices.size()==240 && toa.parts[4].mesh.vertices.size()==108 && toa.parts[5].mesh.vertices.size()==48,"the sculpted Tonkotsu body, head, snout, and ear are shaped");
  require(tra.parts[0].mesh.vertices.size()==240 && tra.parts[1].mesh.vertices.size()==240 && tra.parts[2].mesh.vertices.size()==240 && tra.parts[3].mesh.vertices.size()==108 && tra.parts[4].mesh.vertices.size()==48,"the sculpted Truffle mound, body, head, snout, and ear are shaped");
  auto samePart=[&](const Model& a,const Model& b,std::size_t i) {
   if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
   for(std::size_t v=0;v<a.parts[i].mesh.vertices.size();v++) {
    const auto& va=a.parts[i].mesh.vertices[v], vb=b.parts[i].mesh.vertices[v];
    if(!near(va.x,vb.x) || !near(va.y,vb.y) || !near(va.z,vb.z)) return false;
   }
   return true;
  };
  for(std::size_t i:{0u,1u,2u,3u,5u,6u,7u,8u}) require(samePart(bea,bel,i),"a Bellringer prop part is verbatim");
  // G-D2: the sculpted bell is mounted proud of the tower face.
  // The centroid pins the mount; the ranges pin the reading: the
  // back embeds in the face (mounted, not floating) while the
  // front clears it (visible). The fallback bell stays centred.
  auto partCentroid=[&](const Model& m,std::size_t i) {
   float sx=0.f,sy=0.f,sz=0.f;
   for(const auto& v:m.parts[i].mesh.vertices) { sx+=v.x; sy+=v.y; sz+=v.z; }
   const float n=static_cast<float>(m.parts[i].mesh.vertices.size());
   return std::array<float,3>{sx/n,sy/n,sz/n};
  };
  auto partZRange=[&](const Model& m,std::size_t i) {
   float lo=1e9f,hi=-1e9f;
   for(const auto& v:m.parts[i].mesh.vertices) { if(v.z<lo) lo=v.z; if(v.z>hi) hi=v.z; }
   return std::array<float,2>{lo,hi};
  };
  const auto bellC=partCentroid(bea,4);
  const auto bellZ=partZRange(bea,4);
  require(near(bellC[0],0.f) && near(bellC[1],2.6f) && near(bellC[2],0.75f),"the sculpted bell is centred at z+0.75");
  require(bellZ[0]<0.55f && bellZ[1]>0.55f,"the sculpted bell back embeds in the tower face and its front clears it");
  const auto legacyBellC=partCentroid(bel,4);
  const auto legacyBellZ=partZRange(bel,4);
  require(near(legacyBellC[2],0.f) && legacyBellZ[0]>-0.46f && legacyBellZ[1]<0.46f,"the fallback bell stays centred inside the tower");
  for(std::size_t i:{2u,3u,4u,5u,6u,7u,8u,9u,10u,11u,12u,13u}) require(samePart(ara,arl,i),"an Archivist prop part is verbatim");
  for(std::size_t i:{0u,1u,2u,3u,6u,7u,8u,9u,10u,11u,12u}) require(samePart(bra,brl,i),"a Broker prop part is verbatim");
  for(std::size_t i:{1u,2u,3u,4u,5u,6u,7u,8u,9u}) require(samePart(laa,lal,i),"a Lantern prop part is verbatim");
  for(std::size_t i:{5u,6u,7u,8u,9u,10u,11u,12u,13u,14u,15u,16u,17u,18u,19u,20u}) require(samePart(cha,chl,i),"a Chashu prop part is verbatim");
  for(std::size_t i:{0u,1u,7u,8u,9u,10u,11u,12u,13u,14u,15u}) require(samePart(toa,tol,i),"a Tonkotsu prop part is verbatim");
  for(std::size_t i:{6u,7u,8u,9u,10u,11u,12u,13u}) require(samePart(tra,trl,i),"a Truffle prop part is verbatim");
  auto colorMatch=[&](const Model& a,const Model& b) {
   if(a.parts.size()!=b.parts.size()) return false;
   for(std::size_t i=0;i<a.parts.size();i++) {
    if(!near(a.parts[i].r,b.parts[i].r) || !near(a.parts[i].g,b.parts[i].g) || !near(a.parts[i].b,b.parts[i].b)) return false;
    if(!near(a.parts[i].roughness,b.parts[i].roughness) || !near(a.parts[i].metalness,b.parts[i].metalness) || a.parts[i].textureSlot!=b.parts[i].textureSlot) return false;
   }
   return true;
  };
  for(int st=0;st<3;st++) for(float fl:{0.f,1.f}) {
   const BossState s=st==0?BossState::Approach:(st==1?BossState::Telegraph:BossState::Execute);
   Bellringer bb=bell; bb.state=s;
   require(colorMatch(buildAnimeBellringerModel(bb,30,fl),buildLegacyBellringerModel(bb,30,fl)),"Bellringer colours and materials match legacy");
   ArchivistChick ab=arch; ab.state=s;
   require(colorMatch(buildAnimeArchivistChickModel(ab,30,fl),buildLegacyArchivistChickModel(ab,30,fl)),"Archivist colours and materials match legacy");
   BrothBroker kb=brok; kb.state=s;
   require(colorMatch(buildAnimeBrothBrokerModel(kb,30,fl),buildLegacyBrothBrokerModel(kb,30,fl)),"Broker colours and materials match legacy");
   LanternFowl lf=lant; lf.state=s;
   require(colorMatch(buildAnimeLanternFowlModel(lf,30,fl),buildLegacyLanternFowlModel(lf,30,fl)),"Lantern colours and materials match legacy");
   ChashuEmperor ce=chas; ce.state=s;
   require(colorMatch(buildAnimeChashuEmperorModel(ce,30,fl),buildLegacyChashuEmperorModel(ce,30,fl)),"Chashu colours and materials match legacy");
   TonkotsuTitan tt=tonk; tt.state=s;
   require(colorMatch(buildAnimeTonkotsuTitanModel(tt,30,fl),buildLegacyTonkotsuTitanModel(tt,30,fl)),"Tonkotsu colours and materials match legacy");
   TruffleTyrant ty=truf; ty.state=s;
   require(colorMatch(buildAnimeTruffleTyrantModel(ty,30,fl),buildLegacyTruffleTyrantModel(ty,30,fl)),"Truffle colours and materials match legacy");
  }
  auto totalVerts=[&](const Model& m) { std::size_t n=0; for(const auto& p:m.parts) n+=p.mesh.vertices.size(); return n; };
  require(totalVerts(bea)==2334 && totalVerts(ara)==1308 && totalVerts(bra)==1488 && totalVerts(laa)==2136,"sculpted group C totals are pinned (Bellringer, Archivist, Broker, Lantern)");
  require(totalVerts(cha)==2172 && totalVerts(toa)==1812 && totalVerts(tra)==2304,"sculpted group C totals are pinned (Chashu, Tonkotsu, Truffle)");
  for(const auto* m:{&bea,&ara,&bra,&laa,&cha,&toa,&tra}) {
   require(totalVerts(*m)<=4000,"a sculpted group C model fits the 4000-vertex boss budget");
   require(totalVerts(*m)<65536,"a sculpted group C model fits the cached-slot bound");
   require(totalVerts(*m)/3<=2000,"a sculpted group C model fits the 2000-triangle budget");
  }
  for(int st=0;st<3;st++) for(int tk:{0,30,59}) {
   const BossState s=st==0?BossState::Approach:(st==1?BossState::Telegraph:BossState::Execute);
   Bellringer bb=bell; bb.state=s;
   require(bellringerValid(buildAnimeBellringerModel(bb,tk)),"the sculpted Bellringer validates");
   ArchivistChick ab=arch; ab.state=s;
   require(archivistChickValid(buildAnimeArchivistChickModel(ab,tk)),"the sculpted Archivist validates");
   BrothBroker kb=brok; kb.state=s;
   require(brothBrokerValid(buildAnimeBrothBrokerModel(kb,tk)),"the sculpted Broker validates");
   LanternFowl lf=lant; lf.state=s;
   require(lanternFowlValid(buildAnimeLanternFowlModel(lf,tk)),"the sculpted Lantern validates");
   ChashuEmperor ce=chas; ce.state=s;
   require(chashuEmperorValid(buildAnimeChashuEmperorModel(ce,tk)),"the sculpted Chashu validates");
   TonkotsuTitan tt=tonk; tt.state=s;
   require(tonkotsuTitanValid(buildAnimeTonkotsuTitanModel(tt,tk)),"the sculpted Tonkotsu validates");
   TruffleTyrant ty=truf; ty.state=s;
   require(truffleTyrantValid(buildAnimeTruffleTyrantModel(ty,tk)),"the sculpted Truffle validates");
  }
  auto corruptTests=[&](const Model& good,auto valid,const char* name) {
   Model empty; require(!valid(empty),name);
   Model cut=good; cut.parts.pop_back(); require(!valid(cut),name);
   Model over=good; over.parts.push_back(good.parts[0]); require(!valid(over),name);
   Model hollow=good; hollow.parts[0].mesh.vertices.clear(); require(!valid(hollow),name);
   Model nanm=good; nanm.parts[0].mesh.vertices[0].x=std::nanf(""); require(!valid(nanm),name);
   Model tall=good; for(auto& p:tall.parts) for(auto& v:p.mesh.vertices) v.y*=2.f; require(!valid(tall),name);
   Model sunk=good; for(auto& p:sunk.parts) for(auto& v:p.mesh.vertices) v.y-=1.f; require(!valid(sunk),name);
  };
  corruptTests(bea,bellringerValid,"a corrupted Bellringer model is rejected");
  corruptTests(ara,archivistChickValid,"a corrupted Archivist model is rejected");
  corruptTests(bra,brothBrokerValid,"a corrupted Broker model is rejected");
  corruptTests(laa,lanternFowlValid,"a corrupted Lantern model is rejected");
  corruptTests(cha,chashuEmperorValid,"a corrupted Chashu model is rejected");
  corruptTests(toa,tonkotsuTitanValid,"a corrupted Tonkotsu model is rejected");
  corruptTests(tra,truffleTyrantValid,"a corrupted Truffle model is rejected");
  require(samePart(buildBellringerModel(bell,0),bea,4) && buildBellringerModel(bell,0).parts.size()==bea.parts.size(),"the Bellringer dispatcher returns the sculpted model");
  require(samePart(buildArchivistChickModel(arch,0),ara,0) && buildArchivistChickModel(arch,0).parts.size()==ara.parts.size(),"the Archivist dispatcher returns the sculpted model");
  require(samePart(buildBrothBrokerModel(brok,0),bra,4) && buildBrothBrokerModel(brok,0).parts.size()==bra.parts.size(),"the Broker dispatcher returns the sculpted model");
  require(samePart(buildLanternFowlModel(lant,0),laa,0) && buildLanternFowlModel(lant,0).parts.size()==laa.parts.size(),"the Lantern dispatcher returns the sculpted model");
  require(samePart(buildChashuEmperorModel(chas,0),cha,0) && buildChashuEmperorModel(chas,0).parts.size()==cha.parts.size(),"the Chashu dispatcher returns the sculpted model");
  require(samePart(buildTonkotsuTitanModel(tonk,0),toa,2) && buildTonkotsuTitanModel(tonk,0).parts.size()==toa.parts.size(),"the Tonkotsu dispatcher returns the sculpted model");
  require(samePart(buildTruffleTyrantModel(truf,0),tra,0) && buildTruffleTyrantModel(truf,0).parts.size()==tra.parts.size(),"the Truffle dispatcher returns the sculpted model");
  // The sculpted bell swings and the sculpted eye opens: telegraph
  // behaviour rides the sculpted parts, not just the legacy ones.
  {
   Bellringer t=bell; t.state=BossState::Telegraph;
   require(modelsDiffer(buildAnimeBellringerModel(bell,10),buildAnimeBellringerModel(t,10)),"a telegraphing sculpted Bellringer swings its bell");
   LanternFowl lt=lant; lt.state=BossState::Telegraph;
   require(modelsDiffer(buildAnimeLanternFowlModel(lant,0),buildAnimeLanternFowlModel(lt,0)),"a telegraphing sculpted Lantern Fowl opens its great eye");
  }
  require(totalVerts(bel)==1920 && totalVerts(arl)==1020 && totalVerts(brl)==1200 && totalVerts(lal)==2400,"legacy group C totals are pinned (Bellringer, Archivist, Broker, Lantern)");
  require(totalVerts(chl)==2364 && totalVerts(tol)==1740 && totalVerts(trl)==2496,"legacy group C totals are pinned (Chashu, Tonkotsu, Truffle)");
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

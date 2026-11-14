// Regional boss models, group B: Chalk Comb, Lattice Bantam, Blizzard
// Broody, Orchard Hen, Chimney Rooster. Each model builds, stays
// within the per-model part budget, has a distinct silhouette (bounds)
// and palette from the other four, uses only valid meshes with colours
// and material params in range, sits on the ground, and changes pose
// (but not part count) while telegraphing. The registry linkage is
// checked too: each boss has its arena id from boss_registry.h.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/bosses/regional_models_b.h"
#include "gameplay/boss_registry.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss_models_b assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
struct Stats {
 std::size_t parts{};
 MeshBounds bounds{};
 float bodyR{}, bodyG{}, bodyB{};
 std::size_t distinctColors{};
 std::size_t triangles{};
};
Stats statsOf(const Model& m) {
 Stats s;
 s.parts=m.parts.size();
 s.bounds=modelBounds(m);
 require(!m.parts.empty(),"model has parts");
 s.bodyR=m.parts[0].r; s.bodyG=m.parts[0].g; s.bodyB=m.parts[0].b;
 for(const auto& p:m.parts) {
  require(validMesh(p.mesh),"every part mesh is valid (unit normals, shade and UVs in range)");
  require(p.r>=0.f && p.r<=1.f && p.g>=0.f && p.g<=1.f && p.b>=0.f && p.b<=1.f,"every part colour is in [0,1]");
  require(p.roughness>=0.f && p.roughness<=1.f && p.metalness>=0.f && p.metalness<=1.f,"every part roughness and metalness is in [0,1]");
  require(p.textureSlot==-1,"group B models use flat colours (textureSlot -1)");
  s.triangles+=p.mesh.vertices.size()/3;
  bool seen=false;
  for(const auto& q:m.parts) {
   if(&q==&p) break;
   if(near(q.r,p.r) && near(q.g,p.g) && near(q.b,p.b)) { seen=true; break; }
  }
  if(!seen) ++s.distinctColors;
 }
 require(s.bounds.minY>=-0.001f,"model sits on the ground (minY about 0)");
 require(std::isfinite(s.bounds.minX) && std::isfinite(s.bounds.maxX) && std::isfinite(s.bounds.maxY),"model bounds are finite");
 return s;
}
bool partsDiffer(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return true;
 for(std::size_t i=0;i<a.parts.size();i++) {
  const auto& pa=a.parts[i].mesh.vertices;
  const auto& pb=b.parts[i].mesh.vertices;
  if(pa.size()!=pb.size()) return true;
  for(std::size_t v=0;v<pa.size();v++) {
   if(!near(pa[v].x,pb[v].x) || !near(pa[v].y,pb[v].y) || !near(pa[v].z,pb[v].z)) return true;
  }
 }
 return false;
}
template<typename Boss,typename Builder>
Stats checkBoss(const char* name,Boss boss,Builder build,float expectW,float expectH) {
 boss.x=0; boss.z=-2; boss.height=0;
 boss.state=BossState::Approach;
 const auto m=build(boss,0);
 const auto s=statsOf(m);
 require(s.parts>=12,"model has at least 12 parts (body, head, beak, eyes, crest, wings, tail, legs, signature props)");
 require(s.parts<=static_cast<std::size_t>(kBossModelsBPartBudget),"model stays within the per-model part budget (24)");
 const float w=s.bounds.maxX-s.bounds.minX, h=s.bounds.maxY-s.bounds.minY;
 require(near(w,expectW,0.05f),"model width matches its stated silhouette");
 require(near(h,expectH,0.05f),"model height matches its stated silhouette");
 require(near(s.bounds.minX+s.bounds.maxX,0.f,0.7f),"model is roughly centred on the boss x");
 // Same part count at a later tick; telegraphing changes the pose.
 const auto later=build(boss,30);
 require(later.parts.size()==m.parts.size(),"part count is stable across ticks");
 Boss tele=boss;
 tele.state=BossState::Telegraph;
 const auto tm=build(tele,0);
 require(tm.parts.size()==m.parts.size(),"part count is stable while telegraphing");
 require(partsDiffer(m,tm),"the telegraph wind-up changes the pose");
 (void)name;
 return s;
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
 // --- Registry linkage: the five group B bosses and their arenas ---
 {
  const auto* chalk=bossDef(BossId::ChalkComb);
  const auto* lattice=bossDef(BossId::LatticeBantam);
  const auto* blizzard=bossDef(BossId::BlizzardBroody);
  const auto* orchard=bossDef(BossId::OrchardHen);
  const auto* chimney=bossDef(BossId::ChimneyRooster);
  require(chalk && lattice && blizzard && orchard && chimney,"all five group B bosses are in the registry");
  require(std::string(chalk->arenaId)=="clark_geometry_hall","Chalk Comb arena is clark_geometry_hall");
  require(std::string(lattice->arenaId)=="wpi_machine_shop","Lattice Bantam arena is wpi_machine_shop");
  require(std::string(blizzard->arenaId)=="elm_park_snowfield","Blizzard Broody arena is elm_park_snowfield");
  require(std::string(orchard->arenaId)=="green_hill_orchard","Orchard Hen arena is green_hill_orchard");
  require(std::string(chimney->arenaId)=="vernon_hill_chimneyworks","Chimney Rooster arena is vernon_hill_chimneyworks");
 }
 // --- Each model builds within budget with its stated silhouette ---
 const auto chalk=checkBoss("chalk",ChalkComb{},[](const ChalkComb& b,int t){ return buildChalkCombModel(b,t); },2.05f,2.77f);
 const auto lattice=checkBoss("lattice",LatticeBantam{},[](const LatticeBantam& b,int t){ return buildLatticeBantamModel(b,t); },2.02f,2.01f);
 const auto blizzard=checkBoss("blizzard",BlizzardBroody{},[](const BlizzardBroody& b,int t){ return buildBlizzardBroodyModel(b,t); },2.09f,3.10f);
 const auto orchard=checkBoss("orchard",OrchardHen{},[](const OrchardHen& b,int t){ return buildOrchardHenModel(b,t); },1.80f,2.38f);
 const auto chimney=checkBoss("chimney",ChimneyRooster{},[](const ChimneyRooster& b,int t){ return buildChimneyRoosterModel(b,t); },1.72f,3.95f);
 // --- Exact part counts (budget 24) ---
 require(chalk.parts==21,"Chalk Comb has 21 parts");
 require(lattice.parts==23,"Lattice Bantam has 23 parts");
 require(blizzard.parts==19,"Blizzard Broody has 19 parts");
 require(orchard.parts==20,"Orchard Hen has 20 parts");
 require(chimney.parts==22,"Chimney Rooster has 22 parts");
 // --- Palettes are rich per model ---
 require(chalk.distinctColors>=5,"Chalk Comb uses at least 5 distinct colours");
 require(lattice.distinctColors>=3,"Lattice Bantam uses at least 3 distinct colours");
 require(blizzard.distinctColors>=4,"Blizzard Broody uses at least 4 distinct colours");
 require(orchard.distinctColors>=6,"Orchard Hen uses at least 6 distinct colours");
 require(chimney.distinctColors>=5,"Chimney Rooster uses at least 5 distinct colours");
 // --- Body colours are exact (parts[0] is the body in every builder) ---
 require(near(chalk.bodyR,0.15f) && near(chalk.bodyG,0.25f) && near(chalk.bodyB,0.45f),"Chalk Comb body is chalkboard blue");
 require(near(lattice.bodyR,0.55f) && near(lattice.bodyG,0.58f) && near(lattice.bodyB,0.60f),"Lattice Bantam body is steel gray");
 require(near(blizzard.bodyR,0.94f) && near(blizzard.bodyG,0.97f) && near(blizzard.bodyB,1.f),"Blizzard Broody body is white");
 require(near(orchard.bodyR,0.62f) && near(orchard.bodyG,0.38f) && near(orchard.bodyB,0.18f),"Orchard Hen body is warm brown");
 require(near(chimney.bodyR,0.18f) && near(chimney.bodyG,0.16f) && near(chimney.bodyB,0.15f),"Chimney Rooster body is soot black");
 // --- No two models share a silhouette or a body colour ---
 const Stats all[5]={chalk,lattice,blizzard,orchard,chimney};
 for(int i=0;i<5;i++) for(int j=i+1;j<5;j++) {
  const float wi=all[i].bounds.maxX-all[i].bounds.minX;
  const float wj=all[j].bounds.maxX-all[j].bounds.minX;
  const float hi=all[i].bounds.maxY-all[i].bounds.minY;
  const float hj=all[j].bounds.maxY-all[j].bounds.minY;
  const float dw=std::fabs(wi-wj), dh=std::fabs(hi-hj);
  require(dw>=0.15f || dh>=0.15f,"no two group B models share a silhouette (width or height differs by at least 0.15)");
  const float dr=all[i].bodyR-all[j].bodyR, dg=all[i].bodyG-all[j].bodyG, db=all[i].bodyB-all[j].bodyB;
  require(std::sqrt(dr*dr+dg*dg+db*db)>=0.15f,"no two group B models share a body colour");
 }
 // --- Signature props are present (checked by colour) ---
 {
  const auto m=buildChalkCombModel(ChalkComb{},0);
  bool ruler=false, frame=false;
  for(const auto& p:m.parts) {
   if(near(p.r,0.95f) && near(p.g,0.8f) && near(p.b,0.15f)) ruler=true;
   if(near(p.r,0.95f) && near(p.g,0.95f) && near(p.b,0.92f)) frame=true;
  }
  require(ruler && frame,"Chalk Comb carries the yellow straightedge and white chalk");
  const auto lm=buildLatticeBantamModel(LatticeBantam{},0);
  bool brass=false, darkSteel=false;
  for(const auto& p:lm.parts) {
   if(near(p.r,0.85f) && near(p.g,0.65f) && near(p.b,0.2f)) brass=true;
   if(near(p.r,0.2f) && near(p.g,0.22f) && near(p.b,0.24f)) darkSteel=true;
  }
  require(brass && darkSteel,"Lattice Bantam carries brass rivets and a dark steel frame");
  const auto bm=buildBlizzardBroodyModel(BlizzardBroody{},0);
  bool ice=false;
  for(const auto& p:bm.parts) if(near(p.r,0.65f) && near(p.g,0.85f) && near(p.b,1.f)) ice=true;
  require(ice,"Blizzard Broody carries ice blue crystals");
  const auto om=buildOrchardHenModel(OrchardHen{},0);
  bool apple=false, leaf=false;
  for(const auto& p:om.parts) {
   if(near(p.r,0.85f) && near(p.g,0.15f) && near(p.b,0.1f)) apple=true;
   if(near(p.r,0.3f) && near(p.g,0.55f) && near(p.b,0.25f)) leaf=true;
  }
  require(apple && leaf,"Orchard Hen carries a red apple and leaf green");
  const auto cm=buildChimneyRoosterModel(ChimneyRooster{},0);
  bool brick=false, ember=false;
  for(const auto& p:cm.parts) {
   if(near(p.r,0.55f) && near(p.g,0.22f) && near(p.b,0.16f)) brick=true;
   if(near(p.r,1.f) && near(p.g,0.5f) && near(p.b,0.1f)) ember=true;
  }
  require(brick && ember,"Chimney Rooster carries the brick stack and ember glow");
 }
 // Anime Worcester Stage F: the public builders dispatch to sculpted
 // models with the verbatim legacy builders as fallback. Sculpted
 // part identity, verbatim prop geometry, colour/material identity,
 // budgets, validator rejection, and legacy identity.
 {
  using namespace modelsBDetail;
  const auto cha=buildAnimeChalkCombModel(ChalkComb{},0), chl=buildLegacyChalkCombModel(ChalkComb{},0);
  const auto laa=buildAnimeLatticeBantamModel(LatticeBantam{},0), lal=buildLegacyLatticeBantamModel(LatticeBantam{},0);
  const auto bla=buildAnimeBlizzardBroodyModel(BlizzardBroody{},0), bll=buildLegacyBlizzardBroodyModel(BlizzardBroody{},0);
  const auto ora=buildAnimeOrchardHenModel(OrchardHen{},0), orl=buildLegacyOrchardHenModel(OrchardHen{},0);
  const auto cha2=buildAnimeChimneyRoosterModel(ChimneyRooster{},0), chl2=buildLegacyChimneyRoosterModel(ChimneyRooster{},0);
  require(cha.parts[0].mesh.vertices.size()==240 && cha.parts[1].mesh.vertices.size()==564,"the sculpted Chalk body and head are shaped");
  require(cha.parts[2].mesh.vertices.size()==162 && cha.parts[3].mesh.vertices.size()==90 && cha.parts[16].mesh.vertices.size()==144 && cha.parts[19].mesh.vertices.size()==144,"the sculpted Chalk beak, eye, tail, and wing are shaped");
  require(laa.parts[1].mesh.vertices.size()==144 && laa.parts[2].mesh.vertices.size()==162 && laa.parts[3].mesh.vertices.size()==90,"the sculpted Lattice head, beak, and eye are shaped");
  require(bla.parts[0].mesh.vertices.size()==240 && bla.parts[1].mesh.vertices.size()==108 && bla.parts[2].mesh.vertices.size()==564,"the sculpted Blizzard body, neck, and head are shaped");
  require(bla.parts[3].mesh.vertices.size()==162 && bla.parts[6].mesh.vertices.size()==72 && bla.parts[7].mesh.vertices.size()==48 && bla.parts[11].mesh.vertices.size()==144,"the sculpted Blizzard beak, crown, crystal, and wing are shaped");
  require(ora.parts[0].mesh.vertices.size()==240 && ora.parts[1].mesh.vertices.size()==564,"the sculpted Orchard body and head are shaped");
  require(ora.parts[2].mesh.vertices.size()==162 && ora.parts[5].mesh.vertices.size()==72 && ora.parts[6].mesh.vertices.size()==72 && ora.parts[16].mesh.vertices.size()==144,"the sculpted Orchard beak, comb, tail, and wing are shaped");
  require(cha2.parts[0].mesh.vertices.size()==240 && cha2.parts[1].mesh.vertices.size()==564,"the sculpted Chimney body and head are shaped");
  require(cha2.parts[2].mesh.vertices.size()==162 && cha2.parts[5].mesh.vertices.size()==72 && cha2.parts[12].mesh.vertices.size()==72 && cha2.parts[18].mesh.vertices.size()==144,"the sculpted Chimney beak, comb, tail, and wing are shaped");
  auto samePart=[&](const Model& a,const Model& b,std::size_t i) {
   if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
   for(std::size_t v=0;v<a.parts[i].mesh.vertices.size();v++) {
    const auto& va=a.parts[i].mesh.vertices[v], vb=b.parts[i].mesh.vertices[v];
    if(!near(va.x,vb.x) || !near(va.y,vb.y) || !near(va.z,vb.z)) return false;
   }
   return true;
  };
  for(std::size_t i:{5u,6u,7u,8u,9u,10u,11u,12u,13u,14u,15u,17u,18u}) require(samePart(cha,chl,i),"a Chalk prop part is verbatim");
  for(std::size_t i:{0u,5u,6u,7u,8u,9u,10u,11u,12u,13u,14u,15u,16u,17u,18u,19u,20u,21u,22u}) require(samePart(laa,lal,i),"a Lattice prop part is verbatim");
  for(std::size_t i:{10u,13u,14u,15u,17u,18u}) require(samePart(bla,bll,i),"a Blizzard prop part is verbatim");
  for(std::size_t i:{9u,10u,11u,12u,13u,14u,15u,18u,19u}) require(samePart(ora,orl,i),"an Orchard prop part is verbatim");
  for(std::size_t i:{6u,7u,8u,9u,10u,11u,15u,16u,17u,20u,21u}) require(samePart(cha2,chl2,i),"a Chimney prop part is verbatim");
  auto colorMatch=[&](const Model& a,const Model& b) {
   if(a.parts.size()!=b.parts.size()) return false;
   for(std::size_t i=0;i<a.parts.size();i++) {
    if(!near(a.parts[i].r,b.parts[i].r) || !near(a.parts[i].g,b.parts[i].g) || !near(a.parts[i].b,b.parts[i].b)) return false;
    if(!near(a.parts[i].roughness,b.parts[i].roughness) || !near(a.parts[i].metalness,b.parts[i].metalness) || a.parts[i].textureSlot!=b.parts[i].textureSlot) return false;
   }
   return true;
  };
  for(int st=0;st<2;st++) for(float fl:{0.f,1.f}) {
   ChalkComb cb; cb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeChalkCombModel(cb,30,fl),buildLegacyChalkCombModel(cb,30,fl)),"Chalk colours and materials match legacy");
   LatticeBantam lb; lb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeLatticeBantamModel(lb,30,fl),buildLegacyLatticeBantamModel(lb,30,fl)),"Lattice colours and materials match legacy");
   BlizzardBroody bb; bb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeBlizzardBroodyModel(bb,30,fl),buildLegacyBlizzardBroodyModel(bb,30,fl)),"Blizzard colours and materials match legacy");
   OrchardHen ob; ob.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeOrchardHenModel(ob,30,fl),buildLegacyOrchardHenModel(ob,30,fl)),"Orchard colours and materials match legacy");
   ChimneyRooster rb; rb.state=st?BossState::Telegraph:BossState::Approach;
   require(colorMatch(buildAnimeChimneyRoosterModel(rb,30,fl),buildLegacyChimneyRoosterModel(rb,30,fl)),"Chimney colours and materials match legacy");
  }
  auto totalVerts=[&](const Model& m) { std::size_t n=0; for(const auto& p:m.parts) n+=p.mesh.vertices.size(); return n; };
  require(totalVerts(cha)==2046 && totalVerts(laa)==1674 && totalVerts(bla)==2550,"sculpted group B totals are pinned (Chalk, Lattice, Blizzard)");
  require(totalVerts(ora)==2370 && totalVerts(cha2)==2334,"sculpted group B totals are pinned (Orchard, Chimney)");
  for(const auto* m:{&cha,&laa,&bla,&ora,&cha2}) {
   require(totalVerts(*m)<=4000,"a sculpted group B model fits the 4000-vertex boss budget");
   require(totalVerts(*m)<65536,"a sculpted group B model fits the cached-slot bound");
  }
  for(int st=0;st<2;st++) for(int tk:{0,30,59}) {
   ChalkComb cb; cb.state=st?BossState::Telegraph:BossState::Approach;
   require(chalkCombValid(buildAnimeChalkCombModel(cb,tk)),"the sculpted Chalk validates");
   LatticeBantam lb; lb.state=st?BossState::Telegraph:BossState::Approach;
   require(latticeBantamValid(buildAnimeLatticeBantamModel(lb,tk)),"the sculpted Lattice validates");
   BlizzardBroody bb; bb.state=st?BossState::Telegraph:BossState::Approach;
   require(blizzardBroodyValid(buildAnimeBlizzardBroodyModel(bb,tk)),"the sculpted Blizzard validates");
   OrchardHen ob; ob.state=st?BossState::Telegraph:BossState::Approach;
   require(orchardHenValid(buildAnimeOrchardHenModel(ob,tk)),"the sculpted Orchard validates");
   ChimneyRooster rb; rb.state=st?BossState::Telegraph:BossState::Approach;
   require(chimneyRoosterValid(buildAnimeChimneyRoosterModel(rb,tk)),"the sculpted Chimney validates");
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
  corruptTests(cha,chalkCombValid,"a corrupted Chalk model is rejected");
  corruptTests(laa,latticeBantamValid,"a corrupted Lattice model is rejected");
  corruptTests(bla,blizzardBroodyValid,"a corrupted Blizzard model is rejected");
  corruptTests(ora,orchardHenValid,"a corrupted Orchard model is rejected");
  corruptTests(cha2,chimneyRoosterValid,"a corrupted Chimney model is rejected");
  require(samePart(buildChalkCombModel(ChalkComb{},0),cha,0) && buildChalkCombModel(ChalkComb{},0).parts.size()==cha.parts.size(),"the Chalk dispatcher returns the sculpted model");
  require(samePart(buildLatticeBantamModel(LatticeBantam{},0),laa,1) && buildLatticeBantamModel(LatticeBantam{},0).parts.size()==laa.parts.size(),"the Lattice dispatcher returns the sculpted model");
  require(samePart(buildBlizzardBroodyModel(BlizzardBroody{},0),bla,0) && buildBlizzardBroodyModel(BlizzardBroody{},0).parts.size()==bla.parts.size(),"the Blizzard dispatcher returns the sculpted model");
  require(samePart(buildOrchardHenModel(OrchardHen{},0),ora,0) && buildOrchardHenModel(OrchardHen{},0).parts.size()==ora.parts.size(),"the Orchard dispatcher returns the sculpted model");
  require(samePart(buildChimneyRoosterModel(ChimneyRooster{},0),cha2,0) && buildChimneyRoosterModel(ChimneyRooster{},0).parts.size()==cha2.parts.size(),"the Chimney dispatcher returns the sculpted model");
  // Wind-up lifts the sculpted wings by the legacy 0.3.
  {
   ChalkComb cb; cb.state=BossState::Telegraph;
   require(near(modelBounds(buildAnimeChalkCombModel(cb,0)).maxY,modelBounds(cha).maxY,0.01f),"the Chalk height is unchanged on telegraph (sticks still top)");
   require(partsDiffer(cha,buildAnimeChalkCombModel(cb,0)),"the sculpted Chalk pose changes on telegraph");
   BlizzardBroody bb; bb.state=BossState::Telegraph;
   require(partsDiffer(bla,buildAnimeBlizzardBroodyModel(bb,0)),"the sculpted Blizzard pose changes on telegraph");
   OrchardHen ob; ob.state=BossState::Telegraph;
   require(partsDiffer(ora,buildAnimeOrchardHenModel(ob,0)),"the sculpted Orchard pose changes on telegraph");
   ChimneyRooster rb; rb.state=BossState::Telegraph;
   require(partsDiffer(cha2,buildAnimeChimneyRoosterModel(rb,0)),"the sculpted Chimney pose changes on telegraph");
  }
  // The Chimney ember tips sit on the sculpted tail plumes: each tip
  // centre is inside its plume's x/z bounds at the tip height.
  {
   for(int i=0;i<3;i++) {
    float tx=0, ty=0, tz=0;
    { const auto eb=meshBounds(cha2.parts[15+i].mesh); tx=(eb.minX+eb.maxX)/2; ty=(eb.minY+eb.maxY)/2; tz=(eb.minZ+eb.maxZ)/2; }
    const auto pb=meshBounds(cha2.parts[12+i].mesh);
    require(tx>=pb.minX && tx<=pb.maxX && tz>=pb.minZ && tz<=pb.maxZ && ty>=pb.minY && ty<=pb.maxY,"a Chimney ember tip sits on its tail plume");
   }
  }
  require(totalVerts(chl)==1044 && totalVerts(lal)==1332 && totalVerts(bll)==2016,"legacy group B totals are pinned (Chalk, Lattice, Blizzard)");
  require(totalVerts(orl)==1848 && totalVerts(chl2)==1812,"legacy group B totals are pinned (Orchard, Chimney)");
 }
 // Hit flash (Batch B/A6): full flash brightens every part without
 // changing the part count; over-range input clamps to full flash;
 // the default is no flash.
 {
  const auto plain=buildChalkCombModel(ChalkComb{},0,0.f);
  const auto full=buildChalkCombModel(ChalkComb{},0,1.f);
  const auto over=buildChalkCombModel(ChalkComb{},0,2.f);
  const auto dflt=buildChalkCombModel(ChalkComb{},0);
  checkFlash(plain,full,over,"chalk flash");
  require(sameColors(plain,dflt),"the default flash is no flash");
  checkFlash(buildLatticeBantamModel(LatticeBantam{},0,0.f),buildLatticeBantamModel(LatticeBantam{},0,1.f),buildLatticeBantamModel(LatticeBantam{},0,2.f),"lattice flash");
  checkFlash(buildBlizzardBroodyModel(BlizzardBroody{},0,0.f),buildBlizzardBroodyModel(BlizzardBroody{},0,1.f),buildBlizzardBroodyModel(BlizzardBroody{},0,2.f),"blizzard flash");
  checkFlash(buildOrchardHenModel(OrchardHen{},0,0.f),buildOrchardHenModel(OrchardHen{},0,1.f),buildOrchardHenModel(OrchardHen{},0,2.f),"orchard flash");
  checkFlash(buildChimneyRoosterModel(ChimneyRooster{},0,0.f),buildChimneyRoosterModel(ChimneyRooster{},0,1.f),buildChimneyRoosterModel(ChimneyRooster{},0,2.f),"chimney flash");
 }
 std::cout<<"boss_models_b_tests: "<<checks<<" checks passed\n";
 return 0;
}

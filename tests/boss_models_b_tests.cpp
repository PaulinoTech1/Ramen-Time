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

// Forge boss visuals: every registry boss resolves to a Forge asset,
// poses validly in idle and attack states at the export's vertex count,
// and fails closed (false, out untouched) for unknown id/variant pairs.
#include "gameplay/forge_boss_models.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
namespace {
void require(bool ok,const char* what) { if(!ok) { std::printf("FAIL: %s\n",what); std::exit(1); } }
std::size_t totalVerts(const ramen::Model& m) { std::size_t n=0; for(const auto& p:m.parts) n+=p.mesh.vertices.size(); return n; }
struct Case { ramen::BossId id; int variant; std::size_t verts; int clips; };
const Case kCases[25]={
 {ramen::BossId::KettleWarden,0,9468,4},{ramen::BossId::CensusHen,0,6684,4},
 {ramen::BossId::Glassbeak,0,7296,4},{ramen::BossId::RailConductor,0,9276,4},
 {ramen::BossId::BrineMatriarch,0,8100,4},{ramen::BossId::ChalkComb,0,6864,4},
 {ramen::BossId::LatticeBantam,0,8592,4},{ramen::BossId::BlizzardBroody,0,7932,4},
 {ramen::BossId::OrchardHen,0,9126,4},{ramen::BossId::ChimneyRooster,0,9024,4},
 {ramen::BossId::Bellringer,0,8280,4},{ramen::BossId::ArchivistChick,0,6744,4},
 {ramen::BossId::BrothBroker,0,8328,4},{ramen::BossId::LanternFowl,0,10260,4},
 {ramen::BossId::GoldenChicken,1,8568,5},{ramen::BossId::GoldenChicken,2,8532,6},
 {ramen::BossId::GoldenChicken,3,8088,5},
 {ramen::BossId::ChashuEmperor,0,7428,4},{ramen::BossId::TonkotsuTitan,0,8652,4},
 {ramen::BossId::TruffleTyrant,0,9444,4},
 {ramen::BossId::SusanoChicken,1,7311,5},{ramen::BossId::SusanoChicken,2,8343,5},
 {ramen::BossId::SusanoChicken,3,7143,5},{ramen::BossId::SusanoChicken,4,6687,5},
 {ramen::BossId::SusanoChicken,5,7527,5},
};
} // namespace
int main() {
 using namespace ramen;
 int checks=0;
 for(const auto& c:kCases) {
  require(forgeBossAssetIndex(c.id,c.variant)>=0,"asset resolves"); checks++;
  require(forgeBossClipCount(c.id,c.variant)==c.clips,"clip count pinned"); checks++;
  for(const BossState state:{BossState::Approach,BossState::Telegraph,BossState::Execute,BossState::Recovery}) {
   Model m;
   require(forgeBossModel(c.id,c.variant,0,state,37,0.f,1.f,0.f,-2.f,m),"model builds"); checks++;
   require(totalVerts(m)==c.verts,"vertex count pinned"); checks++;
   for(const auto& p:m.parts) { require(validMesh(p.mesh),"every part valid"); checks++; }
   const MeshBounds b=modelBounds(m);
   require(b.minY>=-0.05f && b.maxY>b.minY,"bounds sane"); checks++;
  }
  Model hurt;
  require(forgeBossModel(c.id,c.variant,0,BossState::Approach,37,1.f,0.f,0.f,0.f,hurt),"hurt flash builds"); checks++;
 }
 Model untouched;
 require(!forgeBossModel(BossId::Count,0,0,BossState::Approach,0,0.f,0.f,0.f,0.f,untouched),"unknown id fails closed"); checks++;
 require(untouched.parts.empty(),"out untouched on failure"); checks++;
 require(!forgeBossModel(BossId::GoldenChicken,4,0,BossState::Approach,0,0.f,0.f,0.f,0.f,untouched),"bad variant fails closed"); checks++;
 require(!forgeBossModel(BossId::KettleWarden,0,0,BossState::Approach,0,0.f,std::numeric_limits<float>::quiet_NaN(),0.f,0.f,untouched),"non-finite placement fails closed"); checks++;
 std::printf("forge_boss_models: 25 assets, %d checks passed\n",checks);
 return 0;
}

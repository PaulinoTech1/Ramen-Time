// Renderer R5 (forgemorph) contract, host side: the GPU keyframe playback
// draws exactly the CPU Forge pose. For every one of the 25 assets and every
// clip, at loop wraps, clamps and between-keyframe weights, the morph data
// (gameplay/forge_morph.h + the *_tu.cpp glue tables) packed for the GPU and
// blended with the shader's math reproduces the generated pose function
// vertex for vertex, and forgeBossFrame reproduces forgeBossModel (clip
// choice, placement, hit flash) for the same boss state. Also bounds the
// resident GPU memory per asset. The GL half lives in forge_morph_gpu_tests.
#include "gameplay/forge_boss_models.h"
#include "gameplay/forge_morph.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>
namespace {
int checks=0;
void require(bool ok,const char* what) { ++checks; if(!ok) { std::printf("FAIL: %s\n",what); std::exit(1); } }
std::size_t totalVerts(const ramen::Model& m) { std::size_t n=0; for(const auto& p:m.parts) n+=p.mesh.vertices.size(); return n; }
struct Case { ramen::BossId id; int variant; };
const Case kCases[25]={
 {ramen::BossId::KettleWarden,0},{ramen::BossId::CensusHen,0},{ramen::BossId::Glassbeak,0},{ramen::BossId::RailConductor,0},
 {ramen::BossId::BrineMatriarch,0},{ramen::BossId::ChalkComb,0},{ramen::BossId::LatticeBantam,0},{ramen::BossId::BlizzardBroody,0},
 {ramen::BossId::OrchardHen,0},{ramen::BossId::ChimneyRooster,0},{ramen::BossId::Bellringer,0},{ramen::BossId::ArchivistChick,0},
 {ramen::BossId::BrothBroker,0},{ramen::BossId::LanternFowl,0},
 {ramen::BossId::GoldenChicken,1},{ramen::BossId::GoldenChicken,2},{ramen::BossId::GoldenChicken,3},
 {ramen::BossId::ChashuEmperor,0},{ramen::BossId::TonkotsuTitan,0},{ramen::BossId::TruffleTyrant,0},
 {ramen::BossId::SusanoChicken,1},{ramen::BossId::SusanoChicken,2},{ramen::BossId::SusanoChicken,3},{ramen::BossId::SusanoChicken,4},{ramen::BossId::SusanoChicken,5},
};
// Blends keyframes fa/fb for every engine vertex and compares with `ref`
// (the CPU model): positions (plus placement), normals, uv, shade, and
// the part colour/material (plus hit flash). Returns the largest error.
double compare(const ramen::ForgeMorphAsset& a,int fa,int fb,float w,float ox,float oy,float oz,float flash,const ramen::Model& ref) {
 std::vector<ramen::ForgeMorphKeyVertex> ka(a.engineVertices),kb(a.engineVertices);
 ramen::forgeMorphPackKeyframe(a,fa,ka.data()); ramen::forgeMorphPackKeyframe(a,fb,kb.data());
 require(ref.parts.size()==static_cast<std::size_t>(a.partCount),"part count matches the CPU pose");
 double worst=0; std::size_t at=0;
 for(int pi=0;pi<a.partCount;pi++) {
  const auto& part=ref.parts[static_cast<std::size_t>(pi)];
  const auto& mp=a.parts[pi];
  require(part.mesh.vertices.size()==mp.count,"part vertex count matches the CPU pose");
  const float fr=std::min(1.f,mp.r+flash*(1.f-mp.r)*.8f), fg=std::min(1.f,mp.g+flash*(1.f-mp.g)*.8f), fbl=std::min(1.f,mp.b+flash*(1.f-mp.b)*.8f);
  require(part.r==fr&&part.g==fg&&part.b==fbl,"part colour (with hit flash) matches the CPU pose");
  require(part.roughness==mp.roughness&&part.metalness==mp.metalness&&part.textureSlot==mp.textureSlot,"part material matches the CPU pose");
  for(std::size_t i=0;i<mp.count;i++,at++) {
   float p[3],n[3]; ramen::forgeMorphBlend(a,ka[at],kb[at],w,p,n);
   const auto& v=part.mesh.vertices[i];
   const double e=std::max({std::fabs(double(p[0]+ox)-v.x),std::fabs(double(p[1]+oy)-v.y),std::fabs(double(p[2]+oz)-v.z),
                           std::fabs(double(n[0])-v.nx),std::fabs(double(n[1])-v.ny),std::fabs(double(n[2])-v.nz)});
   worst=std::max(worst,e);
   const int u=mp.idx[i];
   require(v.u==a.uv[u*2]&&v.v==a.uv[u*2+1],"uv is frame independent and matches");
   require(v.shade==static_cast<float>(a.shade[u])/255.f,"shade is frame independent and matches");
  }
 }
 require(at==a.engineVertices,"engine vertex count is the sum of the parts");
 return worst;
}
} // namespace
int main() {
 using namespace ramen;
 double worstPose=0,worstBoss=0; std::size_t maxResident=0;
 for(int ai=0;ai<25;ai++) {
  const ForgeMorphAsset* a=forgeMorphAsset(ai);
  require(a!=nullptr,"every Forge asset has morph data");
  require(forgeBossAssetIndex(kCases[ai].id,kCases[ai].variant)==ai,"case table follows the asset order");
  require(a->clipCount==forgeBossClipCount(kCases[ai].id,kCases[ai].variant),"morph clips are the asset's clips");
  require(a->frames>0&&a->unique>0&&a->partCount>0,"morph data is populated");
  Model base0; require(forgeAssetPose(ai,0,0.f,base0),"asset poses");
  require(totalVerts(base0)==a->engineVertices,"engine vertices match the pose");
  // The base buffer model: frame-independent attributes and keyframe-0 geometry.
  const Model baseModel=forgeMorphBaseModel(*a);
  require(totalVerts(baseModel)==a->engineVertices,"base model covers every engine vertex");
  // Resident budget: every keyframe resident at 12 B per vertex, plus the base.
  const std::size_t resident=static_cast<std::size_t>(a->frames)*a->engineVertices*kForgeMorphKeyStride;
  maxResident=std::max(maxResident,resident);
  require(resident<=13u*1024u*1024u,"all keyframes of one asset fit in 13 MiB");
  // Every clip, at weights on and between keyframes, across loop wraps,
  // one-shot clamps and negative time.
  for(int clip=0;clip<a->clipCount;clip++) {
   const float d=a->clips[clip].duration;
   const float times[]={0.f,1.f/60.f,.137f,d*.25f,d*.5f+1.f/120.f,d*.999f,d,d+1.f/60.f,d*2.3f,-.4f,17.f};
   for(float t:times) {
    int fa=0,fb=0; float w=0.f; forgeMorphKeyframes(*a,clip,t,fa,fb,w);
    require(fa>=0&&fa<a->frames&&fb>=0&&fb<a->frames&&w>=0.f&&w<1.f,"keyframes and weight are in range");
    Model ref; require(forgeAssetPose(ai,clip,t,ref),"asset poses the clip");
    worstPose=std::max(worstPose,compare(*a,fa,fb,w,0,0,0,0,ref));
   }
  }
  // forgeBossFrame against forgeBossModel: idle and every attack's
  // telegraph/execute, several ticks, placement and hit flash.
  const BossState states[]={BossState::Approach,BossState::Telegraph,BossState::Execute,BossState::Recovery};
  for(BossState st:states) for(int attack=0;attack<3;attack++) for(int ticks:{0,7,61,149,600}) for(float flash:{0.f,.35f,1.f,7.f,std::numeric_limits<float>::quiet_NaN()}) {
   Model cpu; ForgeBossFrame f;
   const bool okCpu=forgeBossModel(kCases[ai].id,kCases[ai].variant,attack,st,ticks,flash,1.25f,.1f,-2.5f,cpu);
   const bool okGpu=forgeBossFrame(kCases[ai].id,kCases[ai].variant,attack,st,ticks,flash,1.25f,.1f,-2.5f,f);
   require(okCpu==okGpu,"morph and CPU paths accept the same boss states");
   if(!okCpu) continue;
   require(f.asset==ai&&f.data==a,"frame names the asset");
   require(f.x==1.25f&&f.y==.1f&&f.z==-2.5f,"frame carries the placement");
   require(f.flash==forgeMorphFlash(flash),"frame carries the sanitized flash");
   worstBoss=std::max(worstBoss,compare(*a,f.fa,f.fb,f.w,f.x,f.y,f.z,f.flash,cpu));
  }
 }
 // The decomposition is exact: same integers, same operations, same order.
 require(worstPose==0.0,"GPU blend reproduces the generated pose exactly");
 require(worstBoss<=1e-6,"GPU frame reproduces forgeBossModel (placement within one float ulp)");
 // Fail closed like forgeBossModel: unknown pairs and non-finite placement.
 ForgeBossFrame f; f.asset=99;
 require(!forgeBossFrame(BossId::GoldenChicken,0,0,BossState::Approach,0,0,0,0,0,f)&&f.asset==99,"Golden variant 0 has no asset; frame untouched");
 require(!forgeBossFrame(BossId::SusanoChicken,6,0,BossState::Approach,0,0,0,0,0,f)&&f.asset==99,"Susano stage 6 has no asset");
 require(!forgeBossFrame(BossId::Count,0,0,BossState::Approach,0,0,0,0,0,f)&&f.asset==99,"BossId::Count has no asset");
 require(!forgeBossFrame(BossId::KettleWarden,0,0,BossState::Approach,0,0,std::numeric_limits<float>::infinity(),0,0,f)&&f.asset==99,"non-finite placement is refused");
 require(forgeMorphAsset(-1)==nullptr&&forgeMorphAsset(25)==nullptr,"out-of-range asset has no morph data");
 std::printf("forge_morph checks=%d PASS; 25 assets: GPU keyframe blend == CPU pose (max err pose %.3g, boss %.3g); largest resident asset %.2f MiB\n",checks,worstPose,worstBoss,double(maxResident)/1048576.0);
 return 0;
}

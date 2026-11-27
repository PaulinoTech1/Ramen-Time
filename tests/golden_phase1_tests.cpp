// Anime Worcester Stage C: the sculpted Golden Chicken, Phase 1.
// The dispatcher, the fallback validation, the preserved behavior
// (wind-up, flap, facing, legs, enrage, hit-flash, health bar), the
// vertex budget, the silhouette/visibility test, the telegraph
// clearance test, and the entrance single-model test. The
// silhouette test rasterizes the model orthographically from the
// front and the back with a depth test, following the Stage B
// anime-figure rasterizer: coverage IoU compares outlines, and
// region sampling compares which parts face each way.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "gameplay/models.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"golden phase 1 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
GoldenChicken chicken(int phase=1) { GoldenChicken b; b.phase=phase; return b; }
std::size_t modelVerts(const Model& m) { std::size_t t=0; for(const auto& p:m.parts) t+=p.mesh.vertices.size(); return t; }
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
  for(std::size_t k=0;k<a.parts[i].mesh.vertices.size();k++) {
   const auto& x=a.parts[i].mesh.vertices[k]; const auto& y=b.parts[i].mesh.vertices[k];
   if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.u!=y.u || x.v!=y.v) return false;
  }
 }
 return true;
}
// --- Silhouette/visibility rasterizer (chicken frame) ---
// Orthographic projection onto the XY plane over x -1.8..1.8,
// y 0..3.6 (the fight footprint plus the crest and health bar).
// Each cell records the nearest triangle's part index (max z for
// the front view, min z for the back view) or -1 when uncovered.
struct VisMap { int w{}, h{}; std::vector<int> part; std::vector<float> depth; };
VisMap rasterize(const Model& m,std::size_t coreParts,int w,int h,bool front) {
 VisMap vm; vm.w=w; vm.h=h; vm.part.assign(static_cast<std::size_t>(w*h),-1);
 vm.depth.assign(static_cast<std::size_t>(w*h),front?-1e9f:1e9f);
 const float x0=-1.8f, x1=1.8f, y0=0.f, y1=3.6f;
 for(std::size_t pi=0;pi<coreParts && pi<m.parts.size();pi++) {
  const auto& mesh=m.parts[pi].mesh;
  for(std::size_t t=0;t+2<mesh.vertices.size();t+=3) {
   const auto& a=mesh.vertices[t]; const auto& b=mesh.vertices[t+1]; const auto& c=mesh.vertices[t+2];
   const float minX=std::min({a.x,b.x,c.x}), maxX=std::max({a.x,b.x,c.x});
   const float minY=std::min({a.y,b.y,c.y}), maxY=std::max({a.y,b.y,c.y});
   const int cx0=std::max(0,static_cast<int>((minX-x0)/(x1-x0)*w)), cx1=std::min(w-1,static_cast<int>((maxX-x0)/(x1-x0)*w));
   const int cy0=std::max(0,static_cast<int>((minY-y0)/(y1-y0)*h)), cy1=std::min(h-1,static_cast<int>((maxY-y0)/(y1-y0)*h));
   const float den=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
   if(std::abs(den)<1e-9f) continue;
   for(int cy=cy0;cy<=cy1;cy++) for(int cx=cx0;cx<=cx1;cx++) {
    const float px=x0+(static_cast<float>(cx)+0.5f)/static_cast<float>(w)*(x1-x0);
    const float py=y0+(static_cast<float>(cy)+0.5f)/static_cast<float>(h)*(y1-y0);
    const float w0=((b.y-c.y)*(px-c.x)+(c.x-b.x)*(py-c.y))/den;
    const float w1=((c.y-a.y)*(px-c.x)+(a.x-c.x)*(py-c.y))/den;
    const float w2=1.f-w0-w1;
    if(w0<-0.001f || w1<-0.001f || w2<-0.001f) continue;
    const float z=w0*a.z+w1*b.z+w2*c.z;
    const std::size_t idx=static_cast<std::size_t>(cy*w+cx);
    if((front && z>vm.depth[idx]) || (!front && z<vm.depth[idx])) { vm.depth[idx]=z; vm.part[idx]=static_cast<int>(pi); }
   }
  }
 }
 return vm;
}
float coverageIou(const VisMap& a,const VisMap& b) {
 long inter=0, uni=0;
 for(std::size_t i=0;i<a.part.size();i++) {
  const bool ca=a.part[i]>=0, cb=b.part[i]>=0;
  if(ca && cb) inter++;
  if(ca || cb) uni++;
 }
 return uni==0?1.f:static_cast<float>(inter)/static_cast<float>(uni);
}
float bandWidth(const VisMap& vm,float yLo,float yHi) {
 int covered=0;
 for(int cy=0;cy<vm.h;cy++) {
  const float py=(static_cast<float>(cy)+0.5f)/static_cast<float>(vm.h)*3.6f;
  if(py<yLo || py>yHi) continue;
  for(int cx=0;cx<vm.w;cx++) if(vm.part[static_cast<std::size_t>(cy*vm.w+cx)]>=0) covered++;
 }
 const int rows=std::max(1,static_cast<int>((yHi-yLo)/3.6f*vm.h));
 return static_cast<float>(covered)/static_cast<float>(rows)/static_cast<float>(vm.w);
}
int nearestPartAt(const Model& m,std::size_t coreParts,float px,float py,bool front) {
 int best=-1; float bestZ=front?-1e9f:1e9f;
 for(std::size_t pi=0;pi<coreParts && pi<m.parts.size();pi++) {
  const auto& mesh=m.parts[pi].mesh;
  for(std::size_t t=0;t+2<mesh.vertices.size();t+=3) {
   const auto& a=mesh.vertices[t]; const auto& b=mesh.vertices[t+1]; const auto& c=mesh.vertices[t+2];
   const float den=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
   if(std::abs(den)<1e-9f) continue;
   const float w0=((b.y-c.y)*(px-c.x)+(c.x-b.x)*(py-c.y))/den;
   const float w1=((c.y-a.y)*(px-c.x)+(a.x-c.x)*(py-c.y))/den;
   const float w2=1.f-w0-w1;
   if(w0<0.f || w1<0.f || w2<0.f) continue;
   const float z=w0*a.z+w1*b.z+w2*c.z;
   if((front && z>bestZ) || (!front && z<bestZ)) { bestZ=z; best=static_cast<int>(pi); }
  }
 }
 return best;
}
long regionHits(const Model& m,std::size_t coreParts,float x0,float x1,float y0,float y1,int part,bool front) {
 long n=0;
 for(int i=0;i<9;i++) for(int j=0;j<9;j++) {
  const float px=x0+(x1-x0)*(static_cast<float>(i)+0.5f)/9.f;
  const float py=y0+(y1-y0)*(static_cast<float>(j)+0.5f)/9.f;
  if(nearestPartAt(m,coreParts,px,py,front)==part) n++;
 }
 return n;
}
} // namespace
int main() {
 // --- Feather kit: valid meshes, deterministic, no degenerate poles ---
 {
  const auto f=featherMesh(1.f,0.24f,0.05f);
  require(validMesh(f),"a feather mesh is valid");
  require(f.vertices.size()==(2*5*6+5*3+5*3),"a default feather has the expected vertex count (2 quad bands + pole fan + base cap)");
  const auto f2=featherMesh(1.f,0.24f,0.05f);
  bool same=f.vertices.size()==f2.vertices.size();
  for(std::size_t i=0;i<f.vertices.size() && same;i++) same=same && f.vertices[i].x==f2.vertices[i].x && f.vertices[i].y==f2.vertices[i].y && f.vertices[i].z==f2.vertices[i].z;
  require(same,"feather output is deterministic");
  require(validMesh(featherMesh(0.55f,0.30f,0.05f)),"a short wide feather is valid");
  require(validMesh(featherMesh(1.20f,0.20f,0.04f,8)),"a long feather at 8 segments is valid");
  require(featherMesh(1.f,0.2f,0.05f,2).vertices.empty(),"a feather below the segment floor is empty, never degenerate");
  const auto fb=meshBounds(f);
  require(near(fb.minY,0.f) && near(fb.maxY,1.f),"a feather spans base y=0 to tip y=len");
  // The sampled ring never hits the exact -x extreme at 5
  // segments, so the width span is 0.217, not the full 0.24.
  require(fb.maxX-fb.minX>0.18f && fb.maxX-fb.minX<=0.24f,"a feather spans nearly its width");
  require(near(fb.maxZ-fb.minZ,0.05f,0.01f),"a feather spans its thickness");
 }
 // --- Structure: layout, dispatch, determinism ---
 {
  const auto calm=buildChickenModel(chicken(1),600,0);
  require(calm.parts.size()==18,"a calm sculpted phase-1 model has 18 parts (17 + G5 bar backing)");
  auto mad=chicken(1); mad.enraged=true;
  require(buildChickenModel(mad,600,0).parts.size()==19,"an enraged phase-1 model adds the hackle part");
  auto stun=chicken(1); stun.selfStunned=true;
  require(buildChickenModel(stun,600,0).parts.size()==21,"a self-stunned phase-1 model adds 3 star parts");
  auto worst=chicken(1); worst.enraged=true; worst.selfStunned=true;
  require(buildChickenModel(worst,600,0).parts.size()==22,"an enraged self-stunned phase-1 model has 22 parts");
  require(buildChickenModel(chicken(1),600,0,0.f,false).parts.size()==16,"the entrance variant drops the health bar part");
  for(int combo=0;combo<4;combo++) {
   auto b=chicken(1); b.enraged=(combo&1)!=0; b.selfStunned=(combo&2)!=0;
   const auto m=buildChickenModel(b,600,0);
   require(m.parts.size()<=static_cast<std::size_t>(kGoldenChickenPartBudget),"every sculpted phase-1 state stays under the part budget");
   for(const auto& part:m.parts) require(validMesh(part.mesh),"every sculpted part is a valid mesh");
   require(goldenPhase1Valid(m),"every sculpted phase-1 state passes validation");
  }
  // The dispatcher returns the anime model for every phase, exactly.
  require(modelIdentical(buildChickenModel(chicken(1),600,0),buildAnimeGoldenModel(chicken(1),600,0)),"the dispatcher returns the anime model for phase 1");
  require(modelIdentical(buildChickenModel(chicken(2),600,0),buildAnimePhoenixModel(chicken(2),600,0)),"the dispatcher returns the anime model for phase 2");
  require(modelIdentical(buildChickenModel(chicken(3),600,0),buildAnimePoltriumphModel(chicken(3),600,0)),"the dispatcher returns the anime model for phase 3");
  // The fallback is the old model: the legacy phase-1 body is
  // still the 8x12 sphere, so a validation failure draws exactly
  // what the pre-Stage-C game drew.
  const auto leg=buildLegacyChickenModel(chicken(1),600,0);
  require(leg.parts.size()==18,"the legacy phase-1 model has 18 parts (17 + G5 bar backing)");
  require(leg.parts[0].mesh.vertices.size()==12*(6*8-6),"the legacy phase-1 body is still a sphere");
  const auto again=buildChickenModel(chicken(1),600,0);
  require(modelIdentical(calm,again),"the sculpted builder is deterministic");
 }
 // --- Materials: the Metal body, flat everything else ---
 {
  const auto p1=buildChickenModel(chicken(1),600,0);
  require(near(p1.parts[0].roughness,.35f) && near(p1.parts[0].metalness,.8f),"the sculpted golden body keeps the glossy metal material");
  require(p1.parts[0].textureSlot==static_cast<int>(AtlasTile::Metal),"the sculpted golden body uses the Metal atlas tile");
  for(std::size_t i=1;i<p1.parts.size();i++) require(p1.parts[i].textureSlot==-1,"every other sculpted part stays flat");
  bool varied=false;
  for(std::size_t i=1;i<p1.parts.size();i++) varied=varied || !near(p1.parts[i].roughness,p1.parts[0].roughness);
  require(varied,"sculpted part materials vary across the model");
  require(near(p1.parts[p1.parts.size()-1].roughness,.85f) && p1.parts[p1.parts.size()-1].textureSlot==-1,"the health bar keeps the old flat defaults");
 }
 // --- Preserved behavior: wind-up, flap, facing, legs, enrage, flash, bar ---
 {
  auto t=chicken(1); t.state=BossState::Telegraph;
  const auto calm=buildChickenModel(chicken(1),600,0);
  const auto wound=buildChickenModel(t,600,0);
  const auto cw=meshBounds(calm.parts[7].mesh), ww=meshBounds(wound.parts[7].mesh);
  require(near(ww.minY-cw.minY,.3f,0.01f),"a telegraphing sculpted chicken raises its wings by 0.3");
  // The whole head group dips together (Stage C divergence, so the
  // face cannot detach from the head); the collar stays with the body.
  for(int pi:{1,2,3,4,5,12,13}) {
   const auto ch=meshBounds(calm.parts[static_cast<std::size_t>(pi)].mesh), wh=meshBounds(wound.parts[static_cast<std::size_t>(pi)].mesh);
   require(near(wh.minY-ch.minY,-.15f,0.01f),"a telegraphing sculpted chicken dips its whole head group by 0.15");
  }
  require(near(meshBounds(wound.parts[11].mesh).minY,meshBounds(calm.parts[11].mesh).minY),"the collar does not dip with the head");
  const auto g0=buildChickenModel(chicken(1),600,0);
  const auto g30=buildChickenModel(chicken(1),600,30);
  require(!near(meshBounds(g0.parts[9].mesh).minY,meshBounds(g30.parts[9].mesh).minY,0.001f),"a sculpted Golden wingtip flaps with the tick");
  require(near(meshBounds(g0.parts[7].mesh).minY,meshBounds(g30.parts[7].mesh).minY),"a sculpted inner wing does not flap");
  auto east=chicken(1); east.directionX=1; east.directionZ=0;
  const auto eb=meshBounds(buildChickenModel(east,600,0).parts[2].mesh);
  require(eb.minX>0 && near((eb.minZ+eb.maxZ)/2,-2.f,0.01f),"a sculpted boss facing +x points its beak +x");
  const auto sb=meshBounds(calm.parts[2].mesh);
  require(sb.minZ>-2.f && near((sb.minX+sb.maxX)/2,0.f,0.01f),"a sculpted boss facing +z points its beak +z");
  auto zero=chicken(1); zero.directionX=0; zero.directionZ=0;
  require(near(meshBounds(buildChickenModel(zero,600,0).parts[2].mesh).minZ,sb.minZ),"a sculpted zero direction falls back to +z facing");
  auto nanb=chicken(1); nanb.directionX=std::nanf(""); nanb.directionZ=std::nanf("");
  bool finite=true;
  for(const auto& part:buildChickenModel(nanb,600,0).parts) for(const auto& v:part.mesh.vertices) finite=finite && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
  require(finite,"a sculpted NaN direction produces no NaN vertices");
  require(near(meshBounds(calm.parts[14].mesh).minY,0.f,0.01f) && near(meshBounds(calm.parts[15].mesh).minY,0.f,0.01f),"sculpted grounded legs stand on the floor");
  auto fly=chicken(1); fly.height=1;
  require(near(meshBounds(buildChickenModel(fly,600,0).parts[14].mesh).minY,.78f,0.01f),"sculpted airborne legs dangle from the body");
  auto mad=chicken(1); mad.enraged=true;
  const auto mp=buildChickenModel(mad,600,0);
  require(near(mp.parts[3].r,1.f) && near(calm.parts[3].r,.03f),"sculpted enraged eyes are red, calm eyes are dark");
  require(mp.parts[0].r<calm.parts[0].r,"the sculpted enraged body is darker than the calm body");
  const auto fullFlash=buildChickenModel(chicken(1),600,0,1.f);
  require(fullFlash.parts[0].r>calm.parts[0].r && fullFlash.parts[0].g>calm.parts[0].g,"a full hit flash brightens the sculpted body");
  require(near(buildChickenModel(chicken(1),600,0,0.f).parts[0].r,calm.parts[0].r),"an explicit 0 flash matches the default call");
  require(near(buildChickenModel(chicken(1),600,0,5.f).parts[0].r,fullFlash.parts[0].r),"a flash above 1 clamps to 1");
  require(near(buildChickenModel(chicken(1),600,0,-2.f).parts[0].r,calm.parts[0].r),"a negative flash clamps to 0");
  require(near(buildChickenModel(chicken(1),600,0,std::nanf("")).parts[0].r,calm.parts[0].r),"a NaN flash reads as no flash");
  const auto half=buildChickenModel(chicken(1),300,0);
  const auto hb=meshBounds(half.parts[half.parts.size()-1].mesh);
  require(near(hb.maxX-hb.minX,1.f,0.05f),"the sculpted chicken health bar is half width at half health");
 }
 // --- Fallback validation: accepts every real state, rejects corruption ---
 {
  require(goldenPhase1Valid(buildChickenModel(chicken(1),600,0)),"the calm sculpted model validates");
  auto worst=chicken(1); worst.enraged=true; worst.selfStunned=true;
  require(goldenPhase1Valid(buildChickenModel(worst,600,0)),"the worst-case sculpted model validates");
  require(goldenPhase1Valid(buildChickenModel(chicken(1),600,0,0.f,false)),"the entrance variant validates");
  Model empty;
  require(!goldenPhase1Valid(empty),"an empty model fails validation");
  auto few=buildChickenModel(chicken(1),600,0);
  few.parts.resize(15);
  require(!goldenPhase1Valid(few),"a model with too few parts fails validation");
  auto many=buildChickenModel(chicken(1),600,0);
  while(many.parts.size()<=static_cast<std::size_t>(kGoldenChickenPartBudget)) many.parts.push_back(many.parts[0]);
  require(!goldenPhase1Valid(many),"a model over the part budget fails validation");
  auto hollow=buildChickenModel(chicken(1),600,0);
  hollow.parts[0].mesh.vertices.clear();
  require(!goldenPhase1Valid(hollow),"a model with an empty part fails validation");
  auto nanm=buildChickenModel(chicken(1),600,0);
  nanm.parts[0].mesh.vertices[0].x=std::nanf("");
  require(!goldenPhase1Valid(nanm),"a model with a NaN vertex fails validation");
  auto tall=buildChickenModel(chicken(1),600,0);
  for(auto& v:tall.parts[0].mesh.vertices) v.y+=100.f;
  require(!goldenPhase1Valid(tall),"a model with insane bounds fails validation");
  auto sunk=buildChickenModel(chicken(1),600,0);
  for(auto& v:sunk.parts[14].mesh.vertices) v.y-=1.f;
  require(!goldenPhase1Valid(sunk),"a model below the floor fails validation");
 }
 // --- Vertex budget: the decided 4000-vertex boss budget (Stage F) ---
 {
  const auto calm=buildChickenModel(chicken(1),600,0);
  require(modelVerts(calm)==3384,"the calm sculpted phase-1 model is 3384 vertices (3348 + 36 for the G5 backing box)");
  require(modelVerts(calm)<=4000,"the sculpted phase-1 model fits the 4000-vertex boss budget");
  require(modelVerts(calm)>modelVerts(buildLegacyChickenModel(chicken(1),600,0)),"the sculpt carries more geometry than the legacy model");
  auto worst=chicken(1); worst.enraged=true; worst.selfStunned=true;
  require(modelVerts(buildChickenModel(worst,600,0))<=4000,"the worst-case sculpted model fits the 4000-vertex boss budget");
  for(const auto& part:calm.parts) require(part.mesh.vertices.size()<=4000,"every sculpted part fits the budget alone");
  require(modelVerts(calm)<65536,"the sculpted model is far below the cached-slot bound");
 }
 // --- Silhouette and visibility: Phase 1 reads distinct, front and back ---
 {
  const auto p1=buildChickenModel(chicken(1),600,0);
  const auto leg=buildLegacyChickenModel(chicken(1),600,0);
  const auto p2=buildChickenModel(chicken(2),600,0);
  const auto p3=buildChickenModel(chicken(3),600,0);
  for(int res=0;res<2;res++) {
   const int w=res==0?48:16, h=res==0?64:20;
   const float iouCap=res==0?0.80f:0.84f; // measured maxima 0.740 / 0.787
   for(bool front:{true,false}) {
    const auto a=rasterize(p1,16,w,h,front);
    const auto l=rasterize(leg,16,w,h,front);
    const auto c2=rasterize(p2,22,w,h,front);
    const auto c3=rasterize(p3,16,w,h,front);
    require(coverageIou(a,l)<iouCap,"the sculpted Phase 1 silhouette differs from the legacy model");
    require(coverageIou(a,c2)<iouCap,"the sculpted Phase 1 silhouette differs from Phase 2");
    require(coverageIou(a,c3)<iouCap,"the sculpted Phase 1 silhouette differs from Phase 3");
    require(coverageIou(c2,c3)<iouCap,"the sculpted Phase 2 silhouette differs from Phase 3");
   }
   // The crest plume reads wider than the legacy cone, and the
   // body footprint is preserved: the sculpt changes the
   // silhouette, not the fight footprint.
   const auto af=rasterize(p1,16,w,h,true);
   const auto lf=rasterize(leg,16,w,h,true);
   if(res==0) require(bandWidth(af,2.30f,2.65f)>bandWidth(lf,2.30f,2.65f),"the crest plume band is wider than the legacy cone band");
   require(std::fabs(bandWidth(af,0.6f,1.4f)-bandWidth(lf,0.6f,1.4f))<0.05f,"the body band matches the legacy footprint");
  }
  // Targeted visibility, sampled directly: the face shows only
  // from the front, the tail plume only from the back, the crest
  // above the head from the front.
  require(regionHits(p1,16,-0.08f,0.08f,1.82f,1.98f,2,true)>0,"the sculpted beak is visible from the front");
  require(regionHits(p1,16,-0.08f,0.08f,1.82f,1.98f,2,false)==0,"the sculpted beak is hidden from behind");
  require(regionHits(p1,16,-0.30f,-0.17f,2.13f,2.23f,3,true)>0,"the sculpted eye is visible from the front");
  require(regionHits(p1,16,-0.30f,-0.17f,2.13f,2.23f,3,false)==0,"the sculpted eye is hidden from behind");
  require(regionHits(p1,16,-0.30f,-0.16f,1.78f,1.92f,12,true)>0,"the sculpted cheek is visible from the front");
  require(regionHits(p1,16,-0.30f,-0.16f,1.78f,1.92f,12,false)==0,"the sculpted cheek is hidden from behind");
  require(regionHits(p1,16,-0.15f,0.15f,1.9f,2.4f,6,false)>regionHits(p1,16,-0.15f,0.15f,1.9f,2.4f,6,true),"the tail plume reads from behind, not from the front");
  require(regionHits(p1,16,-0.10f,0.10f,2.38f,2.55f,5,true)>0,"the crest plume is visible above the head");
  // The legacy cheeks never showed (buried inside the head
  // sphere); the sculpted cheeks do. This pins the fix.
  require(regionHits(leg,16,-0.30f,-0.16f,1.78f,1.92f,12,true)==0,"the legacy cheek is buried and invisible");
 }
 // --- Telegraph clearance: floor rings and discs stay unobstructed ---
 {
  for(int combo=0;combo<4;combo++) {
   auto b=chicken(1); b.enraged=(combo&1)!=0; b.selfStunned=(combo&2)!=0;
   const auto m=buildChickenModel(b,600,0);
   float floorR=0.f, lowR=0.f, minY=1e9f, maxR=0.f;
   for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) {
    minY=std::min(minY,v.y);
    const float r=std::sqrt(v.x*v.x+(v.z+2.f)*(v.z+2.f));
    maxR=std::max(maxR,r);
    if(v.y<0.25f) floorR=std::max(floorR,r);
    if(v.y<0.5f) lowR=std::max(lowR,r);
   }
   require(minY>=-0.01f,"no sculpted vertex goes below the floor");
   require(floorR<0.6f,"only the legs intrude at floor-ring height");
   require(lowR<0.6f,"the low footprint stays inside the innermost telegraph ring");
   require(maxR<=1.6f,"the sculpted wingspan stays near the legacy reach");
  }
  // The model top is the health bar, exactly as legacy: nothing
  // new rises into the HUD/QTE region.
  const auto calm=buildChickenModel(chicken(1),600,0);
  const auto leg=buildLegacyChickenModel(chicken(1),600,0);
  require(near(modelBounds(calm).maxY,modelBounds(leg).maxY,0.01f),"the sculpted model top matches the legacy top");
 }
 // --- Entrance single-model: the cinematic draws the fight model ---
 {
  const auto fight=buildChickenModel(chicken(1),600,0);
  const auto entrance=buildChickenModel(chicken(1),600,0,0.f,false);
  require(entrance.parts.size()+2==fight.parts.size(),"the entrance variant is the fight model minus two parts (G5 backing + fill)");
  bool shared=true;
  for(std::size_t i=0;i<entrance.parts.size() && shared;i++) {
   if(entrance.parts[i].mesh.vertices.size()!=fight.parts[i].mesh.vertices.size()) shared=false;
   for(std::size_t k=0;k<entrance.parts[i].mesh.vertices.size() && shared;k++) {
    const auto& x=entrance.parts[i].mesh.vertices[k]; const auto& y=fight.parts[i].mesh.vertices[k];
    shared=shared && x.x==y.x && x.y==y.y && x.z==y.z;
   }
   shared=shared && entrance.parts[i].r==fight.parts[i].r && entrance.parts[i].g==fight.parts[i].g && entrance.parts[i].b==fight.parts[i].b;
  }
  require(shared,"every shared entrance part is identical to the fight model");
  const auto& bar=fight.parts[fight.parts.size()-1];
  require(near(bar.roughness,.85f) && bar.textureSlot==-1,"the last dropped part is the flat health bar fill");
  require(modelIdentical(entrance,buildAnimeGoldenModel(chicken(1),600,0,0.f,false)),"the entrance variant comes from the same builder as the fight model");
 }
 // --- G5: the health bar normalizes by the fight max, with a backing ---
 {
  // The backing is the second-to-last part: full width, dark, flat.
  const auto calm=buildChickenModel(chicken(1),600,0);
  const auto& backing=calm.parts[calm.parts.size()-2];
  const auto bb=meshBounds(backing.mesh);
  require(near(bb.maxX-bb.minX,2.f,0.05f),"the bar backing spans the full bar width");
  require(near(backing.r,.12f) && near(backing.g,.1f) && near(backing.b,.1f),"the bar backing is dark");
  require(near(backing.roughness,.85f) && backing.textureSlot==-1,"the bar backing keeps the flat defaults");
  // Normalization: the fill width is the health fraction of the full
  // 2.0 width, never more, in every phase.
  for(int phase=1;phase<=3;phase++) {
   const auto full=buildChickenModel(chicken(phase),5550,0,0.f,true,5550);
   const auto fb=meshBounds(full.parts[full.parts.size()-1].mesh);
   require(near(fb.maxX-fb.minX,2.f,0.05f),"a full 12-player bar spans the nominal width");
   const auto half=buildChickenModel(chicken(phase),2775,0,0.f,true,5550);
   const auto hb=meshBounds(half.parts[half.parts.size()-1].mesh);
   require(near(hb.maxX-hb.minX,1.f,0.05f),"a half-health 12-player bar is half width");
   const auto over=buildChickenModel(chicken(phase),9999,0,0.f,true,5550);
   const auto ob=meshBounds(over.parts[over.parts.size()-1].mesh);
   require(near(ob.maxX-ob.minX,2.f,0.05f),"health above the max clamps to the full width");
   const auto unknown=buildChickenModel(chicken(phase),300,0,0.f,true,0);
   const auto ub=meshBounds(unknown.parts[unknown.parts.size()-1].mesh);
   require(near(ub.maxX-ub.minX,2.f,0.05f),"a non-positive max shows a full bar");
  }
  const auto leg=buildLegacyChickenModel(chicken(1),1950,0,0.f,true,1950);
  const auto lb=meshBounds(leg.parts[leg.parts.size()-1].mesh);
  require(near(lb.maxX-lb.minX,2.f,0.05f),"the legacy builder normalizes by the fight max too");
  // The default max is the solo value: existing calls are unchanged.
  const auto dflt=buildChickenModel(chicken(1),300,0);
  const auto db=meshBounds(dflt.parts[dflt.parts.size()-1].mesh);
  require(near(db.maxX-db.minX,1.f,0.05f),"the default max keeps the solo half-width bar");
 }
 // --- G6: the farewell is the fight model, whitened and walking off ---
 {
  auto b=chicken(3); b.x=1.f; b.z=-2.f;
  const auto fight=buildChickenModel(b,0,0,0.f,false);
  const auto still=buildFarewellChickenModel(b,0.f,0.f,0.f,0);
  require(still.parts.size()==fight.parts.size(),"an unwhitened farewell has the fight model's parts (no bar)");
  require(modelIdentical(still,fight),"an unwhitened farewell at zero offset matches the bar-less fight model geometry");
  bool sameColour=true;
  for(std::size_t i=0;i<fight.parts.size() && sameColour;i++) sameColour=fight.parts[i].r==still.parts[i].r && fight.parts[i].g==still.parts[i].g && fight.parts[i].b==still.parts[i].b;
  require(sameColour,"an unwhitened farewell keeps the fight model's colours");
  auto air=chicken(3); air.x=1.f; air.z=-2.f; air.height=2.f;
  require(modelIdentical(buildFarewellChickenModel(air,0.f,0.f,0.f,0),fight),"the farewell builds grounded even when the boss died airborne");
  const auto gone=buildFarewellChickenModel(b,1.f,1.f,5.f,0);
  for(const auto& part:gone.parts) require(near(part.r,1.f) && near(part.g,1.f) && near(part.b,1.f),"a fully whitened farewell is pure white");
  const auto fb=modelBounds(fight), gb=modelBounds(gone);
  require(near(gb.minX-fb.minX,5.f),"the farewell walks right by its offset");
  require(near(gb.minY-fb.minY,.23f),"the farewell rises 0.23 at full rise");
  require(near(gb.minZ-fb.minZ,0.f),"the farewell does not drift in z");
  const auto half=buildFarewellChickenModel(b,.5f,0.f,0.f,0);
  require(near(half.parts[0].r,fight.parts[0].r+(1.f-fight.parts[0].r)*.5f),"half whitening mixes each channel halfway to white");
  const auto over=buildFarewellChickenModel(b,5.f,-2.f,0.f,0);
  for(const auto& part:over.parts) require(part.r<=1.f && part.g<=1.f && part.b<=1.f && part.r>=0.f && part.g>=0.f && part.b>=0.f,"clamped whitening keeps colours in range");
  require(near(modelBounds(over).minY-fb.minY,0.f),"a negative rise clamps to no lift");
 }
 std::cout<<checks<<" golden phase 1 checks passed\n";
 return 0;
}

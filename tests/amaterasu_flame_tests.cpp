// Amaterasu Phase 2 flames (Boss 2026-11-16): the black-flame shroud.
// The flame VISUALS coat the body; the DAMAGE zone stays on the legacy
// orbit ring. This suite pins both sides of that decision and the
// accepted consequence between them: players at the ring take damage
// from flames they cannot see there.
//
// Contents: the jagged tongue blade, the two-tongue cluster, shroud
// placement (body-anchored, height-fixed, facing-relative, flicker
// envelope, period, presence-independence), the damage-zone lock
// (flameX/flameZ captured values, the contact rule over a grid, the
// guards), the decoupling pins (damage without visuals at the ring,
// visuals without damage at the body), and the phase-transition
// cutscene interplay (flames per beat, sink-offset composition,
// skip snap).
//
// Reduced motion: the flame motion is purely ticks-driven, the same
// way the old orbit animation was: no session state, no new plumbing.
// The motion envelope below is the reduced-motion evidence: the
// shroud moves strictly less per tick than the orbit it replaces
// (the old orbit moved ~0.11 per tick: 0.105 rad at radius ~0.9 plus
// the 0.35 bob; the shroud moves at most 0.07).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include "gameplay/models.h"
#include "gameplay/transition_cutscene.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"amaterasu flame assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
GoldenChicken chickenAt(int phase,float x,float z) { GoldenChicken b; b.phase=phase; b.x=x; b.z=z; return b; }
bool meshIdentical(const Mesh& a,const Mesh& b) {
 if(a.vertices.size()!=b.vertices.size()) return false;
 for(std::size_t k=0;k<a.vertices.size();k++) {
  const auto& x=a.vertices[k]; const auto& y=b.vertices[k];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.shade!=y.shade || x.u!=y.u || x.v!=y.v) return false;
 }
 return true;
}
bool partIdentical(const ModelPart& a,const ModelPart& b) {
 if(a.r!=b.r || a.g!=b.g || a.b!=b.b || a.roughness!=b.roughness || a.metalness!=b.metalness || a.textureSlot!=b.textureSlot) return false;
 return meshIdentical(a.mesh,b.mesh);
}
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) if(!partIdentical(a.parts[i],b.parts[i])) return false;
 return true;
}
float partMinY(const ModelPart& p) { float m=1e9f; for(const auto& v:p.mesh.vertices) m=std::min(m,v.y); return m; }
float partMaxR(const ModelPart& p) { float m=0.f; for(const auto& v:p.mesh.vertices) m=std::max(m,std::sqrt(v.x*v.x+v.z*v.z)); return m; }
float meshMinR(const Mesh& m) { float r=1e9f; for(const auto& v:m.vertices) r=std::min(r,std::sqrt(v.x*v.x+v.z*v.z)); return r; }
float meshMaxR(const Mesh& m) { float r=0.f; for(const auto& v:m.vertices) r=std::max(r,std::sqrt(v.x*v.x+v.z*v.z)); return r; }
// Bounds centre radius relative to the boss position.
float partCentreR(const ModelPart& p,float bx,float bz) {
 const auto b=meshBounds(p.mesh);
 const float cx=(b.minX+b.maxX)/2.f-bx, cz=(b.minZ+b.maxZ)/2.f-bz;
 return std::sqrt(cx*cx+cz*cz);
}
bool isFlamePart(const ModelPart& p) { return p.r==.05f && p.g==.02f && p.b==.06f; }
int flamePartCount(const Model& m) { int n=0; for(const auto& p:m.parts) if(isFlamePart(p)) n++; return n; }
// The legacy bob formula, written out: the flame base must follow it
// exactly (the flame bottom is the validator span floor).
float expectBaseY(int f,int ticks) { return 1.1f+.35f*std::sin(static_cast<float>(ticks%40)*.157f+static_cast<float>(f))-0.17f; }
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
} // namespace
int main() {
 // --- The tongue blade: jagged, upward, double-sided, thick ---
 {
  const Mesh t=flameTongueMesh(1.05f,0.18f,false);
  require(t.vertices.size()==36,"a tongue is 36 vertices (3 quads x 2 sides)");
  require(validMesh(t),"a tongue is a valid mesh");
  const auto b=meshBounds(t);
  require(b.minY==0.f,"a tongue base sits at y=0 exactly");
  require(b.maxY==1.05f,"a tongue tip sits at y=len exactly");
  require(b.minZ==-0.02f && near(b.maxZ,0.20f,1e-6f),"a tongue leans outward from -0.02 to 0.02+lean");
  // Levels: 4 distinct heights, zigzag centres, decreasing widths.
  const float frac[4]={0.f,0.38f,0.72f,1.f};
  const float wantOff[4]={0.f,0.045f,-0.040f,0.025f};
  const float wantHw[4]={0.085f,0.062f,0.038f,0.008f};
  const int wantCount[4]={6,12,12,6};
  for(int l=0;l<4;l++) {
   const float h=frac[l]*1.05f;
   int n=0; float mnx=1e9f, mxx=-1e9f, mnz=1e9f, mxz=-1e9f;
   for(const auto& v:t.vertices) if(near(v.y,h,1e-6f)) {
    n++; mnx=std::min(mnx,v.x); mxx=std::max(mxx,v.x); mnz=std::min(mnz,v.z); mxz=std::max(mxz,v.z);
   }
   require(n==wantCount[l],"a tongue level holds its share of vertices");
   require(near((mnx+mxx)/2.f,wantOff[l],1e-6f),"a tongue level centre follows the zigzag");
   require(near((mxx-mnx)/2.f,wantHw[l],1e-6f),"a tongue level width narrows toward the tip");
   require(near(mnz,-0.02f+0.18f*frac[l],1e-6f) && near(mxz,0.02f+0.18f*frac[l],1e-6f),"a tongue level keeps its thickness while leaning");
  }
  require(wantOff[1]>0.f && wantOff[2]<0.f && wantOff[3]>0.f,"the zigzag changes sign twice (jagged, not smooth)");
  // Normals: 18 front (+z), 18 back (-z), all axis-aligned.
  int front=0, back=0;
  for(const auto& v:t.vertices) {
   require(v.nx==0.f && v.ny==0.f,"a tongue normal is axis-aligned");
   if(v.nz==1.f) front++; else if(v.nz==-1.f) back++;
  }
  require(front==18 && back==18,"a tongue is double-sided, 18 vertices per side");
  // UVs stay in range with u at the edges and v at the levels.
  for(const auto& v:t.vertices) {
   require(v.u==0.f || v.u==1.f,"a tongue u sits at an edge");
   bool vOk=false; for(int l=0;l<4;l++) if(near(v.v,frac[l],1e-6f)) vOk=true;
   require(vOk,"a tongue v sits at a level");
  }
  // Mirror flips the zigzag; no lean keeps the blade flat; a short
  // tongue keeps the same structure at its own length.
  const Mesh mir=flameTongueMesh(1.05f,0.18f,true);
  require(mir.vertices.size()==36 && validMesh(mir),"a mirrored tongue is a valid 36-vertex mesh");
  for(int l=0;l<4;l++) {
   const float h=frac[l]*1.05f;
   float mnx=1e9f, mxx=-1e9f;
   for(const auto& v:mir.vertices) if(near(v.y,h,1e-6f)) { mnx=std::min(mnx,v.x); mxx=std::max(mxx,v.x); }
   require(near((mnx+mxx)/2.f,-wantOff[l],1e-6f),"a mirrored tongue flips the zigzag");
  }
  const Mesh flat=flameTongueMesh(1.05f,0.f,false);
  const auto fb=meshBounds(flat);
  require(fb.minZ==-0.02f && fb.maxZ==0.02f,"a lean-free tongue stays flat");
  const Mesh shortT=flameTongueMesh(0.80f,0.10f,true);
  require(shortT.vertices.size()==36 && validMesh(shortT),"a short tongue is a valid 36-vertex mesh");
  require(meshBounds(shortT).maxY==0.80f && meshBounds(shortT).minY==0.f,"a short tongue spans 0 to its own length");
  // Leaf-builder counter contract: one primitive, 36 vertices.
  meshBuildCountersReset();
  const Mesh counted=flameTongueMesh(1.05f,0.18f,false);
  require(counted.vertices.size()==36,"the counted tongue built 36 vertices");
  require(meshBuildCounters.primitives==1 && meshBuildCounters.vertices==36,"a tongue counts one primitive and 36 vertices");
 }
 // --- The cluster: two tongues, embedded bases, clearing tips ---
 {
  float firstMinR=0.f, firstMaxR=0.f;
  for(int f=0;f<6;f++) {
   const Mesh c=phoenixFlameClusterMesh(f);
   require(c.vertices.size()==72,"a cluster is 72 vertices (two tongues)");
   require(validMesh(c),"a cluster is a valid mesh");
   const auto b=meshBounds(c);
   require(b.minY==0.f,"a cluster base sits at y=0 exactly");
   require(near(b.maxY,1.05f,1e-6f),"a cluster tip is the long tongue at 1.05");
   // Two-tongue structure via height buckets: long base 0, short base
   // .10, short tip .90, long tip 1.05; 6 vertices at each extreme.
   int n0=0, nB=0, nBt=0, nA=0;
   for(const auto& v:c.vertices) {
    if(near(v.y,0.f,1e-6f)) n0++;
    else if(near(v.y,0.10f,1e-6f)) nB++;
    else if(near(v.y,0.90f,1e-6f)) nBt++;
    else if(near(v.y,1.05f,1e-6f)) nA++;
   }
   require(n0==6 && nB==6 && nBt==6 && nA==6,"a cluster holds a long tongue and a raised short tongue");
   // Embedded bases (inside the body surface) and clearing tips
   // (past the body surface, short of the damage ring).
   const float mnr=meshMinR(c), mxr=meshMaxR(c);
   require(mnr>0.40f && mnr<0.50f,"cluster bases sit inside the body surface");
   require(mxr>0.70f && mxr<0.80f,"cluster tips clear the body surface");
   if(f==0) { firstMinR=mnr; firstMaxR=mxr; }
   else require(near(mnr,firstMinR,1e-5f) && near(mxr,firstMaxR,1e-5f),"all six clusters share the radius profile");
  }
  // Determinism and the counter contract (two leaf tongues; the merge
  // and the placements do not count).
  require(meshIdentical(phoenixFlameClusterMesh(3),phoenixFlameClusterMesh(3)),"a cluster build is deterministic");
  meshBuildCountersReset();
  const Mesh counted=phoenixFlameClusterMesh(0);
  require(counted.vertices.size()==72,"the counted cluster built 72 vertices");
  require(meshBuildCounters.primitives==2 && meshBuildCounters.vertices==72,"a cluster counts two primitives and 72 vertices");
 }
 // --- Shroud placement: body-anchored, height-fixed, facing-relative ---
 {
  for(int ticks:{0,17,30,59,601}) {
   const auto a=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,ticks,0.f,false);
   const auto l=buildLegacyChickenModel(chickenAt(2,0.f,0.f),600,ticks,0.f,false);
   require(a.parts.size()==22 && l.parts.size()==22,"bar-off phase-2 models have 22 parts");
   for(int f=0;f<6;f++) {
    const auto& pa=a.parts[static_cast<std::size_t>(f)];
    const auto& pl=l.parts[static_cast<std::size_t>(f)];
    require(pa.mesh.vertices.size()==72 && pl.mesh.vertices.size()==72,"flame parts are 72 vertices in both builders");
    require(validMesh(pa.mesh) && validMesh(pl.mesh),"flame parts are valid meshes");
    require(partIdentical(pa,pl),"flame parts are identical across builders");
    require(near(partMinY(pa),expectBaseY(f,ticks),1e-6f),"the flame base follows the bob formula");
   }
  }
  // Height-fixed: flame parts are bit-identical at h=0 and h=2.2.
  for(int ticks:{0,601}) {
   auto lo=chickenAt(2,0.f,0.f); lo.height=0.f;
   auto hi=chickenAt(2,0.f,0.f); hi.height=2.2f;
   const auto a0=buildAnimePhoenixModel(lo,600,ticks,0.f,false), a2=buildAnimePhoenixModel(hi,600,ticks,0.f,false);
   const auto l0=buildLegacyChickenModel(lo,600,ticks,0.f,false), l2=buildLegacyChickenModel(hi,600,ticks,0.f,false);
   for(int f=0;f<6;f++) {
    require(partIdentical(a0.parts[static_cast<std::size_t>(f)],a2.parts[static_cast<std::size_t>(f)]),"sculpted flame parts ignore height");
    require(partIdentical(l0.parts[static_cast<std::size_t>(f)],l2.parts[static_cast<std::size_t>(f)]),"legacy flame parts ignore height");
   }
  }
  // Facing-relative: rotating the +z build reproduces the faced build.
  const float facings[][2]={{1.f,0.f},{0.f,-1.f},{-1.f,0.f},{0.6f,0.8f}};
  const auto upright=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,600,0.f,false);
  for(const auto& fc:facings) {
   auto faced=chickenAt(2,0.f,0.f); faced.directionX=fc[0]; faced.directionZ=fc[1];
   const auto m=buildAnimePhoenixModel(faced,600,600,0.f,false);
   const float yaw=std::atan2(fc[0],fc[1]), c=std::cos(yaw), s=std::sin(yaw);
   for(int f=0;f<6;f++) {
    const auto& p0=upright.parts[static_cast<std::size_t>(f)];
    const auto& p1=m.parts[static_cast<std::size_t>(f)];
    float maxDev=0.f; bool differs=false;
    for(std::size_t k=0;k<p0.mesh.vertices.size();k++) {
     const auto& va=p0.mesh.vertices[k]; const auto& vb=p1.mesh.vertices[k];
     if(va.x!=vb.x || va.z!=vb.z) differs=true;
     maxDev=std::max(maxDev,std::fabs(va.x*c+va.z*s-vb.x));
     maxDev=std::max(maxDev,std::fabs(-va.x*s+va.z*c-vb.z));
     maxDev=std::max(maxDev,std::fabs(va.y-vb.y));
     maxDev=std::max(maxDev,std::fabs(va.nx*c+va.nz*s-vb.nx));
     maxDev=std::max(maxDev,std::fabs(-va.nx*s+va.nz*c-vb.nz));
    }
    require(differs,"flame parts move with facing (no longer absolute)");
    require(maxDev<1e-5f,"flame parts rotate exactly with facing");
   }
  }
  // Envelope sweep over a full 120-tick period: centres on the flank,
  // visuals short of the damage ring, small per-tick steps.
  {
   float maxStep=0.f;
   for(int t=0;t<120;t++) {
    const auto m0=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,t,0.f,false);
    const auto m1=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,t+1,0.f,false);
    for(int f=0;f<6;f++) {
     const auto& p0=m0.parts[static_cast<std::size_t>(f)];
     const auto& p1=m1.parts[static_cast<std::size_t>(f)];
     require(p0.mesh.vertices.size()==p1.mesh.vertices.size(),"flame vertex counts are stable across ticks");
     for(std::size_t k=0;k<p0.mesh.vertices.size();k++) {
      const auto& a=p0.mesh.vertices[k]; const auto& b=p1.mesh.vertices[k];
      const float d=std::sqrt((b.x-a.x)*(b.x-a.x)+(b.y-a.y)*(b.y-a.y)+(b.z-a.z)*(b.z-a.z));
      maxStep=std::max(maxStep,d);
     }
     require(partCentreR(p0,0.f,0.f)<0.7f,"flame centres stay on the body flank");
     require(partMaxR(p0)<0.85f,"flame visuals never reach the damage ring");
    }
   }
   require(maxStep<=0.07f,"flame motion moves at most 0.07 per tick (below the old orbit envelope)");
  }
  // Sway radius: the centre travels the .12 sway diameter in half a
  // sway period. Bob amplitude: the base travels 0.70 over a period.
  {
   const auto m0=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,0,0.f,false);
   const auto m30=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,30,0.f,false);
   for(int f=0;f<6;f++) {
    const auto b0=meshBounds(m0.parts[static_cast<std::size_t>(f)].mesh);
    const auto b30=meshBounds(m30.parts[static_cast<std::size_t>(f)].mesh);
    const float dcx=(b0.minX+b0.maxX)/2.f-(b30.minX+b30.maxX)/2.f;
    const float dcz=(b0.minZ+b0.maxZ)/2.f-(b30.minZ+b30.maxZ)/2.f;
    const float d=std::sqrt(dcx*dcx+dcz*dcz);
    require(d>0.11f && d<0.13f,"the sway diameter is 0.12 (radius 0.06)");
   }
   float mn=1e9f, mx=-1e9f;
   for(int t=0;t<40;t++) {
    const auto m=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,t,0.f,false);
    const float y=partMinY(m.parts[0]);
    mn=std::min(mn,y); mx=std::max(mx,y);
   }
   require(mx-mn>0.69f && mx-mn<0.71f,"the bob amplitude is 0.35");
  }
  // Flame-part period 120: identical at +120, moved at +40 and +60.
  {
   const auto base=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,600,0.f,false);
   const auto p120=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,720,0.f,false);
   const auto p40=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,640,0.f,false);
   const auto p60=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,660,0.f,false);
   for(int f=0;f<6;f++) {
    require(partIdentical(base.parts[static_cast<std::size_t>(f)],p120.parts[static_cast<std::size_t>(f)]),"flame parts repeat every 120 ticks");
    require(!partIdentical(base.parts[static_cast<std::size_t>(f)],p40.parts[static_cast<std::size_t>(f)]),"flame parts move at +40 ticks (sway differs)");
    require(!partIdentical(base.parts[static_cast<std::size_t>(f)],p60.parts[static_cast<std::size_t>(f)]),"flame parts move at +60 ticks (bob differs)");
   }
  }
  // Presence-independence: 12-player scaling, enrage, and self-stun
  // never touch the flame parts.
  {
   const auto solo=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,600,0.f,true,600);
   const auto full=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),6000,600,0.f,true,6000);
   for(int f=0;f<6;f++) require(partIdentical(solo.parts[static_cast<std::size_t>(f)],full.parts[static_cast<std::size_t>(f)]),"flame parts ignore maxHealth scaling");
   auto mad=chickenAt(2,0.f,0.f); mad.enraged=true;
   auto stun=chickenAt(2,0.f,0.f); stun.selfStunned=true;
   const auto calm=buildAnimePhoenixModel(chickenAt(2,0.f,0.f),600,600,0.f,false);
   const auto enr=buildAnimePhoenixModel(mad,600,600,0.f,false);
   const auto stu=buildAnimePhoenixModel(stun,600,600,0.f,false);
   for(int f=0;f<6;f++) {
    require(partIdentical(calm.parts[static_cast<std::size_t>(f)],enr.parts[static_cast<std::size_t>(f)]),"flame parts ignore enrage");
    require(partIdentical(calm.parts[static_cast<std::size_t>(f)],stu.parts[static_cast<std::size_t>(f)]),"flame parts ignore self-stun");
   }
  }
  // Determinism: the same build twice is bit-identical.
  {
   const auto a=buildChickenModel(chickenAt(2,0.f,0.f),600,600);
   const auto b=buildChickenModel(chickenAt(2,0.f,0.f),600,600);
   require(modelIdentical(a,b),"the phase-2 model is deterministic");
  }
  // The pop floor: at flight heights the flame bottom is the model
  // floor (the legs floor the grounded model, but they rise past
  // the flame bottom well below the boundary), and the span crosses
  // 4.0 between h=1.80 and h=1.85.
  {
   {
    auto b=chickenAt(2,0.f,0.f); b.height=0.f;
    const auto m=buildAnimePhoenixModel(b,600,601,0.f,false);
    float fmin=1e9f; for(int f=0;f<6;f++) fmin=std::min(fmin,partMinY(m.parts[static_cast<std::size_t>(f)]));
    require(modelBounds(m).minY<fmin,"the legs floor the grounded model, below the flames");
   }
   for(float h:{1.f,1.5f,1.8f}) {
    auto b=chickenAt(2,0.f,0.f); b.height=h;
    const auto m=buildAnimePhoenixModel(b,600,601,0.f,false);
    float fmin=1e9f; for(int f=0;f<6;f++) fmin=std::min(fmin,partMinY(m.parts[static_cast<std::size_t>(f)]));
    require(near(modelBounds(m).minY,fmin,1e-6f),"the flame bottom is the model floor at flight heights");
   }
   auto lo=chickenAt(2,0.f,0.f); lo.height=1.80f;
   auto hi=chickenAt(2,0.f,0.f); hi.height=1.85f;
   const auto mlo=buildAnimePhoenixModel(lo,600,601,0.f,false);
   const auto mhi=buildAnimePhoenixModel(hi,600,601,0.f,false);
   const auto blo=modelBounds(mlo), bhi=modelBounds(mhi);
   require(blo.maxY-blo.minY<4.0f && bhi.maxY-bhi.minY>4.0f,"the span crosses 4.0 between h=1.80 and h=1.85");
   require(goldenPhase2Valid(mlo) && !goldenPhase2Valid(mhi),"validation flips exactly at the pop boundary");
  }
 }
 // --- The damage zone: byte-identical lock on the untouched ring ---
 {
  // Exact orbit values, captured from the untouched geometry (near
  // 1e-6: libm sin/cos may differ by 1 ulp across platforms).
  const struct { std::uint64_t t; int f; float x; float z; } orbitPins[]={
   {0,0,0.949999988f,0.f},{0,1,0.475162446f,0.736037672f},{0,2,-0.47467497f,0.736289442f},
   {0,3,-0.949999809f,0.000503525313f},{0,4,-0.475649804f,-0.735785663f},{0,5,0.474187195f,-0.736540973f},
   {1,0,0.944767952f,0.089086093f},{15,0,-0.00399340969f,0.849992514f},
   {30,0,-0.949966431f,-0.00714603905f},{30,3,0.94997102f,0.0066427323f},
   {45,0,0.0119800605f,-0.849932432f},{59,0,0.946308494f,-0.0748606622f}};
  for(const auto& p:orbitPins) {
   require(near(GoldenChicken::flameX(p.f,p.t),p.x,1e-6f) && near(GoldenChicken::flameZ(p.f,p.t),p.z,1e-6f),"an orbit point keeps its captured value");
  }
  // Wraparound: the orbit repeats every 60 ticks, bit-identically.
  for(int f=0;f<6;f++) {
   require(GoldenChicken::flameX(f,60)==GoldenChicken::flameX(f,0) && GoldenChicken::flameZ(f,60)==GoldenChicken::flameZ(f,0),"the orbit repeats at tick 60");
   require(GoldenChicken::flameX(f,601)==GoldenChicken::flameX(f,1) && GoldenChicken::flameZ(f,601)==GoldenChicken::flameZ(f,1),"the orbit repeats at tick 601");
  }
  // The contact rule over a grid: contact iff within 0.5 of an orbit
  // point, computed from the live orbit values (same binary, same
  // libm) so the rule itself is pinned exactly.
  {
   auto b=chickenAt(2,0.f,0.f); // phase 2, grounded, no ring impact
   for(std::uint64_t t:{0ull,30ull,59ull}) {
    for(int ix=0;ix<25;ix++) for(int iz=0;iz<25;iz++) {
     const float px=-1.5f+static_cast<float>(ix)*0.125f, pz=-1.5f+static_cast<float>(iz)*0.125f;
     bool expect=false;
     for(int f=0;f<6;f++) {
      const float dx=px-(b.x+GoldenChicken::flameX(f,t)), dz=pz-(b.z+GoldenChicken::flameZ(f,t));
      if(dx*dx+dz*dz<=.25f) expect=true;
     }
     require(b.flameContact(px,pz,t)==expect,"flameContact matches the orbit-disc rule on the grid");
    }
    // Boundary probes: 0.5 out from orbit point 0, all 4 ways, plus
    // just inside, just outside, and the point itself.
    const float ox=b.x+GoldenChicken::flameX(0,t), oz=b.z+GoldenChicken::flameZ(0,t);
    const float probes[][2]={{ox+0.5f,oz},{ox-0.5f,oz},{ox,oz+0.5f},{ox,oz-0.5f},{ox+0.499f,oz},{ox+0.501f,oz},{ox,oz}};
    for(const auto& pr:probes) {
     bool expect=false;
     for(int f=0;f<6;f++) {
      const float dx=pr[0]-(b.x+GoldenChicken::flameX(f,t)), dz=pr[1]-(b.z+GoldenChicken::flameZ(f,t));
      if(dx*dx+dz*dz<=.25f) expect=true;
     }
     require(b.flameContact(pr[0],pr[1],t)==expect,"flameContact matches the orbit-disc rule at the boundary");
    }
   }
  }
  // Guards: every exclusion, plus the height boundary.
  {
   auto b=chickenAt(2,0.f,0.f);
   const float ox=b.x+GoldenChicken::flameX(0,0), oz=b.z+GoldenChicken::flameZ(0,0);
   require(b.flameContact(ox,oz,0),"contact at an orbit point");
   auto p1=b; p1.phase=1; require(!p1.flameContact(ox,oz,0),"no contact in phase 1");
   auto p3=b; p3.phase=3; require(!p3.flameContact(ox,oz,0),"no contact in phase 3");
   auto ri=b; ri.ringImpact=true; require(!ri.flameContact(ox,oz,0),"no contact during ring impact");
   auto tr=b; tr.state=BossState::Transition; require(!tr.flameContact(ox,oz,0),"no contact during a transition");
   auto df=b; df.state=BossState::Defeated; require(!df.flameContact(ox,oz,0),"no contact when defeated");
   auto h5=b; h5.height=0.5f; require(h5.flameContact(ox,oz,0),"contact at height 0.5 exactly");
   auto h51=b; h51.height=0.51f; require(!h51.flameContact(ox,oz,0),"no contact above height 0.5");
   require(!b.flameContact(2.f,0.f,0) && !b.flameContact(0.f,2.f,0) && !b.flameContact(-2.f,2.f,0) && !b.flameContact(3.f,3.f,0),"no contact far from the ring");
  }
 }
 // --- The accepted consequence: damage without visuals at the ring,
 // visuals without damage at the body (Boss 2026-11-16) ---
 {
  auto b=chickenAt(2,0.f,0.f);
  for(std::uint64_t t:{0ull,30ull,59ull}) {
   const auto m=buildAnimePhoenixModel(b,600,static_cast<int>(t),0.f,false);
   auto nearestFlame=[&](float px,float pz) {
    float best=1e9f;
    for(int f=0;f<6;f++) for(const auto& v:m.parts[static_cast<std::size_t>(f)].mesh.vertices) {
     const float dx=v.x-px, dz=v.z-pz;
     best=std::min(best,std::sqrt(dx*dx+dz*dz));
    }
    return best;
   };
   // Ring side: a point at radius 1.2 in an orbit-point direction
   // takes damage, but no flame vertex is near it.
   for(int f=0;f<6;f++) {
    const float ox=GoldenChicken::flameX(f,t), oz=GoldenChicken::flameZ(f,t);
    const float r=std::sqrt(ox*ox+oz*oz);
    const float px=1.2f*ox/r, pz=1.2f*oz/r;
    require(b.flameContact(px,pz,t),"a ring point at radius 1.2 takes damage");
    require(nearestFlame(px,pz)>0.3f,"no flame visual is near that ring point (accepted consequence)");
   }
   // Body side: the flanks and the centre carry flame visuals but
   // take no damage.
   const float flanks[][2]={{0.3f,0.f},{-0.3f,0.f},{0.f,0.3f},{0.f,-0.3f}};
   for(const auto& fl:flanks) {
    require(!b.flameContact(fl[0],fl[1],t),"no damage at a body flank");
    require(nearestFlame(fl[0],fl[1])<0.35f,"flame visuals coat the body flank");
   }
   require(!b.flameContact(0.f,0.f,t),"no damage at the body centre");
  }
 }
 // --- Cutscene interplay: the shroud renders on the right beats ---
 {
  auto boss=chickenAt(2,0.f,0.f); boss.phase=1; // gameplay phase 1
  auto render=[&](const TransitionCutscene& cc,int gameplayPhase,int ticks) {
   return buildTransitionChickenModel(boss,600,ticks,0.f,600,cc.renderPhase(gameplayPhase),cc.wingsRaised(),cc.renderYOffset());
  };
  // P1 to P2, grounded: Fall (settle) -> Summon -> Transform -> QTE.
  TransitionCutscene c;
  c.begin(1,0.f,0.f,idle());
  require(c.beat==TransitionBeat::Fall,"the cutscene starts in Fall");
  require(flamePartCount(render(c,1,600))==0,"no flames during the P1 to P2 fall");
  while(c.beat!=TransitionBeat::Summon) require(!c.step(idle(),1),"stepping to Summon");
  require(c.wingsRaised(),"wings raised during Summon");
  require(flamePartCount(render(c,1,600))==0,"no flames during Summon (the coating is the Transform beat)");
  while(c.beat!=TransitionBeat::Transform) require(!c.step(idle(),1),"stepping to Transform");
  {
   const auto m=render(c,1,600);
   require(flamePartCount(m)==6,"the shroud renders during Transform");
   for(int f=0;f<6;f++) {
    require(m.parts[static_cast<std::size_t>(f)].mesh.vertices.size()==72,"transform-beat flame parts are shroud clusters");
    require(near(partMinY(m.parts[static_cast<std::size_t>(f)]),expectBaseY(f,600),1e-6f),"transform-beat flame bases follow the bob formula");
   }
  }
  while(c.beat!=TransitionBeat::Qte) c.step(idle(),1);
  require(flamePartCount(render(c,1,600))==6,"the shroud renders once the QTE is live");
  // Skip from Summon snaps the transformation complete: flames present.
  TransitionCutscene s;
  s.begin(1,0.f,0.f,idle());
  while(s.beat!=TransitionBeat::Summon) s.step(idle(),1);
  auto skipIn=idle(); skipIn[0].aimHold=true;
  require(s.step(skipIn,1),"a fresh edge skips the beats");
  require(s.beat==TransitionBeat::Qte && s.skipped,"the skip lands on the QTE");
  require(flamePartCount(render(s,1,600))==6,"a skipped cutscene shows the shroud");
  // P2 to P3: flames render through the fall and the sink, then gone.
  boss.phase=2;
  TransitionCutscene d;
  d.begin(2,0.f,0.f,idle());
  require(flamePartCount(render(d,2,600))==6,"flames render during the P2 to P3 fall");
  while(d.beat!=TransitionBeat::Sink) d.step(idle(),1);
  require(d.wellActive(),"the well is active during Sink");
  while(d.beatTicks<30) d.step(idle(),1); // mid-sink, duration 60
  {
   const float off=d.renderYOffset();
   require(off<0.f,"the sink offset is negative mid-sink");
   const auto m=render(d,2,600);
   require(flamePartCount(m)==6,"the shroud renders during the sink");
   for(int f=0;f<6;f++) require(near(partMinY(m.parts[static_cast<std::size_t>(f)]),expectBaseY(f,600)+off,1e-6f),"sink flame bases shift by exactly yOffset");
  }
  while(d.beat!=TransitionBeat::Emerge) d.step(idle(),1);
  require(flamePartCount(render(d,2,600))==0,"no flames once phase 3 emerges");
  // Fall from flight height: the offset composes with height-fixed flames.
  {
   auto fly=chickenAt(2,0.f,0.f); fly.phase=2; fly.height=1.8f;
   TransitionCutscene f;
   f.begin(2,1.8f,1.8f,idle());
   while(f.beatTicks<20) f.step(idle(),1); // mid-fall, duration 45
   const float off=f.renderYOffset();
   const auto m=buildTransitionChickenModel(fly,600,600,0.f,600,f.renderPhase(2),f.wingsRaised(),off);
   require(flamePartCount(m)==6,"flames render during the fall from flight height");
   for(int ff=0;ff<6;ff++) require(near(partMinY(m.parts[static_cast<std::size_t>(ff)]),expectBaseY(ff,600)+off,1e-6f),"falling flame bases shift by exactly yOffset");
  }
  // Inactive: the transition helper is exactly buildChickenModel.
  TransitionCutscene off;
  require(!off.active(),"the fresh runner is inactive");
  const auto tm=buildTransitionChickenModel(boss,600,600,0.f,600,off.renderPhase(2),off.wingsRaised(),off.renderYOffset());
  const auto dm=buildChickenModel(boss,600,600,0.f,false,600);
  require(modelIdentical(tm,dm),"the inactive transition render equals the fight model");
 }
 std::cout<<checks<<" amaterasu flame checks passed\n";
 return 0;
}

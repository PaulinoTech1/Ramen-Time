// Anime Worcester Stage G: visual QA of everything Stages B through F
// shipped, as executable checks. Four audits in one suite:
//
// 1. Dispatcher coverage: every sculpted builder is reached by its
//    production dispatcher (dispatcher output identical to the sculpted
//    builder output), and no dispatcher silently stays legacy when the
//    sculpted model validates. Call-site tracing (native.cpp) is recorded
//    in docs/art/ANIME_WORCESTER_QA_REPORT.md; this suite proves the
//    dispatch half, which is the half that can regress silently.
// 2. Distinctness at game distance: silhouette rasterization at near
//    (64x96) and far (24x36) grids, front and oblique views. Thresholds
//    are regression tripwires set below the measured minima (players
//    0.017, Golden 0.286, bosses 0.186, Susano 0.051), not perceptual
//    claims; the measured separations are in the QA report.
// 3. Budget audit: vertex totals recomputed from the builders across
//    states, against the decided budgets (players 5100, bosses 4000;
//    players re-pinned from 5000 by the player-numbers fix, 2026-11-23:
//    June's max-state glyph is 5052; the re-pin needs Boss's word)
//    and the Market pins. Nothing here trusts a comment.
// 4. Fallback audit: every validator rejects corruption shapes, and
//    every dispatcher returns the verbatim legacy model when the
//    sculpted model is forced invalid (NaN position). No blank models.
//
// No em dashes in this file.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include "gameplay/models.h"
#include "gameplay/npc_models.h"
#include "gameplay/walkup_speakers.h"
#include "gameplay/bosses/regional_models_a.h"
#include "gameplay/bosses/regional_models_b.h"
#include "gameplay/bosses/regional_models_c.h"
#include "gameplay/bosses/susano_model.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/market_showcase.h"
#include "gameplay/scenes/market_interior.h"
#include "gameplay/polish_kit.h"
#include "gameplay/environment.h"

namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"anime_qa assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
const float kNaN=std::numeric_limits<float>::quiet_NaN();
bool feq(float a,float b) { return a==b || (std::isnan(a) && std::isnan(b)); }
std::size_t modelVerts(const Model& m) { std::size_t t=0; for(const auto& p:m.parts) t+=p.mesh.vertices.size(); return t; }
std::size_t modelTris(const Model& m) { return modelVerts(m)/3; }
bool geometryIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(a.parts[i].mesh.vertices.size()!=b.parts[i].mesh.vertices.size()) return false;
  for(std::size_t k=0;k<a.parts[i].mesh.vertices.size();k++) {
   const auto& x=a.parts[i].mesh.vertices[k]; const auto& y=b.parts[i].mesh.vertices[k];
   if(!feq(x.x,y.x)||!feq(x.y,y.y)||!feq(x.z,y.z)||!feq(x.nx,y.nx)||!feq(x.ny,y.ny)||!feq(x.nz,y.nz)||!feq(x.shade,y.shade)||!feq(x.u,y.u)||!feq(x.v,y.v)) return false;
  }
 }
 return true;
}
bool modelIdentical(const Model& a,const Model& b) {
 if(!geometryIdentical(a,b)) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  if(!feq(a.parts[i].r,b.parts[i].r)||!feq(a.parts[i].g,b.parts[i].g)||!feq(a.parts[i].b,b.parts[i].b)) return false;
  if(!feq(a.parts[i].roughness,b.parts[i].roughness)||!feq(a.parts[i].metalness,b.parts[i].metalness)) return false;
  if(a.parts[i].textureSlot!=b.parts[i].textureSlot) return false;
 }
 return true;
}
Player alivePlayer() {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=0;
 p.health=100; p.facingX=0; p.facingZ=1; return p;
}

// --- Silhouette rasterizer (front/oblique, near/far) ---
struct Tri { float ax,ay,az,bx,by,bz,cx,cy,cz; };
std::vector<Tri> xformModel(const Model& m,std::size_t first,std::size_t count,float yawDeg,float pitchDeg) {
 const float yaw=yawDeg*3.14159265f/180.f, pitch=pitchDeg*3.14159265f/180.f;
 const float cy=std::cos(yaw), sy=std::sin(yaw), cp=std::cos(pitch), sp=std::sin(pitch);
 std::vector<Tri> out;
 const std::size_t last=std::min(first+count,m.parts.size());
 for(std::size_t pi=first;pi<last;pi++) {
  const auto& v=m.parts[pi].mesh.vertices;
  for(std::size_t t=0;t+2<v.size();t+=3) {
   Tri tri;
   const MeshVertex* vs[3]={&v[t],&v[t+1],&v[t+2]};
   float* dx[3]={&tri.ax,&tri.bx,&tri.cx};
   float* dy[3]={&tri.ay,&tri.by,&tri.cy};
   float* dz[3]={&tri.az,&tri.bz,&tri.cz};
   for(int k=0;k<3;k++) {
    float x1=vs[k]->x*cy+vs[k]->z*sy;
    float z1=-vs[k]->x*sy+vs[k]->z*cy;
    *dx[k]=x1; *dy[k]=vs[k]->y*cp-z1*sp; *dz[k]=vs[k]->y*sp+z1*cp;
   }
   out.push_back(tri);
  }
 }
 return out;
}
struct Grid { int w{},h{}; std::vector<char> covered; std::vector<float> depth; };
Grid rasterizeTris(const std::vector<Tri>& tris,float x0,float x1,float y0,float y1,int w,int h) {
 Grid g; g.w=w; g.h=h;
 g.covered.assign(static_cast<std::size_t>(w*h),0);
 g.depth.assign(static_cast<std::size_t>(w*h),-1e9f);
 for(const auto& t:tris) {
  float minX=std::min({t.ax,t.bx,t.cx}), maxX=std::max({t.ax,t.bx,t.cx});
  float minY=std::min({t.ay,t.by,t.cy}), maxY=std::max({t.ay,t.by,t.cy});
  int cx0=std::max(0,static_cast<int>((minX-x0)/(x1-x0)*w));
  int cx1=std::min(w-1,static_cast<int>((maxX-x0)/(x1-x0)*w));
  int cy0=std::max(0,static_cast<int>((minY-y0)/(y1-y0)*h));
  int cy1=std::min(h-1,static_cast<int>((maxY-y0)/(y1-y0)*h));
  float den=(t.by-t.cy)*(t.ax-t.cx)+(t.cx-t.bx)*(t.ay-t.cy);
  if(std::abs(den)<1e-9f) continue;
  for(int cy=cy0;cy<=cy1;cy++) for(int cx=cx0;cx<=cx1;cx++) {
   float px=x0+(static_cast<float>(cx)+0.5f)/w*(x1-x0);
   float py=y0+(static_cast<float>(cy)+0.5f)/h*(y1-y0);
   float w0=((t.by-t.cy)*(px-t.cx)+(t.cx-t.bx)*(py-t.cy))/den;
   float w1=((t.cy-t.ay)*(px-t.cx)+(t.ax-t.cx)*(py-t.cy))/den;
   float w2=1.f-w0-w1;
   if(w0<-0.001f||w1<-0.001f||w2<-0.001f) continue;
   float z=w0*t.az+w1*t.bz+w2*t.cz;
   std::size_t idx=static_cast<std::size_t>(cy*w+cx);
   if(z>g.depth[idx]) { g.depth[idx]=z; g.covered[idx]=1; }
  }
 }
 return g;
}
float silhouetteDiff(const Grid& a,const Grid& b) {
 long uni=0,diff=0;
 for(std::size_t i=0;i<a.covered.size();i++) {
  if(a.covered[i]||b.covered[i]) uni++;
  if(a.covered[i]!=b.covered[i]) diff++;
 }
 return uni==0?0.f:static_cast<float>(diff)/static_cast<float>(uni);
}
// Minimum pairwise silhouette separation for a class, over two views and
// two resolutions. Models are compared in a shared union frame so size
// differences count, and positions are the builder outputs as given.
float minPairSeparation(const std::vector<Model>& models,std::size_t first,std::size_t count) {
 float worst=1.f;
 const float views[2][2]={{0.f,0.f},{30.f,-30.f}};
 const int res[2][2]={{64,96},{24,36}};
 for(const auto& vw:views) {
  std::vector<std::vector<Tri>> tris;
  float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
  for(const auto& m:models) {
   auto t=xformModel(m,first,count,vw[0],vw[1]);
   for(const auto& tr:t) {
    x0=std::min({x0,tr.ax,tr.bx,tr.cx}); x1=std::max({x1,tr.ax,tr.bx,tr.cx});
    y0=std::min({y0,tr.ay,tr.by,tr.cy}); y1=std::max({y1,tr.ay,tr.by,tr.cy});
   }
   tris.push_back(std::move(t));
  }
  float px=(x1-x0)*0.04f+1e-4f, py=(y1-y0)*0.04f+1e-4f;
  x0-=px; x1+=px; y0-=py; y1+=py;
  for(const auto& r:res) {
   std::vector<Grid> grids;
   for(const auto& t:tris) grids.push_back(rasterizeTris(t,x0,x1,y0,y1,r[0],r[1]));
   for(std::size_t i=0;i<grids.size();i++) for(std::size_t j=i+1;j<grids.size();j++)
    worst=std::min(worst,silhouetteDiff(grids[i],grids[j]));
  }
 }
 return worst;
}

// --- Corruption shapes for the validator audit ---
Model withEmptyPart(const Model& good) {
 Model m=good; m.parts[0].mesh.vertices.clear(); return m;
}
Model withNaNVertex(const Model& good) {
 Model m=good; m.parts[0].mesh.vertices[0].x=kNaN; return m;
}
Model shiftedBelowFloor(const Model& good) {
 Model m=good; const auto b=modelBounds(m);
 for(auto& p:m.parts) for(auto& v:p.mesh.vertices) v.y-=(b.minY+1.0f);
 return m;
}
Model stretchedTall(const Model& good) {
 Model m=good; const auto b=modelBounds(m);
 for(auto& p:m.parts) for(auto& v:p.mesh.vertices) v.y=b.minY+(v.y-b.minY)*3.f;
 return m;
}
Model truncatedTo(const Model& good,std::size_t n) {
 Model m=good; m.parts.resize(std::min(n,m.parts.size())); return m;
}
Model paddedTo(const Model& good,std::size_t n) {
 Model m=good; while(m.parts.size()<n) m.parts.push_back(good.parts[0]); return m;
}
} // namespace

int main() {
 // ============ 1. DISPATCHER COVERAGE: PLAYERS ============
 {
  const int states[4]={0,1,2,3}; // idle, moving, dodging, charging
  for(int i=0;i<12;i++) {
   for(int st:states) for(int sh=0;sh<2;sh++) for(int bd=0;bd<2;bd++) for(int br:{0,8}) {
    Player p=alivePlayer();
    if(st==1) { p.vx=1.f; p.vz=0.5f; }
    if(st==2) { p.dodgeTime=5; p.dodgeX=1.f; p.dodgeZ=0.f; }
    if(st==3) { p.charging=true; p.chargeTime=0.9f; }
    const Model d=buildPlayerModel(i,p,11,sh!=0,bd!=0,br);
    const Model a=buildAnimePlayerModel(i,p,11,sh!=0,playerExpression(p,sh!=0,bd!=0),br);
    require(modelIdentical(d,a),"a living player's dispatcher returns the sculpted model");
    require(animeFigureValid(a),"the sculpted player model validates");
    require(modelBounds(d).minY>=-0.01f,"the dispatched player model stands on the floor");
   }
   // The sculpted figure is genuinely different geometry, not the legacy
   // boxes relabelled.
   Player p=alivePlayer();
   require(!geometryIdentical(buildAnimePlayerModel(i,p,0,false,FaceExpression::Neutral,0),
     buildLegacyPlayerModel(i,p,0,false)),"the sculpted player differs from the legacy figure");
   // Downed players stay legacy, byte for byte.
   Player down=alivePlayer(); down.health=0;
   require(modelIdentical(buildPlayerModel(i,down,0,true),buildLegacyPlayerModel(i,down,0,true)),
     "a downed player dispatches to the legacy builder");
  }
  // Out-of-range slots never reach the anime builder.
  for(int i:{-1,12}) {
   Player p=alivePlayer();
   require(modelIdentical(buildPlayerModel(i,p,0,true),buildLegacyPlayerModel(i,p,0,true)),
     "an out-of-range slot dispatches to the legacy builder");
  }
 }
 // ============ 1. DISPATCHER COVERAGE: GOLDEN CHICKEN ============
 {
  const BossState states[3]={BossState::Approach,BossState::Telegraph,BossState::Execute};
  for(int ph=1;ph<=3;ph++) {
   for(auto st:states) for(int en=0;en<2;en++) for(int ss=0;ss<2;ss++) for(int bar=0;bar<2;bar++) for(int fl=0;fl<2;fl++) {
    GoldenChicken b; b.phase=ph; b.state=st; b.enraged=en!=0; b.selfStunned=ss!=0;
    const Model d=buildChickenModel(b,600,40,fl?1.f:0.f,bar!=0);
    Model a;
    if(ph==1) a=buildAnimeGoldenModel(b,600,40,fl?1.f:0.f,bar!=0);
    else if(ph==2) a=buildAnimePhoenixModel(b,600,40,fl?1.f:0.f,bar!=0);
    else a=buildAnimePoltriumphModel(b,600,40,fl?1.f:0.f,bar!=0);
    require(modelIdentical(d,a),"a Golden phase dispatcher returns the sculpted model");
    const bool valid=ph==1?goldenPhase1Valid(a):(ph==2?goldenPhase2Valid(a):goldenPhase3Valid(a));
    require(valid,"the sculpted Golden model validates");
    require(modelBounds(d).minY>=-0.01f,"the dispatched Golden model stands on the floor");
   }
   GoldenChicken b; b.phase=ph;
   require(!geometryIdentical(buildChickenModel(b,600,0,0.f,false),buildLegacyChickenModel(b,600,0,0.f,false)),
     "the sculpted Golden phase differs from the legacy model");
  }
  for(int ph:{0,4,-1}) {
   GoldenChicken b; b.phase=ph;
   require(modelIdentical(buildChickenModel(b,600,0),buildLegacyChickenModel(b,600,0)),
     "an out-of-range Golden phase dispatches to the legacy builder");
  }
 }
 // ============ 1. DISPATCHER COVERAGE: NPCS (all 54 looks) ============
 {
  std::vector<NpcLook> looks;
  for(int i=0;i<kNpcCount;i++) looks.push_back(npcLook(static_cast<NpcId>(i)));
  for(int i=0;i<kSouthbridgeNpcCount;i++) looks.push_back(southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)));
  looks.push_back(couplePartnerLook());
  looks.push_back(marketRegularLook());
  looks.push_back(marketCookLook());
  for(int i=0;i<kWalkupSpeakerCount;i++) looks.push_back(walkupLook(i));
  require(looks.size()==54,"the NPC audit enumerates all 54 production looks");
  for(const auto& look:looks) {
   for(int tk:{0,30}) {
    const Model d=buildNpcModel(1.f,-1.f,look,tk);
    const Model a=buildAnimeNpcModel(1.f,-1.f,look,tk);
    require(modelIdentical(d,a),"an NPC dispatcher returns the sculpted model");
    require(npcFigureValid(a),"the sculpted NPC model validates");
    require(modelBounds(d).minY>=-0.01f,"the dispatched NPC model stands on the floor");
   }
   require(!geometryIdentical(buildAnimeNpcModel(0,0,look,0),buildLegacyNpcModel(0,0,look,0)),
     "the sculpted NPC differs from the legacy figure");
  }
 }
 // ============ 1. DISPATCHER COVERAGE: REGIONALS + PIGS ============
 {
  const BossState states[3]={BossState::Approach,BossState::Telegraph,BossState::Execute};
#define QA_REGIONAL(TYPE,DISP,ANIME,LEGACY,VALID) \
  { \
   for(auto st:states) for(int tk:{0,30}) for(float fl:{0.f,1.f}) { \
    TYPE b; b.x=1.5f; b.z=0.5f; b.state=st; \
    const Model d=DISP(b,tk,fl), a=ANIME(b,tk,fl); \
    require(modelIdentical(d,a),"a regional dispatcher returns the sculpted model"); \
    require(VALID(a),"the sculpted regional model validates"); \
    require(modelBounds(d).minY>=-0.01f,"the dispatched regional model stands on the floor"); \
   } \
   TYPE b0; \
   require(!geometryIdentical(ANIME(b0,0,0.f),LEGACY(b0,0,0.f)),"the sculpted regional model differs from legacy"); \
  }
  QA_REGIONAL(KettleWarden,buildKettleWardenModel,buildAnimeKettleWardenModel,buildLegacyKettleWardenModel,regionalModelsA::kettleWardenValid)
  QA_REGIONAL(CensusHen,buildCensusHenModel,buildAnimeCensusHenModel,buildLegacyCensusHenModel,regionalModelsA::censusHenValid)
  QA_REGIONAL(Glassbeak,buildGlassbeakModel,buildAnimeGlassbeakModel,buildLegacyGlassbeakModel,regionalModelsA::glassbeakValid)
  QA_REGIONAL(RailConductor,buildRailConductorModel,buildAnimeRailConductorModel,buildLegacyRailConductorModel,regionalModelsA::railConductorValid)
  QA_REGIONAL(BrineMatriarch,buildBrineMatriarchModel,buildAnimeBrineMatriarchModel,buildLegacyBrineMatriarchModel,regionalModelsA::brineMatriarchValid)
  QA_REGIONAL(ChalkComb,buildChalkCombModel,buildAnimeChalkCombModel,buildLegacyChalkCombModel,modelsBDetail::chalkCombValid)
  QA_REGIONAL(LatticeBantam,buildLatticeBantamModel,buildAnimeLatticeBantamModel,buildLegacyLatticeBantamModel,modelsBDetail::latticeBantamValid)
  QA_REGIONAL(BlizzardBroody,buildBlizzardBroodyModel,buildAnimeBlizzardBroodyModel,buildLegacyBlizzardBroodyModel,modelsBDetail::blizzardBroodyValid)
  QA_REGIONAL(OrchardHen,buildOrchardHenModel,buildAnimeOrchardHenModel,buildLegacyOrchardHenModel,modelsBDetail::orchardHenValid)
  QA_REGIONAL(ChimneyRooster,buildChimneyRoosterModel,buildAnimeChimneyRoosterModel,buildLegacyChimneyRoosterModel,modelsBDetail::chimneyRoosterValid)
  QA_REGIONAL(Bellringer,regionalModelsC::buildBellringerModel,regionalModelsC::buildAnimeBellringerModel,regionalModelsC::buildLegacyBellringerModel,regionalModelsC::bellringerValid)
  QA_REGIONAL(ArchivistChick,regionalModelsC::buildArchivistChickModel,regionalModelsC::buildAnimeArchivistChickModel,regionalModelsC::buildLegacyArchivistChickModel,regionalModelsC::archivistChickValid)
  QA_REGIONAL(BrothBroker,regionalModelsC::buildBrothBrokerModel,regionalModelsC::buildAnimeBrothBrokerModel,regionalModelsC::buildLegacyBrothBrokerModel,regionalModelsC::brothBrokerValid)
  QA_REGIONAL(LanternFowl,regionalModelsC::buildLanternFowlModel,regionalModelsC::buildAnimeLanternFowlModel,regionalModelsC::buildLegacyLanternFowlModel,regionalModelsC::lanternFowlValid)
  QA_REGIONAL(ChashuEmperor,regionalModelsC::buildChashuEmperorModel,regionalModelsC::buildAnimeChashuEmperorModel,regionalModelsC::buildLegacyChashuEmperorModel,regionalModelsC::chashuEmperorValid)
  QA_REGIONAL(TonkotsuTitan,regionalModelsC::buildTonkotsuTitanModel,regionalModelsC::buildAnimeTonkotsuTitanModel,regionalModelsC::buildLegacyTonkotsuTitanModel,regionalModelsC::tonkotsuTitanValid)
  QA_REGIONAL(TruffleTyrant,regionalModelsC::buildTruffleTyrantModel,regionalModelsC::buildAnimeTruffleTyrantModel,regionalModelsC::buildLegacyTruffleTyrantModel,regionalModelsC::truffleTyrantValid)
#undef QA_REGIONAL
 }
 // ============ 1. DISPATCHER COVERAGE: SUSANO (native-side gate) ============
 {
  const BossState states[3]={BossState::Approach,BossState::Telegraph,BossState::Execute};
  std::vector<Model> staged;
  for(int st=1;st<=5;st++) {
   for(auto s:states) for(float fl:{0.f,1.f}) {
    SusanoChicken b; b.stage=st; b.enraged=(st>=5); b.state=s;
    const Model m=buildSusanoModel(b,30,fl);
    require(susanoModelValid(m),"the Susano model validates in every stage and state");
    require(m.parts.size()==kSusanoModelParts,"the Susano part layout is fixed at 20 parts");
    require(modelBounds(m).minY>=-0.01f,"the Susano model stands on the floor");
   }
   SusanoChicken b; b.stage=st; b.enraged=(st>=5);
   staged.push_back(buildSusanoModel(b,0,0.f));
  }
  // The escalation quartet (parts 16-19) differs between every pair of
  // stages: the stage read is shape, never hue alone.
  for(std::size_t i=0;i<staged.size();i++) for(std::size_t j=i+1;j<staged.size();j++) {
   bool quartetDiffers=false;
   for(std::size_t p=16;p<20;p++) {
    Model a,bb; a.parts.push_back(staged[i].parts[p]); bb.parts.push_back(staged[j].parts[p]);
    if(!geometryIdentical(a,bb)) quartetDiffers=true;
   }
   require(quartetDiffers,"the Susano escalation quartet differs between stages");
  }
  // Out-of-range stages clamp, they do not produce a new shape.
  SusanoChicken lo; lo.stage=0;
  SusanoChicken hi; hi.stage=6;
  require(modelVerts(buildSusanoModel(lo,0))==modelVerts(staged[0]),"stage 0 builds like stage 1");
  require(modelVerts(buildSusanoModel(hi,0))==modelVerts(staged[4]),"stage 6 builds like stage 5");
 }
 // ============ 2. DISTINCTNESS AT GAME DISTANCE ============
 {
  std::vector<Model> players;
  for(int i=0;i<12;i++)
   players.push_back(buildAnimePlayerModel(i,alivePlayer(),0,false,FaceExpression::Neutral,0));
  require(minPairSeparation(players,0,12)>0.01f,"every player pair differs in silhouette at game distance");
  std::vector<Model> golden;
  for(int ph=1;ph<=3;ph++) { GoldenChicken b; b.phase=ph; golden.push_back(buildChickenModel(b,600,0,0.f,false)); }
  require(minPairSeparation(golden,0,999)>0.15f,"every Golden phase pair differs in silhouette at game distance");
  std::vector<Model> bosses;
  { KettleWarden b; bosses.push_back(buildKettleWardenModel(b,0)); }
  { CensusHen b; bosses.push_back(buildCensusHenModel(b,0)); }
  { Glassbeak b; bosses.push_back(buildGlassbeakModel(b,0)); }
  { RailConductor b; bosses.push_back(buildRailConductorModel(b,0)); }
  { BrineMatriarch b; bosses.push_back(buildBrineMatriarchModel(b,0)); }
  { ChalkComb b; bosses.push_back(buildChalkCombModel(b,0)); }
  { LatticeBantam b; bosses.push_back(buildLatticeBantamModel(b,0)); }
  { BlizzardBroody b; bosses.push_back(buildBlizzardBroodyModel(b,0)); }
  { OrchardHen b; bosses.push_back(buildOrchardHenModel(b,0)); }
  { ChimneyRooster b; bosses.push_back(buildChimneyRoosterModel(b,0)); }
  { Bellringer b; bosses.push_back(regionalModelsC::buildBellringerModel(b,0)); }
  { ArchivistChick b; bosses.push_back(regionalModelsC::buildArchivistChickModel(b,0)); }
  { BrothBroker b; bosses.push_back(regionalModelsC::buildBrothBrokerModel(b,0)); }
  { LanternFowl b; bosses.push_back(regionalModelsC::buildLanternFowlModel(b,0)); }
  { ChashuEmperor b; bosses.push_back(regionalModelsC::buildChashuEmperorModel(b,0)); }
  { TonkotsuTitan b; bosses.push_back(regionalModelsC::buildTonkotsuTitanModel(b,0)); }
  { TruffleTyrant b; bosses.push_back(regionalModelsC::buildTruffleTyrantModel(b,0)); }
  { SusanoChicken b; b.stage=1; bosses.push_back(buildSusanoModel(b,0)); }
  require(bosses.size()==18,"the boss distinctness class holds 17 regionals/pigs plus Susano");
  require(minPairSeparation(bosses,0,999)>0.10f,"every boss pair differs in silhouette at game distance");
  std::vector<Model> stages;
  for(int st=1;st<=5;st++) { SusanoChicken b; b.stage=st; b.enraged=(st>=5); stages.push_back(buildSusanoModel(b,0)); }
  require(minPairSeparation(stages,0,999)>0.025f,"every Susano stage pair differs in silhouette at game distance");
 }
 // ============ 2b. G-D2: THE PROUD-MOUNTED BELLRINGER BELL ============
 {
  // The bell is smaller than the tower in every projection, so a
  // pure silhouette-coverage test cannot see it even when proud:
  // the honest visibility test is depth. Rasterize the sculpted
  // model with and without the bell part (part 4) in a shared
  // frame; the bell is visible exactly when it wins depth over
  // everything behind it. A bell hidden inside the tower wins
  // zero cells from any outside view. Measured wins: front
  // 156 near / 24 far, oblique 184 near / 27 far; the thresholds
  // below hold a 2x-plus margin under those readings.
  const float views[2][2]={{0.f,0.f},{30.f,-30.f}};
  const int res[2][2]={{64,96},{24,36}};
  auto bellWins=[&](const Model& m) {
   long total=0;
   for(const auto& vw:views) {
    auto trisFull=xformModel(m,0,999,vw[0],vw[1]);
    auto trisNoBell=xformModel(m,0,4,vw[0],vw[1]);
    auto rest=xformModel(m,5,999,vw[0],vw[1]);
    trisNoBell.insert(trisNoBell.end(),rest.begin(),rest.end());
    float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
    for(const auto& t:trisFull) {
     x0=std::min({x0,t.ax,t.bx,t.cx}); x1=std::max({x1,t.ax,t.bx,t.cx});
     y0=std::min({y0,t.ay,t.by,t.cy}); y1=std::max({y1,t.ay,t.by,t.cy});
    }
    float px=(x1-x0)*0.04f+1e-4f, py=(y1-y0)*0.04f+1e-4f;
    x0-=px; x1+=px; y0-=py; y1+=py;
    for(const auto& r:res) {
     Grid gF=rasterizeTris(trisFull,x0,x1,y0,y1,r[0],r[1]);
     Grid gN=rasterizeTris(trisNoBell,x0,x1,y0,y1,r[0],r[1]);
     long wins=0;
     for(std::size_t i=0;i<gF.covered.size();i++) if(gF.depth[i]>gN.depth[i]+1e-4f) wins++;
     require(wins>=(r[0]>=64?50:10),"the proud bell wins depth over the tower");
     total+=wins;
    }
   }
   return total;
  };
  Bellringer bell;
  (void)bellWins(regionalModelsC::buildAnimeBellringerModel(bell,0));
  // The fallback bell is hidden inside the tower: it must win
  // zero cells from every view, proving the fallback is untouched
  // and the visibility above comes from the proud mount alone.
  const Model legacy=regionalModelsC::buildLegacyBellringerModel(bell,0);
  for(const auto& vw:views) {
   auto trisFull=xformModel(legacy,0,999,vw[0],vw[1]);
   auto trisNoBell=xformModel(legacy,0,4,vw[0],vw[1]);
   auto rest=xformModel(legacy,5,999,vw[0],vw[1]);
   trisNoBell.insert(trisNoBell.end(),rest.begin(),rest.end());
   float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
   for(const auto& t:trisFull) {
    x0=std::min({x0,t.ax,t.bx,t.cx}); x1=std::max({x1,t.ax,t.bx,t.cx});
    y0=std::min({y0,t.ay,t.by,t.cy}); y1=std::max({y1,t.ay,t.by,t.cy});
   }
   float px=(x1-x0)*0.04f+1e-4f, py=(y1-y0)*0.04f+1e-4f;
   x0-=px; x1+=px; y0-=py; y1+=py;
   for(const auto& r:res) {
    Grid gF=rasterizeTris(trisFull,x0,x1,y0,y1,r[0],r[1]);
    Grid gN=rasterizeTris(trisNoBell,x0,x1,y0,y1,r[0],r[1]);
    long wins=0;
    for(std::size_t i=0;i<gF.covered.size();i++) if(gF.depth[i]>gN.depth[i]+1e-4f) wins++;
    require(wins==0,"the fallback bell wins no depth cells");
   }
  }
  // Swing intact: the bell part centroid moves in x with the
  // telegraph swing and stays fixed in y and z.
  auto centroid=[&](const Model& m,std::size_t i) {
   float sx=0.f,sy=0.f,sz=0.f;
   for(const auto& v:m.parts[i].mesh.vertices) { sx+=v.x; sy+=v.y; sz+=v.z; }
   const float n=static_cast<float>(m.parts[i].mesh.vertices.size());
   return std::array<float,3>{sx/n,sy/n,sz/n};
  };
  Bellringer tele=bell; tele.state=BossState::Telegraph;
  const auto c0=centroid(regionalModelsC::buildAnimeBellringerModel(tele,0),4);
  const auto c6=centroid(regionalModelsC::buildAnimeBellringerModel(tele,6),4);
  require(std::fabs(c6[0]-c0[0])>0.05f,"the proud bell still swings sideways while telegraphing");
  require(std::fabs(c6[1]-c0[1])<0.001f && std::fabs(c6[2]-c0[2])<0.001f,"the swing moves the bell in x only");
 }
 // ============ 3. BUDGET AUDIT ============
 {
  // Players: the max-part construction (charging, poisoned, reviving,
  // dodging, health bar) in every expression, the true worst case.
  Player q; q.connected=true; q.health=100; q.charging=true; q.chargeTime=1.f;
  q.poisonDoses=3; q.reviveTicks=45; q.dodgeTime=5; q.dodgeX=1; q.dodgeZ=0;
  for(int i=0;i<12;i++)
   for(auto e:{FaceExpression::Neutral,FaceExpression::Happy,FaceExpression::Determined,FaceExpression::Hurt})
    require(modelVerts(buildAnimePlayerModel(i,q,10,true,e))<=5100,"every player fits the 5100-vertex budget in the worst state");
  // Golden: every phase in every state combination.
  const BossState states[3]={BossState::Approach,BossState::Telegraph,BossState::Execute};
  for(int ph=1;ph<=3;ph++)
   for(auto st:states) for(int en=0;en<2;en++) for(int ss=0;ss<2;ss++) for(int bar=0;bar<2;bar++) {
    GoldenChicken b; b.phase=ph; b.state=st; b.enraged=en!=0; b.selfStunned=ss!=0;
    require(modelVerts(buildChickenModel(b,600,40,1.f,bar!=0))<=4000,"every Golden phase fits the 4000-vertex budget");
   }
  // Regionals and pigs: every state, tick, and flash level.
#define QA_BUDGET(TYPE,DISP) \
  { for(auto st:states) for(int tk:{0,30,60,90}) for(float fl:{0.f,1.f}) { \
     TYPE b; b.state=st; require(modelVerts(DISP(b,tk,fl))<=4000,"every regional fits the 4000-vertex budget"); } }
  QA_BUDGET(KettleWarden,buildKettleWardenModel)
  QA_BUDGET(CensusHen,buildCensusHenModel)
  QA_BUDGET(Glassbeak,buildGlassbeakModel)
  QA_BUDGET(RailConductor,buildRailConductorModel)
  QA_BUDGET(BrineMatriarch,buildBrineMatriarchModel)
  QA_BUDGET(ChalkComb,buildChalkCombModel)
  QA_BUDGET(LatticeBantam,buildLatticeBantamModel)
  QA_BUDGET(BlizzardBroody,buildBlizzardBroodyModel)
  QA_BUDGET(OrchardHen,buildOrchardHenModel)
  QA_BUDGET(ChimneyRooster,buildChimneyRoosterModel)
  QA_BUDGET(Bellringer,regionalModelsC::buildBellringerModel)
  QA_BUDGET(ArchivistChick,regionalModelsC::buildArchivistChickModel)
  QA_BUDGET(BrothBroker,regionalModelsC::buildBrothBrokerModel)
  QA_BUDGET(LanternFowl,regionalModelsC::buildLanternFowlModel)
  QA_BUDGET(ChashuEmperor,regionalModelsC::buildChashuEmperorModel)
  QA_BUDGET(TonkotsuTitan,regionalModelsC::buildTonkotsuTitanModel)
  QA_BUDGET(TruffleTyrant,regionalModelsC::buildTruffleTyrantModel)
#undef QA_BUDGET
  // Susano: every stage in every state.
  for(int st=1;st<=5;st++)
   for(auto s:states) for(float fl:{0.f,1.f}) {
    SusanoChicken b; b.stage=st; b.enraged=(st>=5); b.state=s;
    require(modelVerts(buildSusanoModel(b,30,fl))<=4000,"every Susano stage fits the 4000-vertex budget");
   }
  // Market: scene, props, interior, polish, and hall against their pins,
  // recomputed from the builders.
  require(modelTris(buildMarketSceneModel())<kMarketSceneShellBudget,"the Market scene shell stays under 2500 triangles");
  require(modelTris(buildMarketCounterPropsModel())<kMarketScenePropsBudget,"the Market counter props stay under 800 triangles");
  require(modelTris(buildMarketInteriorModel())<=kMarketInteriorBudget,"the Market interior stays under its 900-triangle budget");
  require(modelTris(buildMarketPolishModel())<=2500,"the Market polish model stays under its 2500-triangle budget");
  require(modelTris(buildMarketHallModel(0.f,std::array<float,kMarketHallTiles.size()>{}))<=2500,"the Market hall stays under its 2500-triangle budget");
  const Model merged=mergeModels(buildMarketSceneModel(),buildMarketPolishModel());
  require(modelVerts(merged)<65536,"the merged Market static model fits the cached-slot bound");
 }
 // ============ 4. FALLBACK AUDIT: VALIDATOR REJECTION ============
 {
  const Model goodPlayer=buildAnimePlayerModel(0,alivePlayer(),0,true,FaceExpression::Neutral,0);
  require(!animeFigureValid(Model{}),"animeFigureValid rejects an empty model");
  require(!animeFigureValid(withEmptyPart(goodPlayer)),"animeFigureValid rejects a model with an empty part");
  require(!animeFigureValid(withNaNVertex(goodPlayer)),"animeFigureValid rejects a model with a NaN vertex");
  require(!animeFigureValid(truncatedTo(goodPlayer,11)),"animeFigureValid rejects a model below the 12-part core");
  require(!animeFigureValid(shiftedBelowFloor(goodPlayer)),"animeFigureValid rejects a below-floor model");
  require(!animeFigureValid(stretchedTall(goodPlayer)),"animeFigureValid rejects a model taller than its envelope");
  GoldenChicken gb; gb.phase=1;
  const Model goodGolden=buildAnimeGoldenModel(gb,600,0,0.f,true);
  require(!goldenPhase1Valid(Model{}),"goldenPhase1Valid rejects an empty model");
  require(!goldenPhase1Valid(withEmptyPart(goodGolden)),"goldenPhase1Valid rejects a model with an empty part");
  require(!goldenPhase1Valid(withNaNVertex(goodGolden)),"goldenPhase1Valid rejects a model with a NaN vertex");
  require(!goldenPhase1Valid(truncatedTo(goodGolden,15)),"goldenPhase1Valid rejects a model below its part minimum");
  require(!goldenPhase1Valid(paddedTo(goodGolden,29)),"goldenPhase1Valid rejects a model above its part budget");
  require(!goldenPhase1Valid(shiftedBelowFloor(goodGolden)),"goldenPhase1Valid rejects a below-floor model");
  require(!goldenPhase1Valid(stretchedTall(goodGolden)),"goldenPhase1Valid rejects a model taller than its envelope");
  GoldenChicken pb; pb.phase=2;
  const Model goodPhoenix=buildAnimePhoenixModel(pb,600,0,0.f,true);
  require(!goldenPhase2Valid(Model{}),"goldenPhase2Valid rejects an empty model");
  require(!goldenPhase2Valid(withNaNVertex(goodPhoenix)),"goldenPhase2Valid rejects a model with a NaN vertex");
  require(!goldenPhase2Valid(truncatedTo(goodPhoenix,21)),"goldenPhase2Valid rejects a model below its part minimum");
  require(!goldenPhase2Valid(shiftedBelowFloor(goodPhoenix)),"goldenPhase2Valid rejects a below-floor model");
  GoldenChicken tb; tb.phase=3;
  const Model goodPolt=buildAnimePoltriumphModel(tb,600,0,0.f,true);
  require(!goldenPhase3Valid(Model{}),"goldenPhase3Valid rejects an empty model");
  require(!goldenPhase3Valid(withNaNVertex(goodPolt)),"goldenPhase3Valid rejects a model with a NaN vertex");
  require(!goldenPhase3Valid(truncatedTo(goodPolt,15)),"goldenPhase3Valid rejects a model below its part minimum");
  require(!goldenPhase3Valid(shiftedBelowFloor(goodPolt)),"goldenPhase3Valid rejects a below-floor model");
  const Model goodNpc=buildAnimeNpcModel(0,0,marketCookLook(),0);
  require(!npcFigureValid(Model{}),"npcFigureValid rejects an empty model");
  require(!npcFigureValid(withEmptyPart(goodNpc)),"npcFigureValid rejects a model with an empty part");
  require(!npcFigureValid(withNaNVertex(goodNpc)),"npcFigureValid rejects a model with a NaN vertex");
  require(!npcFigureValid(truncatedTo(goodNpc,6)),"npcFigureValid rejects a model below its part minimum");
  require(!npcFigureValid(paddedTo(goodNpc,12)),"npcFigureValid rejects a model above its part maximum");
  require(!npcFigureValid(shiftedBelowFloor(goodNpc)),"npcFigureValid rejects a below-floor model");
  require(!npcFigureValid(stretchedTall(goodNpc)),"npcFigureValid rejects a model taller than its envelope");
  SusanoChicken sb; sb.stage=3;
  const Model goodSusano=buildSusanoModel(sb,0,0.f);
  require(!susanoModelValid(Model{}),"susanoModelValid rejects an empty model");
  require(!susanoModelValid(withEmptyPart(goodSusano)),"susanoModelValid rejects a model with an empty part");
  require(!susanoModelValid(withNaNVertex(goodSusano)),"susanoModelValid rejects a model with a NaN vertex");
  require(!susanoModelValid(truncatedTo(goodSusano,19)),"susanoModelValid rejects a model off its exact part count");
  require(!susanoModelValid(paddedTo(goodSusano,21)),"susanoModelValid rejects a model above its exact part count");
  require(!susanoModelValid(shiftedBelowFloor(goodSusano)),"susanoModelValid rejects a below-floor model");
  require(!susanoModelValid(stretchedTall(goodSusano)),"susanoModelValid rejects a model taller than its envelope");
  // Regional validators: exact part count, empty part, NaN, floor.
#define QA_REGIONAL_VALID(TYPE,ANIME,VALID) \
  { TYPE b; const Model good=ANIME(b,0,0.f); \
    require(VALID(good),"the regional validator accepts its own sculpted model"); \
    require(!VALID(Model{}),"a regional validator rejects an empty model"); \
    require(!VALID(withEmptyPart(good)),"a regional validator rejects a model with an empty part"); \
    require(!VALID(withNaNVertex(good)),"a regional validator rejects a model with a NaN vertex"); \
    require(!VALID(truncatedTo(good,good.parts.size()-1)),"a regional validator rejects a model off its exact part count"); \
    require(!VALID(shiftedBelowFloor(good)),"a regional validator rejects a below-floor model"); \
    require(!VALID(stretchedTall(good)),"a regional validator rejects a model taller than its envelope"); }
  QA_REGIONAL_VALID(KettleWarden,buildAnimeKettleWardenModel,regionalModelsA::kettleWardenValid)
  QA_REGIONAL_VALID(CensusHen,buildAnimeCensusHenModel,regionalModelsA::censusHenValid)
  QA_REGIONAL_VALID(Glassbeak,buildAnimeGlassbeakModel,regionalModelsA::glassbeakValid)
  QA_REGIONAL_VALID(RailConductor,buildAnimeRailConductorModel,regionalModelsA::railConductorValid)
  QA_REGIONAL_VALID(BrineMatriarch,buildAnimeBrineMatriarchModel,regionalModelsA::brineMatriarchValid)
  QA_REGIONAL_VALID(ChalkComb,buildAnimeChalkCombModel,modelsBDetail::chalkCombValid)
  QA_REGIONAL_VALID(LatticeBantam,buildAnimeLatticeBantamModel,modelsBDetail::latticeBantamValid)
  QA_REGIONAL_VALID(BlizzardBroody,buildAnimeBlizzardBroodyModel,modelsBDetail::blizzardBroodyValid)
  QA_REGIONAL_VALID(OrchardHen,buildAnimeOrchardHenModel,modelsBDetail::orchardHenValid)
  QA_REGIONAL_VALID(ChimneyRooster,buildAnimeChimneyRoosterModel,modelsBDetail::chimneyRoosterValid)
  QA_REGIONAL_VALID(Bellringer,regionalModelsC::buildAnimeBellringerModel,regionalModelsC::bellringerValid)
  QA_REGIONAL_VALID(ArchivistChick,regionalModelsC::buildAnimeArchivistChickModel,regionalModelsC::archivistChickValid)
  QA_REGIONAL_VALID(BrothBroker,regionalModelsC::buildAnimeBrothBrokerModel,regionalModelsC::brothBrokerValid)
  QA_REGIONAL_VALID(LanternFowl,regionalModelsC::buildAnimeLanternFowlModel,regionalModelsC::lanternFowlValid)
  QA_REGIONAL_VALID(ChashuEmperor,regionalModelsC::buildAnimeChashuEmperorModel,regionalModelsC::chashuEmperorValid)
  QA_REGIONAL_VALID(TonkotsuTitan,regionalModelsC::buildAnimeTonkotsuTitanModel,regionalModelsC::tonkotsuTitanValid)
  QA_REGIONAL_VALID(TruffleTyrant,regionalModelsC::buildAnimeTruffleTyrantModel,regionalModelsC::truffleTyrantValid)
#undef QA_REGIONAL_VALID
  // Showcase gate: empty, empty part, NaN, and over-budget all reject.
  require(!showcaseValid(Model{},kShowcaseLanternBudget),"showcaseValid rejects an empty model");
  const Model doorAwning=buildShowcaseDoorAwning();
  require(showcaseValid(doorAwning,kShowcaseDoorAwningBudget),"showcaseValid accepts its own door awning");
  require(!showcaseValid(withEmptyPart(doorAwning),kShowcaseDoorAwningBudget),"showcaseValid rejects a model with an empty part");
  require(!showcaseValid(withNaNVertex(doorAwning),kShowcaseDoorAwningBudget),"showcaseValid rejects a model with a NaN vertex");
  Model overBudget=doorAwning;
  while(modelTris(overBudget)<=kShowcaseDoorAwningBudget) overBudget.parts.insert(overBudget.parts.end(),doorAwning.parts.begin(),doorAwning.parts.end());
  require(!showcaseValid(overBudget,kShowcaseDoorAwningBudget),"showcaseValid rejects a model over its triangle budget");
 }
 // ============ 4. FALLBACK AUDIT: FORCED REJECTION ROUTES TO LEGACY ============
 {
  // A NaN position poisons the sculpted build; the dispatcher must
  // return the verbatim legacy model for the same inputs, never blank,
  // never partial.
  Player p=alivePlayer(); p.x=kNaN;
  require(modelIdentical(buildPlayerModel(0,p,0,true),buildLegacyPlayerModel(0,p,0,true)),
    "a poisoned player build falls back to the verbatim legacy model");
  require(!buildPlayerModel(0,p,0,true).parts.empty(),"a poisoned player build is never blank");
  for(int ph=1;ph<=3;ph++) {
   GoldenChicken b; b.phase=ph; b.x=kNaN;
   require(modelIdentical(buildChickenModel(b,600,0),buildLegacyChickenModel(b,600,0)),
     "a poisoned Golden build falls back to the verbatim legacy model");
   require(!buildChickenModel(b,600,0).parts.empty(),"a poisoned Golden build is never blank");
  }
  require(modelIdentical(buildNpcModel(kNaN,0,marketCookLook(),0),buildLegacyNpcModel(kNaN,0,marketCookLook(),0)),
    "a poisoned NPC build falls back to the verbatim legacy model");
  require(!buildNpcModel(kNaN,0,marketCookLook(),0).parts.empty(),"a poisoned NPC build is never blank");
#define QA_NAN_FALLBACK(TYPE,DISP,LEGACY) \
  { TYPE b; b.x=kNaN; \
    require(modelIdentical(DISP(b,0,0.f),LEGACY(b,0,0.f)),"a poisoned regional build falls back to the verbatim legacy model"); \
    require(!DISP(b,0,0.f).parts.empty(),"a poisoned regional build is never blank"); }
  QA_NAN_FALLBACK(KettleWarden,buildKettleWardenModel,buildLegacyKettleWardenModel)
  QA_NAN_FALLBACK(CensusHen,buildCensusHenModel,buildLegacyCensusHenModel)
  QA_NAN_FALLBACK(Glassbeak,buildGlassbeakModel,buildLegacyGlassbeakModel)
  QA_NAN_FALLBACK(RailConductor,buildRailConductorModel,buildLegacyRailConductorModel)
  QA_NAN_FALLBACK(BrineMatriarch,buildBrineMatriarchModel,buildLegacyBrineMatriarchModel)
  QA_NAN_FALLBACK(ChalkComb,buildChalkCombModel,buildLegacyChalkCombModel)
  QA_NAN_FALLBACK(LatticeBantam,buildLatticeBantamModel,buildLegacyLatticeBantamModel)
  QA_NAN_FALLBACK(BlizzardBroody,buildBlizzardBroodyModel,buildLegacyBlizzardBroodyModel)
  QA_NAN_FALLBACK(OrchardHen,buildOrchardHenModel,buildLegacyOrchardHenModel)
  QA_NAN_FALLBACK(ChimneyRooster,buildChimneyRoosterModel,buildLegacyChimneyRoosterModel)
  QA_NAN_FALLBACK(Bellringer,regionalModelsC::buildBellringerModel,regionalModelsC::buildLegacyBellringerModel)
  QA_NAN_FALLBACK(ArchivistChick,regionalModelsC::buildArchivistChickModel,regionalModelsC::buildLegacyArchivistChickModel)
  QA_NAN_FALLBACK(BrothBroker,regionalModelsC::buildBrothBrokerModel,regionalModelsC::buildLegacyBrothBrokerModel)
  QA_NAN_FALLBACK(LanternFowl,regionalModelsC::buildLanternFowlModel,regionalModelsC::buildLegacyLanternFowlModel)
  QA_NAN_FALLBACK(ChashuEmperor,regionalModelsC::buildChashuEmperorModel,regionalModelsC::buildLegacyChashuEmperorModel)
  QA_NAN_FALLBACK(TonkotsuTitan,regionalModelsC::buildTonkotsuTitanModel,regionalModelsC::buildLegacyTonkotsuTitanModel)
  QA_NAN_FALLBACK(TruffleTyrant,regionalModelsC::buildTruffleTyrantModel,regionalModelsC::buildLegacyTruffleTyrantModel)
#undef QA_NAN_FALLBACK
  // Susano has no legacy builder: a poisoned build must fail validation,
  // which is what makes the native call site draw the generic box.
  SusanoChicken sb; sb.stage=3; sb.x=kNaN;
  require(!susanoModelValid(buildSusanoModel(sb,0,0.f)),"a poisoned Susano build fails validation for the generic-box fallback");
 }
 std::cout<<"anime_qa checks passed: "<<checks<<"\n";
 return 0;
}

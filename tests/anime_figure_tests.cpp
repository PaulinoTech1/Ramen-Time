// Anime Worcester Stage B: the June figure (slot 0), the anime_kit
// vocabulary, the expression system, the fallback, and the
// silhouette/visibility test. The silhouette test rasterizes the
// figure orthographically from the front and the back with a depth
// test, so it compares both coverage (the outline) and which parts
// face each way (the visible-surface map): a pure coverage test
// cannot tell front from back, because orthographic coverage is
// view-direction independent.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "gameplay/actor_pose.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"anime figure assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
Player alivePlayer() {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=0; p.health=100; p.facingX=0; p.facingZ=1; return p;
}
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
// --- Silhouette/visibility rasterizer ---
// Orthographic projection onto the XY plane. Each cell records the
// nearest triangle's part index (max z for the front view, min z
// for the back view) or -1 when uncovered. Coverage IoU compares
// outlines; part agreement compares which parts face the viewer.
struct VisMap { int w{}, h{}; std::vector<int> part; std::vector<float> depth; };
VisMap rasterize(const Model& m,std::size_t coreParts,int w,int h,bool front) {
 VisMap vm; vm.w=w; vm.h=h; vm.part.assign(static_cast<std::size_t>(w*h),-1);
 vm.depth.assign(static_cast<std::size_t>(w*h),front?-1e9f:1e9f);
 const float x0=-0.5f, x1=0.5f, y0=0.f, y1=2.f;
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
// Fraction of jointly covered cells where the same part faces the
// viewer. Part indices are layout-relative, so this compares the
// visible anatomy, not colours.
float partAgreement(const VisMap& a,const VisMap& b) {
 long same=0, joint=0;
 for(std::size_t i=0;i<a.part.size();i++) {
  if(a.part[i]>=0 && b.part[i]>=0) { joint++; if(a.part[i]==b.part[i]) same++; }
 }
 return joint==0?1.f:static_cast<float>(same)/static_cast<float>(joint);
}
float bandWidth(const VisMap& vm,float yLo,float yHi) {
 int covered=0;
 for(int cy=0;cy<vm.h;cy++) {
  const float py=(static_cast<float>(cy)+0.5f)/static_cast<float>(vm.h)*2.f;
  if(py<yLo || py>yHi) continue;
  for(int cx=0;cx<vm.w;cx++) if(vm.part[static_cast<std::size_t>(cy*vm.w+cx)]>=0) covered++;
 }
 const int rows=std::max(1,static_cast<int>((yHi-yLo)/2.f*vm.h));
 return static_cast<float>(covered)/static_cast<float>(rows)/static_cast<float>(vm.w);
}
// Nearest part at one projected point (max z from the front, min z
// from the back), or -1 when nothing covers the point. Feature
// visibility is sampled directly: face features are sub-cell at
// rasterizer resolution, so a grid test would be luck, not proof.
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
 // --- Kit builders: valid meshes, deterministic, no degenerate poles ---
 {
  const auto lat=latheMesh({{0.f,0.f},{0.1f,0.2f},{0.3f,0.2f},{0.4f,0.f}},8);
  require(validMesh(lat),"a lathe mesh is valid");
  require(lat.vertices.size()==96,"a capped-pole lathe has the expected vertex count (2 fans + 1 quad ring)");
  const auto lat2=latheMesh({{0.f,0.f},{0.1f,0.2f},{0.3f,0.2f},{0.4f,0.f}},8);
  require(lat.vertices.size()==lat2.vertices.size(),"lathe output is deterministic in size");
  bool same=true;
  for(std::size_t i=0;i<lat.vertices.size();i++) same=same && lat.vertices[i].x==lat2.vertices[i].x && lat.vertices[i].y==lat2.vertices[i].y;
  require(same,"lathe output is deterministic in position");
  const auto el=ellipsoidMesh(0.2f,0.1f,0.3f,4,6);
  require(validMesh(el),"an ellipsoid mesh is valid under non-uniform scale");
  const auto arc=arcStripMesh(0.f,0.f,0.f,0.05f,0.04f,0.f,3.14159f,4,0.01f,0.02f);
  require(validMesh(arc),"an arc strip mesh is valid");
  require(arc.vertices.size()==4*12,"an arc strip has front and back faces per segment");
  const auto rot=rotateMeshZ(boxMesh(1,1,1),0.5f);
  require(validMesh(rot),"a Z-rotated mesh stays valid");
  const auto rotx=rotateMeshX(boxMesh(1,1,1),1.5708f);
  require(validMesh(rotx),"an X-rotated mesh stays valid");
  const auto head=animeHeadMesh(), hair=animeHairMesh(), torso=animeTorsoMesh();
  const auto apron=animeApronMesh(), band=animeHeadbandMesh(), spoon=animeSpoonMesh();
  require(validMesh(head),"the anime head is valid");
  require(validMesh(hair),"the anime hair is valid");
  require(validMesh(torso),"the anime torso is valid");
  require(validMesh(apron),"the anime apron is valid");
  require(validMesh(band),"the anime headband is valid");
  require(validMesh(spoon),"the anime spoon is valid");
  require(validMesh(animeLegMesh(-1.f,0.f,0.f,0.f)),"an anime leg is valid");
  require(validMesh(animeArmMesh(1.f,0.f,0.f,0.f,false,false)),"an anime arm is valid");
  require(validMesh(animeArmMesh(1.f,0.f,0.f,0.f,true,false)),"a raised anime arm is valid");
  require(validMesh(animeArmMesh(1.f,0.f,0.f,0.f,false,true)),"a dodge anime arm is valid");
  for(auto e:{FaceExpression::Neutral,FaceExpression::Happy,FaceExpression::Determined,FaceExpression::Hurt})
   require(validMesh(animeFaceMesh(e)),"every expression face is valid");
 }
 // --- June model structure: 12 core parts + HUD, in order ---
 {
  const auto m=buildPlayerModel(0,alivePlayer(),0,true);
  require(m.parts.size()==18,"June's model has 18 parts (12 core + health backdrop + fill + tick + 3 number parts for \"1\")");
  require(m.parts[0].r==.2f && near(m.parts[0].g,.68f),"the torso carries June's blue");
  require(near(m.parts[0].roughness,kAnimeFabricRough),"the torso uses the fabric material");
  require(m.parts[1].r==.85f && near(m.parts[1].g,.72f),"the head is skin-toned");
  require(near(m.parts[1].roughness,kAnimeSkinRough),"the head uses the skin material");
  require(m.parts[1].mesh.vertices.size()!=6*8*6,"the head is a shaped lathe, not the old sphere");
  require(m.parts[4].r>.9f,"the held egg stays the fifth part so facing can place it");
  require(m.parts[7].r==.92f && near(m.parts[7].g,.94f),"the apron carries June's secondary colour");
  require(m.parts[8].r==.08f,"the face part is dark");
  require(m.parts[9].r==.2f,"the headband carries June's blue");
  require(near(m.parts[10].metalness,kAnimeMetalMetal),"the spoon is metal");
  require(m.parts[11].r==kJuneHairR[0] && near(m.parts[11].g,kJuneHairR[1]),"the hair part carries June's hair colour");
  require(near(m.parts[11].roughness,kAnimeHairRough),"the hair uses the hair material");
  require(m.parts[12].r==.12f,"part 12 is the health backdrop (the hair shifts the HUD by one)");
  require(near(m.parts[13].g,.9f),"part 13 is the health fill");
  for(const auto& part:m.parts) require(validMesh(part.mesh),"every June part is a valid mesh");
  require(animeFigureValid(m),"June's model passes fallback validation");
  require(modelIdentical(m,buildPlayerModel(0,alivePlayer(),0,true)),"June's model is deterministic");
  require(usesAnimeFigure(0),"slot 0 uses the anime figure");
  for(int i=1;i<12;i++) require(usesAnimeFigure(i),"every slot uses the anime figure in Stage F");
  // The legacy builder is intact as the fallback target.
  const auto legacy=buildLegacyPlayerModel(0,alivePlayer(),0,true);
  require(legacy.parts.size()==17,"the legacy slot-0 model still has 17 parts (11 core + health bar + tick + 3 number parts)");
  // Disconnected dimming matches the legacy pattern: clothing and
  // hair dim, the head does not.
  auto q=alivePlayer(); q.connected=false;
  const auto dm=buildPlayerModel(0,q,0,true);
  require(near(dm.parts[0].r,.2f*.35f,0.01f),"a disconnected June's torso dims");
  require(near(dm.parts[11].r,kJuneHairR[0]*.35f,0.01f),"a disconnected June's hair dims");
  require(dm.parts[1].r==.85f,"a disconnected June's head keeps its skin tone");
  // Downed June uses the shared downed model (no face, no hair part).
  auto d=alivePlayer(); d.health=0;
  require(buildPlayerModel(0,d,0,true).parts.size()==5,"a downed June has the 5-part downed model");
 }
 // --- Proportions: 5 head-heights, figure height preserved ---
 {
  const auto m=buildPlayerModel(0,alivePlayer(),0,false);
  const auto hb=meshBounds(m.parts[1].mesh);
  require(near(hb.maxY-hb.minY,0.34f,0.02f),"the head part is 0.34 tall including the neck tuck (0.32 visible)");
  require(near(hb.maxX-hb.minX,0.31f,0.02f),"the head is 0.31 wide, narrower than the old 0.46 sphere");
  const auto tb=meshBounds(m.parts[0].mesh);
  require(near(tb.maxX-tb.minX,0.35f,0.04f),"the shoulders are about 0.36 wide");
  Model core; for(std::size_t i=0;i<12;i++) core.parts.push_back(m.parts[i]);
  const auto cb=modelBounds(core);
  require(near(cb.minY,0.f,0.01f),"the figure stands on the floor");
  require(near(cb.maxY,1.6f,0.02f),"the figure is about 1.6 tall (hair crown), preserving the old height");
  require(near((cb.maxY-cb.minY)/0.32f,5.f,0.3f),"the figure is 5 head-heights");
  const auto hairb=meshBounds(m.parts[11].mesh);
  require(hairb.minY<1.1f,"the hair back mass hangs to the shoulders");
  require(hairb.minZ<meshBounds(m.parts[1].mesh).minZ,"the hair extends behind the head");
  const auto ab=meshBounds(m.parts[7].mesh);
  require(ab.maxZ>tb.maxZ,"the apron sits proud of the torso");
 }
 // --- Expressions: geometry differs, brow slant carries the read ---
 {
  const auto neutral=animeFaceMesh(FaceExpression::Neutral);
  const auto happy=animeFaceMesh(FaceExpression::Happy);
  const auto determined=animeFaceMesh(FaceExpression::Determined);
  const auto hurt=animeFaceMesh(FaceExpression::Hurt);
  require(neutral.vertices.size()==324,"the Neutral face has 324 vertices");
  require(happy.vertices.size()==228,"the Happy face has 228 vertices (closed-arc eyes, no pupils)");
  require(determined.vertices.size()==324,"the Determined face has 324 vertices");
  require(hurt.vertices.size()==336,"the Hurt face has 336 vertices");
  // Construction order: eyes (216), brows (72), mouth (rest). The
  // eyes are identical across Neutral/Determined; the brows differ.
  bool eyesSame=true;
  for(std::size_t i=0;i<216;i++) eyesSame=eyesSame && neutral.vertices[i].x==determined.vertices[i].x && neutral.vertices[i].y==determined.vertices[i].y;
  require(eyesSame,"Neutral and Determined share the same eyes");
  bool browsDiffer=false;
  for(std::size_t i=216;i<288;i++) browsDiffer=browsDiffer || neutral.vertices[i].x!=determined.vertices[i].x || neutral.vertices[i].y!=determined.vertices[i].y;
  require(browsDiffer,"Neutral and Determined differ in the brows");
  // Brow slant probe: left brow vertices 216..251. Inner third
  // (max x) vs outer third (min x): Determined inner drops,
  // Neutral is level, Hurt inner rises.
  auto slant=[&](const Mesh& f) {
   float innerY=0, outerY=0; int ni=0, no=0;
   float minX=1e9f, maxX=-1e9f;
   for(std::size_t i=216;i<252;i++) { minX=std::min(minX,f.vertices[i].x); maxX=std::max(maxX,f.vertices[i].x); }
   const float third=(maxX-minX)/3;
   for(std::size_t i=216;i<252;i++) {
    if(f.vertices[i].x>maxX-third) { innerY+=f.vertices[i].y; ni++; }
    if(f.vertices[i].x<minX+third) { outerY+=f.vertices[i].y; no++; }
   }
   return ni>0 && no>0 ? innerY/ni-outerY/no : 0.f;
  };
  require(slant(determined)<-0.008f,"Determined brows slant down toward the centre");
  require(std::abs(slant(neutral))<0.008f,"Neutral brows are level");
  require(slant(hurt)>0.008f,"Hurt brows slant up toward the centre");
  // Happy mouth is wider than the Neutral mouth (last vertices).
  auto mouthWidth=[&](const Mesh& f,std::size_t count) {
   float mn=1e9f, mx=-1e9f;
   for(std::size_t i=f.vertices.size()-count;i<f.vertices.size();i++) { mn=std::min(mn,f.vertices[i].x); mx=std::max(mx,f.vertices[i].x); }
   return mx-mn;
  };
  require(mouthWidth(happy,60)>0.07f,"the Happy mouth is wide");
  require(mouthWidth(neutral,36)<0.06f,"the Neutral mouth is narrow");
  // The expression reaches the built model: part 8 differs.
  auto p=alivePlayer();
  const auto mn=buildPlayerModel(0,p,0,true);
  auto c=alivePlayer(); c.charging=true;
  const auto md=buildPlayerModel(0,c,0,true);
  require(!modelIdentical(mn,md),"charging changes June's built face");
  const auto mh=buildPlayerModel(0,p,0,true,true);
  require(!modelIdentical(mn,mh),"victory changes June's built face");
 }
 // --- Expression derivation: key inputs only, victory wins ---
 {
  auto p=alivePlayer();
  require(playerExpression(p,true,false)==FaceExpression::Neutral,"idle June is Neutral");
  require(playerExpression(p,false,false)==FaceExpression::Neutral,"exploration June is Neutral");
  require(playerExpression(p,true,true)==FaceExpression::Happy,"victory June is Happy");
  auto c=alivePlayer(); c.charging=true;
  require(playerExpression(c,true,false)==FaceExpression::Determined,"charging June is Determined");
  require(playerExpression(c,true,true)==FaceExpression::Happy,"victory beats a frozen charge");
  auto d=alivePlayer(); d.dodgeTime=5;
  require(playerExpression(d,true,false)==FaceExpression::Determined,"dodging June is Determined");
  auto h=alivePlayer(); h.health=20;
  require(playerExpression(h,true,false)==FaceExpression::Hurt,"low-health June is Hurt");
  auto dead=alivePlayer(); dead.health=0;
  require(playerExpression(dead,true,false)==FaceExpression::Neutral,"a downed player has no face expression");
  // Cache safety: the derivation is identical for a player and its
  // cache base (position/velocity/facing zeroed).
  auto q=alivePlayer(); q.x=3; q.z=-2; q.vx=1; q.facingX=0.6f; q.facingZ=0.8f; q.charging=true;
  require(playerExpression(q,true,false)==playerExpression(actorBase(q),true,false),"the derivation ignores position and facing");
  // The key carries the expression: victory and charging rebuild.
  require(actorKey(p,true,false)!=actorKey(p,true,true),"the victory flag changes the cache key");
  require(actorKey(p,true,false)!=actorKey(c,true,false),"charging changes the cache key");
  require(actorKey(p,true,false)==actorKey(actorBase(p),true,false),"position and facing do not change the cache key");
 }
 // --- Guard visuals (play-test 2026-11-16): pose, face, ring, cache key ---
 {
  auto idle=alivePlayer();
  auto g=alivePlayer(); g.guarding=true;
  require(validMesh(animeArmMesh(1.f,0.f,0.f,0.f,false,false,1.f,1.f,true)),"a guarding anime arm is valid");
  require(playerExpression(g,true,false)==FaceExpression::Determined,"guarding June is Determined");
  require(actorKey(idle,true,false)!=actorKey(g,true,false),"guarding changes the cache key, so the pose rebuilds");
  auto cg=alivePlayer(); cg.charging=true; cg.guarding=true; auto c=alivePlayer(); c.charging=true;
  require(actorKey(cg,true,false)!=actorKey(c,true,false),"guarding while charging still changes the key");
  require(breathStepFor(g,60,true)==0,"guarding suppresses idle breathing");
  // The guard arm reaches forward of the body and up to face height.
  const Mesh arm=animeArmMesh(1.f,0.f,0.f,0.f,false,false,1.f,1.f,true);
  float maxZ=-9.f,maxY=-9.f; for(const auto& v:arm.vertices) { maxZ=std::max(maxZ,v.z); maxY=std::max(maxY,v.y); }
  require(maxZ>.35f && maxY>1.15f,"the guard arm is raised in front of the face");
  // The ring appears only while guarding, as the last part, in the guard colour.
  for(int slot:{0,5}) {
   const Model plain=buildPlayerModel(slot,idle,0,true), guarded=buildPlayerModel(slot,g,0,true);
   require(guarded.parts.size()==plain.parts.size()+1,"guarding adds exactly one part: the shield ring");
   const auto& ring=guarded.parts.back();
   require(ring.r==kGuardRingR && ring.g==kGuardRingG && ring.b==kGuardRingB && validMesh(ring.mesh),"the last part is the cyan guard ring");
  }
  const Model legacy=buildLegacyPlayerModel(0,g,0,true);
  require(legacy.parts.back().g==kGuardRingG,"the legacy fallback figure shows the guard ring too");
 }
 // --- Fallback validation ---
 {
  require(!animeFigureValid(Model{}),"an empty model fails validation");
  Model shortModel=buildPlayerModel(0,alivePlayer(),0,true);
  shortModel.parts.resize(11);
  require(!animeFigureValid(shortModel),"an 11-part model fails validation");
  Model nanModel=buildPlayerModel(0,alivePlayer(),0,true);
  nanModel.parts[0].mesh.vertices[0].x=std::nanf("");
  require(!animeFigureValid(nanModel),"a NaN vertex fails validation");
  Model emptyPart=buildPlayerModel(0,alivePlayer(),0,true);
  emptyPart.parts[3].mesh.vertices.clear();
  require(!animeFigureValid(emptyPart),"an empty part fails validation");
 }
 // --- Tag layout: part 11 is hair (tag 1) only in the anime layout ---
 {
  require(actorPartTag(11,true,true)==1,"hair is tag 1 in the anime layout");
  require(actorPartTag(11,true,false)==0,"part 11 is tag 0 in the legacy layout (health backdrop)");
  require(actorPartTag(12,true,true)==0,"the health backdrop stays tag 0 in the anime layout");
  require(actorPartTag(11,false,true)==0,"a downed model is all tag 0");
 }
 // --- Vertex budget: the anime figure sets the precedent ---
 {
  Player q; q.connected=true; q.health=100; q.charging=true; q.chargeTime=1.f;
  q.poisonDoses=3; q.reviveTicks=45; q.dodgeTime=5; q.dodgeX=1; q.dodgeZ=0;
  for(auto e:{FaceExpression::Neutral,FaceExpression::Happy,FaceExpression::Determined,FaceExpression::Hurt}) {
   const auto m=buildAnimePlayerModel(0,q,10,true,e);
   require(modelVerts(m)<=5100,"June's max-part model fits the 5100-vertex player budget in every expression");
   require(modelVerts(m)<65536,"June's model is far below the cached-slot bound");
  }
 }
 // --- Silhouette and visibility: June reads distinct, front and back ---
 // Theo is the tall anime figure in Stage F (same 12-part layout,
 // so the visible-anatomy comparison against him is dropped: shared
 // anatomy is the design); the old-figure proxy is the legacy
 // builder called directly, still 11 core parts.
 {
  const auto june=buildPlayerModel(0,alivePlayer(),0,false);
  const auto theo=buildPlayerModel(1,alivePlayer(),0,false);
  const auto legacy4=buildLegacyPlayerModel(4,alivePlayer(),0,false); // legacy layout, headband family: the old-figure proxy
  for(int res=0;res<2;res++) {
   const int w=res==0?48:16, h=res==0?64:20;
   const float iouCap=res==0?0.85f:0.88f, agreeCap=res==0?0.75f:0.8f;
   for(bool front:{true,false}) {
    const auto jm=rasterize(june,12,w,h,front);
    const auto tm=rasterize(theo,12,w,h,front);
    const auto lm=rasterize(legacy4,11,w,h,front);
    require(coverageIou(jm,tm)<iouCap,"June's silhouette differs from Theo's");
    require(coverageIou(jm,lm)<iouCap,"June's silhouette differs from the old figure");
    require(partAgreement(jm,lm)<agreeCap,"June's visible anatomy differs from the old figure's");
   }
   // Targeted visibility, sampled directly: the face shows only
   // from the front, the hair curtain only from the back, the
   // apron panel from the front (above its tie), the spoon only
   // from the back.
   require(regionHits(june,12,-0.088f,-0.036f,1.375f,1.435f,8,true)>0,"June's left eye is visible from the front");
   require(regionHits(june,12,-0.088f,-0.036f,1.375f,1.435f,8,false)==0,"June's left eye is hidden from behind");
   require(regionHits(june,12,-0.03f,0.03f,1.31f,1.34f,8,true)>0,"June's mouth is visible from the front");
   require(regionHits(june,12,-0.03f,0.03f,1.31f,1.34f,8,false)==0,"June's mouth is hidden from behind");
   require(regionHits(june,12,-0.096f,-0.028f,1.44f,1.47f,8,true)>0,"June's left brow is visible from the front");
   require(regionHits(june,12,-0.08f,0.08f,1.06f,1.20f,11,false)>0,"June's hair curtain is visible from behind");
   require(regionHits(june,12,-0.08f,0.08f,1.06f,1.20f,11,true)==0,"June's hair curtain is hidden from the front by the torso");
   require(regionHits(june,12,-0.05f,0.05f,0.90f,1.05f,7,true)>0,"June's apron panel is visible from the front");
   require(regionHits(june,12,-0.05f,0.05f,0.90f,1.05f,7,false)==0,"June's apron panel is hidden from behind (above the tie)");
   require(regionHits(june,12,-0.05f,0.05f,0.90f,1.05f,10,false)>0,"June's spoon is visible from behind");
   require(regionHits(june,12,-0.05f,0.05f,0.90f,1.05f,10,true)==0,"June's spoon is hidden from the front");
   // Head band: June's head is narrower than the legacy sphere head.
   const auto jf=rasterize(june,12,w,h,true);
   const auto lf=rasterize(legacy4,11,w,h,true);
   require(bandWidth(jf,1.24f,1.34f)<bandWidth(lf,1.24f,1.34f),"June's head band is narrower than the legacy head band (measured at the old sphere's equator)");
  }
 }
 std::cout<<checks<<" anime figure checks passed\n";
 return 0;
}

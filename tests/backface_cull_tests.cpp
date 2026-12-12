// Back-face culling preparation (debug.ramen.cull_backfaces, off by default,
// 2026-12-12). Checks that preparation keeps every visible face visible:
// closed parts are wound so GL's default front face (CCW) is the face the
// lit shader's oblique projection shows nearest, and open parts gain a
// reversed twin with unchanged normals. A census of real game models prints
// how much geometry the switch would let the GPU skip.
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "gameplay/backface_cull.h"
#include "gameplay/mesh.h"
#include "gameplay/material_kit.h"
#include "gameplay/vistas.h"
#include "gameplay/environment.h"
#include "gameplay/models.h"
namespace {
int checks{};
void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
std::string repoRoot() {
 std::string f=__FILE__;
 for(int up=0;up<2;up++) { const auto at=f.find_last_of("/\\"); f=at==std::string::npos?std::string():f.substr(0,at); }
 return f.empty()?std::string("."):f;
}
std::string readFile(const std::string& p) { std::ifstream in(p,std::ios::binary); std::stringstream ss; ss<<in.rdbuf(); return ss.str(); }
bool has(const std::string& s,const std::string& f) { return s.find(f)!=std::string::npos; }
using ramen::Mesh; using ramen::MeshVertex;

// The lit vertex shader's projection (gfx.h, non-depth branch), with the
// camera at the origin: clip x, clip y, and depth (smaller is nearer).
struct Projected { double x,y,depth; };
Projected project(const MeshVertex& v,double tiltY,double tiltZ,double offsetY,double sx,double sy) {
 return {v.x*sx,(v.y*tiltY-v.z*tiltZ+offsetY)*sy,(-v.z*tiltY-v.y*tiltZ)/20.0};
}
double screenArea(const Projected& a,const Projected& b,const Projected& c) {
 return (b.x-a.x)*(c.y-a.y)-(c.x-a.x)*(b.y-a.y);
}
// For a closed prepared mesh, cast rays through a grid of screen points and
// check that the nearest hit at each point is a triangle GL would keep
// (CCW front) and the farthest is one it would cull. That is exactly the
// condition under which culling changes nothing visible.
bool nearestFaceIsFront(const Mesh& m,double tiltY,double tiltZ) {
 const double sx=.3,sy=.4,offY=-1.6*0;
 int tested=0;
 for(int gx=-9;gx<=9;++gx) for(int gy=-9;gy<=9;++gy) {
  const double px=gx*.031+.0013,py=gy*.029+.0017;
  double nearD=1e9,farD=-1e9; double nearA=0,farA=0; int hits=0;
  for(std::size_t t=0;t+2<m.vertices.size();t+=3) {
   const auto a=project(m.vertices[t],tiltY,tiltZ,offY,sx,sy),b=project(m.vertices[t+1],tiltY,tiltZ,offY,sx,sy),c=project(m.vertices[t+2],tiltY,tiltZ,offY,sx,sy);
   const double area=screenArea(a,b,c); if(std::fabs(area)<1e-12) continue;
   const double w0=((b.x-px)*(c.y-py)-(c.x-px)*(b.y-py))/area;
   const double w1=((c.x-px)*(a.y-py)-(a.x-px)*(c.y-py))/area;
   const double w2=1-w0-w1;
   if(w0<0||w1<0||w2<0) continue;
   const double d=w0*a.depth+w1*b.depth+w2*c.depth; ++hits;
   if(d<nearD) { nearD=d; nearA=area; }
   if(d>farD) { farD=d; farA=area; }
  }
  if(hits<2) continue;
  ++tested;
  if(!(nearA>0) || !(farA<0)) return false;
 }
 return tested>20;
}
Mesh quad() { // an open, upward-facing plane
 Mesh m; const MeshVertex v[4]={{-1,0,-1,0,1,0},{1,0,-1,0,1,0},{1,0,1,0,1,0},{-1,0,1,0,1,0}};
 for(int i:{0,1,2,0,2,3}) m.vertices.push_back(v[i]);
 return m;
}
}
using namespace ramen;
int main() {
 // 1. The primitives come out closed and outward, whatever winding they had.
 const Mesh prims[4]={boxMesh(.5f,.7f,.3f),sphereMesh(.6f,6,8),cylinderMesh(.4f,1.2f,10),coneMesh(.5f,1.f,9)};
 const char* names[4]={"box","sphere","cylinder","cone"};
 int rewoundSomewhere=0;
 for(int i=0;i<4;++i) {
  Mesh m=prims[i]; CullPrepStats s; const std::size_t before=m.vertices.size();
  prepareMeshForCulling(m,&s);
  rewoundSomewhere+=s.rewound>0?1:0;
  std::string what=std::string(names[i])+": closed and outward after preparation, no twin added";
  require(s.closedParts==1 && m.vertices.size()==before,what.c_str());
  for(const double tiltY:{.5,.8,1.}) for(const double tiltZ:{.2,.55,.8}) {
   std::string w2=std::string(names[i])+": the nearest face at every screen point is the CCW front face";
   require(nearestFaceIsFront(m,tiltY,tiltZ),w2.c_str());
  }
 }
 require(rewoundSomewhere>=1,"the primitives really were mixed: at least one needed re-winding");
 // The unprepared box is wound the other way: culling it raw would delete its visible faces.
 require(!nearestFaceIsFront(boxMesh(.5f,.7f,.3f),.8,.55),"the raw box shows its back (CW) faces nearest: why preparation is needed");
 // Re-winding changes order only: the same vertices, normals and UVs are all still there.
 { Mesh raw=boxMesh(1,1,1),prep=raw; prepareMeshForCulling(prep);
   double sumRaw=0,sumPrep=0; for(const auto& v:raw.vertices) sumRaw+=v.x*3+v.ny*5+v.u*7; for(const auto& v:prep.vertices) sumPrep+=v.x*3+v.ny*5+v.u*7;
   require(std::fabs(sumRaw-sumPrep)<1e-6,"re-winding keeps every vertex attribute"); }
 // 2. Open parts become two-sided, shading unchanged.
 { Mesh m=quad(); CullPrepStats s; prepareMeshForCulling(m,&s);
   require(s.openParts==1 && m.vertices.size()==12,"an open plane gets a reversed twin of each triangle");
   int up=0,down=0; for(std::size_t t=0;t<m.vertices.size();t+=3) { double g[3]; backface_detail::cross3(m.vertices[t],m.vertices[t+1],m.vertices[t+2],g); (g[1]>0?up:down)++; }
   require(up==2 && down==2,"the twin faces the other way, so the plane shows from both sides");
   bool sameNormals=true; for(const auto& v:m.vertices) sameNormals=sameNormals&&v.ny==1.f;
   require(sameNormals,"the twin keeps the original shading normal, so lighting is unchanged"); }
 // A closed box whose normals point inward is not trusted: it is made two-sided.
 { Mesh m=boxMesh(1,1,1); for(auto& v:m.vertices) { v.nx=-v.nx; v.ny=-v.ny; v.nz=-v.nz; }
   CullPrepStats s; prepareMeshForCulling(m,&s); require(s.openParts==1 && m.vertices.size()==72,"inward normals: two-sided, never culled from outside"); }
 // A closed box with one face's normals flipped: inconsistent, so two-sided.
 { Mesh m=boxMesh(1,1,1); for(int i=0;i<6;++i) { m.vertices[size_t(i)].nz=-m.vertices[size_t(i)].nz; }
   CullPrepStats s; prepareMeshForCulling(m,&s); require(s.openParts==1,"one flipped face: the part is two-sided, no hole"); }
 // Two closed shells merged into one part stay closed.
 { Mesh m=mergeMeshes(transformMesh(boxMesh(.3f,.3f,.3f),-1,0,0,0),transformMesh(sphereMesh(.3f,5,7),1,0,0,.7f));
   CullPrepStats s; prepareMeshForCulling(m,&s); require(s.closedParts==1,"separate closed shells in one part stay cullable"); }
 // Rotation keeps a prepared part correct (actors turn to face their target).
 { Mesh m=boxMesh(.4f,.9f,.2f); prepareMeshForCulling(m); m=transformMesh(m,0,0,0,2.1f,1.3f);
   require(nearestFaceIsFront(m,.8,.55),"a prepared part stays correct after rotation and uniform scale"); }
 // 3. The switch is wired off by default and only touches the lit pass.
 const std::string native=readFile(repoRoot()+"/app/src/main/cpp/native.cpp");
 const std::string gfx=readFile(repoRoot()+"/app/src/main/cpp/gfx.h");
 require(has(native,"gpu.cullBackfaces=ramen::rendererSwitch(\"cull_backfaces\",false);"),"native.cpp reads debug.ramen.cull_backfaces, default off");
 require(has(gfx,"bool cullBackfaces{false};"),"GpuScene starts with culling off");
 require(has(gfx,"preparedForCulling("),"static uploads are prepared when the switch is on");
 { const auto at=gfx.find("static void issueDepth("),end=gfx.find("static void issue(void*");
   require(at!=std::string::npos && end!=std::string::npos && !has(gfx.substr(at,end-at),"GL_CULL_FACE"),"the shadow depth pass never culls, so shadows are unchanged"); }
 { const auto at=gfx.find("static void issue(void*"); const std::string body=gfx.substr(at,2400);
   require(has(body,"glEnable(GL_CULL_FACE)") && has(body,"glDisable(GL_CULL_FACE)"),"the lit pass turns culling on per cullable draw and back off after it"); }
 require(kCullFrontFaceIsCcw,"prepared front faces are CCW, the GL default");
 // 4. Census: how much of the real static geometry is closed (skippable back half).
 CullPrepStats census;
 for(int a=0;a<static_cast<int>(AreaId::Count);++a) {
  preparedForCulling(buildAreaKitModel(static_cast<AreaId>(a)),&census);
  preparedForCulling(buildAreaVistaModel(static_cast<AreaId>(a)),&census);
 }
 preparedForCulling(buildMarketHallStaticModel(),&census);
 preparedForCulling(buildMarketDisplayModel(),&census);
 const double closed=double(census.closedTriangles),open=double(census.openTriangles);
 require(closed+open>0,"the census built real models");
 const double before=closed+open, after=closed+2*open; // triangles submitted
 const double rasterBefore=before, rasterAfter=closed*.5+open; // roughly half of a closed part faces away
 std::cout<<"census: "<<census.closedParts<<" closed parts ("<<census.closedTriangles<<" triangles), "
          <<census.openParts<<" open parts ("<<census.openTriangles<<" triangles)\n"
          <<"census: triangles submitted x"<<after/before<<", triangles rasterized about x"<<rasterAfter/rasterBefore<<"\n";
 std::cout<<"backface_cull: "<<checks<<" checks passed\n";
}

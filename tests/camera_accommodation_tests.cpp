// Party camera accommodation (expansion Phase F): the shared camera
// keeps every present player in view as the party spreads, within the
// FIXED oblique vantage. Accommodation moves ONLY pan and zoom; tilt,
// offset, and the projection itself are canon and never change. The
// pure fit function, the CinematicCamera base plumbing, and the Session
// wiring (aspect gating, market vs default half-height, reduced motion)
// are pinned here. The renderer feeds the aspect via resize; with no
// aspect set accommodation returns the gameplay frame exactly (the
// base is untouched). The Session frame additionally follows the party
// while exploring (seamless Stream 4, decision M-S4): pan from the
// follow, tilt/offset/zoom from the accommodated base.
#include "gameplay/session.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"camera_accommodation assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool sameFrame(const CameraFrame& a,const CameraFrame& b) {
 return a.panX==b.panX && a.panZ==b.panZ && a.tiltY==b.tiltY && a.tiltZ==b.tiltZ && a.offsetY==b.offsetY && a.zoom==b.zoom;
}
bool canonVantage(const CameraFrame& f) { return f.tiltY==0.8f && f.tiltZ==0.55f && f.offsetY==-1.6f; }
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
} // namespace
int main() {
 const CameraFrame base=gameplayCameraFrame();
 // --- A party that fits keeps the base frame exactly ---
 {
  CameraPoint one[]={{0,0}};
  require(sameFrame(accommodateCameraFrame(base,one,1,2.22f,6.4f),base),"a centered player keeps the base frame bit-identically");
  CameraPoint cluster[]={{-2,0},{2,1},{0,-1},{1,2}};
  require(sameFrame(accommodateCameraFrame(base,cluster,4,2.22f,6.4f),base),"a clustered party keeps the base frame bit-identically");
  CameraPoint arena[]={{-7,-6},{7,6},{-7,6},{7,-6}};
  require(sameFrame(accommodateCameraFrame(base,arena,4,2.22f,6.4f),base),"the full arena spread fits the Pixel-aspect frame");
 }
 // --- Pan shifts only as far as the fit requires ---
 {
  CameraPoint far[]={{14,0}};
  const auto f=accommodateCameraFrame(base,far,1,2.22f,6.4f);
  require(f.panX>0.9f && f.panX<0.95f && f.panZ==0.f && f.zoom==1.f,"a far-right player pans minimally without zooming");
  require(canonVantage(f),"panning never touches the vantage coefficients");
  CameraPoint deep[]={{0,8}};
  const auto g=accommodateCameraFrame(base,deep,1,2.22f,6.4f);
  require(near(g.panZ,0.204f,0.002f) && g.panX==0.f && g.zoom==1.f,"a far-back player pans in Z only");
 }
 // --- Zoom steps out only when panning cannot fit the spread ---
 {
  CameraPoint wide[]={{-20,0},{20,0}};
  const auto f=accommodateCameraFrame(base,wide,2,2.22f,6.4f);
  require(near(f.zoom,0.65f) && f.panX==0.f && f.panZ==0.f,"a 40-wide spread zooms out to the first fitting step");
  require(canonVantage(f),"zooming never touches the vantage coefficients");
  require(f.zoom<=1.f && f.zoom>=0.5f,"accommodation never zooms in past 1.0");
 }
 // --- Nothing fits: best-effort centering at the widest zoom ---
 {
  CameraPoint huge[]={{-40,0},{40,0}};
  const auto f=accommodateCameraFrame(base,huge,2,2.22f,6.4f);
  require(f.zoom==0.5f && f.panX==0.f && f.panZ==0.f,"an unspannable spread centers at zoom 0.5");
  CameraPoint off[]={{30,0},{40,0}};
  const auto g=accommodateCameraFrame(base,off,2,2.22f,6.4f);
  require(g.zoom==0.5f && g.panX==kCameraPanXMax,"an off-center unspannable spread clamps pan to the arena bound");
  CameraPoint back[]={{0,30},{0,40}};
  const auto h=accommodateCameraFrame(base,back,2,2.22f,6.4f);
  require(h.zoom==0.5f && h.panZ==kCameraPanZMax,"an off-center deep spread clamps Z pan to the arena bound");
 }
 // --- Invalid inputs return the base unchanged ---
 {
  const float nan=std::numeric_limits<float>::quiet_NaN();
  CameraPoint pts[]={{20,0},{-20,0}};
  require(sameFrame(accommodateCameraFrame(base,nullptr,1,2.22f,6.4f),base),"a null point list returns the base");
  require(sameFrame(accommodateCameraFrame(base,pts,0,2.22f,6.4f),base),"an empty point list returns the base");
  require(sameFrame(accommodateCameraFrame(base,pts,-1,2.22f,6.4f),base),"a negative count returns the base");
  require(sameFrame(accommodateCameraFrame(base,pts,2,0.f,6.4f),base),"a zero aspect returns the base");
  require(sameFrame(accommodateCameraFrame(base,pts,2,-1.f,6.4f),base),"a negative aspect returns the base");
  require(sameFrame(accommodateCameraFrame(base,pts,2,nan,6.4f),base),"a NaN aspect returns the base");
  require(sameFrame(accommodateCameraFrame(base,pts,2,2.22f,0.f),base),"a zero half-height returns the base");
  require(sameFrame(accommodateCameraFrame(base,pts,2,2.22f,nan),base),"a NaN half-height returns the base");
  CameraPoint bad[]={{nan,0}};
  require(sameFrame(accommodateCameraFrame(base,bad,1,2.22f,6.4f),base),"a NaN point returns the base");
  CameraPoint inf[]={{0,std::numeric_limits<float>::infinity()}};
  require(sameFrame(accommodateCameraFrame(base,inf,1,2.22f,6.4f),base),"an infinite point returns the base");
 }
 // --- The stability grid: drift inside one cell never moves the frame ---
 {
  CameraPoint a[]={{13.05f,0}};
  CameraPoint b[]={{13.45f,0}};
  const auto fa=accommodateCameraFrame(base,a,1,2.22f,6.4f);
  const auto fb=accommodateCameraFrame(base,b,1,2.22f,6.4f);
  require(fa.panX>0.f,"the stability probes sit past the pan threshold");
  require(sameFrame(fa,fb),"two positions in one grid cell produce the identical frame");
 }
 // --- Market vs default half-height: the market frame is tighter ---
 {
  require(marketViewHalfHeight(2.22f)==5.6f,"the market half-height formula is max(5.6, 11.5/aspect)");
  require(std::max(6.4f,9.f/2.22f)==6.4f,"the default half-height formula is max(6.4, 9/aspect)");
  CameraPoint edge[]={{12,0}};
  require(accommodateCameraFrame(base,edge,1,2.22f,6.4f).panX==0.f,"a player at x=12 fits the default frame");
  const auto m=accommodateCameraFrame(base,edge,1,2.22f,5.6f);
  require(near(m.panX,0.563f,0.002f),"the same player pans the tighter market frame");
 }
 // --- Zoom never leaves [0.5, 1] across a sweep of spreads ---
 {
  for(float spread=0.f;spread<=60.f;spread+=5.f) {
   CameraPoint pts[]={{-spread,0},{spread,0}};
   const float z=accommodateCameraFrame(base,pts,2,2.22f,6.4f).zoom;
   require(z<=1.f && z>=0.5f,"every spread zooms within [0.5, 1]");
  }
 }
 // --- CinematicCamera: the accommodated base drives idle and return ---
 {
  CinematicCamera cam; QteSequence q;
  require(sameFrame(cam.baseFrame(),base),"the gameplay base defaults to the gameplay frame");
  cam.update(nullptr,q,false);
  require(sameFrame(cam.frame(),base),"an idle camera rests at the gameplay frame");
  CameraFrame acc=base; acc.panX=2.f; acc.panZ=-1.f; acc.zoom=0.8f;
  cam.setGameplayBase(acc);
  cam.update(nullptr,q,false);
  require(sameFrame(cam.frame(),acc),"an idle camera rests at the accommodated base");
  cam.update(nullptr,q,true);
  require(sameFrame(cam.frame(),base),"reduced motion pins the raw gameplay frame, ignoring the accommodated base");
  cam.holdCloseUp(1,1,1.6f);
  require(cam.frame().panX==1.f && cam.frame().panZ==1.f && cam.frame().zoom==1.6f,"a close-up overrides pan and zoom");
  require(canonVantage(cam.frame()),"a close-up keeps the vantage coefficients");
  for(int t=0;t<kCameraReturnTicks;t++) cam.update(nullptr,q,false);
  require(sameFrame(cam.frame(),acc),"the return blend lands on the accommodated base");
 }
 // --- Session wiring: aspect gating, market vs default, reduced motion ---
 {
  Session s;
  s.arena.players[0].x=-20; s.arena.players[1].x=20;
  s.updatePartyCamera(3);
  require(sameFrame(s.camera.baseFrame(),base),"no aspect set: accommodation is disabled and the base never moves");
  require(s.viewAspect==0.f,"the aspect defaults to unknown");
  s.setViewAspect(0.f); s.setViewAspect(-1.f); s.setViewAspect(std::numeric_limits<float>::quiet_NaN());
  require(s.viewAspect==0.f,"invalid aspects are rejected and leave accommodation disabled");
  s.setViewAspect(2.22f);
  require(s.viewAspect==2.22f,"a valid aspect is kept");
  s.updatePartyCamera(0);
  require(sameFrame(s.camera.baseFrame(),base),"no present players: accommodation leaves the base alone");
  s.opening.stage=OpeningStage::Fight;
  s.updatePartyCamera(3);
  require(near(s.camera.baseFrame().zoom,0.55f) && s.camera.baseFrame().panX==0.f,"the market fight uses the tighter market half-height");
  s.opening.stage=OpeningStage::OutsideMarket;
  s.updatePartyCamera(3);
  require(near(s.camera.baseFrame().zoom,0.65f),"outside the market the default half-height applies");
  s.world.exploring=true;
  for(int i=0;i<12;i++) { s.world.walkers[i].x=i<6?-20.f:20.f; s.world.walkers[i].z=0; }
  s.updatePartyCamera(4095);
  require(near(s.camera.baseFrame().zoom,0.65f),"exploration accommodates from walker positions with the default half-height");
  s.reducedMotion=true;
  s.camera.setGameplayBase(base);
  s.updatePartyCamera(4095);
  require(sameFrame(s.camera.baseFrame(),base),"reduced motion disables accommodation");
 }
 // --- Session step: the frame follows live walker positions ---
 {
  Session s;
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(4095);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory;
  s.world.enter(4095);
  s.world.area=AreaId::WorcesterCommon;
  for(int i=0;i<12;i++) { s.world.walkers[i].x=-6.6f+1.2f*static_cast<float>(i); s.world.walkers[i].z=3.f; }
  s.step(idle(),4095);
  // S4 (M-S4): with no aspect set, accommodation leaves the base alone
  // but the exploration follow still pans to the party centroid; the
  // projection stays the gameplay constants.
  const auto noAspect=s.camera.frame();
  int nearCount=0; const float leadX=s.world.walkers[0].x, leadZ=s.world.walkers[0].z;
  for(int i=0;i<12;i++) {
   const float dx=s.world.walkers[i].x-leadX, dz=s.world.walkers[i].z-leadZ;
   if(dx*dx+dz*dz<=20.25f) ++nearCount;
  }
  require(nearCount<12,"a party stretched across the district leaves the far cooks out of the picture");
  // The follow samples the party before this step's separation nudge, so the
  // pan is the lead cluster of the line as placed: x=-4.8, z=3, not the
  // full-party center at x=0.
  require(near(noAspect.panX,-4.8f) && near(noAspect.panZ,3.f),"with no aspect set, the picture stays on the lead's side of a spread party");
  require(noAspect.tiltY==base.tiltY && noAspect.tiltZ==base.tiltZ && noAspect.offsetY==base.offsetY && noAspect.zoom==base.zoom,"with no aspect set, the follow keeps the gameplay projection");
  s.setViewAspect(2.22f);
  s.step(idle(),4095);
  CameraPoint pts[12]; for(int i=0;i<12;i++) pts[i]={s.world.walkers[i].x,s.world.walkers[i].z};
  const auto accommodated=accommodateCameraFrame(base,pts,12,2.22f,std::max(6.4f,9.f/2.22f));
  const auto followed=s.camera.frame();
  // M-S4 composition: pan from the follow (the live centroid),
  // tilt/offset/zoom from the accommodated base.
  require(followed.panX<-3.f,"after another step the picture is still with the lead, not the far cooks");
  require(followed.tiltY==accommodated.tiltY && followed.tiltZ==accommodated.tiltZ && followed.offsetY==accommodated.offsetY && followed.zoom==accommodated.zoom,"after a step the frame keeps the accommodation's tilt, offset, and zoom");
 }
 std::cout<<"camera accommodation tests: "<<checks<<" checks passed\n";
}

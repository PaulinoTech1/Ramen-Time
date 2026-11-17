#include "gameplay/camera.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"camera assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool gameplayFrame(const CameraFrame& f) {
 return near(f.panX,0) && near(f.panZ,0) && near(f.tiltY,0.8f) && near(f.tiltZ,0.55f) && near(f.offsetY,-1.6f) && near(f.zoom,1);
}
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
} // namespace
int main() {
 // --- The gameplay frame is the exact current projection ---
 {
  const auto f=gameplayCameraFrame();
  require(gameplayFrame(f),"the gameplay frame reproduces the current projection constants exactly");
  require(near(townCameraFrame().zoom,kTownZoom) && townCameraFrame().zoom>1.f && townCameraFrame().zoom<=kCameraZoomMax,"town moves the camera closer without leaving the zoom limit");
  require(near(cameraFrameForPose(CameraPose{}).panX,0) && near(cameraFrameForPose(CameraPose{}).tiltY,0.8f),"the gameplay pose converts to the gameplay frame");
 }
 // --- No cinematic: the camera stays at the gameplay frame ---
 {
  CinematicCamera cam; QteSequence q;
  for(int i=0;i<120;i++) cam.update(nullptr,q,false);
  require(gameplayFrame(cam.frame()),"with no cinematic the camera never leaves the gameplay frame");
 }
 // --- Reduced motion: the camera never leaves the gameplay frame, even mid-cinematic ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  CinematicCamera cam; QteSequence q; q.begin(d->prompts,d->promptCount,true);
  for(int i=0;i<60;i++) { q.step(idle(),15); cam.update(d,q,true); }
  require(gameplayFrame(cam.frame()),"reduced motion pins the camera to the gameplay frame during a cinematic");
  cam.shake(20,0.5f); cam.update(d,q,true);
  require(gameplayFrame(cam.frame()),"reduced motion clears any shake");
 }
 // --- During a cinematic the camera follows the timeline (Fourth Egg) ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  CinematicCamera cam; QteSequence q; q.begin(d->prompts,d->promptCount,true);
  bool moved=false; bool bounded=true;
  for(int i=0;i<105 && !q.finished;i++) {
   q.step(idle(),15); cam.update(d,q,false);
   const auto f=cam.frame();
   if(!gameplayFrame(f)) moved=true;
   if(f.panX<-kCameraPanXMax || f.panX>kCameraPanXMax || f.panZ<-kCameraPanZMax || f.panZ>kCameraPanZMax || f.zoom<kCameraZoomMin || f.zoom>kCameraZoomMax) bounded=false;
  }
  require(moved,"the camera moves off the gameplay frame during the Fourth Egg");
  require(bounded,"the cinematic camera stays within the arena bounds and the zoom range");
 }
 // --- cameraPoseAtProgress samples the whole timeline ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  const auto* tl=cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),d->cameraTimeline);
  const auto first=cameraAt(*tl,0);
  const auto last=cameraAt(*tl,cameraTimelineTotalTicks(*tl));
  const auto p0=cameraPoseAtProgress(*tl,0.f);
  const auto p1=cameraPoseAtProgress(*tl,1.f);
  require(near(p0.tx,first.tx) && near(p0.tz,first.tz) && near(p0.zoom,first.zoom),"progress 0 samples the timeline's first key");
  require(near(p1.tx,last.tx) && near(p1.tz,last.tz) && near(p1.zoom,last.zoom),"progress 1 samples the timeline's last key");
  const auto mid=cameraPoseAtProgress(*tl,0.5f);
  require(near(mid.tx,cameraAt(*tl,cameraTimelineTotalTicks(*tl)/2).tx),"progress 0.5 samples the timeline's midpoint");
 }
 // --- Smooth return: after the cinematic the camera blends back over 30 ticks ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  CinematicCamera cam; QteSequence q; q.begin(d->prompts,d->promptCount,true);
  for(int i=0;i<15;i++) { q.step(idle(),15); cam.update(d,q,false); }
  // The Fourth Egg is a group prompt: every present player must dodge.
  auto dodge=idle(); for(auto& in:dodge) in.dodge=true; q.step(dodge,15); cam.update(d,q,false);
  for(int i=0;i<60 && !q.finished;i++) { q.step(idle(),15); cam.update(d,q,false); }
  require(q.finished,"the sequence finished before the return test");
  const auto atEnd=cam.frame();
  // The Fourth Egg timeline ends on a cinematic pose (zoom 1.1, panZ -1),
  // not the gameplay frame, so the return blend must move the camera.
  require(!gameplayFrame(atEnd),"the cinematic ends on a cinematic pose, not the gameplay frame");
  bool moved=false;
  for(int i=0;i<kCameraReturnTicks;i++) { const auto before=cam.frame(); cam.update(nullptr,q,false); if(!near(cam.frame().zoom,before.zoom) || !near(cam.frame().panZ,before.panZ)) moved=true; }
  require(moved,"the return blend moves the camera back toward gameplay");
  require(gameplayFrame(cam.frame()),"the return blend lands exactly on the gameplay frame after 30 ticks");
  cam.update(nullptr,q,false);
  require(gameplayFrame(cam.frame()),"the camera stays at the gameplay frame after the return");
 }
 // --- Shake is deterministic, bounded, and ends ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  auto run=[d] {
   CinematicCamera cam; QteSequence q; q.begin(d->prompts,d->promptCount,true);
   cam.shake(10,0.4f);
   std::array<float,10> xs{};
   for(int i=0;i<10;i++) { cam.update(d,q,false); xs[static_cast<std::size_t>(i)]=cam.frame().panX; }
   return xs;
  };
  const auto a=run(), b=run();
  bool same=true; for(int i=0;i<10;i++) if(a[static_cast<std::size_t>(i)]!=b[static_cast<std::size_t>(i)]) same=false;
  require(same,"a shake replays identically from the same seed");
  bool bounded=true; for(int i=0;i<10;i++) if(a[static_cast<std::size_t>(i)]<-0.4f || a[static_cast<std::size_t>(i)]>0.4f) bounded=false;
  require(bounded,"a shake stays within its magnitude");
  CinematicCamera cam; QteSequence q; q.begin(d->prompts,d->promptCount,true);
  cam.shake(10,0.4f);
  for(int i=0;i<11;i++) cam.update(d,q,false);
  require(cam.shakeTicks==0,"the shake ends after its ticks");
 }
 // --- A pose far outside the arena is clamped ---
 {
  CameraPose far; far.tx=100; far.tz=-100; far.zoom=5;
  const auto f=cameraFrameForPose(far);
  require(near(f.panX,kCameraPanXMax) && near(f.panZ,-kCameraPanZMax) && near(f.zoom,kCameraZoomMax),"a far-outside pose is clamped to the arena bounds and the zoom range");
 }
 // --- The camera timeline follows the EFFECTIVE window under Longer prompts ---
 {
  const auto* d=cinematicDefById("fourth_egg");
  const auto* tl=cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),d->cameraTimeline);
  require(tl!=nullptr,"the Fourth Egg timeline exists for the progress test");
  auto runToTick=[d](int bonus,int awaitTicks) {
   CinematicCamera cam; QteSequence q; q.begin(d->prompts,d->promptCount,true);
   q.windowBonus=bonus; // after begin, mirroring stepCinematic
   for(int i=0;i<15;i++) { q.step(idle(),15); cam.update(d,q,false); }
   require(q.state==QteState::AwaitingInput,"the prompt is live before the progress read");
   for(int i=0;i<awaitTicks;i++) { q.step(idle(),15); cam.update(d,q,false); }
   require(q.ticksInPrompt==awaitTicks,"the run sat the expected ticks into the prompt");
   return cam.frame();
  };
  const auto bonused=runToTick(30,12);
  const auto plain=runToTick(0,12);
  // One prompt: progress = 0.5 + 0.5*(0.2 + 0.6*ticks/effective
  // window). At 12 ticks the bonused run (78+30=108) reads progress
  // 0.6333 and the plain run (78) reads 0.6462, both inside the
  // timeline's interpolating span (ticks 114 and 116 of 180; past
  // tick 120 the timeline holds its last key, so a later probe could
  // not tell the two apart). The bonused camera must sit at the
  // effective-window pose, behind the plain camera.
  const float expected=0.5f+0.5f*(0.2f+0.6f*(12.f/108.f));
  const auto want=cameraFrameForPose(cameraPoseAtProgress(*tl,expected));
  require(near(bonused.zoom,want.zoom) && near(bonused.panZ,want.panZ),"the bonused camera sits at the effective-window progress, not the base-window progress");
  require(bonused.zoom>plain.zoom,"the bonused timeline runs slower than the plain timeline at the same tick");
 }
 std::cout<<"camera tests: "<<checks<<" checks passed\n";
}

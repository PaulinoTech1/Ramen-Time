// Cinematic camera (Cinematic Combat and Visual Overhaul, M5, Sections
// 13-16). The renderer (native.cpp) does not use a real 3D view matrix:
// its "camera" is a fixed oblique projection baked into box(): screen x
// is world x scaled, screen y mixes world y and world z, and there is a
// fixed vertical offset. A CameraFrame is that projection, parameterized,
// so the gameplay frame reproduces the current constants EXACTLY
// (pan 0, tilt .8/.55, offset -1.6, zoom 1) and a cinematic frame moves
// the camera by panning, zooming, and tilting around that baseline.
// The controller is driven by the QTE state machine, so the camera
// follows the cinematic's phases, not wall-clock time:
//   - CinematicStart + CameraTransition (the move-in): the timeline's
//     first half (progress 0 -> 0.5).
//   - The prompts (PromptPreparation, AwaitingInput, ResultAnimation):
//     the timeline's second half (0.5 -> 1), spread evenly across the
//     prompts, so any cinematic plays its full timeline however long the
//     player takes to answer.
//   - ReturnToGameplay / finished: the timeline is done; the controller
//     blends smoothly back to the gameplay frame over 30 ticks (no hard
//     cut). The blend starts from the frame the cinematic ended on.
// Reduced motion: the camera never leaves the gameplay frame and no
// shake is applied (Section 16). Bounds: the view center stays inside
// the 16x12 arena and the zoom stays in [0.5, 2].
// Camera shake is a deterministic offset (seeded LCG) added to the pan
// while shaking; the caller triggers it on impacts (the Fourth Egg
// strike, the transition ring). Shake is transient and never persisted.
#pragma once
#include <algorithm>
#include <cmath>
#include "cinematic.h"
#include "qte.h"
namespace ramen {
// The renderer's oblique projection, parameterized. gameplayCameraFrame()
// is the exact current projection: pan 0, tilt .8/.55, offset -1.6,
// zoom 1. box() in native.cpp consumes this frame.
struct CameraFrame {
 float panX{}, panZ{}; // view center in world units (0 = gameplay center)
 float tiltY{0.8f}, tiltZ{0.55f}; // oblique projection coefficients
 float offsetY{-1.6f}; // vertical screen offset
 float zoom{1.0f}; // >1 = closer (the renderer's halfZ is divided by zoom)
};
inline CameraFrame gameplayCameraFrame() { return CameraFrame{}; }
// The projection's visible half-width in world units (the screen's left
// and right edges, at the camera's pan). The arena is 14 wide (x [-7,7]),
// so on a wide screen halfW exceeds 7 and the sides show empty world
// unless the environment fills them (the backdrop in native.cpp).
inline float visibleHalfWidth(float aspect,float zoom) { return std::max(6.4f,9.f/aspect)/std::max(0.5f,zoom)*aspect; }
inline constexpr int kCameraReturnTicks=30; // smooth return to gameplay after a cinematic
inline constexpr float kCameraPanXMax=8.f; // the arena is 16 wide
inline constexpr float kCameraPanZMax=6.f; // the arena is 12 deep
inline constexpr float kCameraZoomMin=0.5f;
inline constexpr float kCameraZoomMax=2.f;
// Sample a timeline by normalized progress (0..1), so a cinematic plays
// its full timeline however long the player takes to answer the prompts.
inline CameraPose cameraPoseAtProgress(const CameraTimeline& tl,float progress) {
 const float p=std::clamp(progress,0.f,1.f);
 return cameraAt(tl,static_cast<int>(p*static_cast<float>(cameraTimelineTotalTicks(tl))));
}
// Convert a 3D camera pose to the renderer's projection frame, relative
// to the gameplay pose. At the gameplay pose the frame is exactly the
// gameplay frame (the tilt delta and the target-y offset are both zero).
// The tilt is the view direction's elevation, expressed as a delta from
// the gameplay pose's elevation, so the current hand-tuned coefficients
// (.8/.55) are preserved as the baseline.
inline CameraFrame cameraFrameForPose(const CameraPose& pose) {
 const CameraPose base{};
 const float baseDx=std::sqrt((base.x-base.tx)*(base.x-base.tx)+(base.z-base.tz)*(base.z-base.tz));
 const float baseE=std::atan2(base.y-base.ty,baseDx);
 const float dx=std::sqrt((pose.x-pose.tx)*(pose.x-pose.tx)+(pose.z-pose.tz)*(pose.z-pose.tz));
 const float e=std::atan2(pose.y-pose.ty,dx);
 CameraFrame f;
 f.panX=std::clamp(pose.tx-base.tx,-kCameraPanXMax,kCameraPanXMax);
 f.panZ=std::clamp(pose.tz-base.tz,-kCameraPanZMax,kCameraPanZMax);
 f.tiltY=std::clamp(0.8f+(std::cos(e)-std::cos(baseE)),0.5f,1.0f);
 f.tiltZ=std::clamp(0.55f+(std::sin(e)-std::sin(baseE)),0.2f,0.8f);
 f.offsetY=-1.6f-(pose.ty-base.ty);
 f.zoom=std::clamp(pose.zoom,kCameraZoomMin,kCameraZoomMax);
 return f;
}
struct CinematicCamera {
 CameraFrame current{gameplayCameraFrame()};
 int returnTicks{};
 CameraFrame returnFrom{gameplayCameraFrame()};
 int shakeTicks{};
 float shakeMagnitude{};
 unsigned shakeSeed{0x43414d52u}; // "CAMR"
 bool wasActive{};
 // Advance the camera one tick. def is the active cinematic (nullptr when
 // none) and q is its QTE sequence. Reduced motion pins the camera to the
 // gameplay frame and clears any shake.
 void update(const CinematicDef* def,const QteSequence& q,bool reducedMotion) {
  if(reducedMotion) { current=gameplayCameraFrame(); returnTicks=0; shakeTicks=0; wasActive=false; return; }
  const bool active=def!=nullptr && q.active();
  if(active) {
   wasActive=true; returnTicks=0;
   const auto* tl=cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),def->cameraTimeline);
   const float progress=cinematicProgress(q);
   const CameraPose pose=tl!=nullptr?cameraPoseAtProgress(*tl,progress):CameraPose{};
   current=cameraFrameForPose(pose);
  } else {
   if(wasActive) { wasActive=false; returnFrom=current; returnTicks=kCameraReturnTicks; }
   if(returnTicks>0) {
    --returnTicks;
    const float f=1.f-static_cast<float>(returnTicks)/static_cast<float>(kCameraReturnTicks);
    current=lerpFrame(returnFrom,gameplayCameraFrame(),f);
    if(returnTicks==0) current=gameplayCameraFrame();
   } else {
    current=gameplayCameraFrame();
   }
  }
  if(shakeTicks>0) {
   --shakeTicks;
   // Deterministic LCG offsets, so a shake replays identically in tests.
   shakeSeed=shakeSeed*1664525u+1013904223u;
   const float ox=((shakeSeed>>8)%1000)/1000.f-0.5f;
   shakeSeed=shakeSeed*1664525u+1013904223u;
   const float oz=((shakeSeed>>8)%1000)/1000.f-0.5f;
   current.panX=std::clamp(current.panX+ox*shakeMagnitude,-kCameraPanXMax,kCameraPanXMax);
   current.panZ=std::clamp(current.panZ+oz*shakeMagnitude,-kCameraPanZMax,kCameraPanZMax);
  }
 }
 // Hold a close-up on a point (a phase-transition cutscene): pan to the
 // point and zoom in. The return blend is re-armed each tick, so when the
 // hold ends the camera glides back to the gameplay frame over 30 ticks.
 void holdCloseUp(float x,float z,float zoom) {
  current=gameplayCameraFrame();
  current.panX=std::clamp(x,-kCameraPanXMax,kCameraPanXMax);
  current.panZ=std::clamp(z,-kCameraPanZMax,kCameraPanZMax);
  current.zoom=std::clamp(zoom,kCameraZoomMin,kCameraZoomMax);
  returnFrom=current; returnTicks=kCameraReturnTicks; wasActive=false;
 }
 // Trigger a shake (an impact: the Fourth Egg strike, the transition
 // ring). Ticks and magnitude are in world units of pan offset.
 void shake(int ticks,float magnitude) { shakeTicks=ticks; shakeMagnitude=magnitude; }
 CameraFrame frame() const { return current; }
 private:
 static CameraFrame lerpFrame(const CameraFrame& a,const CameraFrame& b,float f) {
  CameraFrame r;
  r.panX=a.panX+(b.panX-a.panX)*f; r.panZ=a.panZ+(b.panZ-a.panZ)*f;
  r.tiltY=a.tiltY+(b.tiltY-a.tiltY)*f; r.tiltZ=a.tiltZ+(b.tiltZ-a.tiltZ)*f;
  r.offsetY=a.offsetY+(b.offsetY-a.offsetY)*f; r.zoom=a.zoom+(b.zoom-a.zoom)*f;
  return r;
 }
 // Normalized timeline progress (0..1) from the QTE state machine.
 static float cinematicProgress(const QteSequence& q) {
  constexpr float moveIn=0.5f; // the move-in plays the timeline's first half
  const int n=std::max(1,q.promptCount);
  const float span=moveIn/static_cast<float>(n); // each prompt's share of the second half
  const float spanStart=moveIn+span*static_cast<float>(q.current);
  switch(q.state) {
   case QteState::CinematicStart: return moveIn*0.5f*static_cast<float>(q.stateTicks)/static_cast<float>(kQteCinematicStartTicks);
   case QteState::CameraTransition: return moveIn*0.5f+moveIn*0.5f*static_cast<float>(q.stateTicks)/static_cast<float>(kQteCameraTransitionTicks);
   case QteState::PromptPreparation: return spanStart+span*0.2f*static_cast<float>(q.stateTicks)/static_cast<float>(kQtePromptPreparationTicks);
   case QteState::AwaitingInput: {
    const int w=std::max(1,q.activePrompt().windowTicks);
    return spanStart+span*(0.2f+0.6f*static_cast<float>(std::min(q.ticksInPrompt,w))/static_cast<float>(w));
   }
   case QteState::ResultAnimation: return spanStart+span*(0.8f+0.2f*static_cast<float>(q.stateTicks)/static_cast<float>(kQteResultAnimationTicks));
   default: return 1.f;
  }
 }
};
} // namespace ramen

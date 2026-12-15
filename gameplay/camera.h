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
#include "world.h" // ExplorationCamera reads DistrictWorld (no cycle: world.h never reaches camera.h)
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
// Town is the same oblique view, pulled in so a cook's hat still reads.
// Gates at x = ±6 stay inside a 16:9 frame at this zoom.
inline constexpr float kTownZoom=1.18f; // pulled out from 1.45f so districts and street gates read open and navigable
inline CameraFrame townCameraFrame() { CameraFrame f=gameplayCameraFrame(); f.zoom=kTownZoom; return f; }
inline constexpr int kCameraReturnTicks=30; // smooth return to gameplay after a cinematic
inline constexpr float kCameraPanXMax=8.f; // the arena is 16 wide
inline constexpr float kCameraPanZMax=6.f; // the arena is 12 deep
inline constexpr float kCameraZoomMin=0.5f;
inline constexpr float kCameraZoomMax=2.f;
// Party accommodation (expansion Phase F): the shared camera keeps
// every present player in view as the party spreads, within the FIXED
// oblique vantage. Accommodation moves ONLY pan and zoom: tilt, offset,
// and the projection itself are canon and never change. The fit is
// minimal-shift: when the party already fits the base frame the base
// frame is returned exactly (bit-identical fields), so clustered play
// never moves the camera; pan shifts only as far as the fit requires,
// and zoom steps out (never in past 1.0) only when panning cannot fit
// the spread. The bounding box is quantized outward to a 0.5-unit grid
// and zoom to 0.05 steps, so slow party drift does not swim the frame.
// Pan stays inside the existing arena bounds and zoom inside [0.5, 1];
// a spread that fits neither is centered as well as possible at zoom
// 0.5 (best effort, documented). baseHalfHeight is the UNZOOMED half
// height (the market or default formula from the renderer); the caller
// supplies the live aspect. Invalid inputs return base unchanged.
struct CameraPoint { float x{}, z{}; };
inline CameraFrame accommodateCameraFrame(const CameraFrame& base,const CameraPoint* points,int count,float aspect,float baseHalfHeight) {
 // Arena depth 5: a corrupt base frame (NaN offset/tilt/pan/zoom)
 // was copied into every result. Fall back to the gameplay frame.
 if(!std::isfinite(base.panX)||!std::isfinite(base.panZ)||!std::isfinite(base.tiltY)||!std::isfinite(base.tiltZ)||!std::isfinite(base.offsetY)||!std::isfinite(base.zoom)) return gameplayCameraFrame();
 if(points==nullptr || count<=0 || aspect<=0.f || baseHalfHeight<=0.f || !std::isfinite(aspect) || !std::isfinite(baseHalfHeight)) return base;
 if(!std::isfinite(points[0].x) || !std::isfinite(points[0].z)) return base;
 float minX=points[0].x,maxX=points[0].x,minZ=points[0].z,maxZ=points[0].z;
 for(int i=1;i<count;i++) {
  if(!std::isfinite(points[i].x) || !std::isfinite(points[i].z)) return base;
  minX=std::min(minX,points[i].x); maxX=std::max(maxX,points[i].x);
  minZ=std::min(minZ,points[i].z); maxZ=std::max(maxZ,points[i].z);
 }
 // Quantize the box outward to the stability grid, then fit against it.
 minX=std::floor(minX*2.f)/2.f; maxX=std::ceil(maxX*2.f)/2.f;
 minZ=std::floor(minZ*2.f)/2.f; maxZ=std::ceil(maxZ*2.f)/2.f;
 constexpr float kMargin=0.08f; // edge margin, in NDC units
 constexpr float kHeadroom=1.5f; // player height: the fit covers heads, not just feet
 const float fit=1.f-kMargin;
 const float tiltZ=std::max(0.01f,base.tiltZ);
 for(int step=0;step<=10;step++) {
  const float zoom=1.f-0.05f*static_cast<float>(step);
  const float halfZ=baseHalfHeight/zoom;
  const float halfW=halfZ*aspect;
  const float reach=halfW*fit;
  float panXLo=maxX-reach,panXHi=minX+reach;
  panXLo=std::max(panXLo,-kCameraPanXMax); panXHi=std::min(panXHi,kCameraPanXMax);
  if(panXLo>panXHi) continue;
  // Screen y = (wy*tiltY - (wz-panZ)*tiltZ + offsetY)/halfZ. The box
  // extremes are (wy=0, wz=maxZ) low and (wy=headroom, wz=minZ) high.
  // Solve each bound for the panZ interval that keeps it in view.
  const float panZLo=maxZ-(base.offsetY+fit*halfZ)/tiltZ;
  const float panZHi=minZ-(kHeadroom*base.tiltY+base.offsetY-fit*halfZ)/tiltZ;
  const float zLo=std::max(panZLo,-kCameraPanZMax),zHi=std::min(panZHi,kCameraPanZMax);
  if(zLo>zHi) continue;
  const float panX=0.f<panXLo?panXLo:(0.f>panXHi?panXHi:0.f);
  const float panZ=0.f<zLo?zLo:(0.f>zHi?zHi:0.f);
  if(zoom==1.f && panX==0.f && panZ==0.f) return base;
  CameraFrame out=base; out.panX=panX; out.panZ=panZ; out.zoom=zoom;
  return out;
 }
 // Nothing fits even at zoom 0.5: center the box as well as the pan
 // bounds allow, at the widest zoom. Best effort, never a crash.
 CameraFrame out=base;
 out.panX=std::clamp((minX+maxX)*0.5f,-kCameraPanXMax,kCameraPanXMax);
 out.panZ=std::clamp((minZ+maxZ)*0.5f,-kCameraPanZMax,kCameraPanZMax);
 out.zoom=kCameraZoomMin;
 return out;
}
// The projection's visible half-width in world units (the screen's left
// and right edges, at the camera's pan). The arena is 14 wide (x [-7,7]),
// so on a wide screen halfW exceeds 7 and the sides show empty world
// unless the environment fills them (the backdrop in native.cpp).
inline float visibleHalfWidth(float aspect,float zoom) { if(!std::isfinite(aspect)||aspect<=0) aspect=16.f/9.f; if(!std::isfinite(zoom)||zoom<=0) zoom=1.f; return std::max(6.4f,9.f/aspect)/std::max(0.5f,zoom)*aspect; } // arena depth 5: NaN aspect/zoom gave a NaN half-width
// Seamless exploration camera (Stream 4): the exploration camera follows
// the party centroid in continuous world coordinates across area
// boundaries, with no snap.
//
// The problem: walker positions are per-area local coordinates (x in
// [-7,7], z in [-9.28,9.28]), and gate travel teleports the party from one
// area's gate to the adjacent area's opposite gate (Market east gate +6
// -> Canal west gate arrival -4.5). A camera that panned to the local
// centroid would snap ~10.5 units west on every eastward crossing.
//
// The fix: the camera keeps a persistent world frame. focus is the party
// centroid expressed in that frame; offset converts the current area's
// local coordinates into it. On a gate crossing the offset is shifted by
// the gate transform (east/west: 12 units, the gate-to-gate pitch;
// north/south: 17.56 units), so the world focus moves only by the party's
// own movement that tick. The rendered frame is the focus re-expressed in
// the current area's local coordinates, so the existing renderer (which
// draws the current area in local coordinates) needs no change. The
// frame composes with the passed base (decision M-S4): pan comes from
// the world focus, tilt/offset/zoom come from the base, so Phase F
// accommodation is preserved instead of snapped back.
//
// Non-gate area changes (Technocopia entry/exit, the elevator, returning
// to the counter) are scene changes, not walks through a gate: the camera
// re-anchors there (a cut), exactly as the world teleports the party.
inline constexpr float kWorldGatePitchX=12.f; // east gate +6 to west gate -6
inline constexpr float kWorldGatePitchZ=17.56f; // south gate +8.78 to north gate -8.78
// The exploration pan clamp: the view center may sit past the walk edge
// (x +/-7, z +/-9.28) into the adjacent area's strip, so it is the camera
// bounds (+/-8, +/-6), not the walk bounds. The world focus itself is
// never clamped: it runs the whole chain.
inline constexpr float kExplorationPanXMax=kCameraPanXMax;
// The exploration pan bound is NOT the arena bound (kCameraPanZMax=6,
// the 12-deep fight arena): the walk edge is z +/-9.28 and the centre
// may sit 2.2 past it into the adjacent strip, as before (3.8 -> 6).
inline constexpr float kExplorationPanZMax=11.48f;
struct ExplorationCamera {
 bool anchored{};
 AreaId area{AreaId::Market};
 float offsetX{}, offsetZ{}; // current-area local -> continuous world
 float focusX{}, focusZ{}; // party centroid in continuous world coords
 // Gate-crossing glide (gate audit 2026-12-08): the world focus was
 // continuous, but the RENDERED pan is the new area's local centroid,
 // so the background snapped 9.5-16 units on every crossing while
 // the party stayed centred. On a gate crossing the rendered pan now
 // starts where the previous frame's pan sits in the new area's
 // coordinates (shifted by the 16 / 21.56 tile pitch the neighbour
 // floors are drawn at, so the street behind the party does not
 // move on screen) and eases to the party centroid over 18 ticks.
 // Transient presentation state, never saved.
 static constexpr int kGateGlideTicks=18;
 int glideTicks{};
 float glideFromX{}, glideFromZ{}; // rendered pan at glide start, new-area local
 float panX{}, panZ{}; // last rendered pan, current-area local
 // Advance one tick from the live world. presence is the 12-bit player
 // mask. The picture stays with the lowest present slot and the players
 // within 4.5 of them, so a wanderer at the far gate does not shrink the district.
 void update(const DistrictWorld& world,unsigned presence) {
  // The picture stays with the lead and whoever is near them. A cook
  // who wanders to the far gate does not shrink the district for
  // everyone else. Hold Guard and Dodge to pull them back.
  int lead=-1;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { lead=static_cast<int>(i); break; }
  float cx=0,cz=0; int count=0;
  if(lead>=0) {
   const float lx=world.walkers[static_cast<unsigned>(lead)].x, lz=world.walkers[static_cast<unsigned>(lead)].z;
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
    const float dx=world.walkers[i].x-lx, dz=world.walkers[i].z-lz;
    if(dx*dx+dz*dz<=20.25f) { cx+=world.walkers[i].x; cz+=world.walkers[i].z; ++count; } // 4.5 units of the lead
   }
  }
  if(count) { cx/=static_cast<float>(count); cz/=static_cast<float>(count); } else { cx=world.walkers[0].x; cz=world.walkers[0].z; }
  if(!anchored) { area=world.area; offsetX=0; offsetZ=0; focusX=cx; focusZ=cz; panX=cx; panZ=cz; anchored=true; return; }
  if(world.area!=area) {
   const auto& def=kAreas[static_cast<std::size_t>(area)];
   // Tile pitch: neighbour floors draw edge-to-edge at 16 / 21.56
   // (areaNeighborOffset), so the previous pan re-expressed in the
   // new area shifts by that pitch, not the gate-to-gate pitch.
   if(world.area==def.east) { offsetX+=kWorldGatePitchX; glideFromX=panX-16.f; glideFromZ=panZ; }
   else if(world.area==def.west) { offsetX-=kWorldGatePitchX; glideFromX=panX+16.f; glideFromZ=panZ; }
   else if(world.area==def.south) { offsetZ+=kWorldGatePitchZ; glideFromX=panX; glideFromZ=panZ-21.56f; }
   else if(world.area==def.north) { offsetZ-=kWorldGatePitchZ; glideFromX=panX; glideFromZ=panZ+21.56f; }
   else { area=world.area; offsetX=0; offsetZ=0; focusX=cx; focusZ=cz; panX=cx; panZ=cz; glideTicks=0; return; } // scene change: re-anchor (a cut)
   area=world.area;
   glideTicks=kGateGlideTicks;
  }
  focusX=cx+offsetX; focusZ=cz+offsetZ;
  if(glideTicks>0) {
   const float t=1.f-static_cast<float>(glideTicks)/static_cast<float>(kGateGlideTicks);
   const float e=1.f-(1.f-t)*(1.f-t); // ease-out: fast settle, no overshoot
   panX=glideFromX+(cx-glideFromX)*e;
   panZ=glideFromZ+(cz-glideFromZ)*e;
   --glideTicks;
   if(glideTicks==0) { panX=cx; panZ=cz; }
  } else { panX=cx; panZ=cz; }
 }
 // The rendered frame: the pan (party centroid, or the gate glide
 // easing toward it) in the current area's local coordinates, clamped
 // to the exploration pan bounds outside a glide, composed with the
 // passed base (the accommodated gameplayBase at the Session call
 // site). Tilt, offset and zoom come from the base; only the pan moves.
 CameraFrame frame(const CameraFrame& base) const {
  CameraFrame f=base;
  if(glideTicks>0) { f.panX=panX; f.panZ=panZ; } // glide start sits in the previous area's strip, past the clamp
  else {
   f.panX=std::clamp(panX,-kExplorationPanXMax,kExplorationPanXMax);
   f.panZ=std::clamp(panZ,-kExplorationPanZMax,kExplorationPanZMax);
  }
  return f;
 }
 float worldFocusX() const { return focusX; }
 float worldFocusZ() const { return focusZ; }
};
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
 // The gameplay frame the camera rests at and returns to. Phase F
 // party accommodation writes this (setGameplayBase); it defaults to
 // the gameplay frame, so behavior is unchanged until accommodation
 // runs. Reduced motion ignores it and pins the raw gameplay frame.
 CameraFrame gameplayBase{gameplayCameraFrame()};
 void setGameplayBase(const CameraFrame& f) { gameplayBase=f; }
 CameraFrame baseFrame() const { return gameplayBase; }
 int returnTicks{};
 CameraFrame returnFrom{gameplayCameraFrame()};
 int shakeTicks{};
 float shakeMagnitude{};
 unsigned shakeSeed{0x43414d52u}; // "CAMR"
 bool wasActive{};
 ExplorationCamera exploration{}; // seamless exploration follow (Stream 4)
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
    current=lerpFrame(returnFrom,gameplayBase,f);
    if(returnTicks==0) current=gameplayBase;
   } else {
    current=gameplayBase;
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
  current=gameplayBase;
  current.panX=std::clamp(x,-kCameraPanXMax,kCameraPanXMax);
  current.panZ=std::clamp(z,-kCameraPanZMax,kCameraPanZMax);
  current.zoom=std::clamp(zoom,kCameraZoomMin,kCameraZoomMax);
  returnFrom=current; returnTicks=kCameraReturnTicks; wasActive=false;
 }
 // Trigger a shake (an impact: the Fourth Egg strike, the transition
 // ring). Ticks and magnitude are in world units of pan offset.
 void shake(int ticks,float magnitude) { shakeTicks=ticks; shakeMagnitude=magnitude; }
 CameraFrame frame() const { return current; }
 // Exploration follow (seamless world, decision M-S4): when no return
 // blend or shake owns the camera and the party is exploring, pan the
 // camera to the lead and the players within 4.5 of them,
 // composed with the accommodated gameplayBase (tilt/offset/zoom from
 // the base, pan from the world focus). Reduced motion is gated by the
 // Session call site, not here: the follow moves the camera, which is
 // exactly what the reduced-motion pin exists to prevent.
 void followExploration(const DistrictWorld& world,unsigned presence) {
  if(returnTicks>0 || shakeTicks>0) return; // a blend or shake owns the frame
  exploration.update(world,presence);
  current=exploration.frame(gameplayBase);
 }
 const ExplorationCamera& explorationCamera() const { return exploration; }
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
    const int w=std::max(1,q.effectiveWindowTicks(q.activePrompt().windowTicks));
    return spanStart+span*(0.2f+0.6f*static_cast<float>(std::min(q.ticksInPrompt,w))/static_cast<float>(w));
   }
   case QteState::ResultAnimation: return spanStart+span*(0.8f+0.2f*static_cast<float>(q.stateTicks)/static_cast<float>(kQteResultAnimationTicks));
   default: return 1.f;
  }
 }
};
} // namespace ramen

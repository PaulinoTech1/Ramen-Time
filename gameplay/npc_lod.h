// NPC camera-aware culling + LOD selection (25-NPC optimization,
// Stream 3; culling half merged, LOD 1/2 builders re-authored
// separately -- see the note at the end of this comment).
//
// DERIVED VISIBILITY BOUNDS (from the ACTUAL fixed oblique projection,
// not a perspective camera). The renderer projects a world point
// (wx, wy, wz) to NDC as (box_batch.h addBox, gfx.h vertex shader,
// native.cpp guide() all agree):
//   sx = (wx - panX) / (halfH * aspect)
//   sy = (wy * tiltY - (wz - panZ) * tiltZ + offsetY) / halfH
//   halfH = base / zoom,  base = max(6.4, 9/aspect) outdoors
//                          base = max(5.6, 11.5/aspect) Market/arena
//                          (marketViewHalfHeight, market_space.h)
//   gameplay frame: pan 0, tiltY 0.8, tiltZ 0.55, offsetY -1.6, zoom 1
//   (camera.h gameplayCameraFrame; zoom clamped [0.5, 2], panX [-8, 8],
//   panZ [-6, 6], tiltY [0.5, 1.0], tiltZ [0.2, 0.8]).
// A point is on screen iff |sx| <= 1 and |sy| <= 1. For a character
// whose feet are at wy = 0 and whose top (chef hat + bob) is at
// wy = H, the union over wy in [0, H] gives the world-space bounds:
//   |x - panX| <= halfH * aspect            (plus half-width margin)
//   zMin = panZ + (offsetY - halfH) / tiltZ
//   zMax = panZ + (H * tiltY + offsetY + halfH) / tiltZ
// (zMin comes from the feet at the bottom edge, zMax from the head at
// the top edge; tiltY > 0, so the head pushes the far edge further.)
//
// WORKED NUMBERS, gameplay frame, zoom 1, H = 1.75 (see kNpcTopY):
//   aspect 2.226 (Pixel 10 Pro XL landscape, 2992x1344):
//     outdoor halfH = 6.4, halfW = 14.25; x in [-14.25, 14.25],
//     z in [-14.55, 11.27]. The whole 16x12 arena (x +/-6.5, z +/-3.5)
//     is visible: at zoom 1 culling never fires outdoors, by design.
//     Market base = max(5.6, 11.5/2.226) = 5.6, halfH = 5.6,
//     halfW = 12.47; x in [-12.47, 12.47], z in [-13.09, 10.36].
//   aspect 16:9 (1.778): outdoor halfH = 6.4, halfW = 11.38,
//     z in [-14.55, 11.27]; Market halfH = 6.47, halfW = 11.49,
//     z in [-14.67, 11.39].
//   zoom 2 (closest): halfH halves, halfW = 7.12 at aspect 2.226,
//     z in [-8.73, 5.45]: edge NPCs can leave the frame, and a
//     cinematic pan (panX up to +/-8, panZ up to +/-6) shifts the
//     whole window, which is where culling actually bites.
//   zoom 0.5 (farthest): halfH = 12.8, halfW = 28.49 at aspect 2.226:
//     nothing in any area can be culled; LOD does the work instead.
// Indoor vs outdoor: Technocopia interiors are drawn while exploring,
// so they use the OUTDOOR base (marketProjection is false there;
// native.cpp sets it only in Market/arena mode). Interiors have no
// pedestrians (pedestrianCountForArea is 0) and no roster NPCs, so
// the bounds matter there only for future occupants. The Market
// (arena) base is slightly narrower vertically (5.6 vs 6.4 at wide
// aspect), so the same character is a touch larger on screen there.
//
// LOD THRESHOLDS are on PROJECTED SCREEN SIZE: the character's height
// in NDC, hNdc = H * tiltY / halfH (feet-to-head at fixed z), i.e.
// fraction of screen height = hNdc / 2. At the Pixel landscape
// gameplay frame hNdc = 1.75*0.8/6.4 = 0.219 (10.9% of screen height).
//   LOD 0 Near:   hNdc >= 0.18  (9.0% of screen height)
//   LOD 1 Medium: hNdc >= 0.09  (4.5% of screen height)
//   LOD 2 Far:    below that
// Hysteresis (separate up/down thresholds, +/-0.01 NDC around each
// boundary) stops flicker when a character sits on a threshold:
// downgrade 0->1 at < 0.17, upgrade 1->0 at >= 0.19; downgrade 1->2
// at < 0.085, upgrade 2->1 at >= 0.095. A character re-entering from
// Culled is classified directly by size (no hysteresis state to
// resume from), so it never needs two frames to climb back to Near.
//
// SAFETY: culling and LOD touch RENDERING ONLY. They never read or
// write gameplay state: an offscreen NPC keeps its schedule, story
// flags, dialogue progression and save persistence exactly as if it
// were drawn (NpcRoster::step / talk / recordEvent are untouched by
// this header). Roster NPCs that are the current interaction target
// (or in an important story/interaction position: the caller passes
// isInteractionTarget = true for either) are pinned to LOD 0 and are
// never downgraded to an unreadable placeholder, whatever their size.
// Culling is conservative: a 0.40 world-unit x margin and a 0.35
// world-unit z margin keep characters near screen edges until they
// are genuinely outside, cover accessories/heads (widest extent is
// the cane at x +0.36, tallest is the chef/tall hat at ~1.74), and
// absorb camera shake (pan jitter <= 0.25 world units at magnitude
// 0.5) and the 30-tick cinematic return blend, which only ever moves
// the frame this header is handed. Multiplayer changes nothing here:
// all players share the one fixed oblique frame; there is no
// per-player camera. The caller passes the CURRENT CameraFrame
// (CinematicCamera::frame(), including holdCloseUp pans and shake);
// this header invents no camera of its own.
//
// LOD 1/2 BUILDERS ARE NOT IN THIS HEADER. The 25-NPC tree's
// LOD 1/2 builders duplicate the LEGACY figure geometry; landing
// them would make far NPCs visibly revert to the pre-Anime look
// (boxy proportions, legacy face part, heights off by up to 0.105),
// so they are re-authored separately from the anime vocabulary
// (anime_kit.h) and land only when their height/silhouette pins hold
// against the anime LOD 0. What lands here is the culling test and
// the LOD selection contract (thresholds, hysteresis, target
// pinning): no draw path consumes Medium/Far yet, and every drawn
// figure is LOD 0. When the re-authored builders land, their part
// layouts will differ from LOD 0 and must be cached/keyed per
// (look, lod) and never substituted for the LOD 0 layout; the mesh
// cache key already reserves the lod field.
#pragma once
#include <algorithm>
#include <cmath>
#include "camera.h"
#include "market_space.h"
#include "shadow_map.h"
namespace ramen {
// A character's top extent, before the height scale: the tallest
// LOD 0 feature is the chef hat / tall hat at ~1.71 (cylinder centre
// 1.58 + half-height 0.125) plus the 0.03 walk bob, rounded up.
inline constexpr float kNpcTopY=1.75f;
// Conservative screen-edge margins, in world units. x: the cane
// reaches x +0.36 and the satchel x +0.29; 0.40 covers both plus
// camera shake (pan jitter <= 0.25 at shake magnitude 0.5).
// z: feet/apron reach z +0.15, back items z -0.22; 0.35 covers both
// plus the z shift of one frame of cinematic pan.
inline constexpr float kCullMarginX=0.40f;
inline constexpr float kCullMarginZ=0.35f;
// Projected-height (NDC) thresholds. See the header comment for the
// derivation; the up/down split is the hysteresis band.
inline constexpr float kLodNearDown=0.17f;   // Near -> Medium below this
inline constexpr float kLodNearUp=0.19f;     // Medium -> Near at/above this
inline constexpr float kLodMediumDown=0.085f; // Medium -> Far below this
inline constexpr float kLodMediumUp=0.095f;  // Far -> Medium at/above this
enum class NpcLod { Near, Medium, Far, Culled };
// The view's vertical half-size in world units, exactly as the
// renderer computes it (native.cpp viewHalfHeight): the base half-
// height for the aspect (outdoor, or the Market/arena base when
// marketProjection is true) divided by the zoom. Zoom is clamped to
// the camera's [0.5, 2] range, matching camera.h.
inline float lodHalfHeight(float aspect,float zoom,bool marketProjection) {
 const float a=std::isfinite(aspect) && aspect>0.1f ? aspect : 1.f;
 const float z=std::clamp(std::isfinite(zoom) ? zoom : 1.f,kCameraZoomMin,kCameraZoomMax);
 const float base=marketProjection ? marketViewHalfHeight(a) : std::max(6.4f,9.f/a);
 return base/z;
}
// The character's top height in world units at its height scale,
// including the idle/walk bob. LOD 2 drops the bob, but culling must
// use the LOD 0 extent: a character culled at its bob peak would pop.
inline float npcTopHeight(float heightScale) {
 const float s=std::isfinite(heightScale) && heightScale>0.f ? heightScale : 1.f;
 return kNpcTopY*s+0.03f;
}
// World-space visibility bounds for a character of the given height
// scale, from the projection derivation in the header comment. The
// bounds already include the edge margins, so a character whose
// centre is inside them is on screen (or close enough that dropping
// it would pop). tiltZ is clamped to the camera's [0.2, 0.8] range;
// a zero or negative tiltZ would divide by zero and never occurs in
// a frame produced by camera.h.
struct NpcViewBounds { float xMin{}, xMax{}, zMin{}, zMax{}; };
inline NpcViewBounds npcViewBounds(const CameraFrame& frame,float aspect,bool marketProjection,float heightScale) {
 const float halfH=lodHalfHeight(aspect,frame.zoom,marketProjection);
 const float halfW=halfH*(std::isfinite(aspect) && aspect>0.1f ? aspect : 1.f);
 const float tiltY=std::clamp(frame.tiltY,0.5f,1.0f);
 const float tiltZ=std::clamp(frame.tiltZ,0.2f,0.8f);
 const float top=npcTopHeight(heightScale);
 NpcViewBounds b;
 b.xMin=frame.panX-halfW-kCullMarginX;
 // Shadow reach: a character just past the sun-side edge casts
 // into view (shadow displacement -sun.xz/sun.y * top), so the
 // sun-side bounds extend by that displacement; the far side
 // keeps the plain margin because shadows fall away from it.
 b.xMax=frame.panX+halfW+kCullMarginX+kShadowSunDir[0]/kShadowSunDir[1]*top;
 b.zMin=frame.panZ+(frame.offsetY-halfH)/tiltZ-kCullMarginZ;
 b.zMax=frame.panZ+(top*tiltY+frame.offsetY+halfH)/tiltZ+kCullMarginZ+kShadowSunDir[2]/kShadowSunDir[1]*top;
 return b;
}
// Pure culling test: true when any part of the character (feet to
// head, including accessories, at its height scale) can be on screen
// under the given frame. Non-finite positions are never visible.
// Rendering visibility never affects gameplay state; see the header
// comment.
inline bool npcVisible(float x,float z,float heightScale,const CameraFrame& frame,float aspect,bool marketProjection) {
 if(!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(heightScale)) return false;
 const auto b=npcViewBounds(frame,aspect,marketProjection,heightScale);
 return x>=b.xMin && x<=b.xMax && z>=b.zMin && z<=b.zMax;
}
// Projected character height in NDC units (feet-to-head at fixed z:
// hNdc = topY * tiltY / halfH). Divide by 2 for the fraction of
// screen height. This is the camera-aware size LOD is keyed on: it
// moves with zoom, pan-independent, aspect-aware, and identical for
// every character at the same height scale in the same frame.
inline float projectedNpcHeightNdc(float heightScale,const CameraFrame& frame,float aspect,bool marketProjection) {
 const float halfH=lodHalfHeight(aspect,frame.zoom,marketProjection);
 if(!(halfH>0.f)) return 0.f;
 return npcTopHeight(heightScale)*std::clamp(frame.tiltY,0.5f,1.0f)/halfH;
}
// LOD from projected size with hysteresis against the current LOD,
// so a character hovering on a threshold does not oscillate. Culled
// has no hysteresis state: classify directly by size (a re-entering
// character lands on its correct LOD in one frame).
inline NpcLod lodForProjectedHeight(float hNdc,NpcLod current) {
 if(!std::isfinite(hNdc) || hNdc<0.f) hNdc=0.f;
 switch(current) {
  case NpcLod::Near: return hNdc<kLodNearDown ? NpcLod::Medium : NpcLod::Near;
  case NpcLod::Medium:
   if(hNdc>=kLodNearUp) return NpcLod::Near;
   if(hNdc<kLodMediumDown) return NpcLod::Far;
   return NpcLod::Medium;
  case NpcLod::Far: return hNdc>=kLodMediumUp ? NpcLod::Medium : NpcLod::Far;
  case NpcLod::Culled:
   if(hNdc>=kLodNearDown) return NpcLod::Near;
   if(hNdc>=kLodMediumDown) return NpcLod::Medium;
   return NpcLod::Far;
 }
 return NpcLod::Far;
}
// Full per-NPC decision: cull when offscreen, pin roster/interaction
// targets to Near, otherwise size + hysteresis. isInteractionTarget
// must be true when the NPC is the current interaction target OR in
// an important story/interaction position; the caller owns that
// knowledge (nearestNpc / the active conversation), this header only
// enforces the pin.
inline NpcLod selectNpcLod(float x,float z,float heightScale,const CameraFrame& frame,float aspect,bool marketProjection,NpcLod current,bool isInteractionTarget) {
 if(!npcVisible(x,z,heightScale,frame,aspect,marketProjection)) return NpcLod::Culled;
 if(isInteractionTarget) return NpcLod::Near;
 return lodForProjectedHeight(projectedNpcHeightNdc(heightScale,frame,aspect,marketProjection),current);
}
// Roster-NPC variant of the same decision, spelled out so the call
// site in drawDistrict cannot silently drop the protection: a roster
// NPC is pinned to Near while targeted or in a story position, and
// otherwise follows the same cull/size rules as any NPC.
inline NpcLod selectRosterNpcLod(float x,float z,float heightScale,const CameraFrame& frame,float aspect,bool marketProjection,NpcLod current,bool isCurrentTarget,bool inStoryPosition) {
 return selectNpcLod(x,z,heightScale,frame,aspect,marketProjection,current,isCurrentTarget || inStoryPosition);
}
} // namespace ramen

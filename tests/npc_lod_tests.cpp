// NPC culling + LOD selection (gameplay/npc_lod.h): LOD selection by
// projected screen size with hysteresis, conservative camera-aware
// culling from the fixed oblique projection, roster-NPC protection,
// determinism, separation-offset culling boundaries, and figure
// extents inside the cull margins. The LOD 1/2 builders are NOT
// tested here: they are re-authored separately in the anime
// vocabulary and land with their own appearance pins.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include "gameplay/npc_lod.h"
#include "gameplay/npc_models.h"
#include "gameplay/pedestrians.h"
#include "gameplay/worcester_npcs.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"npc_lod assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.01f) { return std::fabs(a-b)<=eps; }
CameraFrame gameplay() { return gameplayCameraFrame(); }
// Pixel 10 Pro XL landscape aspect (2992x1344).
constexpr float kPixelAspect=2992.f/1344.f;
} // namespace
int main() {
 // --- Derived bounds: gameplay frame, Pixel landscape, outdoor ---
 {
  const auto b=npcViewBounds(gameplay(),kPixelAspect,false,1.f);
  require(near(b.xMin,-14.65f) && near(b.xMax,15.27f),"Pixel landscape x bounds are [-14.65, 15.27] (halfW 14.25 + 0.40 margin + 0.62 shadow reach)");
  require(near(b.zMin,-14.90f) && near(b.zMax,12.83f),"Pixel landscape z bounds are [-14.90, 12.83] (feet bottom edge, head top edge + 1.16 shadow reach)");
  // 16:9 landscape: same halfH (6.4), narrower halfW.
  const auto w=npcViewBounds(gameplay(),16.f/9.f,false,1.f);
  require(near(w.xMin,-11.78f) && near(w.xMax,12.40f),"16:9 x bounds are [-11.78, 12.40]");
  require(near(w.zMin,-14.90f) && near(w.zMax,12.83f),"16:9 z bounds match the Pixel (same halfH)");
  // Market/arena base is narrower vertically: halfH 5.6 at Pixel aspect.
  require(near(lodHalfHeight(kPixelAspect,1.f,true),5.6f),"Market halfH is 5.6 at Pixel aspect");
  require(near(lodHalfHeight(kPixelAspect,1.f,false),6.4f),"outdoor halfH is 6.4 at Pixel aspect");
  require(near(lodHalfHeight(kPixelAspect,2.f,false),3.2f),"zoom 2 halves the halfH");
  require(near(lodHalfHeight(kPixelAspect,0.5f,false),12.8f),"zoom 0.5 doubles the halfH");
 }
 // --- Projected size at the gameplay frame ---
 {
  // 1.75 top * 0.8 tilt / 6.4 halfH = 0.2225 NDC (11.1% of screen height).
  require(near(projectedNpcHeightNdc(1.f,gameplay(),kPixelAspect,false),0.2225f),"NPC projects to 0.2225 NDC at the Pixel gameplay frame");
  require(near(projectedNpcHeightNdc(1.f,gameplay(),kPixelAspect,false)/2.f,0.111f),"that is 11.1% of screen height");
  CameraFrame far=gameplay(); far.zoom=0.5f;
  require(near(projectedNpcHeightNdc(1.f,far,kPixelAspect,false),0.111f),"zoom 0.5 halves the projected size");
  CameraFrame close=gameplay(); close.zoom=2.f;
  require(near(projectedNpcHeightNdc(1.f,close,kPixelAspect,false),0.445f),"zoom 2 doubles the projected size");
  // Portrait phone aspect: the same character is tiny on a tall screen.
  require(projectedNpcHeightNdc(1.f,gameplay(),9.f/19.5f,false)<0.09f,"portrait aspect projects the NPC below the Medium threshold");
 }
 // --- LOD selection by projected size (near/medium/far boundaries) ---
 {
  require(lodForProjectedHeight(0.30f,NpcLod::Near)==NpcLod::Near,"0.30 NDC stays Near");
  require(lodForProjectedHeight(0.20f,NpcLod::Far)==NpcLod::Medium,"0.20 NDC climbs Far -> Medium, not straight to Near");
  require(lodForProjectedHeight(0.12f,NpcLod::Near)==NpcLod::Medium,"0.12 NDC drops Near -> Medium");
  require(lodForProjectedHeight(0.12f,NpcLod::Far)==NpcLod::Medium,"0.12 NDC is Medium from Far");
  require(lodForProjectedHeight(0.05f,NpcLod::Medium)==NpcLod::Far,"0.05 NDC drops Medium -> Far");
  require(lodForProjectedHeight(0.05f,NpcLod::Near)==NpcLod::Medium,"a one-step drop only: Near -> Medium at 0.05, not Far");
  require(lodForProjectedHeight(0.f,NpcLod::Near)==NpcLod::Medium,"zero size drops one step from Near");
  // Full decision at the gameplay frame: centre NPC is Near at zoom 1,
  // Medium at zoom 0.5. In portrait aspect the size is Far-sized, but
  // LOD moves one step per frame, so from Near it lands on Medium and
  // reaches Far on the next frame (from Medium it goes straight to Far).
  CameraFrame far=gameplay(); far.zoom=0.5f;
  require(selectNpcLod(0,0,1.f,gameplay(),kPixelAspect,false,NpcLod::Near,false)==NpcLod::Near,"centre NPC is Near at zoom 1");
  require(selectNpcLod(0,0,1.f,far,kPixelAspect,false,NpcLod::Near,false)==NpcLod::Medium,"centre NPC is Medium at zoom 0.5");
  require(selectNpcLod(0,0,1.f,gameplay(),9.f/19.5f,false,NpcLod::Medium,false)==NpcLod::Far,"centre NPC is Far in portrait aspect");
 }
 // --- Hysteresis stability: no oscillation at a threshold ---
 {
  // Inside the Near band (0.17-0.19) the LOD holds its current value.
  require(lodForProjectedHeight(0.18f,NpcLod::Near)==NpcLod::Near,"0.18 holds Near (above the 0.17 down threshold)");
  require(lodForProjectedHeight(0.18f,NpcLod::Medium)==NpcLod::Medium,"0.18 holds Medium (below the 0.19 up threshold)");
  require(lodForProjectedHeight(0.09f,NpcLod::Medium)==NpcLod::Medium,"0.09 holds Medium (above the 0.085 down threshold)");
  require(lodForProjectedHeight(0.09f,NpcLod::Far)==NpcLod::Far,"0.09 holds Far (below the 0.095 up threshold)");
  // A size jittering across a boundary settles, never flips per frame.
  NpcLod lod=NpcLod::Near;
  for(int i=0;i<50;i++) {
   const float h=0.175f+((i%2==0)?0.004f:-0.004f); // 0.171..0.179, above the 0.17 down threshold throughout
   lod=lodForProjectedHeight(h,lod);
   require(lod==NpcLod::Near,"size jitter inside the band never flips Near");
  }
  lod=NpcLod::Medium;
  for(int i=0;i<50;i++) {
   const float h=0.18f+((i%2==0)?0.005f:-0.005f); // 0.175..0.185, inside the Near band
   lod=lodForProjectedHeight(h,lod);
   require(lod==NpcLod::Medium,"size jitter inside the band never flips Medium");
  }
  // A genuine crossing still moves, exactly one step per call.
  require(lodForProjectedHeight(0.169f,NpcLod::Near)==NpcLod::Medium,"0.169 crosses down out of Near");
  require(lodForProjectedHeight(0.19f,NpcLod::Medium)==NpcLod::Near,"0.19 crosses up into Near");
  require(lodForProjectedHeight(0.084f,NpcLod::Medium)==NpcLod::Far,"0.084 crosses down out of Medium");
  require(lodForProjectedHeight(0.095f,NpcLod::Far)==NpcLod::Medium,"0.095 crosses up out of Far");
  // Re-entering from Culled classifies directly, no two-frame climb.
  require(lodForProjectedHeight(0.30f,NpcLod::Culled)==NpcLod::Near,"Culled re-enters straight to Near at 0.30");
  require(lodForProjectedHeight(0.12f,NpcLod::Culled)==NpcLod::Medium,"Culled re-enters straight to Medium at 0.12");
  require(lodForProjectedHeight(0.05f,NpcLod::Culled)==NpcLod::Far,"Culled re-enters as Far at 0.05");
 }
 // --- Culling boundaries: inside / outside / edge, height, zoom, pan ---
 {
  const auto f=gameplay();
  require(npcVisible(0,0,1.f,f,kPixelAspect,false),"arena centre is visible");
  require(npcVisible(6.5f,3.5f,1.f,f,kPixelAspect,false),"arena corner (6.5, 3.5) is visible at zoom 1");
  require(npcVisible(-6.5f,-3.5f,1.f,f,kPixelAspect,false),"arena corner (-6.5, -3.5) is visible at zoom 1");
  // X edges: bounds are +/-14.65 at Pixel aspect.
  require(npcVisible(14.6f,0,1.f,f,kPixelAspect,false),"x = 14.6 is inside (edge margin keeps it)");
  require(npcVisible(14.7f,0,1.f,f,kPixelAspect,false),"x = 14.7 is inside the shadow reach");
  require(!npcVisible(15.4f,0,1.f,f,kPixelAspect,false),"x = 15.4 is outside");
  require(!npcVisible(-14.7f,0,1.f,f,kPixelAspect,false),"x = -14.7 is outside");
  // Z edges: bounds are [-14.90, 11.67] at height scale 1.
  require(npcVisible(0,11.6f,1.f,f,kPixelAspect,false),"z = 11.6 is inside");
  require(npcVisible(0,11.7f,1.f,f,kPixelAspect,false),"z = 11.7 is inside the shadow reach at height scale 1");
  require(!npcVisible(0,13.0f,1.f,f,kPixelAspect,false),"z = 13.0 is outside at height scale 1");
  require(npcVisible(0,-14.8f,1.f,f,kPixelAspect,false),"z = -14.8 is inside");
  require(!npcVisible(0,-14.95f,1.f,f,kPixelAspect,false),"z = -14.95 is outside");
  // Height margin: a taller character's head reaches further up-screen,
  // so its zMax is further out (13.12 at scale 1.08 vs 12.83 at 1.0,
  // shadow reach included).
  require(npcVisible(0,11.7f,1.08f,f,kPixelAspect,false),"z = 11.7 is visible for a taller character (scale 1.08)");
  require(npcVisible(0,13.0f,1.08f,f,kPixelAspect,false),"z = 13.0 is visible at scale 1.08 through the shadow reach");
  require(!npcVisible(0,13.3f,1.08f,f,kPixelAspect,false),"z = 13.3 is outside even at scale 1.08");
  // Zoom sensitivity: at zoom 2 the window is half as wide; the
  // shadow reach (0.62) still extends the sun-side bound to 8.15.
  CameraFrame close=gameplay(); close.zoom=2.f;
  require(npcVisible(7.4f,0,1.f,close,kPixelAspect,false),"x = 7.4 is visible at zoom 2");
  require(npcVisible(7.6f,0,1.f,close,kPixelAspect,false),"x = 7.6 is visible at zoom 2 through the shadow reach");
  require(!npcVisible(8.3f,0,1.f,close,kPixelAspect,false),"x = 8.3 is culled at zoom 2");
  require(npcVisible(0,0,1.f,close,kPixelAspect,false),"centre stays visible at zoom 2");
  // Pan sensitivity: a cinematic pan to x = 8 shifts the window right.
  CameraFrame pan=gameplay(); pan.panX=8.f;
  require(npcVisible(0,0,1.f,pan,kPixelAspect,false),"x = 0 is still visible with panX 8");
  require(npcVisible(-6.5f,0,1.f,pan,kPixelAspect,false),"x = -6.5 is inside with panX 8 (bound -6.65)");
  require(!npcVisible(-7.f,0,1.f,pan,kPixelAspect,false),"x = -7 is culled with panX 8");
  CameraFrame panZ=gameplay(); panZ.panZ=6.f;
  require(!npcVisible(0,-9.f,1.f,panZ,kPixelAspect,false),"z = -9 is culled with panZ 6");
  require(npcVisible(0,0,1.f,panZ,kPixelAspect,false),"z = 0 is visible with panZ 6");
  // Market/arena projection is narrower: x = 13 is visible outdoors
  // but culled in the Market at the same frame.
  require(npcVisible(13.7f,0,1.f,f,kPixelAspect,false),"x = 13.7 is visible outdoors");
  require(!npcVisible(13.7f,0,1.f,f,kPixelAspect,true),"x = 13.7 is culled under the Market projection");
  // Non-finite input is never visible; the full decision culls it.
  const float nan=std::numeric_limits<float>::quiet_NaN();
  require(!npcVisible(nan,0,1.f,f,kPixelAspect,false),"NaN x is never visible");
  require(selectNpcLod(nan,0,1.f,f,kPixelAspect,false,NpcLod::Near,false)==NpcLod::Culled,"NaN x selects Culled");
  require(selectNpcLod(100.f,0,1.f,f,kPixelAspect,false,NpcLod::Near,false)==NpcLod::Culled,"far-offscreen selects Culled");
 }
 // --- Roster-NPC protection: targets never drop below LOD 0 ---
 {
  CameraFrame far=gameplay(); far.zoom=0.5f; // centre projects Medium-sized
  require(selectRosterNpcLod(0,0,1.f,far,kPixelAspect,false,NpcLod::Far,true,false)==NpcLod::Near,"a current interaction target is pinned to Near");
  require(selectRosterNpcLod(0,0,1.f,far,kPixelAspect,false,NpcLod::Far,false,true)==NpcLod::Near,"an NPC in a story position is pinned to Near");
  require(selectRosterNpcLod(0,0,1.f,far,kPixelAspect,false,NpcLod::Far,false,false)==NpcLod::Medium,"an untargeted NPC at zoom 0.5 is Medium, not pinned");
  require(selectNpcLod(0,0,1.f,far,kPixelAspect,false,NpcLod::Far,true)==NpcLod::Near,"selectNpcLod also pins an interaction target to Near");
  // The pin does not override culling: an offscreen target is Culled
  // (not drawn), and its schedule/story state is untouched by this
  // header, which never reads or writes gameplay state.
  require(selectRosterNpcLod(100.f,0,1.f,far,kPixelAspect,false,NpcLod::Near,true,true)==NpcLod::Culled,"an offscreen target is Culled, pin or not");
  // Every roster NPC, targeted, is Near at every zoom in the camera range.
  for(float zoom=0.5f;zoom<=2.01f;zoom+=0.25f) {
   CameraFrame f=gameplay(); f.zoom=zoom;
   for(int i=0;i<kNpcCount;i++) {
    const auto& def=npcDef(static_cast<NpcId>(i));
    require(selectRosterNpcLod(def.x,def.z,1.f,f,kPixelAspect,false,NpcLod::Far,true,false)==NpcLod::Near,"targeted roster NPC is Near at any zoom");
   }
  }
 }
 // --- Determinism: same inputs, same LOD and same model, every time ---
 {
  const auto f=gameplay();
  for(int i=0;i<100;i++) {
   require(selectNpcLod(2.f,-1.f,1.f,f,kPixelAspect,false,NpcLod::Near,false)==NpcLod::Near,"LOD selection is deterministic across 100 calls");
   require(lodForProjectedHeight(0.12f,NpcLod::Near)==NpcLod::Medium,"hysteresis selection is deterministic across 100 calls");
  }
 }
 // --- Separation-offset culling: the call site must test offset positions ---
 // Separation offsets reach kMaxSeparationOffset (0.5), which exceeds
 // both cull margins, so npcVisible MUST be called on the
 // separation-offset draw position, never the authored position:
 // at zoom 2 the x bound is 8.15 (shadow reach included), and a
 // figure authored at 7.9 with a +0.5 offset draws at 8.4,
 // outside. These pins fix the boundary arithmetic the native.cpp
 // call sites rely on.
 {
  CameraFrame close=gameplay(); close.zoom=2.f;
  require(npcVisible(7.9f,0,1.f,close,kPixelAspect,false),"authored x = 7.9 is visible at zoom 2");
  require(!npcVisible(8.4f,0,1.f,close,kPixelAspect,false),"offset x = 8.4 (authored 7.9 + 0.5 separation) is culled at zoom 2");
  require(!npcVisible(8.2f,0,1.f,close,kPixelAspect,false),"authored x = 8.2 alone culls at zoom 2 (bound 8.15)");
  require(npcVisible(7.7f,0,1.f,close,kPixelAspect,false),"offset x = 7.7 (authored 8.2 - 0.5 separation) is visible at zoom 2");
 }
 // --- Figure extents fit inside the cull margins ---
 // Every drawable NPC/pedestrian figure, built at the origin, must
 // fit inside the cull margins, or edge figures pop: the margins
 // (0.40 x, 0.35 z) must exceed the largest figure extent.
 {
  float maxX=0.f, maxZ=0.f;
  auto scan=[&](const Model& m) { for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) {
   maxX=std::max(maxX,std::fabs(v.x)); maxZ=std::max(maxZ,std::fabs(v.z)); } };
  for(int i=0;i<kNpcCount;i++) scan(buildNpcModel(0.f,0.f,npcLook(static_cast<NpcId>(i)),0));
  scan(buildNpcModel(0.f,0.f,couplePartnerLook(),0));
  for(int i=0;i<kSouthbridgeNpcCount;i++) scan(buildNpcModel(0.f,0.f,southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)),0));
  scan(buildNpcModel(0.f,0.f,marketRegularLook(),0));
  scan(buildNpcModel(0.f,0.f,marketCookLook(),0));
  for(int i=0;i<kPedestrianLookCount;i++) { AmbientPedestrian p; p.x=0.f; p.z=0.f; p.pauseTicks=0;
   scan(buildPedestrianModel(p,kPedestrianLooks[static_cast<std::size_t>(i)],0)); }
  require(maxX<kCullMarginX,"largest figure x extent fits inside the x cull margin");
  require(maxZ<kCullMarginZ,"largest figure z extent fits inside the z cull margin");
  std::cout<<"npc_lod figure extents: maxX="<<maxX<<" (margin "<<kCullMarginX<<"), maxZ="<<maxZ<<" (margin "<<kCullMarginZ<<")\n";
 }
 std::cout<<"npc_lod_tests: "<<checks<<" checks passed\n";
 return 0;
}
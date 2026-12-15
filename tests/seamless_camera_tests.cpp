// Seamless-world camera continuity (Stream 4): the exploration camera
// follows the party centroid in continuous world coordinates across area
// boundaries, with no snap; a save made in one area, continued after the
// party has crossed into the next, still loads correctly; no player is
// stranded by a crossing; and the opening walk and the counter keep the
// fixed gameplay frame. Adapted to the 12-player main: 12-wide inputs,
// presence 15 for the original blocks, 12-player blocks added, and the
// frame composes with the passed base (decision M-S4) instead of the raw
// gameplay frame. Reduced motion wins over the follow (Session gate).
//
// Walker positions are per-area local coordinates, and gate travel
// teleports the party from one area's gate to the adjacent area's
// opposite gate (Market east gate +6 -> Canal west gate arrival -4.5). The
// no-snap invariant is therefore stated on the camera's continuous world
// focus, not on the local centroid: across an east crossing the world
// focus must move by the party's own world movement (~1.5 units, the
// gate-to-arrival step), never by the ~10.5-unit local teleport.
#include "gameplay/session.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"seamless-camera assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
bool gameplayFrame(const CameraFrame& f) {
 return near(f.panX,0) && near(f.panZ,0) && near(f.tiltY,0.8f) && near(f.tiltZ,0.55f) && near(f.offsetY,-1.6f) && near(f.zoom,1);
}
std::pair<float,float> centroid(const DistrictWorld& w,unsigned presence=15) {
 float cx=0,cz=0; int n=0;
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { cx+=w.walkers[i].x; cz+=w.walkers[i].z; ++n; }
 return n?std::pair<float,float>{cx/n,cz/n}:std::pair<float,float>{w.walkers[0].x,w.walkers[0].z};
}
// Gather the whole party at a gate: every walker on the gate line, spread
// along the cross axis inside the radius-1 trigger (slot 0 must stand in
// the disc for travel(0) to fire; arrivals spread wider, but they land
// 1.5 inside the gate, outside the trigger by design).
void gatherAtEastGate(DistrictWorld& w) { const auto& d=kAreas[static_cast<std::size_t>(w.area)]; for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={d.eastGateX,-.6f+.4f*static_cast<float>(i%4)}; }
void gatherAtWestGate(DistrictWorld& w) { const auto& d=kAreas[static_cast<std::size_t>(w.area)]; for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={d.westGateX,-.6f+.4f*static_cast<float>(i%4)}; }
void gatherAtNorthGate(DistrictWorld& w) { const auto& d=kAreas[static_cast<std::size_t>(w.area)]; for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={-.6f+.4f*static_cast<float>(i%4),d.northGateZ}; }
void gatherAtSouthGate(DistrictWorld& w) { const auto& d=kAreas[static_cast<std::size_t>(w.area)]; for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={-.6f+.4f*static_cast<float>(i%4),d.southGateZ}; }
void requireNoStrand(const DistrictWorld& w,const char* what) {
 require(validWorld(w),what);
 for(const auto& p:w.walkers) require(std::isfinite(p.x) && std::isfinite(p.z) && std::abs(p.x)<=7.f && std::abs(p.z)<=9.28f,"every walker is in walk bounds in the new area");
}
Session ready() { Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; return s; }
} // namespace
int main() {
 // --- The camera follows the party to the gate and can pan into the adjacent area ---
 {
  DistrictWorld w; w.enter(15);
  ExplorationCamera cam; cam.update(w,15); // anchored at the default centroid (0, 1.5)
  gatherAtEastGate(w); cam.update(w,15);
  const auto f=cam.frame(gameplayCameraFrame());
  require(near(f.panX,6.f) && near(f.panZ,0.f),"the camera pans to the party at the east gate");
  require(f.panX>5.f && f.panX<=kExplorationPanXMax,"the view center sits past the area middle toward the adjacent area, inside the exploration clamp");
  require(near(f.tiltY,0.8f) && near(f.tiltZ,0.55f) && near(f.offsetY,-1.6f) && near(f.zoom,1),"exploration keeps the fixed oblique projection (tilt .8/.55, offset -1.6, zoom 1)");
  require(near(cam.worldFocusX(),6.f) && near(cam.worldFocusZ(),0.f),"the world focus is the party centroid before the crossing");
 }
 // --- No snap across an east crossing (Market -> Canal) ---
 {
  DistrictWorld w; w.enter(15);
  ExplorationCamera cam; cam.update(w,15);
  gatherAtEastGate(w); cam.update(w,15);
  const float beforeX=cam.worldFocusX(),beforeZ=cam.worldFocusZ();
  w.gateCooldown=0;
  require(w.travel(0,15),"party at the east gate travels");
  require(w.area==AreaId::Canal,"crossed into the Canal District");
  cam.update(w,15);
  // The party's own world movement: the centroid went from (6, 0) in
  // Market-local to (-3.25, 0) in Canal-local, which is +2.75 in world x
  // (the gate-to-gate pitch is 12). The focus must move by exactly that.
  require(near(cam.worldFocusX()-beforeX,2.75f),"east crossing moves the world focus by the party's own step, not the local teleport");
  require(near(cam.worldFocusZ()-beforeZ,0.f),"east crossing does not move the world focus sideways");
  require(std::abs(cam.worldFocusX()-beforeX)<=3.f,"the focus never jumps by more than the party's movement across a boundary");
  require(near(cam.worldFocusX(),8.75f),"the world focus kept walking east into the adjacent area");
  // Gate audit 2026-12-08: the rendered pan starts where the previous
  // frame sat in the new area's coordinates (6 - 16 tile pitch = -10,
  // the street behind does not move) and eases to the party.
  require(near(cam.frame(gameplayCameraFrame()).panX,-10.f) && near(cam.frame(gameplayCameraFrame()).panZ,0.f),"the rendered pan starts continuous across the seam, no background snap");
  for(int t=0;t<18;t++) cam.update(w,15);
  require(near(cam.frame(gameplayCameraFrame()).panX,-3.25f),"the glide settles on the party centroid in the Canal District");
  requireNoStrand(w,"world valid after the east crossing, no player stranded");
 }
 // --- No snap across a west crossing (Canal -> Market) ---
 {
  DistrictWorld w; w.enter(15);
  ExplorationCamera cam; cam.update(w,15);
  gatherAtEastGate(w); cam.update(w,15); w.gateCooldown=0; require(w.travel(0,15),"east crossing for the west-crossing setup");
  cam.update(w,15);
  for(int t=0;t<18;t++) cam.update(w,15); // let the east glide settle
  gatherAtWestGate(w); cam.update(w,15);
  const float beforeX=cam.worldFocusX();
  w.gateCooldown=0;
  require(w.travel(0,15),"party at the west gate travels back");
  require(w.area==AreaId::Market,"crossed back into the Market");
  cam.update(w,15);
  require(near(cam.worldFocusX()-beforeX,-2.75f),"west crossing moves the world focus by the party's own step west");
  require(std::abs(cam.worldFocusX()-beforeX)<=3.f,"no snap on the west crossing either");
  require(near(cam.frame(gameplayCameraFrame()).panX,10.f),"west crossing pan starts continuous across the seam");
  for(int t=0;t<18;t++) cam.update(w,15);
  require(near(cam.frame(gameplayCameraFrame()).panX,3.25f),"the glide settles on the party back in the Market");
  requireNoStrand(w,"world valid after the west crossing, no player stranded");
 }
 // --- No snap across a cross-street crossing (Shrewsbury Street -> Kelley Square, Grafton Street) ---
 // RT-13 grid: Main Street (Kelley-Common) is gone; Grafton Street joins
 // Kelley Square to Shrewsbury Street one block south of it.
 {
  DistrictWorld w; w.enter(15);
  // Walk east to Kelley Square and south to Shrewsbury Street first, so the visits match the areas.
  gatherAtEastGate(w); w.gateCooldown=0; require(w.travel(0,15),"Market -> Canal");
  gatherAtEastGate(w); w.gateCooldown=0; require(w.travel(0,15),"Canal -> Kelley Square");
  gatherAtSouthGate(w); w.gateCooldown=0; require(w.travel(0,15),"Kelley Square -> Shrewsbury Street");
  require(w.area==AreaId::ShrewsburyStreet,"party is on Shrewsbury Street");
  ExplorationCamera cam; cam.update(w,15); // anchors on Shrewsbury Street
  gatherAtNorthGate(w); cam.update(w,15);
  const float beforeZ=cam.worldFocusZ();
  w.gateCooldown=0;
  require(w.travel(0,15),"party at the north gate travels up Grafton Street");
  require(w.area==AreaId::KelleySquare,"crossed into Kelley Square");
  cam.update(w,15);
  // North crossing: the centroid went from (0, -8.78) to (0, 6.03) local,
  // which is -2.75 in world z (the north/south pitch is 17.56).
  require(near(cam.worldFocusZ()-beforeZ,-2.75f),"north crossing moves the world focus by the party's own step, not the local teleport");
  require(std::abs(cam.worldFocusZ()-beforeZ)<=3.f,"no snap on the cross-street crossing");
  require(near(cam.frame(gameplayCameraFrame()).panZ,12.78f),"cross-street pan starts continuous across the seam");
  for(int t=0;t<18;t++) cam.update(w,15);
  require(near(cam.frame(gameplayCameraFrame()).panZ,6.03f),"the glide settles on the party in Kelley Square");
  requireNoStrand(w,"world valid after the north crossing, no player stranded");
  // And back south (Kelley Square -> Shrewsbury Street).
  gatherAtSouthGate(w); cam.update(w,15);
  const float southBefore=cam.worldFocusZ();
  w.gateCooldown=0;
  require(w.travel(0,15),"party at the south gate travels back down Grafton Street");
  require(w.area==AreaId::ShrewsburyStreet,"crossed back onto Shrewsbury Street");
  cam.update(w,15);
  require(near(cam.worldFocusZ()-southBefore,2.75f),"south crossing moves the world focus by the party's own step south");
  require(std::abs(cam.worldFocusZ()-southBefore)<=3.f,"no snap on the south crossing");
  requireNoStrand(w,"world valid after the south crossing, no player stranded");
 }
 // --- Non-gate area changes re-anchor (a cut), they never inherit a stale offset ---
 {
  DistrictWorld w; w.enter(15);
  ExplorationCamera cam; cam.update(w,15);
  gatherAtEastGate(w); cam.update(w,15); w.gateCooldown=0; require(w.travel(0,15),"Market -> Canal");
  cam.update(w,15);
  require(w.enterTechnocopiaLobby(15)==false,"Technocopia is entered from Portland Street, not the Canal");
  // Walk to Portland Street, enter the lobby, and confirm the camera
  // re-anchors inside instead of carrying the Canal offset.
  gatherAtWestGate(w); w.gateCooldown=0; require(w.travel(0,15),"Canal -> Market");
  gatherAtWestGate(w); w.gateCooldown=0; require(w.travel(0,15),"Market -> Portland Street");
  require(w.area==AreaId::PortlandStreet,"party is on Portland Street");
  require(w.enterTechnocopiaLobby(15),"party enters the Technocopia lobby");
  cam.update(w,15);
  const auto c=centroid(w);
  require(near(cam.worldFocusX(),c.first) && near(cam.worldFocusZ(),c.second),"the lobby entry re-anchors the camera on the party (a cut, not a drift)");
  require(near(cam.frame(gameplayCameraFrame()).panX,-5.f),"the lobby frame is the party's local position");
  requireNoStrand(w,"world valid in the Technocopia lobby, no player stranded");
 }
 // --- Save then Continue across a boundary loads correctly (format unchanged) ---
 {
  DistrictWorld w; w.enter(15);
  const auto marketSave=saveWorld(w);
  require(marketSave.rfind("RTWORLD 8 ",0)==0,"the camera state writes the current world format");
  gatherAtEastGate(w); w.gateCooldown=0; require(w.travel(0,15),"Market -> Canal for the save test");
  require(w.visited==3u && w.visits[0]==1 && w.visits[1]==1,"the crossing recorded the Canal visit");
  const auto canalSave=saveWorld(w);
  DistrictWorld restored;
  require(loadWorld(canalSave,restored),"a save made in the Canal loads");
  require(restored.area==AreaId::Canal,"Continue restores the Canal area id");
  for(int i=0;i<12;i++) require(restored.walkers[static_cast<std::size_t>(i)].x==w.walkers[static_cast<std::size_t>(i)].x && restored.walkers[static_cast<std::size_t>(i)].z==w.walkers[static_cast<std::size_t>(i)].z,"Continue restores every walker position");
  require(restored.visited==w.visited,"Continue restores the visited mask");
  for(int i=0;i<10;i++) require(restored.visits[static_cast<std::size_t>(i)]==w.visits[static_cast<std::size_t>(i)],"Continue restores every visit count");
  require(validWorld(restored),"the restored world is valid");
  require(saveWorld(restored)==canalSave,"the round-trip is byte-identical");
  // The save made before the crossing still loads as the Market.
  DistrictWorld back;
  require(loadWorld(marketSave,back) && back.area==AreaId::Market && back.visited==1u,"the pre-crossing save still loads as the Market");
  requireNoStrand(restored,"restored world valid after the boundary crossing");
 }
 // --- No strand on a full-chain walk east and back, with the world valid at every crossing ---
 {
  DistrictWorld w; w.enter(15);
  // RT-13 grid: the north row runs Common - Portland - Market - Canal -
  // Kelley Square, so walk it west to the Common, east to Kelley, and back.
  const AreaId westStart[2]={AreaId::PortlandStreet,AreaId::WorcesterCommon};
  for(const auto dest:westStart) {
   gatherAtWestGate(w); w.gateCooldown=0;
   require(w.travel(0,15),"full-chain westward travel");
   require(w.area==dest,"full-chain westward travel reaches the next area");
  }
  const AreaId eastChain[4]={AreaId::PortlandStreet,AreaId::Market,AreaId::Canal,AreaId::KelleySquare};
  for(const auto dest:eastChain) {
   gatherAtEastGate(w); w.gateCooldown=0;
   require(w.travel(0,15),"full-chain eastward travel");
   require(w.area==dest,"full-chain eastward travel reaches the next area");
   requireNoStrand(w,"world valid after a full-chain eastward crossing, no player stranded");
  }
  const AreaId westChain[4]={AreaId::Canal,AreaId::Market,AreaId::PortlandStreet,AreaId::WorcesterCommon};
  for(const auto dest:westChain) {
   gatherAtWestGate(w); w.gateCooldown=0;
   require(w.travel(0,15),"full-chain westward travel");
   require(w.area==dest,"full-chain westward travel reaches the next area");
   requireNoStrand(w,"world valid after a full-chain westward crossing, no player stranded");
  }
  require(w.visited==0x1Fu,"the full chain visited Market, Canal, Kelley Square, the Common, and Portland Street");
 }
 // --- Twelve players: the centroid loop covers all 12, and the crossing does not snap ---
 {
  DistrictWorld w; w.enter(4095);
  ExplorationCamera cam; cam.update(w,4095);
  // The 12-player spawn grid: x=-1.8+1.2*(i%4), z=1.5-1.2*(i/4); centroid (0, 0.3).
  require(near(cam.worldFocusX(),0.f) && near(cam.worldFocusZ(),0.3f),"the 12-player centroid anchors the camera");
  gatherAtEastGate(w); cam.update(w,4095);
  require(near(cam.frame(gameplayCameraFrame()).panX,6.f) && near(cam.frame(gameplayCameraFrame()).panZ,0.f),"the camera pans to the 12-player party at the east gate");
  const float beforeX=cam.worldFocusX();
  w.gateCooldown=0; require(w.travel(0,4095),"twelve at the east gate travel");
  require(w.area==AreaId::Canal,"twelve crossed into the Canal District");
  cam.update(w,4095);
  // The 12-wide arrival formation spreads rows east (+0.8 per row), so
  // the arrival centroid is (-2.45, 0): the world focus moves 3.55, the
  // 2.75 gate step plus the 0.8 formation spread. Still no teleport.
  require(near(cam.worldFocusX()-beforeX,3.55f),"east crossing moves the 12-player world focus by the party's own step plus the formation spread");
  require(std::abs(cam.worldFocusX()-beforeX)<=4.f,"the 12-player focus never jumps by more than the party's movement plus the formation spread");
  require(near(cam.frame(gameplayCameraFrame()).panX,-10.f),"twelve-player pan starts continuous across the seam");
  for(int t=0;t<18;t++) cam.update(w,4095);
  require(near(cam.frame(gameplayCameraFrame()).panX,-2.45f),"the glide settles on twelve in the Canal District");
  requireNoStrand(w,"world valid after the 12-player crossing, no player stranded");
 }
 // --- M-S4 composition: the frame keeps tilt, offset, and zoom from the accommodated base ---
 {
  DistrictWorld w; w.enter(15);
  ExplorationCamera cam; cam.update(w,15);
  gatherAtEastGate(w); cam.update(w,15);
  CameraFrame base=gameplayCameraFrame(); base.zoom=0.6f; base.panX=1.f; base.panZ=-1.f; base.tiltY=0.9f; base.offsetY=-2.f;
  const auto f=cam.frame(base);
  require(near(f.panX,6.f) && near(f.panZ,0.f),"the composed frame pans from the world focus, not the base");
  require(near(f.zoom,0.6f) && near(f.tiltY,0.9f) && near(f.offsetY,-2.f),"the composed frame keeps tilt, offset, and zoom from the accommodated base");
  const auto g=cam.frame(gameplayCameraFrame());
  require(near(g.tiltY,0.8f) && near(g.tiltZ,0.55f) && near(g.offsetY,-1.6f) && near(g.zoom,1),"the raw gameplay base reproduces the S4 original projection exactly");
 }
 // --- Session level: the camera follows while exploring, the crossing does not snap or strand, and Continue restores ---
 {
  Session s=ready();
  require(s.beginExploration(15),"exploration begins");
  for(int t=0;t<5;t++) s.step(idle(),15);
  require(s.world.exploring && s.world.area==AreaId::Market,"exploring the Market");
  const auto exploringFrame=s.camera.frame();
  require(near(exploringFrame.panX,0.f) && near(exploringFrame.panZ,1.5f),"the session camera follows the party centroid while exploring");
  require(near(exploringFrame.tiltY,0.8f) && near(exploringFrame.tiltZ,0.55f) && near(exploringFrame.offsetY,-1.6f) && near(exploringFrame.zoom,1),"exploration keeps the fixed oblique projection");
  const float focusBefore=s.camera.explorationCamera().worldFocusX();
  { auto go=idle(); go[0].interact=true; s.world.walkers[0]={6.f,0}; s.world.gateCooldown=0; s.step(go,15); }
  auto in=idle(); in[0].interact=true; s.step(in,15);
  require(s.world.area==AreaId::Canal,"session travel wired to the Canal District");
  require(validWorld(s.world),"the session world is valid after the crossing");
  requireNoStrand(s.world,"no player stranded by the session crossing");
  // The camera saw the crossing on the crossing tick: the world focus
  // kept walking east instead of snapping to the local -3.25, and the
  // rendered pan glides in from the previous street (gate audit
  // 2026-12-08), settling on the party within the glide window.
  s.step(idle(),15);
  require(s.camera.explorationCamera().worldFocusX()>focusBefore,"the session camera focus kept moving east across the boundary");
  require(s.camera.frame().panX<-3.25f,"the session pan is still gliding in from the Market side, no snap");
  for(int t=0;t<20;t++) s.step(idle(),15);
  require(near(s.camera.frame().panX,-3.25f),"the session frame settled on the party in the Canal District");
  // Save in the Canal, Continue in a fresh session.
  const auto worldSave=saveWorld(s.world);
  Session copy=ready(); copy.beginWorldRestore();
  require(copy.restoreWorldState(worldSave),"a valid Canal world restores into a fresh session");
  require(copy.world.area==AreaId::Canal,"Continue restores the Canal area id");
  for(int i=0;i<12;i++) require(copy.world.walkers[static_cast<std::size_t>(i)].x==s.world.walkers[static_cast<std::size_t>(i)].x && copy.world.walkers[static_cast<std::size_t>(i)].z==s.world.walkers[static_cast<std::size_t>(i)].z,"Continue restores every walker position");
  require(copy.world.visited==s.world.visited,"Continue restores the visited mask");
  require(validWorld(copy.world),"the continued world is valid");
  copy.step(idle(),15);
  require(near(copy.camera.frame().panX,-3.25f),"the continued session's camera follows the party in the Canal District");
 }
 // --- Twelve-player session: follow, crossing, and Continue at 4095 ---
 {
  Session s=ready();
  require(s.beginExploration(4095),"twelve-player exploration begins");
  for(int t=0;t<5;t++) s.step(idle(),4095);
  const auto f=s.camera.frame();
  require(near(f.panX,0.f) && near(f.panZ,0.3f),"the session camera follows the 12-player centroid while exploring");
  const float focusBefore=s.camera.explorationCamera().worldFocusX();
  { auto go=idle(); go[0].interact=true; s.world.walkers[0]={6.f,0}; s.world.gateCooldown=0; s.step(go,4095); }
  require(s.world.area==AreaId::Canal,"twelve-player session travel wired to the Canal District");
  s.step(idle(),4095);
  require(s.camera.explorationCamera().worldFocusX()>focusBefore,"the 12-player session camera focus kept moving east across the boundary");
  for(int t=0;t<20;t++) s.step(idle(),4095);
  require(near(s.camera.frame().panX,-2.45f),"the twelve-player session frame settled on the party in the Canal District");
  const auto worldSave=saveWorld(s.world);
  Session copy=ready(); copy.beginWorldRestore();
  require(copy.restoreWorldState(worldSave),"a valid 12-player Canal world restores into a fresh session");
  copy.step(idle(),4095);
  require(near(copy.camera.frame().panX,-2.45f),"the continued 12-player session's camera follows the party in the Canal District");
 }
 // --- Reduced motion wins: the follow is gated off, the fixed frame pins ---
 {
  Session s=ready(); s.reducedMotion=true;
  require(s.beginExploration(15),"exploration begins with reduced motion");
  for(int t=0;t<5;t++) s.step(idle(),15);
  require(s.world.exploring,"exploring with reduced motion");
  require(gameplayFrame(s.camera.frame()),"reduced motion pins the fixed gameplay frame while exploring");
  { auto go=idle(); go[0].interact=true; s.world.walkers[0]={6.f,0}; s.world.gateCooldown=0; s.step(go,15); }
  require(s.world.area==AreaId::Canal,"travel still works with reduced motion");
  require(gameplayFrame(s.camera.frame()),"reduced motion still pins the fixed frame after a crossing");
 }
 // --- A wanderer past 4.5 does not pull the picture; a nearby cook does ---
 {
  DistrictWorld w; w.enter(3);
  w.walkers[0]={0.f,0.f}; w.walkers[1]={8.f,0.f};
  ExplorationCamera cam; cam.update(w,3);
  require(near(cam.worldFocusX(),0.f) && near(cam.worldFocusZ(),0.f),"a cook at the far gate does not pull the picture off the lead");
  w.walkers[1]={3.f,0.f}; cam.update(w,3);
  require(near(cam.worldFocusX(),1.5f) && near(cam.worldFocusZ(),0.f),"a cook within 4.5 of the lead stays in the picture");
 }
 // --- The opening walk is unaffected: the camera never leaves the gameplay frame ---
 {
  Session s;
  for(int t=0;t<120;t++) s.step(idle(),15);
  require(!s.world.exploring,"the opening never explores");
  require(gameplayFrame(s.camera.frame()),"the opening walk keeps the fixed gameplay frame");
 }
 // --- The counter is unaffected: the camera follows while exploring, then returns to the gameplay frame ---
 {
  Session s=ready();
  require(s.beginExploration(15),"exploration begins for the counter test");
  for(int t=0;t<5;t++) s.step(idle(),15);
  require(!gameplayFrame(s.camera.frame()),"the camera was following the party before the counter");
  require(s.openCounter(),"the counter opens from the Market");
  for(int t=0;t<5;t++) s.step(idle(),15);
  require(!s.world.exploring && s.meal.counterOpen,"at the counter, not exploring");
  require(gameplayFrame(s.camera.frame()),"the counter keeps the fixed gameplay frame");
 }
 std::printf("%ld seamless-camera checks passed\n",checks);
 return 0;
}

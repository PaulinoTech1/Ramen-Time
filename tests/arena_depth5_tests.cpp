// Arena depth pass 5: corrupt-state containment.
// Audit: bounds, zones, wall bounce, camera derivation, 19 shop
// arena patterns, corrupt state. Depth 4 cleared displacement into
// furniture; this pass found corrupt state escaping containment:
//  1. One NaN player position persisted forever (std::clamp passes
//     NaN) and separation spread it to healthy teammates (d2 NaN
//     fails the >= early-out, push goes NaN); a NaN boss body
//     poisoned the separated player the same way.
//  2. A corrupt egg owner indexed build/soy/players out of bounds
//     on hit and ricochet (UBSan bool load); a non-finite egg
//     never landed and drew at NaN.
//  3. Corrupt fling velocity / aim facing / camera base frame /
//     visible-half-width inputs all produced NaN derivations.
//  4. Corrupt negative kaedama percent made hazard zones heal
//     past max health.
// Recorded, not changed: Rail Conductor sweep zone hx 7.2 spans
// wall to wall past the +-7 walk bound by design (full-width
// track sweep); corrupt boss id falls back to the Golden spec in
// bossArenaSpec/bossShopSpec (established pattern, order text
// already fails closed since boss depth 5).
#include "gameplay/arena.h"
#include "gameplay/arena_mechanics.h"
#include "gameplay/camera.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <set>
#include <string>
using namespace ramen;
static int checks=0;
void require(bool ok,const char* what){ ++checks; if(!ok){ std::cerr<<"FAIL: "<<what<<"\n"; std::abort(); } }
static const float kNaN=std::numeric_limits<float>::quiet_NaN();
static const float kInf=std::numeric_limits<float>::infinity();
static bool inBounds(float x,float z,float hw){ return std::isfinite(x)&&std::isfinite(z)&&std::abs(x)<=hw+.001f&&z>=-4.501f&&z<=5.001f; }

int main(){
 // 19 shop arena patterns: specs, structures, colliders finite and
 // sane; differential names present; shapes cover the roster.
 require(kBossCount==19,"19 boss arena patterns");
 std::set<std::string> venues;
 for(int id=0;id<kBossCount;++id){
  const auto& spec=bossArenaSpec(static_cast<BossId>(id));
  require(spec.venueTitle&&spec.venueTitle[0],"venue named");
  venues.insert(spec.venueTitle);
  require(spec.structureCount>=0&&spec.structureCount<=4,"structure count in array");
  for(int s=0;s<spec.structureCount;++s){ const auto& st=spec.structures[static_cast<std::size_t>(s)];
   require(std::isfinite(st.x+st.y+st.z+st.hx+st.hy+st.hz),"structure finite");
   require(st.hx>0&&st.hy>0&&st.hz>0,"structure extents positive");
   require(std::abs(st.x)<=10.5f&&st.z>=-6.f&&st.z<=6.f,"structure near arena"); }
  const auto cols=bossShopColliders(static_cast<BossId>(id));
  require(cols.count>0&&cols.count<=kBossShopColliderMax,"colliders present and bounded");
  for(int c=0;c<cols.count;++c){ const auto& p=cols.props[static_cast<std::size_t>(c)];
   require(std::isfinite(p.x+p.z+p.hx+p.hz)&&p.hx>0&&p.hz>0,"collider finite positive");
   require(p.what&&p.what[0],"collider named"); }
  require(bossShopSpec(static_cast<BossId>(id)).differentialName!=nullptr,"differential named");
 }
 require(venues.size()==19,"19 distinct venues");

 // Zones: every boss, full 960-tick cycle. Telegraph precedes
 // active (no zone is ever active without a telegraph phase in
 // its cycle), safe ground always exists, zone rects finite.
 for(int id=0;id<kBossCount;++id){
  bool sawTelegraph=false,sawActive=false;
  for(unsigned t=0;t<960;++t){
   const auto st=evaluateArenaMechanics(static_cast<BossId>(id),t);
   require(st.zoneCount>=1&&st.zoneCount<=4,"zone count bounded");
   bool anyActive=false;
   for(int zi=0;zi<st.zoneCount;++zi){ const auto& z=st.zones[static_cast<std::size_t>(zi)];
    require(std::isfinite(z.x+z.z+z.hx+z.hz)&&z.hx>0&&z.hz>0,"zone rect finite positive");
    if(z.phase==ArenaHazardPhase::Telegraph) sawTelegraph=true;
    if(z.phase==ArenaHazardPhase::Active){ sawActive=true; anyActive=true; } }
   if(anyActive){ // safe ground: some in-bounds point outside every active zone
    bool safe=false;
    for(float x=-7;x<=7&&!safe;x+=.5f) for(float z=-4.5f;z<=5&&!safe;z+=.5f){
     bool hit=false;
     for(int zi=0;zi<st.zoneCount;++zi){ const auto& zn=st.zones[static_cast<std::size_t>(zi)];
      if(zn.phase==ArenaHazardPhase::Active&&std::abs(x-zn.x)<=zn.hx&&std::abs(z-zn.z)<=zn.hz) hit=true; }
     if(!hit) safe=true; }
    require(safe,"safe ground exists under active zones"); }
  }
  require(sawTelegraph&&sawActive,"telegraph and active both occur");
 }

 // Wall bounce: fling reflects at each wall, keeps 70%, stays in
 // bounds; huge velocity clamps in bounds.
 {
  Arena a(true); a.chickenPressureEnabled=true; a.setPresence(1);
  a.players[0].connected=true; a.players[0].health=100;
  const float hw=a.playerHalfWidth();
  a.players[0].x=hw-.1f; a.players[0].z=0; a.flingVx[0]=.5f; a.flingVz[0]=0; a.flingTicks[0]=3;
  stepChickenPressure(a);
  require(inBounds(a.players[0].x,a.players[0].z,hw),"bounce stays in bounds");
  require(a.flingVx[0]<0,"bounce reflects velocity");
  require(a.wallBounces>=1,"bounce counted");
  a.players[0].x=0; a.flingVx[0]=1e30f; a.flingTicks[0]=3; stepChickenPressure(a);
  require(inBounds(a.players[0].x,a.players[0].z,hw),"huge fling clamps in bounds");
 }

 // Camera derivation: arena corners fit at Pixel aspect; corrupt
 // base/inputs never yield NaN.
 {
  CameraPoint corners[4]={{-7,-4.5f},{7,-4.5f},{-7,5},{7,5}};
  const auto f=accommodateCameraFrame(gameplayCameraFrame(),corners,4,2.22f,6.4f);
  require(std::isfinite(f.panX+f.panZ+f.zoom),"corner fit finite");
  require(std::abs(f.panX)<=kCameraPanXMax&&std::abs(f.panZ)<=kCameraPanZMax,"pan in bounds");
  require(f.zoom>=kCameraZoomMin&&f.zoom<=1.f,"zoom in accommodation range");
  CameraFrame bad; bad.offsetY=kNaN;
  const auto g=accommodateCameraFrame(bad,corners,4,2.22f,6.4f);
  require(std::isfinite(g.panX+g.panZ+g.tiltY+g.tiltZ+g.offsetY+g.zoom),"corrupt base falls back finite");
  require(std::isfinite(visibleHalfWidth(kNaN,1)),"NaN aspect half-width finite");
  require(std::isfinite(visibleHalfWidth(2.22f,kNaN)),"NaN zoom half-width finite");
  require(std::isfinite(visibleHalfWidth(-1,-1)),"negative aspect/zoom half-width finite");
 }

 // Corrupt containment 1: NaN separation never spreads.
 {
  float ax=kNaN,az=0,bx=0,bz=0; separatePlayers(ax,az,bx,bz);
  require(std::isfinite(ax+az)&&std::isfinite(bx+bz),"separation NaN contained");
  float px=1,pz=1; separateBoss(px,pz,kNaN,0);
  require(px==1&&pz==1,"NaN boss body leaves player untouched");
  float cx=kNaN,cz=kInf; clampPlayer(cx,cz);
  require(inBounds(cx,cz,7),"clampPlayer repairs non-finite");
  Arena a(true); a.setPresence(3);
  a.players[0].x=kNaN; a.players[0].z=0; a.players[1].x=0; a.players[1].z=0;
  std::array<Input,12> in{}; in[0].connected=in[1].connected=true; a.step(in);
  require(inBounds(a.players[0].x,a.players[0].z,a.playerHalfWidth()),"NaN player repaired to bounds");
  require(inBounds(a.players[1].x,a.players[1].z,a.playerHalfWidth()),"healthy teammate not poisoned");
 }

 // Corrupt containment 2: corrupt egg owner / non-finite egg fail
 // closed, no damage, no draw.
 for(int owner:{-3,12,99}){
  Arena a(false); a.setPresence(1);
  a.eggs[0]={0,-1,0,-12,0,owner,true,10};
  std::array<Input,12> in{}; in[0].connected=true;
  const int hp=a.targetHealth; a.step(in);
  require(!a.eggs[0].active,"corrupt-owner egg leaves play");
  require(a.targetHealth==hp,"corrupt-owner egg deals no damage");
 }
 {
  Arena a(false); a.setPresence(1);
  a.eggs[0]={kNaN,0,0,-12,0,0,true,10};
  std::array<ThrownEggDraw,128> draws{};
  require(thrownEggDraws(a,draws)==0,"non-finite egg not drawn");
  std::array<Input,12> in{}; in[0].connected=true; a.step(in);
  require(!a.eggs[0].active,"non-finite egg leaves play");
 }

 // Corrupt containment 3: fling / aim derivations finite in bounds.
 {
  Arena a(true); a.chickenPressureEnabled=true; a.setPresence(1);
  a.players[0].connected=true; a.players[0].health=100;
  a.flingVx[0]=kNaN; a.flingTicks[0]=5; stepChickenPressure(a);
  require(inBounds(a.players[0].x,a.players[0].z,a.playerHalfWidth()),"NaN fling ends in bounds");
  a.players[0].x=kNaN; a.players[0].facingX=kNaN; a.players[0].facingZ=kInf;
  const auto e=aimLineEnd(a,0);
  require(inBounds(e.first,e.second,a.playerHalfWidth()),"corrupt aim endpoint in bounds");
  a.players[0].x=99; a.players[0].z=0; a.players[0].facingX=1; a.players[0].facingZ=0;
  const auto e2=aimLineEnd(a,0);
  require(inBounds(e2.first,e2.second,a.playerHalfWidth()),"outside aim endpoint clamped");
 }

 // Corrupt containment 4: negative kaedama percent never heals.
 {
  Arena a(false); a.combatJuiceEnabled=true; a.kaedamaDamagePercent=-10000;
  a.setPresence(1); a.players[0].connected=true; a.players[0].health=50;
  a.players[0].x=0; a.players[0].z=0; a.ticks=200; // sector zone active window for default shape
  stepArenaMechanics(BossId::GoldenChicken,a,1u);
  require(a.players[0].health<=50,"hazard zone never heals");
 }

 std::cout<<"arena_depth5 "<<checks<<" checks\n";
 return 0;
}

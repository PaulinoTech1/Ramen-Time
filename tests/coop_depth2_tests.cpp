// Co-op depth pass 2: twelve players, one party.
// - A human joining into a companion's slot mid-fight starts fresh,
//   not downed/poisoned in the companion's body.
// - Victory XP/tickets bank to fight participants who left before the
//   killing blow, and the banner says so (no silent reward loss).
// - A disconnected present walker's stale position does not pull the
//   exploration camera centroid.
// - Presence churn soak: join/leave/disconnect across exploration,
//   counter, and fight never soft-locks or produces non-finite state.
#include <cmath>
#include <iostream>
#include <memory>
#include "../gameplay/session.h"
using namespace ramen;
using Inputs=std::array<Input,12>;
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
static Inputs idle(){Inputs in{};for(auto&i:in)i.connected=true;return in;}
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
int main(){
 // 1. Companion displacement: fresh body.
 {
  HEAP_SESSION(s);
  s.setSoloOptions(true,false);
  require(s.startSuiteEncounter(BossId::KettleWarden,1),"suite fight starts");
  require((s.companions.mask&2u)!=0,"companion occupies slot 2");
  auto& body=s.regional->arena().players[1];
  body.health=0; body.poisonDoses=2; body.stunTicks=90; body.charging=true; body.chargeTicks=40;
  const float px=body.x,pz=body.z;
  s.step(idle(),1u|2u); // P2 human joins into the companion slot
  const auto& joined=s.regional->arena().players[1];
  require((s.companions.mask&2u)==0,"companion displaced by human");
  require(joined.present,"joiner present in arena");
  require(joined.health>0,"joiner does not inherit downed body");
  require(joined.poisonDoses==0 && joined.stunTicks==0 && !joined.charging,"joiner status clean");
  require(joined.reviveProtectionTicks>0,"joiner has revive protection");
  require(std::abs(joined.x-px)<0.01f && std::abs(joined.z-pz)<0.01f,"joiner keeps slot position");
 }
 // 2. Leaver rewards banked + banner names it.
 {
  HEAP_SESSION(s);
  s.world.enter(3u);
  require(s.startRegionalFight(BossId::KettleWarden,3u),"regional fight starts");
  s.setCompleteGameMode(true);
  const int xp1=s.levels[1].level*100000+s.levels[1].xp, tk1=s.meal.diners[1].tickets;
  auto in=idle();
  for(int t=0;t<10;t++) s.step(in,3u); // both fight
  s.regionalCinematicDoneThisFight=true;
  for(int t=0;t<300 && s.regional.has_value();t++){ s.regional->setBossHealth(0); s.regional->arena().players[0].health=100; s.step(in,1u); } // P2 left before the win
  require(!s.regional.has_value(),"victory resolves");
  require(s.levels[1].level*100000+s.levels[1].xp>xp1,"leaver XP banked");
  require(s.meal.diners[1].tickets>tk1,"leaver tickets banked");
  require(s.ambientText.find("left before the win")!=std::string::npos,"banner names banked leaver");
  require(s.ambientText.find("P2")!=std::string::npos,"banner names the slot");
 }
 // 3. Camera centroid excludes disconnected walker.
 {
  HEAP_SESSION(s);
  s.world.enter(3u);
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  s.world.walkers[1].x=6; s.world.walkers[1].z=8;
  auto in=idle(); in[1].connected=false; // P2 present but pad dropped far away
  for(int t=0;t<30;t++) s.step(in,3u);
  const auto& cam=s.camera.explorationCamera();
  require(std::abs(cam.focusX)<1.5f && std::abs(cam.focusZ)<1.5f,"camera stays with connected player");
  // Reconnect far away: 35ca6b2f keeps the picture on the lead and players
  // within 4.5 of them, so a far wanderer does not pull the camera.
  in[1].connected=true;
  for(int t=0;t<30;t++) s.step(in,3u);
  require(std::abs(cam.focusX)<1.5f && std::abs(cam.focusZ)<1.5f,"a reconnected far wanderer does not pull the camera (35ca6b2f)");
  // Reconnected within reach of the lead: the picture includes P2 again.
  s.world.walkers[1].x=4; s.world.walkers[1].z=0;
  for(int t=0;t<120;t++) s.step(in,3u);
  require(cam.focusX>1.5f,"camera re-includes a reconnected player near the lead");
 }
 // 4. Presence churn soak across surfaces.
 {
  HEAP_SESSION(s);
  s.setSoloOptions(true,false);
  s.world.enter(1u);
  std::uint32_t seed=12345;
  auto rnd=[&]{seed=seed*1664525u+1013904223u;return seed;};
  for(int t=0;t<20000;t++){
   Inputs in=idle();
   unsigned presence=1u;
   for(unsigned i=1;i<12;i++) if(rnd()%3==0) presence|=1u<<i;
   for(unsigned i=0;i<12;i++){ in[i].connected=(rnd()%7)!=0; in[i].x=float(int(rnd()%3)-1); in[i].z=float(int(rnd()%3)-1); in[i].interact=(rnd()%23)==0; in[i].dodge=(rnd()%29)==0; in[i].fire=(rnd()%11)==0; }
   if(t==5000) s.startSuiteEncounter(BossId::KettleWarden,presence);
   if(t==12000 && s.regional.has_value()) s.regional.reset();
   s.step(in,presence);
   for(unsigned i=0;i<12;i++){
    const auto& w=s.world.walkers[i];
    require(std::isfinite(w.x)&&std::isfinite(w.z),"walker finite under churn");
    if(s.regional.has_value()){
     const auto& pl=s.regional->arena().players[i];
     require(std::isfinite(pl.x)&&std::isfinite(pl.z),"arena player finite under churn");
     require(pl.health>=0,"health never negative");
    }
   }
  }
  require(true,"churn soak completes");
 }
 std::cout<<"coop_depth2 PASS "<<checks<<" checks\n";
 return 0;
}

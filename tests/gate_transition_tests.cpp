// Confirm-to-cross street gates, stay-in-area during the Miss Ramen tour,
// consistent Portland-to-Market guarded prompts, unguarded detour routing,
// and Charge-hold entrance skip. The first Golden loss stays as intended.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/opening.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static bool lacks(const std::string& text,const char* needle) { return text.find(needle)==std::string::npos; }
int main() {
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true;
  s.refreshGateGuards(); s.world.gateCooldown=0;
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::Market)].westGateX; s.world.walkers[0].z=0.f;
  auto in=idle();
  const auto before=s.world.area;
  s.step(in,1);
  require(s.world.area==before,"walking onto a gate does not change area");
  require(has(s.gatePromptLines(1),"West street: ???") && has(s.gatePromptLines(1),"to go."),"the unguarded gate asks for Confirm");
  in[0].interact=true;
  s.world.gateCooldown=0;
  s.step(in,1);
  require(s.world.area==AreaId::PortlandStreet,"a Confirm press while standing in the gate crosses");
  require(has(s.ambientText,"Now entering Portland Street."),"the arrival banner leads with Now entering");
  require(has(s.ambientText,"Take the south gate via Green Street and Franklin Street"),"the arrival banner still shows the objective direction");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true;
  require(!s.stayInAreaReason().empty(),"the Recovery tour asks the party to stay on Southbridge");
  s.refreshGateGuards(); s.world.gateCooldown=0;
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::SouthbridgeStreet)].westGateX; s.world.walkers[0].z=0.f;
  auto in=idle(); in[0].interact=true;
  s.step(in,1);
  require(s.world.area==AreaId::SouthbridgeStreet,"Confirm cannot leave Southbridge while the tour is unfinished");
  require(has(s.gatePromptLines(1),"The #812 is waiting with June inside.") && has(s.gatePromptLines(1),"Press Square (Collect)"),"the gate prompt names the stay reason and Collect (0d0fda56 softened the stay wording)");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.refreshGateGuards();
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)].eastGateX; s.world.walkers[0].z=0.f;
  const auto line=s.gatePromptLines(1);
  require(has(line,"A boss guards the east gate") && has(line,"Press Square (Collect) to return to the Market"),"Portland east names Collect as the way back to the Market");
  require(lacks(line,"Defeat the") && lacks(line,"to travel to"),"Portland east does not say a boss must be defeated to reach the Market");
 }

 {
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false;
  require(has(s.explorationGoal(),"Take the south gate") && lacks(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"a Kelley detour during the errand points south toward Southbridge (RT-13 grid: via Shrewsbury Street and the lake), not back through the Market");
 }

 {
  MarketOpening o=MarketOpening::afterOrder(); o.stage=OpeningStage::Entrance; o.entranceTicks=0;
  auto in=idle(); in[0].interact=true; in[0].fire=true;
  require(!o.step(in,1) && o.stage==OpeningStage::Entrance && o.entranceTicks==1,"a Confirm mash does not skip the entrance");
  auto hold=MarketOpening::afterOrder(); hold.stage=OpeningStage::Entrance; hold.entranceTicks=0;
  auto ch=idle(); ch[0].charge=true;
  bool started=false;
  for(int t=1;t<=kOpeningSkipHoldTicks+5;t++) { if(hold.step(ch,1)) { started=true; require(t==kOpeningSkipHoldTicks,"the Charge hold skips after one second"); } }
  require(started && hold.fightReady(),"holding Charge for one second skips the entrance");
 }

 {
  HEAP_SESSION(s); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.openingDefeatGuidance();
  require(has(s.ambientText,"You're cooked") && has(s.ambientText,"Losing the first Golden Chicken is expected") && has(s.ambientText,"Level up"),"defeat guidance says the first loss is expected and leveling up is the way back");
  s.progress.defeats=2; s.openingDefeatGuidance();
  require(has(s.ambientText,"You're cooked") && lacks(s.ambientText,"Losing the first Golden Chicken is expected") && has(s.ambientText,"still too strong") && has(s.ambientText,"Level up"),"a rematch loss does not call itself the expected first loss");
 }

 // --- Gate audit 2026-12-08: every gate pair, both directions ---
 // 15 pairs / 30 directed crossings. For each: travel lands in the
 // named destination, the arrival formation clears every boss
 // trigger disc, prop collider and the return gate disc, idle
 // standing never bounces back, the rendered camera pan is
 // continuous across the seam and settles on the party, and the
 // destination is named on approach before the trigger disc.
 {
  int directed=0;
  for(const auto& def:kAreas) {
   const struct {int side; AreaId dest;} sides[4]={{-1,def.west},{1,def.east},{-2,def.south},{2,def.north}};
   for(const auto& sd:sides) {
    if(sd.dest==AreaId::Count) continue;
    ++directed;
    DistrictWorld w; w.enter(4095); w.area=def.id;
    // Gather the party at the gate, camera anchored on them.
    const float gx=sd.side==-1?def.westGateX:sd.side==1?def.eastGateX:0.f;
    const float gz=sd.side==-2?def.southGateZ:sd.side==2?def.northGateZ:0.f;
    for(auto& wk:w.walkers) wk={gx,gz};
    ExplorationCamera cam; cam.update(w,4095);
    const float panBeforeX=cam.frame(gameplayCameraFrame()).panX;
    const float panBeforeZ=cam.frame(gameplayCameraFrame()).panZ;
    w.gateCooldown=0;
    require(w.travel(0,4095),"audit: party at the gate travels");
    require(w.area==sd.dest,"audit: travel lands in the named destination");
    // Arrival clearance for all 12 slots.
    for(const auto& wk:w.walkers) {
     require(std::abs(wk.x)<=7.f && std::abs(wk.z)<=9.28f,"audit: arrival inside walk bounds");
     DistrictWorld probe; probe.area=sd.dest; probe.walkers[0]=wk;
     require(probe.gateSide(0)==0,"audit: no arrival slot inside a gate disc (no bounce-back)");
     for(int b=0;b<kBossCount;b++) {
      const auto id=static_cast<BossId>(b);
      if(bossMapArea(id)!=sd.dest && !(id==BossId::GoldenChicken && sd.dest==AreaId::Market)) continue;
      float bx=0,bz=0; if(!bossSpotPosition(id,bx,bz)) continue;
      require(std::hypot(wk.x-bx,wk.z-bz)>2.f,"audit: no arrival slot inside a boss trigger disc");
     }
     for(const auto& c:kPropColliders)
      if(c.area==sd.dest) require(std::hypot(wk.x-c.x,wk.z-c.z)>=c.r+.32f,"audit: no arrival slot inside a prop collider");
    }
    // Idle standing after arrival never bounces back.
    for(int t=0;t<40;t++) w.step(idle(),4095);
    require(w.area==sd.dest,"audit: idle party stays in the destination");
    // Camera: first rendered pan after the crossing is the previous
    // pan re-expressed across the tile seam (background continuous),
    // then it settles on the arrival centroid without overshoot.
    DistrictWorld w2; w2.enter(4095); w2.area=def.id;
    for(auto& wk:w2.walkers) wk={gx,gz};
    ExplorationCamera cam2; cam2.update(w2,4095);
    w2.gateCooldown=0; require(w2.travel(0,4095),"audit: camera crossing travels");
    cam2.update(w2,4095);
    const float tileX=sd.side==1?-16.f:sd.side==-1?16.f:0.f;
    const float tileZ=sd.side==2?21.56f:sd.side==-2?-21.56f:0.f;
    const auto f0=cam2.frame(gameplayCameraFrame());
    require(std::abs(f0.panX-(panBeforeX+tileX))<.01f && std::abs(f0.panZ-(panBeforeZ+tileZ))<.01f,
            "audit: rendered pan continuous across the seam, no background snap");
    float cx=0,cz=0; for(const auto& wk:w2.walkers){cx+=wk.x;cz+=wk.z;} cx/=12.f; cz/=12.f;
    float prevDist=std::hypot(f0.panX-cx,f0.panZ-cz);
    for(int t=0;t<18;t++) {
     cam2.update(w2,4095);
     const auto f=cam2.frame(gameplayCameraFrame());
     const float d=std::hypot(f.panX-cx,f.panZ-cz);
     require(d<=prevDist+.001f,"audit: glide settles monotonically, no overshoot");
     prevDist=d;
    }
    require(prevDist<.01f,"audit: glide settles on the party centroid");
   }
  }
  require(directed==24,"audit: 12 gate pairs, 24 directed crossings covered (RT-13 grid)");
 }
 // Approach legibility: an open gate names its destination before
 // the trigger disc; a locked gate carries the [LOCKED GATE] marker
 // on both approach and in-disc, including the Market-bound guard.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true;
  s.world.visited=0xFFFF; s.refreshGateGuards();
  const auto& market=kAreas[static_cast<std::size_t>(AreaId::Market)];
  s.world.walkers[0]={market.eastGateX-2.5f,0.f}; // approach, outside the 1.45 disc
  require(has(s.gatePromptLines(1),"NEAR STREET") && has(s.gatePromptLines(1),"Canal") && lacks(s.gatePromptLines(1),"Press Confirm"),
          "approach: open gate names its destination without a press instruction");
  s.world.walkers[0]={market.eastGateX,0.f};
  require(has(s.gatePromptLines(1),"to go."),"in-disc: open gate asks for Confirm");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.refreshGateGuards();
  const auto& portland=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)];
  s.world.walkers[0]={portland.eastGateX-2.5f,0.f};
  require(has(s.gatePromptLines(1),"[LOCKED GATE]") && has(s.gatePromptLines(1),"Press Square (Collect) to return to the Market"),
          "approach: Market-bound guarded gate explains itself with the locked marker");
  // Hardware test 2026-12-11: an arrival banner hid the locked-gate
  // line. The banner now keeps it; a banner away from any gate is
  // unchanged, and a banner outside exploration adds nothing.
  s.ambientText="Now entering Portland Street.\nCREW: Somebody guards that gate."; s.ambientTextTicks=200;
  require(has(s.ambientBannerText(1),"[LOCKED GATE]") && has(s.ambientBannerText(1),"Now entering Portland Street.") && has(s.ambientBannerText(1),"Press Square (Collect) to return to the Market"),"banner: a locked gate stays named under an arrival banner");
  require(s.ambientBannerText(1).find("[LOCKED GATE]")==s.ambientBannerText(1).rfind("[LOCKED GATE]"),"banner: the locked-gate line appears once");
  { const auto saved=s.world.walkers[0]; s.world.walkers[0]={0.f,0.f};
    require(s.ambientBannerText(1)=="WORCESTER\nNow entering Portland Street.\nCREW: Somebody guards that gate.","banner: away from gates the banner is unchanged");
    s.world.walkers[0]=saved; }
  { s.world.exploring=false; require(lacks(s.ambientBannerText(1),"[LOCKED GATE]"),"banner: nothing is added outside exploration"); s.world.exploring=true; }
 }

 std::cout<<"gate_transition: "<<checks<<" checks passed\n";
 return 0;
}

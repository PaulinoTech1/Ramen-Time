// Gate-less Tier A (Boss decision 2026-12-15): open streets are
// walk-through. Pushing through an arch mouth to the seam crosses
// into the next district with no Confirm press, districts and
// coordinates unchanged. Guarded streets and the Southbridge
// stay-lock remain barriers that explain themselves. The party
// crosses together: companions, idle slots, and a disconnected
// slot are carried, never stranded at a seam.
#include <array>
#include <iostream>
#include <memory>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.missInterior.sequenceComplete=true;
 s.world.enter(presence); s.world.area=area; s.world.gateCooldown=0;
}
// Place walker 0 at the seam mouth for a side and push through it.
static void pushSeam(Session& s,int side,unsigned presence,int ticks=5) {
 auto& w=s.world.walkers[0];
 if(side==-1) w={-kWalkBoundX,0.f};
 else if(side==1) w={kWalkBoundX,0.f};
 else if(side==-2) w={0.f,kWalkBoundZ};
 else w={0.f,-kWalkBoundZ};
 for(int t=0;t<ticks;t++) {
  auto in=idle();
  if(side==-1) in[0].x=-1.f; else if(side==1) in[0].x=1.f;
  else if(side==-2) in[0].z=1.f; else in[0].z=-1.f;
  s.step(in,presence);
 }
}
int main() {
 // 1. Every directed street crossing walks through, no Confirm.
 int crossings=0;
 for(int a=0;a<kWorldAreas;a++) {
  const auto area=static_cast<AreaId>(a);
  const auto& def=kAreas[static_cast<std::size_t>(a)];
  const struct { int side; AreaId dest; } sides[4]={{-1,def.west},{1,def.east},{-2,def.south},{2,def.north}};
  for(const auto& sd:sides) {
   if(sd.dest==AreaId::Count) continue;
   HEAP_SESSION(s); exploreIn(s,area,1u);
   for(auto& b:s.bossProgress.bosses) b.defeated=true; // every guard down: streets open
   pushSeam(s,sd.side,1u);
   require(s.world.area==sd.dest,"walk-through: pushing through the arch mouth crosses with no Confirm");
   require(validWorld(s.world),"walk-through: arrived world stays valid");
   ++crossings;
  }
 }
 require(crossings==24,"walk-through: all 24 directed crossings covered (RT-13 grid)");
 // 2. No Confirm is advertised; the prompt names the walk.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1u);
  for(auto& b:s.bossProgress.bosses) b.defeated=true;
  s.world.walkers[0]={6.f,0.f};
  const auto prompt=s.world.gatePrompt(0);
  require(prompt.find("Walk east to go.")!=std::string::npos,"prompt: open street names the walk");
  require(prompt.find("Press Confirm")==std::string::npos,"prompt: open street asks for no press");
 }
 // 3. A living guard is a physical barrier that explains itself.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1u); // Kettle Warden guards Canal east
  pushSeam(s,1,1u,30);
  require(s.world.area==AreaId::Canal,"guard barrier: living guard street does not cross");
  s.world.walkers[0]={6.f,0.f};
  require(s.world.gatePrompt(0).find("guards the east street")!=std::string::npos,"guard barrier: prompt names the guarded street");
 }
 // 4. Southbridge stay-lock preserved: tour unfinished, exits shut.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1u);
  s.progress.openingVictory=false; s.progress.defeats=1;
  s.missInterior.sequenceComplete=false;
  require(!s.stayInAreaReason().empty(),"stay-lock: reason present during the errand");
  pushSeam(s,-1,1u,30);
  require(s.world.area==AreaId::SouthbridgeStreet,"stay-lock: west exit does not cross during the errand");
  pushSeam(s,2,1u,30);
  require(s.world.area==AreaId::SouthbridgeStreet,"stay-lock: north exit does not cross during the errand");
  require(s.gatePromptLines(1u).find("[LOCKED GATE]")!=std::string::npos,"stay-lock: prompt explains the barrier");
 }
 // 5. Twelve present slots cross together.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,4095u);
  for(auto& b:s.bossProgress.bosses) b.defeated=true;
  // 35ca6b2f: the gate waits for players 3.2-8 units away ("still coming"),
  // so the party gathers at the mouth (inside 3.2) before the push.
  for(unsigned j=1;j<12;j++) s.world.walkers[j]={kWalkBoundX-1.f,(static_cast<float>(j)-6.f)*0.2f};
  pushSeam(s,1,4095u);
  require(s.world.area==AreaId::Canal,"12-player: seam crossing carries the full party");
  require(validWorld(s.world),"12-player: arrived world stays valid");
 }
 // 6. A disconnected slot is carried, not stranded.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,3u);
  for(auto& b:s.bossProgress.bosses) b.defeated=true;
  s.world.walkers[0]={kWalkBoundX,0.f};
  s.world.walkers[1]={-6.f,-6.f};
  for(int t=0;t<5;t++) { auto in=idle(); in[0].x=1.f; in[1].connected=false; s.step(in,3u); }
  require(s.world.area==AreaId::Canal,"disconnect: crossing still happens");
  require(s.world.walkers[1].x>-6.f,"disconnect: dropped slot is carried to the arrival formation");
 }
 // 7. A companion slot never triggers alone, but crosses with the party.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,3u);
  for(auto& b:s.bossProgress.bosses) b.defeated=true;
  s.companions.mask=2u;
  s.world.walkers[1]={kWalkBoundX,0.f};
  for(int t=0;t<10;t++) { auto in=idle(); in[1].x=1.f; s.step(in,1u); } // companion slot is not human presence
  require(s.world.area==AreaId::Market,"companion: companion at the seam alone does not cross");
  pushSeam(s,1,1u);
  require(s.world.area==AreaId::Canal,"companion: party crossing carries the companion");
 }
 std::cout<<"gateless_tier_a: "<<checks<<" checks passed, "<<crossings<<" directed crossings\n";
 return 0;
}

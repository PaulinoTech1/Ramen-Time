// Collapsed guide press tests: once the guide collapses, the prompt slot
// names the door, seat, landmark, plaque or spot Confirm acts on.
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/opening.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const char* frag) { return s.find(frag)==std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void defeatRecord(Session& s,BossId id,bool discovered=true) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=discovered; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  defeatRecord(s,def.id); ++n;
 }
}
static void grantGoldenDefeat(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
static std::string promptAt(Session& s,AreaId area,float x,float z,int seals=1) {
 exploreIn(s,area,1); s.progress.openingVictory=true; grantSeals(s,seals); s.world.visited=0xffffu;
 s.clock.minuteOfDay=12*60;
 s.world.walkers[0].x=x; s.world.walkers[0].z=z;
 s.step(idle(),1);
 s.guidanceShowTicksLeft=0; s.guidanceIgnoredTicks=0;
 require(s.guidanceCollapsed(),"guide collapsed after seal 1");
 const auto coll=s.collapsedGuideText(1);
 std::size_t at=0;
 while(at<coll.size()) {
  const auto nl=coll.find('\n',at);
  const auto line=coll.substr(at,nl==std::string::npos?std::string::npos:nl-at);
  if(line.rfind("Quest:",0)!=0) return line;
  if(nl==std::string::npos) break;
  at=nl+1;
 }
 return {};
}
static void pressConfirm(Session& s) { auto in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1); }
int main() {
 // Market front door: the slot showed the south street's approach line.
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::Market,-5.5f,6.5f);
   require(has(p,"Press Confirm to step out to Green Street"),"Market front door names the step out");
   require(lacks(p,"NEAR STREET"),"no street approach line over the door");
   pressConfirm(s); require(s.marketFront.active,"Confirm steps out to Green Street"); }
 // Miss Ramen's door sits inside the west street's approach ring.
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::SouthbridgeStreet,-7.f,-2.f);
   require(has(p,"Press Confirm to step inside Miss Ramen."),"Miss Ramen door names the press");
   pressConfirm(s); require(s.shopVisit.active,"Confirm steps inside Miss Ramen"); }
 // Hurricane Betty's sign.
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::SouthbridgeStreet,4.f,-2.f);
   require(has(p,"Press Confirm to inspect the sign on the west post"),"Betty sign names its feature"); }
 // Technocopia doors and elevator.
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::PortlandStreet,0.5f,-9.f);
   require(has(p,"Press Confirm to enter Technocopia."),"Technocopia entrance names the press");
   pressConfirm(s); require(s.world.area==AreaId::TechnocopiaLobby,"Confirm enters the lobby"); }
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::TechnocopiaLobby,3.f,0.f);
   require(has(p,"Press Confirm to ride the elevator to floor 6."),"lobby elevator names the ride");
   pressConfirm(s); require(s.world.area==AreaId::TechnocopiaResearch,"Confirm rides to floor 6"); }
 // Spot prompts: a WooBox, a street pet and a lore plaque used to show no press at all.
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::Market,4.f,4.5f);
   require(has(p,"Press Confirm to inspect WooBox"),"a WooBox in reach names the press");
   const int before=s.wooBoxes.foundCount(); pressConfirm(s); require(s.wooBoxes.foundCount()==before+1,"Confirm finds the WooBox"); }
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::Market,-1.f,3.5f);
   require(has(p,"Press Confirm to pet"),"a street pet in reach names the press"); }
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::Canal,-5.5f,4.5f);
   require(has(p,"Press Confirm to read Loring Coes Screw-Wrench"),"a lore plaque in reach names the press"); }
 // Market (3.5,-9): the Poetry Walk marker sits under no gate.
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::Market,3.5f,-9.f);
   require(has(p,"Press Confirm to read Poetry Walk"),"a Worcester marker names the press"); }
 // Landmarks and field-guide plaques: no press at all in the collapsed guide before.
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::Market,0.f,0.f);
   require(p=="P1 (June): Press Confirm to examine Green Hill Park.","Green Hill Park names the press");
   pressConfirm(s); require(has(s.ambientText,"largest park"),"Confirm examines the park"); }
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::Market,-1.5f,2.f);
   require(p=="P1 (June): Press Confirm to read the marker here.","an unread plaque reads as a marker");
   require(lacks(p,"smiley") && lacks(p,"Smiley"),"the plaque's subject stays hidden until read");
   pressConfirm(s); require(has(s.ambientText,"A plaque."),"Confirm reads the plaque"); }
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::PortlandStreet,3.f,-2.f);
   require(has(p,"Press Confirm to examine Union Station."),"Union Station names the press"); }
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::SouthbridgeStreet,-2.f,-2.f);
   require(has(p,"Press Confirm to examine the Totality wall."),"the Totality wall names the press"); }
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::WorcesterCommon,-2.f,0.f);
   require(has(p,"Press Confirm to look at the Turtle Boy statue."),"the statue names the press"); }
 // A plain street approach with no door still shows.
 { HEAP_SESSION(s); const auto p=promptAt(s,AreaId::QuinsigamondLake,5.f,-1.f);
   require(has(p,"East street: Shrewsbury Street"),"a gate with nothing else in reach keeps its line"); }
 // Convergence seat in the Common.
 { HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,1); s.progress.openingVictory=true; grantSeals(s,14); grantGoldenDefeat(s); s.world.visited=0xffffu;
   float dx=0,dz=0; Convergence::seatOffset(0,dx,dz);
   s.world.walkers[0].x=s.convergence.x+dx; s.world.walkers[0].z=s.convergence.z+dz;
   s.guidanceShowTicksLeft=0; s.guidanceIgnoredTicks=0;
   require(s.guidanceCollapsed(),"guide collapsed at fourteen seals");
   require(has(s.collapsedGuideText(1),"Convergence bowl 1 of 7"),"seat prompt shows in the collapsed guide"); }
 std::cout<<"collapsed_door_prompt_tests: "<<checks<<"/"<<checks<<" passed\n";
}

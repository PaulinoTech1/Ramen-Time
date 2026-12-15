// Seamless gates (Stream 1): outdoor street gates travel on a Confirm
// press while standing in the trigger. Travel moves the whole party just
// inside the new area's opposite gate; gateCooldown stops an immediate bounce-back.
// Technocopia stays interaction-based, the boss-gate-guard rule (which
// supersedes the M2 gate rule for boss branches) still blocks guarded
// gates until the guard falls, and a player standing in a gate zone
// does not fire a nearby landmark examine on the crossing tick. Adapted to the
// 12-player main: 12-wide inputs, the walk helpers steer every present
// walker (the D2 tether conflict fixed from the start), and the arrival
// check covers the 12-wide formation travel() writes.
#include "gameplay/session.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"seamless gate assertion failed: "<<message<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
void settle(DistrictWorld& w,int ticks=31) { for(int t=0;t<ticks;t++) w.step(idle(),15); }
// Walk east/west until standing in the trigger, then press Confirm to cross.
// Every present walker steers, so the tether never blocks the crossing.
void walkGate(DistrictWorld& w,int side=1,unsigned presence=15) {
 const auto start=w.area;
 for(int t=0;t<500;t++) {
  if(w.area!=start) return;
  const auto& def=kAreas[static_cast<std::size_t>(w.area)];
  const float gx=side<0?def.westGateX:def.eastGateX;
  auto in=idle();
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { const auto& q=w.walkers[i]; in[i].x=std::clamp((gx-q.x)/.04f,-1.f,1.f); in[i].z=std::clamp(-q.z/.04f,-1.f,1.f); }
  if(w.gateCooldown==0) {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && w.nearGate(static_cast<int>(i)) && !w.confirmHeld[static_cast<std::size_t>(i)]) { in[i].interact=true; break; }
  }
  w.step(in,presence);
 }
 require(false,"gate reachable and Confirm crosses at walking speed");
}
// Walk a cross-street gate (side +2 north, -2 south) the same way, then Confirm.
void walkCrossGate(DistrictWorld& w,int side=2,unsigned presence=15) {
 const auto start=w.area;
 for(int t=0;t<500;t++) {
  if(w.area!=start) return;
  const float tz=side>0?-9.28f:9.28f;
  auto in=idle();
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { const auto& q=w.walkers[i]; in[i].x=std::clamp((0.f-q.x)/.04f,-1.f,1.f); in[i].z=std::clamp((tz-q.z)/.04f,-1.f,1.f); }
  if(w.gateCooldown==0) {
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && w.nearGate(static_cast<int>(i)) && !w.confirmHeld[static_cast<std::size_t>(i)]) { in[i].interact=true; break; }
  }
  w.step(in,presence);
 }
 require(false,"cross-street gate reachable and Confirm crosses at walking speed");
}
// travel() repositions all 12 walkers: x = gate-side base +/- 1.0 per
// row (i/4, inward), z = -1.2 + .8 per column (i%4). The base sign gives
// the row direction: a west-side arrival (-4.5) steps +1.0 per row, an
// east-side arrival (4.5) steps -1.0.
void checkArrival(DistrictWorld& w,float x,float z0) {
 const float row=x<0.f?.8f:-.8f;
 for(int i=0;i<12;i++) {
  require(near(w.walkers[static_cast<std::size_t>(i)].x,x+row*static_cast<float>(i/4)),"the whole party arrives just inside the opposite gate");
  require(near(w.walkers[static_cast<std::size_t>(i)].z,z0+.6f*static_cast<float>(i%4)),"arriving walkers spread along the gate");
 }
 require(validWorld(w),"the arrived world stays valid");
}
Session ready() { Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; return s; }
void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
// Clear the post-enter input hold with the walker clear of any gate, then
// place the walker at the given spot with the cooldown expired.
void placeAtGate(Session& s,float x,float z) {
 s.world.walkers[0]={0.f,0.f}; s.step(idle(),15);
 s.world.walkers[0]={x,z}; s.world.gateCooldown=0;
}
Inputs press() { auto in=idle(); in[0].interact=true; return in; }
} // namespace
int main() {
 // --- East street: walk to the trigger and press Confirm ---
 {
  DistrictWorld w; w.enter(15);
  walkGate(w,1);
  require(w.area==AreaId::Canal && w.visits[1]==1,"walking east out of the Market and pressing Confirm reaches the Canal");
  checkArrival(w,-3.25f,-.9f);
  require(w.gateCooldown==15,"travel sets the 15-tick cooldown");
 }
 // --- West street: the party returns together, again with Confirm ---
 {
  DistrictWorld w; w.enter(15);
  walkGate(w,1); require(w.area==AreaId::Canal,"Market to Canal");
  walkGate(w,-1);
  require(w.area==AreaId::Market && w.visits[0]==2,"walking west out of the Canal and pressing Confirm returns to the Market");
  checkArrival(w,3.25f,-.9f);
 }
 // --- A player other than slot 0 crossing still moves the whole party ---
 {
  DistrictWorld w; w.enter(15);
  // Only slot 3 walks; slots 0-2 stay at their spawn spots. The tether
  // does not block this: slot 3 stays within 8.0 of the centroid.
  const auto start=w.area;
  for(int t=0;t<500 && w.area==start;t++) {
   const auto& def=kAreas[static_cast<std::size_t>(w.area)];
   const auto& p=w.walkers[3]; const float dx=def.eastGateX-p.x;
   auto in=idle(); in[3].x=std::clamp(dx/.04f,-1.f,1.f); in[3].z=std::clamp(-p.z/.04f,-1.f,1.f);
   if(w.gateCooldown==0 && w.nearGate(3) && !w.confirmHeld[3]) in[3].interact=true;
   w.step(in,15);
  }
  require(w.area==AreaId::Canal,"the fourth player crossing the east gate moves the party");
  checkArrival(w,-3.25f,-.9f);
 }
 // --- Twelve players cross together: grouped walk, full formation ---
 {
  DistrictWorld w; w.enter(4095);
  walkGate(w,1,4095);
  require(w.area==AreaId::Canal && w.visits[1]==1,"twelve players walking east and pressing Confirm reach the Canal");
  checkArrival(w,-3.25f,-.9f);
  require(w.gateCooldown==15,"travel sets the 15-tick cooldown at twelve players");
  walkGate(w,-1,4095);
  require(w.area==AreaId::Market && w.visits[0]==2,"twelve players walking west return to the Market");
  checkArrival(w,3.25f,-.9f);
 }
 // --- Cross-street gates: north and south, both links, with Confirm ---
 {
  DistrictWorld w; w.enter(15);
  walkGate(w,1); walkGate(w,1); walkGate(w,1);
  require(w.area==AreaId::SouthbridgeStreet,"Market to Southbridge Street via the chain");
  walkCrossGate(w,2);
  require(w.area==AreaId::PortlandStreet && w.visits[4]==1,"Southbridge Street north to Portland Street via Green and Franklin, with Confirm");
  require(near(w.walkers[0].z,6.03f),"arrival is inside the Portland south gate, clear of boss discs");
  walkCrossGate(w,-2);
  require(w.area==AreaId::SouthbridgeStreet && w.visits[7]==2,"Portland Street south returns to Southbridge Street, with Confirm");
  require(near(w.walkers[0].z,-6.03f),"arrival is inside the Southbridge north gate, clear of boss discs");
  walkGate(w,-1); require(w.area==AreaId::KelleySquare,"Southbridge Street west to Kelley Square");
  walkCrossGate(w,2);
  require(w.area==AreaId::WorcesterCommon && w.visits[3]==1,"Kelley Square north to the Common via Main Street, with Confirm");
  walkCrossGate(w,-2);
  // Kelley is visited three times in this block: the chain pass-through,
  // the Southbridge return, and this Common return. (The S1 worker's
  // shipped suite pinned 2; that miscount was masked in the integrated
  // tree by the D2 helper timeout and fails in the stream1 tree too.)
  require(w.area==AreaId::KelleySquare && w.visits[2]==3,"the Common south returns to Kelley Square via Main Street, with Confirm");
  require(saveWorld(w).rfind("RTWORLD 8 ",0)==0,"seamless travel writes the current world format");
 }
 // --- gateCooldown prevents an immediate bounce-back ---
 {
  DistrictWorld w; w.enter(15);
  walkGate(w,1); require(w.area==AreaId::Canal,"Market to Canal");
  // Stand at the return gate while the travel cooldown is still running.
  w.walkers[0]={-6.f,0.f};
  require(w.gateCooldown==15,"the fresh arrival still holds the travel cooldown");
  w.step(idle(),15);
  require(w.area==AreaId::Canal && w.gateCooldown==14,"one tick inside the cooldown does not bounce the party back");
  for(int t=0;t<14;t++) w.step(idle(),15);
  require(w.area==AreaId::Canal && w.gateCooldown==0,"once the cooldown expires, idle does not auto-travel");
  { auto go=idle(); go[0].interact=true; w.step(go,15); }
  require(w.area==AreaId::Market,"a Confirm press after the cooldown travels");
  require(w.gateCooldown==15,"the return travel re-arms the cooldown");
  // Idle ticks after arrival never bounce: the party stands 2.75 inside
  // the gate it came through, outside the 1.45-unit trigger.
  for(int t=0;t<60;t++) w.step(idle(),15);
  require(w.area==AreaId::Market,"standing still after arrival never retriggers travel");
  // The enter cooldown (12) behaves the same way.
  DistrictWorld fresh; fresh.enter(15);
  fresh.walkers[0]={6.f,0.f};
  require(fresh.gateCooldown==12,"entering sets the 12-tick cooldown");
  for(int t=0;t<11;t++) fresh.step(idle(),15);
  require(fresh.area==AreaId::Market,"eleven ticks inside the enter cooldown do not travel");
  fresh.step(idle(),15);
  require(fresh.area==AreaId::Market && fresh.gateCooldown==0,"the twelfth tick does not auto-travel");
  { auto go=idle(); go[0].interact=true; fresh.step(go,15); }
  require(fresh.area==AreaId::Canal,"a Confirm press after the enter cooldown travels");
 }
 // --- The scooter still mounts/dismounts on dodge; gates ignore it ---
 {
  DistrictWorld w; w.enter(15); settle(w);
  auto in=idle(); in[0].dodge=true; w.step(in,15);
  require(w.scooters[0].riding,"dodge still mounts the scooter");
  in=idle(); w.step(in,15);
  in=idle(); in[0].dodge=true; w.step(in,15);
  require(!w.scooters[0].riding,"dodge again still dismounts the scooter");
 }
 // --- Technocopia stays interaction-based: no walk-in, no walk-out ---
 {
  DistrictWorld w; w.enter(15);
  w.area=AreaId::PortlandStreet; w.visited|=1u<<4; w.visits[4]=1;
  w.walkers[0]={2.f,-9.28f}; // the Technocopia entrance stoop, 44 Portland Street
  for(int t=0;t<60;t++) w.step(idle(),15);
  require(w.area==AreaId::PortlandStreet,"standing at the Technocopia entrance with no press does not enter the lobby");
  require(w.enterTechnocopiaLobby(15),"the interaction still enters the lobby");
  require(w.area==AreaId::TechnocopiaLobby,"the lobby is entered");
  for(int t=0;t<60;t++) w.step(idle(),15);
  require(w.area==AreaId::TechnocopiaLobby,"standing in the lobby never walks out");
  require(w.takeElevator(15) && w.area==AreaId::TechnocopiaResearch,"the elevator still runs from the lobby");
  for(int t=0;t<30;t++) w.step(idle(),15);
  require(w.area==AreaId::TechnocopiaResearch,"standing on the research floor never walks out");
  require(w.takeElevator(15) && w.area==AreaId::TechnocopiaLobby,"the elevator still returns to the lobby");
  require(w.exitTechnocopia(15) && w.area==AreaId::PortlandStreet,"the exit still returns to Portland Street");
 }
 // --- Boss-gate-guard supersedes the M2 gate rule for boss branches ---
 // The Rail Conductor guards Portland Street's east gate (kGateGuards),
 // so the boss wins the overlap lens: a press at the platform edge
 // challenges the Conductor, and travel stays blocked until it is
 // beaten. After the defeat a Confirm press travels.
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,15);
  // (6.2, 0.6) is inside both the east gate (0.67) and the platform
  // trigger (1.84): the guard, not the spot, decides the outcome.
  placeAtGate(s,6.2f,0.6f);
  s.step(press(),15); // first press steps inside the guard shop
  require(s.world.area==AreaId::PortlandStreet,"a press at the guarded gate does not travel while the guard lives");
  require(!s.regionalActive() && s.shopVisit.active,"the first gate press steps inside only (2026-12-12)");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,15);}
  s.step(idle(),15); s.step(press(),15); s.step(idle(),15); s.step(press(),15); // counter menu, order
  require(s.regionalActive() && s.regional->id()==BossId::RailConductor,"ordering at the counter challenges the guarding Rail Conductor");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered,"the gate press discovers the Conductor");
  // After the Conductor falls, a Confirm press at the gate travels.
  Session t; exploreIn(t,AreaId::PortlandStreet,15);
  t.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].defeated=true;
  placeAtGate(t,6.2f,0.6f);
  t.step(press(),15);
  require(t.world.area==AreaId::Market,"a Confirm press at the unguarded gate travels");
  require(!t.regionalActive(),"the beaten platform stays quiet");
 }
 // --- A gate-zone press never fires a nearby landmark examine ---
 {
  // Totality wall: the north gate moved to (0,-6.1), so (0,-3.0) is now
  // 3.1 from the gate (outside its 1.45-unit trigger) and 1.0 from the
  // wall (inside its radius-2 disc). The gate no longer shadows the
  // wall: the press examines it instead of travelling.
  Session s; exploreIn(s,AreaId::SouthbridgeStreet,15);
  placeAtGate(s,0.f,-3.f);
  s.step(press(),15);
  require(s.world.area==AreaId::SouthbridgeStreet,"a press at the old gate/wall overlap now examines instead of travelling");
  require(s.totalityWall.interactionsThisVisit==1,"the press examined the Totality wall");
  // Union Station: (6.2,-0.6) is inside the Portland east gate (0.67)
  // and the station trigger (1.84). The Conductor guards this gate, so
  // it is defeated in setup; the assertion is about the examine guard,
  // not the guard block.
  Session u; exploreIn(u,AreaId::PortlandStreet,15);
  u.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].defeated=true;
  placeAtGate(u,6.2f,-0.6f);
  u.step(press(),15);
  require(u.world.area==AreaId::Market,"a press at the Portland east gate travels instead of examining");
  require(u.unionStation.interactionsThisVisit==0,"the gate press did not examine Union Station");
  // Control: the same press from the wall itself still examines it.
  Session w; exploreIn(w,AreaId::SouthbridgeStreet,15);
  w.world.walkers[0]={0.f,0.f}; w.step(idle(),15);
  w.world.walkers[0]={0.f,-2.f}; w.world.gateCooldown=0;
  w.step(press(),15);
  require(w.world.area==AreaId::SouthbridgeStreet && w.totalityWall.interactionsThisVisit==1,"standing at the wall itself still examines it");
  // NPC chat is guarded the same way: Silas stands 1.5 from the Market
  // east gate, so a gate press travels instead of talking to him.
  Session n=ready();
  require(n.beginExploration(15),"postfight walking opens");
  n.clock.minuteOfDay=720; // noon: Silas (10:00-16:00) is present
  n.world.walkers[0]={0.f,0.f}; n.step(idle(),15);
  n.world.walkers[0]={6.f,0.f}; n.world.gateCooldown=0;
  const int familiarity=n.npcs.npcs[static_cast<std::size_t>(NpcId::RecipeBroker)].rel.familiarity;
  n.step(press(),15);
  require(n.world.area==AreaId::Canal,"a press at the Market east gate travels instead of chatting");
  require(n.npcs.npcs[static_cast<std::size_t>(NpcId::RecipeBroker)].rel.familiarity==familiarity,"the gate press did not talk to Silas");
 }
 std::cout<<"seamless gate checks="<<checks<<" PASS; gates travel on Confirm, cooldown 15/12, Technocopia and the boss-gate-guard rule unchanged\n";
}

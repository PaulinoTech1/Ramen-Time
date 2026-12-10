// Scooter depth pass 2 (autonomous run 2026-12-09): momentum honesty.
// Audited flows: mount at walking speed, dismount at cruising speed,
// gate travel arrival, disconnect/cancel/absent interruption, per-player
// independence at 12 slots, interior entry, retreat, save/load.
// Gaps pinned here, measured on main b5561e05 before the fix:
//  - mounting at full walking speed dipped to 0.0264/tick, slower than
//    walking, because mount() zeroed the walking velocity;
//  - gate travel kept cruising velocity, so the arrival formation
//    coasted 0.478 units with no input;
//  - a disconnected or cancelling rider kept cruising velocity frozen,
//    then launched 0.096 units on the reconnect tick with no input;
//  - dismounting at cruising speed stopped dead in one tick.
#include <cmath>
#include <iostream>
#include "../gameplay/scooter.h"
#include "../gameplay/world.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static DistrictWorld ridingEast() {
 DistrictWorld w; w.enter(1); w.step(idle(),1);
 auto in=idle(); in[0].dodge=true; w.step(in,1); w.step(idle(),1);
 in=idle(); in[0].x=1; for(int t=0;t<60;t++) w.step(in,1);
 return w;
}
int main() {
 // --- Mounting never makes you slower than walking ---
 {
  DistrictWorld w; w.enter(1); w.step(idle(),1);
  auto in=idle(); in[0].x=1; for(int t=0;t<10;t++) w.step(in,1);
  require(std::abs(w.scooters[0].vx-kWalkSpeedPerTick)<0.001f,"walking east at full walking speed");
  in=idle(); in[0].dodge=true; in[0].x=1; w.step(in,1);
  require(w.scooters[0].riding,"dodge mounts while walking");
  require(w.scooters[0].vx>=kWalkSpeedPerTick,"mount tick is never slower than walking");
  in=idle(); in[0].x=1; for(int t=0;t<60;t++) w.step(in,1);
  require(std::abs(w.scooters[0].vx-kScooterSpeedPerTick)<0.001f,"still reaches cruising speed after a moving mount");
 }
 // --- Dismounting at speed coasts down, never a dead stop, never faster than walking ---
 {
  DistrictWorld w=ridingEast();
  require(std::abs(w.scooters[0].vx-kScooterSpeedPerTick)<0.001f,"cruising before dismount");
  const float px=w.walkers[0].x;
  auto in=idle(); in[0].dodge=true; w.step(in,1);
  require(!w.scooters[0].riding,"dodge dismounts at speed");
  const float first=w.walkers[0].x-px;
  require(first>0.f && first<=kWalkSpeedPerTick+0.001f,"dismount tick coasts at no more than walking speed");
  float prev=w.walkers[0].x;
  for(int t=0;t<60;t++) { w.step(idle(),1); require(w.walkers[0].x-prev<=kWalkSpeedPerTick+0.001f,"post-dismount coast never exceeds walking speed"); prev=w.walkers[0].x; }
  require(w.scooters[0].vx==0.f,"post-dismount coast settles to a stop");
  require(w.walkers[0].x-px<0.6f,"post-dismount coast is short, not a second ride");
 }
 // --- Gate travel: arrival formation stands where it was placed ---
 {
  DistrictWorld w=ridingEast();
  w.walkers[0]={5.5f,0.f}; w.scooters[0].vx=kScooterSpeedPerTick; w.gateCooldown=0;
  require(w.gateSide(0)==1,"rider stands at the east gate");
  require(w.travel(0,1),"gate travel succeeds while riding");
  require(w.scooters[0].riding,"riding survives gate travel, scooter is not lost");
  require(w.scooters[0].vx==0.f && w.scooters[0].vz==0.f,"arrival velocity is parked, not cruising");
  const float px=w.walkers[0].x,pz=w.walkers[0].z;
  for(int t=0;t<30;t++) w.step(idle(),1);
  require(std::abs(w.walkers[0].x-px)<0.001f && std::abs(w.walkers[0].z-pz)<0.001f,"arrival formation does not coast with no input");
 }
 // --- Interruption: disconnect, cancel, and absence clear stale velocity ---
 for(int mode=0;mode<3;mode++) {
  DistrictWorld w=ridingEast();
  auto in=idle();
  unsigned presence=1;
  if(mode==0) in[0].connected=false;
  if(mode==1) in[0].cancel=true;
  if(mode==2) presence=0;
  for(int t=0;t<300;t++) w.step(in,presence);
  require(w.scooters[0].vx==0.f && w.scooters[0].vz==0.f,"interrupted rider holds no stale velocity");
  require(w.scooters[0].riding,"interruption does not lose the scooter");
  const float px=w.walkers[0].x;
  w.step(idle(),1);
  require(std::abs(w.walkers[0].x-px)<0.001f,"reconnect with no input does not launch the rider");
 }
 // --- Reconnect dodge: held through disconnect is not a press ---
 // Depth 5 supersedes the depth 2 pin: a button held across the
 // disconnect/reconnect never produced a fresh press, so it must
 // not toggle the ride (joiner rule). Release, then press, toggles.
 {
  DistrictWorld w=ridingEast();
  auto in=idle(); in[0].connected=false; in[0].dodge=true;
  for(int t=0;t<10;t++) w.step(in,1);
  in=idle(); in[0].dodge=true; w.step(in,1);
  require(w.scooters[0].riding,"dodge held through reconnect does not dismount");
  w.step(idle(),1);
  w.step(in,1);
  require(!w.scooters[0].riding,"fresh dodge press after release dismounts");
 }
 // --- Twelve riders, independent momentum ---
 {
  DistrictWorld w; w.enter(4095); w.step(idle(),4095);
  auto in=idle(); for(auto& i:in) i.dodge=true; w.step(in,4095); w.step(idle(),4095);
  in=idle(); for(auto& i:in) i.x=1; for(int t=0;t<30;t++) w.step(in,4095);
  int riding=0; for(const auto& s:w.scooters) if(s.riding) riding++;
  require(riding==12,"all twelve slots can ride independently");
  in=idle(); in[3].connected=false; for(int t=0;t<5;t++) w.step(in,4095);
  require(w.scooters[3].vx==0.f,"only the disconnected rider is parked");
  require(w.scooters[4].vx>0.f,"neighbouring rider keeps momentum");
 }
 // --- Interior entry and retreat still park every scooter ---
 {
  DistrictWorld w=ridingEast();
  w.area=AreaId::PortlandStreet;
  require(w.enterTechnocopiaLobby(1),"enter Technocopia lobby");
  require(!w.scooters[0].riding && w.scooters[0].vx==0.f,"interior entry parks the scooter");
  require(w.scooters[0].owned,"ownership survives interior entry");
  DistrictWorld r=ridingEast();
  r.area=AreaId::Canal;
  require(r.retreatToMarket(1),"retreat to Market");
  require(!r.scooters[0].riding && r.scooters[0].owned,"retreat parks but never loses the scooter");
 }
 std::cout<<"scooter_depth2 checks="<<checks<<" PASS\n"; return 0;
}

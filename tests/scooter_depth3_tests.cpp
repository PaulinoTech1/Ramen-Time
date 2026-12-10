// Scooter depth pass 3: blocked momentum. A rider held by the party
// tether, pressed against the walk bound, or stopped by the Market
// counter kept full cruise velocity while standing still, then launched
// or drifted a full coast (0.48 units) when the block cleared. Velocity
// must reflect realized displacement: what the world did not let the
// scooter do, the scooter does not keep. Unblocked cruise, tangential
// slide, and diagonal speed are pinned so the bleed cannot overreach.
#include <cmath>
#include <iostream>
#include "../gameplay/scooter.h"
#include "../gameplay/world.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void mount(DistrictWorld& w,unsigned presence,unsigned player) {
 w.step(idle(),presence); // clear the post-enter input hold
 auto in=idle(); in[player].dodge=true; w.step(in,presence);
}
int main() {
 // --- Diagonal input can never exceed cruising speed ---
 {
  Scooter s; require(s.mount(true),"mount for diagonal check");
  for(int t=0;t<180;t++) s.step(1.f,1.f);
  require(s.speed()<=kScooterSpeedPerTick+0.001f,"diagonal step caps at cruising speed");
  require(validScooter(s),"diagonal cruise state is valid");
  Scooter bad; bad.riding=true; bad.vx=kScooterSpeedPerTick; bad.vz=kScooterSpeedPerTick;
  require(!validScooter(bad),"diagonal over-speed state is invalid");
 }
 // --- Unblocked cruise is unchanged by the bleed ---
 {
  DistrictWorld w; w.enter(1); w.walkers[0]={-6.f,0.f};
  mount(w,1,0);
  auto in=idle(); in[0].x=1;
  for(int t=0;t<60;t++) w.step(in,1);
  require(std::abs(w.scooters[0].vx-kScooterSpeedPerTick)<0.001f,"open-ground cruise still reaches full speed");
 }
 // --- Tether-held rider: momentum bleeds, no launch on catch-up ---
 {
  DistrictWorld w; w.enter(15);
  for(int i=1;i<4;i++) w.walkers[static_cast<std::size_t>(i)]={-5.f,0.f};
  w.walkers[0]={-4.f,0.f};
  w.step(idle(),15);
  auto in=idle(); for(int i=1;i<4;i++) in[static_cast<std::size_t>(i)].x=0.31f; in[0].dodge=true; w.step(in,15);
  require(w.scooters[0].riding,"rider mounted for tether check");
  in=idle(); in[0].x=1;
  for(int t=0;t<300;t++) w.step(in,15);
  require(w.tetherHeld[0],"rider is held by the tether");
  require(std::abs(w.scooters[0].vx)<0.03f,"held rider does not keep cruise velocity");
  for(int i=1;i<4;i++) w.walkers[static_cast<std::size_t>(i)]={w.walkers[0].x-1.f,0.f};
  const float x0=w.walkers[0].x;
  in=idle();
  for(int t=0;t<30;t++) w.step(in,15);
  require(std::abs(w.walkers[0].x-x0)<0.1f,"release after catch-up does not drift a full coast");
 }
 // --- Walk bound: pressing the wall bleeds velocity, steering away works ---
 {
  DistrictWorld w; w.enter(1); w.walkers[0]={6.9f,0.f};
  mount(w,1,0);
  auto in=idle(); in[0].x=1;
  for(int t=0;t<60;t++) w.step(in,1);
  require(w.walkers[0].x>=6.99f,"rider reaches the east bound");
  require(std::abs(w.scooters[0].vx)<0.03f,"bound-blocked rider does not keep cruise velocity");
  in=idle(); in[0].z=1;
  const float z0=w.walkers[0].z;
  for(int t=0;t<30;t++) w.step(in,1);
  require(w.walkers[0].z-z0>1.f,"steering away from the bound still travels");
 }
 // --- Market counter: head-on stop bleeds, tangential slide survives ---
 {
  DistrictWorld w; w.enter(1); w.walkers[0]={0.f,-7.f};
  mount(w,1,0);
  auto in=idle(); in[0].z=-1;
  for(int t=0;t<120;t++) w.step(in,1);
  require(std::abs(w.walkers[0].z+8.38f)<0.01f,"rider stops at the counter front");
  require(std::abs(w.scooters[0].vz)<0.03f,"counter-blocked rider does not keep cruise velocity");
  DistrictWorld w2; w2.enter(1); w2.walkers[0]={-2.f,-7.f};
  mount(w2,1,0);
  in=idle(); in[0].x=0.7071f; in[0].z=-0.7071f;
  for(int t=0;t<60;t++) w2.step(in,1);
  require(w2.walkers[0].x>0.f,"diagonal rider slides along the counter");
  require(std::abs(w2.walkers[0].z+8.38f)<0.05f,"slide stays at the counter front");
 }
 std::cout<<"scooter_depth3 checks="<<checks<<" PASS\n"; return 0;
}

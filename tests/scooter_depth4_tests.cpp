// Scooter depth pass 4: the blocks depth 3 missed.
// Depth 3 bled momentum held by the tether, the walk bound, and the
// Market counter. Deep water is the fourth hard block: a rider
// pressing a pond shore kept full cruise velocity while standing
// still (probe on main 4d7a8c3e: vz=-0.12 at the Elm Park shore).
// Also pinned: an unowned scooter refused outdoors must not report
// the indoors refusal (the banner told an outdoor player "Scooters
// stay outside"), and non-finite input or velocity fails closed
// instead of poisoning the walker position with NaN.
#include <cmath>
#include <iostream>
#include <limits>
#include "../gameplay/scooter.h"
#include "../gameplay/world.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void mount(DistrictWorld& w,unsigned presence) {
 w.step(idle(),presence); // clear the post-enter input hold
 auto in=idle(); in[0].dodge=true; w.step(in,presence);
}
int main() {
 // --- Deep water: pressing the shore bleeds cruise velocity ---
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::ElmPark; w.walkers[0]={-3.2f,5.f};
  mount(w,1);
  require(w.scooters[0].riding,"rider mounted for pond check");
  auto in=idle(); in[0].z=-1;
  for(int t=0;t<120;t++) w.step(in,1);
  require(w.walkers[0].z>3.4f,"rider is held at the pond shore, not in deep water");
  require(std::abs(w.scooters[0].vz)<0.03f,"shore-blocked rider does not keep cruise velocity");
  // Steering along the shore still travels; release does not launch north.
  in=idle(); in[0].x=1;
  const float x0=w.walkers[0].x;
  for(int t=0;t<30;t++) w.step(in,1);
  require(w.walkers[0].x-x0>1.f,"steering along the shore still travels");
  const float z0=w.walkers[0].z;
  for(int t=0;t<60;t++) w.step(idle(),1);
  require(std::abs(w.walkers[0].z-z0)<0.15f,"release after the shore does not drift north");
 }
 // --- Footbridge still crosses at cruise (bleed cannot overreach) ---
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::ElmPark; w.walkers[0]={0.f,5.f};
  mount(w,1);
  auto in=idle(); in[0].z=-1;
  for(int t=0;t<90;t++) w.step(in,1);
  require(w.walkers[0].z<0.f,"footbridge crossing reaches the north side");
  require(std::abs(w.scooters[0].vz+kScooterSpeedPerTick)<0.001f,"bridge cruise keeps full speed");
 }
 // --- Refusal reason honesty: unowned outdoors is not an indoors refusal ---
 {
  DistrictWorld w; w.enter(1); w.scooters[0].owned=false;
  w.step(idle(),1);
  auto in=idle(); in[0].dodge=true; w.step(in,1);
  require(!w.scooters[0].riding,"unowned scooter does not mount");
  require(!w.mountRefusedIndoors,"outdoor refusal does not claim scooters stay outside");
  DistrictWorld t; t.enter(1); t.area=AreaId::PortlandStreet;
  require(t.enterTechnocopiaLobby(1),"enter Technocopia lobby for refusal check");
  t.step(idle(),1);
  in=idle(); in[0].dodge=true; t.step(in,1);
  require(!t.scooters[0].riding,"indoor mount is refused");
  require(t.mountRefusedIndoors,"indoor refusal still reports indoors");
 }
 // --- Non-finite input and velocity fail closed ---
 {
  const float nan=std::numeric_limits<float>::quiet_NaN();
  const float inf=std::numeric_limits<float>::infinity();
  Scooter s; require(s.mount(true),"mount for non-finite check");
  s.step(nan,inf);
  require(std::isfinite(s.vx) && std::isfinite(s.vz),"non-finite input cannot poison velocity");
  require(validScooter(s),"state stays valid after non-finite input");
  Scooter bad; bad.vx=nan; bad.vz=inf;
  require(bad.mount(true),"mount with corrupt velocity still mounts");
  require(bad.vx==0.f && bad.vz==0.f,"mount zeroes non-finite velocity");
  Scooter walk; walk.step(nan,nan);
  require(walk.vx==0.f && walk.vz==0.f,"walking non-finite input stands still");
 }
 std::cout<<"scooter_depth4 checks="<<checks<<" PASS\n"; return 0;
}

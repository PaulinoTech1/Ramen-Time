// Scooter depth pass 5: joiner edges, corrupt velocity, refusal honesty.
// Depth 4 closed the hard blocks and non-finite input. Remaining gaps:
// a slot joining or reconnecting while holding Dodge mounted (or
// dismounted) on its first tick without a fresh press; corrupt
// velocity already in the state (NaN, overspeed) propagated through
// step into the walker; takeElevator parked every scooter before
// refusing outdoors; an unowned mount refusal outdoors was silent;
// the objective pointer spoke indoors and claimed "here" for a
// non-finite rider position.
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include "../gameplay/scooter.h"
#include "../gameplay/world.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
int main() {
 // --- Joiner holding Dodge must release before mounting ---
 {
  DistrictWorld w; w.enter(1);
  w.step(idle(),0); // slot absent
  auto in=idle(); in[0].dodge=true;
  w.step(in,1); // joins already holding Dodge
  require(!w.scooters[0].riding,"joiner holding Dodge does not mount on first tick");
  w.step(in,1);
  require(!w.scooters[0].riding,"held Dodge never mounts without a fresh press");
  w.step(idle(),1); // release
  w.step(in,1); // fresh press
  require(w.scooters[0].riding,"fresh Dodge press after release mounts");
 }
 // --- Reconnect holding Dodge must not dismount a rider ---
 {
  DistrictWorld w; w.enter(1);
  w.step(idle(),1);
  auto in=idle(); in[0].dodge=true; w.step(in,1);
  require(w.scooters[0].riding,"rider mounted for reconnect check");
  w.step(idle(),0); // disconnect; riding kept, momentum parked
  require(w.scooters[0].riding,"disconnect keeps the ride");
  w.step(in,1); // reconnect already holding Dodge
  require(w.scooters[0].riding,"reconnect holding Dodge does not dismount");
  w.step(idle(),1);
  w.step(in,1);
  require(!w.scooters[0].riding,"fresh Dodge press after release dismounts");
 }
 // --- Corrupt velocity in state fails closed in step ---
 {
  const float nan=std::numeric_limits<float>::quiet_NaN();
  Scooter s; s.riding=true; s.vx=nan; s.vz=nan;
  s.step(0.f,0.f);
  require(std::isfinite(s.vx) && std::isfinite(s.vz),"NaN velocity does not survive step");
  require(validScooter(s),"state valid after NaN velocity step");
  Scooter fast; fast.riding=true; fast.vx=10.f;
  fast.step(0.f,0.f);
  require(fast.speed()<=kScooterSpeedPerTick+0.001f,"overspeed velocity caps at cruise in step");
  Scooter coast; coast.coast=true; coast.vx=10.f;
  coast.step(0.f,0.f);
  require(coast.speed()<=kWalkSpeedPerTick+0.001f,"overspeed coast caps at walking speed");
  DistrictWorld w; w.enter(1); w.walkers[0]={0.f,0.f};
  w.scooters[0].riding=true; w.scooters[0].vx=nan;
  w.step(idle(),1);
  require(std::isfinite(w.walkers[0].x) && std::isfinite(w.walkers[0].z),"NaN velocity cannot poison the walker");
  require(validWorld(w),"world valid after NaN velocity tick");
 }
 // --- Huge finite input keeps its direction, capped ---
 {
  Scooter s; require(s.mount(true),"mount for huge input check");
  for(int t=0;t<180;t++) s.step(1e30f,0.f);
  require(s.vx>kScooterSpeedPerTick-0.01f,"huge input still drives at cruise, not zero");
  require(s.speed()<=kScooterSpeedPerTick+0.001f,"huge input never exceeds cruise");
 }
 // --- Elevator refusal mutates nothing ---
 {
  DistrictWorld w; w.enter(1);
  w.scooters[0].riding=true; w.scooters[0].vx=0.1f;
  require(!w.takeElevator(1),"elevator refuses outdoors");
  require(w.scooters[0].riding && w.scooters[0].vx==0.1f,"refused elevator leaves riders riding");
  require(w.area==AreaId::Market,"refused elevator leaves the area alone");
 }
 // --- Unowned refusal outdoors is reported, not silent ---
 {
  DistrictWorld w; w.enter(1); w.scooters[0].owned=false;
  w.step(idle(),1);
  auto in=idle(); in[0].dodge=true; w.step(in,1);
  require(!w.scooters[0].riding,"unowned scooter does not mount");
  require(!w.mountRefusedIndoors,"outdoor refusal does not claim indoors");
  require(w.mountRefusedUnowned,"outdoor unowned refusal is reported");
  w.step(idle(),1);
  require(!w.mountRefusedUnowned,"unowned refusal flag clears next tick");
 }
 // --- Validity: unreachable coast states are invalid ---
 {
  Scooter s; s.owned=false; s.coast=true; s.vx=kWalkSpeedPerTick;
  require(!validScooter(s),"unowned coast is not a reachable state");
  Scooter z; z.coast=true;
  require(!validScooter(z),"zero-velocity coast is not a reachable state");
  Scooter ok; ok.coast=true; ok.vx=kWalkSpeedPerTick;
  require(validScooter(ok),"owned moving coast stays valid");
 }
 // --- Pointer: silent indoors, no "here" claim for corrupt rider ---
 {
  auto storage=std::make_unique<Session>(); Session& s=*storage;
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.world.enter(1);
  s.world.scooters[0].riding=true;
  require(!s.scooterObjectiveLine(1).empty(),"pointer speaks outdoors while riding");
  s.world.area=AreaId::TechnocopiaLobby;
  require(s.scooterObjectiveLine(1).empty(),"pointer silent indoors");
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=std::numeric_limits<float>::quiet_NaN();
  require(s.scooterObjectiveLine(1).empty(),"pointer makes no claim for a corrupt rider position");
 }
 std::cout<<"scooter_depth5 checks="<<checks<<" PASS\n"; return 0;
}

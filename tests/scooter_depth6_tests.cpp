// Scooter depth pass 6: corrupt riding state fails closed.
// Depth 5 closed joiner edges, corrupt velocity, refusal honesty,
// and the pointer indoors. Remaining gaps: mounting refused indoors
// and unowned, but a state already saying riding indoors, riding
// unowned, or coasting indoors moved at scooter/coast speed anyway
// (absent slots included); dismounting a corrupt unowned ride minted
// an unowned coast; riding+coast persisted through step; the
// objective pointer spoke for an unowned ride and while not
// exploring; a coast faster than walking read as valid though
// dismount caps coast at walking speed.
#include <cmath>
#include <iostream>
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
 // --- Corrupt indoor riding parks; the player walks, never rides ---
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::PortlandStreet;
  require(w.enterTechnocopiaLobby(1),"lobby entry for indoor riding check");
  w.walkers[0]={0.f,0.f};
  w.scooters[0].riding=true; w.scooters[0].vx=kScooterSpeedPerTick;
  auto in=idle(); in[0].x=1.f;
  for(int t=0;t<60;t++) w.step(in,1);
  require(!w.scooters[0].riding,"corrupt indoor riding parks on the first tick");
  require(w.walkers[0].x<=60.f*kWalkSpeedPerTick+0.001f,"indoor movement never exceeds walking speed");
  require(validWorld(w),"world valid after indoor riding repair");
  // Dodge indoors still refuses with the indoor reason, not silence.
  w.scooters[0].riding=true;
  auto dodge=idle(); dodge[0].dodge=true;
  w.step(idle(),1); // release latch
  w.step(dodge,1);
  require(!w.scooters[0].riding,"Dodge indoors does not mount");
  require(w.mountRefusedIndoors,"indoor refusal still explains itself");
 }
 // --- Corrupt indoor coast does not drift ---
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::PortlandStreet;
  require(w.enterTechnocopiaLobby(1),"lobby entry for indoor coast check");
  w.walkers[0]={0.f,0.f};
  w.scooters[0].coast=true; w.scooters[0].vx=kWalkSpeedPerTick;
  require(!validWorld(w),"indoor coast is not a reachable state");
  w.step(idle(),1);
  require(w.walkers[0].x==0.f,"indoor coast does not move the walker");
  require(!w.scooters[0].coast && validWorld(w),"indoor coast parks and the world is valid");
 }
 // --- Unowned riding/coast never moves anyone ---
 {
  Scooter s; s.owned=false; s.riding=true;
  for(int t=0;t<60;t++) s.step(1.f,0.f);
  require(!s.riding,"unowned riding clears in step");
  require(s.speed()<=kWalkSpeedPerTick+0.001f,"unowned step never exceeds walking speed");
  Scooter c; c.owned=false; c.coast=true; c.vx=kWalkSpeedPerTick;
  c.step(0.f,0.f);
  require(!c.coast && c.vx==0.f,"unowned coast does not drift");
  Scooter d; d.owned=false; d.riding=true; d.vx=kScooterSpeedPerTick;
  require(d.dismount(),"dismounting a corrupt unowned ride still dismounts");
  require(!d.coast && validScooter(d),"unowned dismount mints no coast and stays valid");
 }
 // --- Riding+coast normalizes; absent corrupt slots repair too ---
 {
  Scooter s; s.riding=true; s.coast=true; s.vx=0.1f;
  s.step(0.f,0.f);
  require(s.riding && !s.coast && validScooter(s),"riding+coast normalizes to riding");
  DistrictWorld w; w.enter(1);
  w.scooters[5].owned=false; w.scooters[5].riding=true; // absent slot
  w.scooters[6].riding=true; w.scooters[6].coast=true;
  w.step(idle(),1);
  require(!w.scooters[5].riding,"absent unowned ride repairs in world step");
  require(w.scooters[6].riding && !w.scooters[6].coast,"absent riding+coast normalizes in world step");
  require(validWorld(w),"world valid after absent-slot repair");
 }
 // --- Gate crossing drops a corrupt unowned ride, keeps a real one ---
 {
  DistrictWorld w; w.exploring=true; w.area=AreaId::Market; w.visited=4095; w.gateCooldown=0;
  const auto& def=kAreas[static_cast<std::size_t>(AreaId::Market)];
  w.walkers[0]={def.eastGateX,0.f};
  w.scooters[0].owned=false; w.scooters[0].riding=true;
  w.scooters[1].riding=true;
  require(w.travel(0,1),"gate crossing for unowned ride check");
  require(!w.scooters[0].riding,"unowned ride does not survive the crossing");
  require(w.scooters[1].riding,"owned ride still survives the crossing");
 }
 // --- Pointer: silent for unowned ride and while not exploring ---
 {
  auto storage=std::make_unique<Session>(); Session& s=*storage;
  s.world.enter(1);
  s.world.scooters[0].riding=true;
  require(!s.scooterObjectiveLine(1).empty(),"pointer speaks for a real outdoor ride");
  s.world.scooters[0].owned=false;
  require(s.scooterObjectiveLine(1).empty(),"pointer silent for an unowned ride");
  s.world.scooters[0].owned=true; s.world.exploring=false;
  require(s.scooterObjectiveLine(1).empty(),"pointer silent while not exploring");
 }
 // --- Validity: coast is capped at walking speed ---
 {
  Scooter fast; fast.coast=true; fast.vx=kScooterSpeedPerTick;
  require(!validScooter(fast),"coast faster than walking is not reachable");
  Scooter ok; ok.coast=true; ok.vx=kWalkSpeedPerTick;
  require(validScooter(ok),"coast at walking speed stays valid");
 }
 // --- Legit mount/dismount/coast unchanged ---
 {
  Scooter s;
  require(s.mount(true),"legit mount still mounts");
  for(int t=0;t<180;t++) s.step(1.f,0.f);
  require(s.speed()>kScooterSpeedPerTick-0.01f,"legit ride still reaches cruise");
  require(s.dismount() && s.coast,"legit dismount still coasts");
  require(s.speed()<=kWalkSpeedPerTick+0.001f,"legit coast still capped at walking speed");
  for(int t=0;t<180;t++) s.step(0.f,0.f);
  require(!s.coast && s.speed()==0.f,"legit coast still settles to a stop");
  require(validScooter(s),"legit state valid throughout");
 }
 std::cout<<"scooter_depth6 checks="<<checks<<" PASS\n"; return 0;
}

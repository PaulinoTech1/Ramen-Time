// Scooters (Living Worcester): no cars in Ramen Time, ever. Scooters travel
// at approximately twice walking speed, with acceleration/deceleration
// (momentum) and a wider turning feel. Mount/dismount on the dodge button,
// per player, outdoors only; entering Technocopia or the counter
// auto-dismounts. Ownership persists in RTWORLD 3; riding is transient.
#include <iostream>
#include <string>
#include "../gameplay/scooter.h"
#include "../gameplay/world.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
int main() {
 // --- Speeds: walking 3.6 u/s, scooter 7.2 u/s, ratio 2.0 ---
 require(kWalkSpeedPerTick==0.06f,"walking is 0.06 units per tick");
 require(kScooterSpeedPerTick==0.12f,"scooter cruising is 0.12 units per tick");
 require(kScooterSpeedPerTick/kWalkSpeedPerTick==2.0f,"scooter speed is exactly twice walking speed");
 // --- Scooter unit: mount, accelerate, coast, dismount ---
 {
  Scooter s;
  require(s.owned && !s.riding,"a scooter is owned from the opening and starts parked");
  require(s.mount(true),"mounting outdoors succeeds");
  require(s.riding && s.speedPerTick()==kScooterSpeedPerTick,"riding reports scooter speed");
  require(!s.mount(true),"mounting while already riding is refused");
  // Acceleration: the scooter does not reach full speed instantly.
  s.step(1.f,0.f);
  require(s.vx>0 && s.vx<kScooterSpeedPerTick,"the scooter accelerates toward full speed");
  float prev=s.vx;
  for(int i=0;i<60;i++) s.step(1.f,0.f);
  require(s.vx>prev && std::abs(s.vx-kScooterSpeedPerTick)<0.001f,"the scooter reaches cruising speed");
  require(std::abs(s.speed()-kScooterSpeedPerTick)<0.001f,"cruising speed is 7.2 units/sec");
  // Coasting: releasing the input decelerates, it does not stop instantly.
  s.step(0.f,0.f);
  require(s.vx>0 && s.vx<kScooterSpeedPerTick,"releasing the input coasts down");
  for(int i=0;i<120;i++) s.step(0.f,0.f);
  require(s.vx==0.f,"the scooter eventually stops");
  // Dismount.
  require(s.dismount(),"dismount succeeds");
  require(!s.riding && s.vx==0 && s.vz==0,"dismount clears riding and velocity");
  require(!s.dismount(),"dismounting while parked is refused");
  // Cannot mount indoors.
  require(!s.mount(false),"mounting indoors is refused");
  require(validScooter(s),"the scooter state is valid");
  Scooter bad; bad.vx=1.f;
  require(!validScooter(bad),"an over-speed scooter is invalid");
 }
 // --- DistrictWorld: mount/dismount on dodge, 2x travel, auto-dismount ---
 {
  DistrictWorld w; w.enter(15);
  for(int i=1;i<4;i++) w.walkers[static_cast<std::size_t>(i)].z=5.f; // clear slot 0's lane: these pins measure pure walk/ride speed, and walker separation legitimately nudges a walker who reaches a teammate
  auto in=idle();
  // Walk east for 60 ticks: 3.6 units.
  in[0].x=1;
  const float sx=w.walkers[0].x;
  for(int t=0;t<60;t++) w.step(in,15);
  require(std::abs(w.walkers[0].x-sx-3.6f)<0.01f,"walking covers 3.6 units in 60 ticks");
  // Mount the scooter (dodge edge) and ride east: ~7.2 units once at speed.
  in=idle(); in[0].dodge=true; w.step(in,15);
  require(w.scooters[0].riding,"dodge mounts the scooter");
  in=idle(); in[0].dodge=true; w.step(in,15);
  require(w.scooters[0].riding,"holding dodge does not toggle the scooter off");
  in=idle(); in[0].x=1;
  w.walkers[0].x=0.f; // Start the speed check with room to reach cruising speed before the boundary.
  const float rx=w.walkers[0].x;
  for(int t=0;t<60;t++) w.step(in,15);
  const float rode=w.walkers[0].x-rx;
  require(rode>6.0f && rode<7.1f,"riding covers about twice the walking distance in 60 ticks (acceleration ramp included)");
  // Dismount on dodge.
  in=idle(); in[0].dodge=true; w.step(in,15);
  require(!w.scooters[0].riding,"dodge dismounts the scooter");
  // Per-player independence: player 1 rides while player 0 walks.
  in=idle(); in[1].dodge=true; w.step(in,15);
  require(w.scooters[1].riding && !w.scooters[0].riding,"each player mounts independently");
  // Entering Technocopia auto-dismounts.
  w.area=AreaId::PortlandStreet;
  require(w.enterTechnocopiaLobby(15),"enter the Technocopia lobby");
  require(!w.scooters[1].riding,"entering Technocopia dismounts the scooter");
  require(w.scooters[1].owned,"ownership survives leaving a district");
  // Cannot mount inside.
  in=idle(); in[1].dodge=true; w.step(in,15);
  require(!w.scooters[1].riding,"cannot mount inside Technocopia");
  // Exiting re-enables mounting.
  require(w.exitTechnocopia(15),"exit Technocopia to Portland Street");
  w.step(idle(),15); // release the dodge button so the next press is an edge
  in=idle(); in[1].dodge=true; w.step(in,15);
  require(w.scooters[1].riding,"mounting works again outdoors");
  // Returning to the counter dismounts.
  w.returnMarket();
  require(!w.scooters[1].riding && !w.exploring,"returning to the counter dismounts");
 }
 // --- RTWORLD 6: scooter ownership persists, riding does not ---
 {
  DistrictWorld w; w.enter(15);
  w.step(idle(),15); // clear the post-enter input hold so the press is an edge
  auto in=idle(); in[0].dodge=true; w.step(in,15);
  require(w.scooters[0].riding,"riding before save");
  const auto saved=saveWorld(w);
  require(saved.rfind("RTWORLD 7 ",0)==0,"the world record is version 7");
  DistrictWorld restored;
  require(loadWorld(saved,restored) && saveWorld(restored)==saved,"RTWORLD 6 roundtrip is exact");
  require(restored.scooters[0].owned && !restored.scooters[0].riding,"ownership persists, riding resets on load");
  require(validWorld(restored),"the restored world with scooters is valid");
  // A v2 record (no scooter flags) migrates with scooters owned.
  const auto payload="1 0 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0";
  const auto v2="RTWORLD 2 "+std::to_string(mealHash(payload))+"\n"+payload;
  DistrictWorld migrated;
  require(loadWorld(v2,migrated),"a v2 world record still loads");
  require(migrated.scooters[0].owned && migrated.scooters[1].owned,"migrated saves own scooters");
  // A world claiming to ride inside Technocopia is invalid.
  DistrictWorld bad; bad.enter(15); bad.area=AreaId::TechnocopiaLobby; bad.scooters[0].riding=true;
  require(!validWorld(bad),"riding inside Technocopia is an invalid world state");
 }
 // --- worldText mentions the scooter and the no-cars rule ---
 {
  DistrictWorld w; w.enter(15);
  const auto text=worldText(w,15);
  require(text.find("scooter")!=std::string::npos,"the world text mentions scooters");
  require(text.find("no cars")!=std::string::npos,"the world text states the no-cars rule");
 }
 std::cout<<"scooter checks="<<checks<<" PASS\n"; return 0;
}

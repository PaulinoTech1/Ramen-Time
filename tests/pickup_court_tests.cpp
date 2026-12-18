// Teddy's Pickup (lived-in Worcester, 2026-12-14): a footwork drill on
// the Canal court, 5 to 10 PM. Pinned here: the table and the call
// sequence, placement against the LIVE guide and Confirm routing (bosses
// alive and defeated, dry and rain), the drill through real presses and
// real ticks (a caught pass, a wrong ring, a run-out window), a win
// paying Chicken Fat Oil to present players who lack it (once, absent
// players untouched), a loss paying nothing, scooters refused, leaving
// the district ending the drill, and the closed card.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.setCompleteGameMode(true);
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void press(Session& s,unsigned player,unsigned presence) { auto go=idle(); go[player].interact=true; s.step(go,presence); }
static void releaseTick(Session& s,unsigned presence) { s.step(idle(),presence); }
static void place(Session& s,unsigned p,float x,float z) { s.world.walkers[p]={x,z}; }
static void tap(Session& s,unsigned p,unsigned presence) { press(s,p,presence); releaseTick(s,presence); }
static int chickenFat() { return ingredientIndex("chicken_fat_oil"); }
static bool owns(const PlayerLoadout& l,int i) { return (l.ownedIngredients&(1u<<static_cast<unsigned>(i)))!=0; }
static void startDrill(Session& s,unsigned presence) {
 place(s,0,kPickupTeddyX,kPickupTeddyZ); releaseTick(s,presence); releaseTick(s,presence);
 tap(s,0,presence);
}
// Teleport to a ring and press (teleporting stands in for running; the
// window reachability is pinned separately against the walk speed).
static void takeAt(Session& s,int spot,unsigned presence) {
 const auto& r=kPickupSpots[static_cast<std::size_t>(spot)];
 place(s,0,r.x,r.z);
 tap(s,0,presence);
}
int main() {
 // --- The table. ---
 require(validPickupCourt(),"the court table is valid (no repeated call, windows in range, the reward exists)");
 float far2=0.f;
 for(const auto& a:kPickupSpots) for(const auto& b:kPickupSpots) far2=std::max(far2,(a.x-b.x)*(a.x-b.x)+(a.z-b.z)*(a.z-b.z));
 const float walkTicks=(std::sqrt(far2)-std::sqrt(kPickupSpotReach2))/kWalkSpeedPerTick;
 require(walkTicks+30.f<static_cast<float>(pickupWindowTicks(kPickupCalls-1)),"even the last, shortest window covers the farthest run plus half a second to react");
 require(walkTicks>static_cast<float>(pickupWindowTicks(kPickupCalls-1))*0.4f,"the farthest run takes a real share of the window (it is a drill, not a stroll)");
 for(const auto& a:kPickupSpots) for(const auto& b:kPickupSpots) if(&a!=&b) require((a.x-b.x)*(a.x-b.x)+(a.z-b.z)*(a.z-b.z)>4.f*kPickupSpotReach2,"rings do not overlap");
 require(!pickupOpen(16) && pickupOpen(17) && pickupOpen(21) && !pickupOpen(22),"Teddy is out 5 to 10 PM");
 const std::string all=std::string(kPickupClosedText)+kPickupStartText+kPickupTeddyLines[0]+kPickupTeddyLines[1]+kPickupTeddyLines[2];
 require(all.find("Cousy")==std::string::npos && all.find("Bob ")==std::string::npos,"the living player is not named");
 // Clear of every other press or drop spot in the Canal (the live
 // routing checks below only see what is active in that state).
 const auto clearOf=[](float x,float z,float ox,float oz,float r2,const std::string& what) {
  const float dx=x-ox,dz=z-oz; require(dx*dx+dz*dz>r2,what);
 };
 for(const auto& t:kRecipeTraces) if(t.area==AreaId::Canal) {
  clearOf(kPickupTeddyX,kPickupTeddyZ,t.x,t.z,kRecipeTraceRadius2+kPickupTeddyReach2,"Teddy stands clear of a recipe trace: "+std::string(t.name));
  for(const auto& r:kPickupSpots) clearOf(r.x,r.z,t.x,t.z,kRecipeTraceRadius2+kPickupSpotReach2,"a ring stands clear of a recipe trace: "+std::string(r.name));
 }
 for(const auto& v:kPantryVendors) if(v.area==AreaId::Canal) {
  clearOf(kPickupTeddyX,kPickupTeddyZ,v.x,v.z,kPantryTalkRadius2+kPickupTeddyReach2,"Teddy stands clear of a pantry cart");
  for(const auto& r:kPickupSpots) clearOf(r.x,r.z,v.x,v.z,kPantryTalkRadius2+kPickupSpotReach2,"a ring stands clear of a pantry cart");
 }
 for(const auto& st:kStormDistrictSpots) if(st.area==AreaId::Canal) for(const auto& r:kPickupSpots) clearOf(r.x,r.z,st.x,st.z,kStormDropRadius*kStormDropRadius,"a ring stands clear of the storm drop");
 // --- Placement against the live routing. ---
 for(int variant=0;variant<4;variant++) {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal,1);
  if(variant&1) for(auto& b:s.bossProgress.bosses) b.defeated=true;
  if(variant&2) { s.weather.phase=WeatherPhase::Rain; s.weather.phaseTicks=0; }
  s.clock.minuteOfDay=19*60;
  place(s,0,kPickupTeddyX,kPickupTeddyZ); releaseTick(s,1); releaseTick(s,1);
  require(std::fabs(s.world.walkers[0].x-kPickupTeddyX)<0.05f && std::fabs(s.world.walkers[0].z-kPickupTeddyZ)<0.05f,"Teddy's spot is open floor");
  require(!s.world.nearGate(0),"Teddy's spot is clear of the gates");
  require(s.explorationGuideText(1).find("Press Confirm to run Teddy's pickup drill.")!=std::string::npos,"the guide prompts the drill: variant "+std::to_string(variant));
  tap(s,0,1);
  require(s.pickup.active && s.ambientText.find(kPickupStartText)==0,"a press at Teddy starts the drill (nothing claims it first): variant "+std::to_string(variant)+" got: "+s.ambientText);
  for(int r=0;r<kPickupSpotCount;r++) {
   const auto& ring=kPickupSpots[static_cast<std::size_t>(r)];
   place(s,0,ring.x,ring.z); releaseTick(s,1);
   require(std::fabs(s.world.walkers[0].x-ring.x)<0.05f && std::fabs(s.world.walkers[0].z-ring.z)<0.05f,"a ring is open floor: "+std::string(ring.name));
   require(!s.world.nearGate(0),"a ring is clear of the gates: "+std::string(ring.name));
   require(s.explorationGuideText(1).find(std::string("take the pass at ")+ring.name)!=std::string::npos,"the guide prompts the ring while Teddy calls: "+std::string(ring.name));
   for(const auto& c:kPropColliders) if(c.area==AreaId::Canal) { const float dx=ring.x-c.x,dz=ring.z-c.z; require(dx*dx+dz*dz>(c.r+0.6f)*(c.r+0.6f),"a ring stands clear of prop colliders: "+std::string(ring.name)); }
  }
 }
 // --- A full drill won through real presses and ticks; two players present, one absent. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal,3);
  s.clock.minuteOfDay=18*60;
  for(auto& l:s.loadouts) l.ownedIngredients&=~(1u<<static_cast<unsigned>(chickenFat()));
  place(s,1,0.f,4.f);
  startDrill(s,3);
  require(s.pickup.active && s.pickup.call==0,"the drill starts on the first call");
  require(s.explorationGoal().find("Next: Teddy calls ")==0,"the drill owns the goal line");
  // First call: a wrong ring is a miss.
  const int t0=s.pickup.target();
  takeAt(s,(t0+1)%kPickupSpotCount,3);
  require(s.pickup.call==1 && s.pickup.caught==0 && s.ambientText.find("Missed. TEDDY: ")==0,"a wrong ring misses and the next call comes");
  // Second call: let the window run out.
  place(s,0,kPickupTeddyX,kPickupTeddyZ);
  const int window=s.pickup.ticksLeft;
  for(int k=0;k<window+2 && s.pickup.call==1;k++) releaseTick(s,3);
  require(s.pickup.call==2 && s.pickup.caught==0,"a run-out window is a miss");
  // The rest: catch every pass (6 of 8 wins).
  while(s.pickup.active) { const int t=s.pickup.target(); takeAt(s,t,3); }
  require(s.pickup.caught==6 && s.pickup.won(),"six caught of eight wins");
  require(s.ambientText.find("TEDDY: 6 of 8. That's footwork.")==0,"the win is called");
  require(owns(s.loadouts[0],chickenFat()) && owns(s.loadouts[1],chickenFat()),"present players get Teddy's footwork");
  require(!owns(s.loadouts[2],chickenFat()),"an absent player does not");
  require(s.ambientText.find("Chicken Fat Oil")!=std::string::npos,"the pay is named");
  require(s.arena.build[0].dodgeCooldownPercent<100,"the build is refreshed with the dodge cut");
  // A second win pays nothing new.
  startDrill(s,3);
  while(s.pickup.active) { const int t=s.pickup.target(); takeAt(s,t,3); }
  require(s.pickup.won() && s.ambientText.find("Chicken Fat Oil")==std::string::npos,"a second win pays nothing new");
 }
 // --- The drill prompt names the pay while a present player lacks it. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal,1);
  s.clock.minuteOfDay=19*60;
  for(auto& l:s.loadouts) l.ownedIngredients&=~(1u<<static_cast<unsigned>(chickenFat()));
  place(s,0,kPickupTeddyX,kPickupTeddyZ); releaseTick(s,1); releaseTick(s,1);
  const std::string note="Press Confirm to run Teddy's pickup drill. Catch 6 of 8 passes for Chicken Fat Oil (-10% dodge cooldown) in the Bowl Builder.";
  require(s.explorationGuideText(1).find(note)!=std::string::npos,"the drill prompt names the pay before the press:\n"+s.explorationGuideText(1));
  grantIngredient(s.loadouts[0],"chicken_fat_oil");
  auto g=s.explorationGuideText(1);
  require(g.find("Press Confirm to run Teddy's pickup drill.")!=std::string::npos && g.find("Catch 6 of 8")==std::string::npos,"once owned, the prompt promises nothing:\n"+g);
  g=s.explorationGuideText(3);
  require(g.find("Catch 6 of 8 passes for Chicken Fat Oil")!=std::string::npos,"a present player who lacks it restores the note:\n"+g);
  s.clock.minuteOfDay=10*60; releaseTick(s,1);
  g=s.explorationGuideText(3);
  require(g.find("read the card on the ball rack")!=std::string::npos && g.find("Catch 6 of 8")==std::string::npos,"out of hours the card promises nothing:\n"+g);
 }
 // --- A loss pays nothing. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal,1);
  s.clock.minuteOfDay=20*60;
  s.loadouts[0].ownedIngredients&=~(1u<<static_cast<unsigned>(chickenFat()));
  startDrill(s,1);
  int n=0;
  while(s.pickup.active) { const int t=s.pickup.target(); takeAt(s,n<5?t:(t+1)%kPickupSpotCount,1); n++; }
  require(!s.pickup.won() && s.pickup.caught==5,"five of eight loses");
  require(s.ambientText.find("Hands were there, feet weren't")!=std::string::npos && !owns(s.loadouts[0],chickenFat()),"a loss pays nothing");
 }
 // --- Scooters, leaving, closed. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal,1);
  s.clock.minuteOfDay=19*60;
  s.world.scooters[0].riding=true;
  startDrill(s,1);
  require(!s.pickup.active && s.ambientText.find("Park the scooters")!=std::string::npos,"Teddy won't start with a scooter on the court");
  s.world.scooters[0].riding=false;
  startDrill(s,1);
  require(s.pickup.active,"on foot, the drill starts");
  s.world.area=AreaId::KelleySquare; releaseTick(s,1);
  require(!s.pickup.active,"leaving the Canal ends the drill");
  s.world.area=AreaId::Canal;
  s.clock.minuteOfDay=10*60;
  place(s,0,kPickupTeddyX,kPickupTeddyZ); releaseTick(s,1);
  require(s.explorationGuideText(1).find("read the card on the ball rack")!=std::string::npos,"out of hours the guide offers the card");
  tap(s,0,1);
  require(s.ambientText==kPickupClosedText && !s.pickup.active,"the card says when Teddy is out");
  place(s,0,kPickupSpots[0].x,kPickupSpots[0].z); releaseTick(s,1);
  require(s.explorationGuideText(1).find("take the pass")==std::string::npos,"no ring prompts without a drill");
 }
 std::cout<<"pickup_court: "<<checks<<" checks passed\n";
 return 0;
}

// Player tether (seamless world, Stream 3; merged onto current main with
// the count-scaled radius rule, decision M-TETHER in docs/seamless-merge.md).
// The clamp is wired in DistrictWorld::step(): after movement, before the
// travel check. The settle scenarios use gate-free arrangements (the
// diagonal arrangement of verification probe 3, or a shifted centroid),
// so an accidental Confirm at a gate cannot fire mid-settle. The two
// grouped-crossing blocks below expire the enter cooldown, then press
// Confirm to travel.
#include "gameplay/world.h"
#include "gameplay/arena.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"tether assertion failed: "<<message<<"\n"; std::exit(1); } }
bool near(float a,float b,float eps=0.001f) { return std::abs(a-b)<=eps; }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
// Participation (traversability fix 2026-12-05): only players who
// have given input anchor the tether. One input tick from every
// present slot makes the whole party anchoring participants.
void participate(ramen::DistrictWorld& w,unsigned presence) { auto in=idle(); for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) in[i].x=1.f; w.step(in,presence); }
// Three players parked at (-4,0), (-4,0), (-3,0) and one at (7,0): the
// centroid is (-1,0), so the lone player sits exactly on the 8.0 circle.
ramen::DistrictWorld onCircle() {
 ramen::DistrictWorld w; w.enter(15);
 participate(w,15);
 w.walkers[0]={7.f,0.f}; w.walkers[1]={-4.f,0.f}; w.walkers[2]={-4.f,0.f}; w.walkers[3]={-3.f,0.f};
 return w;
}
void settle(ramen::DistrictWorld& w,int ticks,unsigned presence) { for(int t=0;t<ticks;t++) w.step(idle(),presence); }
}
int main() {
 using namespace ramen;
 require(kPlayerTetherRadius==8.0f,"tether radius base is 8.0 world units");
 // The count-scaled radius rule (M-TETHER, amended 2026-12-07 for the
 // 8.0 radius): 8.0 for 4 or fewer, then 10*(n-1)/n, so the
 // lone-runner stall point stays at x=5.0 at every size above four.
 {
  require(tetherRadiusForCount(0)==8.0f && tetherRadiusForCount(1)==8.0f && tetherRadiusForCount(2)==8.0f && tetherRadiusForCount(3)==8.0f && tetherRadiusForCount(4)==8.0f,"radius is the 8.0 base for parties of 4 or fewer");
  require(near(tetherRadiusForCount(5),8.0f) && near(tetherRadiusForCount(6),8.333333f) && near(tetherRadiusForCount(8),8.75f) && near(tetherRadiusForCount(12),9.166667f),"radius is 10*(n-1)/n for parties of 5-12");
 }
 // The centroid helper is the anchor: mean of the present players only.
 {
  DistrictWorld w; w.enter(15);
  w.walkers[0]={7.f,0.f}; w.walkers[1]={7.f,0.f}; w.walkers[2]={-7.f,0.f}; w.walkers[3]={7.f,0.f};
  float cx=99.f,cz=99.f;
  require(tetherCentroid(w.walkers,15,cx,cz) && near(cx,3.5f) && near(cz,0.f),"centroid is the mean of all four present players");
  require(tetherCentroid(w.walkers,5,cx,cz) && near(cx,0.f) && near(cz,0.f),"presence mask 0101 anchors on players 0 and 2 only");
  require(!tetherCentroid(w.walkers,0,cx,cz),"no present player means no centroid");
  require(near(tetherDistance(w.walkers,15,0),3.5f) && tetherDistance(w.walkers,14,0)==-1.f && tetherDistance(w.walkers,15,4)==-1.f && tetherDistance(w.walkers,15,12)==-1.f,"tether distance is -1 for absent or out-of-range players");
  require(!clampToTether(w.walkers,0,0) && !clampToTether(w.walkers,15,4) && !clampToTether(w.walkers,15,12),"clamp is a no-op with no presence, an absent slot, or a bad slot");
 }
 // The templates generalize: a 4-wide walker array works the same way.
 {
  struct P { float x{},z{}; };
  std::array<P,4> a4{{{7.f,0.f},{7.f,0.f},{-7.f,0.f},{7.f,0.f}}};
  float cx=99.f,cz=99.f;
  require(tetherCentroid(a4,15,cx,cz) && near(cx,3.5f),"centroid template works on 4-wide arrays");
  require(near(tetherDistance(a4,15,0),3.5f),"distance template works on 4-wide arrays");
  require(clampToTether(a4,15,2) && near(a4[2].x,-4.5f,0.01f),"clamp template works on 4-wide arrays");
 }
 // A player beyond the radius gets clamped onto the circle (direct call:
 // no step, so no travel check can interfere with the exact pin).
 {
  DistrictWorld w; w.enter(15);
  w.walkers[0]={7.f,0.f}; w.walkers[1]={-7.f,0.f}; w.walkers[2]={-7.f,0.f}; w.walkers[3]={-7.f,0.f};
  require(near(tetherDistance(w.walkers,15,0),10.5f),"lone player at x=7 sits 10.5 from the centroid");
  require(clampToTether(w.walkers,15,0),"direct clamp reports the change");
  require(near(w.walkers[0].x,4.5f) && near(w.walkers[0].z,0.f),"beyond-radius player is clamped onto the circle at 4.5");
  require(w.walkers[1].x==-7.f && w.walkers[2].x==-7.f && w.walkers[3].x==-7.f,"players inside the radius are untouched by the clamp");
  require(validWorld(w),"clamped world still satisfies the world invariant");
 }
 // Settle convergence, diagonal arrangement away from all gate triggers
 // (probe 3): walker 0 at (7,3.5), three at (-3,-1.5). Centroid
 // (-0.5,-0.25), distance 8.39 > 8, clamped point ~(6.66,3.33).
 // The clamp is measured from the centroid before the clamp, and the
 // clamped player is part of that centroid, so one tick leaves the
 // player a little past the radius from the new centroid; repeated
 // ticks converge onto the radius.
 {
  DistrictWorld w; w.enter(15);
  { auto pin=idle(); for(unsigned i=0;i<4;i++) pin[i].x=1.f; w.step(pin,15); } // all four participate, so all anchor the tether
  w.walkers[0]={7.f,3.5f}; w.walkers[1]={-3.f,-1.5f}; w.walkers[2]={-3.f,-1.5f}; w.walkers[3]={-3.f,-1.5f};
  require(tetherDistance(w.walkers,15,0)>8.0f,"diagonal lone player starts beyond the radius");
  w.step(idle(),15);
  require(w.area==AreaId::Market,"the clamp step does not travel (position is outside every gate trigger)");
  require(near(w.walkers[0].x,6.66f,0.01f) && near(w.walkers[0].z,3.33f,0.01f),"one clamp tick lands on the circle at the diagonal point");
  settle(w,31,15);
  require(near(tetherDistance(w.walkers,15,0),8.0f,0.01f),"clamped player settles onto the radius as the centroid recenters (gate-free)");
  require(w.area==AreaId::Market,"settling never travels");
 }
 // A player within the radius is unaffected: full walking speed, no clamp.
 // (40 ticks at the 0.06/tick walk speed: the full 2.4 units east.)
 {
  DistrictWorld w; w.enter(15);
  w.walkers[0]={3.f,0.f}; w.walkers[1]={-2.f,0.f}; w.walkers[2]={-2.f,0.f}; w.walkers[3]={-2.f,0.f};
  auto in=idle(); in[0].x=1;
  for(int t=0;t<40;t++) w.step(in,15);
  require(near(w.walkers[0].x,5.4f,0.01f) && near(w.walkers[0].z,0.f),"in-radius player walks the full 2.4 units east in 40 ticks");
  require(tetherDistance(w.walkers,15,0)<8.0f,"in-radius player never reaches the tether");
 }
 // A clamped player can still move toward the centroid.
 // (40 ticks at the 0.06/tick walk speed: the full 2.4 units west.)
 {
  DistrictWorld w=onCircle();
  auto in=idle(); in[0].x=-1;
  for(int t=0;t<40;t++) w.step(in,15);
  require(near(w.walkers[0].x,4.6f,0.01f),"player on the circle walks the full 2.4 units toward the centroid");
  require(tetherDistance(w.walkers,15,0)<8.0f,"moving toward the centroid leaves the tether behind");
 }
 // A clamped player can still move along the circle. The centroid sits
 // at (-1,1): the same relative geometry as onCircle(), shifted south so
 // the slide starts 1.41 from the east gate and moves away from it.
 // (100 ticks at the 0.06/tick walk speed: ~0.75 rad around the circle.)
 {
  DistrictWorld w; w.enter(15);
  participate(w,15);
  w.walkers[0]={7.f,1.f}; w.walkers[1]={-4.f,1.f}; w.walkers[2]={-4.f,1.f}; w.walkers[3]={-3.f,1.f};
  auto in=idle(); in[0].z=1;
  for(int t=0;t<100;t++) w.step(in,15);
  require(w.area==AreaId::Market,"the slide never reaches a gate");
  require(w.walkers[0].z>2.0f,"player on the circle progresses south along the circle (a full unit from the shifted start)");
  require(w.walkers[0].x<6.0f,"sliding along the circle pulls the player around the centroid");
  require(near(tetherDistance(w.walkers,15,0),8.0f,0.05f),"player sliding along the circle stays on the radius");
 }
 // A lone player at a gate with the group far behind: at the 8.0 radius
 // the tether still clamps the runner, but the clamp point (x=5.67) sits
 // inside the east gate trigger disc (edge 4.55), so position alone no
 // longer guards. The guard now lives in travel(): the runner is
 // tether-held at the radius circle, so Confirm refuses and the party
 // stays in the Market. Boss decisions 2026-12-07: update the tests to
 // 8.0, then fix the guard to work at 8.0.
 {
  DistrictWorld w; w.enter(15);
  participate(w,15);
  w.walkers[0]={6.f,0.f}; w.walkers[1]={-5.f,-.6f}; w.walkers[2]={-5.f,.2f}; w.walkers[3]={-5.f,.6f};
  settle(w,31,15);
  require(w.walkers[0].x>5.5f && w.walkers[0].x<5.8f,"lone player at the east gate is clamped to x=5.67, inside the gate trigger disc");
  require(w.walkers[1].x==-5.f && w.walkers[2].x==-5.f && w.walkers[3].x==-5.f,"the group behind never moves");
  require(w.tetherHeld[0],"the clamped runner is tether-held");
  auto in=idle(); in[0].interact=true; w.step(in,15); w.step(idle(),15);
  require(w.area==AreaId::Market,"a tether-held lone player at the gate does not cross on Confirm at the 8.0 radius");
  require(w.walkers[0].x>5.5f && w.walkers[0].x<5.8f,"the refused crossing leaves the runner at the stall point");
  // A second Confirm from a standstill on the circle is refused too:
  // the hold is recomputed every tick, not only on a clamp tick.
  { auto again=idle(); again[0].interact=true; w.step(again,15); }
  require(w.area==AreaId::Market,"a second Confirm from a standstill on the circle still does not cross");
 }
 // All four players crossing a gate together still works: after the
 // enter cooldown expires, a Confirm press travels.
 {
  DistrictWorld w; w.enter(15);
  for(int i=0;i<4;i++) w.walkers[static_cast<std::size_t>(i)]={6.f,-.6f+.4f*static_cast<float>(i)};
  settle(w,10,15);
  require(w.walkers[0].x==6.f,"grouped players at the gate are not clamped");
  settle(w,21,15);
  require(w.area==AreaId::Market,"grouped party does not auto-travel when the cooldown expires");
  { auto go=idle(); go[0].interact=true; w.step(go,15); }
  require(w.area==AreaId::Canal,"grouped party crosses the east gate together with Confirm");
  for(unsigned i=0;i<4;i++) require(tetherDistance(w.walkers,15,i)<tetherRadiusForCount(4),"arriving party is grouped inside the tether");
  require(validWorld(w),"arriving world still satisfies the world invariant");
 }
 // The tether does not apply when not exploring: at the counter the
 // world is not explored, and DistrictWorld::step() returns early.
 {
  DistrictWorld w;
  w.walkers[0]={7.f,0.f}; w.walkers[1]={-7.f,0.f}; w.walkers[2]={7.f,0.f}; w.walkers[3]={-7.f,0.f};
  auto in=idle(); in[0].x=1;
  for(int t=0;t<10;t++) w.step(in,15);
  require(w.walkers[0].x==7.f && w.walkers[1].x==-7.f && w.walkers[2].x==7.f && w.walkers[3].x==-7.f && !w.exploring,"unexplored world does not move or clamp anyone");
  w.enter(15); w.returnMarket(); // the counter path: exploring false again
  w.walkers[0]={7.f,0.f}; w.walkers[1]={-7.f,0.f};
  for(int t=0;t<10;t++) w.step(in,15);
  require(w.walkers[0].x==7.f && w.walkers[1].x==-7.f && !w.exploring,"returned-to-Market world does not move or clamp anyone");
 }
 // Solo play is unaffected: with one present player the centroid is the
 // player's own position, so the distance is always zero.
 {
  DistrictWorld w; w.enter(1);
  w.walkers[0]={7.f,2.5f}; // against the east wall but 2.55 from the gate, so S1 auto-travel cannot fire
  auto in=idle(); in[0].x=1;
  for(int t=0;t<60;t++) w.step(in,1);
  require(w.walkers[0].x==7.f && w.area==AreaId::Market,"lone present player is never tether-clamped");
 }
 // The tether does not affect the arena / boss fight path: Arena::step()
 // never goes through DistrictWorld::step(), so two fighters can stand
 // farther apart than the tether radius.
 {
  Arena a; a.setPresence(15);
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  in[0].z=-1; in[1].z=1;
  for(int t=0;t<600;t++) a.step(in);
  require(a.players[0].z==-4.5f && a.players[1].z==5.f,"arena fighters walk to opposite walls");
  const float dx=a.players[0].x-a.players[1].x,dz=a.players[0].z-a.players[1].z;
  require(std::sqrt(dx*dx+dz*dz)>kPlayerTetherRadius,"arena fighters end up farther apart than the tether radius");
 }
 // The centroid anchor rule is deterministic: the same inputs from the
 // same state give bit-identical walker positions, and the presence mask
 // (not all four slots) decides the anchor.
 {
  auto run=[] {
   DistrictWorld w=onCircle();
   auto in=idle(); in[0].x=1; in[0].z=1;
   for(int t=0;t<30;t++) w.step(in,15);
   return w.walkers;
  };
  const auto first=run(),second=run();
  for(int i=0;i<12;i++) require(first[static_cast<std::size_t>(i)].x==second[static_cast<std::size_t>(i)].x && first[static_cast<std::size_t>(i)].z==second[static_cast<std::size_t>(i)].z,"identical tether scenario replays bit-identically");
  DistrictWorld w; w.enter(15);
  participate(w,7);
  w.walkers[0]={7.f,0.f}; w.walkers[1]={7.f,0.f}; w.walkers[2]={-7.f,0.f}; w.walkers[3]={7.f,0.f};
  w.step(idle(),7); // presence 0111: anchor is the mean of players 0, 1 and 2 (player 3 absent)
  require(near(w.walkers[2].x,-5.67f,0.01f),"presence-masked centroid clamps player 2 to -5.67, not the -4.5 the unmasked mean would give");
  require(w.walkers[0].x==7.f && w.walkers[1].x==7.f,"players inside the radius are untouched");
  require(w.walkers[3].x==7.f,"absent slots are never clamped");
 }
 // No tether state is serialized: the save format is unchanged and a
 // tethered world round-trips exactly.
 {
  DistrictWorld w=onCircle(); w.step(idle(),15);
  const std::string saved=saveWorld(w);
  DistrictWorld loaded; require(loadWorld(saved,loaded),"tethered world saves and loads");
  for(int i=0;i<12;i++) require(loaded.walkers[static_cast<std::size_t>(i)].x==w.walkers[static_cast<std::size_t>(i)].x && loaded.walkers[static_cast<std::size_t>(i)].z==w.walkers[static_cast<std::size_t>(i)].z,"save round-trip preserves tethered positions");
  require(loaded.exploring && loaded.area==AreaId::Market,"save round-trip preserves exploration state");
 }
 // 12-player lone-runner stall (M-TETHER): 11 grouped at (-5,0), slot 0
 // walks east. The count-scaled radius holds the stall at x=5.0; a fixed
 // 8.0 would stall at 3.73. The stall sits inside the east gate trigger
 // disc (edge 4.55), so the tether no longer keeps a lone player out of
 // the disc; the travel guard refuses a Confirm press from the stall
 // (pinned in the lone-at-gate blocks below).
 {
  DistrictWorld w; w.enter(4095);
  participate(w,4095);
  for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={-5.f,0.f};
  auto in=idle(); in[0].x=1;
  for(int t=0;t<500;t++) w.step(in,4095);
  require(w.walkers[0].x>4.9f && w.walkers[0].x<5.1f,"12-player lone runner stalls at x=5.0");
  require(w.area==AreaId::Market,"12-player lone runner does not cross without a Confirm press");
  for(int i=1;i<12;i++) require(w.walkers[static_cast<std::size_t>(i)].x==-5.f,"the 11 behind never move");
 }
 // 4-player lone-runner stall through the wired path: stalls at x=5.67,
 // inside the east gate trigger disc, like the 12-player stall.
 {
  DistrictWorld w; w.enter(15);
  participate(w,15);
  for(int i=0;i<4;i++) w.walkers[static_cast<std::size_t>(i)]={-5.f,0.f};
  auto in=idle(); in[0].x=1;
  for(int t=0;t<500;t++) w.step(in,15);
  require(w.walkers[0].x>5.5f && w.walkers[0].x<5.8f,"4-player lone runner stalls at x=5.67");
  require(w.area==AreaId::Market,"4-player lone runner does not cross without a Confirm press");
 }
 // 12-player lone-at-gate guard: one clamp settles the gate-stander at
 // x=5.0, inside the trigger disc, and a Confirm press is refused: the
 // runner is tether-held at the radius circle, so the party stays in
 // the Market. Boss decisions 2026-12-07: update the tests to 8.0, then
 // fix the guard to work at 8.0.
 {
  DistrictWorld w; w.enter(4095);
  participate(w,4095);
  w.walkers[0]={6.5f,0.f};
  for(int i=1;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={-5.f,-.6f+.12f*static_cast<float>(i)};
  settle(w,31,4095);
  require(w.walkers[0].x>4.9f && w.walkers[0].x<5.1f,"12-player lone player at the east gate is clamped to x=5.0, inside the gate trigger disc");
  for(int i=1;i<12;i++) require(w.walkers[static_cast<std::size_t>(i)].x==-5.f,"the 11 behind never move");
  require(w.tetherHeld[0],"the clamped 12-player runner is tether-held");
  auto in=idle(); in[0].interact=true; w.step(in,4095); w.step(idle(),4095);
  require(w.area==AreaId::Market,"a tether-held 12-player lone player at the gate does not cross on Confirm at the 8.0 radius");
  require(w.walkers[0].x>4.9f && w.walkers[0].x<5.1f,"the refused crossing leaves the 12-player runner at the stall point");
  // A second Confirm from a standstill on the circle is refused too.
  { auto again=idle(); again[0].interact=true; w.step(again,4095); }
  require(w.area==AreaId::Market,"a second Confirm from a standstill on the circle still does not cross at 12 players");
 }
 // 12-player split formation (M-TETHER): 8 parked west, 4 walk east to
 // +5. The count-scaled radius lets the subgroup reach its target and the
 // wall beyond (a fixed 8.0 would stall it at the wall too, x=7.0; the
 // count-scaled rule's value is the lone-runner stall, pinned above).
 // The formation sits at z=2.5, so the subgroup at the wall stays 2.69
 // from the east gate and the S1 auto-travel step cannot fire; the
 // x-geometry is identical to z=0.
 {
  DistrictWorld w; w.enter(4095);
  participate(w,4095);
  for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={-5.f,2.5f};
  auto in=idle(); for(int i=0;i<4;i++) in[static_cast<std::size_t>(i)].x=1;
  for(int t=0;t<500;t++) w.step(in,4095);
  for(int i=0;i<4;i++) require(w.walkers[static_cast<std::size_t>(i)].x>=4.9f,"split subgroup reaches its +5 target");
  require(w.area==AreaId::Market,"split subgroup never reaches the gate trigger");
 }
 // All twelve players crossing a gate together still works: after the
 // enter cooldown expires, a Confirm press travels.
 {
  DistrictWorld w; w.enter(4095);
  for(int i=0;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={6.f,-.6f+.4f*static_cast<float>(i%4)};
  settle(w,10,4095);
  require(w.walkers[0].x==6.f,"grouped twelve at the gate are not clamped");
  settle(w,21,4095);
  require(w.area==AreaId::Market,"grouped twelve do not auto-travel when the cooldown expires");
  { auto go=idle(); go[0].interact=true; w.step(go,4095); }
  require(w.area==AreaId::Canal,"grouped twelve cross the east gate together with Confirm");
  for(unsigned i=0;i<12;i++) require(tetherDistance(w.walkers,4095,i)<tetherRadiusForCount(12),"arriving twelve are grouped inside the tether");
  require(validWorld(w),"arriving world still satisfies the world invariant");
 }
 // Count-change continuity: adding or removing present players at a
 // stall point never snaps a position (the radius moves smoothly and
 // the clamp is mover-only and continuous).
 {
  DistrictWorld w; w.enter(15);
  w.walkers[0]={3.f,0.f}; w.walkers[1]={-5.f,0.f}; w.walkers[2]={-5.f,0.f}; w.walkers[3]={-5.f,0.f};
  for(int i=4;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={-5.f,0.f};
  w.step(idle(),4095);
  require(near(w.walkers[0].x,3.f,0.05f),"adding 8 present players does not snap the stalled runner");
  w.step(idle(),15);
  require(near(w.walkers[0].x,3.f,0.05f),"removing 8 present players does not snap the stalled runner");
  for(int i=1;i<12;i++) require(w.walkers[static_cast<std::size_t>(i)].x==-5.f,"the group never moves across count changes");
 }
 std::cout<<"tether: "<<checks<<" checks passed\n";
 return 0;
}

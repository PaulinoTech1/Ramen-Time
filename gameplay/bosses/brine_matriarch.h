// The Brine Matriarch (Quinsigamond Lake, regional chicken 5). A kappa
// elder in a wide-brimmed hat, standing knee-deep in the lake shallows
// with a broth bowl balanced on her head, testing every bowl's salinity
// against a moral theory of brine. Combat identity: fluid. The player
// reads the water: a sweeping salinity front, an undertow that drags
// loose eggs, and drifting islands that trip the unwary.
//   SALINITY FRONT: a front line sweeps across the arena in x from -6
//     to +6 over the 120-tick execution (12 damage, band half-width
//     0.75, once per player per sweep). Counterplay: stay ahead of or
//     behind the moving front. The front is marked, not color-only: the
//     HUD names it and the 3D view draws it as a floor band.
//   UNDERTOW SPOON: a whirlpool (radius 2.5) is marked at the target's
//     position at telegraph. During the 90-tick execution the undertow
//     drags loose eggs toward the whirlpool (the encounter's suction
//     hook). At execute tick 45 the spoon scoops the whirlpool's center
//     (18 damage, radius 2.0, one tick). Counterplay: leave the marked
//     whirlpool; do not let the undertow eat your eggs.
//   FLOATING ISLANDS: three islands (radius 1.2) appear on the target's
//     line and drift across the arena during the 90-tick execution.
//     Anyone standing on an island is stunned (0 damage, one stun per
//     player per attack). Counterplay: step off the islands. The islands
//     are cucumber garnish and tofu rafts, never solid ground.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h). It exposes the same
// interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Rail Conductor.
// Folklore: kappa, the river beings of Japanese folklore, recognizable
// by the bowl of water on their heads (the sara): spill it and they
// lose their strength. They love cucumbers and sumo, and in some regions
// people still offer them cucumbers at rivers. The Matriarch's head-dish
// is a bowl of broth: a kappa whose dish must stay full maps directly
// onto broth discipline, and the salinity obsession is a clean comic
// extension of a water-being that judges water quality. The game keeps
// the Matriarch a regulator, not a deity (the suijin water-deity worship
// is regional and real), and uses none of the drowning or child
// material and none of the shirikodama.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class BrineAttack { SalinityFront, UndertowSpoon, FloatingIslands };
struct BrineMatriarch {
 BossState state{BossState::Approach};
 BrineAttack attack{BrineAttack::SalinityFront};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x4252494eu}; // "BRIN"
 // Salinity Front: the sweeping line (band half-width 0.75).
 float sweepX{-6.f};
 // Undertow Spoon: the marked whirlpool (radius 2.5) and its scoop.
 float poolX{}, poolZ{};
 bool scoopArmed{};
 // Floating Islands: three drifting islands (radius 1.2).
 float islandX[3]{}, islandZ[3]{};
 // Suction: the undertow drags loose eggs toward the whirlpool while it
 // spins (the encounter reads these members).
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kSweepHalfWidth{.75f}, kPoolRadius{2.5f}, kScoopRadius{2.f}, kIslandRadius{1.2f};
 // Registry timings (telegraph / execute / recovery, in ticks). These
 // must match gameplay/boss_registry.h (salinity_front 60/120/45,
 // undertow_spoon 45/90/45, floating_islands 60/90/45); the suite
 // cross-checks them against the registry.
 static int telegraphTicks(BrineAttack a) {
  switch(a) {
   case BrineAttack::SalinityFront: return 60;
   case BrineAttack::UndertowSpoon: return 45;
   case BrineAttack::FloatingIslands: return 60;
  }
  return 60;
 }
 static int executeTicks(BrineAttack a) {
  switch(a) {
   case BrineAttack::SalinityFront: return 120;
   case BrineAttack::UndertowSpoon: return 90;
   case BrineAttack::FloatingIslands: return 90;
  }
  return 90;
 }
 static int recoveryTicks(BrineAttack a) {
  switch(a) {
   case BrineAttack::SalinityFront: return 45;
   case BrineAttack::UndertowSpoon: return 45;
   case BrineAttack::FloatingIslands: return 45;
  }
  return 45;
 }
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return state==BossState::Execute && attack==BrineAttack::UndertowSpoon; }
 // Egg hooks (PIG-01): this boss takes no egg modifiers and
 // ignores egg hits; only the Chashu Emperor uses them.
 int eggDamageTaken(int d,bool) const { return d; }
 void onEggHit(bool) {}
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 void defeat() { state=BossState::Defeated; impact=false; scoopArmed=false; }
 bool stuns() const { return state==BossState::Execute && attack==BrineAttack::FloatingIslands; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 void syncPhaseToHealth(int,int) {}
 bool onIsland(float px,float pz) const {
  for(int i=0;i<3;i++) if(distance2(px,pz,islandX[i],islandZ[i])<=kIslandRadius*kIslandRadius) return true;
  return false;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==BrineAttack::SalinityFront) return std::abs(px-sweepX)<=kSweepHalfWidth;
  if(attack==BrineAttack::UndertowSpoon) return scoopArmed && distance2(px,pz,poolX,poolZ)<=kScoopRadius*kScoopRadius;
  if(attack==BrineAttack::FloatingIslands) return onIsland(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. scoopArmed flips at the impact tick and is ignored here: the
 // pool circle is the telegraph.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==BrineAttack::SalinityFront) out.add({ZoneKind::BarX,false,sweepX,0.f,kSweepHalfWidth});
  else if(attack==BrineAttack::UndertowSpoon) out.add({ZoneKind::Circle,false,poolX,poolZ,kScoopRadius});
  else if(attack==BrineAttack::FloatingIslands) for(int i=0;i<3;i++) out.add({ZoneKind::Circle,false,islandX[i],islandZ[i],kIslandRadius});
  return out;
 }
 int damage() const {
  switch(attack) {
   case BrineAttack::SalinityFront: return 12;
   case BrineAttack::UndertowSpoon: return 18;
   case BrineAttack::FloatingIslands: return 0;
  }
  return 0;
 }
 void step(const std::array<CombatantView,12>& players);
};
inline BrineAttack brineSelectAttack(BrineMatriarch& w,const std::array<CombatantView,12>& players,int tgt,BrineAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { BrineAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](BrineAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(BrineMatriarch::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f, near=td<3.f;
 add(BrineAttack::SalinityFront,near?5:4);
 add(BrineAttack::UndertowSpoon,far?5:3);
 add(BrineAttack::FloatingIslands,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return BrineAttack::SalinityFront;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 BrineAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void BrineMatriarch::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=BrineAttack::SalinityFront;
 if(!std::isfinite(x)) x=0; if(!std::isfinite(z)) z=-2; if(!std::isfinite(height)) height=0;
 if(!std::isfinite(directionX)) directionX=0; if(!std::isfinite(directionZ)) directionZ=1;
 x=std::clamp(x,kMinX,kMaxX); z=std::clamp(z,kMinZ,kMaxZ); height=std::clamp(height,0.f,10.f);
 if(state==BossState::Defeated) return;
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d>2.5f) { x=std::clamp(x+dx/d*.03f,kMinX,kMaxX); z=std::clamp(z+dz/d*.03f,kMinZ,kMaxZ); }
  if(--timer<=0) {
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   BrineAttack last=attack;
   attack=brineSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==BrineAttack::SalinityFront) {
    sweepX=-6.f;
   } else if(attack==BrineAttack::UndertowSpoon) {
    // The whirlpool is marked at the target's position; the suction
    // point is its center for the whole execution.
    poolX=players[static_cast<std::size_t>(tgt)].x;
    poolZ=players[static_cast<std::size_t>(tgt)].z;
    suctionX=poolX; suctionZ=poolZ; scoopArmed=false;
   } else { // FloatingIslands
    // Three islands on the target's line, 2.5 apart, clamped to the arena.
    const float tx=players[static_cast<std::size_t>(tgt)].x, tz=players[static_cast<std::size_t>(tgt)].z;
    islandX[0]=std::clamp(tx-2.5f,kMinX,kMaxX); islandX[1]=std::clamp(tx,kMinX,kMaxX); islandX[2]=std::clamp(tx+2.5f,kMinX,kMaxX);
    islandZ[0]=tz; islandZ[1]=tz; islandZ[2]=tz;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
   if(attack==BrineAttack::SalinityFront) { hitMask=0; sweepX=-6.f; }
   else if(attack==BrineAttack::FloatingIslands) { hitMask=0; }
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==BrineAttack::SalinityFront) {
   // The front sweeps from x=-6 to x=+6 over the 120-tick execution.
   sweepX=-6.f+12.f*static_cast<float>(elapsed)/120.f;
   impact=true;
  } else if(attack==BrineAttack::UndertowSpoon) {
   // The undertow spins for the whole execution (the encounter pulls
   // loose eggs toward the whirlpool); at tick 45 the spoon scoops.
   if(elapsed==45) { scoopArmed=true; impact=true; hitMask=0; }
   else impact=false;
   if(elapsed>=46) { impact=false; scoopArmed=false; }
  } else { // FloatingIslands
   // The islands drift +x at 0.02/tick; standing on one stuns (the
   // encounter's hit mask gives one stun per player per attack).
   for(int i=0;i<3;i++) islandX[i]=std::clamp(islandX[i]+.02f,kMinX,kMaxX);
   impact=true;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; scoopArmed=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

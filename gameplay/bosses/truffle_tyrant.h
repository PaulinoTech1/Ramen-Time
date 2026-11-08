// The Truffle Tyrant (Wealthy district, optional pig boss 3). A
// truffle baron who holds court in the luxury truffle house, judging
// every bowl by aroma alone. Combat identity: aroma. The player reads
// clouds, plates, and rejection: a poisoning fragrance cloud, a
// delayed plated strike, and a shoving wave of disapproval.
//   AROMATIC OVERLOAD: a fragrance cloud (radius 3.5) fills the arena
//     around the Tyrant during the 120-tick execution. Anyone inside
//     is poisoned (one dose, 0 direct damage). Counterplay: keep clear
//     of the cloud.
//   PERFECT PLATE: a plate (radius 1.5) is marked on the target at
//     Telegraph. At Execute tick 45 it is served (15 damage, one
//     tick). Counterplay: leave the marked plate.
//   CRITICS' REJECTION: the critics reject the bowl. During the
//     120-tick execution anyone within 3.0 of the Tyrant is shoved 4
//     units along the Tyrant-to-target line (0 damage). Counterplay:
//     do not stand between the Tyrant and the wall.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h). It exposes the same
// interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Kettle Warden.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class TruffleAttack { AromaticOverload, PerfectPlate, CriticsRejection };
struct TruffleTyrant {
 BossState state{BossState::Approach};
 TruffleAttack attack{TruffleAttack::AromaticOverload};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x54525546u}; // "TRUF"
 // Perfect Plate: the marked plate (radius 1.5) around the target.
 float plateX{}, plateZ{};
 bool plateMarked{};
 // Suction: the Truffle Tyrant has none (the encounter reads these members).
 float suctionX{}, suctionZ{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 // Registry timings (telegraph / execute / recovery, in ticks).
 static int telegraphTicks(TruffleAttack a) {
  switch(a) {
   case TruffleAttack::AromaticOverload: return 45;
   case TruffleAttack::PerfectPlate: return 60;
   case TruffleAttack::CriticsRejection: return 45;
  }
  return 45;
 }
 static int executeTicks(TruffleAttack a) {
  switch(a) {
   case TruffleAttack::AromaticOverload: return 120;
   case TruffleAttack::PerfectPlate: return 90;
   case TruffleAttack::CriticsRejection: return 120;
  }
  return 90;
 }
 static int recoveryTicks(TruffleAttack a) {
  switch(a) {
   case TruffleAttack::AromaticOverload: return 45;
   case TruffleAttack::PerfectPlate: return 45;
   case TruffleAttack::CriticsRejection: return 30;
  }
  return 45;
 }
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Egg hooks (PIG-01): this boss takes no egg modifiers and
 // ignores egg hits; only the Chashu Emperor uses them.
 int eggDamageTaken(int d,bool) const { return d; }
 void onEggHit(bool) {}
 // Single-phase boss: no HP-threshold phase change (the Golden Chicken's
 // syncPhaseToHealth drives its Phoenix/Poltriumph transitions; Susano M9).
 void syncPhaseToHealth(int,int) {}
 void defeat() { state=BossState::Defeated; impact=false; plateMarked=false; }
 bool stuns() const { return false; }
 bool poisons() const { return state==BossState::Execute && attack==TruffleAttack::AromaticOverload; }
 bool grabs() const { return state==BossState::Execute && attack==TruffleAttack::CriticsRejection; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==TruffleAttack::AromaticOverload) {
   return distance2(px,pz,x,z)<=12.25f;
  }
  if(attack==TruffleAttack::PerfectPlate) {
   return plateMarked && distance2(px,pz,plateX,plateZ)<=2.25f;
  }
  if(attack==TruffleAttack::CriticsRejection) {
   return distance2(px,pz,x,z)<=9.f;
  }
  return false;
 }
 int damage() const {
  switch(attack) {
   case TruffleAttack::AromaticOverload: return 0;
   case TruffleAttack::PerfectPlate: return 15;
   case TruffleAttack::CriticsRejection: return 0;
  }
  return 0;
 }
 void step(const std::array<CombatantView,4>& players);
};
inline TruffleAttack truffleSelectAttack(TruffleTyrant& w,const std::array<CombatantView,4>& players,int tgt,TruffleAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { TruffleAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](TruffleAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(TruffleTyrant::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f, near=td<3.f;
 add(TruffleAttack::AromaticOverload,far?5:3);
 add(TruffleAttack::PerfectPlate,near?5:3);
 add(TruffleAttack::CriticsRejection,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return TruffleAttack::AromaticOverload;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 TruffleAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void TruffleTyrant::step(const std::array<CombatantView,4>& players) {
 impact=false;
 if(state==BossState::Defeated) return;
 std::array<int,4> alive{}; int count=0;
 for(int i=0;i<4;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  // Lighter on his feet than the other pigs: walks toward the nearest player.
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d>2.5f) { x=std::clamp(x+dx/d*.04f,kMinX,kMaxX); z=std::clamp(z+dz/d*.04f,kMinZ,kMaxZ); }
  if(--timer<=0) {
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   TruffleAttack last=attack;
   attack=truffleSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==TruffleAttack::PerfectPlate) {
    plateX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    plateZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    plateMarked=true;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) { state=BossState::Execute; elapsed=0; timer=executeTicks(attack); }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==TruffleAttack::AromaticOverload) {
   // The fragrance cloud poisons for the whole execution; the hit mask
   // (set by the encounter) keeps it to one dose per player per cloud.
   impact=true;
  } else if(attack==TruffleAttack::PerfectPlate) {
   // At execute tick 45 the plate is served (radius 1.5, one tick).
   // (Mid-execution: the final execute tick already transitions to
   // Recovery, which would clear the burst before the encounter reads it.)
   if(elapsed==45) { impact=true; hitMask=0; }
   else impact=false;
  } else { // CriticsRejection
   // The wave of disapproval shoves for the whole execution; the hit
   // mask keeps it to one shove per player per rejection.
   impact=true;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; plateMarked=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

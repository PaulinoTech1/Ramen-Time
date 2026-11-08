// The Tonkotsu Titan (Underground ramen laboratory, optional pig boss
// 2). A colossal pork-broth titan who stirs the laboratory's vats with
// slow, inexorable pressure. Combat identity: broth. The player reads
// cages, rings, and splitting slicks: a stun cage, a ring burst, and
// two bursting oil slicks.
//   COLLAGEN CAGE: a cage (radius 2.5) is marked on the target at
//     Telegraph. During the 90-tick execution anyone inside is stunned
//     (0 damage). Counterplay: leave the marked cage.
//   BROTH TENSION: the broth surface tenses around the Titan. At
//     Execute tick 60 a ring bursts (radius 3.0, 12 damage, one tick).
//     Counterplay: step back from the Titan.
//   EMULSION FAILURE: two oil slicks appear at the target's line
//     (offsets +1.5 / -1.5 in z). At Execute tick 60 they burst
//     (15 damage, radius 1.5 each, one tick). Counterplay: step off
//     the slicks before they split.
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
enum class TonkotsuAttack { CollagenCage, BrothTension, EmulsionFailure };
struct TonkotsuTitan {
 BossState state{BossState::Approach};
 TonkotsuAttack attack{TonkotsuAttack::CollagenCage};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x544f4e4bu}; // "TONK"
 // Collagen Cage: the marked cage (radius 2.5) around the target.
 float cageX{}, cageZ{};
 bool cageActive{};
 // Emulsion Failure: two oil slicks, centered at slickZ[0]/slickZ[1].
 float slickX[2]{}, slickZ[2]{};
 bool slickActive{};
 // Suction: the Tonkotsu Titan has none (the encounter reads these members).
 float suctionX{}, suctionZ{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 // Registry timings (telegraph / execute / recovery, in ticks).
 static int telegraphTicks(TonkotsuAttack a) {
  switch(a) {
   case TonkotsuAttack::CollagenCage: return 60;
   case TonkotsuAttack::BrothTension: return 45;
   case TonkotsuAttack::EmulsionFailure: return 60;
  }
  return 60;
 }
 static int executeTicks(TonkotsuAttack a) {
  switch(a) {
   case TonkotsuAttack::CollagenCage: return 90;
   case TonkotsuAttack::BrothTension: return 120;
   case TonkotsuAttack::EmulsionFailure: return 120;
  }
  return 90;
 }
 static int recoveryTicks(TonkotsuAttack a) {
  switch(a) {
   case TonkotsuAttack::CollagenCage: return 45;
   case TonkotsuAttack::BrothTension: return 45;
   case TonkotsuAttack::EmulsionFailure: return 45;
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
 void defeat() { state=BossState::Defeated; impact=false; cageActive=false; slickActive=false; }
 bool stuns() const { return state==BossState::Execute && attack==TonkotsuAttack::CollagenCage; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==TonkotsuAttack::CollagenCage) {
   return cageActive && distance2(px,pz,cageX,cageZ)<=6.25f;
  }
  if(attack==TonkotsuAttack::BrothTension) {
   return distance2(px,pz,x,z)<=9.f;
  }
  if(attack==TonkotsuAttack::EmulsionFailure) {
   if(!slickActive) return false;
   for(int i=0;i<2;i++) if(distance2(px,pz,slickX[i],slickZ[i])<=2.25f) return true;
   return false;
  }
  return false;
 }
 int damage() const {
  switch(attack) {
   case TonkotsuAttack::CollagenCage: return 0;
   case TonkotsuAttack::BrothTension: return 12;
   case TonkotsuAttack::EmulsionFailure: return 15;
  }
  return 0;
 }
 void step(const std::array<CombatantView,4>& players);
};
inline TonkotsuAttack tonkotsuSelectAttack(TonkotsuTitan& w,const std::array<CombatantView,4>& players,int tgt,TonkotsuAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { TonkotsuAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](TonkotsuAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(TonkotsuTitan::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f, near=td<3.f;
 add(TonkotsuAttack::CollagenCage,near?5:3);
 add(TonkotsuAttack::BrothTension,far?4:3);
 add(TonkotsuAttack::EmulsionFailure,far?5:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return TonkotsuAttack::CollagenCage;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 TonkotsuAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void TonkotsuTitan::step(const std::array<CombatantView,4>& players) {
 impact=false;
 if(state==BossState::Defeated) return;
 std::array<int,4> alive{}; int count=0;
 for(int i=0;i<4;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  // Slow and inexorable: walks toward the nearest player.
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d>2.5f) { x=std::clamp(x+dx/d*.03f,kMinX,kMaxX); z=std::clamp(z+dz/d*.03f,kMinZ,kMaxZ); }
  if(--timer<=0) {
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   TonkotsuAttack last=attack;
   attack=tonkotsuSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==TonkotsuAttack::CollagenCage) {
    cageX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    cageZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    cageActive=true;
   } else if(attack==TonkotsuAttack::EmulsionFailure) {
    slickX[0]=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    slickX[1]=slickX[0];
    slickZ[0]=std::clamp(players[static_cast<std::size_t>(tgt)].z-1.5f,kMinZ,kMaxZ);
    slickZ[1]=std::clamp(players[static_cast<std::size_t>(tgt)].z+1.5f,kMinZ,kMaxZ);
    slickActive=true;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) { state=BossState::Execute; elapsed=0; timer=executeTicks(attack); }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==TonkotsuAttack::CollagenCage) {
   // The cage stuns for the whole execution; the hit mask (set by the
   // encounter) keeps it to one stun per player per cage.
   impact=true;
  } else if(attack==TonkotsuAttack::BrothTension) {
   // At execute tick 60 the tense broth bursts in a ring (radius 3.0).
   if(elapsed==60) { impact=true; hitMask=0; }
   else impact=false;
  } else { // EmulsionFailure
   // At execute tick 60 the two slicks split (radius 1.5 each).
   if(elapsed==60) { impact=true; hitMask=0; }
   else impact=false;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; cageActive=false; slickActive=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

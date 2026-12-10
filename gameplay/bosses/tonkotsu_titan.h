// The Tonkotsu Titan (Underground ramen laboratory, optional pig boss
// 2). A colossal pork-broth titan who stirs the laboratory's vats with
// slow, inexorable pressure. Combat identity: broth. The player reads
// cages, rings, and splitting slicks: a stun cage, a ring burst, and
// two bursting oil slicks.
//   COLLAGEN CAGE: a cage (radius 2.5) is marked on the target at
//     Telegraph. During the 90-tick execution anyone inside is stunned
//     (0 damage). Counterplay: leave the marked cage, or stand in its
//     weak opening (PIG-02).
//   BROTH TENSION: the broth surface tenses around the Titan. At
//     Execute tick 60 a ring bursts (radius 3.0, 15 damage, one tick).
//     Counterplay: step back from the Titan.
//   EMULSION FAILURE: two oil slicks appear at the target's line
//     (offsets +1.5 / -1.5 in z). At Execute tick 60 they burst
//     (15 damage, radius 1.5 each, one tick). Counterplay: step off
//     the slicks before they split.
// PIG-02 (Three Boars of the Zodiac): the Water Boar, 癸亥 mizunoto-i,
// Yin Water Boar, the 60th and final combination of the sixty-year
// cycle (1983, 2043). The combination is verified tradition; the Titan
// himself and his water powers are original invention (see
// docs/three_boars.md). His difficulty is mechanics-first: an EMULSION
// cycle with four states, Mixing / Stable / Unstable / Separating. The
// cycle advances one step every time an attack completes
// (Mixing -> Stable -> Unstable -> Mixing). Separating is never
// scheduled: only a fully-charged egg, landed while the emulsion is
// Unstable, forces a controlled separation (240 ticks), and while the
// broth is separated eggs deal +50% damage. Uncharged eggs never
// disrupt the cycle, and charged eggs in Mixing or Stable do nothing.
// Each attack snapshots the emulsion at Telegraph, so a separation
// forced mid-attack opens the damage window without cancelling the
// attack already in flight. In Unstable the attacks grow more complex:
// the cage widens (radius 2.5 -> 3.0), the ring bursts a second time
// (execute tick 90), and a third slick appears at the target's feet.
// The cage always has a weak opening: a 90-degree sector, fixed at
// Telegraph from the deterministic seed, where a player standing off
// the exact center is not stunned. Damage numbers never change with
// the emulsion, the solo HP stays 600, and he still never poisons or
// grabs: no one-shot, no stun chain (selection never repeats an attack,
// so two cages cannot chain), no long invulnerability. The player
// controls the fight: let the broth run unstable and burn him down in
// the separation window, or keep it calm and fight him plain.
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
// Emulsion states (PIG-02). Mixing -> Stable -> Unstable -> Mixing on
// each completed attack; Separating is player-forced only (a charged
// egg during Unstable) and returns to Mixing when its window expires.
enum class EmulsionState { Mixing=0, Stable=1, Unstable=2, Separating=3 };
struct TonkotsuTitan {
 BossState state{BossState::Approach};
 TonkotsuAttack attack{TonkotsuAttack::CollagenCage};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x544f4e4bu}; // "TONK"
 // Emulsion cycle (PIG-02): the live state, and the snapshot taken at
 // Telegraph entry that the attack in flight obeys. The snapshot is
 // what makes a mid-attack separation fair: the attack keeps the
 // behavior it telegraphed, while the damage window opens at once.
 EmulsionState emulsion{EmulsionState::Mixing};
 EmulsionState attackEmulsion{EmulsionState::Mixing};
 int separatingTicks{}; // countdown while Separating (240 on entry)
 // Collagen Cage: the marked cage around the target, plus its weak
 // opening (a 90-degree sector around cageWeakAngle, fixed at
 // Telegraph). The exact center is the sector's apex and never counts
 // as the opening.
 float cageX{}, cageZ{};
 bool cageActive{};
 int cageWeakAngle{}; // degrees: 0, 90, 180, or 270
 // Emulsion Failure: oil slicks, centered at slickZ[i]. Two normally;
 // a third appears at the target's feet when the attack is Unstable.
 float slickX[3]{}, slickZ[3]{};
 int slickCount{2};
 bool slickActive{};
 // Suction: the Tonkotsu Titan has none (the encounter reads these members).
 float suctionX{}, suctionZ{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 long separationsForced{}; // charged eggs that forced a separation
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
 // --- Emulsion effects (PIG-02). All read the attack's snapshot, so
 // Mixing and Stable are the pre-PIG-02 behavior exactly.
 static const char* emulsionName(EmulsionState e) {
  switch(e) {
   case EmulsionState::Mixing: return "Mixing";
   case EmulsionState::Stable: return "Stable";
   case EmulsionState::Unstable: return "Unstable";
   case EmulsionState::Separating: return "Separating";
  }
  return ""; // corrupt emulsion names nothing (pigs depth 4)
 }
 // The cage widens in Unstable (radius 2.5 -> 3.0); the weak opening
 // stays a 90-degree sector at any state.
 float cageRadius() const { return attackEmulsion==EmulsionState::Unstable ? 3.f : 2.5f; }
 // Separating window: eggs deal +50% while the broth is separated.
 // The multiplier is read before onEggHit changes the state (see the
 // encounter), so the forcing egg itself is NOT bonused: it lands
 // while the emulsion is still Unstable, and the window it opens pays
 // the eggs that follow.
 int eggDamageTaken(int baseDamage,bool) const {
  if(baseDamage<=0) return 0;
  if(emulsion==EmulsionState::Separating) return static_cast<int>(std::min(2147483647LL,static_cast<long long>(baseDamage)*3/2));
  return baseDamage;
 }
 // Only a fully-charged egg disrupts the cycle, and only while the
 // emulsion is Unstable: a full ladle of cold broth forces a controlled
 // separation (240 ticks), exposing the Titan. Uncharged eggs never
 // disrupt; charged eggs in Mixing or Stable do nothing. Called by the
 // encounter after the hit.
 void onEggHit(bool fullCharge) {
  if(fullCharge && emulsion==EmulsionState::Unstable) {
   emulsion=EmulsionState::Separating; separatingTicks=240; ++separationsForced;
  }
 }
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Single-phase boss: no HP-threshold phase change (the Golden Chicken's
 // syncPhaseToHealth drives its Phoenix/Poltriumph transitions; Susano M9).
 void syncPhaseToHealth(int,int) {}
 void defeat() { state=BossState::Defeated; impact=false; cageActive=false; slickActive=false; emulsion=EmulsionState::Mixing; separatingTicks=0; }
 bool stuns() const { return state==BossState::Execute && attack==TonkotsuAttack::CollagenCage; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(!std::isfinite(px) || !std::isfinite(pz) || !std::isfinite(x) || !std::isfinite(z) || !std::isfinite(cageX) || !std::isfinite(cageZ)) return false;
  if(attack==TonkotsuAttack::CollagenCage) {
   if(!cageActive) return false;
   const float r=cageRadius();
   const float d2=distance2(px,pz,cageX,cageZ);
   if(d2>r*r) return false;
   // The weak opening: a player standing in the 90-degree sector
   // around cageWeakAngle (and off the exact center, the sector's
   // apex) is not stunned. The angle is fixed at Telegraph, so the
   // opening is readable for the whole execution.
   if(d2>0.25f) {
    const float ang=std::atan2(pz-cageZ,px-cageX)*180.f/3.14159265f;
    // Normalize in O(1): a corrupt weak angle looped millions of
    // 360-degree steps (pigs depth 4).
    float diff=std::fmod(ang-static_cast<float>(cageWeakAngle%360),360.f);
    if(diff>180.f) diff-=360.f;
    if(diff<-180.f) diff+=360.f;
    if(std::fabs(diff)<=45.f) return false;
   }
   return true;
  }
  if(attack==TonkotsuAttack::BrothTension) {
   return distance2(px,pz,x,z)<=9.f;
  }
  if(attack==TonkotsuAttack::EmulsionFailure) {
   if(!slickActive) return false;
   for(int i=0;i<std::clamp(slickCount,0,3);i++) if(distance2(px,pz,slickX[i],slickZ[i])<=2.25f) return true;
   return false;
  }
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. The cage draws as a danger circle PLUS the safe weak sector
 // (a 90-degree wedge around cageWeakAngle): the opening is the readable
 // counterplay, so it must be drawn, not hidden. The apex exclusion
 // (d2<=0.25) is inside the wedge test in the contract tests.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(cageX) || !std::isfinite(cageZ)) return out;
  if(attack==TonkotsuAttack::CollagenCage && cageActive) {
   const float r=cageRadius();
   out.add({ZoneKind::Circle,false,cageX,cageZ,r});
   const float a=static_cast<float>(cageWeakAngle)*3.14159265f/180.f;
   out.add({ZoneKind::Wedge,true,cageX,cageZ,r,std::cos(a),std::sin(a),0.70710678f});
  } else if(attack==TonkotsuAttack::BrothTension) out.add({ZoneKind::Circle,false,x,z,3.f});
  else if(attack==TonkotsuAttack::EmulsionFailure && slickActive) for(int i=0;i<std::clamp(slickCount,0,3);i++) if(std::isfinite(slickX[i]) && std::isfinite(slickZ[i])) out.add({ZoneKind::Circle,false,slickX[i],slickZ[i],1.5f});
  return out;
 }
 int damage() const {
  switch(attack) {
   case TonkotsuAttack::CollagenCage: return 0;
   case TonkotsuAttack::BrothTension: return 15;
   case TonkotsuAttack::EmulsionFailure: return 15;
  }
  return 0;
 }
 void step(const std::array<CombatantView,12>& players);
};
inline TonkotsuAttack tonkotsuSelectAttack(TonkotsuTitan& w,const std::array<CombatantView,12>& players,int tgt,TonkotsuAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { TonkotsuAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](TonkotsuAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 if(tgt<0 || tgt>=12) return TonkotsuAttack::CollagenCage;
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
inline void TonkotsuTitan::step(const std::array<CombatantView,12>& players) {
 impact=false;
 if(state==BossState::Defeated) return;
 if(!std::isfinite(x) || !std::isfinite(z)) { x=0; z=-2; }
 if(attack!=TonkotsuAttack::CollagenCage && attack!=TonkotsuAttack::BrothTension && attack!=TonkotsuAttack::EmulsionFailure) { attack=TonkotsuAttack::CollagenCage; state=BossState::Approach; timer=60; }
 if(state!=BossState::Approach && state!=BossState::Telegraph && state!=BossState::Execute && state!=BossState::Recovery) { state=BossState::Approach; timer=60; }
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000);
 separatingTicks=std::clamp(separatingTicks,0,100000); slickCount=std::clamp(slickCount,0,3);
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 // Separating is a timed window: it counts down once per tick and the
 // broth re-mixes when it expires.
 if(emulsion==EmulsionState::Separating) {
  if(--separatingTicks<=0) { emulsion=EmulsionState::Mixing; separatingTicks=0; }
 }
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
   // The attack snapshots the emulsion: the behavior it telegraphs is
   // the behavior it executes, even if the player forces a separation
   // mid-attack.
   attackEmulsion=emulsion;
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==TonkotsuAttack::CollagenCage) {
    cageX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    cageZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    cageActive=true;
    // The weak opening faces one of the four cardinals, drawn from
    // the deterministic seed after selection.
    cageWeakAngle=static_cast<int>(random()%4)*90;
   } else if(attack==TonkotsuAttack::EmulsionFailure) {
    slickX[0]=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    slickX[1]=slickX[0];
    slickZ[0]=std::clamp(players[static_cast<std::size_t>(tgt)].z-1.5f,kMinZ,kMaxZ);
    slickZ[1]=std::clamp(players[static_cast<std::size_t>(tgt)].z+1.5f,kMinZ,kMaxZ);
    // In Unstable a third slick appears at the target's feet.
    slickCount=attackEmulsion==EmulsionState::Unstable?3:2;
    if(slickCount==3) {
     slickX[2]=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
     slickZ[2]=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    }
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
   // In Unstable the broth bursts a second time at tick 90.
   if(elapsed==60 || (attackEmulsion==EmulsionState::Unstable && elapsed==90)) { impact=true; hitMask=0; }
   else impact=false;
  } else { // EmulsionFailure
   // At execute tick 60 the slicks split (radius 1.5 each).
   if(elapsed==60) { impact=true; hitMask=0; }
   else impact=false;
  }
  if(--timer<=0) {
   // The attack completes: the emulsion advances one step
   // (Mixing -> Stable -> Unstable -> Mixing), unless the player
   // forced a controlled separation, which runs its own 240-tick
   // window instead.
   if(emulsion!=EmulsionState::Separating) {
    emulsion=emulsion==EmulsionState::Mixing?EmulsionState::Stable:(emulsion==EmulsionState::Stable?EmulsionState::Unstable:EmulsionState::Mixing);
   }
   state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; cageActive=false; slickActive=false;
  }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

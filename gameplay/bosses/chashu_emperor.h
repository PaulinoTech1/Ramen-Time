// The Chashu Emperor (Shrewsbury Street, optional pig boss 1). A
// slow, heavy, braised pork-belly sovereign who rules the pork house
// with heat and weight. Combat identity: braised pork. The player
// reads marked ground and a rolling charge: a delayed slam, a
// widening grease slick, and a rolling roast.
//   BRAISED IMPACT: a circle (radius 2.0) is marked on the target at
//     Telegraph. At Execute tick 30 it bursts (30 damage).
//     Counterplay: leave the marked circle before it bursts.
//   FAT RENDER: a grease slick widens around the Emperor during the
//     120-tick execution (radius 1.0 growing to 3.0). Anyone inside is
//     hit once (10 damage). Counterplay: step out of the slick.
//   ROLLING ROAST: the Emperor rolls toward the target's marked spot
//     at 0.12/tick during the 90-tick execution. Contact hits once
//     (25 damage). Counterplay: stay off the roll line.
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
enum class ChashuAttack { BraisedImpact, FatRender, RollingRoast };
struct ChashuEmperor {
 BossState state{BossState::Approach};
 ChashuAttack attack{ChashuAttack::BraisedImpact};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x43484153u}; // "CHAS"
 // Braised Impact: the marked circle (radius 2.0) around the target.
 float impactX{}, impactZ{};
 bool impactMarked{};
 // Rolling Roast: the marked spot the Emperor rolls toward.
 float rollX{}, rollZ{};
 // Suction: the Chashu Emperor has none (the encounter reads these members).
 float suctionX{}, suctionZ{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 // Registry timings (telegraph / execute / recovery, in ticks).
 static int telegraphTicks(ChashuAttack a) {
  switch(a) {
   case ChashuAttack::BraisedImpact: return 60;
   case ChashuAttack::FatRender: return 45;
   case ChashuAttack::RollingRoast: return 60;
  }
  return 60;
 }
 static int executeTicks(ChashuAttack a) {
  switch(a) {
   case ChashuAttack::BraisedImpact: return 60;
   case ChashuAttack::FatRender: return 120;
   case ChashuAttack::RollingRoast: return 90;
  }
  return 60;
 }
 static int recoveryTicks(ChashuAttack a) {
  switch(a) {
   case ChashuAttack::BraisedImpact: return 60;
   case ChashuAttack::FatRender: return 45;
   case ChashuAttack::RollingRoast: return 45;
  }
  return 45;
 }
 // The grease slick radius during Fat Render: 1.0 at execute tick 0,
 // widening to 3.0 at the end of the 120-tick execution.
 float renderRadius() const {
  if(attack!=ChashuAttack::FatRender) return 0;
  return 1.f+2.f*std::clamp(static_cast<float>(elapsed)/120.f,0.f,1.f);
 }
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Single-phase boss: no HP-threshold phase change (the Golden Chicken's
 // syncPhaseToHealth drives its Phoenix/Poltriumph transitions; Susano M9).
 void syncPhaseToHealth(int,int) {}
 void defeat() { state=BossState::Defeated; impact=false; impactMarked=false; }
 bool stuns() const { return false; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==ChashuAttack::BraisedImpact) {
   return impactMarked && distance2(px,pz,impactX,impactZ)<=4.f;
  }
  if(attack==ChashuAttack::FatRender) {
   const float r=renderRadius();
   return distance2(px,pz,x,z)<=r*r;
  }
  if(attack==ChashuAttack::RollingRoast) {
   return distance2(px,pz,x,z)<=2.25f;
  }
  return false;
 }
 int damage() const {
  switch(attack) {
   case ChashuAttack::BraisedImpact: return 30;
   case ChashuAttack::FatRender: return 10;
   case ChashuAttack::RollingRoast: return 25;
  }
  return 0;
 }
 void step(const std::array<CombatantView,4>& players);
};
inline ChashuAttack chashuSelectAttack(ChashuEmperor& w,const std::array<CombatantView,4>& players,int tgt,ChashuAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { ChashuAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](ChashuAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(ChashuEmperor::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f, near=td<3.f;
 add(ChashuAttack::BraisedImpact,near?5:3);
 add(ChashuAttack::FatRender,far?4:3);
 add(ChashuAttack::RollingRoast,far?5:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return ChashuAttack::BraisedImpact;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 ChashuAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void ChashuEmperor::step(const std::array<CombatantView,4>& players) {
 impact=false;
 if(state==BossState::Defeated) return;
 std::array<int,4> alive{}; int count=0;
 for(int i=0;i<4;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  // Slow and heavy: walks toward the nearest player.
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d>2.5f) { x=std::clamp(x+dx/d*.03f,kMinX,kMaxX); z=std::clamp(z+dz/d*.03f,kMinZ,kMaxZ); }
  if(--timer<=0) {
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   ChashuAttack last=attack;
   attack=chashuSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==ChashuAttack::BraisedImpact) {
    impactX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    impactZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    impactMarked=true;
   } else if(attack==ChashuAttack::RollingRoast) {
    rollX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    rollZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) { state=BossState::Execute; elapsed=0; timer=executeTicks(attack); }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==ChashuAttack::BraisedImpact) {
   // At execute tick 30 the marked circle bursts (radius 2.0, one tick).
   // (Mid-execution: the final execute tick already transitions to
   // Recovery, which would clear the burst before the encounter reads it.)
   if(elapsed==30) { impact=true; hitMask=0; }
   else impact=false;
  } else if(attack==ChashuAttack::FatRender) {
   // The grease slick is live for the whole execution; the hit mask
   // keeps it to one hit per player per render.
   impact=true;
  } else { // RollingRoast
   // The Emperor rolls toward the marked spot; contact hits once per
   // player per roll (the hit mask). He stops when he arrives.
   impact=true;
   float dx=rollX-x,dz=rollZ-z,d=std::sqrt(dx*dx+dz*dz);
   if(d>.12f) { x=std::clamp(x+dx/d*.12f,kMinX,kMaxX); z=std::clamp(z+dz/d*.12f,kMinZ,kMaxZ); }
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; impactMarked=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

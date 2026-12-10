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
// PIG-01 (Three Boars of the Zodiac): the Fire Boar, 丁亥 hinoto-i,
// Yin Fire Boar, the 24th combination of the sixty-year cycle (2007).
// The combination is verified tradition; the Emperor himself and his
// fire powers are original invention (see docs/three_boars.md). His
// difficulty is mechanics-first: a HEAT gauge (0-3) with four states,
// Simmer / Warm / Boil / Overheat. Heat rises by 1 every time an attack
// completes, and only a fully-charged egg cools him (1 heat per charged
// hit; uncharged eggs never cool). As the heat rises his attacks come
// faster: the Impact bursts earlier (30 -> 25 -> 20 -> 15), the Render
// widens sooner (120 -> 90 -> 60 -> 30 ticks to full width), the Roast
// rolls faster (0.12 -> 0.15 -> 0.18 -> 0.21). At Overheat he vents:
// eggs deal +50% damage, the payoff for letting him run hot (or for
// surviving the fastest attacks). Damage numbers never change with
// heat, the solo HP stays 550, and he still never stuns, poisons, or
// grabs: no one-shot, no stun chain, no long invulnerability. The
// player controls the pace: charge eggs to keep him cool and safe, or
// let him overheat and burn him down in the vent window.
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
// Heat states (PIG-01). The value IS the heat level (0-3).
enum class ChashuHeat { Simmer=0, Warm=1, Boil=2, Overheat=3 };
struct ChashuEmperor {
 BossState state{BossState::Approach};
 ChashuAttack attack{ChashuAttack::BraisedImpact};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x43484153u}; // "CHAS"
 // Heat gauge (PIG-01): 0 Simmer, 1 Warm, 2 Boil, 3 Overheat. Rises by
 // 1 when an attack completes, falls by 1 per charged-egg hit.
 int heat{};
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
 // --- Heat effects (PIG-01). All take the CURRENT heat; heat 0 is the
 // pre-PIG-01 behavior exactly, so the M6 suites still pass unchanged.
 ChashuHeat heatState() const { return static_cast<ChashuHeat>(std::clamp(heat,0,3)); }
 // Braised Impact bursts at execute tick 30 - 5*heat (30/25/20/15).
 int impactBurstTick() const { return 30-5*std::clamp(heat,0,3); }
 // Fat Render reaches full width over 120 - 30*heat ticks (120/90/60/30).
 int renderDurationTicks() const { return 120-30*std::clamp(heat,0,3); }
 // Rolling Roast speed: 0.12 + 0.03*heat per tick.
 float rollSpeed() const { return .12f+.03f*static_cast<float>(std::clamp(heat,0,3)); }
 // Overheat vent: eggs deal +50% while the Emperor is overheated.
 // The multiplier is read before the hit cools him (see onEggHit), so
 // the cooling egg still gets the vent bonus.
 int eggDamageTaken(int baseDamage,bool) const {
  if(baseDamage<=0) return 0; // corrupt damage never heals (pigs depth 4)
  if(heatState()==ChashuHeat::Overheat) return static_cast<int>(std::min(2147483647LL,static_cast<long long>(baseDamage)*3/2));
  return baseDamage;
 }
 // Only a fully-charged egg cools him: a full ladle of cold broth.
 // Uncharged eggs never cool. Called by the encounter after the hit.
 void onEggHit(bool fullCharge) { if(fullCharge) heat=std::max(0,heat-1); }
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 // The grease slick radius during Fat Render: 1.0 at execute tick 0,
 // widening to 3.0 at the end of the (heat-shortened) execution.
 float renderRadius() const {
  if(attack!=ChashuAttack::FatRender) return 0;
  return 1.f+2.f*std::clamp(static_cast<float>(elapsed)/static_cast<float>(renderDurationTicks()),0.f,1.f);
 }
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Single-phase boss: no HP-threshold phase change (the Golden Chicken's
 // syncPhaseToHealth drives its Phoenix/Poltriumph transitions; Susano M9).
 void syncPhaseToHealth(int,int) {}
 void defeat() { state=BossState::Defeated; impact=false; impactMarked=false; heat=0; }
 bool stuns() const { return false; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(!std::isfinite(px) || !std::isfinite(pz) || !std::isfinite(x) || !std::isfinite(z)) return false;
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
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. The impact mark is placed at telegraph entry; impactMarked
 // gates the circle so a stale mark from a previous attack never draws.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(impactX) || !std::isfinite(impactZ)) return out;
  if(attack==ChashuAttack::BraisedImpact && impactMarked) out.add({ZoneKind::Circle,false,impactX,impactZ,2.f});
  else if(attack==ChashuAttack::FatRender) out.add({ZoneKind::Circle,false,x,z,renderRadius()});
  else if(attack==ChashuAttack::RollingRoast) out.add({ZoneKind::Circle,false,x,z,1.5f});
  return out;
 }
 int damage() const {
  switch(attack) {
   case ChashuAttack::BraisedImpact: return 30;
   case ChashuAttack::FatRender: return 10;
   case ChashuAttack::RollingRoast: return 20; // balance pass 2026-12-09: stochastic solo win rate 3/8
  }
  return 0;
 }
 void step(const std::array<CombatantView,12>& players);
};
inline ChashuAttack chashuSelectAttack(ChashuEmperor& w,const std::array<CombatantView,12>& players,int tgt,ChashuAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { ChashuAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](ChashuAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 if(tgt<0 || tgt>=12) return ChashuAttack::BraisedImpact; // corrupt target reads no player (pigs depth 4)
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
inline void ChashuEmperor::step(const std::array<CombatantView,12>& players) {
 impact=false;
 if(state==BossState::Defeated) return;
 // Pigs depth 4: corrupt state fails closed. A non-finite body
 // repairs to spawn, a corrupt attack/state resets to Approach
 // instead of executing as Rolling Roast, and the clocks saturate
 // instead of overflowing on decrement/increment.
 if(!std::isfinite(x) || !std::isfinite(z)) { x=0; z=-2; }
 if(attack!=ChashuAttack::BraisedImpact && attack!=ChashuAttack::FatRender && attack!=ChashuAttack::RollingRoast) { attack=ChashuAttack::BraisedImpact; state=BossState::Approach; timer=60; }
 if(state!=BossState::Approach && state!=BossState::Telegraph && state!=BossState::Execute && state!=BossState::Recovery) { state=BossState::Approach; timer=60; }
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); heat=std::clamp(heat,0,3);
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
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
   // At the heat-adjusted execute tick the marked circle bursts
   // (radius 2.0, one tick). (Mid-execution: the final execute tick
   // already transitions to Recovery, which would clear the burst
   // before the encounter reads it.)
   if(elapsed==impactBurstTick()) { impact=true; hitMask=0; }
   else impact=false;
  } else if(attack==ChashuAttack::FatRender) {
   // The grease slick is live for the whole execution; the hit mask
   // keeps it to one hit per player per render.
   impact=true;
  } else { // RollingRoast
   // The Emperor rolls toward the marked spot; contact hits once per
   // player per roll (the hit mask). He stops when he arrives. The
   // roll speed follows the heat (PIG-01).
   impact=true;
   float dx=rollX-x,dz=rollZ-z,d=std::sqrt(dx*dx+dz*dz);
   const float speed=rollSpeed();
   if(d>speed) { x=std::clamp(x+dx/d*speed,kMinX,kMaxX); z=std::clamp(z+dz/d*speed,kMinZ,kMaxZ); }
  }
  if(--timer<=0) {
   // The attack completes: the Emperor runs hotter (PIG-01), capped
   // at Overheat. Charged eggs are the only way back down.
   heat=std::min(3,heat+1);
   state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; impactMarked=false;
  }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

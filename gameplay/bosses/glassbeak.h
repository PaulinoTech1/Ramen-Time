// Glassbeak (Worcester Common, regional chicken 3). A chicken made of
// living glass, refracting the Common's light into sharp lines. Combat
// identity: refraction. The player reads light and lines: a sweeping
// fracture, blinking prism jumps, and a shattering path.
//   FRACTURED HORIZON: a fracture line sweeps across the arena from
//     z=-4 to z=4.5 over the execution (18 damage, band half-width 0.75).
//     Counterplay: stay ahead of or behind the moving line; each player
//     is hit at most once per sweep.
//   PRISM WALK: the Glassbeak blinks between three prism points in the
//     arena, flashing as it lands (0 damage, stuns within 2.0).
//     Counterplay: keep clear of the prism points while it walks.
//   SHATTERED PATH: five glass shards erupt along the line from the boss
//     toward the target. At execute tick 45 they shatter (18 damage,
//     radius 1.0 each). Counterplay: step off the line before it breaks.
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
enum class GlassAttack { FracturedHorizon, PrismWalk, ShatteredPath };
struct Glassbeak {
 BossState state{BossState::Approach};
 GlassAttack attack{GlassAttack::FracturedHorizon};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x474c4153u}; // "GLAS"
 // Fractured Horizon: the sweeping line (band half-width 0.75).
 float sweepZ{-4.f};
 // Prism Walk: the three prism points and the current one.
 static constexpr float kPrismX[3]{-4.f,0.f,4.f};
 static constexpr float kPrismZ[3]{-2.f,2.f,-2.f};
 int prismIndex{};
 // Shattered Path: five shards along the boss-to-target line.
 float shardX[5]{}, shardZ[5]{};
 bool shardBurst{};
 // Suction: the Glassbeak has none (the encounter reads these members).
 float suctionX{}, suctionZ{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 // Registry timings (telegraph / execute / recovery, in ticks).
 static int telegraphTicks(GlassAttack a) {
  switch(a) {
   case GlassAttack::FracturedHorizon: return 60;
   case GlassAttack::PrismWalk: return 45;
   case GlassAttack::ShatteredPath: return 60;
  }
  return 60;
 }
 static int executeTicks(GlassAttack a) {
  switch(a) {
   case GlassAttack::FracturedHorizon: return 90;
   case GlassAttack::PrismWalk: return 60;
   case GlassAttack::ShatteredPath: return 90;
  }
  return 90;
 }
 static int recoveryTicks(GlassAttack a) {
  switch(a) {
   case GlassAttack::FracturedHorizon: return 45;
   case GlassAttack::PrismWalk: return 30;
   case GlassAttack::ShatteredPath: return 45;
  }
  return 45;
 }
 // The Glassbeak has no egg-consumable mechanic.
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Egg hooks (PIG-01): this boss takes no egg modifiers and
 // ignores egg hits; only the Chashu Emperor uses them.
 int eggDamageTaken(int d,bool) const { return d; }
 void onEggHit(bool) {}
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 // Single-phase boss: no HP-threshold phase change (the Golden Chicken's
 // syncPhaseToHealth drives its Phoenix/Poltriumph transitions; Susano M9).
 void syncPhaseToHealth(int,int) {}
 void defeat() { state=BossState::Defeated; impact=false; shardBurst=false; }
 bool stuns() const { return state==BossState::Execute && attack==GlassAttack::PrismWalk; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==GlassAttack::FracturedHorizon) {
   const float dz=pz-sweepZ;
   return dz*dz<=.5625f;
  }
  if(attack==GlassAttack::PrismWalk) {
   return distance2(px,pz,x,z)<=4.f;
  }
  if(attack==GlassAttack::ShatteredPath) {
   if(!shardBurst) return false;
   for(int i=0;i<5;i++) if(distance2(px,pz,shardX[i],shardZ[i])<=1.f) return true;
   return false;
  }
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. shardBurst flips at the impact tick and is ignored here: the
 // placed shards ARE the telegraph.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==GlassAttack::FracturedHorizon) out.add({ZoneKind::BarZ,false,0.f,sweepZ,.75f});
  else if(attack==GlassAttack::PrismWalk) out.add({ZoneKind::Circle,false,x,z,2.f});
  else if(attack==GlassAttack::ShatteredPath) for(int i=0;i<5;i++) out.add({ZoneKind::Circle,false,shardX[i],shardZ[i],1.f});
  return out;
 }
 int damage() const {
  switch(attack) {
   case GlassAttack::FracturedHorizon: return 18;
   case GlassAttack::PrismWalk: return 0;
   case GlassAttack::ShatteredPath: return 18;
  }
  return 0;
 }
 void step(const std::array<CombatantView,12>& players);
};
inline GlassAttack glassSelectAttack(Glassbeak& w,const std::array<CombatantView,12>& players,int tgt,GlassAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { GlassAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](GlassAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(Glassbeak::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f, near=td<3.f;
 add(GlassAttack::FracturedHorizon,far?4:3);
 add(GlassAttack::PrismWalk,near?5:3);
 add(GlassAttack::ShatteredPath,far?5:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return GlassAttack::FracturedHorizon;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 GlassAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void Glassbeak::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=GlassAttack::FracturedHorizon;
 if(!std::isfinite(x)) x=0; if(!std::isfinite(z)) z=-2; if(!std::isfinite(height)) height=0;
 if(!std::isfinite(directionX)) directionX=0; if(!std::isfinite(directionZ)) directionZ=1;
 x=std::clamp(x,kMinX,kMaxX); z=std::clamp(z,kMinZ,kMaxZ); height=std::clamp(height,0.f,10.f);
 if(state==BossState::Defeated) return;
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  // Skittish and bright: walks toward the nearest player.
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d>2.5f) { x=std::clamp(x+dx/d*.05f,kMinX,kMaxX); z=std::clamp(z+dz/d*.05f,kMinZ,kMaxZ); }
  if(--timer<=0) {
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   GlassAttack last=attack;
   attack=glassSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==GlassAttack::FracturedHorizon) {
    sweepZ=-4.f;
   } else if(attack==GlassAttack::PrismWalk) {
    prismIndex=0;
   } else { // ShatteredPath
    // Five shards along the boss-to-target line, 1.5 apart from 1.5 out.
    shardBurst=false;
    for(int i=0;i<5;i++) {
     const float shardDistance=1.5f+1.5f*static_cast<float>(i);
     shardX[i]=std::clamp(x+directionX*shardDistance,kMinX,kMaxX);
     shardZ[i]=std::clamp(z+directionZ*shardDistance,kMinZ,kMaxZ);
    }
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
   if(attack==GlassAttack::FracturedHorizon) { hitMask=0; sweepZ=-4.f; }
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==GlassAttack::FracturedHorizon) {
   // The line sweeps from z=-4 to z=4.5 over the 90-tick execution.
   sweepZ=-4.f+8.5f*static_cast<float>(elapsed)/90.f;
   impact=true;
  } else if(attack==GlassAttack::PrismWalk) {
   // Blink to the next prism point at ticks 1, 21, 41; the flash stuns
   // within 2.0 for that tick only (the hit mask resets per blink).
   if(elapsed==1 || elapsed==21 || elapsed==41) {
    prismIndex=(prismIndex+1)%3;
    x=kPrismX[static_cast<std::size_t>(prismIndex)];
    z=kPrismZ[static_cast<std::size_t>(prismIndex)];
    hitMask=0; impact=true;
   } else impact=false;
  } else { // ShatteredPath
   // At execute tick 45 the shards shatter (radius 1.0 each).
   if(elapsed==45) { shardBurst=true; impact=true; hitMask=0; }
   else impact=false;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; shardBurst=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

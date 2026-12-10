// The Kettle Warden (Canal District, regional chicken 1). An enormous
// chicken obsessed with pressure, temperature, and cooking efficiency.
// It patrols a pressure-cooked-broth restaurant; its feathers resemble
// overlapping metallic plates; its movements are heavy and deliberate.
// Combat identity: pressure manipulation. The player manages pressure
// buildup and arena ventilation.
//   PRESSURE DEBT: three floor panels are marked. After the telegraph,
//     unvented panels release steam bursts (20 damage, radius 1.5).
//     Counterplay: throw an egg at a marked panel to vent it safely.
//   VACUUM SNAP: a suction zone pulls loose eggs toward it, then the
//     Warden releases a directed burst (15 damage) toward the nearest
//     player. Counterplay: avoid the suction region; do not stand in the
//     burst line.
//   BOILER FATIGUE: the Warden strikes a cooking vessel three times.
//     The third strike ruptures it (25 damage, radius 3). Counterplay:
//     reposition before the vessel fails.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. It exposes
// the same interface the Arena expects (step, danger, damage, stuns,
// poisons, grabs, defeat), so a future Arena generalization can hold it
// directly; today it runs inside gameplay/boss_encounter.h.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class KettleAttack { PressureDebt, VacuumSnap, BoilerFatigue };
struct KettleWarden {
 BossState state{BossState::Approach};
 KettleAttack attack{KettleAttack::PressureDebt};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x4b455454u}; // "KETT"
 // Pressure Debt: three marked floor panels.
 float panelX[3]{}, panelZ[3]{};
 bool panelVented[3]{}, panelBurst[3]{};
 int panelCount{};
 // Vacuum Snap: suction zone, then a directed burst.
 float suctionX{}, suctionZ{};
 float burstDirX{}, burstDirZ{};
 bool burstFired{};
 // Boiler Fatigue: the vessel and its stress (0-3 strikes).
 float vesselX{0}, vesselZ{-3.5f};
 int vesselStress{};
 bool vesselRuptured{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static int telegraphTicks(KettleAttack a) {
  switch(a) {
   case KettleAttack::PressureDebt: return 60;
   case KettleAttack::VacuumSnap: return 45;
   case KettleAttack::BoilerFatigue: return 90;
  }
  return 60;
 }
 static int executeTicks(KettleAttack a) {
  switch(a) {
   case KettleAttack::PressureDebt: return 90;
   case KettleAttack::VacuumSnap: return 60;
   case KettleAttack::BoilerFatigue: return 90;
  }
  return 60;
 }
 static int recoveryTicks() { return 60; }
 // Vent a marked panel (called by the encounter when an egg passes over
 // it). A vented panel does not burst. Returns true when a panel vented.
 int panels() const { return std::clamp(panelCount,0,3); } // boss depth 6: corrupt count indexed past the panel arrays
 bool ventPanelAt(float ex,float ez) {
  for(int i=0;i<panels();i++) {
   if(panelVented[i] || panelBurst[i]) continue;
   if(distance2(ex,ez,panelX[i],panelZ[i])<=1.f) { panelVented[i]=true; return true; }
  }
  return false;
 }
 void defeat() { state=BossState::Defeated; impact=false; }
 bool stuns() const { return false; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==KettleAttack::PressureDebt) {
   for(int i=0;i<panels();i++) if(panelBurst[i] && distance2(px,pz,panelX[i],panelZ[i])<=2.25f) return true;
   return false;
  }
  if(attack==KettleAttack::VacuumSnap) {
   // The directed burst: a cone from the Warden toward the burst direction.
   float dx=px-x,dz=pz-z,d2=dx*dx+dz*dz,dot=dx*burstDirX+dz*burstDirZ;
   return d2<=36 && dot>=0 && dot*dot>=.68f*d2;
  }
  if(attack==KettleAttack::BoilerFatigue) {
   return vesselRuptured && distance2(px,pz,vesselX,vesselZ)<=9.f;
  }
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. Panels show while unvented (a vented panel cannot burst). The
 // vacuum burst shows its bounding disc until the burst fires, then the
 // cone: burstDir is set at the burst tick, and the stored direction from
 // a previous burst is stale and must never be drawn.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==KettleAttack::PressureDebt) {
   for(int i=0;i<panels();i++) if(!panelVented[i]) out.add({ZoneKind::Circle,false,panelX[i],panelZ[i],1.5f});
  } else if(attack==KettleAttack::VacuumSnap) {
   if(burstFired) out.add({ZoneKind::Cone,false,x,z,6.f,burstDirX,burstDirZ,.68f});
   else out.add({ZoneKind::Circle,false,x,z,6.f});
  } else if(attack==KettleAttack::BoilerFatigue) {
   out.add({ZoneKind::Circle,false,vesselX,vesselZ,3.f});
  }
  return out;
 }
 int damage() const {
  switch(attack) {
   case KettleAttack::PressureDebt: return 20;
   case KettleAttack::VacuumSnap: return 15;
   case KettleAttack::BoilerFatigue: return 25;
  }
  return 0;
 }
 // The suction zone pulls loose eggs. The encounter calls this each tick
 // during a Vacuum Snap Execute to redirect egg velocities toward the zone.
 bool suctionActive() const { return state==BossState::Execute && attack==KettleAttack::VacuumSnap && !burstFired; }
 // Egg hooks (PIG-01): this boss takes no egg modifiers and
 // ignores egg hits; only the Chashu Emperor uses them.
 int eggDamageTaken(int d,bool) const { return d; }
 void onEggHit(bool) {}
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 // Single-phase boss: no HP-threshold phase change (the Golden Chicken's
 // syncPhaseToHealth drives its Phoenix/Poltriumph transitions; Susano M9).
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline KettleAttack kettleSelectAttack(KettleWarden& w,const std::array<CombatantView,12>& players,int tgt,KettleAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { KettleAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](KettleAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(KettleWarden::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f, near=td<3.f;
 add(KettleAttack::PressureDebt,near?5:3);
 add(KettleAttack::VacuumSnap,far?5:3);
 add(KettleAttack::BoilerFatigue,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return KettleAttack::PressureDebt;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 KettleAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void KettleWarden::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=KettleAttack::PressureDebt;
 if(!std::isfinite(x)) x=0; if(!std::isfinite(z)) z=-2; if(!std::isfinite(height)) height=0;
 if(!std::isfinite(directionX)) directionX=0; if(!std::isfinite(directionZ)) directionZ=1;
 x=std::clamp(x,kMinX,kMaxX); z=std::clamp(z,kMinZ,kMaxZ); height=std::clamp(height,0.f,10.f);
 if(state==BossState::Defeated) return;
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  // Heavy and deliberate: walk slowly toward the nearest player.
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d>2.5f) { x=std::clamp(x+dx/d*.03f,kMinX,kMaxX); z=std::clamp(z+dz/d*.03f,kMinZ,kMaxZ); }
  if(--timer<=0) {
   // Select a target (nearest player) and an attack.
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   KettleAttack last=attack;
   attack=kettleSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==KettleAttack::PressureDebt) {
    // Three panels around the target player (one on them, two offset).
    panelCount=3;
    const float off[3][2]={{0,0},{2.5f,0},{-2.5f,0}};
    for(int i=0;i<3;i++) {
     panelX[i]=std::clamp(players[static_cast<std::size_t>(tgt)].x+off[i][0],kMinX,kMaxX);
     panelZ[i]=std::clamp(players[static_cast<std::size_t>(tgt)].z+off[i][1],kMinZ,kMaxZ);
     panelVented[i]=false; panelBurst[i]=false;
    }
   } else if(attack==KettleAttack::VacuumSnap) {
    suctionX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    suctionZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    burstFired=false;
   } else { // BoilerFatigue
    // Phase 3: the vessel ruptures at the target, not at a fixed back-wall
    // point no player ever stands on (0 hits in 174 Phase 0 runs).
    vesselX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    vesselZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    vesselStress=0; vesselRuptured=false;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) { state=BossState::Execute; elapsed=0; timer=executeTicks(attack); }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==KettleAttack::PressureDebt) {
   // At execute tick 60 the unvented panels burst (steam, radius 1.5).
   if(elapsed==60) {
    for(int i=0;i<panels();i++) if(!panelVented[i]) panelBurst[i]=true;
    impact=true; hitMask=0;
   } else impact=false;
   if(elapsed>=61) impact=false;
  } else if(attack==KettleAttack::VacuumSnap) {
   // At execute tick 45 the collected pressure releases as a directed burst.
   if(elapsed==45 && !burstFired) {
    burstFired=true;
    // Aim the burst at the nearest living player.
    int tgt=target; float best=1e9f;
    for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
    float dx=players[static_cast<std::size_t>(tgt)].x-x,dz=players[static_cast<std::size_t>(tgt)].z-z,d=std::sqrt(dx*dx+dz*dz);
    burstDirX=d>.001f?dx/d:directionX; burstDirZ=d>.001f?dz/d:directionZ;
    impact=true; hitMask=0;
   } else impact=false;
  } else { // BoilerFatigue
   // Three strikes (ticks 20, 40, 60); the third ruptures the vessel.
   if(elapsed==20 || elapsed==40) { ++vesselStress; impact=false; }
   else if(elapsed==60) { ++vesselStress; vesselRuptured=true; impact=true; hitMask=0; }
   else impact=false;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(); impact=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

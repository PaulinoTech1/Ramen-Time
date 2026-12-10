// The Census Hen (Downtown Worcester, regional chicken 2). A meticulous
// chicken auditor with a ledger, a stamp, and an unshakeable belief that
// every bowl must be counted. Combat identity: audit. The player manages
// paperwork hazards: a stun zone, a payable debt, and poison tape.
//   TEMPORARY AUDIT: a circular audit zone is marked on the target. During
//     the long execution the zone stuns anyone inside it (0 damage).
//     Counterplay: leave the marked circle before the audit closes.
//   UNPAID BALANCE: a debt orb appears on the target. If it is still
//     unpaid at execute tick 30 it detonates (25 damage, radius 2.0).
//     Counterplay: throw an egg at the orb to pay the balance safely.
//   RED TAPE: two tape bands are laid across the target's line. During
//     the execution anyone inside a band is poisoned (0 direct damage).
//     Counterplay: step out of the bands; the poison is one dose.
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
enum class CensusAttack { TemporaryAudit, UnpaidBalance, RedTape };
struct CensusHen {
 BossState state{BossState::Approach};
 CensusAttack attack{CensusAttack::TemporaryAudit};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x43454e53u}; // "CENS"
 // Temporary Audit: the marked circle (radius 2.0) around the target.
 float auditX{}, auditZ{};
 bool auditActive{};
 // Unpaid Balance: the debt orb. An egg within 1.0 pays it.
 float debtX{}, debtZ{};
 bool debtArmed{}, debtSettled{};
 // Red Tape: two poison bands, centered at tapeZ[0]/tapeZ[1], half-width 0.6.
 float tapeZ[2]{};
 bool tapeActive{};
 // Suction: the Census Hen has none (the encounter reads these members).
 float suctionX{}, suctionZ{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 // Registry timings (telegraph / execute / recovery, in ticks).
 static int telegraphTicks(CensusAttack a) {
  switch(a) {
   case CensusAttack::TemporaryAudit: return 30;
   case CensusAttack::UnpaidBalance: return 45;
   case CensusAttack::RedTape: return 45;
  }
  return 45;
 }
 static int executeTicks(CensusAttack a) {
  switch(a) {
   case CensusAttack::TemporaryAudit: return 180;
   case CensusAttack::UnpaidBalance: return 60;
   case CensusAttack::RedTape: return 90;
  }
  return 60;
 }
 static int recoveryTicks(CensusAttack a) {
  switch(a) {
   case CensusAttack::TemporaryAudit: return 30;
   case CensusAttack::UnpaidBalance: return 30;
   case CensusAttack::RedTape: return 45;
  }
  return 30;
 }
 // Pay the balance: an egg over the unpaid orb settles the debt, so it
 // never detonates. Returns true when the egg is consumed by the mechanic.
 bool ventPanelAt(float ex,float ez) {
  if(attack!=CensusAttack::UnpaidBalance || !debtArmed || debtSettled) return false;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return false;
  if(distance2(ex,ez,debtX,debtZ)<=1.f) { debtSettled=true; return true; }
  return false;
 }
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
 void defeat() { state=BossState::Defeated; impact=false; auditActive=false; tapeActive=false; }
 bool stuns() const { return state==BossState::Execute && attack==CensusAttack::TemporaryAudit; }
 bool poisons() const { return state==BossState::Execute && attack==CensusAttack::RedTape; }
 bool grabs() const { return false; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==CensusAttack::TemporaryAudit) {
   return auditActive && distance2(px,pz,auditX,auditZ)<=4.f;
  }
  if(attack==CensusAttack::UnpaidBalance) {
   return debtArmed && !debtSettled && distance2(px,pz,debtX,debtZ)<=4.f;
  }
  if(attack==CensusAttack::RedTape) {
   if(!tapeActive) return false;
   for(int i=0;i<2;i++) { const float dz=pz-tapeZ[i]; if(dz*dz<=.36f) return true; }
   return false;
  }
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. The flags are set at telegraph entry and cleared at recovery,
 // so gating on them shows the zone for the whole warning window.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==CensusAttack::TemporaryAudit && auditActive) out.add({ZoneKind::Circle,false,auditX,auditZ,2.f});
  else if(attack==CensusAttack::UnpaidBalance && debtArmed && !debtSettled) out.add({ZoneKind::Circle,false,debtX,debtZ,2.f});
  else if(attack==CensusAttack::RedTape && tapeActive) {
   out.add({ZoneKind::BarZ,false,0.f,tapeZ[0],.6f});
   out.add({ZoneKind::BarZ,false,0.f,tapeZ[1],.6f});
  }
  return out;
 }
 int damage() const {
  switch(attack) {
   case CensusAttack::TemporaryAudit: return 0;
   case CensusAttack::UnpaidBalance: return 25;
   case CensusAttack::RedTape: return 0;
  }
  return 0;
 }
 void step(const std::array<CombatantView,12>& players);
};
inline CensusAttack censusSelectAttack(CensusHen& w,const std::array<CombatantView,12>& players,int tgt,CensusAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { CensusAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](CensusAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(CensusHen::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f, near=td<3.f;
 add(CensusAttack::TemporaryAudit,near?5:3);
 add(CensusAttack::UnpaidBalance,5); // Phase 3: the debt is Census's only damaging attack; it must fire often enough to threaten a stationary party (was 3 when near).
 add(CensusAttack::RedTape,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return CensusAttack::TemporaryAudit;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 CensusAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void CensusHen::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=CensusAttack::TemporaryAudit;
 if(!std::isfinite(x)) x=0; if(!std::isfinite(z)) z=-2; if(!std::isfinite(height)) height=0;
 if(!std::isfinite(directionX)) directionX=0; if(!std::isfinite(directionZ)) directionZ=1;
 x=std::clamp(x,kMinX,kMaxX); z=std::clamp(z,kMinZ,kMaxZ); height=std::clamp(height,0.f,10.f);
 if(state==BossState::Defeated) return;
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  // Brisk and bureaucratic: walks toward the nearest player.
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d>2.5f) { x=std::clamp(x+dx/d*.04f,kMinX,kMaxX); z=std::clamp(z+dz/d*.04f,kMinZ,kMaxZ); }
  if(--timer<=0) {
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   CensusAttack last=attack;
   attack=censusSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==CensusAttack::TemporaryAudit) {
    auditX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    auditZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    auditActive=true;
   } else if(attack==CensusAttack::UnpaidBalance) {
    // Phase 3: the debt sits 1.5 units off the target, perpendicular to
    // the boss's facing, on the arena-center side. The r=2 damage zone
    // still covers the standing target, but eggs spawned at the target
    // no longer auto-settle it: direct throws fly 1.5 units from the
    // settle point (radius 1.0), so settling takes deliberate aim (or a
    // teammate's egg), and standing still is no longer free.
    const float tx=players[static_cast<std::size_t>(tgt)].x, tz=players[static_cast<std::size_t>(tgt)].z;
    const float px=-directionZ, pz=directionX;
    const float c1x=tx+px*1.5f, c1z=tz+pz*1.5f, c2x=tx-px*1.5f, c2z=tz-pz*1.5f;
    const bool use1=(c1x*c1x+(c1z-.25f)*(c1z-.25f))<=(c2x*c2x+(c2z-.25f)*(c2z-.25f));
    debtX=std::clamp(use1?c1x:c2x,kMinX,kMaxX);
    debtZ=std::clamp(use1?c1z:c2z,kMinZ,kMaxZ);
    debtArmed=true; debtSettled=false;
   } else { // RedTape
    tapeZ[0]=std::clamp(players[static_cast<std::size_t>(tgt)].z-1.5f,kMinZ,kMaxZ);
    tapeZ[1]=std::clamp(players[static_cast<std::size_t>(tgt)].z+1.5f,kMinZ,kMaxZ);
    tapeActive=true;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) { state=BossState::Execute; elapsed=0; timer=executeTicks(attack); }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==CensusAttack::TemporaryAudit) {
   // The audit zone stuns for the whole execution; the hit mask (set by
   // the encounter) keeps it to one stun per player per audit.
   impact=true;
  } else if(attack==CensusAttack::UnpaidBalance) {
   // At execute tick 30 the unpaid balance detonates (radius 2.0).
   if(elapsed==30 && !debtSettled) { impact=true; hitMask=0; }
   else impact=false;
  } else { // RedTape
   // The tape bands poison for the whole execution; the hit mask keeps it
   // to one dose per player per taping.
   impact=true;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; auditActive=false; tapeActive=false; debtArmed=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

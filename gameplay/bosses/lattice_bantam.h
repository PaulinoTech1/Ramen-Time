// The Lattice Bantam (Worcester Polytechnic Institute, regional chicken
// 6, Fourteen Seals M4). A chicken engineer in a machine-shop apron,
// obsessed with finite elements, load paths, and tolerance stack-up. Its
// "web" is noodle lattice: it builds bridges out of noodles and demands
// a structural analysis of every bowl. It does not lure anyone; it
// calculates. The horror is engineering pedantry.
// Combat identity: structure and threads. The player reads the lattice
// and stands where the structure says to stand, not where the Bantam
// says to stand.
//   LOAD-BEARING ERROR: the Bantam lays three noodle beams (lanes, width
//     1.2) across the target's line. One beam is the load-bearing member:
//     it sags visibly (a shape tell, never color-only) and is chosen
//     deterministically by the LCG seed. At execute tick 60 the
//     load-bearing beam collapses (25 damage, once). The other two beams
//     hold. Counterplay: do not stand on the sagging beam. The beams are
//     fixed for the attack (the Bantam's lattice does not move).
//   KINEMATIC CHAIN: the Bantam extends a chain of three linked joints
//     (circles, radius 1.2) that sweeps across the arena in x from -6 to
//     +6 over the 120-tick execution (0.1/tick). Anyone in the chain's
//     path takes 18 damage, once per player per sweep via the encounter
//     hit mask. Counterplay: stay ahead of or behind the moving chain, or
//     step out of its row. The chain is marked, not color-only: the HUD
//     names it and the 3D view draws it as linked noodle joints.
//   TOLERANCE STACK: the Bantam marks three tolerance zones (circles,
//     radius 1.5) on the target's line. Each zone alone is within spec
//     and safe. Where two or more zones overlap, the errors stack and the
//     tolerance is exceeded: that overlap is dangerous. At execute tick
//     45 the stack-up zone discharges (15 damage, once). Counterplay:
//     stand where at most one zone covers you, or off the zones entirely.
//     The overlap is a shape (the lens where circles meet), not a color.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): load_bearing_error
// 75/90/60, kinematic_chain 60/120/45, tolerance_stack 60/90/45. It
// exposes the same interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Rail Conductor.
// Folklore: jorogumo, the spider of Edo-period tales that, after four
// hundred years, takes a woman's form and binds its victims in silk,
// first recorded in the 1677 collection Tonoigusa and fixed in print by
// Toriyama Sekien in 1776. Ramen Time keeps only the silk and the
// patience: its Bantam builds noodle bridges and demands a structural
// analysis of every bowl. The directive fences off the seductive-woman
// lure entirely (no lure, no older kanji meaning as a joke); the Bantam
// is a chicken engineer, and its web is noodle lattice. See
// ~/workspace/ramen-time-research/fourteen-seals-folklore.md (not in the
// repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class LatticeAttack { LoadBearingError, KinematicChain, ToleranceStack };
struct LatticeBantam {
 BossState state{BossState::Approach};
 LatticeAttack attack{LatticeAttack::LoadBearingError};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x4c415454u}; // "LATT"
 // Load-Bearing Error: three noodle beams (lane centers, width 1.2).
 // loadBeam is the index that sags and collapses.
 float beamX[3]{};
 int loadBeam{0};
 // Kinematic Chain: three linked joints (centers, radius 1.2) sweeping
 // in x. chainX is the center joint's x; chainZ is the row.
 float chainX{-6.f}, chainZ{};
 // Tolerance Stack: three tolerance zones (centers, radius 1.5).
 float zoneX[3]{}, zoneZ[3]{};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kBeamHalfWidth{.6f}, kJointRadius{1.2f}, kZoneRadius{1.5f};
 static int telegraphTicks(LatticeAttack a) {
  switch(a) {
   case LatticeAttack::LoadBearingError: return 75;
   case LatticeAttack::KinematicChain: return 60;
   case LatticeAttack::ToleranceStack: return 60;
  }
  return 60;
 }
 static int executeTicks(LatticeAttack a) {
  switch(a) {
   case LatticeAttack::LoadBearingError: return 90;
   case LatticeAttack::KinematicChain: return 120;
   case LatticeAttack::ToleranceStack: return 90;
  }
  return 90;
 }
 static int recoveryTicks(LatticeAttack a) {
  switch(a) {
   case LatticeAttack::LoadBearingError: return 60;
   case LatticeAttack::KinematicChain: return 45;
   case LatticeAttack::ToleranceStack: return 45;
  }
  return 45;
 }
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Egg hooks (PIG-01): this boss takes no egg modifiers and
 // ignores egg hits; only the Chashu Emperor uses them.
 int eggDamageTaken(int d,bool) const { return d; }
 void onEggHit(bool) {}
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 void defeat() { state=BossState::Defeated; impact=false; }
 bool stuns() const { return false; }
 bool poisons() const { return false; }
 bool grabs() const { return false; }
 bool onLoadBeam(float px) const {
  return std::abs(px-beamX[static_cast<std::size_t>(loadBeam)])<=kBeamHalfWidth;
 }
 bool inChain(float px,float pz) const {
  for(int i=-1;i<=1;i++) {
   if(distance2(px,pz,chainX+static_cast<float>(i)*2.f,chainZ)<=kJointRadius*kJointRadius) return true;
  }
  return false;
 }
 bool inStackUp(float px,float pz) const {
  int count=0;
  for(int i=0;i<3;i++) if(distance2(px,pz,zoneX[i],zoneZ[i])<=kZoneRadius*kZoneRadius) count++;
  return count>=2;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==LatticeAttack::LoadBearingError) return onLoadBeam(px);
  if(attack==LatticeAttack::KinematicChain) return inChain(px,pz);
  if(attack==LatticeAttack::ToleranceStack) return inStackUp(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. ToleranceStack draws the UNION of the three zones: danger()
 // requires a 2-of-3 overlap, and the overlap lens cannot be drawn with
 // boxes. The union overstates the danger, which is the fair direction.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==LatticeAttack::LoadBearingError) out.add({ZoneKind::BarX,false,beamX[static_cast<std::size_t>(loadBeam)],0.f,kBeamHalfWidth});
  else if(attack==LatticeAttack::KinematicChain) for(int i=-1;i<=1;i++) out.add({ZoneKind::Circle,false,chainX+static_cast<float>(i)*2.f,chainZ,kJointRadius});
  else if(attack==LatticeAttack::ToleranceStack) for(int i=0;i<3;i++) out.add({ZoneKind::Circle,false,zoneX[i],zoneZ[i],kZoneRadius});
  return out;
 }
 int damage() const {
  switch(attack) {
   case LatticeAttack::LoadBearingError: return 25;
   case LatticeAttack::KinematicChain: return 18;
   case LatticeAttack::ToleranceStack: return 15;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline LatticeAttack latticeSelectAttack(LatticeBantam& w,const std::array<CombatantView,12>& players,int tgt,LatticeAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { LatticeAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](LatticeAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(LatticeBantam::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(LatticeAttack::LoadBearingError,4);
 add(LatticeAttack::KinematicChain,far?4:3);
 add(LatticeAttack::ToleranceStack,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return LatticeAttack::LoadBearingError;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 LatticeAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void LatticeBantam::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=LatticeAttack::LoadBearingError;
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
   LatticeAttack last=attack;
   attack=latticeSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==LatticeAttack::LoadBearingError) {
    // Three beams on the target's line; the load-bearing beam (the one
    // that sags) is chosen by the LCG.
    const float cx=players[static_cast<std::size_t>(tgt)].x;
    beamX[0]=std::clamp(cx-3.f,kMinX,kMaxX);
    beamX[1]=std::clamp(cx,kMinX,kMaxX);
    beamX[2]=std::clamp(cx+3.f,kMinX,kMaxX);
    loadBeam=static_cast<int>(random()%3u);
   } else if(attack==LatticeAttack::KinematicChain) {
    // The chain starts at the west edge (-6) on the target's row.
    chainX=-6.f; chainZ=players[static_cast<std::size_t>(tgt)].z;
   } else { // ToleranceStack
    // Three zones on the target's line: the target, 1.5 left, 1.5 right.
    // Phase 3: at 3 apart the r=1.5 circles are tangent and the 2-of-3
    // overlap has zero area (0 hits ever); at 1.5 apart the overlap lens
    // covers the target and the attack can land.
    const float tx=players[static_cast<std::size_t>(tgt)].x, tz=players[static_cast<std::size_t>(tgt)].z;
    zoneX[0]=std::clamp(tx-directionZ*1.5f,kMinX,kMaxX); zoneZ[0]=std::clamp(tz+directionX*1.5f,kMinZ,kMaxZ);
    zoneX[1]=tx; zoneZ[1]=tz;
    zoneX[2]=std::clamp(tx+directionZ*1.5f,kMinX,kMaxX); zoneZ[2]=std::clamp(tz-directionX*1.5f,kMinZ,kMaxZ);
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
   if(attack==LatticeAttack::KinematicChain) {
    impact=true; hitMask=0; // the chain is live for the whole execute
   }
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==LatticeAttack::LoadBearingError) {
   // At execute tick 60 the load-bearing beam collapses (one application).
   if(elapsed==60) { impact=true; hitMask=0; }
   else impact=false;
   if(elapsed>=61) impact=false;
  } else if(attack==LatticeAttack::KinematicChain) {
   // The chain sweeps in x from -6 to +6 over the 120-tick execution.
   chainX=-6.f+static_cast<float>(elapsed)*0.1f;
   impact=true;
  } else { // ToleranceStack
   // At execute tick 45 the stack-up zone discharges (one application).
   if(elapsed==45) { impact=true; hitMask=0; }
   else impact=false;
   if(elapsed>=46) impact=false;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

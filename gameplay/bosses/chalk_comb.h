// The Chalk Comb (Clark University, regional chicken 5, Fourteen Seals
// M3). A kitsune trickster in a chalk-dusted academic gown, armed with a
// piece of chalk and a proof nobody asked for. It does not fight fair; it
// fights geometrically. Every attack is a false geometry: a shortcut that
// is longer than it looks, a detour that leads you astray, a proof with a
// step that does not follow.
// Combat identity: false geometry. The player reads the chalk on the
// floor and stands where the geometry says to stand, not where the fox
// says to stand.
//   TRIANGLE INEQUALITY: the fox draws a triangle (three marked points:
//     itself, the target, and a third point) and marks the shortcut, the
//     direct side from itself to the target, as a lane (width 1.2). At
//     execute tick 60 the shortcut discharges (22 damage, once). The
//     triangle inequality says the direct path is shortest; the fox's
//     chalk says otherwise, and the chalk is a lie. Counterplay: do not
//     stand on the direct line between the fox and the target. The lane is
//     fixed for the attack (the fox's chalk does not move).
//   NON-EUCLIDEAN DETOUR: the fox draws a chalk loop (a circle, radius
//     2.5) at the target's position. During the 60-tick execution anyone
//     inside the loop is led astray: the fox grabs them and shoves them
//     along its direction by 4 (0 damage, once per player per attack).
//     The classic kitsune trick, leading travellers astray, as a
//     displacement. Counterplay: step out of the loop. No control
//     inversion: the player's inputs are never remapped or reversed.
//   PROOF BY CONTRADICTION: the fox marks three steps (chalk circles,
//     radius 1.5) and claims a proof. One step is false: its chalk is
//     broken (a gap in the circle, a shape tell, never color-only). The
//     false step is chosen deterministically by the LCG seed. At execute
//     tick 30 the true steps discharge (15 damage, radius 1.5, once) and
//     the false step is safe, because the proof breaks there. Counterplay:
//     read the chalk, stand on the broken circle. The fox's intro names
//     the rule: "You divided by zero." / "THAT STEP WAS LEFT AS AN
//     EXERCISE."
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): triangle_inequality
// 75/90/45, non_euclidean_detour 45/60/30, proof_by_contradiction
// 60/60/45. It exposes the same interface the Arena expects, so it runs
// inside gameplay/boss_encounter.h like the Rail Conductor.
// Folklore: kitsune, the fox spirits of Japanese folklore, famed for
// shapeshifting and for leading travellers astray with illusions, a trick
// recorded in tales from the 9th-century Nihon Ryoki onward. The wild
// trickster foxes (yako / nogitsune) are the ones who enjoy the joke; the
// good foxes (zenko) serve the kami Inari as messengers. The Chalk Comb
// is firmly the second kind. The directive fences off Inari correctly:
// no shrine imagery, no fox statues as messengers, no sacred language, no
// femme-fatale seductress framing, no possession (kitsunetsuki) as a
// mechanic, and no claim that foxes are Inari. The "divided by zero"
// joke works because it makes the fox's own logic the punchline, not the
// tradition. See ~/workspace/ramen-time-research/fourteen-seals-folklore.md
// (not in the repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class ChalkAttack { TriangleInequality, NonEuclideanDetour, ProofByContradiction };
struct ChalkComb {
 BossState state{BossState::Approach};
 ChalkAttack attack{ChalkAttack::TriangleInequality};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x43484c4bu}; // "CHLK"
 // Triangle Inequality: the shortcut lane (boss to target), width 1.2.
 // The triangle's third vertex, for the drawn marker.
 float laneX0{}, laneZ0{}, laneX1{}, laneZ1{};
 float thirdX{}, thirdZ{};
 // Non-Euclidean Detour: the chalk loop (center, radius 2.5).
 float loopX{}, loopZ{};
 // Proof by Contradiction: three steps (centers, radius 1.5). falseStep
 // is the index whose chalk is broken (safe); the other two discharge.
 float stepX[3]{}, stepZ[3]{};
 int falseStep{0};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kLaneHalfWidth{.6f}, kLoopRadius{2.5f}, kStepRadius{1.5f};
 static int telegraphTicks(ChalkAttack a) {
  switch(a) {
   case ChalkAttack::TriangleInequality: return 75;
   case ChalkAttack::NonEuclideanDetour: return 45;
   case ChalkAttack::ProofByContradiction: return 60;
  }
  return 60;
 }
 static int executeTicks(ChalkAttack a) {
  switch(a) {
   case ChalkAttack::TriangleInequality: return 90;
   case ChalkAttack::NonEuclideanDetour: return 60;
   case ChalkAttack::ProofByContradiction: return 60;
  }
  return 60;
 }
 static int recoveryTicks(ChalkAttack a) {
  switch(a) {
   case ChalkAttack::TriangleInequality: return 45;
   case ChalkAttack::NonEuclideanDetour: return 30;
   case ChalkAttack::ProofByContradiction: return 45;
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
 // The Detour grabs (shoves) anyone inside the chalk loop during its
 // execution. The other attacks do not grab.
 bool grabs() const { return state==BossState::Execute && attack==ChalkAttack::NonEuclideanDetour; }
 bool onShortcut(float px,float pz) const {
  // Distance from (px,pz) to the segment (laneX0,laneZ0)-(laneX1,laneZ1).
  const float dx=laneX1-laneX0, dz=laneZ1-laneZ0;
  const float len2=dx*dx+dz*dz;
  if(len2<=0.0001f) return distance2(px,pz,laneX0,laneZ0)<=kLaneHalfWidth*kLaneHalfWidth;
  float t=((px-laneX0)*dx+(pz-laneZ0)*dz)/len2;
  t=std::clamp(t,0.f,1.f);
  const float cx=laneX0+t*dx, cz=laneZ0+t*dz;
  return distance2(px,pz,cx,cz)<=kLaneHalfWidth*kLaneHalfWidth;
 }
 bool inLoop(float px,float pz) const {
  return distance2(px,pz,loopX,loopZ)<=kLoopRadius*kLoopRadius;
 }
 bool onTrueStep(float px,float pz) const {
  for(int i=0;i<3;i++) {
   if(i==falseStep) continue;
   if(distance2(px,pz,stepX[i],stepZ[i])<=kStepRadius*kStepRadius) return true;
  }
  return false;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==ChalkAttack::TriangleInequality) return onShortcut(px,pz);
  if(attack==ChalkAttack::NonEuclideanDetour) return inLoop(px,pz);
  if(attack==ChalkAttack::ProofByContradiction) return onTrueStep(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. The shortcut is a segment, matching onShortcut's point-to-
 // segment test exactly.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==ChalkAttack::TriangleInequality) out.add({ZoneKind::Segment,false,laneX0,laneZ0,kLaneHalfWidth,laneX1,laneZ1});
  else if(attack==ChalkAttack::NonEuclideanDetour) out.add({ZoneKind::Circle,false,loopX,loopZ,kLoopRadius});
  else if(attack==ChalkAttack::ProofByContradiction) for(int i=0;i<3;i++) out.add({ZoneKind::Circle,false,stepX[i],stepZ[i],kStepRadius});
  return out;
 }
 int damage() const {
  switch(attack) {
   case ChalkAttack::TriangleInequality: return 22;
   case ChalkAttack::NonEuclideanDetour: return 0;
   case ChalkAttack::ProofByContradiction: return 15;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline ChalkAttack chalkSelectAttack(ChalkComb& w,const std::array<CombatantView,12>& players,int tgt,ChalkAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { ChalkAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](ChalkAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(ChalkComb::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(ChalkAttack::TriangleInequality,4);
 add(ChalkAttack::NonEuclideanDetour,far?4:3);
 add(ChalkAttack::ProofByContradiction,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return ChalkAttack::TriangleInequality;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 ChalkAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void ChalkComb::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=ChalkAttack::TriangleInequality;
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
   ChalkAttack last=attack;
   attack=chalkSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==ChalkAttack::TriangleInequality) {
    // The shortcut lane runs from the fox to the target. The triangle's
    // third vertex sits perpendicular to that line, 3 units off.
    laneX0=x; laneZ0=z;
    laneX1=players[static_cast<std::size_t>(tgt)].x; laneZ1=players[static_cast<std::size_t>(tgt)].z;
    const float mx=(x+laneX1)/2, mz=(z+laneZ1)/2;
    thirdX=std::clamp(mx-directionZ*3.f,kMinX,kMaxX);
    thirdZ=std::clamp(mz+directionX*3.f,kMinZ,kMaxZ);
   } else if(attack==ChalkAttack::NonEuclideanDetour) {
    // The chalk loop is drawn at the target's feet.
    loopX=players[static_cast<std::size_t>(tgt)].x; loopZ=players[static_cast<std::size_t>(tgt)].z;
   } else { // ProofByContradiction
    // Three steps on the target's line: the target, 3 left, 3 right.
    // The false step (broken chalk) is chosen by the LCG.
    const float tx=players[static_cast<std::size_t>(tgt)].x, tz=players[static_cast<std::size_t>(tgt)].z;
    stepX[0]=std::clamp(tx-directionZ*3.f,kMinX,kMaxX); stepZ[0]=std::clamp(tz+directionX*3.f,kMinZ,kMaxZ);
    stepX[1]=tx; stepZ[1]=tz;
    stepX[2]=std::clamp(tx+directionZ*3.f,kMinX,kMaxX); stepZ[2]=std::clamp(tz-directionX*3.f,kMinZ,kMaxZ);
    falseStep=static_cast<int>(random()%3u);
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
   if(attack==ChalkAttack::NonEuclideanDetour) {
    impact=true; hitMask=0; // the loop grabs for the whole execute
   }
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==ChalkAttack::TriangleInequality) {
   // At execute tick 60 the shortcut discharges (one damage application).
   if(elapsed==60) { impact=true; hitMask=0; }
   else impact=false;
   if(elapsed>=61) impact=false;
  } else if(attack==ChalkAttack::NonEuclideanDetour) {
   // The loop stays live for the whole execute; the encounter's hitMask
   // gives each player one grab per attack.
   impact=true;
  } else { // ProofByContradiction
   // At execute tick 30 the true steps discharge (one damage application).
   if(elapsed==30) { impact=true; hitMask=0; }
   else impact=false;
   if(elapsed>=31) impact=false;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

// The Truffle Tyrant (Wealthy district, optional pig boss 3). A
// truffle baron who holds court in the luxury truffle house, judging
// every bowl by aroma alone. Combat identity: aroma and judgment. The
// player reads clouds, plates, and rejection: a poisoning fragrance
// cloud, a delayed plated strike, and a shoving wave of disapproval.
//   AROMATIC OVERLOAD: a fragrance cloud (radius 3.5) fills the arena
//     around the Tyrant during the 120-tick execution. Anyone inside
//     is poisoned (one dose, 0 direct damage). Counterplay: keep clear
//     of the cloud. PIG-03: the cloud has three presentation states
//     (Fresh / Concentrated / Dissipating, by execute thirds); while
//     Dissipating the fragrance is spent, the cloud no longer poisons
//     and its boundary is gone, so the last third is safe to enter.
//   PERFECT PLATE: a plate (radius 1.5) is marked on the target at
//     Telegraph. At Execute tick 45 it is served (15 damage, one
//     tick). Counterplay: leave the marked plate. PIG-03: the plate is
//     one of three in the Palate Trial (below); the other two are
//     decoys and are never dangerous.
//   CRITICS' REJECTION: the critics reject the bowl. During the
//     120-tick execution anyone within 3.0 of the Tyrant is shoved 4
//     units along the Tyrant-to-target line (0 damage). Counterplay:
//     do not stand between the Tyrant and the wall. PIG-03: each
//     Rejection announces one of three judgments, fixed at Telegraph:
//     Rejection shoves away (the old behavior), Revision reverses the
//     shove (the safe side flips), Approval opens the Tyrant instead
//     of shoving (no shove; eggs deal half again while they applaud).
// PIG-03 (Three Boars of the Zodiac): the Earth Boar, 己亥
// tsuchinoto-i, Yin Earth Boar, the 36th combination of the sixty-year
// cycle (2019, 2079). The combination is verified tradition; the
// Tyrant himself, his truffle court, and his judgment powers are
// original invention (see docs/three_boars.md). His difficulty is
// mechanics-first, through the PALATE TRIAL: every Perfect Plate
// attack presents three plates in a row across the target, the real
// one at the target's feet and two decoys 2.5 units to either side.
// Which slot is real is drawn from the deterministic seed, and the
// steam marks it: only the real plate steams, and the steam never
// moves after the trial is presented. An egg that has flown at least
// 0.25 s and lands on a plate judges the trial: the correct plate
// spoils the NEXT attack (a short telegraph, then it fizzles without
// executing), a decoy hurries it (its telegraph is 15 ticks shorter).
// The correct answer never changes after commitment: one judgment per
// trial, and an unjudged trial simply expires when the attack ends.
// No folklore knowledge is required; the clue is the steam, read on
// the floor. Damage numbers never change (0 / 15 / 0), the solo HP
// stays 650, and he still never stuns: no one-shot, no stun chain
// (selection never repeats an attack, so two Rejections cannot chain),
// no long invulnerability. The player controls the fight: read the
// steam and spoil his patterns, or fight him plain and take the full
// telegraphs.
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
// Aroma states (PIG-03): the fragrance cloud's execute thirds. Fresh
// and Concentrated poison; Dissipating is spent (no poison, no
// boundary). Derived from the execute clock, never stored separately.
enum class AromaState { Fresh=0, Concentrated=1, Dissipating=2 };
// Palate Trial states (PIG-03): Idle (no trial), Presented (three
// plates on the floor, one steaming), Judged (one egg struck a plate).
enum class TrialState { Idle=0, Presented=1, Judged=2 };
// Critics' judgments (PIG-03): drawn at Telegraph, fixed for the
// whole Rejection. Rejection shoves away, Revision shoves toward the
// Tyrant, Approval opens him (no shove, eggs deal half again).
enum class CriticsJudgment { Rejection=0, Revision=1, Approval=2 };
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
 // Palate Trial (PIG-03): three plates in a row across the target.
 // trialReal is the slot at the target's feet (the marked plate);
 // the other two slots are decoys. trialSteam marks the real plate
 // only, and never moves after presentation.
 TrialState trial{TrialState::Idle};
 int trialReal{-1};
 float trialX[3]{}, trialZ[3]{};
 bool trialSteam[3]{};
 bool trialCorrect{};
 // Trial outcomes, consumed at the next attack's Telegraph entry:
 // a correct judgment spoils it, a wrong one hurries it. attackSpoiled
 // is the live flag while the spoiled telegraph runs.
 bool nextAttackSpoiled{};
 bool nextAttackHastened{};
 bool attackSpoiled{};
 // Critics' judgment for the Rejection in flight (Rejection by
 // default, so a forced Telegraph reads as the old behavior).
 CriticsJudgment judgment{CriticsJudgment::Rejection};
 // Suction: the Truffle Tyrant has none (the encounter reads these members).
 float suctionX{}, suctionZ{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 long trialsPresented{}, trialsJudgedCorrect{}, trialsJudgedWrong{}, attacksSpoiled{};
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
 // --- PIG-03 presentation state. The Pixel reads these through the
 // RegionalFight accessors and the snapshot; other bosses report 0.
 AromaState aromaState() const {
  if(state!=BossState::Execute || attack!=TruffleAttack::AromaticOverload) return AromaState::Fresh;
  if(elapsed<=40) return AromaState::Fresh;
  if(elapsed<=80) return AromaState::Concentrated;
  return AromaState::Dissipating;
 }
 TrialState trialState() const { return trial; }
 // Fight-feel (2026-12-09): the Tyrant's danger ground, drawn by the
 // generic zone loop like every other boss. Before this, the aroma
 // ring drew only during Execute and the rejection disc never drew,
 // so two of three telegraphs had no floor read. Zones overstate,
 // never understate: aroma r3.5 through Telegraph and the poisoning
 // Execute thirds, rejection r3.0, plate r1.5 while marked.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(plateX) || !std::isfinite(plateZ)) return out;
  if(attackSpoiled) return out;
  if(attack==TruffleAttack::AromaticOverload) {
   if(state==BossState::Telegraph || aromaState()!=AromaState::Dissipating)
    out.add({ZoneKind::Circle,false,x,z,3.5f});
  } else if(attack==TruffleAttack::PerfectPlate) {
   if(plateMarked) out.add({ZoneKind::Circle,false,plateX,plateZ,1.5f});
  } else if(attack==TruffleAttack::CriticsRejection) {
   out.add({ZoneKind::Circle,false,x,z,3.f});
  }
  return out;
 }
 CriticsJudgment judgmentState() const { return judgment; }
 static const char* judgmentName(CriticsJudgment j) {
  switch(j) {
   case CriticsJudgment::Rejection: return "Rejection";
   case CriticsJudgment::Revision: return "Revision";
   case CriticsJudgment::Approval: return "Approval";
  }
  return ""; // corrupt judgment names nothing (pigs depth 4)
 }
 // Palate Trial judgment: an egg that has flown at least 0.25 s
 // (about 3 units, so an egg thrown from atop a plate cannot judge it
 // on the way out) and lands on a presented plate judges the trial.
 // The real plate is checked first, so a decoy clamped onto the real
 // plate's spot by the arena wall can never steal a correct judgment.
 // One judgment per trial: after Judged, no plate answers. Returns
 // true when the egg struck a plate (the encounter consumes it).
 bool tryPlateHit(float hitX,float hitZ,float age) {
  // Corrupt real-plate slot indexed the plate arrays out of bounds;
  // a NaN age slipped the flight-time gate (pigs depth 4).
  if(trial!=TrialState::Presented || trialReal<0 || trialReal>2) return false;
  if(!std::isfinite(age) || !std::isfinite(hitX) || !std::isfinite(hitZ) || age<0.25f) return false;
  const int order[3]={trialReal,(trialReal+1)%3,(trialReal+2)%3};
  for(int k=0;k<3;k++) {
   const int i=order[static_cast<std::size_t>(k)];
   if(distance2(hitX,hitZ,trialX[static_cast<std::size_t>(i)],trialZ[static_cast<std::size_t>(i)])<=2.25f) {
    trial=TrialState::Judged;
    if(i==trialReal) { trialCorrect=true; nextAttackSpoiled=true; ++trialsJudgedCorrect; }
    else { nextAttackHastened=true; ++trialsJudgedWrong; }
    return true;
   }
  }
  return false;
 }
 // Approval opens the Tyrant: eggs deal half again while the critics
 // applaud. The bonus is read before any hit is reported (the Tyrant's
 // onEggHit is a no-op), so every egg in the window is bonused.
 int eggDamageTaken(int d,bool) const {
  if(d<=0) return 0;
  if(state==BossState::Execute && attack==TruffleAttack::CriticsRejection && judgment==CriticsJudgment::Approval) return static_cast<int>(std::min(2147483647LL,static_cast<long long>(d)*3/2));
  return d;
 }
 void onEggHit(bool) {}
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Single-phase boss: no HP-threshold phase change (the Golden Chicken's
 // syncPhaseToHealth drives its Phoenix/Poltriumph transitions; Susano M9).
 void syncPhaseToHealth(int,int) {}
 void defeat() { state=BossState::Defeated; impact=false; plateMarked=false; trial=TrialState::Idle; nextAttackSpoiled=false; nextAttackHastened=false; attackSpoiled=false; }
 bool stuns() const { return false; }
 bool poisons() const { return state==BossState::Execute && attack==TruffleAttack::AromaticOverload && aromaState()!=AromaState::Dissipating; }
 bool grabs() const { return state==BossState::Execute && attack==TruffleAttack::CriticsRejection && (judgment==CriticsJudgment::Rejection || judgment==CriticsJudgment::Revision); }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(!std::isfinite(px) || !std::isfinite(pz) || !std::isfinite(x) || !std::isfinite(z) || !std::isfinite(plateX) || !std::isfinite(plateZ)) return false;
  if(attack==TruffleAttack::AromaticOverload) {
   return aromaState()!=AromaState::Dissipating && distance2(px,pz,x,z)<=12.25f;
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
 void step(const std::array<CombatantView,12>& players);
};
inline TruffleAttack truffleSelectAttack(TruffleTyrant& w,const std::array<CombatantView,12>& players,int tgt,TruffleAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { TruffleAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](TruffleAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 if(tgt<0 || tgt>=12) return TruffleAttack::AromaticOverload;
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
inline void TruffleTyrant::step(const std::array<CombatantView,12>& players) {
 impact=false;
 if(state==BossState::Defeated) return;
 if(!std::isfinite(x) || !std::isfinite(z)) { x=0; z=-2; }
 if(attack!=TruffleAttack::AromaticOverload && attack!=TruffleAttack::PerfectPlate && attack!=TruffleAttack::CriticsRejection) { attack=TruffleAttack::AromaticOverload; state=BossState::Approach; timer=60; }
 if(state!=BossState::Approach && state!=BossState::Telegraph && state!=BossState::Execute && state!=BossState::Recovery) { state=BossState::Approach; timer=60; }
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000);
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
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
   state=BossState::Telegraph; elapsed=0; hitMask=0;
   // The Palate Trial's verdict lands here: a correct judgment
   // spoils this attack (a 15-tick telegraph, then it fizzles), a
   // wrong one hurries it (15 ticks off the telegraph). The verdict
   // is consumed once, whichever it is.
   if(nextAttackSpoiled) {
    attackSpoiled=true; timer=15; nextAttackSpoiled=false; nextAttackHastened=false;
   } else {
    timer=telegraphTicks(attack);
    if(nextAttackHastened) { timer=std::max(1,timer-15); nextAttackHastened=false; }
   }
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attackSpoiled) {
    // No trial is presented and no judgment is announced for an
    // attack that never executes.
   } else if(attack==TruffleAttack::PerfectPlate) {
    plateX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX);
    plateZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
    plateMarked=true;
    // The Palate Trial: three plates in a row across the target, the
    // real one at the target's feet and two decoys 2.5 units to
    // either side along the perpendicular. Which slot is real is
    // drawn from the deterministic seed; the steam marks it, and the
    // steam never moves after the trial is presented.
    trialReal=static_cast<int>(random()%3);
    const float px=-directionZ, pz=directionX;
    for(int i=0;i<3;i++) {
     const float off=static_cast<float>(i-trialReal)*2.5f;
     trialX[static_cast<std::size_t>(i)]=std::clamp(plateX+px*off,kMinX,kMaxX);
     trialZ[static_cast<std::size_t>(i)]=std::clamp(plateZ+pz*off,kMinZ,kMaxZ);
     trialSteam[static_cast<std::size_t>(i)]=(i==trialReal);
    }
    trial=TrialState::Presented; trialCorrect=false; ++trialsPresented;
   } else if(attack==TruffleAttack::CriticsRejection) {
    // The critics announce one of three judgments, drawn from the
    // deterministic seed and fixed for the whole attack. Revision
    // reverses the shove: the direction the encounter shoves along
    // points back at the Tyrant, so the safe side flips.
    judgment=static_cast<CriticsJudgment>(random()%3);
    if(judgment==CriticsJudgment::Revision) { directionX=-directionX; directionZ=-directionZ; }
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   if(attackSpoiled) {
    // The spoiled attack fizzles without executing. The telegraph
    // still showed, so the player sees the disruption happen.
    state=BossState::Recovery; timer=recoveryTicks(attack); attackSpoiled=false; impact=false; plateMarked=false; ++attacksSpoiled;
   } else { state=BossState::Execute; elapsed=0; timer=executeTicks(attack); }
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==TruffleAttack::AromaticOverload) {
   // The fragrance cloud poisons for the first two thirds of the
   // execution; while Dissipating it is spent (poisons() and
   // danger() both read the state). The hit mask (set by the
   // encounter) keeps it to one dose per player per cloud.
   impact=true;
  } else if(attack==TruffleAttack::PerfectPlate) {
   // At execute tick 45 the plate is served (radius 1.5, one tick).
   // (Mid-execution: the final execute tick already transitions to
   // Recovery, which would clear the burst before the encounter reads it.)
   if(elapsed==45) { impact=true; hitMask=0; }
   else impact=false;
  } else { // CriticsRejection
   // The wave of disapproval shoves for the whole execution; the hit
   // mask keeps it to one shove per player per rejection. Approval
   // does not shove (grabs() is false); the opening is the mechanic.
   impact=true;
  }
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; plateMarked=false; trial=TrialState::Idle; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

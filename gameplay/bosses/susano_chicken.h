// The Susano Chicken (Hidden arena, the secret superboss). The final
// fight of the Fifteen Chickens / Susano Challenge: five stages, four
// registry attacks each, one HP pool with stage thresholds at 4/5, 3/5,
// 2/5, and 1/5 of max health. The stages are The Skeletal Oath, The
// Armored Court, The Examiner, The City Inside the Armor, and The
// Unbroken Fifth; their twenty attacks, timings, and damage are all
// authoritative in the boss registry (gameplay/boss_registry.h), and this
// boss reads them from there instead of duplicating them. The fight is a
// deterministic timer state machine on the Golden Chicken pattern
// (Approach / Telegraph / Execute / Recovery / Transition / Defeated),
// with a fixed LCG seed so host tests can replay exact encounters. It
// exposes the same interface the Arena expects (step, danger, damage,
// stuns, poisons, grabs, defeat), so it runs inside
// gameplay/boss_encounter.h like the other regional bosses.
//   STAGE 1 THE SKELETAL OATH: bone lines sever where the target stands.
//     Marked circles on the target player.
//   STAGE 2 THE ARMORED COURT: the armory falls and sheaths cross.
//     Marked circles, plus a sweeping line (cross_sheathe).
//   STAGE 3 THE EXAMINER: trials cite the party's habits. Marked
//     circles; the Examiner's trials stun.
//   STAGE 4 THE CITY INSIDE THE ARMOR: the district folds and the crown
//     wall rises. Marked circles plus sweeping lines; the widest zones.
//   STAGE 5 THE UNBROKEN FIFTH: the verdict. Marked circles, the
//     widest zones, the fastest approach, enraged throughout.
// Design calls (no registry source; flagged in docs/boss_catalog.md):
// the single HP pool is 2000 solo + 500 per extra player (set by the
// encounter, not here); circle radius 2.0 in stages 1-3 and 3.0 in
// stages 4-5; approach speed 0.03 + 0.005 per stage; approach 60 ticks
// in stages 1-2, 50 in 3-4, 45 in 5; recovery 60 in stages 1-2, 50 in
// 3-5; the impact lands at the midpoint of the Execute window; the
// Examiner (stage 3) stuns and the Armored Court (stage 2) grabs; the
// boss never poisons, vents, or pulls eggs. A party wipe restarts the
// fight at stage 1; the best stage reached is recorded in RTBOSS.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
#include "../boss_registry.h"
namespace ramen {
struct SusanoChicken {
 BossState state{BossState::Approach};
 // The current attack is a registry definition, or null between attacks.
 // Its phase is always the current stage.
 const AttackDef* attack{};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x53555341u}; // "SUSA"
 // The marked zone: a circle (markX, markZ, radius markR) or a sweeping
 // line (sweepZ, dangerous within 1.0 of the line).
 float markX{}, markZ{}, markR{2.f}, sweepZ{};
 bool sweepAttack{};
 int stage{1};
 int transitionTo{};
 bool enraged{};
 // Telemetry (counts only; no hidden state).
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 // The four registry attacks of a stage, in registry order.
 static std::array<const AttackDef*,4> stageAttacks(int st) {
  std::array<const AttackDef*,4> out{};
  int n=0;
  for(const auto& a:kAttackDefs) {
   if(std::string(a.ownerBossId)=="susano_chicken" && a.phase==st && n<4) out[static_cast<std::size_t>(n++)]=&a;
  }
  return out;
 }
 static float approachSpeed(int st) { return 0.03f+0.005f*static_cast<float>(st-1); }
 static int approachTicks(int st) { return st<=2?60:st<=4?50:45; }
 static int recoveryTicks(int st) { return st<=2?60:50; }
 static float circleRadius(int st) { return st<=3?2.f:3.f; }
 // A sweep line (cross_sheathe, district_fold, crown_wall); the rest are
 // marked circles. The zone type is a property of the attack id.
 static bool isSweep(const AttackDef* a) {
  if(a==nullptr) return false;
  const std::string id=a->id;
  return id=="cross_sheathe" || id=="district_fold" || id=="crown_wall";
 }
 void defeat() { state=BossState::Defeated; impact=false; }
 bool stuns() const { return state!=BossState::Transition && stage==3; }
 bool poisons() const { return false; }
 bool grabs() const { return state!=BossState::Transition && stage==2; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(sweepAttack) return std::abs(pz-sweepZ)<=1.f;
  return distance2(px,pz,markX,markZ)<=markR*markR;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. Sweep attacks draw the sweep line; the rest draw the marked
 // circle at its current radius.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(attack==nullptr) return out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(sweepAttack) out.add({ZoneKind::BarZ,false,0.f,sweepZ,1.f});
  else out.add({ZoneKind::Circle,false,markX,markZ,markR});
  return out;
 }
 int damage() const { return attack!=nullptr?attack->baseDamage:0; }
 // No venting or suction mechanic: the wrapper's hooks are no-ops.
 // suctionX/suctionZ are fields (the wrapper reads them directly, as it
 // does for the Kettle Warden); they stay at the origin because suction
 // is never active.
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Egg hooks (PIG-01): this boss takes no egg modifiers and
 // ignores egg hits; only the Chashu Emperor uses them.
 int eggDamageTaken(int d,bool) const { return d; }
 void onEggHit(bool) {}
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 float suctionX{}, suctionZ{};
 // Stage transitions, on the Golden Chicken pattern: the stage changes
 // when the transition STARTS, and the transition ring runs 90 ticks
 // before the new stage fights. A kill that lands mid-transition waits
 // for the transition to finish (the wrapper's defeat check skips the
 // Transition state).
 void beginTransition(int toStage) {
  toStage=std::clamp(toStage,1,5); // boss depth 6
  transitionTo=toStage; stage=toStage; enraged=(toStage>=5); state=BossState::Transition; timer=90;
  attack=nullptr; impact=false; sweepAttack=false; hitMask=0;
  ++telemetryTransitions;
 }
 void completeTransition() { transitionTo=0; }
 // HP-threshold stage changes, one stage per call (the else-if chain, so
 // a single hit cannot skip a stage). Stage 5 fights enraged.
 void syncPhaseToHealth(int health,int maxHealth) {
  if(state==BossState::Defeated || state==BossState::Transition) return;
  stage=std::clamp(stage,1,5); // boss depth 6
  enraged=(stage>=5);
  if(maxHealth<=0) return; // corrupt pool: no threshold math (4*maxHealth overflowed)
  const long long h=health,m=maxHealth;
  if(stage<2 && h<=4*m/5) beginTransition(2);
  else if(stage<3 && h<=3*m/5) beginTransition(3);
  else if(stage<4 && h<=2*m/5) beginTransition(4);
  else if(stage<5 && h<=m/5) beginTransition(5);
 }
 long telemetryTransitions{};
 void step(const std::array<CombatantView,12>& players);
};
inline const AttackDef* susanoSelectAttack(SusanoChicken& w,const std::array<CombatantView,12>& players,int tgt,const AttackDef* last) {
 // Weighted, contextual selection from the current stage's four registry
 // attacks; never the immediately previous attack.
 const auto pool=SusanoChicken::stageAttacks(w.stage);
 int weights[4]{3,3,3,3};
 float td=std::sqrt(SusanoChicken::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 if(td>6.f) weights[0]+=2;
 if(td<3.f) weights[3]+=2;
 int total=0; for(int i=0;i<4;i++) total+=weights[i];
 unsigned roll=w.random()%static_cast<unsigned>(total);
 const AttackDef* chosen=pool[0];
 for(int i=0;i<4;i++) { if(roll<static_cast<unsigned>(weights[i])) { chosen=pool[static_cast<std::size_t>(i)]; break; } roll-=static_cast<unsigned>(weights[i]); }
 if(chosen==last) {
  for(int i=0;i<4;i++) if(pool[static_cast<std::size_t>(i)]==chosen) { chosen=pool[static_cast<std::size_t>((i+1)%4)]; break; }
 }
 return chosen;
}
inline void SusanoChicken::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A corrupt stage emptied
 // the attack pool and the selection dereferenced a null attack; a
 // Telegraph/Execute/Recovery state with no attack dereferenced it
 // too; INT_MIN timer overflowed on decrement; NaN body never healed.
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 stage=std::clamp(stage,1,5); transitionTo=std::clamp(transitionTo,0,5);
 if(!std::isfinite(x)) x=0; if(!std::isfinite(z)) z=-2; if(!std::isfinite(height)) height=0;
 if(!std::isfinite(directionX)) directionX=0; if(!std::isfinite(directionZ)) directionZ=1;
 x=std::clamp(x,kMinX,kMaxX); z=std::clamp(z,kMinZ,kMaxZ); height=std::clamp(height,0.f,10.f);
 if(attack==nullptr && (state==BossState::Telegraph || state==BossState::Execute || state==BossState::Recovery)) { state=BossState::Approach; timer=approachTicks(stage); }
 if(state==BossState::Defeated) return;
 if(state==BossState::Transition) {
  if(--timer<=0) { completeTransition(); state=BossState::Approach; timer=approachTicks(stage); }
  return;
 }
 std::array<int,12> alive{}; int count=0;
 for(int i=0;i<12;i++) if(players[static_cast<std::size_t>(i)].active) alive[static_cast<std::size_t>(count++)]=i;
 if(count==0) return;
 if(state==BossState::Approach) {
  // Walk toward the nearest player, faster in later stages.
  int nearest=alive[0];
  for(int i=1;i<count;i++) if(distance2(x,z,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].x,players[static_cast<std::size_t>(alive[static_cast<std::size_t>(i)])].z)<distance2(x,z,players[static_cast<std::size_t>(nearest)].x,players[static_cast<std::size_t>(nearest)].z)) nearest=alive[static_cast<std::size_t>(i)];
  float dx=players[static_cast<std::size_t>(nearest)].x-x,dz=players[static_cast<std::size_t>(nearest)].z-z,d=std::sqrt(dx*dx+dz*dz);
  const float speed=approachSpeed(stage);
  if(d>2.5f) { x=std::clamp(x+dx/d*speed,kMinX,kMaxX); z=std::clamp(z+dz/d*speed,kMinZ,kMaxZ); }
  if(--timer<=0) {
   int tgt=nearest;
   float best=1e9f;
   for(int k=0;k<count;k++) { int i=alive[static_cast<std::size_t>(k)]; float dd=distance2(x,z,players[static_cast<std::size_t>(i)].x,players[static_cast<std::size_t>(i)].z); if(dd<best) { best=dd; tgt=i; } }
   target=tgt;
   const AttackDef* last=attack;
   attack=susanoSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=attack->telegraphTicks;
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   // Mark the zone now, so the telegraph is readable: circles on the
   // target (or at the boss for the armory/city offsets), lines across
   // the arena at the target's z.
   sweepAttack=isSweep(attack);
   if(sweepAttack) {
    sweepZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ);
   } else {
    markR=circleRadius(stage);
    const std::string id=attack->id;
    if(id=="falling_armory" || id=="municipal_sanction" || id=="fifth_decision") { markX=x; markZ=z; }
    else { markX=std::clamp(players[static_cast<std::size_t>(tgt)].x,kMinX,kMaxX); markZ=std::clamp(players[static_cast<std::size_t>(tgt)].z,kMinZ,kMaxZ); }
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) { state=BossState::Execute; elapsed=0; timer=attack->executionTicks; }
 } else if(state==BossState::Execute) {
  ++elapsed;
  // The impact lands at the midpoint of the Execute window: the
  // telegraph showed the zone, and this is the tick to be out of it.
  const int impactTick=std::max(1,attack->executionTicks/2);
  impact=(elapsed==impactTick);
  if(impact) hitMask=0;
  if(--timer<=0) { state=BossState::Recovery; timer=attack->recoveryTicks; impact=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=approachTicks(stage); }
 }
}
inline bool validSusanoChicken(const SusanoChicken& w) {
 if(!std::isfinite(w.x) || !std::isfinite(w.z) || std::abs(w.x)>7.f || std::abs(w.z)>9.28f) return false;
 if(w.stage<1 || w.stage>5) return false;
 if(w.transitionTo<0 || w.transitionTo>5) return false;
 if(w.timer<0 || w.elapsed<0 || w.target<0 || w.target>11) return false;
 if(w.attack!=nullptr) {
  if(std::string(w.attack->ownerBossId)!="susano_chicken" || w.attack->phase!=w.stage) return false;
 }
 return true;
}
} // namespace ramen

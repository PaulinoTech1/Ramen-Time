// The Broth Broker (Shrewsbury Street, regional chicken 12,
// Fourteen Seals M10). A bake-danuki of a chicken: the supernatural
// form of the tanuki, Japan's raccoon dog (a canid, not a raccoon or a
// badger), a shapeshifter recorded as early as the 8th-century Nihon
// Shoki, famous for disguises, belly-drumming, and tricks played purely
// for amusement. One grateful tanuki even became a magic tea kettle.
// Ramen Time's Broker sells the same trick at scale: broth futures,
// priced on nothing. The market manipulation is a performance (the
// Broker's crashing chart is a tanuki illusion); the belly-drum is a
// telegraph sound; the "temporary correction" line is classic tanuki
// bluster. The dishonesty belongs to this one fictional chicken, not
// to Japanese people or businesses (tanuki are individuals with local
// names and cults, not a people). The Broker NEVER permanently steals
// equipment: no attack removes a bowl, a technique, or an ingredient.
// Combat identity: market as performance. The player reads the chart
// and steps out of the trade.
//   MARGIN CALL: the Broker calls in a margin (a margin zone, a
//     circle, radius 2) at the target's position. At execute tick 45
//     the margin call discharges (25 damage, once). Counterplay: step
//     out of the margin zone (pay the margin by moving). The margin
//     zone is a shape, not a color.
//   VOLATILITY HALT: the Broker halts trading (a halt zone, a circle,
//     radius 2.5) at the target's position. At execute tick 45 the halt
//     discharges (0 damage) and STUNS anyone inside (the encounter's
//     stun; the player cannot act for 27 or 45 ticks, scaled by their
//     build). The player takes no damage but is halted. Counterplay:
//     step out of the halt zone. The halt zone is a shape, not a color.
//   LIQUIDITY CRISIS: the Broker faces a liquidity crisis (a crisis
//     zone, a circle, radius 3) at the target's position. At execute
//     tick 45 the crisis discharges (0 damage) and shoves anyone inside
//     along the Broker's direction by 4 (the encounter's grab). The
//     player takes no damage but is liquidated (displaced). Counterplay:
//     step out of the crisis zone. The crisis zone is a shape, not a
//     color.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): margin_call 45/120/45,
// volatility_halt 30/120/30, liquidity_crisis 60/120/45. It exposes
// the same interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Archivist Chick.
// Folklore: the bake-danuki is the supernatural form of the tanuki,
// Japan's raccoon dog (a canid, not a raccoon or badger), a shapeshifter
// recorded as early as the 8th-century Nihon Shoki, famous for
// disguises, belly-drumming, and tricks played purely for amusement.
// One grateful tanuki even became a magic tea kettle. The "eight
// disguises" saying is folk wisdom, not a count. The oversized-scrotum
// imagery is Edo-period art with a goldsmithing origin (pelts used to
// hammer gold leaf); it is left entirely out of the game. Kachi-kachi
// Yama's cruelty is not imported. Do not call tanuki raccoons or
// badgers. See
// ~/workspace/ramen-time-research/fourteen-seals-folklore.md (not in
// the repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class BrothBrokerAttack { MarginCall, VolatilityHalt, LiquidityCrisis };
struct BrothBroker {
 BossState state{BossState::Approach};
 BrothBrokerAttack attack{BrothBrokerAttack::MarginCall};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x42524f4bu}; // "BROK"
 // Margin Call: a margin zone (center, radius 2) at the target.
 float marginX{}, marginZ{};
 // Volatility Halt: a halt zone (center, radius 2.5) at the target.
 float haltX{}, haltZ{};
 // Liquidity Crisis: a crisis zone (center, radius 3) at the target.
 float crisisX{}, crisisZ{};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kMarginRadius{2.5f}, kHaltRadius{2.5f}, kCrisisRadius{3.f};
 static int telegraphTicks(BrothBrokerAttack a) {
  switch(a) {
   case BrothBrokerAttack::MarginCall: return 45;
   case BrothBrokerAttack::VolatilityHalt: return 30;
   case BrothBrokerAttack::LiquidityCrisis: return 60;
  }
  return 45;
 }
 static int executeTicks(BrothBrokerAttack) { return 120; }
 static int recoveryTicks(BrothBrokerAttack a) {
  switch(a) {
   case BrothBrokerAttack::MarginCall: return 45;
   case BrothBrokerAttack::VolatilityHalt: return 30;
   case BrothBrokerAttack::LiquidityCrisis: return 45;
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
 // The Volatility Halt stuns (the encounter's stun) anyone inside the
 // halt zone during the execute. The other attacks do not stun.
 bool stuns() const { return state==BossState::Execute && attack==BrothBrokerAttack::VolatilityHalt; }
 bool poisons() const { return false; }
 // The Liquidity Crisis shoves (the encounter's grab) anyone inside the
 // crisis zone during the execute. The other attacks do not grab.
 bool grabs() const { return state==BossState::Execute && attack==BrothBrokerAttack::LiquidityCrisis; }
 bool inMargin(float px,float pz) const {
  return distance2(px,pz,marginX,marginZ)<=kMarginRadius*kMarginRadius;
 }
 bool inHalt(float px,float pz) const {
  return distance2(px,pz,haltX,haltZ)<=kHaltRadius*kHaltRadius;
 }
 bool inCrisis(float px,float pz) const {
  return distance2(px,pz,crisisX,crisisZ)<=kCrisisRadius*kCrisisRadius;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==BrothBrokerAttack::MarginCall) return inMargin(px,pz);
  if(attack==BrothBrokerAttack::VolatilityHalt) return inHalt(px,pz);
  if(attack==BrothBrokerAttack::LiquidityCrisis) return inCrisis(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==BrothBrokerAttack::MarginCall) out.add({ZoneKind::Circle,false,marginX,marginZ,kMarginRadius});
  else if(attack==BrothBrokerAttack::VolatilityHalt) out.add({ZoneKind::Circle,false,haltX,haltZ,kHaltRadius});
  else if(attack==BrothBrokerAttack::LiquidityCrisis) out.add({ZoneKind::Circle,false,crisisX,crisisZ,kCrisisRadius});
  return out;
 }
 int damage() const {
  switch(attack) {
   case BrothBrokerAttack::MarginCall: return 25;
   case BrothBrokerAttack::VolatilityHalt: return 0;
   case BrothBrokerAttack::LiquidityCrisis: return 0;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline BrothBrokerAttack brothBrokerSelectAttack(BrothBroker& w,const std::array<CombatantView,12>& players,int tgt,BrothBrokerAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { BrothBrokerAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](BrothBrokerAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(BrothBroker::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(BrothBrokerAttack::MarginCall,5); // Phase 3: the only damaging attack must fire often enough to kill a stationary party (was 4; the LCG sequence starved it to 4/21 selections).
 add(BrothBrokerAttack::VolatilityHalt,far?4:3);
 add(BrothBrokerAttack::LiquidityCrisis,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return BrothBrokerAttack::MarginCall;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 BrothBrokerAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void BrothBroker::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=BrothBrokerAttack::MarginCall;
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
   BrothBrokerAttack last=attack;
   attack=brothBrokerSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==BrothBrokerAttack::MarginCall) {
    // A margin zone at the target's position.
    marginX=players[static_cast<std::size_t>(tgt)].x; marginZ=players[static_cast<std::size_t>(tgt)].z;
   } else if(attack==BrothBrokerAttack::VolatilityHalt) {
    // A halt zone at the target's position.
    haltX=players[static_cast<std::size_t>(tgt)].x; haltZ=players[static_cast<std::size_t>(tgt)].z;
   } else { // LiquidityCrisis
    // A crisis zone at the target's position.
    crisisX=players[static_cast<std::size_t>(tgt)].x; crisisZ=players[static_cast<std::size_t>(tgt)].z;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  // All three attacks discharge at execute tick 45 (one application).
  if(elapsed==45) { impact=true; hitMask=0; }
  else impact=false;
  if(elapsed>=46) impact=false;
  if(--timer<=0) { state=BossState::Recovery; timer=recoveryTicks(attack); impact=false; }
 } else { // Recovery
  if(--timer<=0) { state=BossState::Approach; timer=60; }
 }
}
} // namespace ramen

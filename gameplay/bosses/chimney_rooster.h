// The Chimney Rooster (Vernon Hill, regional chicken 9, Fourteen Seals
// M7). A tengu of a chicken: crow-like, long-nosed, mountain-ascetic
// dress, a feather fan, and an obsession with ventilation. It keeps the
// fan, the flight, and the pride, and aims them all at steam. The
// yamabushi robes are a respectful visual reference (the dress of a
// living religious practice); the joke is in the Rooster's ventilation
// obsession, not in the religion. It is an arrogant teacher, not a
// demon; the tradition is more layered than that. Combat identity:
// airflow and ventilation. The player reads the air and stands where it
// is still, not where the Rooster says to stand.
//   SOOT CURTAIN: the Rooster fans a curtain of soot (a wall, width 1.2)
//     that sweeps across the arena in x from -6 to +6 over the 90-tick
//     execution (0.133/tick). Anyone on the curtain takes 10 damage,
//     once per player per sweep via the encounter hit mask. Counterplay:
//     stay ahead of or behind the moving curtain, or step out of its
//     row. The curtain is a shape, not a color.
//   CHIMNEY DRAFT: the Rooster raises a draft (a column of air, a
//     circle, radius 2) at the target's position. At execute tick 45 the
//     draft discharges (12 damage, once) and shoves anyone inside along
//     the Rooster's direction by 4 (the encounter's grab). Counterplay:
//     step out of the draft zone. The draft is a shape, not a color.
//   FLUE REVERSAL: the Rooster marks a flue (a circle, radius 2.5) at
//     the target's position. At execute tick 45 the flue reverses: it
//     discharges (18 damage, once) to anyone OUTSIDE the flue, and the
//     safe spot is INSIDE it. The usual rule (step out of the marked
//     zone) is flipped. Counterplay: step INTO the flue zone. The flue
//     is a shape, not a color.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): soot_curtain 45/90/45,
// chimney_draft 60/90/45, flue_reversal 60/90/45. It exposes the same
// interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Orchard Hen.
// Folklore: tengu are mountain beings of Japanese tradition, first
// recorded in the 8th-century Nihon Shoki and long pictured as crow-like
// or long-nosed figures in mountain-ascetic dress, carrying a feather
// fan. Legend says one trained the young warrior Minamoto no Yoshitsune
// in swordsmanship on Mt. Kurama. Ramen Time's Rooster keeps the fan,
// the flight, and the pride, and aims them all at steam. See
// ~/workspace/ramen-time-research/fourteen-seals-folklore.md (not in the
// repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class ChimneyAttack { SootCurtain, ChimneyDraft, FlueReversal };
struct ChimneyRooster {
 BossState state{BossState::Approach};
 ChimneyAttack attack{ChimneyAttack::SootCurtain};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x43484d4eu}; // "CHMN"
 // Soot Curtain: a wall (x position, width 1.2) sweeping in x. curtainZ
 // is the row (the target's z at telegraph).
 float curtainX{-6.f}, curtainZ{};
 // Chimney Draft: a draft zone (center, radius 2) at the target.
 float draftX{}, draftZ{};
 // Flue Reversal: a flue zone (center, radius 2.5) at the target.
 float flueX{}, flueZ{};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kCurtainHalfWidth{.6f}, kDraftRadius{2.f}, kFlueRadius{2.5f};
 static int telegraphTicks(ChimneyAttack a) {
  switch(a) {
   case ChimneyAttack::SootCurtain: return 45;
   case ChimneyAttack::ChimneyDraft: return 60;
   case ChimneyAttack::FlueReversal: return 60;
  }
  return 60;
 }
 static int executeTicks(ChimneyAttack a) {
  switch(a) {
   case ChimneyAttack::SootCurtain: return 90;
   case ChimneyAttack::ChimneyDraft: return 90;
   case ChimneyAttack::FlueReversal: return 90;
  }
  return 90;
 }
 static int recoveryTicks(ChimneyAttack a) {
  switch(a) {
   case ChimneyAttack::SootCurtain: return 45;
   case ChimneyAttack::ChimneyDraft: return 45;
   case ChimneyAttack::FlueReversal: return 45;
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
 // The Chimney Draft shoves (the encounter's grab) anyone inside the
 // draft zone during the execute. The other attacks do not grab.
 bool grabs() const { return state==BossState::Execute && attack==ChimneyAttack::ChimneyDraft; }
 bool onCurtain(float px,float) const {
  // The curtain is a wall spanning the arena in z at x=curtainX; only
  // the x distance matters. The player must stay ahead of or behind it.
  return std::abs(px-curtainX)<=kCurtainHalfWidth;
 }
 bool inDraft(float px,float pz) const {
  return distance2(px,pz,draftX,draftZ)<=kDraftRadius*kDraftRadius;
 }
 bool inFlue(float px,float pz) const {
  return distance2(px,pz,flueX,flueZ)<=kFlueRadius*kFlueRadius;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==ChimneyAttack::SootCurtain) return onCurtain(px,pz);
  if(attack==ChimneyAttack::ChimneyDraft) return inDraft(px,pz);
  if(attack==ChimneyAttack::FlueReversal) return !inFlue(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. FlueReversal is INVERTED: damage lands everywhere EXCEPT the
 // flue, so the flue draws as a SAFE zone; it is the whole telegraph.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==ChimneyAttack::SootCurtain) out.add({ZoneKind::BarX,false,curtainX,0.f,kCurtainHalfWidth});
  else if(attack==ChimneyAttack::ChimneyDraft) out.add({ZoneKind::Circle,false,draftX,draftZ,kDraftRadius});
  else if(attack==ChimneyAttack::FlueReversal) out.add({ZoneKind::Circle,true,flueX,flueZ,kFlueRadius});
  return out;
 }
 int damage() const {
  switch(attack) {
   case ChimneyAttack::SootCurtain: return 10;
   case ChimneyAttack::ChimneyDraft: return 12;
   case ChimneyAttack::FlueReversal: return 18;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline ChimneyAttack chimneySelectAttack(ChimneyRooster& w,const std::array<CombatantView,12>& players,int tgt,ChimneyAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { ChimneyAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](ChimneyAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(ChimneyRooster::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(ChimneyAttack::SootCurtain,4);
 add(ChimneyAttack::ChimneyDraft,far?4:3);
 add(ChimneyAttack::FlueReversal,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return ChimneyAttack::SootCurtain;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 ChimneyAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void ChimneyRooster::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=ChimneyAttack::SootCurtain;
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
   ChimneyAttack last=attack;
   attack=chimneySelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==ChimneyAttack::SootCurtain) {
    // The curtain starts at the west edge (-6) on the target's row.
    curtainX=-6.f; curtainZ=players[static_cast<std::size_t>(tgt)].z;
   } else if(attack==ChimneyAttack::ChimneyDraft) {
    // A draft zone at the target's position.
    draftX=players[static_cast<std::size_t>(tgt)].x; draftZ=players[static_cast<std::size_t>(tgt)].z;
   } else { // FlueReversal
    // A flue zone at the target's position.
    flueX=players[static_cast<std::size_t>(tgt)].x; flueZ=players[static_cast<std::size_t>(tgt)].z;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
   if(attack==ChimneyAttack::SootCurtain) {
    impact=true; hitMask=0; // the curtain is live for the whole execute
   }
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==ChimneyAttack::SootCurtain) {
   // The curtain sweeps in x from -6 to +6 over the 90-tick execution.
   curtainX=-6.f+static_cast<float>(elapsed)*(12.f/90.f);
   impact=true;
  } else {
   // Chimney Draft and Flue Reversal discharge at execute tick 45 (one application).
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

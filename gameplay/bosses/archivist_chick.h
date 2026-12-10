// The Archivist Chick (Downtown library district, regional chicken 11,
// Fourteen Seals M9). A satori of a chicken: a mountain yōkai of Hida
// and Mino that reads a traveller's mind and speaks their thoughts aloud
// before they can, then flees from anything truly unexpected. Toriyama
// Sekien named it in 1779, from satoru, to perceive. Ramen Time's
// Archivist does the same with your last few moves: change your pattern,
// and its model breaks. The satori is harmless (Sekien stresses it does
// not purposefully harm people, and flees from the genuinely unexpected);
// it is not evil, and the game never reads the player's real thoughts.
// Fairness: the Archivist inspects only observed recent movement and
// positioning, never future inputs or private controller events. Combat
// identity: record and mind-reading. The player changes their pattern
// and stands where the record is not.
//   RECORDED FOOTSTEPS: the Archivist records where the target stood at
//     the telegraph (a footstep zone, a circle, radius 2, fixed at the
//     telegraph position). At execute tick 45 the recorded footsteps
//     discharge (18 damage, once). The zone does NOT follow the target;
//     it is where the target WAS. Counterplay: step out of the recorded
//     zone (do not stand where you were at the telegraph). The
//     footsteps are a shape, not a color.
//   MARGIN NOTE: the Archivist writes a margin note (a note zone, a
//     circle, radius 2.5) at the target's position. At execute tick 45
//     the note discharges (0 damage) and shoves anyone inside along the
//     Archivist's direction by 4 (the encounter's grab). The player
//     takes no damage but is displaced. Counterplay: step out of the
//     note zone. The note is a shape, not a color.
//   REVISED EDITION: the Archivist issues a revised edition (a zone, a
//     circle, radius 2) at the target's position. At execute tick 30 the
//     edition is REVISED: the zone moves to the target's CURRENT
//     position. At execute tick 45 the revised zone discharges (12
//     damage, once). Counterplay: keep moving (do not stand where you
//     were at tick 30). The revised zone is a shape, not a color.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): recorded_footsteps
// 60/90/45, margin_note 45/60/30, revised_edition 45/120/45. It exposes
// the same interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Bellringer.
// Folklore: the satori is a mountain yōkai of Hida and Mino that reads a
// traveller's mind and speaks their thoughts aloud before they can, then
// flees from anything truly unexpected. Toriyama Sekien named it in
// 1779, from satoru, to perceive. The yōkai's name uses 覚 (perceive),
// not 悟り, the Buddhist term for enlightenment; do not conflate them.
// The "sudden, unexpected attack" counter is documented in the
// tradition. See
// ~/workspace/ramen-time-research/fourteen-seals-folklore.md (not in the
// repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class ArchivistAttack { RecordedFootsteps, MarginNote, RevisedEdition };
struct ArchivistChick {
 BossState state{BossState::Approach};
 ArchivistAttack attack{ArchivistAttack::RecordedFootsteps};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x41524348u}; // "ARCH"
 // Recorded Footsteps: a footstep zone (center, radius 2) fixed at the
 // target's position at the telegraph.
 float footX{}, footZ{};
 // Margin Note: a note zone (center, radius 2.5) at the target.
 float noteX{}, noteZ{};
 // Revised Edition: a revised zone (center, radius 2) at the target;
 // revised at execute tick 30 to the target's current position.
 float revX{}, revZ{};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kFootRadius{2.f}, kNoteRadius{2.5f}, kRevRadius{2.f};
 static int telegraphTicks(ArchivistAttack a) {
  switch(a) {
   case ArchivistAttack::RecordedFootsteps: return 60;
   case ArchivistAttack::MarginNote: return 45;
   case ArchivistAttack::RevisedEdition: return 45;
  }
  return 60;
 }
 static int executeTicks(ArchivistAttack a) {
  switch(a) {
   case ArchivistAttack::RecordedFootsteps: return 90;
   case ArchivistAttack::MarginNote: return 60;
   case ArchivistAttack::RevisedEdition: return 120;
  }
  return 90;
 }
 static int recoveryTicks(ArchivistAttack a) {
  switch(a) {
   case ArchivistAttack::RecordedFootsteps: return 45;
   case ArchivistAttack::MarginNote: return 30;
   case ArchivistAttack::RevisedEdition: return 45;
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
 // The Margin Note shoves (the encounter's grab) anyone inside the note
 // zone during the execute. The other attacks do not grab.
 bool grabs() const { return state==BossState::Execute && attack==ArchivistAttack::MarginNote; }
 bool inFootsteps(float px,float pz) const {
  return distance2(px,pz,footX,footZ)<=kFootRadius*kFootRadius;
 }
 bool inNote(float px,float pz) const {
  return distance2(px,pz,noteX,noteZ)<=kNoteRadius*kNoteRadius;
 }
 bool inRevised(float px,float pz) const {
  return distance2(px,pz,revX,revZ)<=kRevRadius*kRevRadius;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==ArchivistAttack::RecordedFootsteps) return inFootsteps(px,pz);
  if(attack==ArchivistAttack::MarginNote) return inNote(px,pz);
  if(attack==ArchivistAttack::RevisedEdition) return inRevised(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==ArchivistAttack::RecordedFootsteps) out.add({ZoneKind::Circle,false,footX,footZ,kFootRadius});
  else if(attack==ArchivistAttack::MarginNote) out.add({ZoneKind::Circle,false,noteX,noteZ,kNoteRadius});
  else if(attack==ArchivistAttack::RevisedEdition) out.add({ZoneKind::Circle,false,revX,revZ,kRevRadius});
  return out;
 }
 int damage() const {
  switch(attack) {
   case ArchivistAttack::RecordedFootsteps: return 18;
   case ArchivistAttack::MarginNote: return 0;
   case ArchivistAttack::RevisedEdition: return 12;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline ArchivistAttack archivistSelectAttack(ArchivistChick& w,const std::array<CombatantView,12>& players,int tgt,ArchivistAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { ArchivistAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](ArchivistAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(ArchivistChick::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(ArchivistAttack::RecordedFootsteps,4);
 add(ArchivistAttack::MarginNote,far?4:3);
 add(ArchivistAttack::RevisedEdition,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return ArchivistAttack::RecordedFootsteps;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 ArchivistAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void ArchivistChick::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=ArchivistAttack::RecordedFootsteps;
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
   ArchivistAttack last=attack;
   attack=archivistSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==ArchivistAttack::RecordedFootsteps) {
    // A footstep zone fixed at the target's position at the telegraph.
    footX=players[static_cast<std::size_t>(tgt)].x; footZ=players[static_cast<std::size_t>(tgt)].z;
   } else if(attack==ArchivistAttack::MarginNote) {
    // A note zone at the target's position.
    noteX=players[static_cast<std::size_t>(tgt)].x; noteZ=players[static_cast<std::size_t>(tgt)].z;
   } else { // RevisedEdition
    // A revised zone at the target's position (revised at execute tick 30).
    revX=players[static_cast<std::size_t>(tgt)].x; revZ=players[static_cast<std::size_t>(tgt)].z;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==ArchivistAttack::RevisedEdition && elapsed==30) {
   // The edition is revised: the zone moves to the target's CURRENT position.
   revX=players[static_cast<std::size_t>(target)].x; revZ=players[static_cast<std::size_t>(target)].z;
  }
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

// The Bellringer (College of the Holy Cross, regional chicken 10,
// Fourteen Seals M8). A yamabiko of a chicken: the small mountain spirit
// blamed for echoes, heard far more often than seen, and drawn by
// Toriyama Sekien in 1776 as a shrugging, simian creature on a peak. It
// causes confusion, not harm. Ramen Time makes the echo visible: its
// bell-rings come back as waves on the floor, so no player needs to hear
// them to survive them. ALL critical information is visual (the ring,
// the silence zone, the floor pattern are shapes, not sounds). The
// Bellringer is a small, harmless, mocking voice, not a god of echoes;
// no backstory is invented or presented as traditional. Combat identity:
// acoustic and echo. The player reads the waves on the floor and stands
// where the echo is not.
//   BELL INTERFERENCE: the Bellringer rings a bell, and the echo returns
//     as a wave. A ring (an annulus) expands from the boss, radius 0 to
//     6 over the 90-tick execution (0.067/tick). Anyone on the ring
//     (|distance from the boss - wave radius| <= 0.6) takes 18 damage,
//     once per player per ring via the encounter hit mask. Counterplay:
//     step out of the ring's path (the ring is a moving circle; the
//     player is safe inside it before it arrives, or outside it after
//     it passes). The ring is a shape, not a sound.
//   TOLLING SILENCE: the Bellringer tolls, and then there is silence. A
//     silence zone (a circle, radius 2.5) at the target's position
//     discharges at execute tick 45 (0 damage) and shoves anyone inside
//     along the Bellringer's direction by 4 (the encounter's grab). The
//     player takes no damage but is displaced. Counterplay: step out of
//     the silence zone. The silence is a shape, not a sound.
//   RESONANT FLOOR: the Bellringer makes the floor resonate. A large
//     resonant zone (a circle, radius 3) at the target's position
//     discharges at execute tick 45 (15 damage, once). Counterplay: step
//     out of the large zone. The floor pattern is a shape, not a sound.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): bell_interference
// 60/90/45, tolling_silence 45/60/30, resonant_floor 60/90/45. It
// exposes the same interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Chimney Rooster.
// Folklore: the yamabiko is the small mountain spirit blamed for echoes
// (heard, not seen; relatively harmless; causes confusion, not injury).
// Sekien gave it illustrated form in Gazu Hyakki Yagyo (1776) as a small
// simian creature (dog-monkey hybrid, gray fur, peach belly, arms
// outstretched as if shrugging), and it appears in the c. 1660 Bakemono
// no e scroll. Before the Edo period, mountain echoes were attributed to
// natural causes (e.g., birds) rather than a spirit. The tradition is
// thin (no story cycle, no named tale, no canonical behavior beyond
// answering shouts), so the game invents freely around the one solid
// motif (sound returned, altered). See
// ~/workspace/ramen-time-research/fourteen-seals-folklore.md (not in the
// repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class BellringerAttack { BellInterference, TollingSilence, ResonantFloor };
// A12 (Batch C): the visible danger zone, derived from the same state
// the sim uses to deal damage, so the picture and the hit agree. The
// renderer distinguishes the three kinds by shape, never by color
// alone: the wave is a single expanding ring, the silence zone is a
// ring plus a cross, the resonant floor is a double ring plus a
// filled center square.
enum class BellringerZone { None, Wave, Silence, Floor };
struct BellringerZoneShape { BellringerZone kind{BellringerZone::None}; float x{}, z{}, radius{}; };
struct Bellringer {
 BossState state{BossState::Approach};
 BellringerAttack attack{BellringerAttack::BellInterference};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x42454c4cu}; // "BELL"
 // Bell Interference: an expanding ring (a wave) from the boss.
 // waveRadius grows from 0 to 6 over the 90-tick execution.
 float waveRadius{};
 // Tolling Silence: a silence zone (center, radius 2.5) at the target.
 float silenceX{}, silenceZ{};
 // Resonant Floor: a large resonant zone (center, radius 3) at the target.
 float floorX{}, floorZ{};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kWaveMaxRadius{6.f}, kWaveHalfWidth{.6f}, kSilenceRadius{2.5f}, kFloorRadius{3.f};
 static int telegraphTicks(BellringerAttack a) {
  switch(a) {
   case BellringerAttack::BellInterference: return 60;
   case BellringerAttack::TollingSilence: return 45;
   case BellringerAttack::ResonantFloor: return 60;
  }
  return 60;
 }
 static int executeTicks(BellringerAttack a) {
  switch(a) {
   case BellringerAttack::BellInterference: return 90;
   case BellringerAttack::TollingSilence: return 60;
   case BellringerAttack::ResonantFloor: return 90;
  }
  return 90;
 }
 static int recoveryTicks(BellringerAttack a) {
  switch(a) {
   case BellringerAttack::BellInterference: return 45;
   case BellringerAttack::TollingSilence: return 30;
   case BellringerAttack::ResonantFloor: return 45;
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
 // The Tolling Silence shoves (the encounter's grab) anyone inside the
 // silence zone during the execute. The other attacks do not grab.
 bool grabs() const { return state==BossState::Execute && attack==BellringerAttack::TollingSilence; }
 bool onWave(float px,float pz) const {
  // The wave is a ring (an annulus) centered on the boss; only the
  // distance from the boss matters, not the angle.
  float d=std::sqrt(distance2(px,pz,x,z));
  return std::abs(d-waveRadius)<=kWaveHalfWidth;
 }
 bool inSilence(float px,float pz) const {
  return distance2(px,pz,silenceX,silenceZ)<=kSilenceRadius*kSilenceRadius;
 }
 bool onFloor(float px,float pz) const {
  return distance2(px,pz,floorX,floorZ)<=kFloorRadius*kFloorRadius;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==BellringerAttack::BellInterference) return onWave(px,pz);
  if(attack==BellringerAttack::TollingSilence) return inSilence(px,pz);
  if(attack==BellringerAttack::ResonantFloor) return onFloor(px,pz);
  return false;
 }
 // The zone to draw this frame. The wave renders during its
 // Telegraph as a static ring at maximum radius (overstating the
 // danger is fair: the player sees the full ground the wave will
 // cross) and while it expands (Execute); the silence and floor
 // zones render during the
 // Telegraph and the pre-discharge Execute (elapsed < 45), the window
 // in which stepping out is the counterplay. No zone renders in
 // Approach, Recovery, or Defeated, or at/after the discharge tick
 // (elapsed 45), when the hit has already landed.
 BellringerZoneShape visibleZone() const {
  if(state==BossState::Telegraph) {
   if(attack==BellringerAttack::BellInterference) return {BellringerZone::Wave,x,z,kWaveMaxRadius};
   if(attack==BellringerAttack::TollingSilence) return {BellringerZone::Silence,silenceX,silenceZ,kSilenceRadius};
   if(attack==BellringerAttack::ResonantFloor) return {BellringerZone::Floor,floorX,floorZ,kFloorRadius};
   return {};
  }
  if(state==BossState::Execute) {
   if(attack==BellringerAttack::BellInterference) return {BellringerZone::Wave,x,z,waveRadius};
   if(elapsed<45) {
    if(attack==BellringerAttack::TollingSilence) return {BellringerZone::Silence,silenceX,silenceZ,kSilenceRadius};
    if(attack==BellringerAttack::ResonantFloor) return {BellringerZone::Floor,floorX,floorZ,kFloorRadius};
   }
  }
  return {};
 }
 int damage() const {
  switch(attack) {
   case BellringerAttack::BellInterference: return 18;
   case BellringerAttack::TollingSilence: return 0;
   case BellringerAttack::ResonantFloor: return 15;
  }
  return 0;
 }
 // Phase 2b shape adapter over visibleZone() above, so generic
 // consumers (the archetype balance instrument) read the same shapes
 // the bespoke renderer draws. The wave ring overstates as a filled
 // circle out to the ring's outer edge: fair overstatement, never
 // understatement (zone_shape.h doctrine).
 VisibleZones visibleZones() const {
  VisibleZones out;
  const auto z=visibleZone();
  if(z.kind==BellringerZone::Silence || z.kind==BellringerZone::Floor)
   out.add({ZoneKind::Circle,false,z.x,z.z,z.radius});
  else if(z.kind==BellringerZone::Wave)
   out.add({ZoneKind::Circle,false,z.x,z.z,z.radius+kWaveHalfWidth});
  return out;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline BellringerAttack bellringerSelectAttack(Bellringer& w,const std::array<CombatantView,12>& players,int tgt,BellringerAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { BellringerAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](BellringerAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(Bellringer::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(BellringerAttack::BellInterference,4);
 add(BellringerAttack::TollingSilence,far?4:3);
 add(BellringerAttack::ResonantFloor,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return BellringerAttack::BellInterference;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 BellringerAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void Bellringer::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=BellringerAttack::BellInterference;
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
   BellringerAttack last=attack;
   attack=bellringerSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==BellringerAttack::BellInterference) {
    // The wave starts at the boss (radius 0) and expands outward.
    waveRadius=0.f;
   } else if(attack==BellringerAttack::TollingSilence) {
    // A silence zone at the target's position.
    silenceX=players[static_cast<std::size_t>(tgt)].x; silenceZ=players[static_cast<std::size_t>(tgt)].z;
   } else { // ResonantFloor
    // A large resonant zone at the target's position.
    floorX=players[static_cast<std::size_t>(tgt)].x; floorZ=players[static_cast<std::size_t>(tgt)].z;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
   if(attack==BellringerAttack::BellInterference) {
    impact=true; hitMask=0; // the wave is live for the whole execute
   }
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==BellringerAttack::BellInterference) {
   // The wave expands from radius 0 to 6 over the 90-tick execution.
   waveRadius=kWaveMaxRadius*static_cast<float>(elapsed)/90.f;
   impact=true;
  } else {
   // Tolling Silence and Resonant Floor discharge at execute tick 45 (one application).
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

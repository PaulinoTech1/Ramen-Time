// The Blizzard Broody (Elm Park, regional chicken 7, Fourteen Seals M5).
// A yuki-onna of a chicken: tall, white, quiet, dignified, and cold. It
// does not shriek or gloat. It freezes travellers with its breath and
// leads them astray in the whiteout, and it spares the ones who are
// warm. The victory line is the merciful variant, not the murderous one:
// "Still warm. ... You've done well. For once, a chicken does not insult
// the player." Combat identity: cold and whiteout, with warm zones as
// the counterplay. The player reads the cold and stands where it is
// warm, not where the Broody says to stand.
//   SNOWPACK: the Broody lays a deep snowpack (a circle, radius 2) at
//     the target's position. At execute tick 60 the snowpack discharges
//     (10 damage, once). Counterplay: step out of the snowpack. The
//     snowpack is fixed for the attack (the Broody's snow does not move).
//   WHITEOUT PURSUIT: the Broody raises a whiteout (a blinding
//     snowstorm, a circle, radius 2.5) that pursues the target player,
//     moving toward them at 0.05/tick during the 90-tick execution. At
//     execute tick 45 the whiteout discharges (15 damage, once). The
//     counterplay is the warm zones: two steaming bowls on the ground at
//     (-4,2) and (4,-2) (radius 1). If the target reaches a warm zone,
//     the whiteout melts and the pursuit ends with no damage. The whiteout
//     is a shape (a snowstorm circle), not a color; the warm zones are
//     steaming bowls, not a color. Counterplay: run to a warm zone.
//   ICE SHEAR: the Broody draws a shear line (a line, width 1.2) across
//     the whole arena through the target, in the direction of the boss's
//     facing. At execute tick 45 the shear line discharges (20 damage,
//     once). Counterplay: step off the line (move perpendicular to it).
//     The line is a shape, not a color.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): snowpack 60/120/45,
// whiteout_pursuit 45/90/45, ice_shear 60/90/45. It exposes the same
// interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Chalk Comb.
// Folklore: yuki-onna, the snow woman, has haunted Japan's snow country
// since at least the 15th century, appearing as a tall figure in white
// who freezes travellers with her breath. The best-known tale, retold by
// Lafcadio Hearn in 1904, ends not in murder but in mercy: she spares a
// man for his children's sake and melts away. Ramen Time's Broody keeps
// the cold, the quiet, and the mercy. No sexualized "ghost bride"
// framing, and Hearn's tale is not presented as the ancient original; it
// is a 1904 retelling of a village legend. See
// ~/workspace/ramen-time-research/fourteen-seals-folklore.md (not in the
// repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class BlizzardAttack { Snowpack, WhiteoutPursuit, IceShear };
struct BlizzardBroody {
 BossState state{BossState::Approach};
 BlizzardAttack attack{BlizzardAttack::Snowpack};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x424c5a5au}; // "BLZZ"
 // Snowpack: a deep snow circle (center, radius 2) at the target.
 float packX{}, packZ{};
 // Whiteout Pursuit: a blinding snowstorm circle (center, radius 2.5)
 // that moves toward the target at 0.05/tick. whiteoutDissipated is set
 // when the target reaches a warm zone (the whiteout melts).
 float whiteX{}, whiteZ{};
 bool whiteoutDissipated{};
 // Ice Shear: a shear line through the target, in the boss's facing
 // direction. The line is the set of points within 0.6 of the line
 // through (shearX, shearZ) in direction (directionX, directionZ).
 float shearX{}, shearZ{};
 // Warm zones: two steaming bowls on the ground. Standing in one melts
 // the whiteout (the pursuit ends with no damage). The warm zones are
 // fixed for the fight; they are a shape (a steaming bowl), not a color.
 static constexpr float kWarmX[2]{-4.f,4.f};
 static constexpr float kWarmZ[2]{2.f,-2.f};
 static constexpr float kWarmRadius{1.f};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kPackRadius{2.f}, kWhiteRadius{2.5f}, kShearHalfWidth{.6f};
 static int telegraphTicks(BlizzardAttack a) {
  switch(a) {
   case BlizzardAttack::Snowpack: return 60;
   case BlizzardAttack::WhiteoutPursuit: return 45;
   case BlizzardAttack::IceShear: return 60;
  }
  return 60;
 }
 static int executeTicks(BlizzardAttack a) {
  switch(a) {
   case BlizzardAttack::Snowpack: return 120;
   case BlizzardAttack::WhiteoutPursuit: return 90;
   case BlizzardAttack::IceShear: return 90;
  }
  return 90;
 }
 static int recoveryTicks(BlizzardAttack a) {
  switch(a) {
   case BlizzardAttack::Snowpack: return 45;
   case BlizzardAttack::WhiteoutPursuit: return 45;
   case BlizzardAttack::IceShear: return 45;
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
 bool inWarmZone(float px,float pz) const {
  for(int i=0;i<2;i++) if(distance2(px,pz,kWarmX[i],kWarmZ[i])<=kWarmRadius*kWarmRadius) return true;
  return false;
 }
 bool inSnowpack(float px,float pz) const {
  return distance2(px,pz,packX,packZ)<=kPackRadius*kPackRadius;
 }
 bool inWhiteout(float px,float pz) const {
  return distance2(px,pz,whiteX,whiteZ)<=kWhiteRadius*kWhiteRadius;
 }
 bool onShearLine(float px,float pz) const {
  // Distance from (px,pz) to the line through (shearX,shearZ) in
  // direction (directionX,directionZ): |(p-s) x d|.
  const float dx=px-shearX,dz=pz-shearZ;
  const float cross=std::abs(dx*directionZ-dz*directionX);
  return cross<=kShearHalfWidth;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==BlizzardAttack::Snowpack) return inSnowpack(px,pz);
  if(attack==BlizzardAttack::WhiteoutPursuit) return inWhiteout(px,pz);
  if(attack==BlizzardAttack::IceShear) return onShearLine(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. The shear line is infinite in danger(); a 40-long segment
 // centered on the shear point covers the whole arena (max corner
 // distance ~15.8). The renderer skips boxes outside the arena bounds.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==BlizzardAttack::Snowpack) out.add({ZoneKind::Circle,false,packX,packZ,kPackRadius});
  else if(attack==BlizzardAttack::WhiteoutPursuit) out.add({ZoneKind::Circle,false,whiteX,whiteZ,kWhiteRadius});
  else if(attack==BlizzardAttack::IceShear) out.add({ZoneKind::Segment,false,shearX-directionX*20.f,shearZ-directionZ*20.f,kShearHalfWidth,shearX+directionX*20.f,shearZ+directionZ*20.f});
  return out;
 }
 int damage() const {
  switch(attack) {
   case BlizzardAttack::Snowpack: return 10;
   case BlizzardAttack::WhiteoutPursuit: return 15;
   case BlizzardAttack::IceShear: return 20;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline BlizzardAttack blizzardSelectAttack(BlizzardBroody& w,const std::array<CombatantView,12>& players,int tgt,BlizzardAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { BlizzardAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](BlizzardAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(BlizzardBroody::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(BlizzardAttack::Snowpack,4);
 add(BlizzardAttack::WhiteoutPursuit,far?4:3);
 add(BlizzardAttack::IceShear,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return BlizzardAttack::Snowpack;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 BlizzardAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void BlizzardBroody::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=BlizzardAttack::Snowpack;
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
   BlizzardAttack last=attack;
   attack=blizzardSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   whiteoutDissipated=false;
   if(attack==BlizzardAttack::Snowpack) {
    // A deep snowpack at the target's position.
    packX=players[static_cast<std::size_t>(tgt)].x; packZ=players[static_cast<std::size_t>(tgt)].z;
   } else if(attack==BlizzardAttack::WhiteoutPursuit) {
    // The whiteout starts at the Broody and pursues the target.
    whiteX=x; whiteZ=z;
   } else { // IceShear
    // A shear line through the target, in the boss's facing direction.
    shearX=players[static_cast<std::size_t>(tgt)].x; shearZ=players[static_cast<std::size_t>(tgt)].z;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==BlizzardAttack::Snowpack) {
   // At execute tick 60 the snowpack discharges (one application).
   if(elapsed==60) { impact=true; hitMask=0; }
   else impact=false;
   if(elapsed>=61) impact=false;
  } else if(attack==BlizzardAttack::WhiteoutPursuit) {
   // The whiteout moves toward the target at 0.05/tick. If the target
   // reaches a warm zone, the whiteout melts and the pursuit ends with
   // no damage. At execute tick 45 the whiteout discharges (one
   // application) to anyone inside it.
   const auto& tp=players[static_cast<std::size_t>(target)];
   if(inWarmZone(tp.x,tp.z)) {
    whiteoutDissipated=true; impact=false;
    state=BossState::Recovery; timer=recoveryTicks(attack); return;
   }
   float dx=tp.x-whiteX,dz=tp.z-whiteZ,d=std::sqrt(dx*dx+dz*dz);
   if(d>.001f) { whiteX=std::clamp(whiteX+dx/d*.05f,kMinX,kMaxX); whiteZ=std::clamp(whiteZ+dz/d*.05f,kMinZ,kMaxZ); }
   if(elapsed==45) { impact=true; hitMask=0; }
   else impact=false;
   if(elapsed>=46) impact=false;
  } else { // IceShear
   // At execute tick 45 the shear line discharges (one application).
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

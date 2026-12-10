// The Lantern Fowl (Lincoln Square, regional chicken 13,
// Fourteen Seals M11). A chōchin-obake of a chicken: an old, torn,
// abandoned paper lantern (chōchin, bamboo ribs and oiled washi) whose
// paper splits to reveal an enormous eye, a long tongue, sometimes
// arms; generally mischievous rather than dangerous, its trick is
// startling people. It is primarily a visual tradition (Sekien's
// bestiaries and later prints) rather than a folktale with a story
// cycle. The general tsukumogami doctrine (objects receive souls after
// ~100 years) comes from the Muromachi Tsukumogami-ki, which never
// names a lantern; the lantern is often called a tsukumogami, not
// documented as one. The tradition's own moral is mundane (respect
// neglected things), which fits the game's comedy better than any
// invented rite. The Fowl takes that one joke seriously: the lighting
// is perfect, and the flavor is none of its business. Combat identity:
// light and shadow as the whole fight language. The single great eye
// is a telegraph (a shape, the eye opens); the theatrical reveal is
// "Behold"; the torn-paper mouth is a shape. NEVER color-alone cues:
// every telegraph is a shape (a zone, a line, a large zone), never a
// color, and there is no flashing. The boss is a prankster, not a
// monster; it startles, it does not terrify.
//   LANTERN JUDGMENT: the Fowl opens its great eye and marks a
//     judgment zone (a circle, radius 2) at the target's position. At
//     execute tick 45 the judgment discharges (20 damage, once).
//     Counterplay: step out of the judgment zone (do not stand in the
//     eye's gaze). The judgment zone is a shape, not a color.
//   EXTINGUISHED PATH: the Fowl extinguishes the path (a dark line, a
//     line from the Fowl through the target in the Fowl's facing
//     direction, half-width 0.6). At execute tick 45 the extinguished
//     path discharges (10 damage, once). Counterplay: step off the
//     line. The extinguished path is a shape (a line), not a color.
//   FINAL ILLUMINATION: the Fowl's final illumination (the great
//     reveal, "Behold") marks a large illumination zone (a circle,
//     radius 3.5) at the target's position. At execute tick 45 the
//     illumination discharges (25 damage, once). Counterplay: step out
//     of the large zone. The illumination zone is a shape, not a color.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. Timings come
// from the registry (gameplay/boss_registry.h): lantern_judgment
// 60/90/45, extinguished_path 45/90/45, final_illumination 75/120/60.
// It exposes the same interface the Arena expects, so it runs inside
// gameplay/boss_encounter.h like the Broth Broker.
// Folklore: the chōchin-obake is a haunted paper lantern: an old, torn
// lantern whose split paper opens into a great eye and a long tongue.
// It belongs to the tsukumogami (often called a tsukumogami, not
// documented as one), everyday objects said to wake after a century of
// use, more prankster than monster. The 100-year rule is not presented
// as the lantern's documented personal history. No "sacred lantern
// ritual" is invented; chōchin are everyday objects. Do not use the
// Oiwa claim (Hokusai's Hyaku Monogatari featuring a woman named Oiwa
// becoming a chōchin-obake is unverified; Oiwa is the vengeful ghost of
// Tōkaidō Yotsuya Kaidan, and her face appearing in a lantern is a
// kabuki stage effect, not a transformation into a lantern yōkai). See
// ~/workspace/ramen-time-research/fourteen-seals-folklore.md (not in
// the repo).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class LanternFowlAttack { LanternJudgment, ExtinguishedPath, FinalIllumination };
struct LanternFowl {
 BossState state{BossState::Approach};
 LanternFowlAttack attack{LanternFowlAttack::LanternJudgment};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x4c414e54u}; // "LANT"
 // Lantern Judgment: a judgment zone (center, radius 2) at the target.
 float judgeX{}, judgeZ{};
 // Extinguished Path: a dark line from the Fowl through the target in
 // the Fowl's facing direction, half-width 0.6. The line is defined by
 // the Fowl's position and direction at the telegraph.
 float pathX{}, pathZ{}, pathDirX{}, pathDirZ{};
 // Final Illumination: a large illumination zone (center, radius 3.5)
 // at the target.
 float illumX{}, illumZ{};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kJudgeRadius{2.f}, kPathHalfWidth{0.6f}, kIllumRadius{3.5f};
 static int telegraphTicks(LanternFowlAttack a) {
  switch(a) {
   case LanternFowlAttack::LanternJudgment: return 60;
   case LanternFowlAttack::ExtinguishedPath: return 45;
   case LanternFowlAttack::FinalIllumination: return 75;
  }
  return 60;
 }
 static int executeTicks(LanternFowlAttack a) {
  switch(a) {
   case LanternFowlAttack::LanternJudgment: return 90;
   case LanternFowlAttack::ExtinguishedPath: return 90;
   case LanternFowlAttack::FinalIllumination: return 120;
  }
  return 90;
 }
 static int recoveryTicks(LanternFowlAttack a) {
  switch(a) {
   case LanternFowlAttack::LanternJudgment: return 45;
   case LanternFowlAttack::ExtinguishedPath: return 45;
   case LanternFowlAttack::FinalIllumination: return 60;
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
 bool inJudgment(float px,float pz) const {
  return distance2(px,pz,judgeX,judgeZ)<=kJudgeRadius*kJudgeRadius;
 }
 bool onPath(float px,float pz) const {
  // A line from the Fowl (pathX,pathZ) in the Fowl's facing direction
  // (pathDirX,pathDirZ), half-width 0.6 via cross product.
  float dx=px-pathX,dz=pz-pathZ;
  float cross=std::abs(dx*pathDirZ-dz*pathDirX);
  float along=dx*pathDirX+dz*pathDirZ;
  return cross<=kPathHalfWidth && along>=0.f && along<=12.f;
 }
 bool inIllumination(float px,float pz) const {
  return distance2(px,pz,illumX,illumZ)<=kIllumRadius*kIllumRadius;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==LanternFowlAttack::LanternJudgment) return inJudgment(px,pz);
  if(attack==LanternFowlAttack::ExtinguishedPath) return onPath(px,pz);
  if(attack==LanternFowlAttack::FinalIllumination) return inIllumination(px,pz);
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. The extinguished path is a 12-long ray from the Fowl.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==LanternFowlAttack::LanternJudgment) out.add({ZoneKind::Circle,false,judgeX,judgeZ,kJudgeRadius});
  else if(attack==LanternFowlAttack::ExtinguishedPath) out.add({ZoneKind::Segment,false,pathX,pathZ,kPathHalfWidth,pathX+pathDirX*12.f,pathZ+pathDirZ*12.f});
  else if(attack==LanternFowlAttack::FinalIllumination) out.add({ZoneKind::Circle,false,illumX,illumZ,kIllumRadius});
  return out;
 }
 int damage() const {
  switch(attack) {
   case LanternFowlAttack::LanternJudgment: return 20;
   case LanternFowlAttack::ExtinguishedPath: return 10;
   case LanternFowlAttack::FinalIllumination: return 25;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline LanternFowlAttack lanternFowlSelectAttack(LanternFowl& w,const std::array<CombatantView,12>& players,int tgt,LanternFowlAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { LanternFowlAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](LanternFowlAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(LanternFowl::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(LanternFowlAttack::LanternJudgment,4);
 add(LanternFowlAttack::ExtinguishedPath,far?4:3);
 add(LanternFowlAttack::FinalIllumination,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return LanternFowlAttack::LanternJudgment;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 LanternFowlAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void LanternFowl::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=LanternFowlAttack::LanternJudgment;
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
   LanternFowlAttack last=attack;
   attack=lanternFowlSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==LanternFowlAttack::LanternJudgment) {
    // A judgment zone at the target's position.
    judgeX=players[static_cast<std::size_t>(tgt)].x; judgeZ=players[static_cast<std::size_t>(tgt)].z;
   } else if(attack==LanternFowlAttack::ExtinguishedPath) {
    // A dark line from the Fowl through the target in the Fowl's facing direction.
    pathX=x; pathZ=z; pathDirX=directionX; pathDirZ=directionZ;
   } else { // FinalIllumination
    // A large illumination zone at the target's position.
    illumX=players[static_cast<std::size_t>(tgt)].x; illumZ=players[static_cast<std::size_t>(tgt)].z;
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

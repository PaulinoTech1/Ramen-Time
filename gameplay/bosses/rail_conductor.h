// The Rail Conductor (Union Station, regional chicken 4). An enormous
// chicken in a conductor's cap, obsessed with timetables, platforms, and
// the sacred schedule. It runs the platform like a railroad: everything
// arrives on time, and everything late is a personal insult.
// Combat identity: schedule and positioning. The player reads the
// timetable (marked lanes and corridors) and stands where the schedule
// says to stand.
//   DEPARTURE WINDOW: three lanes (one on the target player, two offset
//     by 3) are marked during the telegraph. At execute tick 60 the lanes
//     discharge (20 damage, lane width 1.2). Counterplay: stand between
//     the lanes. The lanes are fixed for the attack (trains run on
//     schedule); the target player's position at telegraph entry decides
//     where they fall.
//   PLATFORM TRANSFER: two safe corridors (width 2.0) shift at execute
//     entry from the edge positions to the marked center positions. During
//     execute, being outside both corridors is dangerous (10 damage, once
//     per attack). Counterplay: move into a marked corridor during the
//     45-tick telegraph. The corridors are marked, not color-only: the
//     HUD names them and the 3D view draws them as floor strips.
//   MISSED CONNECTION: the Conductor records its departure point, then
//     hurries toward the target player. At execute tick 45 a delayed
//     strike lands at the departure point (22 damage, radius 2).
//     Counterplay: do not stand where the Conductor was standing when
//     the attack began.
// The boss is a deterministic timer state machine on the Golden Chicken
// pattern (Approach / Telegraph / Execute / Recovery / Defeated), with a
// fixed LCG seed so host tests can replay exact encounters. It exposes
// the same interface the Arena expects (step, danger, damage, stuns,
// poisons, grabs, defeat), so it runs inside gameplay/boss_encounter.h.
// Folklore: karakasa-obake, the one-eyed hopping paper umbrella of
// Edo-period picture books and card games. The tradition is visual, not
// a folktale: there are almost no legends behind it, and no classical
// text calls the umbrella a tsukumogami (modern books often do). The
// Conductor is that visual joke turned into a transit inspector.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "golden_chicken.h" // BossState, CombatantView
namespace ramen {
enum class RailAttack { DepartureWindow, PlatformTransfer, MissedConnection };
struct RailConductor {
 BossState state{BossState::Approach};
 RailAttack attack{RailAttack::DepartureWindow};
 float x{}, z{-2}, directionX{}, directionZ{1}, height{};
 int timer{60}, elapsed{}, target{};
 unsigned hitMask{};
 bool impact{};
 std::uint32_t seed{0x5241494cu}; // "RAIL"
 // Departure Window: three marked lanes (centers), width 1.2 each.
 float laneX[3]{};
 // Platform Transfer: safe corridors (centers), width 2.0 each. The
 // corridors sit at the edge positions during the telegraph and shift to
 // the marked center positions at execute entry.
 float corridorX[2]{-4.5f,4.5f}, corridorTargetX[2]{-1.5f,1.5f};
 // Missed Connection: the departure point the delayed strike lands on.
 float strikeX{}, strikeZ{};
 bool strikeArmed{};
 // Suction/vent hooks required by the encounter template; this boss has
 // neither mechanic, so both report inactive.
 float suctionX{}, suctionZ{};
 long attacksInitiated{}, attacksHit{}, damageDealt{};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-6.f}, kMaxX{6.f}, kMinZ{-4.f}, kMaxZ{4.5f};
 static constexpr float kLaneHalfWidth{.6f}, kCorridorHalfWidth{1.f};
 static int telegraphTicks(RailAttack a) {
  switch(a) {
   case RailAttack::DepartureWindow: return 60;
   case RailAttack::PlatformTransfer: return 45;
   case RailAttack::MissedConnection: return 60;
  }
  return 60;
 }
 static int executeTicks(RailAttack a) {
  switch(a) {
   case RailAttack::DepartureWindow: return 120;
   case RailAttack::PlatformTransfer: return 90;
   case RailAttack::MissedConnection: return 90;
  }
  return 90;
 }
 static int recoveryTicks(RailAttack a) {
  switch(a) {
   case RailAttack::MissedConnection: return 60;
   default: return 45;
  }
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
 bool inLane(float px) const {
  for(int i=0;i<3;i++) if(std::abs(px-laneX[i])<=kLaneHalfWidth) return true;
  return false;
 }
 bool inCorridor(float px) const {
  for(int i=0;i<2;i++) if(std::abs(px-corridorX[i])<=kCorridorHalfWidth) return true;
  return false;
 }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute || !impact) return false;
  if(attack==RailAttack::DepartureWindow) return inLane(px);
  if(attack==RailAttack::PlatformTransfer) return !inCorridor(px);
  if(attack==RailAttack::MissedConnection)
   return strikeArmed && distance2(px,pz,strikeX,strikeZ)<=4.f;
  return false;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. The corridors are SAFE zones (damage lands outside them). The
 // telegraph marks where the corridors WILL be: they wait at the edges
 // during the telegraph and shift to the targets at execute entry, so
 // drawing the live positions during the telegraph would send players to
 // the edges, outside the execute-time safe corridors.
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  if(attack==RailAttack::DepartureWindow) for(int i=0;i<3;i++) out.add({ZoneKind::BarX,false,laneX[i],0.f,kLaneHalfWidth});
  else if(attack==RailAttack::PlatformTransfer) {
   const float* cx=state==BossState::Telegraph?corridorTargetX:corridorX;
   for(int i=0;i<2;i++) out.add({ZoneKind::BarX,true,cx[i],0.f,kCorridorHalfWidth});
  } else if(attack==RailAttack::MissedConnection) out.add({ZoneKind::Circle,false,strikeX,strikeZ,2.f});
  return out;
 }
 int damage() const {
  switch(attack) {
   case RailAttack::DepartureWindow: return 20;
   case RailAttack::PlatformTransfer: return 10;
   case RailAttack::MissedConnection: return 22;
  }
  return 0;
 }
 void syncPhaseToHealth(int,int) {}
 void step(const std::array<CombatantView,12>& players);
};
inline RailAttack railSelectAttack(RailConductor& w,const std::array<CombatantView,12>& players,int tgt,RailAttack last) {
 // Weighted, contextual selection; never the immediately previous attack.
 struct Choice { RailAttack attack; int weight; };
 Choice pool[3]; int n=0;
 auto add=[&](RailAttack a,int weight) { if(weight>0) pool[n++]={a,weight}; };
 float td=std::sqrt(RailConductor::distance2(w.x,w.z,players[static_cast<std::size_t>(tgt)].x,players[static_cast<std::size_t>(tgt)].z));
 bool far=td>6.f;
 add(RailAttack::DepartureWindow,4);
 add(RailAttack::PlatformTransfer,far?4:3);
 add(RailAttack::MissedConnection,far?4:3);
 int total=0; for(int i=0;i<n;i++) total+=pool[i].weight;
 if(total<=0) return RailAttack::DepartureWindow;
 unsigned roll=w.random()%static_cast<unsigned>(total);
 RailAttack chosen=pool[0].attack;
 for(int i=0;i<n;i++) { if(roll<static_cast<unsigned>(pool[i].weight)) { chosen=pool[i].attack; break; } roll-=static_cast<unsigned>(pool[i].weight); }
 if(chosen==last && n>1) {
  for(int i=0;i<n;i++) if(pool[i].attack==chosen) { chosen=pool[(i+1)%n].attack; break; }
 }
 return chosen;
}
inline void RailConductor::step(const std::array<CombatantView,12>& players) {
 impact=false;
 // Boss depth 6: corrupt state fails closed. A timer at INT_MIN
 // overflowed on decrement and a huge timer pinned the boss in
 // Approach effectively forever; a corrupt attack executed as
 // the third attack; a NaN body never recovered (clamp passes NaN).
 timer=std::clamp(timer,0,100000); elapsed=std::clamp(elapsed,0,100000); target=std::clamp(target,0,11);
 if(static_cast<int>(attack)<0 || static_cast<int>(attack)>2) attack=RailAttack::DepartureWindow;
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
   RailAttack last=attack;
   attack=railSelectAttack(*this,players,tgt,last);
   state=BossState::Telegraph; elapsed=0; hitMask=0; timer=telegraphTicks(attack);
   ++attacksInitiated;
   float pdx=players[static_cast<std::size_t>(tgt)].x-x,pdz=players[static_cast<std::size_t>(tgt)].z-z,pd=std::sqrt(pdx*pdx+pdz*pdz);
   directionX=pd>.001f?pdx/pd:0; directionZ=pd>.001f?pdz/pd:1;
   if(attack==RailAttack::DepartureWindow) {
    // Three lanes: one on the target, two offset by 3, clamped to the arena.
    const float cx=players[static_cast<std::size_t>(tgt)].x;
    // Lane centers clamp to the player arena bounds (+-7), not the boss
    // movement clamp (+-6): a player pinned at the arena wall must still
    // stand in a departure lane, or the discharge can never reach them.
    laneX[0]=std::clamp(cx-3.f,-7.f,7.f);
    laneX[1]=std::clamp(cx,-7.f,7.f);
    laneX[2]=std::clamp(cx+3.f,-7.f,7.f);
   } else if(attack==RailAttack::PlatformTransfer) {
    // Corridors wait at the edges during the telegraph; the marked center
    // positions are where they shift to at execute entry.
    corridorX[0]=-4.5f; corridorX[1]=4.5f;
    corridorTargetX[0]=-1.5f; corridorTargetX[1]=1.5f;
   } else { // MissedConnection
    strikeX=x; strikeZ=z; strikeArmed=false;
   }
  }
 } else if(state==BossState::Telegraph) {
  if(--timer<=0) {
   state=BossState::Execute; elapsed=0; timer=executeTicks(attack);
   if(attack==RailAttack::PlatformTransfer) {
    corridorX[0]=corridorTargetX[0]; corridorX[1]=corridorTargetX[1];
    impact=true; hitMask=0; // the corridors are live for the whole execute
   } else if(attack==RailAttack::MissedConnection) {
    strikeArmed=true;
   }
  }
 } else if(state==BossState::Execute) {
  ++elapsed;
  if(attack==RailAttack::DepartureWindow) {
   // At execute tick 60 the lanes discharge (one damage application).
   if(elapsed==60) { impact=true; hitMask=0; }
   else impact=false;
   if(elapsed>=61) impact=false;
  } else if(attack==RailAttack::PlatformTransfer) {
   // The corridors stay live for the whole execute; the encounter's
   // hitMask gives each player one hit per attack.
   impact=true;
  } else { // MissedConnection
   // The Conductor hurries toward the target; at tick 45 the delayed
   // strike lands at the departure point.
   float dx=players[static_cast<std::size_t>(target)].x-x,dz=players[static_cast<std::size_t>(target)].z-z,d=std::sqrt(dx*dx+dz*dz);
   if(d>.01f) { x=std::clamp(x+dx/d*.12f,kMinX,kMaxX); z=std::clamp(z+dz/d*.12f,kMinZ,kMaxZ); }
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

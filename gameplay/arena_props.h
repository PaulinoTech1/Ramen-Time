#pragma once
// Living Arena (design: docs/superpowers/specs/2026-11-18-living-arena-design.md).
//
// The Golden Chicken fight's Market is a weapon for both sides. Physical props
// (stockpots, stall awnings, soy barrels, hanging lanterns, debris) sit in the
// arena. A player in reach presses Interact and performs that prop's signature
// move: a locked, animated move with a heavy, unmistakable impact (hit-stop,
// per-prop event bits for sound and rumble). The Golden Chicken reaches for
// props too, with a readable telegraph and a marked landing zone, then hurls
// them; using the prop first denies it. Props break when used and never come
// back, so the Market wears down over the fight.
//
// The boss also reshapes the Market at each phase change (the cutscene videos
// play over the change): Phase 2 (after Depths of Darkness) collapses stalls
// into burning debris that blocks movement and burns; Phase 3 (after The Void)
// tears the burning wreckage loose into grabbable debris and scatters more.
//
// Deterministic: fixed arrays, scripted motion, no RNG, no threads. All state
// below is authoritative (saved in RTARENA 7, hashed by replays) except the
// fields marked transient. The logic is templated on the Arena so this header
// does not depend on arena.h (arena.h includes it and owns an ArenaProps).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace ramen {
enum class PropKind : int { Stockpot=0, Awning=1, SoyBarrel=2, Lantern=3, Debris=4 };
// Idle: grabbable. InMove: a player's signature move is using it. BossReach:
// the Golden Chicken is reaching for it (telegraph). BossFlight: hurled by the
// boss, landing at (tx,tz). Rolling/Flying: launched by a player. Burning: a
// collapsed, burning stall (Phase 2 blocker). Broken: gone for this fight.
enum class PropState : int { Idle=0, InMove, BossReach, BossFlight, Rolling, Flying, Burning, Broken };
inline constexpr int kPropKinds=5;
inline constexpr int kPropStates=8;
inline constexpr int kArenaPropMax=16;
struct ArenaProp {
 PropKind kind{PropKind::Stockpot}; PropState state{PropState::Broken};
 float x{},z{},vx{},vz{},tx{},tz{}; // position; velocity (Rolling/Flying); boss landing target
 int timer{}; int user{-1};          // ticks in the current state; player index (InMove/Rolling/Flying) or -1
};
// Per-kind signature move tuning. moveTicks: the whole locked move; impactTick:
// when it lands (or launches, for the barrel and debris); reach: how close the
// player must stand; damage: to the boss on a hit.
struct PropMoveSpec { int moveTicks, impactTick; float reach; int damage; };
inline constexpr std::array<PropMoveSpec,kPropKinds> kPropMoves{{
 {42,30,1.4f,90},  // Stockpot: heave overhead, slam: broth splash, the boss is slowed
 {36,22,1.6f,70},  // Awning: rip it down onto the boss: pinned
 {20,12,1.3f,80},  // SoyBarrel: kick it rolling: hits on contact, knocks the boss back
 {32,18,1.8f,50},  // Lantern: swing it into the boss: sets it alight (chili burn)
 {34,20,1.4f,100}, // Debris: flip it up and launch it
}};
inline constexpr float kStockpotSplashOffset=1.4f, kStockpotSplashRadius=2.4f;
inline constexpr float kAwningReachToBoss=3.2f, kLanternReachToBoss=2.8f;
inline constexpr int kStockpotSlowTicks=180, kAwningPinTicks=90, kLanternBurnTicks=180;
inline constexpr float kBarrelSpeed=.2f, kBarrelHitRadius=1.1f, kBarrelKnockback=1.2f; inline constexpr int kBarrelLife=100;
inline constexpr float kDebrisSpeed=.28f, kDebrisHitRadius=1.2f; inline constexpr int kDebrisLife=50;
inline constexpr int kPropHitStopTicks=6;              // the whole fight freezes this long on a prop hit
inline constexpr int kBossReachTicks=54;               // the Chicken's readable reach (telegraph)
inline constexpr int kBossFlightTicks=36;              // the hurled prop's flight to its marked landing zone
inline constexpr float kBossReachRange=5.f;            // the Chicken only reaches for props this close
inline constexpr float kBossLandingRadius=1.5f;
inline constexpr int kBossLandingDamage=18; // 36 at 4+ players (damageScalePercent caps at 200%)
inline constexpr int kBossPropFirstCooldown=300;       // no reach in the first 5 s of a phase
inline constexpr std::array<int,4> kBossPropCooldown{{540,540,420,360}}; // by phase (index 0 unused)
inline constexpr float kBurningRadius=.95f, kBurningContact=1.05f; inline constexpr int kBurningDamage=3; // a chip, not a wall of damage: the stalls shape movement (measured: 6 shortened scripted fights by ~400 ticks)
// Player event bits (Player::events, read by Java for sound and rumble).
// Bits stay below 1<<24: events travel to Java as a float.
inline constexpr unsigned kEventGuardBlock=1u<<24; // guard halved a direct hit; Java resolves it above plain damage, below cluck/poison/thrown (haptics audit 2026-12-09)
inline constexpr unsigned kEventPropMove=1u<<17;      // a signature move started (whoosh, prompt clears)
inline constexpr unsigned kEventPropImpactBase=1u<<18; // + kind (bits 18..22): this player's prop hit/landed
inline constexpr unsigned kEventBossPropLanding=1u<<23; // the Chicken's hurled prop landed near this player
inline constexpr unsigned propImpactBit(PropKind kind) { return kEventPropImpactBase<<static_cast<int>(kind); }

struct ArenaProps {
 std::array<ArenaProp,kArenaPropMax> props{};
 int layoutPhase{};   // 0: no layout yet (fresh fight or a pre-v7 save); else the boss phase laid out
 int hitStop{};       // ticks of whole-fight freeze left
 int bossPinTicks{},bossSlowTicks{};
 int bossProp{-1};    // the prop the Chicken is reaching for or hurling, or -1
 int bossPropCooldown{kBossPropFirstCooldown};
 std::array<int,12> moveProp{}; // the prop each player's move is using, or -1
 std::array<int,12> moveTicks{};
 // Transient (never saved or hashed): Interact must be released between moves.
 std::array<bool,12> interactLatch{};
 ArenaProps() { moveProp.fill(-1); }
 bool bossPinned() const { return bossPinTicks>0; }
 // The Chicken stands still while pinned or reaching; slowed, it acts every other tick.
 bool bossHeld(std::uint64_t ticks) const {
  if(bossPinTicks>0) return true;
  if(bossProp>=0 && props[static_cast<std::size_t>(bossProp)].state==PropState::BossReach) return true;
  return bossSlowTicks>0 && (ticks&1u)!=0;
 }
 int liveCount() const { int n=0; for(const auto& p:props) if(p.state!=PropState::Broken) ++n; return n; }
 // Fills the first free slot. A broken slot still referenced by a running move
 // (the stockpot just slammed, the move is finishing) or by the boss is not free.
 void place(PropKind kind,float x,float z,PropState state=PropState::Idle) {
  for(int k=0;k<kArenaPropMax;++k) {
   auto& p=props[static_cast<std::size_t>(k)];
   if(p.state!=PropState::Broken || k==bossProp || std::find(moveProp.begin(),moveProp.end(),k)!=moveProp.end()) continue;
   p=ArenaProp{}; p.kind=kind; p.state=state; p.x=x; p.z=z; return;
  }
 }
 // Releases a player's move (stunned, disconnected, cancelled, hit): the prop
 // drops back where it was, still usable. Nothing is lost to an interruption.
 void cancelMove(int player) {
  const int index=moveProp[static_cast<std::size_t>(player)]; if(index<0) return;
  auto& p=props[static_cast<std::size_t>(index)];
  if(p.state==PropState::InMove && p.user==player) { p.state=PropState::Idle; p.user=-1; p.timer=0; }
  moveProp[static_cast<std::size_t>(player)]=-1; moveTicks[static_cast<std::size_t>(player)]=0;
 }
 // Phase layouts. Positions avoid the egg supply piles and the spawn rows.
 void layPhase1() {
  for(auto& p:props) p=ArenaProp{};
  place(PropKind::Stockpot,-7.f,4.2f); place(PropKind::Stockpot,7.f,4.2f);
  place(PropKind::Awning,-3.f,-4.f); place(PropKind::Awning,3.f,-4.f);
  place(PropKind::SoyBarrel,-9.6f,.2f); place(PropKind::SoyBarrel,9.6f,.2f);
  place(PropKind::Lantern,-7.5f,-1.2f); place(PropKind::Lantern,7.5f,-1.2f);
 }
 // Phase 2, after Depths of Darkness: the burning Chicken crashed into the
 // Market. Standing stalls collapse into burning debris, and two more stalls
 // fall across the floor, turning the open room into lanes.
 void layPhase2() {
  for(auto& p:props) if(p.kind==PropKind::Awning && p.state==PropState::Idle) { p.state=PropState::Burning; p.timer=0; p.user=-1; }
  place(PropKind::Awning,-2.5f,1.2f,PropState::Burning); place(PropKind::Awning,2.5f,-1.2f,PropState::Burning);
  place(PropKind::Debris,-6.f,2.4f); place(PropKind::Debris,6.f,-2.4f);
 }
 // Phase 3, after The Void: the black hole tore the wreckage loose. Burning
 // stalls become grabbable debris and more is scattered across the floor.
 void layPhase3() {
  for(auto& p:props) if(p.state==PropState::Burning) { p.kind=PropKind::Debris; p.state=PropState::Idle; p.timer=0; }
  place(PropKind::Debris,-8.f,-3.4f); place(PropKind::Debris,0.f,4.4f); place(PropKind::Debris,8.f,3.f);
 }
 void releaseBossProp() {
  if(bossProp>=0) { auto& p=props[static_cast<std::size_t>(bossProp)]; if(p.state==PropState::BossReach || p.state==PropState::BossFlight) p.state=PropState::Broken; }
  bossProp=-1;
 }
 // Called every combat step. Lays out the arena for the boss's phase, once.
 // A phase change also ends any boss reach or flight and any status effects.
 void ensureLayout(int phase) {
  phase=std::clamp(phase,1,3);
  if(layoutPhase==phase) return;
  if(layoutPhase==0) { layPhase1(); if(phase>=2) layPhase2(); if(phase>=3) layPhase3(); }
  else { if(phase>=2 && layoutPhase<2) layPhase2(); if(phase>=3 && layoutPhase<3) layPhase3(); }
  layoutPhase=phase; releaseBossProp(); bossPinTicks=0; bossSlowTicks=0; bossPropCooldown=kBossPropFirstCooldown;
 }
};

inline float propDistance2(float ax,float az,float bx,float bz) { const float dx=ax-bx,dz=az-bz; return dx*dx+dz*dz; }

// The boss takes a prop hit: damage, the freeze, and the per-kind status.
template<class A> void propHitBoss(A& a,int player,PropKind kind,float dirX,float dirZ) {
 auto& props=a.props;
 a.targetHealth=std::max(0,a.targetHealth-kPropMoves[static_cast<std::size_t>(kind)].damage);
 props.hitStop=kPropHitStopTicks;
 switch(kind) {
  case PropKind::Stockpot: props.bossSlowTicks=kStockpotSlowTicks; break;
  case PropKind::Awning: props.bossPinTicks=kAwningPinTicks; break;
  case PropKind::Lantern: if(a.burnTicks<=0) a.burnTick=0; a.burnTicks=std::max(a.burnTicks,kLanternBurnTicks); break;
  case PropKind::SoyBarrel: {
   a.boss.x=std::clamp(a.boss.x+dirX*kBarrelKnockback,decltype(a.boss)::kMinX,decltype(a.boss)::kMaxX);
   a.boss.z=std::clamp(a.boss.z+dirZ*kBarrelKnockback,decltype(a.boss)::kMinZ,decltype(a.boss)::kMaxZ);
   break; }
  case PropKind::Debris: break;
 }
 if(player>=0 && player<12) a.players[static_cast<std::size_t>(player)].events|=propImpactBit(kind);
}
template<class A> bool propBossHittable(const A& a) {
 return a.targetHealth>0 && a.boss.state!=decltype(a.boss.state)::Defeated && a.boss.state!=decltype(a.boss.state)::Transition;
}

// A player's prop step, called from the Arena's player loop after the stun
// check. Returns true when the player is busy with a signature move this tick
// (the caller skips normal movement and throwing). Revive keeps priority: with
// a downed or poisoned teammate in revive reach, Interact revives instead.
template<class A> bool propPlayerStep(A& a,int i,bool interact,bool blocked) {
 auto& props=a.props; auto& player=a.players[static_cast<std::size_t>(i)];
 const std::size_t si=static_cast<std::size_t>(i);
 if(!interact) props.interactLatch[si]=false;
 int index=props.moveProp[si];
 if(index>=0) {
  auto& prop=props.props[static_cast<std::size_t>(index)];
  const auto& spec=kPropMoves[static_cast<std::size_t>(prop.kind)];
  const int t=++props.moveTicks[si];
  player.vx=player.vz=0;
  if(t==spec.impactTick) {
   const float fx=player.facingX,fz=player.facingZ;
   switch(prop.kind) {
    case PropKind::Stockpot: {
     const float cx=player.x+fx*kStockpotSplashOffset,cz=player.z+fz*kStockpotSplashOffset;
     player.events|=propImpactBit(prop.kind);
     if(propBossHittable(a) && a.boss.height<=.6f && propDistance2(cx,cz,a.boss.x,a.boss.z)<=kStockpotSplashRadius*kStockpotSplashRadius) propHitBoss(a,i,prop.kind,fx,fz);
     prop.state=PropState::Broken; break; }
    case PropKind::Awning:
     player.events|=propImpactBit(prop.kind);
     if(propBossHittable(a) && a.boss.height<=.6f && propDistance2(player.x,player.z,a.boss.x,a.boss.z)<=kAwningReachToBoss*kAwningReachToBoss) propHitBoss(a,i,prop.kind,fx,fz);
     prop.state=PropState::Broken; break;
    case PropKind::Lantern:
     player.events|=propImpactBit(prop.kind);
     if(propBossHittable(a) && a.boss.height<=1.2f && propDistance2(player.x,player.z,a.boss.x,a.boss.z)<=kLanternReachToBoss*kLanternReachToBoss) propHitBoss(a,i,prop.kind,fx,fz);
     prop.state=PropState::Broken; break;
    case PropKind::SoyBarrel:
     prop.state=PropState::Rolling; prop.x=player.x+fx*.8f; prop.z=player.z+fz*.8f; prop.vx=fx*kBarrelSpeed; prop.vz=fz*kBarrelSpeed; prop.timer=0; prop.user=i; break;
    case PropKind::Debris:
     prop.state=PropState::Flying; prop.x=player.x+fx*.6f; prop.z=player.z+fz*.6f; prop.vx=fx*kDebrisSpeed; prop.vz=fz*kDebrisSpeed; prop.timer=0; prop.user=i; break;
   }
  }
  if(t>=spec.moveTicks) { props.moveProp[si]=-1; props.moveTicks[si]=0; }
  return true;
 }
 if(!interact || blocked || props.interactLatch[si]) return false;
 // Revive priority: a downed or poisoned teammate in revive reach (1.75).
 for(int j=0;j<12;++j) if(j!=i) {
  const auto& o=a.players[static_cast<std::size_t>(j)];
  if(o.present && (o.health==0 || (o.health>0 && o.poisonDoses>0)) && propDistance2(player.x,player.z,o.x,o.z)<3.0625f) return false;
 }
 int best=-1; float bestD=0;
 for(int k=0;k<kArenaPropMax;++k) {
  const auto& prop=props.props[static_cast<std::size_t>(k)];
  if(prop.state!=PropState::Idle && prop.state!=PropState::BossReach) continue; // grabbing the prop the Chicken reaches for denies it
  const float reach=kPropMoves[static_cast<std::size_t>(prop.kind)].reach;
  const float d=propDistance2(player.x,player.z,prop.x,prop.z);
  if(d<=reach*reach && (best<0 || d<bestD)) { best=k; bestD=d; }
 }
 if(best<0) return false;
 auto& prop=props.props[static_cast<std::size_t>(best)];
 if(prop.state==PropState::BossReach) { props.bossProp=-1; props.bossPropCooldown=kBossPropCooldown[static_cast<std::size_t>(std::clamp(a.boss.phase,1,3))]; } // denied: the reach whiffs
 prop.state=PropState::InMove; prop.user=i; prop.timer=0;
 props.moveProp[si]=best; props.moveTicks[si]=0; props.interactLatch[si]=true;
 // Face the boss when it is near enough to matter (an assisted, readable aim).
 const float bx=a.boss.x-player.x,bz=a.boss.z-player.z,bd=std::sqrt(bx*bx+bz*bz);
 if(bd>.05f && bd<9.f) { player.facingX=bx/bd; player.facingZ=bz/bd; }
 player.vx=player.vz=0; player.events|=kEventPropMove;
 return true;
}

// The reference player response to the Chicken's prop throw: step straight out
// of a marked landing zone (and hold fire while doing it). Scripted test parties
// and the graphics probe fixture use it so simulated fights play the way people
// do; it reads the authoritative state only and never writes the Arena.
template<class A,class In> void dodgePropMarks(const A& a,int i,In& in) {
 const auto& p=a.players[static_cast<std::size_t>(i)];
 if(!p.connected || p.health<=0) return;
 for(const auto& q:a.props.props) {
  if(q.state!=PropState::BossReach && q.state!=PropState::BossFlight) continue;
  float dx=p.x-q.tx,dz=p.z-q.tz; const float d=std::sqrt(dx*dx+dz*dz);
  if(d>=kBossLandingRadius+.5f) continue;
  if(d<.01f) { dx=p.x>0?-1.f:1.f; dz=0; } else { dx/=d; dz/=d; }
  in.x=dx; in.z=dz; in.fire=false; in.interact=false; return;
 }
}
// Everything else, once per combat step after the players and the boss moved:
// launched props, the Chicken's reach and throw, burning blockers, and timers.
template<class A> void propWorldStep(A& a) {
 auto& props=a.props;
 const int phase=std::clamp(a.boss.phase,1,3);
 if(props.bossPinTicks>0) --props.bossPinTicks;
 if(props.bossSlowTicks>0) --props.bossSlowTicks;
 const float hw=a.playerHalfWidth();
 for(int k=0;k<kArenaPropMax;++k) {
  auto& prop=props.props[static_cast<std::size_t>(k)];
  if(prop.state==PropState::Rolling || prop.state==PropState::Flying) {
   ++prop.timer; prop.x+=prop.vx; prop.z+=prop.vz;
   const bool rolling=prop.state==PropState::Rolling;
   const float radius=rolling?kBarrelHitRadius:kDebrisHitRadius;
   const bool heightOk=rolling?a.boss.height<=.6f:a.boss.height<=3.f;
   if(propBossHittable(a) && heightOk && propDistance2(prop.x,prop.z,a.boss.x,a.boss.z)<=radius*radius) {
    const float speed=std::sqrt(prop.vx*prop.vx+prop.vz*prop.vz);
    propHitBoss(a,prop.user,prop.kind,speed>0?prop.vx/speed:0.f,speed>0?prop.vz/speed:0.f);
    prop.state=PropState::Broken; continue;
   }
   if(std::abs(prop.x)>hw+.5f || prop.z< -5.f || prop.z>5.5f || prop.timer>=(rolling?kBarrelLife:kDebrisLife)) prop.state=PropState::Broken;
  }
 }
 // The Chicken's prop attack. It reaches only from a calm, grounded approach.
 if(props.bossProp<0) {
  if(props.bossPropCooldown>0) --props.bossPropCooldown;
  else if(propBossHittable(a) && a.boss.state==decltype(a.boss.state)::Approach && a.boss.height<=.05f && props.bossPinTicks==0) {
   int best=-1; float bestD=kBossReachRange*kBossReachRange;
   for(int k=0;k<kArenaPropMax;++k) {
    const auto& prop=props.props[static_cast<std::size_t>(k)];
    if(prop.state!=PropState::Idle || prop.kind==PropKind::Awning) continue; // stalls are fixtures; the Chicken throws loose props
    const float d=propDistance2(a.boss.x,a.boss.z,prop.x,prop.z);
    if(d<bestD) { best=k; bestD=d; }
   }
   int target=-1; float targetD=0;
   if(best>=0) for(int i=0;i<12;++i) {
    const auto& p=a.players[static_cast<std::size_t>(i)];
    if(!p.connected || p.health<=0) continue;
    const auto& prop=props.props[static_cast<std::size_t>(best)];
    const float d=propDistance2(prop.x,prop.z,p.x,p.z);
    if(target<0 || d<targetD) { target=i; targetD=d; }
   }
   if(best>=0 && target>=0) {
    auto& prop=props.props[static_cast<std::size_t>(best)];
    const auto& p=a.players[static_cast<std::size_t>(target)];
    prop.state=PropState::BossReach; prop.timer=0; prop.user=-1;
    prop.tx=std::clamp(p.x,-hw,hw); prop.tz=std::clamp(p.z,-4.5f,5.f); // the landing zone is marked from the first tick
    props.bossProp=best;
   }
  }
 } else {
  auto& prop=props.props[static_cast<std::size_t>(props.bossProp)];
  if(!propBossHittable(a) || props.bossPinTicks>0) { // pinned or the fight paused: the reach is abandoned, the prop stays usable
   if(prop.state==PropState::BossReach) { prop.state=PropState::Idle; prop.timer=0; props.bossProp=-1; props.bossPropCooldown=kBossPropCooldown[static_cast<std::size_t>(phase)]; }
  }
  if(props.bossProp>=0 && prop.state==PropState::BossReach && ++prop.timer>=kBossReachTicks) {
   prop.state=PropState::BossFlight; prop.timer=0; prop.x=a.boss.x; prop.z=a.boss.z; // it leaves the Chicken's wings
  } else if(props.bossProp>=0 && prop.state==PropState::BossFlight && ++prop.timer>=kBossFlightTicks) {
   prop.x=prop.tx; prop.z=prop.tz;
   for(int i=0;i<12;++i) {
    auto& p=a.players[static_cast<std::size_t>(i)];
    if(!p.connected || p.health<=0) continue;
    const float d=propDistance2(p.x,p.z,prop.x,prop.z);
    if(d<=9.f) p.events|=kEventBossPropLanding; // felt by everyone nearby, hit or not
    if(p.evading || p.reviveProtectionTicks>0 || d>kBossLandingRadius*kBossLandingRadius) continue;
    int damage=kBossLandingDamage*a.damageScaleFor(i)/100;
    if(p.guarding) { damage/=2; p.events|=kEventGuardBlock; }
    p.health=std::max(0,p.health-damage); p.events|=32; a.cancelActions(i);
   }
   // Where it lands depends on the phase: in the scorched Market it lands burning
   // (a new blocker); in Poltriumph's wreckage it lands as debris to grab back.
   prop.state=phase==2?PropState::Burning:phase==3?PropState::Idle:PropState::Broken;
   if(phase==3) prop.kind=PropKind::Debris;
   if(phase==2) prop.kind=PropKind::Awning;
   prop.timer=0; props.bossProp=-1; props.bossPropCooldown=kBossPropCooldown[static_cast<std::size_t>(phase)];
  }
 }
 // Burning stalls: solid, and they burn whoever leans on them.
 for(const auto& prop:props.props) if(prop.state==PropState::Burning) {
  for(int i=0;i<12;++i) {
   auto& p=a.players[static_cast<std::size_t>(i)];
   if(!p.connected || p.health<=0) continue;
   float dx=p.x-prop.x,dz=p.z-prop.z,d2=dx*dx+dz*dz;
   if(!p.evading && d2<kBurningRadius*kBurningRadius) {
    const float d=std::sqrt(d2); if(d<1e-4f) { dx=1; dz=0; } else { dx/=d; dz/=d; }
    p.x=std::clamp(prop.x+dx*kBurningRadius,-hw,hw); p.z=std::clamp(prop.z+dz*kBurningRadius,-4.5f,5.f);
    d2=kBurningRadius*kBurningRadius;
   }
   if(!p.evading && p.reviveProtectionTicks==0 && d2<kBurningContact*kBurningContact && a.hazardCooldown[i]<=0) {
    p.health=std::max(0,p.health-kBurningDamage); p.events|=32; a.hazardCooldown[i]=30;
   }
  }
 }
}
}

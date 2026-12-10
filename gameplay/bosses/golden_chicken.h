#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "../market_space.h"
#include "zone_shape.h" // Phase 2b: shared danger-zone shapes for visibleZones()
namespace ramen {
// Nightmare difficulty overhaul (2026-11-07). The Golden Chicken is now an
// extraordinarily difficult but mechanically fair opening boss. Design rules:
// every attack has a readable telegraph and valid counterplay; no hidden
// invulnerability; no mandatory damage; difficulty comes from speed, combos,
// target memory and phase mechanics, not from inflated health pools.
// All behaviour is deterministic on the fixed LCG seed, so host tests can
// replay exact encounters. New enum values are APPENDED (never reordered) so
// existing RTARENA saves keep their meaning; new state is saved under RTARENA 3.
struct CombatantView { float x{},z{}; bool active{}; bool evading{}; int health{100}; };
enum class BossState { Approach,Telegraph,Execute,Recovery,Defeated,Flight,Transition };
enum class BossAttack { Cluck,Fire,Electric,Dive,Teleport,Scream,BurntEgg,Peck,Grab,Charge,
  Orbit,Thunderclap,Scramble,RoyalPeck,Feint,FloorFrenzy,SpiralPeck,TerribleGeometry,PinballPeck,BlackHole,EmberRing,TripleVolley,
  ScorchedEarth,EchoCluck,PhoenixDive,AshVolley,TriplePeck,VenomFrenzy,
  WingSweep,ArenaCluck }; // 28-29 appended for the hardened opening fight (Boss 2026-12-08)
struct BossTelemetry {
 long attacksInitiated{},attacksHit{},damageDealt{},eggsBlocked{},dodgesSeen{};
 long transitions{},rebounds{},wallStuns{},selfStuns{},combos{},chains{};
 long phaseTicks[4]{};
};
struct GoldenChicken {
 struct VolleyEgg { float x{},z{},previousX{},previousZ{},vx{},vz{}; int life{}; bool active{}; };
 std::array<VolleyEgg,3> volley{};
 struct Fireball { float x{},z{},previousX{},previousZ{},vx{},vz{}; int target{},age{},turns{},life{}; bool active{}; };
 std::array<Fireball,3> fireballs{};
 unsigned volleyTargets{};
 unsigned volleyRotation{}; // transient: rotation offset for >3 volley picks (Phase G G4); NOT serialized, resets on restore
 int fireTarget(const std::array<CombatantView,12>& players) {
  int weights[12]{},total=0;
  for(int i=0;i<12;i++) if(players[i].active && players[i].health>0) {
   weights[i]=std::max(1,static_cast<int>(100.f/(1.f+std::sqrt(distance2(x,z,players[i].x,players[i].z))))); total+=weights[i];
  }
  if(total==0) return -1;
  unsigned roll=(random()>>8)%static_cast<unsigned>(total);
  for(int i=0;i<12;i++) { if(roll<static_cast<unsigned>(weights[i])) return i; roll-=static_cast<unsigned>(weights[i]); }
  return -1;
 }
 void launchFireball(const std::array<CombatantView,12>& players,float spread=0) {
  int slot=-1; for(int i=0;i<3;i++) if(!fireballs[i].active) { slot=i; break; }
  if(slot<0) return;
  int chosen=fireTarget(players); if(chosen<0) return;
  float dx=players[chosen].x-x,dz=players[chosen].z-z,d=std::sqrt(dx*dx+dz*dz);
  if(d<.001f) { dx=0; dz=1; d=1; }
  const float angle=std::atan2(dz,dx)+spread;
  fireballs[slot]={x,z,x,z,std::cos(angle)*.12f,std::sin(angle)*.12f,chosen,0,0,120,true};
 }
 void stepFireballs(const std::array<CombatantView,12>& players) {
  for(auto& f:fireballs) if(f.active) {
   f.previousX=f.x; f.previousZ=f.z; ++f.age;
   // Exactly two steering opportunities. A lost target is never replaced.
   if((f.age==20 || f.age==40) && f.turns<2) {
    ++f.turns; const auto& p=players[f.target];
    if(p.active && p.health>0) {
     float current=std::atan2(f.vz,f.vx),desired=std::atan2(p.z-f.z,p.x-f.x);
     float delta=std::atan2(std::sin(desired-current),std::cos(desired-current));
     float angle=current+std::clamp(delta,-.9f,.9f);
     f.vx=std::cos(angle)*.12f; f.vz=std::sin(angle)*.12f;
    }
   }
   f.x+=f.vx; f.z+=f.vz;
   if(--f.life<=0 || std::abs(f.x)>kMarketProjectileHalfWidth || std::abs(f.z)>6.f) f.active=false;
  }
 }
 void clearVolley() { volley={}; volleyTargets=0; }
 BossState state{BossState::Flight}; BossAttack attack{BossAttack::Cluck};
 float x{},z{-2},directionX{},directionZ{1},markX{},markZ{},height{};
 float flightX{3},flightZ{-1};
 float orbX{},orbZ{},orbVX{},orbVZ{},orbPreviousX{},orbPreviousZ{};
 bool orbActive{},impact{}; bool ringImpact{};
 bool blackHoleActive{}; float blackHoleX{},blackHoleZ{};
 // Black hole (Phase 2): a small gravity well. Radius 3.0; pull 0.05/tick
 // (3.0 units/sec at 60Hz). Walk speed is 4.0/sec, a dodge is 10/sec for
 // 0.18s, so walking alone only slowly escapes and dodging twice clears it.
 static constexpr float kBlackHoleRadius{3.f},kBlackHolePull{0.05f},kBlackHoleTicks{180.f};
 // ---- Hardened opening fight (Boss 2026-12-08) ----------------------
 // "The first boss fight is too easy, the companions help out too much."
 // Three party-wide pressure attacks, live only while pressureAttacks is
 // set. The Arena copies Arena::chickenPressureEnabled into it every
 // tick; Session turns that on for the live main arena (the opening
 // Golden Chicken fight) next to combatJuiceEnabled. Direct-Arena
 // fixtures, the host bench and the regional rematch (its own
 // GoldenChicken inside RegionalBossEncounter) leave it false, so
 // their behavior and HOST_BENCH_CHECKSUM are unchanged by construction.
 // All of this state is TRANSIENT: nothing below is serialized (RTARENA
 // stays v7, same 43 records). A restore mid-attack drops the knockback
 // and suck-back (the player is simply released), never strands anyone.
 bool pressureAttacks{};
 // Phase 1 Wing Sweep: the chicken strides in on its target (0.09/tick,
 // stopping 2.0 away) and turns the wing with it through the windup, then
 // stands and locks for the last kWingLockTicks (the drawn wedge moves
 // with it, so the picture is always the hit), then
 // strikes the front wedge (reach 3.6, about 78 degrees each side) on
 // Execute tick 1 and flings whoever it hits; a shock ring then
 // spreads from the boss at 0.25/tick to radius 6 and hits anyone in its
 // 0.6-wide band once. From Execute tick 20 to 60 the extended wing
 // sucks the struck players back toward its tip at 0.2/tick (12 u/s,
 // well over the 4.0 u/s walk): walking alone cannot escape, a dodge
 // breaks the hold outright. A player dragged all the way in is clamped
 // (one more hit) and released.
 static constexpr float kWingReach{3.6f},kWingTip{1.2f},kWingShockSpeed{.25f},kWingShockBand{.6f},kWingShockMax{6.f},kWingFlingSpeed{.36f},kWingFlingDecay{.9f},kWingSuckPull{.2f},kWingClampRadius{1.f},kWingBounceKeep{.7f},kWingWedgeCos{.2f},kWingStride{.09f},kWingCloseIn{2.f};
 static constexpr int kWingStrikeDamage{24},kWingShockDamage{16},kWingClampDamage{16},kWingFlingTicks{18},kWingSuckStart{20},kWingSuckEnd{60},kWingLockTicks{15};
 unsigned wingCaughtMask{}; // struck players the wing may still suck back
 unsigned wingShockMask{};  // players the shock ring already hit this attack
 float wingTipX() const { return x+directionX*kWingTip; }
 float wingTipZ() const { return z+directionZ*kWingTip; }
 bool wingStrikes(float px,float pz) const { // front wedge, reach 3.6
  if(state!=BossState::Execute || attack!=BossAttack::WingSweep || elapsed!=1) return false;
  const float dx=px-x,dz=pz-z,d2=dx*dx+dz*dz;
  // The Wedge zone rule exactly (apex exclusion 0.5, cos half-angle 0.2,
  // about 78 degrees each side): the drawn wedge is the hit.
  return d2>.25f && d2<=kWingReach*kWingReach && dx*directionX+dz*directionZ>=kWingWedgeCos*std::sqrt(d2);
 }
 float wingShockRadius() const { return std::min(kWingShockMax,kWingShockSpeed*static_cast<float>(elapsed)); }
 bool wingShockActive() const { return state==BossState::Execute && attack==BossAttack::WingSweep && elapsed>=1 && kWingShockSpeed*static_cast<float>(elapsed)<=kWingShockMax+kWingShockBand; }
 bool wingShockHits(float px,float pz) const {
  if(!wingShockActive()) return false;
  const float r=wingShockRadius(),d=std::sqrt(distance2(px,pz,x,z)); return d<=r && d>=r-kWingShockBand;
 }
 bool wingSuckActive() const { return state==BossState::Execute && attack==BossAttack::WingSweep && elapsed>=kWingSuckStart && elapsed<=kWingSuckEnd; }
 // Phase 2 Black Hole, hardened: radius 6 (most of the arena) and a pull
 // that grows toward the core, 0.03/tick (1.8 u/s) at the rim to 0.08/tick
 // (4.8 u/s) at the center. A 4.0 u/s walk escapes anywhere outside
 // d=1.6; inside that a dodge (10 u/s, net of the pull) gets the player
 // out. That same d<=1.6 core (the boss body blocks the inner 1.12)
 // crushes for 6 every 45 ticks (on top of the Phase 2 flame aura there).
 static constexpr float kHardBlackHoleRadius{6.f},kHardPullRim{.03f},kHardPullCore{.08f},kBlackHoleCoreRadius{1.6f};
 static constexpr int kBlackHoleCoreDamage{6},kBlackHoleCoreInterval{45};
 float blackHoleRadius() const { return pressureAttacks?kHardBlackHoleRadius:kBlackHoleRadius; }
 float blackHolePullAt(float d) const {
  if(!pressureAttacks) return kBlackHolePull;
  const float t=std::clamp(1.f-d/kHardBlackHoleRadius,0.f,1.f); return kHardPullRim+(kHardPullCore-kHardPullRim)*t;
 }
 // Phase 3 Arena Cluck: every kArenaCluckInterval idle-or-approach ticks
 // the next attack is forced to a loud cluck (no RNG drawn). A 50-tick
 // windup, then the boom on Execute tick 1 shakes the whole arena: every
 // connected player who is not mid-dodge takes 14 and staggers 30 ticks
 // (stun immunity respected). Dodging through the boom avoids all of it.
 static constexpr int kArenaCluckInterval{240},kArenaCluckDamage{14},kArenaCluckStagger{30},kArenaCluckShakeTicks{40};
 static constexpr float kArenaCluckShake{.5f};
 int arenaCluckCountdown{kArenaCluckInterval};
 bool arenaCluckDone{};  // the boom already resolved this attack (a held boss can sit on Execute tick 1 twice)
 bool pressureCallout{}; // a hardened attack just began its windup: Session shows its callout once and clears this
 bool arenaCluckBoom() const { return state==BossState::Execute && attack==BossAttack::ArenaCluck && elapsed==1; }
 int timer{60},elapsed{},target{},orbLife{},phase{1}; unsigned hitMask{},ringDodgeMask{}; bool selfStunned{},ordinary{};
 std::uint32_t seed{0x52414d45u};
 // Phase transitions (explicit state, not an instant swap).
 int transitionTo{0};
 // TRANSIENT: the boss height when beginTransition ran. The cutscene
 // fall beat renders the fall from this height; beginTransition zeroes
 // the live height, so without the stash the fall would have nothing to
 // fall from whenever the Arena began the transition before the Session
 // saw zero HP (the common egg-kill case). Never serialized: the
 // checkpoint height must stay in [0, 2.2] and this is presentation
 // state, like the cutscene runner itself. Cleared when the transition
 // completes or the boss is defeated; read only while Transition.
 float transitionStartHeight{0.f};
 // Poltriumph ricochet movement.
 float velX{},velZ{}; int rebounds{},wallCooldown{};
 // Combat intelligence: target memory, combo state, observed player behaviour.
 int lastTarget{-1},targetStreak{},comboCooldown{},chainCount{},telegraphBonus{};
 int timesTargeted[12]{},closeTicks[12]{};
 bool dodgedLast[12]{};
 BossAttack comboNext{BossAttack::Cluck}; bool comboPending{};
 BossAttack lastAttack{BossAttack::Cluck};
 bool enraged{},screamSecond{};
 // Golden Egg Orbit (Phase I): four orbiting blockers.
 float orbitAngle[4]{}; int orbitTimer{};
 // Divine Scramble (Phase I): four marked impact zones.
 float mark2X[12]{},mark2Z[12]{}; int markCount{};
 // Ashen hazards (Phase II BurntEgg): expiring flame zones.
 float hazardX[4]{},hazardZ[4]{}; int hazardTimer[4]{}; bool hazardActive[4]{}; bool hazardPoison[4]{}; bool hazardFresh[4]{};
 bool poisonPoolPlanted{}; // one poison pool per peck attack, Phase 3 only
 // False Phoenix (Phase II): two silhouette feints.
 float feintX[2]{},feintZ[2]{};
 // Floor Frenzy / Spiral Peck / Terrible Geometry / Pinball Peck (Phase III).
 float frenzyX{},frenzyZ{}; int frenzyIndex{};
 float spiralCX{},spiralCZ{},spiralAngle{},spiralPX{},spiralPZ{};
 bool pinballArmed{}; int pinballRebounds{};
 BossTelemetry telemetry{};
 // Regional-encounter concept members (Susano M9): the final rematch runs
 // the Golden Chicken inside RegionalBossEncounter, so it exposes the same
 // interface as the regional bosses. The rematch has no vent or suction
 // mechanic; damageDealt is the wrapper's damage tally (telemetry's copy
 // is the Arena-side counter and stays unused).
 long damageDealt{};
 bool ventPanelAt(float,float) { return false; }
 bool suctionActive() const { return false; }
 // Egg hooks (PIG-01): this boss takes no egg modifiers and
 // ignores egg hits; only the Chashu Emperor uses them.
 int eggDamageTaken(int d,bool) const { return d; }
 void onEggHit(bool) {}
 // Palate Trial (PIG-03): only the Truffle Tyrant presents trial plates.
 bool tryPlateHit(float,float,float) { return false; }
 float suctionX{}, suctionZ{};
 // Phase sync for the rematch: the regional wrapper holds one HP pool, so
 // phase changes fire at HP thresholds (2/3 -> Phoenix Flower, 1/3 ->
 // Poltriumph), mirroring the Arena's per-phase targetHealth resets. The
 // phase-2 threshold is checked first so one massive hit cannot skip
 // Phoenix Flower. Never transitions while already transitioning or
 // defeated; enraged follows the Arena rule (HP at or below a quarter).
 void syncPhaseToHealth(int health,int maxHealth) {
  if(state==BossState::Defeated || state==BossState::Transition) return;
  if(maxHealth<=0) return; // boss depth 6: corrupt pool, 2*maxHealth overflowed
  enraged=health<=maxHealth/4;
  if(phase<2 && health<=2LL*maxHealth/3) beginTransition(2);
  else if(phase<3 && health<=maxHealth/3) beginTransition(3);
 }
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 static constexpr float kMinX{-kMarketBossHalfWidth},kMaxX{kMarketBossHalfWidth},kMinZ{-4.f},kMaxZ{4.5f};
 static constexpr float kMarkMinX{-kMarketMarkHalfWidth},kMarkMaxX{kMarketMarkHalfWidth};
 static constexpr float kElectricStep=.4f,kBurntStep=.36f;
 // Per-phase tuning. Approach speed: P1 1.5x, P2 2x, P3 2.5x the old 0.03.
 static float approachSpeed(int ph) { return ph==1?0.085f:ph==2?0.10f:0.085f; }
 static int approachTicks(int ph) { return ph==1?18:ph==2?18:16; }
 static int recoveryTicks(int ph) { return ph==1?18:16; } // Short, guaranteed punish windows; no invulnerability.
 static int telegraphTicks(BossAttack a) {
  switch(a) {
   case BossAttack::Dive: return 51;
   case BossAttack::Teleport: return 51;
   case BossAttack::Scream: return 38;
   case BossAttack::Peck: return 21;
   case BossAttack::Grab: return 26;
   case BossAttack::Charge: return 30;
   case BossAttack::RoyalPeck: return 38;
   case BossAttack::FloorFrenzy: return 38;
   case BossAttack::SpiralPeck: return 38;
   case BossAttack::PinballPeck: return 38;
   case BossAttack::TerribleGeometry: return 26;
   case BossAttack::ScorchedEarth: return 38;
   case BossAttack::PhoenixDive: return 51;
   case BossAttack::TriplePeck: return 21;
   case BossAttack::VenomFrenzy: return 38;
   case BossAttack::BlackHole: return 45;
   case BossAttack::WingSweep: return 40;
   case BossAttack::ArenaCluck: return 50;
   default: return 46; // Cluck/Fire/Electric/BurntEgg/Orbit/Thunderclap/Scramble/Feint/EmberRing/TripleVolley/EchoCluck/AshVolley
  }
 }
 static int executeTicks(BossAttack a) {
  switch(a) {
   case BossAttack::Electric: return 60;
   case BossAttack::BurntEgg: return 60;
   case BossAttack::TripleVolley: return 60; // the fan eggs live 60 ticks, like the Electric/BurntEgg volleys
   case BossAttack::AshVolley: return 60; // same fixed fan as TripleVolley, burnt-egg flavor
   case BossAttack::Charge: return 60;
   case BossAttack::Orbit: return 120; // shorter DPS blackout: the orbiters block eggs for 2s, not 3s
   case BossAttack::Thunderclap: return 45;
   case BossAttack::EchoCluck: return 45; // delayed second pulse at elapsed 30, like Thunderclap
   case BossAttack::Scream: return 31; // Enraged second pulse at tick 30 must be reachable.
   case BossAttack::Scramble: return 45;
   case BossAttack::FloorFrenzy: return 60;
   case BossAttack::VenomFrenzy: return 60; // four sequential zones, like FloorFrenzy
   case BossAttack::SpiralPeck: return 90;
   case BossAttack::TerribleGeometry: return 150;
   case BossAttack::PinballPeck: return 90;
   case BossAttack::BlackHole: return 180; // the well pulls for 3s
   case BossAttack::WingSweep: return 62; // strike, shock ring, then the suck-back window (20-60); combos into Royal Peck
   case BossAttack::ArenaCluck: return 30; // the boom lands on tick 1; the rest is the shake
   case BossAttack::EmberRing: return 30; // the ring plants at Execute entry; the hazards persist 180 ticks
   case BossAttack::Fire: case BossAttack::Dive: case BossAttack::PhoenixDive: return 30;
   case BossAttack::ScorchedEarth: return 30;
   case BossAttack::TriplePeck: return 30;
   default: return 1; // Cluck/Scream/Teleport/Peck/Grab/RoyalPeck/Feint
  }
 }
 // Phase II (Phoenix Flower): grounded, black-flame teleport replaces flight.
 void enterPhoenix() { clearVolley(); fireballs={}; phase=2; state=BossState::Approach; timer=approachTicks(2); height=0; orbActive=false; impact=false; ringImpact=false; blackHoleActive=false; clearHazards(); hitMask=0; }
 // Phase III (Poltriumph): green, erratic, no elemental attacks; peck/grab/charge only.
 void enterPoltriumph() { clearVolley(); fireballs={}; phase=3; state=BossState::Approach; timer=approachTicks(3); height=0; orbActive=false; impact=false; ringImpact=false; blackHoleActive=false; clearHazards(); hitMask=0; }
 // Begin an explicit phase transition: 90 ticks of visible transformation with
 // a telegraphed ring hazard at the end. The boss stays damageable throughout;
 // there is no invulnerability window, hidden or otherwise.
 void beginTransition(int toPhase) {
  transitionStartHeight=height; // stash BEFORE the zeroing below: the cutscene fall beat renders from here
  clearVolley();
  fireballs={}; blackHoleActive=false; clearHazards();
  transitionTo=toPhase; phase=toPhase; state=BossState::Transition; timer=90;
  height=0; orbActive=false; impact=false; ringImpact=false; hitMask=0;
  ++telemetry.transitions;
 }
 void completeTransition() {
  if(transitionTo==2) enterPhoenix();
  else if(transitionTo==3) enterPoltriumph();
  transitionTo=0; transitionStartHeight=0.f;
 }
 bool stuns() const { if(state==BossState::Transition || ringImpact) return false; return attack==BossAttack::Scream; }
 bool poisons() const { if(phase==3 && (state==BossState::Execute || ringImpact)) return true; if(state==BossState::Transition || ringImpact) return false; return attack==BossAttack::Peck || attack==BossAttack::RoyalPeck || attack==BossAttack::SpiralPeck || attack==BossAttack::PinballPeck || attack==BossAttack::TerribleGeometry || attack==BossAttack::VenomFrenzy; }
 bool grabs() const { if(state==BossState::Transition || ringImpact) return false; return attack==BossAttack::Grab; }
 void defeat() { fireballs={}; clearVolley(); if(phase==3) ordinary=true; selfStunned=false; state=BossState::Defeated; orbActive=false; impact=false; ringImpact=false; blackHoleActive=false; ringDodgeMask=0; height=0; transitionStartHeight=0.f; clearHazards(); }
 // Phase 3 poison pool (Pixel feedback): a peck that lands leaves a toxic pool.
 void placePoisonPool(float px,float pz) {
  int slot=-1;
  for(int h=0;h<4;++h) if(!hazardActive[h]) { slot=h; break; }
  if(slot<0) { slot=0; for(int h=1;h<4;++h) if(hazardTimer[h]<hazardTimer[slot]) slot=h; }
  hazardActive[slot]=true; hazardPoison[slot]=true; hazardFresh[slot]=true; hazardTimer[slot]=180;
  hazardX[slot]=std::clamp(px,kMinX,kMaxX); hazardZ[slot]=std::clamp(pz,kMinZ,kMaxZ);
 }
 void clearHazards() { for(int h=0;h<4;++h) { hazardActive[h]=false; hazardPoison[h]=false; hazardFresh[h]=false; hazardTimer[h]=0; } }
 static float flameX(int f,std::uint64_t ticks) {return std::cos(float(f)*1.047f+float(ticks%60)*.105f)*.95f;}
 static float flameZ(int f,std::uint64_t ticks) {return std::sin(float(f)*1.047f+float(ticks%60)*.105f)*.85f;}
 bool flameContact(float px,float pz,std::uint64_t ticks) const {
  if(phase!=2 || ringImpact || state==BossState::Transition || state==BossState::Defeated || height>.5f)return false;
  for(int f=0;f<6;f++)if(distance2(px,pz,x+flameX(f,ticks),z+flameZ(f,ticks))<=.25f)return true;
  return false;
 }
 bool danger(float px,float pz) const {
  if(ringImpact) return distance2(px,pz,x,z)<=9; // transition ring, radius 3.0
  if(state!=BossState::Execute) return false;
  if(attack==BossAttack::WingSweep || attack==BossAttack::ArenaCluck) return false; // multi-hit: resolved by stepChickenPressure (arena.h), not the one-hit loop
  if(attack==BossAttack::Cluck) return impact && distance2(px,pz,x,z)<=9;
  if(attack==BossAttack::Thunderclap) return impact && distance2(px,pz,x,z)<=(elapsed>=30?20.25f:9.f);
  if(attack==BossAttack::EchoCluck) return impact && distance2(px,pz,x,z)<=(elapsed>=30?20.25f:9.f);
  if(attack==BossAttack::Dive || attack==BossAttack::Teleport || attack==BossAttack::PhoenixDive) return impact && distance2(px,pz,markX,markZ)<=2.56f;
  if(attack==BossAttack::Scream) return impact && distance2(px,pz,x,z)<=16;
  if(attack==BossAttack::Peck) return impact && distance2(px,pz,x+directionX,z+directionZ)<=1.44f;
  if(attack==BossAttack::TriplePeck) return impact && distance2(px,pz,x+directionX,z+directionZ)<=1.44f;
  if(attack==BossAttack::RoyalPeck) return impact && distance2(px,pz,x+directionX*1.4f,z+directionZ*1.4f)<=3.24f;
  if(attack==BossAttack::Grab) return impact && distance2(px,pz,x+directionX,z+directionZ)<=2.25f;
  if(attack==BossAttack::Charge || attack==BossAttack::TerribleGeometry) return impact && distance2(px,pz,x,z)<=.81f;
  if(attack==BossAttack::PinballPeck) return impact && (pinballArmed?distance2(px,pz,x+directionX,z+directionZ)<=1.44f:distance2(px,pz,x,z)<=.81f);
  if(attack==BossAttack::Scramble) {
   if(!impact) return false;
   for(int i=0;i<markCount;++i) if(distance2(px,pz,mark2X[i],mark2Z[i])<=1.44f) return true;
   return false;
  }
  if(attack==BossAttack::FloorFrenzy) return impact && distance2(px,pz,frenzyX,frenzyZ)<=1.f;
  if(attack==BossAttack::VenomFrenzy) return impact && distance2(px,pz,frenzyX,frenzyZ)<=1.f;
  if(attack==BossAttack::SpiralPeck) return impact && distance2(px,pz,spiralPX,spiralPZ)<=1.f;
  if(attack==BossAttack::Fire) {
   float dx=px-x,dz=pz-z,d2=dx*dx+dz*dz,dot=dx*directionX+dz*directionZ;
   return d2<=25 && dot>=0 && dot*dot>=.68f*d2;
  }
  for(const auto& egg:volley) if(egg.active) {
   const float vx=egg.x-egg.previousX,vz=egg.z-egg.previousZ,den=vx*vx+vz*vz;
   const float t=den>0?std::clamp(((px-egg.previousX)*vx+(pz-egg.previousZ)*vz)/den,0.f,1.f):0;
   if(distance2(px,pz,egg.previousX+vx*t,egg.previousZ+vz*t)<=.36f) return true;
  }
  if(!orbActive) return false;
  float dx=orbX-orbPreviousX,dz=orbZ-orbPreviousZ,den=dx*dx+dz*dz;
  float t=den>0?std::clamp(((px-orbPreviousX)*dx+(pz-orbPreviousZ)*dz)/den,0.f,1.f):0;
  return distance2(px,pz,orbPreviousX+dx*t,orbPreviousZ+dz*t)<=.36f;
 }
 // Phase 2b: the renderer draws exactly these zones, so the picture is the
 // damage. Only attacks with floor geometry in danger() draw zones.
 // Electric/BurntEgg/Orbit/TripleVolley damage via projectiles, which are
 // visible objects themselves; BlackHole is suction with no floor damage;
 // Feint deals no damage; EmberRing has no floor danger in danger().
 VisibleZones visibleZones() const {
  VisibleZones out;
  if(ringImpact) { out.add({ZoneKind::Circle,false,x,z,3.f}); return out; }
  if(state!=BossState::Telegraph && state!=BossState::Execute) return out;
  switch(attack) {
   case BossAttack::Cluck: out.add({ZoneKind::Circle,false,x,z,3.f}); break;
   case BossAttack::Thunderclap: out.add({ZoneKind::Circle,false,x,z,elapsed>=30?4.5f:3.f}); break;
   case BossAttack::EchoCluck: out.add({ZoneKind::Circle,false,x,z,elapsed>=30?4.5f:3.f}); break;
   case BossAttack::Dive: case BossAttack::Teleport: case BossAttack::PhoenixDive: out.add({ZoneKind::Circle,false,markX,markZ,1.6f}); break;
   case BossAttack::Scream: out.add({ZoneKind::Circle,false,x,z,4.f}); break;
   case BossAttack::Peck: out.add({ZoneKind::Circle,false,x+directionX,z+directionZ,1.2f}); break;
   case BossAttack::TriplePeck: out.add({ZoneKind::Circle,false,x+directionX,z+directionZ,1.2f}); break;
   case BossAttack::RoyalPeck: out.add({ZoneKind::Circle,false,x+directionX*1.4f,z+directionZ*1.4f,1.8f}); break;
   case BossAttack::Grab: out.add({ZoneKind::Circle,false,x+directionX,z+directionZ,1.5f}); break;
   case BossAttack::Charge: case BossAttack::TerribleGeometry: out.add({ZoneKind::Circle,false,x,z,.9f}); break;
   case BossAttack::PinballPeck: if(pinballArmed) out.add({ZoneKind::Circle,false,x+directionX,z+directionZ,1.2f}); else out.add({ZoneKind::Circle,false,x,z,.9f}); break;
   case BossAttack::Scramble: for(int i=0;i<markCount;i++) out.add({ZoneKind::Circle,false,mark2X[i],mark2Z[i],1.2f}); break;
   case BossAttack::FloorFrenzy: out.add({ZoneKind::Circle,false,frenzyX,frenzyZ,1.f}); break;
   case BossAttack::VenomFrenzy: out.add({ZoneKind::Circle,false,frenzyX,frenzyZ,1.f}); break;
   case BossAttack::SpiralPeck: out.add({ZoneKind::Circle,false,spiralPX,spiralPZ,1.f}); break;
   case BossAttack::Fire: out.add({ZoneKind::Cone,false,x,z,5.f,directionX,directionZ,.68f}); break;
   case BossAttack::WingSweep: // the wing's front half-circle, then the spreading shock ring (drawn at its outer edge)
    if(state==BossState::Telegraph || elapsed<=1) out.add({ZoneKind::Wedge,false,x,z,kWingReach,directionX,directionZ,kWingWedgeCos});
    if(state==BossState::Execute && wingShockActive()) out.add({ZoneKind::Circle,false,x,z,wingShockRadius()});
    break;
   case BossAttack::ArenaCluck: out.add({ZoneKind::Circle,false,x,z,24.f}); break; // the boom reaches the whole arena (|x|<=11, |z|<=6 from anywhere): only a dodge avoids it
   default: break;
  }
  return out;
 }
 int damage() const {
  if(ringImpact) return 30;
  switch(attack) {
   case BossAttack::Cluck: return 41;
   case BossAttack::Thunderclap: return elapsed>=30?19:34;
   case BossAttack::EchoCluck: return elapsed>=30?19:34; // Thunderclap numbers, delayed second pulse
   case BossAttack::Fire: return 30;
   case BossAttack::Dive: return 48;
   case BossAttack::PhoenixDive: return 48; // Dive tier, still the fight ceiling
   case BossAttack::Electric: return 26;
   case BossAttack::Teleport: return 36;
   case BossAttack::Scream: return 24;
   case BossAttack::BurntEgg: return 22;
   case BossAttack::Peck: return 18;
   case BossAttack::RoyalPeck: return 26;
   case BossAttack::Grab: return 24;
   case BossAttack::Charge: return 30;
   case BossAttack::Scramble: return 19;
   case BossAttack::FloorFrenzy: return 12;
   case BossAttack::SpiralPeck: return 14;
   case BossAttack::TerribleGeometry: return 14;
   case BossAttack::PinballPeck: return pinballArmed?26:14;
   case BossAttack::BlackHole: return 0; // pull-only, no damage
   case BossAttack::EmberRing: return 0; // hazard standing damage only, via the hazard loop
   case BossAttack::TripleVolley: return 22; // per egg, BurntEgg tier; volley hits resolve through danger() plus damage()
   case BossAttack::AshVolley: return 22; // per egg, same fan as TripleVolley
   case BossAttack::ScorchedEarth: return 0; // hazard standing damage only, via the hazard loop
   case BossAttack::TriplePeck: return 18; // per hit, Peck tier
   case BossAttack::VenomFrenzy: return 12; // per zone, plus poison
   case BossAttack::WingSweep: return kWingStrikeDamage; // the strike; the ring and the clamp have their own numbers
   case BossAttack::ArenaCluck: return kArenaCluckDamage;
   default: return 0; // Orbit/Feint deal no damage
  }
 }
 // Orbit blockers: fixed positions around the boss; player eggs hitting one are destroyed.
 bool orbitBlocks(float ex,float ez) const {
  if(!orbActive || attack!=BossAttack::Orbit) return false;
  for(int i=0;i<4;++i) {
   float ox=x+std::cos(orbitAngle[i])*1.2f,oz=z+std::sin(orbitAngle[i])*1.2f;
   if(distance2(ex,ez,ox,oz)<=.16f) return true;
  }
  return false;
 }
 void step(const std::array<CombatantView,12>& players);
 int selectTarget(const std::array<CombatantView,12>& players, const std::array<int,12>& alive, int count);
 BossAttack selectAttack(const std::array<CombatantView,12>& players, const std::array<int,12>& alive, int count, int tgt);
 void startTelegraph(BossAttack a, const std::array<CombatantView,12>& players, int tgt);
 void maybeArmCombo();
 void enterRecovery();
 void ricochetMove(float speed, float steerX, float steerZ);
};
inline int GoldenChicken::selectTarget(const std::array<CombatantView,12>& players, const std::array<int,12>& alive, int count) {
 // Nearest player, with rotation: never target the same player three attacks
 // in a row while alternatives exist, and spread attention across the party.
 int best = alive[0]; float bestScore = 1e9f;
 for(int k = 0; k < count; ++k) {
  int i = alive[k];
  float d = std::sqrt(distance2(x, z, players[i].x, players[i].z));
  float score = d + static_cast<float>(timesTargeted[i]) * .5f - static_cast<float>(100 - players[i].health) * .01f;
  if(i == lastTarget && targetStreak >= 2) score += 1000.f;
  if(score < bestScore) { bestScore = score; best = i; }
 }
 if(best == lastTarget) targetStreak = std::min(1000, targetStreak + 1); else { lastTarget = best; targetStreak = 1; }
 timesTargeted[best] = std::min(10000, timesTargeted[best] + 1);
 return best;
}
inline BossAttack GoldenChicken::selectAttack(const std::array<CombatantView,12>& players, const std::array<int,12>& alive, int count, int tgt) {
 // Weighted, contextual selection. Never uniform random, never a repeat of the
 // immediately previous attack, never an attack the context forbids.
 struct Choice { BossAttack attack; int weight; };
 Choice pool[12]; int n = 0;
 auto add = [&](BossAttack a, int w) { if(w > 0 && n < 12) pool[n++] = {a, w}; };
 float td = std::sqrt(distance2(x, z, players[tgt].x, players[tgt].z));
 bool far = td > 6.f, near = td < 3.f;
 if(phase == 1) {
  add(BossAttack::Cluck, near ? 5 : 3);
  add(BossAttack::Fire, far ? 5 : 3);
  add(BossAttack::Electric, far ? 5 : 3);
  add(BossAttack::Dive, far ? 5 : 3);
  add(BossAttack::Orbit, 2);
  add(BossAttack::Thunderclap, near ? 3 : 2);
  add(BossAttack::Scramble, count>1?8:far?3:2); // Spread pressure across a party, not just its nearest player.
  add(BossAttack::RoyalPeck, closeTicks[tgt] >= 120 ? 3 : 0);
  add(BossAttack::TripleVolley, 3);
  add(BossAttack::ScorchedEarth, 1);
  add(BossAttack::WingSweep, pressureAttacks ? (near ? 6 : 4) : 0); // hardened opening fight only; 0 adds nothing, so the unhardened pool and its RNG draws are unchanged
  add(BossAttack::EchoCluck, 3); // Phase 1 pool is now exactly full at 11 entries when RoyalPeck is available (grown from 9 for Scorched Earth + Echo Cluck, Boss 2026-11-19).
 } else if(phase == 2) {
  add(BossAttack::Fire, far ? 5 : 3);
  add(BossAttack::Teleport, far ? 5 : 3);
  add(BossAttack::Scream, near ? 5 : 3);
  add(BossAttack::BurntEgg, far ? 5 : 3);
  add(BossAttack::BlackHole, 3);
  add(BossAttack::Feint, 2);
  add(BossAttack::EmberRing, 3);
  add(BossAttack::PhoenixDive, 3);
  add(BossAttack::AshVolley, 3);
 } else {
  add(BossAttack::Peck, near ? 5 : 3);
  add(BossAttack::Grab, near ? 3 : 2);
  add(BossAttack::Charge, 3);
  add(BossAttack::PinballPeck, 2);
  add(BossAttack::FloorFrenzy, count>1?7:near?3:2);
  add(BossAttack::SpiralPeck, near ? 3 : 2);
  add(BossAttack::TerribleGeometry, enraged ? 4 : 1);
  add(BossAttack::TriplePeck, 3);
  add(BossAttack::VenomFrenzy, count>1?7:near?3:2);
 }
 (void)alive; (void)count;
 int total = 0; for(int i = 0; i < n; ++i) total += pool[i].weight;
 if(total <= 0) return BossAttack::Cluck;
 unsigned roll = random() % static_cast<unsigned>(total);
 BossAttack chosen = pool[0].attack;
 for(int i = 0; i < n; ++i) { if(roll < static_cast<unsigned>(pool[i].weight)) { chosen = pool[i].attack; break; } roll -= static_cast<unsigned>(pool[i].weight); }
 // No immediate repeat: step to the next attack in the pool.
 if(chosen == lastAttack && n > 1) {
  for(int i = 0; i < n; ++i) if(pool[i].attack == chosen) { chosen = pool[(i + 1) % n].attack; break; }
 }
 lastAttack = chosen;
 // A player who dodged the last attack may face a delayed telegraph: the
 // dodge ends before the impact lands. The delay is visible (longer windup).
 if(dodgedLast[tgt]) { dodgedLast[tgt] = false; if((random() & 1u) == 0) telegraphBonus = 15; }
 return chosen;
}
inline void GoldenChicken::startTelegraph(BossAttack a, const std::array<CombatantView,12>& players, int tgt) {
 clearVolley();
 attack = a; target = tgt; state = BossState::Telegraph; elapsed = 0; hitMask = 0; wingCaughtMask = 0; wingShockMask = 0; arenaCluckDone = false;
 pressureCallout = pressureAttacks && (a == BossAttack::WingSweep || a == BossAttack::ArenaCluck || a == BossAttack::BlackHole);
 timer = telegraphTicks(a) + telegraphBonus; telegraphBonus = 0;
 rebounds = 0; wallCooldown = 0; // ricochet counts are per attack, never carried over
 ++telemetry.attacksInitiated;
 float dx = players[tgt].x - x, dz = players[tgt].z - z, d = std::sqrt(dx * dx + dz * dz);
 directionX = d > .001f ? dx / d : 0; directionZ = d > .001f ? dz / d : 1;
 markX = std::clamp(players[tgt].x, kMarkMinX, kMarkMaxX); markZ = std::clamp(players[tgt].z, kMinZ, kMaxZ);
 if(a==BossAttack::Electric || a==BossAttack::BurntEgg) for(int i=0;i<12;i++) if(i!=tgt && players[i].active) {
  volleyTargets|=1u<<i; mark2X[i]=players[i].x; mark2Z[i]=players[i].z;
 }
 if(a == BossAttack::Dive || a == BossAttack::Teleport) { /* mark already set */ }
 if(a == BossAttack::Orbit) {
  float base = static_cast<float>((random() >> 16) % 628u) / 100.f;
  for(int i = 0; i < 4; ++i) orbitAngle[i] = base + static_cast<float>(i) * 1.5708f;
  orbitTimer = 180;
 }
 if(a == BossAttack::Scramble || a == BossAttack::FloorFrenzy || a == BossAttack::VenomFrenzy) {
  markCount = 4;
  const float off[4][2] = {{0, 0}, {1.5f, 0}, {-1.5f, 0}, {0, 1.5f}};
  for(int i = 0; i < 4; ++i) {
   mark2X[i] = std::clamp(players[tgt].x + off[i][0], kMarkMinX, kMarkMaxX);
   mark2Z[i] = std::clamp(players[tgt].z + off[i][1], kMinZ, kMaxZ);
  }
  int activeCount=0; for(const auto& p:players) if(p.active) ++activeCount;
  if(activeCount>1) {
   int mark=0;
   for(const auto& p:players) if(p.active) { mark2X[mark]=std::clamp(p.x,kMarkMinX,kMarkMaxX); mark2Z[mark]=std::clamp(p.z,kMinZ,kMaxZ); ++mark; }
  }
  frenzyIndex = 0; frenzyX = mark2X[0]; frenzyZ = mark2Z[0];
 }
 if(a == BossAttack::Feint) {
  // Two black-flame silhouettes flank the boss; only one position is real.
  feintX[0] = std::clamp(x - directionZ * 2.5f, kMinX, kMaxX); feintZ[0] = std::clamp(z + directionX * 2.5f, kMinZ, kMaxZ);
  feintX[1] = std::clamp(x + directionZ * 2.5f, kMinX, kMaxX); feintZ[1] = std::clamp(z - directionX * 2.5f, kMinZ, kMaxZ);
 }
 if(a == BossAttack::SpiralPeck) { spiralCX = x; spiralCZ = z; spiralAngle = 0; spiralPX = x; spiralPZ = z; }
 if(a == BossAttack::PinballPeck) {
  // Charge past the player toward the far wall; the rebound comes back at them.
  velX = directionX * .18f; velZ = directionZ * .18f; rebounds = 0; pinballArmed = false;
 }
 if(a == BossAttack::TerribleGeometry) {
  float ang = static_cast<float>((random() >> 16) % 628u) / 100.f;
  velX = std::cos(ang) * .2f; velZ = std::sin(ang) * .2f; rebounds = 0;
 }
 if(a == BossAttack::Scream) screamSecond = enraged;
 if(a == BossAttack::Peck && phase == 3 && (random() >> 16) % 3u == 0) {
  // Poltriumph sometimes pecks empty space: erratic, readable, never unfair.
  float ang = static_cast<float>((random() >> 16) % 628u) / 100.f;
  directionX = std::cos(ang); directionZ = std::sin(ang);
 }
}
inline void GoldenChicken::maybeArmCombo() {
 // Two-attack combinations, never chained back-to-back (comboCooldown gates).
 // Combos stay inside the current phase: each phase keeps a distinct identity.
 if(comboCooldown > 0) return;
 BossAttack follow = BossAttack::Cluck; bool has = false;
 if(phase == 1) {
  switch(attack) {
   case BossAttack::Thunderclap: if(pressureAttacks) { follow = BossAttack::WingSweep; has = true; } break; // hardened only: the clap opens into a wing sweep
   case BossAttack::Fire: follow = BossAttack::Dive; has = true; break;
   case BossAttack::Cluck: follow = BossAttack::RoyalPeck; has = true; break;
   case BossAttack::Electric: follow = BossAttack::Dive; has = true; break;
   case BossAttack::Dive: follow = pressureAttacks ? BossAttack::WingSweep : BossAttack::Electric; has = true; break; // hardened: the landing becomes a wing sweep
   case BossAttack::Scramble: follow = BossAttack::Fire; has = true; break;
   case BossAttack::ScorchedEarth: follow = BossAttack::Fire; has = true; break;
   case BossAttack::EchoCluck: follow = BossAttack::RoyalPeck; has = true; break;
   case BossAttack::WingSweep: follow = BossAttack::RoyalPeck; has = true; break; // the clamped player lands in front of the beak
   default: break;
  }
 } else if(phase == 2) {
  switch(attack) {
   case BossAttack::Fire: follow = BossAttack::Teleport; has = true; break;
   case BossAttack::Teleport: follow = BossAttack::Scream; has = true; break;
   case BossAttack::Scream: follow = BossAttack::BurntEgg; has = true; break;
   case BossAttack::BurntEgg: follow = BossAttack::Teleport; has = true; break;
   case BossAttack::PhoenixDive: follow = BossAttack::Scream; has = true; break;
   case BossAttack::AshVolley: follow = BossAttack::Teleport; has = true; break;
   default: break;
  }
 } else {
  switch(attack) {
   case BossAttack::Peck: follow = BossAttack::Grab; has = true; break;
   case BossAttack::Grab: follow = BossAttack::PinballPeck; has = true; break;
   case BossAttack::Charge: follow = BossAttack::FloorFrenzy; has = true; break;
   case BossAttack::SpiralPeck: follow = BossAttack::Peck; has = true; break;
   case BossAttack::TriplePeck: follow = BossAttack::Grab; has = true; break;
   case BossAttack::VenomFrenzy: follow = BossAttack::SpiralPeck; has = true; break;
   default: break;
  }
 }
 if(has) { comboPending = true; comboNext = follow; ++telemetry.combos; }
}
inline void GoldenChicken::enterRecovery() {
 clearVolley();
 state = BossState::Recovery; timer = recoveryTicks(phase); height = 0; orbActive = false; impact = false; blackHoleActive = false; wingCaughtMask = 0;
}
inline void GoldenChicken::ricochetMove(float speed, float steerX, float steerZ) {
 // Axis-aligned walls: v' = v - 2(v.n)n is exactly negating the hit component.
 velX += steerX; velZ += steerZ;
 float s = std::sqrt(velX * velX + velZ * velZ);
 if(s > speed && s > .0001f) { velX *= speed / s; velZ *= speed / s; }
 if(wallCooldown > 0) --wallCooldown;
 float nx = x + velX, nz = z + velZ;
 bool hitX = nx < kMinX || nx > kMaxX, hitZ = nz < kMinZ || nz > kMaxZ;
 if(hitX) { velX = -velX * .95f; nx = std::clamp(nx, kMinX, kMaxX); }
 if(hitZ) { velZ = -velZ * .95f; nz = std::clamp(nz, kMinZ, kMaxZ); }
 if(hitX && hitZ) { // corner: nudge off the diagonal so it cannot ping-pong in place
  float nudge = (static_cast<float>((random() >> 16) % 100u) / 100.f - .5f) * .04f;
  velX += nudge; velZ -= nudge;
 }
 if((hitX || hitZ) && wallCooldown == 0) { ++rebounds; wallCooldown = 5; ++telemetry.rebounds; }
 x = nx; z = nz;
}
inline void GoldenChicken::step(const std::array<CombatantView,12>& players) {
 const bool ringWasActive = ringImpact; // the ring fired last tick: the dodge mask is spent
 impact = false; ringImpact = false;
 if(ringWasActive) ringDodgeMask = 0;
 if(state == BossState::Defeated) return;
 std::array<int,12> alive{}; int count = 0;
 for(int i = 0; i < 12; ++i) if(players[i].active) alive[count++] = i;
 if(count == 0) { fireballs={}; blackHoleActive=false; orbActive = false; clearVolley(); return; }
 stepFireballs(players);
 if(phase >= 1 && phase <= 3) ++telemetry.phaseTicks[phase];
 // Close-range tracking (Royal Peck trigger) and hazard expiry run every tick.
 for(int i = 0; i < 12; ++i) {
  if(!players[i].active) { closeTicks[i] = 0; continue; }
  if(distance2(x, z, players[i].x, players[i].z) < 4.f) closeTicks[i] = std::min(1000, closeTicks[i] + 1); else closeTicks[i] = 0;
 }
 for(int i = 0; i < 4; ++i) { hazardFresh[i]=false; if(hazardActive[i] && --hazardTimer[i] <= 0) { hazardActive[i] = false; hazardPoison[i] = false; } }
 if(pressureAttacks && phase == 3 && arenaCluckCountdown > 0 && state != BossState::Telegraph && state != BossState::Execute) --arenaCluckCountdown;
 if(state == BossState::Transition) {
  height = 0;
  if(--timer <= 0) { completeTransition(); ringImpact = true; }
  return;
 }
 if(state == BossState::Flight) {
  height = std::min(2.2f, height + .04f);
  float dx = flightX - x, dz = flightZ - z, d = std::sqrt(dx * dx + dz * dz);
  if(d > .05f) { x = std::clamp(x + dx / d * .075f, kMinX, kMaxX); z = std::clamp(z + dz / d * .075f, kMinZ, kMaxZ); }
  if(--timer <= 0) { state = BossState::Approach; timer = approachTicks(1); }
 } else if(state == BossState::Approach) {
  height = std::max(0.f, height - .16f); // Land before the shortened approach ends.
  int nearest = alive[0];
  for(int i = 1; i < count; i++) if(distance2(x, z, players[alive[i]].x, players[alive[i]].z) < distance2(x, z, players[nearest].x, players[nearest].z)) nearest = alive[i];
  float dx = players[nearest].x - x, dz = players[nearest].z - z, d = std::sqrt(dx * dx + dz * dz);
  if(phase == 3) {
   // Poltriumph never walks calmly: velocity steering with wall reflection.
   // 0.10 u/tick (6.0 u/s) still outruns the player's 4.0 u/s walk, but the
   // boss is hittable again; the pre-tuning 0.12 left eggs at a 46% hit rate.
   float steer = .003f;
   float sx = d > .001f ? dx / d * steer : 0, sz = d > .001f ? dz / d * steer : 0;
   if((random() >> 16) % 20u == 0) { float a = static_cast<float>((random() >> 16) % 628u) / 100.f; velX += std::cos(a) * .03f; velZ += std::sin(a) * .03f; }
   ricochetMove(.1f, sx, sz);
   if(rebounds > 8) { velX = 0; velZ = 0; rebounds = 0; }
  } else if(d > 2.5f) {
   float sp = approachSpeed(phase);
   x = std::clamp(x + dx / d * sp, kMinX, kMaxX); z = std::clamp(z + dz / d * sp, kMinZ, kMaxZ);
  }
  if(--timer <= 0) {
   int tgt = selectTarget(players, alive, count);
   if(pressureAttacks && phase == 3 && arenaCluckCountdown <= 0) {
    // The loud cluck is on a clock, not the dice: no RNG is drawn, so the
    // attack after it rolls exactly as it would have.
    arenaCluckCountdown = kArenaCluckInterval; lastAttack = BossAttack::ArenaCluck;
    startTelegraph(BossAttack::ArenaCluck, players, tgt);
   } else {
    BossAttack chosen = selectAttack(players, alive, count, tgt);
    startTelegraph(chosen, players, tgt);
   }
  }
 } else if(state == BossState::Telegraph) {
  // The fire cone visibly follows its target during windup, then locks
  // for the final 30 ticks. Bait it, then sidestep; never track on impact.
  if((attack==BossAttack::Fire || attack==BossAttack::Electric || attack==BossAttack::BurntEgg) && timer>30 && players[target].active) {
   const float dx=players[target].x-x,dz=players[target].z-z,d=std::sqrt(dx*dx+dz*dz);
   if(d>.001f) { directionX=dx/d; directionZ=dz/d; }
   for(int i=0;i<12;i++) if(volleyTargets&(1u<<i)) {
    if(!players[i].active) { volleyTargets&=~(1u<<i); continue; }
    mark2X[i]=players[i].x; mark2Z[i]=players[i].z;
   }
  }
  // A player observed dodging during the windup teaches the boss to vary timing.
  for(int i = 0; i < 12; ++i) if(players[i].active && players[i].evading) { dodgedLast[i] = true; ++telemetry.dodgesSeen; }
  if(attack == BossAttack::Dive || attack == BossAttack::PhoenixDive) height = 1.8f;
  if(attack == BossAttack::WingSweep && timer > kWingLockTicks && players[target].active) { // the wing turns with its target, then locks: dodge or step out of the locked wedge
   const float dx=players[target].x-x,dz=players[target].z-z,d=std::sqrt(dx*dx+dz*dz);
   if(d>.001f) { directionX=dx/d; directionZ=dz/d; }
   if(d>kWingCloseIn) { x=std::clamp(x+directionX*kWingStride,kMinX,kMaxX); z=std::clamp(z+directionZ*kWingStride,kMinZ,kMaxZ); } // it strides in on its target; it stands still for the locked part
  }
  if(--timer <= 0) {
   state = BossState::Execute; elapsed = 0; timer = executeTicks(attack); poisonPoolPlanted=false;
   if(attack == BossAttack::BurntEgg) { orbActive = true; orbLife = 60; orbX = orbPreviousX = x; orbZ = orbPreviousZ = z; orbVX = directionX * kBurntStep; orbVZ = directionZ * kBurntStep; }
   if(attack == BossAttack::Electric) { orbActive = true; orbLife = 60; orbX = orbPreviousX = x; orbZ = orbPreviousZ = z; orbVX = directionX * kElectricStep; orbVZ = directionZ * kElectricStep; }
   if(attack==BossAttack::Electric || attack==BossAttack::BurntEgg) {
    int index=0; const float speed=attack==BossAttack::Electric?kElectricStep:kBurntStep;
    // Phase G G4: collect the marked+active players first. At 3 or fewer
    // the spawn order is ascending, exactly as before (1-4 players
    // bit-identical). Above 3, the 3-pick window advances by the window
    // size each volley, so every marked player receives volley eggs
    // within ceil(marked/3) volleys instead of slots 3-11 never being
    // picked. No RNG consumed: the boss RNG stream is untouched.
    int marked[12]; int markedCount=0;
    for(int i=0;i<12;i++) if((volleyTargets&(1u<<i)) && players[i].active) marked[markedCount++]=i;
    int start=0;
    if(markedCount>3) { start=static_cast<int>((volleyRotation*3u)%static_cast<unsigned>(markedCount)); ++volleyRotation; }
    for(int k=0;k<markedCount && index<3;++k) {
     const int i=marked[(start+k)%markedCount];
     const float dx=mark2X[i]-x,dz=mark2Z[i]-z,d=std::sqrt(dx*dx+dz*dz);
     if(d>.001f) volley[static_cast<std::size_t>(index++)]={x,z,x,z,dx/d*speed,dz/d*speed,60,true};
    }
   }
   if(attack==BossAttack::Fire && phase==1) for(int i=0;i<3;i++) launchFireball(players,float(i-1)*.32f);
   if(attack == BossAttack::Orbit) { orbActive = true; orbLife = 180; }
   if(attack == BossAttack::BlackHole) { blackHoleActive = true; blackHoleX = x; blackHoleZ = z; }
   if(attack==BossAttack::TripleVolley || attack==BossAttack::AshVolley) {
    // Fixed fan: three volley eggs at the facing angle plus/minus 25
    // degrees, Electric speed and life. No tracking: the fan is fixed at
    // the Telegraph direction, so the gaps are readable from the guides.
    const float base=std::atan2(directionZ,directionX);
    for(int k=0;k<3;k++) {
     const float a=base+(static_cast<float>(k)-1.f)*0.4363f;
     volley[static_cast<std::size_t>(k)]={x,z,x,z,std::cos(a)*kElectricStep,std::sin(a)*kElectricStep,60,true};
    }
   }
   if(attack == BossAttack::EmberRing) {
    // Ring of flame: all four hazard slots at the cardinal points,
    // radius 2.0 from the boss. Overwrites any BurntEgg flames: the
    // ring is the whole hazard field. Fresh-marked so the plant tick
    // itself does not damage (the poison-pool rule: one tick to step out).
    for(int h=0;h<4;++h) {
     hazardActive[h]=true; hazardPoison[h]=false; hazardFresh[h]=true; hazardTimer[h]=180;
     hazardX[h]=std::clamp(x+(h==0?2.f:h==1?-2.f:0.f),kMinX,kMaxX);
     hazardZ[h]=std::clamp(z+(h==2?2.f:h==3?-2.f:0.f),kMinZ,kMaxZ);
    }
   }
   if(attack == BossAttack::BurntEgg) {
    // Ashen hazards: two marked flame zones that expire after 180 ticks.
    int placed = 0;
    for(int h = 0; h < 4 && placed < 2; ++h) if(!hazardActive[h]) {
     hazardActive[h] = true; hazardTimer[h] = 180;
     hazardX[h] = std::clamp(markX + (placed == 0 ? -1.5f : 1.5f), kMinX, kMaxX);
     hazardZ[h] = std::clamp(markZ, kMinZ, kMaxZ);
     ++placed;
    }
   }
   if(attack == BossAttack::ScorchedEarth) {
    // Same two-zone plant as BurntEgg, fresh-marked so the plant tick
    // itself does not damage (the EmberRing rule: one tick to step out).
    int placed = 0;
    for(int h = 0; h < 4 && placed < 2; ++h) if(!hazardActive[h]) {
     hazardActive[h] = true; hazardPoison[h] = false; hazardFresh[h] = true; hazardTimer[h] = 180;
     hazardX[h] = std::clamp(markX + (placed == 0 ? -1.5f : 1.5f), kMinX, kMaxX);
     hazardZ[h] = std::clamp(markZ, kMinZ, kMaxZ);
     ++placed;
    }
   }
  }
 } else if(state == BossState::Execute) {
  ++elapsed;
  if(attack == BossAttack::Cluck || attack == BossAttack::Peck || attack == BossAttack::Grab || attack == BossAttack::RoyalPeck) impact = elapsed == 1;
  if(attack == BossAttack::WingSweep || attack == BossAttack::ArenaCluck) impact = elapsed == 1;
  if(attack == BossAttack::Scream) {
   impact = elapsed == 1 || (screamSecond && elapsed == 30);
   if(screamSecond && elapsed == 30) hitMask = 0; // second pulse may hit again
  }
  if(attack == BossAttack::Thunderclap) {
   impact = elapsed == 1 || elapsed == 30;
   if(elapsed == 30) hitMask = 0; // delayed second pulse, telegraphed by the ring
  }
  if(attack == BossAttack::EchoCluck) {
   impact = elapsed == 1 || elapsed == 30;
   if(elapsed == 30) hitMask = 0; // delayed second pulse, telegraphed by the ring
  }
  if(attack == BossAttack::TriplePeck) {
   impact = elapsed == 1 || elapsed == 10 || elapsed == 20;
   if(elapsed == 10 || elapsed == 20) hitMask = 0; // each peck may hit again
  }
  if(attack == BossAttack::Scramble) impact = elapsed == 30;
  if(attack == BossAttack::Orbit) {
   for(int i = 0; i < 4; ++i) orbitAngle[i] += .06f;
   if(orbitTimer > 0 && --orbitTimer == 0) orbActive = false; // never below zero: a negative timer breaks save validation
  }
  if(attack == BossAttack::Feint && elapsed == 1) {
   // The silhouettes were a lie: the real chicken attacks from its true spot.
   // The real attack stays inside Phase II (supernatural, not a physical peck).
   BossAttack real = (random() & 1u) == 0 ? BossAttack::Scream : BossAttack::Fire;
   startTelegraph(real, players, target);
   return;
  }
  if(attack == BossAttack::FloorFrenzy || attack == BossAttack::VenomFrenzy) {
   if(elapsed == 10 || elapsed == 25 || elapsed == 40 || elapsed == 55) {
    frenzyIndex = std::min(3, (elapsed - 10) / 15);
    frenzyX = mark2X[frenzyIndex]; frenzyZ = mark2Z[frenzyIndex]; impact = true;
    if(attack == BossAttack::VenomFrenzy) poisonPoolPlanted = false; // each struck zone plants its own poison pool
   } else impact = false;
  }
  if(attack == BossAttack::SpiralPeck) {
   spiralAngle += .12f;
   x = std::clamp(spiralCX + std::cos(spiralAngle) * 1.5f, kMinX, kMaxX);
   z = std::clamp(spiralCZ + std::sin(spiralAngle) * 1.5f, kMinZ, kMaxZ);
   spiralPX = x + std::cos(spiralAngle) * .8f; spiralPZ = z + std::sin(spiralAngle) * .8f;
   impact = true;
  }
  if(attack == BossAttack::TerribleGeometry) {
   if((random() >> 16) % 5u == 0) { float a = static_cast<float>((random() >> 16) % 628u) / 100.f; velX += std::cos(a) * .05f; velZ += std::sin(a) * .05f; }
   ricochetMove(.2f, 0, 0);
   impact = true;
   if(rebounds > 10) { velX = 0; velZ = 0; rebounds = 0; }
  }
  if(attack == BossAttack::PinballPeck) {
   if(!pinballArmed) {
    ricochetMove(.18f, 0, 0);
    float td = std::sqrt(distance2(x, z, players[target].x, players[target].z));
    if(rebounds >= 2 || td < 2.f || elapsed >= 60) {
     pinballArmed = true;
     float dx = players[target].x - x, dz = players[target].z - z, dd = std::sqrt(dx * dx + dz * dz);
     directionX = dd > .001f ? dx / dd : 0; directionZ = dd > .001f ? dz / dd : 1;
    }
   } else {
    x = std::clamp(x + directionX * .1f, kMinX, kMaxX); z = std::clamp(z + directionZ * .1f, kMinZ, kMaxZ);
   }
   impact = pinballArmed;
  }
  if(attack == BossAttack::Charge) {
   impact = true; float nx = x + directionX * .18f, nz = z + directionZ * .18f;
   bool hitX = nx < kMinX || nx > kMaxX, hitZ = nz < kMinZ || nz > kMaxZ;
   if(hitX || hitZ) {
    float dot = std::abs(directionX * (hitX ? 1.f : 0.f) + directionZ * (hitZ ? 1.f : 0.f));
    if(dot > .85f || phase != 3) {
     // Head-on impact: the chicken stuns itself (preserved classic behavior).
     x = std::clamp(nx, kMinX, kMaxX); z = std::clamp(nz, kMinZ, kMaxZ);
     impact = false; selfStunned = true; state = BossState::Recovery; timer = 150; ++telemetry.selfStuns;
     return;
    }
    // Glancing impact in Phase III: reflect and keep charging (ricochet).
    if(hitX) directionX = -directionX;
    if(hitZ) directionZ = -directionZ;
    ++rebounds; ++telemetry.rebounds;
    x = std::clamp(nx, kMinX, kMaxX); z = std::clamp(nz, kMinZ, kMaxZ);
    if(rebounds >= 4) { enterRecovery(); return; }
   } else { x = nx; z = nz; }
  }
  if(attack == BossAttack::Teleport && elapsed == 1) { x = markX; z = markZ; impact = true; }
  if(attack == BossAttack::Dive || attack == BossAttack::PhoenixDive) { x += (markX - x) * .2f; z += (markZ - z) * .2f; height = 1.8f * (1 - static_cast<float>(elapsed) / 30); if(elapsed == 30) { x = markX; z = markZ; impact = true; } }
  if((attack == BossAttack::Electric || attack == BossAttack::BurntEgg) && orbActive) {
   orbPreviousX = orbX; orbPreviousZ = orbZ; orbX += orbVX; orbZ += orbVZ;
   if(--orbLife <= 0 || std::abs(orbX) > kMarketProjectileHalfWidth || std::abs(orbZ) > 6) orbActive = false;
  }
  for(auto& egg:volley) if(egg.active) {
   egg.previousX=egg.x; egg.previousZ=egg.z; egg.x+=egg.vx; egg.z+=egg.vz;
   if(--egg.life<=0 || std::abs(egg.x)>kMarketProjectileHalfWidth || std::abs(egg.z)>6.f) egg.active=false;
  }
  // Keep the final execution tick visible to damage resolution.
  if(phase == 3 && poisons() && impact && !poisonPoolPlanted) {
   poisonPoolPlanted = true;
   float px,pz;
   if(attack == BossAttack::Peck) { px = x + directionX; pz = z + directionZ; }
   else if(attack == BossAttack::TriplePeck) { px = x + directionX; pz = z + directionZ; }
   else if(attack == BossAttack::VenomFrenzy) { px = frenzyX; pz = frenzyZ; }
   else if(attack == BossAttack::RoyalPeck) { px = x + directionX * 1.4f; pz = z + directionZ * 1.4f; }
   else if(attack == BossAttack::SpiralPeck) { px = spiralPX; pz = spiralPZ; }
   else if(attack == BossAttack::PinballPeck) { if(pinballArmed) { px = x + directionX; pz = z + directionZ; } else { px = x; pz = z; } }
   else { px = x; pz = z; } // TerribleGeometry
   placePoisonPool(px, pz);
  }
  if(--timer < 0) {
   // Phoenix Flower chains a second teleport before recovering.
   if(attack == BossAttack::Teleport && phase == 2 && chainCount < 2 && (random() & 1u) == 0) {
    ++chainCount; ++telemetry.chains;
    startTelegraph(BossAttack::Teleport, players, target);
    return;
   }
   chainCount = 0;
   maybeArmCombo();
   if(comboCooldown > 0) --comboCooldown;
   if(attack == BossAttack::TerribleGeometry && (random() % 3u) == 0) {
    // The chaos ends with the chicken crashing into a wall and stunning itself.
    selfStunned = true; state = BossState::Recovery; timer = 150; height = 0; orbActive = false; ++telemetry.selfStuns;
   } else {
    enterRecovery();
   }
  }
 } else { // Recovery
  height = std::max(0.f, height - .05f);
  if(timer == 1) selfStunned = false;
  if(--timer <= 0) {
   if(comboPending) {
    // Combination follow-up: no idle approach, the next attack starts at once.
    comboPending = false; comboCooldown = 1;
    startTelegraph(comboNext, players, target);
    return;
   }
   if(phase >= 2) { state = BossState::Approach; timer = approachTicks(phase); if(enraged) timer = std::max(12, timer - 10); }
   else {
    constexpr float waypoints[8][2] = {{-5, -3}, {0, -3}, {5, -3}, {5, 1}, {3, 3.5f}, {-3, 3.5f}, {-5, 1}, {0, 0}};
    unsigned waypoint = (random() >> 16) % 8u; flightX = waypoints[waypoint][0]; flightZ = waypoints[waypoint][1];
    state = BossState::Flight; timer = 20; // Reposition promptly, then attack; no long idle flight.
   }
  }
 }
}
}

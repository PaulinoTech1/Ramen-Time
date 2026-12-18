#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#if defined(__ARM_NEON) || defined(__aarch64__)
#include <arm_neon.h>
#endif
#include "bosses/golden_chicken.h"
#include "boss_shops.h" // shop prop colliders (data + pure resolve; no fight runs there)
#include "arena_props.h"
#include "boss_scaling.h"
#include "build_types.h"
#include "collision.h"
#include "mastery.h"
#include "profiler.h"
#include "soy.h"
#include "techniques.h"
namespace ramen {
constexpr float kStep=1.f/60.f;
// Guard (L1, DualSense; Operation Big Screen D6 fix): holding Guard
// braces the player. While guarding, direct boss damage is halved
// (rounded down, after the garlic-mark and charge-shield reductions),
// no egg leaves the hand (a fire press does nothing and a charge
// release is deferred until Guard is released, so a full charge is
// never lost to a guarded release), and movement is unchanged. Guard
// does not reduce poison, burn, or hazard damage, does not block the
// BlackHole pull, and does not revive or cure. The flag is a held
// input, not one-shot: the Arena sets Player::guarding from it every
// tick, and cancelActions clears it on disconnect, stun, or cancel.
// The Android touch Guard button publishes the same held input as a controller.
// lockToggle: R3 edge (lock-on toggle); aimHold: L2 held (aim mode). Both act only while a fight target is live (DualSense buttons design, build 1).
struct Input { float x{},z{},aimX{},aimZ{}; bool fire{},connected{}; bool dodge{},charge{},cancel{},interact{},collect{}; bool guard{}; bool lockToggle{},aimHold{}; };
inline constexpr float kAimLineMax=8.f;      // the L2 aim line's longest reach, world units
inline constexpr float kAimWalkFactor=.5f;   // walk speed while holding L2 in a fight
inline constexpr int kEggStackTake=5;        // RT-10: eggs taken per egg-stack interaction, every boss fight
inline constexpr float kLockStickOverride=.5f; // a right stick past this aims by hand even while locked
inline constexpr int kLockOnDurationTicks=180; // an R3 lock lasts 3s at 60Hz, then auto-clears (retune here)
inline constexpr int kLockRelockCooldownTicks=120; // ticks after ANY lock end before R3 can lock again (retune here)
inline constexpr int kLockOverrideBreakTicks=30; // consecutive ticks of manual aim past kLockStickOverride that break a lock (retune here)
// Charge-stack (Batch G, Boss 2026-11-16/2026-11-20): in a live boss
// fight, players charging together deal 1.5x per egg (2 players = 3x
// total, 3 = 4.5x). All players must be TOUCHING and must START their
// hard-throw charge near the same time; max 3 per stack; members must
// stand still (stick input, not position: separation/black-hole/grab
// movement never breaks a stack). The 1.5x applies at HIT time only:
// kMaxEggDamage (soy.h) bounds STORED egg damage, so release-time
// folding is forbidden (a maxed stacked egg would store 543 > 400 and
// fail checkpoint validation on load). Do NOT silently clamp.
inline constexpr float kChargeStackTouchDistance=1.0f; // world units, center-to-center; squared compare d2 <= 1.0f
inline constexpr int kChargeStackStartWindowTicks=30; // 0.5 s at 60 Hz, measured from the seed (first) start tick
inline constexpr int kChargeStackMaxSize=3; // per stack, not per fight; a 4th charger charges solo
inline constexpr float kChargeStackStillAxis=0.1f; // per-axis stick magnitude below this = still (revive precedent, arena.h revive block)
// Charge-stack cue geometry (presentation only; drawChargeStacks in
// native.cpp). Device finding 2026-11-28: at radii 0.55/0.35 the rings
// and connectors hid under the grouped bodies and spawn-pad crates, so
// only a floor arc read on glass. The outer ring now clears the body
// footprint (members stand within kChargeStackTouchDistance of each
// other), segments are thicker, four short tick posts lift the cue
// above floor clutter, and connectors carry at least two dots at the
// maximum member distance. Shape/count/position only, never hue.
inline constexpr float kChargeStackCueOuterRadius=0.85f;
inline constexpr float kChargeStackCueInnerRadius=0.55f;
inline constexpr float kChargeStackCueSegment=0.07f; // ring segment box half-extent
inline constexpr float kChargeStackCueTickHeight=0.18f; // tick post height above the floor ring
inline constexpr float kChargeStackCueDotSpacing=0.25f; // connector dot spacing along the member axis
inline constexpr float kChargeStackCueDot=0.05f; // connector dot box half-extent
// Fight readability depth 4: the revive channel length is one
// derivation. The bar read reviveTicks/90 while the ReviveSpeed
// shop buff completes the channel at 75, so a buffed revive finished
// at an 83% bar (the charge-bar depth-3 class). Simulation and every
// bar surface read this; baseline 90 unchanged.
inline constexpr int reviveChannelTicks(int shopBuffKind) { return shopBuffKind==3?75:90; }
struct Player {
 float x{},z{3.5f},facingX{},facingZ{-1},vx{},vz{};
 int health{100},stunTicks{},poisonDoses{},poisonTicks{},inventory{},chargeTicks{},refillTicks{},reviveTicks{},reviveTarget{-1},reviveProtectionTicks{},stunImmuneTicks{},poisonImmuneTicks{};
 float pickupCooldown{},throwCooldown{};
 float chargeTime{},dodgeTime{},dodgeCooldown{},dodgeX{},dodgeZ{};
 bool charging{},chargeBlocked{};
 bool guarding{}; // set from Input::guard every tick; halves boss damage, blocks egg throws
 bool lockedOn{}; // R3 lock-on: aim follows the fight target; transient, never saved
 bool aiming{};   // L2 aim-hold this tick (fight only): half walk speed, aim line drawn
 int lockTimerTicks{}; // ticks left on the lock (kLockOnDurationTicks at lock-on); 0 when unlocked; transient, never saved
 int lockCooldownTicks{}; // ticks until R3 can lock again after any lock end; transient, never saved
 int lockOverrideTicks{}; // consecutive ticks of manual aim past kLockStickOverride while locked; transient, never saved
 int lockPrevHealth{100}; // health on the previous step, for the damage interrupt; transient, never saved
 bool present{},connected{},evading{};
 int lastPickupDelta{}; // Batch B/A8: eggs gained by the latest pickup (the ACTUAL delta after the cap clips it), for the +N reload display
 std::uint64_t lastPickupTick{}; // arena tick of the latest pickup; the display window is 60 ticks (see Arena::freshPickupDelta)
 unsigned events{}; // pickup=1, throw=2, impact=4, dodge=8, charge ready=16, damage=32, cluck=64, revived=128, reviver=256, scream=512, teleport hit=1024, phase change=2048, poison peck=4096, thrown=8192, cured=16384, ground impact=32768, boss cluck sound=65536 (sound only: Java plays the cluck cue and masks this bit out of haptics; never reuse bit 64, which is the Cluck-attack damage haptic), guard block=1<<24
};
struct ArenaEgg { float x{},z{},vx{},vz{},age{}; int owner{}; bool active{}; int damage{10}; float targetHeight{.65f},travelTime{1}; bool fullCharge{}; bool bounced{}; // ricochet: true once the egg has bounced off a wall
 bool stacked{}; // charge-stack: released as part of a stack (>= 2 grouped); hit-time 1.5x only; NOT serialized (fullCharge precedent), dropped on save/load
 // Release-time assisted vertical aim, followed by gravity. Shared with renderer.
 float heightAt(float time) const {
  const float duration=std::max(.1f,travelTime);
  const float vy=(targetHeight-.65f)/duration+4.9f*duration;
  return .65f+vy*time-4.9f*time*time;
 }
};
struct Arena; // forward: the grouping derivation is declared here, defined after the struct
// Charge-stack grouping (Batch G): the single source of truth for the
// sim bonus and the render cue. Pure function of live arena state:
// stackEnabled, present/connected/charging, positions, chargeStartTick,
// stackBroken, ticks. No RNG, no wall clock, no build/soy/boss state.
struct ChargeStackGroups { std::array<int,12> group{}; std::array<int,12> groupSize{}; }; // group id (0 = ungrouped, assigned in seed order) and group size per slot
inline ChargeStackGroups chargeStackGroups(const Arena& a);
inline void stepChickenPressure(Arena& a); // hardened opening fight (Boss 2026-12-08); defined after the struct
struct Arena {
 std::array<Player,12> players{};
 std::array<Soy,12> soy{};
 std::array<ArenaEgg,128> eggs{};
 std::array<BuildModifiers,12> build{}; // per-player combat build; Session sets this before a fight (default is the level-1 baseline)
 int garlicMarkTicks{}; // boss garlic-mark countdown (3s = 180 ticks), set by a charged egg from a garlic-mark build
 bool garlicMarkCutsDamage{}; // the mark was set by a Midnight Tonkotsu build: the boss deals less while marked
 int garlicMarkCutPercent{10}; // Midnight Tonkotsu cut, scaled by the marker's synergy effectiveness at mark time (10 at 100%)
 int burnTicks{}; // boss chili-burn countdown (3s = 180 ticks)
 int burnTick{}; // ticks since the last burn damage tick (every 30 ticks)
 int burnDamage{1}; // burn damage per tick (2 with Smoked Inferno)
 // Limitless Ajitama (Susano M8): while true, egg throws and charging
 // ignore inventory for the rest of this fight. Set by Session when the
 // party spends its daily Domain charge in a regional fight; the main
 // arena never sets it (the final Golden rematch arrives in M9). The
 // charge itself lives in DomainState (RTDOMAIN 1), never here.
 bool domainActive{};
 // District shop buff (economy depth 3): transient party-wide buff kind
 // mirroring ShopBuffKind in ramen_shops.h (1 DodgeSnap, 2 ChargedThrow,
 // 3 ReviveSpeed, 4 BonusXp, 5 GuardShield). Session syncs it every step
 // from the active district-shop buff; 0 (none) is the host-bench and
 // direct-fixture default, so unbuffed behavior is unchanged. Never
 // serialized (checkpoint.h uses an explicit field list).
 int shopBuffKind{};
 // Guard halving, plus the GuardShield shop buff: guarded hits take a
 // further 25% less after halving. A hit already reduced to 0 stays 0.
 int applyGuard(int dmg,int i) {
  if(players[static_cast<std::size_t>(i)].guarding) {
   dmg/=2;
   if(shopBuffKind==5 && dmg>0) dmg=std::max(1,dmg*3/4);
   if(guardBlocks[static_cast<std::size_t>(i)]<100000) ++guardBlocks[static_cast<std::size_t>(i)];
   players[static_cast<std::size_t>(i)].events|=kEventGuardBlock;
  }
  return dmg;
 }
 // Teammate revive in regional fights (Fourteen Seals M1): the Arena's
 // revive/cure block is gated on combat arenas, so a regional (non-combat)
 // arena never ran it. The encounter sets this true; the opening and
 // practice arenas leave it false, so their behavior is unchanged.
 bool allowRevive{};
 bool regionalBossFight{}; // Regional encounters share Arena movement without the Golden Chicken combat loop.
 // Player-player separation in regional fights (12-player visual fix,
 // device finding 2026-11-24, Kettle Warden at 12 players): the combat
 // arena has always separated players to 0.64 (collision.h), so two
 // overhead numbers can never share a spot. Regional encounters run a
 // non-combat arena, so they never separated: two players could stand
 // on the same point and their 7-segment digits overlapped exactly.
 // The encounter sets this true; the tutorial practice arena leaves it
 // false (it also sets allowRevive, so allowRevive alone cannot gate
 // this). Transient, never serialized (checkpoint.h uses an explicit
 // field list), reset with every new Arena like allowRevive.
 bool separateParty{};
 // Participation-credit observation counters (expansion Phase H):
 // monotonic per-encounter counts of completed revives, completed
 // poison cures, and guard-halved damage hits, per player slot.
 // Behavior-neutral: Session reads deltas once per step and grants
 // profile credit; the counters change no combat behavior, are not
 // serialized (checkpoint.h uses an explicit field list), and reset
 // with every new Arena (encounter creation, checkpoint restore).
 // Session's observation tolerates counter regression (a reset arena
 // reads below the last-seen value) by re-syncing without granting.
 std::array<int,12> reviveCompletions{},cureCompletions{},guardBlocks{};
 // Regional poison age (balance pass 2026-12-09): a regional dose
 // expires after kRegionalPoisonTicks instead of ticking forever.
 // Solo, one dose was a permanent 1 HP/30-tick death clock with no
 // self-cure (the cure channel needs an ally); the archetype balance
 // instrument showed defensive parties grinding to death on Census
 // Hen and Truffle Tyrant poison alone. Combat (Golden opening)
 // poison is untouched. Transient, never serialized.
 static constexpr int kRegionalPoisonTicks=1800; // 30 s at 60 ticks/s
 std::array<int,12> poisonAgeTicks{};
 // Revive hold baseline (revive/poison playability 2026-12-10): the
 // health a player may hold at the revive block without having been
 // hit this tick: tick-start health, plus healing, minus the poison
 // drain. The revive/cure hold breaks on a real hit (health below the
 // baseline) or a throw. The poison tick sets the damage event bit for
 // its haptic, and the hold used to read that bit as a hit, so a
 // poisoned helper's 90-tick channel reset at 29 forever: no revive or
 // cure while poisoned, which in the final phase meant no revive at
 // all. Transient, never serialized.
 std::array<int,12> reviveHoldHp{};
 std::array<int,12> downedCallWait{}; // a downed cook can pass eggs again after this many ticks
 // Technique mastery XP: accumulated grants per player per technique
 // (13 kTech* indices), drained by Session::drainMasteryXp after each
 // arena step. masteryCooldown is the anti-farm gate: after a technique
 // earns 1 XP it cannot earn again for kMasteryXpCooldownTicks (5s).
 std::array<std::array<int,13>,12> masteryXp{};
 std::array<std::array<int,13>,12> masteryCooldown{};
 // Charge-stack transient state (Batch G): never serialized (the
 // checkpoint field list is explicit), reset with every new Arena.
 // Session sets stackEnabled once per tick while a boss fight is live;
 // the Arena never sets it itself, and direct-Arena fixtures and the
 // host bench leave it false, so their behavior is unchanged by
 // construction. chargeStartTick records the arena tick of the
 // charging false->true edge (0 = unset); stackBroken latches when a
 // stack member moves during a charge, until release/cancel.
 bool stackEnabled{};
 // Arena shop prop collision (audit remainder, 2026-12-09): solid
 // shop furniture and differential props block player entry in
 // regional fights. Transient, never serialized; false by default,
 // set only by RegionalBossEncounter, so direct-Arena fixtures, the
 // Golden opening arena, and the host bench are unchanged.
 bool shopCollisionEnabled{};
 bool openingShopLayout{};
 bool hasShopCollision() const { return combat || shopCollisionEnabled; }
 BossId shopBossId{BossId::GoldenChicken};
 std::array<std::uint64_t,12> chargeStartTick{};
 std::array<bool,12> stackBroken{};
 // Grant 1 mastery XP to a player for a technique, if the technique is
 // equipped (techMask) and its cooldown has expired. Returns true when
 // XP was granted. Deterministic; never frame-rate dependent.
 bool grantMastery(int player,int techIndex) {
  if(player<0 || player>=12 || techIndex<0 || techIndex>=13) return false;
  const auto& b=build[static_cast<std::size_t>(player)];
  if((b.techMask&(1<<techIndex))==0) return false;
  if(masteryCooldown[static_cast<std::size_t>(player)][static_cast<std::size_t>(techIndex)]>0) return false;
  ++masteryXp[static_cast<std::size_t>(player)][static_cast<std::size_t>(techIndex)];
  masteryCooldown[static_cast<std::size_t>(player)][static_cast<std::size_t>(techIndex)]=kMasteryXpCooldownTicks;
  return true;
 }
 ArenaProps props; // Living Arena: the Market's props and the Golden Chicken's arena changes (combat arena only; RTARENA 7)
 int targetHealth{100};
 bool combat{}; GoldenChicken boss; int finalPhase{1}; bool poltriumphDefeated{}; std::uint64_t defeatTick{}; // finalPhase: 1 legacy Phase I fixture, 2 adds Phoenix Flower, 3 adds Poltriumph
 // Multiplayer scaling (latched at fight start): 600 solo, +450 per extra player.
 int phaseMaxHealth{600}; bool scalingLatched{};
 int hazardCooldown[12]{}; // per-player ticks until the next ash-hazard damage tick
 std::uint64_t ticks{};
 bool wideArena{};
 int encounterPartySize{1};
 int kaedamaDamagePercent{100}; // NG+ Heat boss/hazard damage scale; 100 = first cycle, bench-identical
 unsigned companionMask{0u}; // PLAY-SOLO-1 (Phase 3): transient NPC companion slots (never scaled into boss HP, never serialized)
 // AAA Slice 1.2 + 2.1: transient co-op combat math & kinesthetics (all 0/false by default -> HOST_BENCH_CHECKSUM=3329 untouched)
 std::array<bool,12> reviveCoverActive{};
 int teamSetupBonusPercent{0};
 int teamSetupCreator{-1};
 // Chef's Special Extra Spicy (endgame doors audit): latched by Session
 // only for the sparring rematch it was armed for; 100/100 by default so
 // every other fight and the host bench are bit-identical.
 int modifierDealtPercent{100};
 int modifierTakenPercent{100};
 bool combatJuiceEnabled{false};
 int hitStopTicks{0};
 int bossHitFlashTicks{0};
 std::array<int,12> grabArcTicks{};
 std::array<float,12> grabArcVx{}, grabArcVz{};
 // Hardened opening fight (Boss 2026-12-08): see GoldenChicken::pressureAttacks.
 // All transient, never serialized; false/zero by default, so direct-Arena
 // fixtures and the host bench (HOST_BENCH_CHECKSUM) are unchanged.
 bool chickenPressureEnabled{false};
 std::array<int,12> flingTicks{};          // Wing Sweep knockback ticks left
 std::array<float,12> flingVx{}, flingVz{}; // knockback velocity (units/tick), decays 0.9/tick
 std::array<int,12> wellCoreCooldown{};    // black hole core crush cooldown
 int wallBounces{}, wingEscapes{}, wingClamps{}, wellCoreHits{}, arenaCluckBooms{}; // telemetry (tests, QA)
 int cluckShakeRequest{}; // Session drains it into camera.shake on the boom tick
 // Shared boss-hit damage path for the pressure attacks: the same
 // modifiers, in the same order, as the one-hit boss loop in step().
 void pressureHit(int i,int base) {
  auto& p=players[static_cast<std::size_t>(i)];
  int dmg=resistantDamage(soy[static_cast<std::size_t>(i)],base,false,false,false);
  dmg=std::min(80,dmg*damageScalePercent(encounterPartySize)/100);
  dmg=dmg*build[static_cast<std::size_t>(i)].bossDamagePercent/100*modifierTakenPercent/100;
  if(garlicMarkTicks>0 && garlicMarkCutsDamage) dmg=dmg*(100-garlicMarkCutPercent)/100;
  if(p.charging && build[static_cast<std::size_t>(i)].chargeShield) dmg=dmg*(100-build[static_cast<std::size_t>(i)].chargeShieldPercent)/100;
  dmg=applyGuard(dmg,i);
  if(reviveCoverActive[static_cast<std::size_t>(i)]) dmg=std::max(1,dmg/2);
  p.health=std::max(0,p.health-dmg); p.events|=32; cancelActions(i);
 }
 // AAA Wave 2 Slice 6: moving non-combat tutorial target & party-wide hit attribution
 bool targetMoves{false};
 bool targetReducedMotion{false};
 float targetX{0.f}, targetZ{-2.f};
 int lastTargetHitPlayer{-1}, lastTargetHitTicks{0};
 bool lastTargetHitCharged{false};
 std::array<int,12> targetHitCounts{};
 // AAA Wave 2 Slice 7: boss stagger choreography (threshold 100 -> 150-tick +30% damage window)
 int bossStaggerMeter{0};
 int bossStaggerTicks{0};
 void resetTargetStats() { targetX=0.f; targetZ=-2.f; lastTargetHitPlayer=-1; lastTargetHitTicks=0; lastTargetHitCharged=false; targetHitCounts.fill(0); }
 std::string targetHitCallout() const {
  if(lastTargetHitPlayer<0 || lastTargetHitPlayer>=12 || lastTargetHitTicks<=0) return "";
  std::string out="P"+std::to_string(lastTargetHitPlayer+1)+" HIT THE TARGET!";
  if(lastTargetHitCharged) out+=" (CHARGED!)";
  int scorers=0;
  for(int i=0;i<12;++i) if(targetHitCounts[static_cast<std::size_t>(i)]>0) ++scorers;
  if(scorers>=2) {
   out+=" | Hits:";
   for(int i=0;i<12;++i) {
    const int c=targetHitCounts[static_cast<std::size_t>(i)];
    if(c>0) out+=" P"+std::to_string(i+1)+"="+std::to_string(c);
   }
  }
  return out;
 }
 // The boss a lock-on aims at: the Golden Chicken in a combat arena, or the
 // regional boss the encounter publishes before each step.
 bool fightTargetValid{}; float fightTargetX{},fightTargetZ{};
 // A beaten boss is no target (review finding: rings and half-speed aim lingered on the results screen).
 bool fightTargetLive() const { return combat?boss.state!=BossState::Defeated:fightTargetValid; }
 // The regional encounter calls this when its boss is defeated: it stops stepping the arena,
 // so the per-player lock and aim must be cleared here or they would stay drawn.
 // R3 lock-on fix: ending a lock for ANY cause starts the per-player
 // re-lock cooldown. breakLock is the single funnel (expiry, damage,
 // dodge, toggle-off, target gone, downed, phase transition, and
 // endFightTarget all go through it), so the cooldown is never skipped.
 // Calling it on an unlocked player is a no-op: no cooldown starts.
 void breakLock(Player& p) { if(!p.lockedOn) return; p.lockedOn=false; p.lockTimerTicks=0; p.lockOverrideTicks=0; p.lockCooldownTicks=kLockRelockCooldownTicks; }
 // A boss phase transition breaks every player's lock at once, without
 // touching the fight target itself (unlike endFightTarget).
 void clearAllLocks() { for(auto& p:players) breakLock(p); }
 void endFightTarget() { fightTargetValid=false; for(auto& p:players) { breakLock(p); p.aiming=false; } }
 float fightTargetPosX() const { return combat?boss.x:(targetMoves?targetX:fightTargetX); }
 float fightTargetPosZ() const { return combat?boss.z:(targetMoves?targetZ:fightTargetZ); }
 float playerHalfWidth() const { return wideArena?kMarketPlayerHalfWidth:7.f; }
 float projectileHalfWidth() const { return wideArena?kMarketProjectileHalfWidth:8.f; }
 explicit Arena(bool enableCombat=false):combat(enableCombat),wideArena(enableCombat) { if(combat) targetHealth=600; for(int p=0;p<12;++p) { players[p].x=pad(p); players[p].z=padZ(p); if(combat) players[p].inventory=12; } }
 static float pad(int p) { return -4.5f+3.f*static_cast<float>(p%4); } // spawn columns: slots 0-3 keep -4.5/-1.5/1.5/4.5 exactly; slots 4-11 reuse the columns on further rows (padZ)
 static float padZ(int p) { return 3.5f-1.5f*static_cast<float>(p/4); } // spawn rows: 3.5 (slots 0-3), 2.0 (4-7), 0.5 (8-11)
 static constexpr int kSupplyCount=12;
 static float supplyX(int index) { return index<4?pad(index):index<8?(index%2==0?-5.f:5.f):(index%2==0?-9.2f:9.2f); }
 static float supplyZ(int index) { return index<4?3.5f:index<6?0.f:index<8?-3.f:index<10?2.f:-2.f; }
 bool nearSupply(float x,float z) const { for(int i=0;i<(wideArena?kSupplyCount:8);i++) { float dx=x-supplyX(i),dz=z-supplyZ(i); if(dx*dx+dz*dz<1.5625f) return true; } return false; }
 static float safe(float v) { return std::isfinite(v)?std::clamp(v,-1.f,1.f):0.f; }
 void setPresence(unsigned mask) { for(unsigned i=0;i<12;++i) players[i].present=(mask&(1u<<i))!=0; }
 int damageScaleFor(int i) const { return damageScalePercent(encounterPartySize)*build[static_cast<std::size_t>(i)].bossDamagePercent/100; }
 void cancelActions(int i) { props.cancelMove(i); auto& p=players[i]; p.charging=false; p.chargeTime=0; p.chargeTicks=0; p.chargeBlocked=true; p.dodgeTime=0; p.evading=false; p.reviveTicks=0; p.reviveTarget=-1; p.vx=p.vz=0; p.guarding=false; chargeStartTick[static_cast<std::size_t>(i)]=0; stackBroken[static_cast<std::size_t>(i)]=false; }
 void clearEvents() { for(auto& p:players) p.events=0; }
 // Batch B/A8: the latest pickup's actual delta while it is fresh
 // (60 ticks, one second), else 0. Unsigned tick arithmetic makes a
 // tick rewind (a new fight) read as stale, never as fresh.
 int freshPickupDelta(int i) const { if(i<0 || i>=12) return 0; const auto& p=players[static_cast<std::size_t>(i)]; return ticks-p.lastPickupTick<60? p.lastPickupDelta:0; }
 static bool hitTarget(float x,float z,float nx,float nz,float bx=0,float bz=-2) {
  const float dx=nx-x,dz=nz-z,den=dx*dx+dz*dz;
  const float t=den>0?std::clamp(((bx-x)*dx+(bz-z)*dz)/den,0.f,1.f):0.f;
  const float hx=x+dx*t-bx,hz=z+dz*t-bz;
  return hx*hx+hz*hz<=1.f;
 }
 void step(const std::array<Input,12>& inputs,Profiler* profiler=nullptr,bool separateFightTarget=false) {
  ++ticks;
  // Arena depth 5: a corrupt non-finite player position persisted
  // forever (every clamp passes NaN) and separation spread it to
  // healthy teammates. Repair to the spawn pad / default facing at
  // tick start; valid state is untouched.
  for(int i=0;i<12;++i) { auto& p=players[static_cast<std::size_t>(i)];
   if(!std::isfinite(p.x)) p.x=pad(i); if(!std::isfinite(p.z)) p.z=padZ(i);
   if(!std::isfinite(p.facingX)||!std::isfinite(p.facingZ)) { p.facingX=0; p.facingZ=-1; }
   if(!std::isfinite(p.dodgeX)) p.dodgeX=p.facingX; if(!std::isfinite(p.dodgeZ)) p.dodgeZ=p.facingZ;
   if(!std::isfinite(p.dodgeTime)||p.dodgeTime<0) p.dodgeTime=0;
   reviveHoldHp[static_cast<std::size_t>(i)]=p.health;
  }
  if(combat) { if(!std::isfinite(boss.x)) boss.x=0; if(!std::isfinite(boss.z)) boss.z=-2; }
  // Shop prop collision resolves against tick-start positions:
  // movement, separation, knockback, and pulls all block on entry
  // and never shove a player who started inside a footprint.
  std::array<float,12> shopPrevX{},shopPrevZ{};
  if(hasShopCollision()) for(int i=0;i<12;++i) { shopPrevX[static_cast<std::size_t>(i)]=players[static_cast<std::size_t>(i)].x; shopPrevZ[static_cast<std::size_t>(i)]=players[static_cast<std::size_t>(i)].z; }
  auto resolveShopProps=[&]() {
   if(!hasShopCollision()) return;
   for(int i=0;i<12;++i) {
    auto& p=players[static_cast<std::size_t>(i)];
    if(p.present) {
     resolveBossShopCollision(shopBossId,shopPrevX[static_cast<std::size_t>(i)],shopPrevZ[static_cast<std::size_t>(i)],p.x,p.z,0.32f,false,static_cast<unsigned>(i),openingShopLayout);
     clampPlayer(p.x,p.z,playerHalfWidth());
    }
   }
  };
  if(combat && !scalingLatched) {
   scalingLatched=true;
   int n=0;
   for(int i=0;i<12;++i) if(players[i].present && (companionMask&(1u<<static_cast<unsigned>(i)))==0) ++n;
   encounterPartySize=std::clamp(n,1,12);
   // Latch only a pristine fight (constructor HP 600). Fixtures and loaded
   // saves that preset targetHealth keep their value; the boss HP then stays
   // at whatever the fixture or record says.
   if(targetHealth==600 && n>0) { phaseMaxHealth=scalingHealthFor(goldenOpeningScaling(),n); targetHealth=phaseMaxHealth; }
  }
  // Living Arena: the Market is laid out for the boss phase, and a prop hit freezes the whole fight briefly (hit-stop).
  if(combat) { props.ensureLayout(boss.phase); if(props.hitStop>0) { --props.hitStop; return; } }
  if(lastTargetHitTicks>0) --lastTargetHitTicks;
  if(bossStaggerTicks>0) --bossStaggerTicks;
  if(!combat && targetMoves) {
   const float t=static_cast<float>(ticks);
   if(targetReducedMotion) {
    targetX=std::sin(t*0.010f)*1.4f;
    targetZ=-2.0f;
   } else {
    targetX=std::sin(t*0.025f)*3.2f;
    targetZ=-2.0f+std::sin(t*0.050f)*0.9f;
   }
  }
  // Charge-stack grouping (Batch G): derived ONCE per tick, BEFORE the
  // per-player loop, from positions/start-ticks as of the START of the
  // tick, so all releases this tick read the same groups and slot order
  // cannot change who gets the bonus. Two players releasing on the SAME
  // tick both get the bonus if grouped at tick start. One-tick
  // staleness is immaterial: positions move at most ~0.077 units/tick,
  // far below the 1.0 touching distance; a member who disconnects,
  // moves, or drops this tick leaves the group on the next tick.
  const ChargeStackGroups stackGroups=stackEnabled?chargeStackGroups(*this):ChargeStackGroups{};
  std::uint32_t presentMask=0u;
  std::uint32_t connectedMask=0u;
  for(int i=0;i<12;++i) {
   auto& p=players[i]; const auto& in=inputs[i];
   if(p.present) presentMask|=(1u<<static_cast<unsigned>(i));
   p.connected=p.present&&in.connected&&p.health>0;
   if(p.connected) connectedMask|=(1u<<static_cast<unsigned>(i));
   // R3 lock-on / L2 aim (DualSense build 1 + lock-on fix): fight-only.
   // The lock lasts kLockOnDurationTicks, then auto-clears; taking damage,
   // starting a dodge, or the fight target going away clears it early, and
   // every end starts a kLockRelockCooldownTicks cooldown before R3 can
   // lock again. Damage is detected by comparing health against the
   // previous tick: every damage source funnels through health, including
   // the encounter's between-step damage, so a lock broken by damage
   // clears on the first step after the damage lands. L2 suspends lock
   // facing (see below) but never breaks the lock and never pauses the
   // timer. The override counter resets on any tick the player cannot
   // aim (disconnected or stunned), so only continuous manual aim counts.
   if(p.lockCooldownTicks>0) --p.lockCooldownTicks;
   if(p.lockedOn) {
    if(p.health<p.lockPrevHealth) breakLock(p);
    else if(--p.lockTimerTicks<=0) breakLock(p);
   }
   p.lockPrevHealth=p.health;
   if(!fightTargetLive() || p.health<=0 || !p.present) breakLock(p);
   else if(p.connected && in.lockToggle && !in.cancel && p.stunTicks<=0) { // stun/cancel block the toggle like every other combat action (fight-feel depth 2)
    if(p.lockedOn) breakLock(p);
    else if(p.lockCooldownTicks<=0) { p.lockedOn=true; p.lockTimerTicks=kLockOnDurationTicks; p.lockOverrideTicks=0; }
   }
   if(!p.connected || p.stunTicks>0) p.lockOverrideTicks=0;
   p.aiming=p.connected && in.aimHold && fightTargetLive() && p.stunTicks<=0;
   if(p.stunImmuneTicks>0) --p.stunImmuneTicks;
   p.vx=p.vz=0;
   if(!p.connected) { cancelActions(i); continue; }
   if(p.stunTicks>0) { --p.stunTicks; if(soy[i]==Soy::Dialectic) --p.stunTicks; cancelActions(i); continue; }
   if(in.cancel) cancelActions(i);
   // Living Arena: a prop signature move locks the player (no walking, throwing or dodging) until it finishes.
   if(combat && propPlayerStep(*this,i,in.interact && !in.cancel,in.guard || in.fire || in.dodge || p.charging || p.dodgeTime>0)) { p.evading=false; p.guarding=false; continue; }
   p.guarding=in.guard && !in.cancel; // held input: braced this tick unless cancelled
   float x=safe(in.x),z=safe(in.z),len=(x==0.f && z==0.f)?0.f:std::sqrt(x*x+z*z);
   if(len>1) { x/=len; z/=len; }

   float ax=safe(in.aimX),az=safe(in.aimZ),aimLen=(ax==0.f && az==0.f)?0.f:std::sqrt(ax*ax+az*az);
   if(aimLen>.15f) { p.facingX=ax/aimLen; p.facingZ=az/aimLen; }
   else if(len>.15f) { const float n=(len<=1.f)?len:std::sqrt(x*x+z*z); p.facingX=x/n; p.facingZ=z/n; }
   // Sustained manual aim breaks the lock: kLockOverrideBreakTicks
   // consecutive ticks with the right stick past kLockStickOverride. A
   // flick past it only overrides facing for that tick; the counter
   // resets the moment the stick centers (or the player disconnects or
   // is stunned, handled in the early block above). Manual aim under
   // L2 never counts: the Field Manual promises holding L2 aims by
   // hand without breaking the lock, so the sanctioned aim resets the
   // counter instead of feeding it (fight-feel depth 2; before this,
   // L2 plus a deflected stick broke the lock at 30 ticks).
   if(p.lockedOn) {
    if(aimLen>kLockStickOverride && !p.aiming) { if(++p.lockOverrideTicks>=kLockOverrideBreakTicks) breakLock(p); }
    else p.lockOverrideTicks=0;
   }
   if(p.lockedOn && !p.aiming && aimLen<=kLockStickOverride) { // locked: face the boss unless L2 holds aim or the right stick aims by hand
    const float tx=fightTargetPosX()-p.x,tz=fightTargetPosZ()-p.z,td=std::sqrt(tx*tx+tz*tz);
    if(td>.05f) { p.facingX=tx/td; p.facingZ=tz/td; }
   }
   p.dodgeCooldown=std::max(0.f,p.dodgeCooldown-kStep);
   if(in.dodge && !in.cancel && p.dodgeTime<=0 && p.dodgeCooldown<=0) {
    breakLock(p); // a dodge breaks the lock the tick it starts
    const float n=std::sqrt(x*x+z*z);
    p.dodgeX=n>.15f?x/n:p.facingX; p.dodgeZ=n>.15f?z/n:p.facingZ;
    p.dodgeTime=soy[i]==Soy::Midnight?.25f:.18f; p.dodgeCooldown=(soy[i]==Soy::Light?.55f:.65f)*static_cast<float>(build[i].dodgeCooldownPercent)/100.f*(shopBuffKind==1?.85f:1.f); p.events|=8;
    if(soy[i]==Soy::Harmony && stackEnabled && p.charging) stackBroken[static_cast<std::size_t>(i)]=true; // Harmony keeps the charge across a dodge, but the dodge moves: the member drops from the stack (bonus-only break) while the solo charge survives. Non-Harmony cancels the charge below, which drops the member by itself.
    if(soy[i]!=Soy::Harmony) { p.charging=false; p.chargeTime=0; p.chargeTicks=0; } p.chargeBlocked=true;
    if(build[i].dodgeCuresPoison && !(combat && boss.phase==3) && p.poisonDoses>0) { --p.poisonDoses; p.events|=16384; grantMastery(i,kTechBlanchAndShock); if(build[i].masteryPoisonImmunity>0) p.poisonImmuneTicks=build[i].masteryPoisonImmunity; }
    grantMastery(i,kTechWokHei); grantMastery(i,kTechNoodleHydration);
   }
   const float walkSpeed=(soy[i]==Soy::Light?4.6f:soy[i]==Soy::Hearth?3.6f:4.f)*static_cast<float>(build[i].walkPercent)/100.f*(shopBuffKind==1?1.15f:1.f);
   const float dodgeSpeed=10.f*(build[i].wokHei?1.25f:1.f)*(1.f+static_cast<float>(build[i].masteryDodgeSpeed)/100.f);
   const float aimedWalk=p.aiming?walkSpeed*kAimWalkFactor:walkSpeed;
   p.vx=p.dodgeTime>0?p.dodgeX*dodgeSpeed:x*aimedWalk; p.vz=p.dodgeTime>0?p.dodgeZ*dodgeSpeed:z*aimedWalk;
   p.x=std::clamp(p.x+p.vx*kStep,-playerHalfWidth(),playerHalfWidth()); p.z=std::clamp(p.z+p.vz*kStep,-4.5f,5.f);
   p.evading=p.dodgeTime>0;
   p.dodgeTime=std::max(0.f,p.dodgeTime-kStep);
   if(!in.charge) p.chargeBlocked=false;
   bool released=false,fullCharge=false; float power=0; int damage=10;
   if(!p.chargeBlocked && p.dodgeTime<=0 && !in.cancel) {
    if(in.charge && (p.inventory>0 || domainActive)) {
     const bool wasCharging=p.charging;
     p.charging=true; const int beforeEff=std::min(60,p.chargeTicks*build[i].chargePercent/100); p.chargeTicks=std::min(60,p.chargeTicks+((soy[i]==Soy::Convection&&(ticks%2u)==0)?2:1)); p.chargeTime=static_cast<float>(std::min(60,p.chargeTicks*build[i].chargePercent/100))/60.f; // fight readability depth 3: the bar reads EFFECTIVE charge (the fullCharge derivation), so a Technique build's bar fills when the charge-ready event fires, not at 60 raw ticks; baseline chargePercent 100 unchanged
     if(stackEnabled) { // charge-stack start edge: the false->true transition records the start tick; a charge started while walking never joins a stack, even if the player stops right after.
      if(!wasCharging) { chargeStartTick[static_cast<std::size_t>(i)]=ticks; stackBroken[static_cast<std::size_t>(i)]=false; }
      else if(chargeStartTick[static_cast<std::size_t>(i)]==0) chargeStartTick[static_cast<std::size_t>(i)]=ticks; // lazy seed: a restored charging player (host round-trip) counts as starting "now", so a restored stack re-forms if all members are still charging and touching
      if(std::abs(safe(in.x))>=kChargeStackStillAxis || std::abs(safe(in.z))>=kChargeStackStillAxis) stackBroken[static_cast<std::size_t>(i)]=true; // stillness is STICK INPUT, not position: separation, black-hole pull, and grab/QTE throws move the body without breaking the stack
     }
     if(beforeEff<60 && std::min(60,p.chargeTicks*build[i].chargePercent/100)==60) p.events|=16;
    } else if(p.charging && !p.guarding && (p.inventory>0 || domainActive)
              && std::any_of(eggs.begin(),eggs.end(),[](const auto& e){ return !e.active; })) { released=true; const int effCharge=std::min(60,p.chargeTicks*build[i].chargePercent/100); power=static_cast<float>(effCharge)/60.f; damage=10+effCharge/3; fullCharge=effCharge>=60; p.charging=false; p.chargeTime=0; p.chargeTicks=0; chargeStartTick[static_cast<std::size_t>(i)]=0; stackBroken[static_cast<std::size_t>(i)]=false; } // a release the throw cannot honour yet is deferred, never lost: guarding (the original case), empty hands, or a full egg array all keep the charge until the egg can leave, then it leaves on its own (fight-feel depth 2; before this, releasing into a full array silently ate the charge). Releasing inside the 13-tick throw cooldown still loses the charge: deferring that case moved HOST_BENCH_CHECKSUM 3521 to 2799, so it is recorded for Boss ack with the input-buffering decision (PR #64), not shipped.
   }
   p.pickupCooldown=std::max(0.f,p.pickupCooldown-kStep);
   p.throwCooldown=std::max(0.f,p.throwCooldown-kStep);
   if(p.refillTicks>0) --p.refillTicks;
   const float dx=p.x-pad(i),dz=p.z-padZ(i);
   // Collect at a supply pile reloads kEggStackTake=5 base eggs in any boss fight (RT-10).
   // Regional fights still allow passive pickup at piles and the player's pad.
   const bool collect=in.collect && !in.cancel;
   const bool manualReload=(combat || regionalBossFight) && collect;
   const int pickupCap=combat?24:8;
   const bool pickupReady=manualReload?p.refillTicks==0:!combat && p.pickupCooldown<=0;
   if(!domainActive && p.inventory<pickupCap && pickupReady &&
      (nearSupply(p.x,p.z) || (!combat && dx*dx+dz*dz<1.f))) {
    const int beforePickup=p.inventory;
    p.inventory=std::min(pickupCap,p.inventory+kEggStackTake+build[i].pickupBonus);
    p.lastPickupDelta=p.inventory-beforePickup;
    p.lastPickupTick=ticks;
    p.pickupCooldown=(combat?.25f:1.f)*(build[i].miseEnPlace?.75f:1.f)*(1.f-static_cast<float>(build[i].masteryPickupCooldown)/100.f);
    if(manualReload) p.refillTicks=15;
    p.events|=1;
    grantMastery(i,kTechMiseEnPlace); grantMastery(i,kTechKaedama);
    if(build[i].healOnPickup>0) { const int beforeHeal=p.health; p.health=std::min(build[i].maxHealth,p.health+build[i].healOnPickup); reviveHoldHp[static_cast<std::size_t>(i)]+=std::max(0,p.health-beforeHeal); }
   }
   if((released || (in.fire && !p.charging)) && !in.cancel && !p.guarding && p.dodgeTime<=0 && (p.inventory>0 || domainActive) && p.throwCooldown<=0) for(auto& e:eggs) if(!e.active) { // no egg leaves a guarding hand
    const float speed=(12+6*power)*static_cast<float>(build[i].eggSpeedPercent)/100.f;
    int dmg=eggDamage(soy[i],damage)*build[i].eggDamagePercent/100;
    if(shopBuffKind==2 && power>0.f) dmg=dmg*115/100; // ChargedThrow shop buff: charged eggs only, tap throws unchanged
    if(fullCharge) { if(build[i].tareReduction) dmg=dmg*125/100; if(build[i].masteryChargedDamage>0) dmg=dmg*(100+build[i].masteryChargedDamage)/100; if(build[i].darkTare) dmg=dmg*(100+build[i].synergyBonus(15))/100; if(build[i].grandEmulsion) dmg=dmg*(100+build[i].synergyBonus(25))/100; if(build[i].heavyNoodle) dmg=dmg*115/100; if(build[i].heavyMiso) dmg=dmg*(100+build[i].synergyBonus(15))/100; if(build[i].pressureDouble) dmg*=2; }
    e={p.x,p.z,p.facingX*speed,p.facingZ*speed,0,i,true,dmg}; e.fullCharge=fullCharge; e.stacked=stackGroups.groupSize[static_cast<std::size_t>(i)]>=2; // charge-stack: the egg is stacked iff its releaser was grouped at tick start; stored damage is unchanged (hit-time placement only)
    if(combat) { float targetDX=boss.x-p.x,targetDZ=boss.z-p.z; e.targetHeight=.9f+boss.height; e.travelTime=std::clamp(std::sqrt(targetDX*targetDX+targetDZ*targetDZ)/speed,.1f,2.f); }
    if(!domainActive) { --p.inventory; if(fullCharge && build[i].pressureDouble && p.inventory>0) --p.inventory; } p.throwCooldown=.2f; p.events|=2; break;
   }
  }
  // Player separation runs in combat arenas and in regional fights
  // (separateParty, set by the encounter): the same 0.64 rule in both,
  // so two players can never share a spot in any fight and their
  // overhead numbers can never overlap. The practice/tutorial arena
  // leaves separateParty false. A grounded regional boss supplies its
  // fight target so the same loop resolves both collision constraints.
  if(combat || separateParty) { ProfileSpan collision(profiler,ProfileMetric::Collision);
   int active[12]; int activeCount=0;
   for(int i=0;i<12;i++) if(players[i].connected && !players[i].evading) active[activeCount++]=i;
   const bool regionalBody=separateFightTarget && fightTargetValid;
   const bool checkBoss=regionalBody || (targetHealth>0 && boss.height<=.6f);
   const float bodyX=regionalBody?fightTargetX:boss.x;
   const float bodyZ=regionalBody?fightTargetZ:boss.z;
   if(activeCount>0 && (checkBoss || activeCount>1)) {
    const float hw=playerHalfWidth();
    for(int pass=0;pass<12;++pass) {
     bool moved=false;
     for(int ai=0;ai<activeCount;ai++) {
      auto& p=players[active[ai]];
      if(checkBoss) {
       const float ox=p.x,oz=p.z;
       separateBoss(p.x,p.z,bodyX,bodyZ,hw);
       if(p.x!=ox || p.z!=oz) moved=true;
      }
      for(int aj=ai+1;aj<activeCount;aj++) {
       auto& q=players[active[aj]];
       const float ox=p.x,oz=p.z,qx=q.x,qz=q.z;
       separatePlayers(p.x,p.z,q.x,q.z,hw);
       if(p.x!=ox || p.z!=oz || q.x!=qx || q.z!=qz) moved=true;
      }
     }
     if(!moved) break;
    }
   }
  }
  resolveShopProps(); // separation may push a player into furniture; block the entry
  // A short, bounded sidestep reacts to an approaching projectile. No
  // evasion during telegraphs, execution or recovery: committed attacks
  // and recovery remain reliable punish windows, with unchanged hitboxes.
  // W2-6: 128-slot egg pool tracked with two 64-bit masks so 8-12 player fights
  // never silently drop throws while preserving O(active) bit-scan iteration.
  std::array<std::uint64_t,2> activeEggMask{};
  for(std::size_t ei=0;ei<eggs.size();++ei) {
   if(eggs[ei].active) activeEggMask[ei>>6]|=(1ull<<(ei&63u));
  }
  const bool mobileWindup=boss.state==BossState::Telegraph && boss.timer>30 && (boss.attack==BossAttack::Fire || boss.attack==BossAttack::Electric || boss.attack==BossAttack::BurntEgg);
  if((activeEggMask[0]|activeEggMask[1]) && combat && targetHealth>0 && ticks%72u<24u && (boss.state==BossState::Approach || boss.state==BossState::Flight || mobileWindup)) {
   bool sidestepped=false;
   for(std::size_t word=0;word<2 && !sidestepped;++word)
   for(std::uint64_t em=activeEggMask[word];em;em&=(em-1ull)) {
    const auto& e=eggs[(word<<6)+static_cast<std::size_t>(std::countr_zero(em))];
    const float speed2=e.vx*e.vx+e.vz*e.vz;
    if(speed2<.01f) continue;
    const float t=((boss.x-e.x)*e.vx+(boss.z-e.z)*e.vz)/speed2;
    if(t<.08f || t>.45f || GoldenChicken::distance2(boss.x,boss.z,e.x+e.vx*t,e.z+e.vz*t)>1.44f) continue;
    const float speed=std::sqrt(speed2),sx=-e.vz/speed*.14f,sz=e.vx/speed*.14f;
    const float side=(boss.x+sx<GoldenChicken::kMinX || boss.x+sx>GoldenChicken::kMaxX || boss.z+sz<GoldenChicken::kMinZ || boss.z+sz>GoldenChicken::kMaxZ)?-1.f:1.f;
    boss.x=std::clamp(boss.x+side*sx,GoldenChicken::kMinX,GoldenChicken::kMaxX);
    boss.z=std::clamp(boss.z+side*sz,GoldenChicken::kMinZ,GoldenChicken::kMaxZ);
    sidestepped=true; break; // One movement per simulation tick, independent of egg count.
   }
  }
  for(std::size_t word=0;word<2;++word)
  for(std::uint64_t em=activeEggMask[word];em;em&=(em-1ull)) {
   auto& e=eggs[(word<<6)+static_cast<std::size_t>(std::countr_zero(em))];
   // Arena depth 5: a corrupt owner indexed build/soy/players out of
   // bounds on hit and ricochet (UBSan bool load); a non-finite egg
   // never lands. Both fail closed: the egg leaves play, no damage.
   if(e.owner<0||e.owner>=12||!std::isfinite(e.x)||!std::isfinite(e.z)||!std::isfinite(e.vx)||!std::isfinite(e.vz)||!std::isfinite(e.age)||!std::isfinite(e.targetHeight)||!std::isfinite(e.travelTime)) { e.active=false; continue; }
   const float nx=e.x+e.vx*kStep,nz=e.z+e.vz*kStep;
   const float nextHeight=e.heightAt(e.age+kStep);
   if(combat && boss.orbitBlocks(nx,nz)) { e.active=false; ++boss.telemetry.eggsBlocked; continue; } // Golden Egg Orbit intercepts the throw
   const float tx=combat?boss.x:(targetMoves?targetX:0.f);
   const float tz=combat?boss.z:(targetMoves?targetZ:-2.f);
   if(targetHealth>0 && hitsChicken3D({e.x,e.heightAt(e.age),e.z},{nx,nextHeight,nz},tx,tz,combat?boss.height:0)) {
    int hitDmg=(e.stacked?e.damage*3/2:e.damage)*modifierDealtPercent/100;
    if(teamSetupBonusPercent>0 && e.owner!=teamSetupCreator) { hitDmg=hitDmg*(100+teamSetupBonusPercent)/100; teamSetupBonusPercent=0; teamSetupCreator=-1; }
    if(combat && combatJuiceEnabled) {
     if(bossStaggerTicks>0) {
      hitDmg=hitDmg*130/100;
     } else {
      bossStaggerMeter+=e.fullCharge?30:10;
      if(bossStaggerMeter>=100) { bossStaggerMeter=0; bossStaggerTicks=150; }
     }
    }
    targetHealth=std::max(0,targetHealth-hitDmg);
    if(!combat && e.owner>=0 && e.owner<12) {
     lastTargetHitPlayer=e.owner;
     lastTargetHitTicks=90;
     lastTargetHitCharged=e.fullCharge;
     if(targetHitCounts[static_cast<std::size_t>(e.owner)]<100000) ++targetHitCounts[static_cast<std::size_t>(e.owner)];
    }
    if(combatJuiceEnabled) { bossHitFlashTicks=6; if(e.fullCharge && hitStopTicks==0) hitStopTicks=3; } /* charge-stack hit-time 1.5x (integer math, truncation); flat bonuses below stay unmultiplied */ if(e.fullCharge && soy[static_cast<std::size_t>(e.owner)]==Soy::OpenBroth) targetHealth=std::max(0,targetHealth-5); const auto& ob=build[static_cast<std::size_t>(e.owner)]; if(combat) { if(ob.spicyMiso) { const float odx=players[static_cast<std::size_t>(e.owner)].x-boss.x,odz=players[static_cast<std::size_t>(e.owner)].z-boss.z; if(odx*odx+odz*odz<=9.f) targetHealth=std::max(0,targetHealth-ob.synergyBonus(5)); } if(e.fullCharge && ob.thunderingShoyu) targetHealth=std::max(0,targetHealth-ob.synergyBonus(5)); if(e.fullCharge && ob.garlicMark) { if(garlicMarkTicks>0) targetHealth=std::max(0,targetHealth-3); garlicMarkTicks=180; garlicMarkCutsDamage=ob.midnightTonkotsu; garlicMarkCutPercent=ob.synergyBonus(10); } if(ob.chiliBurn) { if(burnTicks<=0) burnTick=0; burnTicks=180; burnDamage=ob.smokedInferno?1+ob.synergyBonus(1):1; } /* a new hit refreshes the 3 s burn but keeps its half-second rhythm; resetting burnTick here meant hits faster than every 30 ticks (throw cooldown is 12) starved the burn to zero */ }
    // Mastery XP: a hit on a valid target (the boss) is a meaningful use.
    // Charged hits train Pressure Extraction and Tare Reduction; any hit
    // trains Chintan Clarification; a bounced hit trains Noodle Fold; a hit
    // with an active synergy trains Double Soup and Ajitama Equilibrium.
    // Charging against empty space earns nothing (no impact, no grant).
    if(e.fullCharge) { grantMastery(e.owner,kTechPressureExtraction); grantMastery(e.owner,kTechTareReduction); }
    grantMastery(e.owner,kTechChintanClarification);
    if(e.bounced) grantMastery(e.owner,kTechNoodleFold);
    if(ob.darkTare || ob.spicyMiso || ob.thunderingShoyu || ob.grandEmulsion || ob.midnightTonkotsu || ob.smokedInferno) { grantMastery(e.owner,kTechDoubleSoup); grantMastery(e.owner,kTechAjitamaEquilibrium); }
    players[e.owner].events|=4; e.active=false; }
   e.x=nx; e.z=nz; e.age+=kStep;
   if(nextHeight<.15f || e.age>=2) e.active=false;
   else if(std::abs(e.x)>projectileHalfWidth() || std::abs(e.z)>6) { const auto& ob=build[static_cast<std::size_t>(e.owner)]; if(ob.ricochet && !e.bounced) { if(std::abs(e.x)>projectileHalfWidth()) e.vx=-e.vx; if(std::abs(e.z)>6) e.vz=-e.vz; e.bounced=true; if(ob.masteryRicochetDamage>0) e.damage=std::min(kMaxEggDamage,e.damage*(100+ob.masteryRicochetDamage)/100); /* ricochet-434: stored damage never exceeds the checkpoint bound (400); hit-time bonuses still apply on top */ e.x=std::clamp(e.x,-projectileHalfWidth(),projectileHalfWidth()); e.z=std::clamp(e.z,-6.f,6.f); } else e.active=false; }
  }
  if(combat) {
   if(targetHealth<=0 && boss.state!=BossState::Transition && boss.state!=BossState::Defeated) {
    if(boss.phase==1 && finalPhase>=2) { boss.beginTransition(2); clearAllLocks(); burnTicks=0; burnTick=0; garlicMarkTicks=0; garlicMarkCutsDamage=false; targetHealth=phaseMaxHealth; for(auto& e:eggs) e.active=false; for(auto& p:players) if(p.present) p.events|=2048; }
    else if(boss.phase==2 && finalPhase>=3) { boss.beginTransition(3); clearAllLocks(); burnTicks=0; burnTick=0; garlicMarkTicks=0; garlicMarkCutsDamage=false; targetHealth=phaseMaxHealth; for(auto& e:eggs) e.active=false; for(auto& p:players) if(p.present) p.events|=2048; }
    else { if(boss.state!=BossState::Defeated) defeatTick=ticks; if(boss.phase==3) poltriumphDefeated=true; boss.defeat(); for(auto& p:players) { if(boss.phase!=3) { p.poisonDoses=0; p.poisonTicks=0; } } return; }
   }
   boss.enraged=targetHealth<=phaseMaxHealth/4; // final scream / terrible geometry
   std::array<CombatantView,12> views{};
   for(int i=0;i<12;++i) views[i]={players[i].x,players[i].z,players[i].connected,players[i].evading,players[i].health};
   const float previousHeight=boss.height;
   const BossState stateBeforeBossStep=boss.state;
   boss.pressureAttacks=chickenPressureEnabled;
   if(!props.bossHeld(ticks)) { ProfileSpan ai(profiler,ProfileMetric::BossAi); boss.step(views); } // pinned or reaching: it stands; slowed: every other tick
   if(stateBeforeBossStep==BossState::Transition && boss.state!=BossState::Transition) clearAllLocks(); // phase transition completed inside boss.step: every lock breaks
   // Ground impact is feedback for the party, independent of taking damage.
   const bool groundImpact=boss.ringImpact || (previousHeight>.05f && boss.height<=.05f)
    || (boss.impact && (boss.attack==BossAttack::Dive || boss.attack==BossAttack::Thunderclap || boss.attack==BossAttack::Teleport || boss.attack==BossAttack::EchoCluck || boss.attack==BossAttack::PhoenixDive));
   if(groundImpact) for(auto& p:players) if(p.connected) p.events|=32768u;
   for(std::uint32_t cm=connectedMask;cm;cm&=(cm-1u)) {
    const int i=std::countr_zero(cm); auto& p=players[i];
    const bool trappedByFirstPulse=boss.attack==BossAttack::Scream && boss.elapsed==30 && p.stunTicks>0;
    if(!props.bossPinned() && p.connected && !p.evading && !trappedByFirstPulse && p.reviveProtectionTicks==0 && (boss.hitMask&(1u<<i))==0 && !(boss.ringImpact && (boss.ringDodgeMask&(1u<<i))!=0) && boss.danger(p.x,p.z)) {
     int bossDmg=resistantDamage(soy[i],boss.damage(),boss.attack==BossAttack::Fire||boss.attack==BossAttack::BurntEgg,boss.attack==BossAttack::Electric,boss.attack==BossAttack::PinballPeck||boss.attack==BossAttack::SpiralPeck);
     // More players bring greater attack pressure, not another HP increase.
     // Latch the party size for this fight; losing a teammate does not lower it.
     bossDmg=std::min(80,bossDmg*damageScalePercent(encounterPartySize)/100);
     bossDmg=bossDmg*build[i].bossDamagePercent/100*modifierTakenPercent/100; if(garlicMarkTicks>0 && garlicMarkCutsDamage) bossDmg=bossDmg*(100-garlicMarkCutPercent)/100; if(p.charging && build[i].chargeShield) bossDmg=bossDmg*(100-build[i].chargeShieldPercent)/100; bossDmg=applyGuard(bossDmg,i); if(reviveCoverActive[static_cast<std::size_t>(i)]) bossDmg=std::max(1,bossDmg/2);
     // A friend standing on the boss, not charging, draws the hit off a cook who is charging a throw. Same job as the regional encounter path.
     if(bossDmg>1 && p.charging) {
      const float victimD=(p.x-boss.x)*(p.x-boss.x)+(p.z-boss.z)*(p.z-boss.z);
      for(int c=0;c<12;++c) if(c!=i) {
       const auto& cover=players[c];
       if(!cover.connected || cover.health<=0 || cover.charging) continue;
       const float dx=cover.x-boss.x,dz=cover.z-boss.z,cd=dx*dx+dz*dz;
       if(cd<=4.84f && cd<victimD) { bossDmg=std::max(1,bossDmg/2); break; }
      }
     }
     p.health=std::max(0,p.health-bossDmg); p.events|=32; boss.hitMask|=1u<<i; if(p.charging && build[i].chargeShield) grantMastery(i,kTechBrothEmulsification); grantMastery(i,kTechChashuBraise);
     if(boss.attack==BossAttack::Cluck) p.events|=64;
     if(boss.attack==BossAttack::Scream) p.events|=512;
     if(boss.attack==BossAttack::Teleport) p.events|=1024;
     cancelActions(i);
     if(boss.attack==BossAttack::Electric && soy[i]==Soy::Static) { p.chargeTicks=60; p.chargeTime=1.f; }
     if(boss.stuns() && p.health>0 && p.stunImmuneTicks==0) { p.stunTicks=(soy[i]==Soy::White?27:45)*build[i].stunPercent/100; p.stunImmuneTicks=soy[i]==Soy::Resonant?300:150; }
     if(boss.poisons() && (p.health>0 || boss.phase==3) && (p.poisonImmuneTicks==0 || boss.phase==3)) { p.poisonDoses=std::min(soy[i]==Soy::Antivenom?1:2,p.poisonDoses+1); p.events|=4096; }
     if(boss.grabs() && p.health>0) { // thrown 4 units away; smooth 14-tick arc when combatJuiceEnabled
      const float grabThrow=soy[i]==Soy::Storm?2.f:4.f;
      if(combatJuiceEnabled) {
       grabArcTicks[static_cast<std::size_t>(i)]=14;
       grabArcVx[static_cast<std::size_t>(i)]=boss.directionX*(grabThrow/14.f);
       grabArcVz[static_cast<std::size_t>(i)]=boss.directionZ*(grabThrow/14.f);
      } else {
       p.x=std::clamp(p.x+boss.directionX*grabThrow,-playerHalfWidth(),playerHalfWidth()); p.z=std::clamp(p.z+boss.directionZ*grabThrow,-4.5f,5.f);
      }
      p.events|=8192;
      if(p.poisonDoses>=2) for(int j=0;j<12;j++) if(j!=i && players[j].connected && players[j].health>0 && players[j].poisonDoses==0) { float dx=players[j].x-p.x,dz=players[j].z-p.z; if(dx*dx+dz*dz<=1.f) { players[j].poisonDoses=1; players[j].events|=4096; } }
     }
    }
   }
  }

  if(combat && chickenPressureEnabled) stepChickenPressure(*this);
  if(combat) for(auto& f:boss.fireballs) if(f.active) {
   for(std::uint32_t cm=connectedMask;cm;cm&=(cm-1u)) {
    const int i=std::countr_zero(cm); auto& p=players[i];
    if(!p.connected || p.health<=0 || p.evading || p.reviveProtectionTicks>0) continue;
    float dx=f.x-f.previousX,dz=f.z-f.previousZ,den=dx*dx+dz*dz;
    float t=den>0?std::clamp(((p.x-f.previousX)*dx+(p.z-f.previousZ)*dz)/den,0.f,1.f):0;
    if(GoldenChicken::distance2(p.x,p.z,f.previousX+dx*t,f.previousZ+dz*t)>.36f) continue;
    int damage=resistantDamage(soy[i],30,true,false,false);
    damage=damage*damageScalePercent(encounterPartySize)/100;
    damage=damage*build[i].bossDamagePercent/100*modifierTakenPercent/100;
    if(garlicMarkTicks>0 && garlicMarkCutsDamage) damage=damage*(100-garlicMarkCutPercent)/100;
    if(p.charging && build[i].chargeShield) damage=damage*(100-build[i].chargeShieldPercent)/100;
    damage=applyGuard(damage,i);
    if(reviveCoverActive[static_cast<std::size_t>(i)]) damage=std::max(1,damage/2);
    p.health=std::max(0,p.health-damage); p.events|=32; cancelActions(i); f.active=false; break;
   }
  }
  if(combat && boss.blackHoleActive) for(std::uint32_t cm=connectedMask;cm;cm&=(cm-1u)) {
   const int i=std::countr_zero(cm); auto& p=players[i]; // black hole: a small gravity well (Phase 2) pulls players toward it; dodge twice to escape
   if(!p.connected || p.health<=0) continue;
   float dx=boss.blackHoleX-p.x,dz=boss.blackHoleZ-p.z,d2=dx*dx+dz*dz;
   const float wellR=boss.blackHoleRadius(); // 3.0 unhardened (unchanged), 6.0 in the hardened opening fight
   if(d2<=wellR*wellR && d2>0.0001f) { float dd=std::sqrt(d2); const float pull=boss.pressureAttacks?std::min(boss.blackHolePullAt(dd),dd):boss.blackHolePullAt(dd); /* hardened: never overshoot the center */ p.x=std::clamp(p.x+dx/dd*pull,-playerHalfWidth(),playerHalfWidth()); p.z=std::clamp(p.z+dz/dd*pull,-4.5f,5.f); }
  }
  if(combat) propWorldStep(*this); // launched props, the Chicken's reach and throw, burning stalls
  if(combat) { // garlic mark and chili burn tick down; the burn deals damage every 30 ticks
   if(garlicMarkTicks>0) { --garlicMarkTicks; if(garlicMarkTicks==0) garlicMarkCutsDamage=false; }
   if(burnTicks>0) { --burnTicks; if(++burnTick>=30) { burnTick=0; if(targetHealth>0) targetHealth=std::max(0,targetHealth-burnDamage); } }
  }
  if(combat) for(std::uint32_t cm=connectedMask;cm;cm&=(cm-1u)) {
   const int i=std::countr_zero(cm); auto& p=players[i]; // ash hazards: 8 damage per 30 ticks standing in flame
   if(!p.connected || p.health<=0) continue;
   if(hazardCooldown[i]>0) --hazardCooldown[i];
   if(p.poisonImmuneTicks>0) --p.poisonImmuneTicks;
   {
    int* mc=masteryCooldown[static_cast<std::size_t>(i)].data();
#if defined(__ARM_NEON) || defined(__aarch64__)
    // Round 5: Zero-branch NEON 13-element cooldown decrement; skips L1D write-back when all 0!
    const int32x4_t c0=vld1q_s32(mc), c1=vld1q_s32(mc+4), c2=vld1q_s32(mc+8);
    if(vmaxvq_u32(vreinterpretq_u32_s32(vorrq_s32(vorrq_s32(c0,c1),c2)))!=0u) {
     const int32x4_t vOne=vdupq_n_s32(1), vZero=vdupq_n_s32(0);
     vst1q_s32(mc,   vmaxq_s32(vsubq_s32(c0,vOne),vZero));
     vst1q_s32(mc+4, vmaxq_s32(vsubq_s32(c1,vOne),vZero));
     vst1q_s32(mc+8, vmaxq_s32(vsubq_s32(c2,vOne),vZero));
    }
    if(mc[12]>0) --mc[12];
#else
    for(int t=0;t<13;t++) if(mc[t]>0) --mc[t];
#endif
   }
   const bool flame=boss.flameContact(p.x,p.z,ticks) && !p.evading && p.reviveProtectionTicks==0;
   bool inHazard=flame,inPoison=false,inNonFresh=flame;
   for(int h=0;h<4;++h) if(boss.hazardActive[h]) { float dx=p.x-boss.hazardX[h],dz=p.z-boss.hazardZ[h]; if(dx*dx+dz*dz<=1.44f) { inHazard=true; if(boss.hazardPoison[h]) inPoison=true; if(!boss.hazardFresh[h]) inNonFresh=true; } }
   // A pool does not damage on the tick it is planted (the Peck that
   // plants it already dealt its damage); the player gets a tick to step out.
   if(inHazard && inNonFresh && hazardCooldown[i]<=0) { if(flame) {
    int damage=resistantDamage(soy[i],12,true,false,false);
    damage=damage*damageScalePercent(encounterPartySize)/100;
    damage=damage*build[i].bossDamagePercent/100*modifierTakenPercent/100;
    if(garlicMarkTicks>0 && garlicMarkCutsDamage)damage=damage*(100-garlicMarkCutPercent)/100;
    if(p.charging && build[i].chargeShield)damage=damage*(100-build[i].chargeShieldPercent)/100;
    damage=applyGuard(damage,i);
    p.health=std::max(0,p.health-damage);cancelActions(i);
   } else if(inPoison) { p.poisonDoses=std::min(soy[i]==Soy::Antivenom?1:2,p.poisonDoses+1); p.events|=4096; p.health=std::max(0,p.health-4); } else { p.health=std::max(0,p.health-(soy[i]==Soy::Hearth?4:8)); if(boss.phase==3) {p.poisonDoses=std::min(2,p.poisonDoses+1);p.events|=4096;} } p.events|=32; hazardCooldown[i]=30; if(p.health==0) { if(!(combat && boss.phase==3)) p.poisonDoses=0; cancelActions(i); } }
  }
  for(auto& p:players) if(p.reviveProtectionTicks>0) --p.reviveProtectionTicks;
  for(std::uint32_t pm=presentMask;pm;pm&=(pm-1u)) {
   const int i=std::countr_zero(pm); auto& p=players[i]; // poison: 1 HP per dose every 30 ticks until cured; contagious at 2 doses. Phase 3 (F1): ungated from combat-only so regional poison (Census Red Tape, Truffle Aromatic Overload) actually ticks; the encounter caps regional doses at 1, so contagion stays combat-only in practice.
   if(!combat && p.connected && p.health>0 && p.poisonImmuneTicks>0) --p.poisonImmuneTicks; // regional immunity ticks down here (the combat path decrements it in the ash-hazard block above); without this a dodge-cure would grant permanent regional immunity.
   if(!p.present || !p.connected || p.health<=0 || p.poisonDoses==0) { if(p.poisonDoses==0) poisonAgeTicks[static_cast<std::size_t>(i)]=0; continue; } // D1: a disconnected player's poison neither ticks nor spreads, matching every other damage path; doses stay intact and resume on reconnect, so a dropped controller can never record an unfair defeat.
   if(!combat && ++poisonAgeTicks[static_cast<std::size_t>(i)]>=kRegionalPoisonTicks) { p.poisonDoses=0; p.poisonTicks=0; poisonAgeTicks[static_cast<std::size_t>(i)]=0; continue; } // regional dose expires (balance pass 2026-12-09); combat poison never expires
   if(++p.poisonTicks>=30) { p.poisonTicks=0; if(soy[i]!=Soy::Garlic || ((ticks/30u)&1u)!=0) { const int beforeDrain=p.health; p.health=std::max(0,p.health-p.poisonDoses); reviveHoldHp[static_cast<std::size_t>(i)]-=beforeDrain-p.health; p.events|=32; } if(p.health==0) { if(!(combat && boss.phase==3)) p.poisonDoses=0; cancelActions(i); } }
   if(combat && p.poisonDoses>=2) for(std::uint32_t jm=connectedMask;jm;jm&=(jm-1u)) { const int j=std::countr_zero(jm); if(j!=i && players[j].connected && players[j].health>0 && players[j].poisonDoses==0) { float dx=players[j].x-p.x,dz=players[j].z-p.z; if(dx*dx+dz*dz<=.81f) { players[j].poisonDoses=1; players[j].events|=4096; } } } // contagion stays combat-only: regional doses cap at 1, so it cannot trigger in a regional fight, and spreading in non-combat arenas stalls the cure channel (save_progression fixture). Targets are connected-gated (D1, same as the grab contagion above): a disconnected player cannot be infected while dropped.
  }
  // A downed cook can still call the egg pile: hold interact and the
  // nearest living friend receives a handful. Solo fights never have a
  // friend to receive them, so this does nothing alone.
  for(int i=0;i<12;i++) if(downedCallWait[static_cast<std::size_t>(i)]>0) --downedCallWait[static_cast<std::size_t>(i)];
  if((combat && targetHealth>0) || allowRevive) for(std::uint32_t dm=presentMask;dm;dm&=(dm-1u)) {
   const int i=std::countr_zero(dm);
   auto& downed=players[i];
   const auto& din=inputs[i];
   // Player::connected means alive. A downed cook is still holding a pad:
   // the input's connected flag is what counts here.
   if(!downed.present || !din.connected || downed.health>0 || !din.interact || downedCallWait[static_cast<std::size_t>(i)]>0) continue;
   int ally=-1; float best=64.f;
   for(std::uint32_t am=presentMask;am;am&=(am-1u)) {
    const int j=std::countr_zero(am);
    if(j==i || players[j].health<=0 || !players[j].connected) continue;
    const float dx=players[j].x-downed.x,dz=players[j].z-downed.z,d=dx*dx+dz*dz;
    if(d<best) { best=d; ally=j; }
   }
   if(ally<0) continue;
   auto& recv=players[ally];
   const int cap=combat?24:8;
   const int give=std::min(4,cap-recv.inventory);
   if(give<=0) { downedCallWait[static_cast<std::size_t>(i)]=30; continue; }
   recv.inventory+=give;
   recv.events|=1;
   recv.lastPickupDelta=give;
   recv.lastPickupTick=ticks;
   downedCallWait[static_cast<std::size_t>(i)]=120;
  }
  if((combat && targetHealth>0) || allowRevive) for(std::uint32_t pm=presentMask;pm;pm&=(pm-1u)) {
   const int i=std::countr_zero(pm);
   auto& helper=players[i]; const auto& in=inputs[i]; int target=-1; float nearest=3.0625f;
   if(helper.connected && helper.health>0 && helper.stunTicks==0 && props.moveProp[static_cast<std::size_t>(i)]<0 && in.interact && !in.fire && !in.charge && !in.dodge && !in.cancel && !helper.evading && std::abs(safe(in.x))<.1f && std::abs(safe(in.z))<.1f && (helper.events&2)==0 && helper.health>=reviveHoldHp[static_cast<std::size_t>(i)]) { // a real hit or a throw breaks the hold; the poison drain does not (reviveHoldHp)
    for(std::uint32_t jm=presentMask;jm;jm&=(jm-1u)) { const int j=std::countr_zero(jm); if(i!=j && players[j].present && players[j].health==0) {
     float dx=helper.x-players[j].x,dz=helper.z-players[j].z,d=dx*dx+dz*dz;
     if(d<nearest) { nearest=d; target=j; }
    } }
    if(target<0 && !(combat && boss.phase==3)) for(std::uint32_t jm=presentMask;jm;jm&=(jm-1u)) { const int j=std::countr_zero(jm); if(i!=j && players[j].present && players[j].health>0 && players[j].poisonDoses>0) {
     float dx=helper.x-players[j].x,dz=helper.z-players[j].z,d=dx*dx+dz*dz;
     if(d<nearest) { nearest=d; target=j; }
    } }
   }
   if(target<0) { helper.reviveTicks=0; helper.reviveTarget=-1; continue; }
   if(helper.reviveTarget!=target) { helper.reviveTarget=target; helper.reviveTicks=0; }
   // A second living player standing on the same downed cook, also
   // holding interact, cuts the channel in half.
   int channel=1;
   for(std::uint32_t hm=presentMask;hm;hm&=(hm-1u)) {
    const int h=std::countr_zero(hm);
    if(h==i || players[h].health<=0 || !players[h].connected) continue;
    const auto& hin=inputs[h];
    if(!hin.interact) continue;
    const float dx=players[h].x-players[target].x,dz=players[h].z-players[target].z;
    if(dx*dx+dz*dz<=3.0625f) { channel=2; break; }
   }
   helper.reviveTicks+=channel;
   if(helper.reviveTicks>=reviveChannelTicks(shopBuffKind)) { // ReviveSpeed shop buff: 20% faster channel
    auto& revived=players[target];
    if(revived.health>0) { revived.poisonDoses=0; revived.poisonTicks=0; revived.events|=16384; if(cureCompletions[static_cast<std::size_t>(i)]<100000) ++cureCompletions[static_cast<std::size_t>(i)]; helper.reviveTicks=0; helper.reviveTarget=-1; helper.events|=256; continue; }
    revived.health=50; revived.connected=inputs[target].connected; revived.inventory=std::max(6,revived.inventory); cancelActions(target); revived.reviveProtectionTicks=60; revived.events|=128; if(reviveCompletions[static_cast<std::size_t>(i)]<100000) ++reviveCompletions[static_cast<std::size_t>(i)];
    helper.reviveTicks=0; helper.reviveTarget=-1; helper.events|=256;
   }
  }
  resolveShopProps(); // knockback/pulls this tick block on furniture entry too
 }
};
// Thrown-egg presentation (tutorial rework, Boss 2026-11-24): the one
// shared derivation of which eggs are drawn in flight, so every scene
// that steps an Arena draws its thrown eggs the same way. The
// tutorial scene once omitted the draw entirely and thrown eggs were
// invisible there while the fight scenes drew them; deriving the
// draw list here keeps the scenes from drifting apart again.
struct ThrownEggDraw { float x{},y{},z{}; bool fullCharge{}; };
inline int thrownEggDraws(const Arena& a,std::array<ThrownEggDraw,128>& out) {
 int n=0;
 for(const auto& e:a.eggs) if(e.active && std::isfinite(e.x) && std::isfinite(e.z) && std::isfinite(e.age) && std::isfinite(e.targetHeight) && std::isfinite(e.travelTime)) out[static_cast<std::size_t>(n++)]={e.x,e.heightAt(e.age),e.z,e.fullCharge}; // arena depth 5: never draw a non-finite egg
 return n;
}
// The L2 aim line's far end: from the player along their facing to the
// arena's walk bounds (x +/- playerHalfWidth, z -4.5..5), capped at
// kAimLineMax. Presentation only; the renderer dots the segment.
inline std::pair<float,float> aimLineEnd(const Arena& a,int player) {
 const auto& p=a.players[static_cast<std::size_t>(std::clamp(player,0,11))];
 // Arena depth 5: corrupt position/facing rendered a NaN aim line,
 // and a position outside the walls returned an endpoint outside.
 const float px=std::isfinite(p.x)?std::clamp(p.x,-a.playerHalfWidth(),a.playerHalfWidth()):0.f;
 const float pz=std::isfinite(p.z)?std::clamp(p.z,-4.5f,5.f):0.f;
 const float fx=std::isfinite(p.facingX)?p.facingX:0.f,fz=std::isfinite(p.facingZ)?p.facingZ:0.f;
 float t=kAimLineMax;
 const float hw=a.playerHalfWidth();
 if(fx>1e-6f) t=std::min(t,(hw-px)/fx); else if(fx<-1e-6f) t=std::min(t,(-hw-px)/fx);
 if(fz>1e-6f) t=std::min(t,(5.f-pz)/fz); else if(fz<-1e-6f) t=std::min(t,(-4.5f-pz)/fz);
 t=std::max(0.f,t);
 return {px+fx*t,pz+fz*t};
}
// Concentric lock rings under the boss: the n-th locked player (by slot order) gets the n-th ring.
inline float lockRingRadius(int lockedOrdinal) { return 0.9f+0.12f*static_cast<float>(std::clamp(lockedOrdinal,0,11)); }
// Aim-line cue geometry (presentation only; drawLockAndAim in
// native.cpp). Dots every 0.25 units with a raised end tick so the
// line's far end reads past floor clutter and bodies, matching the
// charge-stack cue treatment. Shape/position only.
inline constexpr float kAimLineDotSpacing=0.25f;
inline constexpr float kAimLineDot=0.05f; // dot box half-extent
inline constexpr float kAimLineEndTickHeight=0.18f; // end tick post height
// Charge-stack grouping (Batch G): first-3-to-start, greedy clique,
// multiple disjoint stacks. Candidates are present, connected, charging,
// unbroken members of a stack-enabled arena with a recorded start tick.
// Sorted by (start tick, slot); the seed is the earliest ungrouped
// candidate, and a candidate joins iff it started within
// kChargeStackStartWindowTicks of the SEED (not of the previous member)
// and is within kChargeStackTouchDistance of EVERY current member
// (clique: all touching, not a chain). Groups of 1 are not stacks.
// Re-derived every tick from live state; no persistent group object.
// Deterministic: no RNG, no wall clock, no uninitialized state.
inline ChargeStackGroups chargeStackGroups(const Arena& a) {
 ChargeStackGroups out{};
 if(!a.stackEnabled) return out;
 int order[12]; int n=0;
 for(int i=0;i<12;++i) {
  const auto& p=a.players[static_cast<std::size_t>(i)];
  if(!p.present || !p.connected || !p.charging || a.stackBroken[static_cast<std::size_t>(i)] || a.chargeStartTick[static_cast<std::size_t>(i)]==0) continue;
  order[n++]=i;
 }
 for(int i=1;i<n;++i) { const int v=order[i]; int j=i-1; while(j>=0 && a.chargeStartTick[static_cast<std::size_t>(order[j])]>a.chargeStartTick[static_cast<std::size_t>(v)]) { order[j+1]=order[j]; --j; } order[j+1]=v; } // stable insertion sort by start tick (slot order breaks ties)
 const float touch2=kChargeStackTouchDistance*kChargeStackTouchDistance;
 int nextGroup=1;
 for(int s=0;s<n;++s) {
  const int seed=order[s];
  if(out.group[static_cast<std::size_t>(seed)]!=0) continue;
  int members[kChargeStackMaxSize]; int m=0; members[m++]=seed;
  for(int k=s+1;k<n && m<kChargeStackMaxSize;++k) {
   const int cand=order[k];
   if(out.group[static_cast<std::size_t>(cand)]!=0) continue;
   if(a.chargeStartTick[static_cast<std::size_t>(cand)]-a.chargeStartTick[static_cast<std::size_t>(seed)]>static_cast<std::uint64_t>(kChargeStackStartWindowTicks)) break; // sorted by start tick: every later candidate is further from the seed
   bool touches=true;
   for(int j=0;j<m;++j) { const auto& mp=a.players[static_cast<std::size_t>(members[j])]; const auto& cp=a.players[static_cast<std::size_t>(cand)]; const float dx=cp.x-mp.x,dz=cp.z-mp.z; if(dx*dx+dz*dz>touch2) { touches=false; break; } }
   if(!touches) continue;
   members[m++]=cand;
  }
  if(m>=2) { for(int j=0;j<m;++j) { out.group[static_cast<std::size_t>(members[j])]=nextGroup; out.groupSize[static_cast<std::size_t>(members[j])]=m; } ++nextGroup; }
 }
 return out;
}
// Hardened opening fight (Boss 2026-12-08). Runs after the boss step and
// its one-hit damage loop, only while Arena::chickenPressureEnabled. A
// dodge (evading) is i-frames for every hit here, exactly like the one-hit
// loop; revive protection and a pinned boss suppress hits the same way.
inline void stepChickenPressure(Arena& a) {
 auto& b=a.boss;
 const float hw=a.playerHalfWidth();
 const bool canHit=!a.props.bossPinned();
 const bool boom=b.arenaCluckBoom() && !b.arenaCluckDone;
 if(boom) { b.arenaCluckDone=true; if(a.arenaCluckBooms<100000) ++a.arenaCluckBooms; a.cluckShakeRequest=GoldenChicken::kArenaCluckShakeTicks; }
 for(int i=0;i<12;++i) {
  const std::size_t s=static_cast<std::size_t>(i); const unsigned bit=1u<<static_cast<unsigned>(i);
  auto& p=a.players[s];
  if(a.wellCoreCooldown[s]>0) --a.wellCoreCooldown[s];
  if(!p.connected || p.health<=0) { a.flingTicks[s]=0; b.wingCaughtMask&=~bit; continue; }
  const bool exposed=canHit && !p.evading && p.reviveProtectionTicks==0;
  // Phase 1 Wing Sweep: the strike flings, the ring spreads, the wing sucks back.
  if(b.wingStrikes(p.x,p.z) && exposed && (b.hitMask&bit)==0) {
   a.pressureHit(i,GoldenChicken::kWingStrikeDamage); b.hitMask|=bit; p.events|=8192u; // thrown: the PlayerThrown haptic
   if(p.health>0) {
    b.wingCaughtMask|=bit;
    float dx=p.x-b.x,dz=p.z-b.z,d=std::sqrt(dx*dx+dz*dz);
    if(d<.001f) { dx=b.directionX; dz=b.directionZ; d=1.f; }
    a.flingVx[s]=dx/d*GoldenChicken::kWingFlingSpeed; a.flingVz[s]=dz/d*GoldenChicken::kWingFlingSpeed; a.flingTicks[s]=GoldenChicken::kWingFlingTicks;
   }
  } else if(b.wingShockHits(p.x,p.z) && exposed && ((b.hitMask|b.wingShockMask)&bit)==0) {
   a.pressureHit(i,GoldenChicken::kWingShockDamage); b.wingShockMask|=bit;
  }
  if(a.flingTicks[s]>0) { // knockback flight with a wall bounce: the hit component reflects and keeps 70%
   if(!std::isfinite(a.flingVx[s])||!std::isfinite(a.flingVz[s])||!std::isfinite(p.x)||!std::isfinite(p.z)) { a.flingVx[s]=a.flingVz[s]=0; a.flingTicks[s]=0; clampPlayer(p.x,p.z,hw); } // arena depth 5: corrupt fling ends in place, never NaN position
   else {
   float nx=p.x+a.flingVx[s],nz=p.z+a.flingVz[s];
   if(nx>hw) { nx=hw-(nx-hw); a.flingVx[s]=-a.flingVx[s]*GoldenChicken::kWingBounceKeep; if(a.wallBounces<100000) ++a.wallBounces; }
   else if(nx<-hw) { nx=-hw+(-hw-nx); a.flingVx[s]=-a.flingVx[s]*GoldenChicken::kWingBounceKeep; if(a.wallBounces<100000) ++a.wallBounces; }
   if(nz>5.f) { nz=5.f-(nz-5.f); a.flingVz[s]=-a.flingVz[s]*GoldenChicken::kWingBounceKeep; if(a.wallBounces<100000) ++a.wallBounces; }
   else if(nz<-4.5f) { nz=-4.5f+(-4.5f-nz); a.flingVz[s]=-a.flingVz[s]*GoldenChicken::kWingBounceKeep; if(a.wallBounces<100000) ++a.wallBounces; }
   p.x=std::clamp(nx,-hw,hw); p.z=std::clamp(nz,-4.5f,5.f);
   a.flingVx[s]*=GoldenChicken::kWingFlingDecay; a.flingVz[s]*=GoldenChicken::kWingFlingDecay; --a.flingTicks[s];
   }
  }
  if((b.wingCaughtMask&bit)!=0 && b.wingSuckActive()) {
   if(p.evading) { b.wingCaughtMask&=~bit; if(a.wingEscapes<100000) ++a.wingEscapes; } // the dodge breaks the hold for the rest of the attack
   else {
    const float tx=b.wingTipX()-p.x,tz=b.wingTipZ()-p.z,d=std::sqrt(tx*tx+tz*tz);
    if(d<=GoldenChicken::kWingClampRadius) {
     b.wingCaughtMask&=~bit; if(a.wingClamps<100000) ++a.wingClamps;
     if(exposed) a.pressureHit(i,GoldenChicken::kWingClampDamage);
    } else {
     const float step=std::min(GoldenChicken::kWingSuckPull,d-GoldenChicken::kWingClampRadius*.5f);
     p.x=std::clamp(p.x+tx/d*step,-hw,hw); p.z=std::clamp(p.z+tz/d*step,-4.5f,5.f);
    }
   }
  }
  // Phase 2 black hole core: the pull itself runs in step(); the core crushes.
  if(b.blackHoleActive && exposed && a.wellCoreCooldown[s]<=0 && GoldenChicken::distance2(p.x,p.z,b.blackHoleX,b.blackHoleZ)<=GoldenChicken::kBlackHoleCoreRadius*GoldenChicken::kBlackHoleCoreRadius) {
   a.pressureHit(i,GoldenChicken::kBlackHoleCoreDamage); a.wellCoreCooldown[s]=GoldenChicken::kBlackHoleCoreInterval; if(a.wellCoreHits<100000) ++a.wellCoreHits;
  }
  // Phase 3 Arena Cluck: everyone hears it (65536: the cluck cue) and
  // feels it (32768: the ground-slam rumble and thump); the boom hits
  // anyone not mid-dodge and staggers them unless stun-immune.
  if(boom) {
   p.events|=65536u|32768u;
   if(exposed) {
    a.pressureHit(i,GoldenChicken::kArenaCluckDamage); b.hitMask|=bit;
    if(p.health>0 && p.stunImmuneTicks==0) { p.stunTicks=GoldenChicken::kArenaCluckStagger; p.stunImmuneTicks=60; }
   }
  }
 }
 if(b.state!=BossState::Execute || b.attack!=BossAttack::WingSweep || b.elapsed>GoldenChicken::kWingSuckEnd) b.wingCaughtMask=0;
}
}

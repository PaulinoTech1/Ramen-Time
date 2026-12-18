// Regional boss encounter: runs a non-Golden-Chicken boss inside an Arena.
// The Fifteen Chickens / Susano Challenge expansion. The Arena is the
// shared player/egg physics (movement, charging, throwing, pickup,
// ricochet, supply); the boss is a self-contained state machine that
// exposes the Arena's boss interface (step, danger, damage, stuns,
// poisons, grabs, defeat, x/z/height, state, hitMask). The encounter
// wires them together: it steps the Arena (non-combat, so the practice
// target is disabled via targetHealth=0), steps the boss, resolves
// egg-boss hits (the same hitsChicken3D the Arena uses), resolves
// boss-player damage (the same resistantDamage + build-modifier formula
// the Arena uses), and handles boss-specific egg hooks (venting,
// suction) through the boss's own methods.
// Boss concept (all required unless noted):
//   step(views), danger(px,pz), damage(), stuns(), poisons(), grabs(),
//   defeat(), x, z, height, state, hitMask
//   ventPanelAt(x,z) -> bool (egg consumed by a boss mechanic; the
//     Kettle Warden vents a pressure panel and the Census Hen settles a
//     debt orb; bosses without such a mechanic return false)
//   suctionActive(), suctionX, suctionZ (egg-pulling zone; the Kettle
//     Warden's Vacuum Snap; other bosses report inactive)
//   eggDamageTaken(baseDamage, fullCharge) -> int (egg damage after the
//     boss's own modifiers; the Chashu Emperor takes +50% while
//     overheated, every other boss returns the base damage unchanged)
//   onEggHit(fullCharge) (the boss reacts to an egg hit; the Chashu
//     Emperor cools by 1 heat on a fully-charged hit, every other boss
//     ignores it)
//   tryPlateHit(x,z,age) -> bool (Palate Trial, PIG-03: an armed egg
//     that lands on a presented trial plate judges the trial and is
//     consumed; only the Truffle Tyrant presents plates, every other
//     boss returns false)
//   syncPhaseToHealth(health,maxHealth) (HP-threshold phase changes; the
//     Golden Chicken transitions at 2/3 and 1/3 HP, single-phase bosses
//     ignore it)
// The Golden Chicken keeps its own Arena path (combat=true) for the
// opening fight; the final rematch (Susano M9) runs it through this
// wrapper instead, so the rematch shares the regional fight rules
// (single HP pool, no teammate revive, re-challenge after a wipe).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <type_traits>
#include "arena.h"
#include "boss_registry.h"
#include "boss_scaling.h"
#include "kaedama_cycle.h"
#include "bosses/kettle_warden.h"
#include "bosses/census_hen.h"
#include "bosses/glassbeak.h"
#include "bosses/rail_conductor.h"
#include "bosses/brine_matriarch.h"
#include "bosses/chalk_comb.h"
#include "bosses/lattice_bantam.h"
#include "bosses/blizzard_broody.h"
#include "bosses/orchard_hen.h"
#include "bosses/chimney_rooster.h"
#include "bosses/bellringer.h"
#include "bosses/archivist_chick.h"
#include "bosses/broth_broker.h"
#include "bosses/lantern_fowl.h"
#include "bosses/chashu_emperor.h"
#include "bosses/tonkotsu_titan.h"
#include "bosses/truffle_tyrant.h"
#include "bosses/susano_chicken.h"
#include "collision.h"
namespace ramen {
// What a regional encounter allows (Fourteen Seals M1). Revive and poison
// cure share one hold in the Arena (a living player holds Square near a
// downed or poisoned teammate for 90 ticks), so allowPoisonCure rides with
// allowRevive in the Arena block; the flags stay separate here so a future
// boss can disable one without the other. allowDomain gates the daily
// Domain charge spend in Session::stepRegionalFight.
struct EncounterCapabilities {
 bool allowRevive{true};
 bool allowPoisonCure{true};
 bool allowDomain{true};
};
template<typename Boss>
struct RegionalBossEncounter {
 Arena arena; // non-combat: player/egg physics only
 Boss boss{};
 BossId id;
 EncounterCapabilities capabilities{};
 int bossHealth{}, bossMaxHealth{};
 int kaedamaDamagePercent{100}; // NG+ Heat, latched at construction by Session
 bool defeated{}, rewardClaimed{};
 std::uint64_t ticks{};
 // Table-driven construction (Phase G G2): HP comes from
 // encounterScaling(id), the single source of truth. All production call
 // sites use this overload.
 RegionalBossEncounter(BossId bossId,unsigned presenceMask=4095,unsigned companionMask=0u)
  : RegionalBossEncounter(bossId,encounterScaling(bossId).baseHealth,encounterScaling(bossId).perPlayerHealth,presenceMask,companionMask) {}
 // baseHealth is the solo HP; each extra present human player adds perPlayer (D-2: companions never inflate boss HP).
 // Kept for tests/fixtures; production uses the table overload above.
 RegionalBossEncounter(BossId bossId,int baseHealth,int perPlayer,unsigned presenceMask=4095,unsigned companionMask=0u) : id(bossId) {
  arena=Arena(false);
  arena.regionalBossFight=true;
  arena.wideArena=bossId==BossId::GoldenChicken; // Same chicken geometry in its later rematch.
  arena.targetHealth=0; // disable the practice target: eggs must hit the boss
  const unsigned humanMask=(presenceMask&4095u)&~(companionMask&4095u);
  const unsigned effectiveMask=(presenceMask&4095u)|(companionMask&4095u);
  arena.companionMask=(companionMask&4095u)&~humanMask;
  arena.setPresence(effectiveMask);
  arena.allowRevive=capabilities.allowRevive;
  arena.separateParty=true; // regional fights separate players like combat arenas (device finding 2026-11-24: without this, two players could share a spot and their overhead numbers overlapped exactly)
  arena.shopCollisionEnabled=true; // solid shop furniture/differentials impose in the fight (audit remainder 2026-12-09)
  arena.shopBossId=bossId;
  int n=0; for(unsigned i=0;i<12;i++) if((humanMask&(1u<<i))!=0) ++n;
  // Boss depth 6: corrupt pool inputs overflowed (INT_MAX base with
  // per-player scaling) or made a negative pool that defeated itself
  // for free on the first step. Saturate into a real pool.
  // Couch party: half a step for each of the first three extra humans.
  // A fifth cook does not thicken the bar further.
  const int extras=std::min(std::max(0,n-1),3);
  const int step=perPlayer>0?std::max(1,perPlayer/2):perPlayer;
  bossMaxHealth=static_cast<int>(std::clamp<long long>(static_cast<long long>(baseHealth)+static_cast<long long>(step)*extras,1,100000000));
  bossHealth=bossMaxHealth;
  for(int p=0;p<12;p++) { arena.players[static_cast<std::size_t>(p)].inventory=12; arena.players[static_cast<std::size_t>(p)].health=100; }
  // Nobody starts embedded in shop furniture (arena depth 3).
  for(auto& pl:arena.players) clearBossShopSpawn(bossId,pl.x,pl.z,0.32f,arena.playerHalfWidth());
 }
 void applyBuilds(const std::array<BuildModifiers,12>& builds) { arena.build=builds; }
 // Fight start only: every slot begins at its build's max health. The
 // constructor seeds 100 before builds exist, so without this Vitality,
 // the health bowls and the health synergies never raised starting HP in
 // a regional fight (only Ajitama's pickup heal could reach the cap), and
 // the HP bar read 100/140 as 71% full on the first frame. Not called on a
 // mid-fight applyBuilds (a mastery tier-up), so it never heals in a fight.
 // A default build (maxHealth 100) leaves every fight bit-identical.
 void startAtBuildHealth() {
  for(std::size_t p=0;p<12;p++) {
   const int maxHp=arena.build[p].maxHealth>0?arena.build[p].maxHealth:100;
   arena.players[p].health=maxHp;
   arena.players[p].lockPrevHealth=maxHp;
  }
 }
 void applySoy(const std::array<Soy,12>& soy) { arena.soy=soy; }
 // Kaedama Heat (NG+): scale the pristine HP pool and boss damage by
 // the tier table. Tier 0 is identity, so first-cycle fights and the
 // host bench stay bit-identical. Called once at construction, before
 // any damage, so bossHealth stays the full scaled pool.
 void applyKaedamaHeat(int tier) {
  if(tier<=0) return;
  // Boss depth 6: documented once-at-construction, but nothing
  // enforced it; a mid-fight call healed the boss to a full scaled
  // pool, and a corrupt pool overflowed the scale multiply.
  if(ticks!=0 || defeated || bossHealth!=bossMaxHealth) return;
  bossMaxHealth=static_cast<int>(std::clamp<long long>(static_cast<long long>(bossMaxHealth)*kaedamaHpScalePercent(tier)/100,1,100000000));
  bossHealth=bossMaxHealth;
  kaedamaDamagePercent=kaedamaDamageScalePercent(tier);
  arena.kaedamaDamagePercent=kaedamaDamagePercent;
 }
 // Boss depth 6: every boss-health subtraction funnels here. A
 // negative amount (corrupt egg damage, negative synergy bonus,
 // negative burn) healed the boss above its pool; a huge amount
 // overflowed before the max(0,...) clamp ever saw it.
 void hurtBoss(long long amount) {
  if(amount<=0) return;
  bossHealth=static_cast<int>(std::max<long long>(0,static_cast<long long>(bossHealth)-amount));
 }
 void step(const std::array<Input,12>& inputs) {
  ++ticks;
  if(defeated) { arena.endFightTarget(); return; }
  // Boss depth 6: corrupt wrapper/boss state fails closed. A NaN
  // body was unhittable forever (lock-on target NaN, every hit test
  // false); health above the pool never defeats; a corrupt damage
  // percent scaled boss hits negative and healed players.
  if(bossMaxHealth<1) bossMaxHealth=1;
  bossHealth=std::clamp(bossHealth,0,bossMaxHealth);
  kaedamaDamagePercent=std::clamp(kaedamaDamagePercent,0,1000);
  if(!std::isfinite(boss.x)) boss.x=0; if(!std::isfinite(boss.z)) boss.z=-2;
  if(!std::isfinite(boss.height)) boss.height=0;
  if(!std::isfinite(boss.directionX)) boss.directionX=0; if(!std::isfinite(boss.directionZ)) boss.directionZ=1;
  boss.height=std::clamp(boss.height,0.f,10.f);
  arena.fightTargetValid=true; arena.fightTargetX=boss.x; arena.fightTargetZ=boss.z; // R3 lock-on aims at this boss
  arena.step(inputs,nullptr,boss.height<=.6f);
  std::array<CombatantView,12> views{};
  for(int i=0;i<12;++i) views[static_cast<std::size_t>(i)]={arena.players[static_cast<std::size_t>(i)].x,arena.players[static_cast<std::size_t>(i)].z,arena.players[static_cast<std::size_t>(i)].connected,arena.players[static_cast<std::size_t>(i)].evading,arena.players[static_cast<std::size_t>(i)].health};
  const BossState stateBeforeBossStep=boss.state;
  const float bossPrevX=boss.x,bossPrevZ=boss.z;
  boss.step(views);
  // Solid shop props impose on the boss too, while it is grounded
  // (height <= 0.6, the separation rule's ground test): a flying
  // boss crosses over the furniture, a grounded boss slides along
  // it and never enters. Movement-blocking, so a boss spawning
  // inside a differential footprint walks out freely.
  if(boss.height<=0.6f) resolveBossShopCollision(id,bossPrevX,bossPrevZ,boss.x,boss.z,0.55f,true);
  // A phase transition breaks every lock: completion fires inside
  // boss.step when the transition timer ends (entry is caught at the
  // syncPhaseToHealth call below). Single-phase bosses never enter
  // Transition, so this is a no-op for them.
  if(stateBeforeBossStep==BossState::Transition && boss.state!=BossState::Transition) arena.clearAllLocks();
  // Suction (Vacuum Snap): pull active eggs toward the suction zone.
  // The velocity change takes effect on the next arena tick.
  if(boss.suctionActive()) {
   for(auto& e:arena.eggs) if(e.active) {
    float dx=boss.suctionX-e.x,dz=boss.suctionZ-e.z,d=std::sqrt(dx*dx+dz*dz);
    if(d<4.f && d>.01f) { float pull=.5f; e.vx+=(dx/d)*pull; e.vz+=(dz/d)*pull; }
   }
  }
  // Egg interactions: venting (a boss mechanic consumes the egg) and
  // boss hits (the same swept-box test the Arena uses for the Golden
  // Chicken). The previous position is reconstructed from the velocity
  // (the arena moved the egg by vx*kStep this tick).
  for(auto& e:arena.eggs) if(e.active) {
   if(boss.ventPanelAt(e.x,e.z)) { e.active=false; continue; }
   // Palate Trial (PIG-03): an armed egg that lands on a trial plate
   // is judged by the plate, not the boss. The egg is consumed by
   // the judgment either way.
   if(boss.tryPlateHit(e.x,e.z,e.age)) { e.active=false; continue; }
   if(bossHealth<=0) continue;
   float px=e.x-e.vx*kStep,pz=e.z-e.vz*kStep;
   float prevH=e.heightAt(e.age-kStep),curH=e.heightAt(e.age);
   if(hitsChicken3D({px,prevH,pz},{e.x,curH,e.z},boss.x,boss.z,boss.height)) {
    // The boss's own egg modifiers apply to the base egg damage (the
    // Chashu Emperor's Overheat vent, PIG-01); the build/soy bonuses
    // below are unchanged. The hit is reported after the damage lands,
    // so a cooling egg still earns the vent bonus on the hit that cools.
    // Charge-stack (Batch G): the 1.5x applies at HIT time, BEFORE the
    // boss window (stack-then-boss order), so stored e.damage is
    // unchanged; flat bonuses below stay unmultiplied.
    { // boss depth 6: stacked/corrupt egg damage overflowed int and
      // a negative egg healed the boss; saturate before the boss hook.
      const long long raw=e.stacked?static_cast<long long>(e.damage)*3/2:e.damage;
      const long long scaled=raw*std::clamp(arena.modifierDealtPercent,0,1000)/100;
      hurtBoss(boss.eggDamageTaken(static_cast<int>(std::clamp<long long>(scaled,0,100000000)),e.fullCharge));
    }
    const auto& ob=arena.build[static_cast<std::size_t>(e.owner)];
    if(e.fullCharge && arena.soy[static_cast<std::size_t>(e.owner)]==Soy::OpenBroth) hurtBoss(5);
    if(ob.spicyMiso) { const float odx=arena.players[static_cast<std::size_t>(e.owner)].x-boss.x,odz=arena.players[static_cast<std::size_t>(e.owner)].z-boss.z; if(odx*odx+odz*odz<=9.f) hurtBoss(ob.synergyBonus(5)); }
    if(e.fullCharge && ob.thunderingShoyu) hurtBoss(ob.synergyBonus(5));
    if(e.fullCharge && ob.garlicMark) { if(arena.garlicMarkTicks>0) hurtBoss(3); arena.garlicMarkTicks=180; arena.garlicMarkCutsDamage=ob.midnightTonkotsu; arena.garlicMarkCutPercent=ob.synergyBonus(10); }
    if(ob.chiliBurn) { if(arena.burnTicks<=0) arena.burnTick=0; arena.burnTicks=180; arena.burnDamage=ob.smokedInferno?1+ob.synergyBonus(1):1; }
    if(e.fullCharge) { arena.grantMastery(e.owner,kTechPressureExtraction); arena.grantMastery(e.owner,kTechTareReduction); }
    arena.grantMastery(e.owner,kTechChintanClarification);
    if(e.bounced) arena.grantMastery(e.owner,kTechNoodleFold);
    arena.players[static_cast<std::size_t>(e.owner)].events|=4;
    boss.onEggHit(e.fullCharge);
    e.active=false;
   }
  }
  // Boss-player damage: the same formula the Arena uses for the Golden
  // Chicken (resistantDamage, bossDamagePercent, garlic mark, charge
  // shield), plus the boss's stun/poison/grab properties. FLAT with
  // respect to party size: this path never applied the damage divisor
  // (established behavior, ScalingTable::damageScaled=false). Unifying
  // it with the Golden path is part of Boss's pending D6 decision, not
  // a Phase G change; see docs/phase-g-boss-scaling.md section 3.
  for(int i=0;i<12;++i) {
   auto& p=arena.players[static_cast<std::size_t>(i)];
   if(!p.connected || p.evading || p.reviveProtectionTicks!=0) continue;
   if((boss.hitMask&(1u<<i))!=0) continue;
   if(!boss.danger(p.x,p.z)) continue;
   // Damage kind (build depth 2): the Golden rematch runs through this
   // wrapper, so its Fire/BurntEgg/Electric/Pinball/Spiral kinds must
   // reach resistantDamage exactly as the opening arena path passes
   // them, or Dark/Tamari/Shellguard/Hearth resistance and Static's
   // full charge silently die in the rematch. Regional bosses have no
   // elemental kind; their hits stay plain.
   bool fireKind=false,electricKind=false,eggProjectileKind=false;
   if constexpr(std::is_same_v<Boss,GoldenChicken>) {
    fireKind=boss.attack==BossAttack::Fire||boss.attack==BossAttack::BurntEgg;
    electricKind=boss.attack==BossAttack::Electric;
    eggProjectileKind=boss.attack==BossAttack::PinballPeck||boss.attack==BossAttack::SpiralPeck;
   }
   // Boss depth 6: corrupt percents (garlic cut past 100, negative
   // build/modifier percents) made boss damage negative and healed
   // the player past their pool; huge percents overflowed int.
   long long bossDmgWide=resistantDamage(arena.soy[static_cast<std::size_t>(i)],std::max(0,boss.damage()),fireKind,electricKind,eggProjectileKind);
   bossDmgWide=bossDmgWide*std::clamp(arena.build[static_cast<std::size_t>(i)].bossDamagePercent,0,1000)/100*std::clamp(arena.modifierTakenPercent,0,1000)/100;
   bossDmgWide=bossDmgWide*kaedamaDamagePercent/100;
   if(arena.garlicMarkTicks>0 && arena.garlicMarkCutsDamage) bossDmgWide=bossDmgWide*(100-std::clamp(arena.garlicMarkCutPercent,0,100))/100;
   if(p.charging && arena.build[static_cast<std::size_t>(i)].chargeShield) bossDmgWide=bossDmgWide*(100-std::clamp(arena.build[static_cast<std::size_t>(i)].chargeShieldPercent,0,100))/100;
   int bossDmg=arena.applyGuard(static_cast<int>(std::clamp<long long>(bossDmgWide,0,100000000)),i);
   if(bossDmg<0) bossDmg=0; // Guard halves direct boss damage (rounded down); GuardShield shop buff cuts guarded hits a further 25%; poison, burn, and hazards are unaffected
   // A friend standing on the boss, not charging, is the second job:
   // they draw the hit off the cook who is charging a throw.
   if(bossDmg>1 && p.charging) {
    const float victimD=(p.x-boss.x)*(p.x-boss.x)+(p.z-boss.z)*(p.z-boss.z);
    for(int c=0;c<12;++c) if(c!=i) {
     const auto& cover=arena.players[static_cast<std::size_t>(c)];
     if(!cover.connected || cover.health<=0 || cover.charging) continue;
     const float dx=cover.x-boss.x,dz=cover.z-boss.z,cd=dx*dx+dz*dz;
     if(cd<=4.84f && cd<victimD) { bossDmg=std::max(1,bossDmg/2); break; }
    }
   }
   p.health=std::max(0,p.health-bossDmg);
   p.events|=32;
   boss.hitMask|=1u<<i;
   boss.damageDealt=std::min<long>(boss.damageDealt+bossDmg,100000000L); // boss depth 6: saturate telemetry
   if(p.charging && arena.build[static_cast<std::size_t>(i)].chargeShield) arena.grantMastery(i,kTechBrothEmulsification);
   arena.grantMastery(i,kTechChashuBraise);
   if(electricKind && arena.soy[static_cast<std::size_t>(i)]==Soy::Static) { p.chargeTicks=60; p.chargeTime=1.f; }
   if(boss.stuns() && p.health>0 && p.stunImmuneTicks==0) { p.stunTicks=(arena.soy[static_cast<std::size_t>(i)]==Soy::White?27:45)*arena.build[static_cast<std::size_t>(i)].stunPercent/100; p.stunImmuneTicks=arena.soy[static_cast<std::size_t>(i)]==Soy::Resonant?300:150; }
   if(boss.poisons() && p.health>0 && p.poisonImmuneTicks==0) { p.poisonDoses=std::min(1,p.poisonDoses+1); p.events|=4096; }
   if(boss.grabs() && p.health>0) { const float grabThrow=arena.soy[static_cast<std::size_t>(i)]==Soy::Storm?2.f:4.f; p.x=std::clamp(p.x+boss.directionX*grabThrow,-arena.playerHalfWidth(),arena.playerHalfWidth()); p.z=std::clamp(p.z+boss.directionZ*grabThrow,-4.5f,5.f); clearBossShopSpawn(id,p.x,p.z,0.32f,arena.playerHalfWidth()); p.events|=8192; } // arena depth 4: the throw lands after Arena::step's shop resolve, so clear the landing here or the player ends embedded in furniture (188 of 1824 pad/direction landings)
   if(p.health==0) { p.poisonDoses=0; arena.cancelActions(i); }
  }
  // Garlic mark and chili burn tick down (same as the Arena).
  if(arena.garlicMarkTicks>0) { --arena.garlicMarkTicks; if(arena.garlicMarkTicks==0) arena.garlicMarkCutsDamage=false; }
  if(arena.burnTicks>0) { --arena.burnTicks; if(++arena.burnTick>=30) { arena.burnTick=0; if(bossHealth>0) hurtBoss(arena.burnDamage); } }
  // Phase sync (Susano M9): the Golden Chicken changes phase at HP
  // thresholds; single-phase bosses ignore the call. Skipped at zero HP:
  // a killing blow defeats the boss outright instead of starting a
  // transition on a dead boss.
  if(bossHealth>0) {
   const BossState stateBeforeSync=boss.state;
   boss.syncPhaseToHealth(bossHealth,bossMaxHealth);
   if(stateBeforeSync!=BossState::Transition && boss.state==BossState::Transition) arena.clearAllLocks(); // phase transition entered: every lock breaks
  }
  // Defeat. A kill that lands mid-transition waits for the transition to
  // finish (the Arena rule: the transition ring still fires), so the
  // state guard mirrors the Arena's targetHealth check.
  if(bossHealth<=0 && boss.state!=BossState::Defeated && boss.state!=BossState::Transition) {
   boss.defeat();
   defeated=true;
   for(auto& p:arena.players) { p.poisonDoses=0; p.poisonTicks=0; }
  }
 }
};
// The Kettle Warden encounter: solo base 400 HP, +300 per extra player.
// (Early regional boss; the Golden Chicken opening is 600 + 450/player.)
using KettleWardenEncounter=RegionalBossEncounter<KettleWarden>;
// The Census Hen encounter: solo base 600 HP, +350 per extra player.
// The Glassbeak encounter: solo base 500 HP, +350 per extra player.
using CensusHenEncounter=RegionalBossEncounter<CensusHen>;
using GlassbeakEncounter=RegionalBossEncounter<Glassbeak>;
// The Rail Conductor encounter: solo base 550 HP, +350 per extra player.
// The ladder continues (400/450/500/550); the Conductor is the fourth
// regional in campaign order, fought at Union Station.
using RailConductorEncounter=RegionalBossEncounter<RailConductor>;
// The Brine Matriarch encounter: solo base 600 HP, +350 per extra player.
// The ladder continues (400/450/500/550/600); the Matriarch is the fifth
// regional in campaign order, fought in the Quinsigamond Lake shallows.
using BrineMatriarchEncounter=RegionalBossEncounter<BrineMatriarch>;
// The Chalk Comb encounter: solo base 550 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600); the Comb is the sixth
// regional in campaign order, fought at the geometry hall on Worcester
// Common, a short walk down Main Street from Clark University.
using ChalkCombEncounter=RegionalBossEncounter<ChalkComb>;
// The Lattice Bantam encounter: solo base 600 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600/600); the Bantam is the
// seventh regional in campaign order, fought at the machine shop on
// Norwich Street, a short walk from Worcester Polytechnic Institute.
using LatticeBantamEncounter=RegionalBossEncounter<LatticeBantam>;
// The Blizzard Broody encounter: solo base 650 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600/600/650); the Broody is
// the eighth regional in campaign order, fought at Elm Park on Worcester
// Common's north side, a short walk west along Highland Street.
using BlizzardBroodyEncounter=RegionalBossEncounter<BlizzardBroody>;
// The Orchard Hen encounter: solo base 650 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600/600/650/650); the Hen is
// the ninth regional in campaign order, fought at the orchard on
// Quinsigamond Lake's north side, a short walk north to Green Hill Park.
using OrchardHenEncounter=RegionalBossEncounter<OrchardHen>;
// The Chimney Rooster encounter: solo base 700 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600/600/650/650/700); the
// Rooster is the tenth regional in campaign order, fought at the
// chimneyworks on Southbridge Street's south side, a short walk south to
// Vernon Hill.
using ChimneyRoosterEncounter=RegionalBossEncounter<ChimneyRooster>;
// The Bellringer encounter: solo base 750 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600/600/650/650/700/750);
// the Bellringer is the eleventh regional in campaign order, fought at
// the bell tower on Worcester Common's south-west side, a short walk
// west to the College of the Holy Cross.
using BellringerEncounter=RegionalBossEncounter<Bellringer>;
// The Archivist Chick encounter: solo base 800 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600/600/650/650/700/750/800);
// the Archivist is the twelfth regional in campaign order, fought at
// the library stacks on Kelley Square's north-east side, a short walk
// north to the downtown library.
using ArchivistChickEncounter=RegionalBossEncounter<ArchivistChick>;
// The Broth Broker encounter: solo base 850 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600/600/650/650/700/750/800/850);
// the Broker is the thirteenth regional in campaign order, fought at
// the trading floor on the Market's south-east side, a short walk east
// to Shrewsbury Street.
using BrothBrokerEncounter=RegionalBossEncounter<BrothBroker>;
// The Lantern Fowl encounter: solo base 900 HP, +350 per extra player.
// The ladder continues (400/450/500/550/550/600/600/650/650/700/750/800/850/900);
// the Fowl is the fourteenth regional in campaign order, fought at
// the lantern house on Portland Street's west side, a short walk north
// to Lincoln Square.
using LanternFowlEncounter=RegionalBossEncounter<LanternFowl>;
// The Chashu Emperor encounter: solo base 550 HP, +350 per extra player.
// The Tonkotsu Titan encounter: solo base 600 HP, +350 per extra player.
// The Truffle Tyrant encounter: solo base 650 HP, +350 per extra player.
using ChashuEmperorEncounter=RegionalBossEncounter<ChashuEmperor>;
using TonkotsuTitanEncounter=RegionalBossEncounter<TonkotsuTitan>;
using TruffleTyrantEncounter=RegionalBossEncounter<TruffleTyrant>;
// The final Golden Chicken rematch (Susano M9): solo base 1200 HP, +600
// per extra player. The party reaches fourteen seals around level 5-7, so
// the bar sits above the strongest regional boss (650) and the opening's
// single-phase bar (600), without matching the opening's three-phase total
// (1800, with a full heal per phase): one HP pool, phases at the 2/3 and
// 1/3 thresholds, all ten established attacks across the three phases.
using GoldenChickenEncounter=RegionalBossEncounter<GoldenChicken>;
// The Susano Chicken (Susano M11): solo base 2000 HP, +500 per extra
// player. The endgame superboss: one HP pool, five stages at the 4/5,
// 3/5, 2/5, and 1/5 thresholds, all twenty registry attacks across the
// five stages. The bar sits above the final rematch (1200) without
// matching the opening's three-phase total; the party reaches it with the
// Domain awake, which is the intended counterweight.
using SusanoChickenEncounter=RegionalBossEncounter<SusanoChicken>;
} // namespace ramen

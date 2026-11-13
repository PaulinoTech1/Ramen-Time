// The Tonkotsu Titan, reworked (Three Boars PIG-02): the emulsion
// cycle. The Water Boar's broth runs Mixing -> Stable -> Unstable ->
// Mixing, advancing one step every time an attack completes; only a
// fully-charged egg, landed while the emulsion is Unstable, forces a
// controlled separation (240 ticks) during which eggs deal +50% damage.
// Each attack snapshots the emulsion at Telegraph, so in Unstable the
// cage widens (radius 2.5 -> 3.0), the ring bursts a second time
// (execute tick 90), and a third slick appears at the target's feet;
// a separation forced mid-attack opens the damage window without
// cancelling the attack already in flight. The cage always has a weak
// opening: a 90-degree sector, fixed at Telegraph, where a player
// standing off the exact center is not stunned. Damage numbers never
// change with the emulsion, the solo HP stays 600, and he still never
// poisons or grabs: mechanics-first difficulty, no HP inflation, no
// one-shot.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/tonkotsu_titan.h"
#include "../gameplay/loadouts.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static std::array<CombatantView,12> viewsAt(float x,float z) {
 std::array<CombatantView,12> v{};
 v[0]={x,z,true,false,100};
 return v;
}
// Drive a TonkotsuTitan to a chosen attack's Execute phase with the
// telegraph already set up (cage / slicks as the Approach transition
// would set them for a target at (0, 3.5), boss at (0, -2)). The
// caller sets w.attackEmulsion first; the helper mirrors the real
// transition, including the third slick when the snapshot is Unstable.
// The caller also sets w.cageWeakAngle for cage tests (default 0).
static void forceTelegraph(TonkotsuTitan& w,TonkotsuAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==TonkotsuAttack::CollagenCage) {
  w.cageX=0; w.cageZ=3.5f; w.cageActive=true;
 } else if(a==TonkotsuAttack::EmulsionFailure) {
  w.slickX[0]=0; w.slickX[1]=0;
  w.slickZ[0]=2; w.slickZ[1]=4.5f;
  w.slickCount=w.attackEmulsion==EmulsionState::Unstable?3:2;
  if(w.slickCount==3) { w.slickX[2]=0; w.slickZ[2]=3.5f; }
  w.slickActive=true;
 }
}
// Step one full attack cycle (Approach 60 + telegraph + execute +
// recovery) from Approach, returning the attack that ran.
static TonkotsuAttack runCycle(TonkotsuTitan& w,const std::array<CombatantView,12>& v) {
 for(int i=0;i<60;i++) w.step(v);
 require(w.state==BossState::Telegraph,"a cycle starts in Telegraph");
 const TonkotsuAttack a=w.attack;
 for(int i=0;i<TonkotsuTitan::telegraphTicks(a)+TonkotsuTitan::executeTicks(a)+TonkotsuTitan::recoveryTicks(a);i++) w.step(v);
 require(w.state==BossState::Approach,"a cycle ends back in Approach");
 return a;
}
int main() {
 // --- The emulsion starts Mixing, and the four states are named ---
 {
  TonkotsuTitan w;
  require(w.emulsion==EmulsionState::Mixing,"the emulsion starts Mixing");
  require(w.attackEmulsion==EmulsionState::Mixing,"the attack snapshot starts Mixing");
  require(std::string(TonkotsuTitan::emulsionName(EmulsionState::Mixing))=="Mixing","Mixing is named Mixing");
  require(std::string(TonkotsuTitan::emulsionName(EmulsionState::Stable))=="Stable","Stable is named Stable");
  require(std::string(TonkotsuTitan::emulsionName(EmulsionState::Unstable))=="Unstable","Unstable is named Unstable");
  require(std::string(TonkotsuTitan::emulsionName(EmulsionState::Separating))=="Separating","Separating is named Separating");
  require(w.cageRadius()==2.5f,"the cage is radius 2.5 in Mixing");
  require(w.eggDamageTaken(11,false)==11,"Mixing takes base egg damage");
  require(w.separationsForced==0,"no separations have been forced yet");
 }
 // --- The cycle advances one step per completed attack, then wraps ---
 {
  TonkotsuTitan w;
  auto v=viewsAt(0,3.5f);
  runCycle(w,v);
  require(w.emulsion==EmulsionState::Stable,"one completed attack: Stable");
  runCycle(w,v);
  require(w.emulsion==EmulsionState::Unstable,"two completed attacks: Unstable");
  // The third attack snapshots the Unstable emulsion at Telegraph.
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph && w.attackEmulsion==EmulsionState::Unstable,"the third attack snapshots Unstable at Telegraph");
  const TonkotsuAttack a=w.attack;
  for(int i=0;i<TonkotsuTitan::telegraphTicks(a)+TonkotsuTitan::executeTicks(a)+TonkotsuTitan::recoveryTicks(a);i++) w.step(v);
  require(w.state==BossState::Approach && w.emulsion==EmulsionState::Mixing,"three completed attacks: the cycle wraps to Mixing");
 }
 // --- Only a fully-charged egg, during Unstable, forces a separation ---
 {
  TonkotsuTitan w; w.emulsion=EmulsionState::Mixing;
  w.onEggHit(true);
  require(w.emulsion==EmulsionState::Mixing && w.separationsForced==0,"a charged egg in Mixing does nothing");
  w.emulsion=EmulsionState::Stable;
  w.onEggHit(true);
  require(w.emulsion==EmulsionState::Stable && w.separationsForced==0,"a charged egg in Stable does nothing");
  w.emulsion=EmulsionState::Unstable;
  w.onEggHit(false);
  require(w.emulsion==EmulsionState::Unstable && w.separationsForced==0,"an uncharged egg never disrupts the cycle");
  w.onEggHit(true);
  require(w.emulsion==EmulsionState::Separating && w.separatingTicks==240 && w.separationsForced==1,"a charged egg in Unstable forces Separating for 240 ticks");
  require(w.eggDamageTaken(11,false)==16,"a separated uncharged egg deals 16 (11 x 1.5)");
  require(w.eggDamageTaken(33,true)==49,"a separated charged egg deals 49 (33 x 1.5)");
 }
 // --- The separation window lasts exactly 240 ticks, then re-mixes ---
 {
  TonkotsuTitan w; w.emulsion=EmulsionState::Unstable;
  w.onEggHit(true);
  w.state=BossState::Telegraph; w.timer=1000; // hold him still: no attack completes
  auto v=viewsAt(0,3.5f);
  for(int i=0;i<239;i++) w.step(v);
  require(w.emulsion==EmulsionState::Separating && w.separatingTicks==1,"239 ticks in, the separation has 1 tick left");
  w.step(v);
  require(w.emulsion==EmulsionState::Mixing && w.separatingTicks==0,"at 240 ticks the broth re-mixes");
  require(w.eggDamageTaken(11,false)==11,"once re-mixed, eggs deal base damage again");
 }
 // --- A completed attack never advances the emulsion while Separating ---
 {
  TonkotsuTitan w; w.emulsion=EmulsionState::Separating; w.separatingTicks=1000;
  auto v=viewsAt(0,3.5f);
  runCycle(w,v);
  require(w.emulsion==EmulsionState::Separating,"an attack that completes during Separating does not advance the cycle");
  require(w.separatingTicks<1000 && w.separatingTicks>0,"the separation window kept counting down through the attack");
 }
 // --- The cage's weak opening: a 90-degree sector, off the center ---
 {
  TonkotsuTitan w; w.attackEmulsion=EmulsionState::Mixing; w.cageWeakAngle=0; // opening faces east (+x)
  forceTelegraph(w,TonkotsuAttack::CollagenCage);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  w.step(v); // first Execute tick: the cage is live
  require(w.state==BossState::Execute && w.danger(0,3.5f),"the exact center is always dangerous (the sector's apex)");
  require(!w.danger(2,3.5f),"a player east of center, in the weak sector, is safe");
  require(w.danger(-2,3.5f),"a player west of center, outside the sector, is in danger");
  require(w.danger(0,5.5f),"a player north of center, outside the sector, is in danger");
  require(w.danger(0,1.5f),"a player south of center, outside the sector, is in danger");
  // The opening follows the angle: facing west, the safe side flips.
  TonkotsuTitan w2; w2.attackEmulsion=EmulsionState::Mixing; w2.cageWeakAngle=180;
  forceTelegraph(w2,TonkotsuAttack::CollagenCage);
  w2.step(v);
  w2.step(v); // first Execute tick: the cage is live
  require(w2.danger(2,3.5f),"with the opening west, the east side is dangerous again");
  require(!w2.danger(-2,3.5f),"with the opening west, the west side is safe");
  require(w2.danger(0,3.5f),"the center stays dangerous at any weak angle");
 }
 // --- In Unstable the cage widens (radius 2.5 -> 3.0) ---
 {
  TonkotsuTitan w; w.attackEmulsion=EmulsionState::Unstable; w.cageWeakAngle=0;
  forceTelegraph(w,TonkotsuAttack::CollagenCage);
  auto v=viewsAt(0,3.5f);
  w.step(v);
  w.step(v); // first Execute tick: the cage is live
  require(w.cageRadius()==3.f,"the cage is radius 3.0 in Unstable");
  require(w.danger(-2.75f,3.5f),"at 2.75 west, inside the Unstable radius, the player is in danger");
  TonkotsuTitan w2; w2.attackEmulsion=EmulsionState::Mixing; w2.cageWeakAngle=0;
  forceTelegraph(w2,TonkotsuAttack::CollagenCage);
  w2.step(v);
  w2.step(v); // first Execute tick: the cage is live
  require(w2.cageRadius()==2.5f,"the cage is radius 2.5 in Mixing");
  require(!w2.danger(-2.75f,3.5f),"at 2.75 west, outside the Mixing radius, the player is safe");
 }
 // --- In Unstable the ring bursts a second time (execute tick 90) ---
 {
  TonkotsuTitan w; w.attackEmulsion=EmulsionState::Unstable;
  forceTelegraph(w,TonkotsuAttack::BrothTension);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  for(int i=0;i<59;i++) w.step(v);
  require(!w.danger(0,0),"the ring does not burst before tick 60");
  w.step(v); // elapsed 60: first burst
  require(w.danger(0,0),"the first burst lands at tick 60");
  w.step(v);
  require(!w.danger(0,0),"the first burst lasts one tick");
  for(int i=0;i<29;i++) w.step(v); // elapsed 90
  require(w.danger(0,0),"in Unstable the ring bursts a second time at tick 90");
  w.step(v);
  require(!w.danger(0,0),"the second burst lasts one tick");
  require(w.damage()==12,"the second burst still deals 12");
  // In Mixing there is no second burst.
  TonkotsuTitan w2; w2.attackEmulsion=EmulsionState::Mixing;
  forceTelegraph(w2,TonkotsuAttack::BrothTension);
  w2.step(v);
  for(int i=0;i<90;i++) w2.step(v); // elapsed 90
  require(!w2.danger(0,0),"in Mixing there is no second burst at tick 90");
 }
 // --- In Unstable a third slick appears at the target's feet ---
 {
  TonkotsuTitan w; w.attackEmulsion=EmulsionState::Unstable;
  forceTelegraph(w,TonkotsuAttack::EmulsionFailure);
  require(w.slickCount==3,"in Unstable the failure has three slicks");
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  for(int i=0;i<60;i++) w.step(v); // elapsed 60: the split
  // The target's exact feet sit 1.5 from both offset slicks (on their
  // boundary), so the clean discriminator is off-axis: (1.2, 3.5) is
  // inside the third slick only.
  require(w.danger(1.2f,3.5f),"in Unstable the slick at the target's feet bursts");
  require(w.danger(0,2),"the first slick still bursts in Unstable");
  require(w.danger(0,4.5f),"the second slick still bursts in Unstable");
  require(w.damage()==15,"the slicks still deal 15");
  // In Mixing the target's feet are safe: only two slicks.
  TonkotsuTitan w2; w2.attackEmulsion=EmulsionState::Mixing;
  forceTelegraph(w2,TonkotsuAttack::EmulsionFailure);
  require(w2.slickCount==2,"in Mixing the failure has two slicks");
  w2.step(v);
  for(int i=0;i<60;i++) w2.step(v);
  require(!w2.danger(1.2f,3.5f),"in Mixing there is no slick at the target's feet");
  require(w2.danger(0,2) && w2.danger(0,4.5f),"in Mixing the two offset slicks still burst");
 }
 // --- A separation forced mid-attack keeps the attack's twists ---
 {
  TonkotsuTitan w; w.emulsion=EmulsionState::Unstable; w.attackEmulsion=EmulsionState::Unstable;
  forceTelegraph(w,TonkotsuAttack::BrothTension);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  w.onEggHit(true); // the player forces a separation mid-attack
  require(w.emulsion==EmulsionState::Separating,"the separation is forced");
  require(w.attackEmulsion==EmulsionState::Unstable,"the attack keeps its Unstable snapshot");
  require(w.eggDamageTaken(11,false)==16,"the damage window opens at once for the eggs that follow");
  for(int i=0;i<90;i++) w.step(v); // elapsed 90
  require(w.danger(0,0),"the second burst still fires: the attack is not cancelled");
 }
 // --- Defeat resets the emulsion; no poison, no grab, no one-shot ---
 {
  TonkotsuTitan w; w.emulsion=EmulsionState::Unstable; w.separatingTicks=100; w.separationsForced=2;
  w.defeat();
  require(w.emulsion==EmulsionState::Mixing && w.separatingTicks==0,"defeat resets the emulsion");
  require(!w.poisons() && !w.grabs(),"he never poisons or grabs");
  for(auto e:{EmulsionState::Mixing,EmulsionState::Stable,EmulsionState::Unstable,EmulsionState::Separating}) {
   w.emulsion=e;
   for(auto a:{TonkotsuAttack::CollagenCage,TonkotsuAttack::BrothTension,TonkotsuAttack::EmulsionFailure}) {
    w.attack=a;
    require(w.damage()<100,"no Tonkotsu attack one-shots a level-1 player (100 HP)");
   }
  }
 }
 // --- Encounter: the HP ceiling holds (600 solo), and the window pays ---
 {
  std::array<BuildModifiers,12> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  // An uncharged egg deals 11 at Mixing and never disrupts the cycle.
  {
   TonkotsuTitanEncounter enc(BossId::TonkotsuTitan,600,350,1);
   require(enc.bossMaxHealth==600,"solo Tonkotsu Titan still has 600 HP (the ceiling holds)");
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   enc.boss.x=0; enc.boss.z=-2;
   auto in=idle(); in[0].fire=true; enc.step(in);
   const int before=enc.bossHealth;
   for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
   require(enc.bossHealth==before-11,"an uncharged egg deals 11 at Mixing");
   require(enc.boss.emulsion==EmulsionState::Mixing && enc.boss.separationsForced==0,"the uncharged egg did not disrupt the cycle");
  }
  // An uncharged egg during Unstable deals 11 and does NOT force a separation.
  {
   TonkotsuTitanEncounter enc(BossId::TonkotsuTitan,600,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   enc.boss.x=0; enc.boss.z=-2; enc.boss.emulsion=EmulsionState::Unstable;
   auto in=idle(); in[0].fire=true; enc.step(in);
   const int before=enc.bossHealth;
   for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
   require(enc.bossHealth==before-11,"an uncharged egg deals 11 in Unstable");
   require(enc.boss.emulsion==EmulsionState::Unstable && enc.boss.separationsForced==0,"the uncharged egg did not force a separation");
  }
  // A charged egg during Unstable forces the separation (no bonus on
  // the forcing egg itself), and the eggs that follow deal +50%.
  {
   TonkotsuTitanEncounter enc(BossId::TonkotsuTitan,600,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   enc.boss.x=0; enc.boss.z=-2; enc.boss.emulsion=EmulsionState::Unstable;
   enc.boss.state=BossState::Telegraph; enc.boss.timer=1000; // hold him still for the charge
   auto in=idle(); in[0].charge=true;
   for(int i=0;i<60;i++) enc.step(in); // full charge
   in[0].charge=false; enc.step(in); // release: the charged egg flies
   const int before=enc.bossHealth;
   for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
   require(enc.bossHealth==before-33,"the forcing charged egg deals 33 (no bonus on itself)");
   require(enc.boss.emulsion==EmulsionState::Separating && enc.boss.separationsForced==1,"the charged egg forced the separation");
   // The next uncharged egg deals the separated 16. The throw has a
   // 0.2s cooldown from the forcing egg, so hold fire until the egg is
   // actually in flight, then go idle.
   in=idle(); in[0].fire=true;
   for(int i=0;i<60;i++) { enc.step(in); bool flying=false; for(auto& e:enc.arena.eggs) if(e.active) flying=true; if(flying) break; }
   in=idle();
   const int after=enc.bossHealth;
   for(int i=0;i<60 && enc.bossHealth==after;i++) enc.step(idle());
   require(enc.bossHealth==after-16,"an uncharged egg deals 16 while the broth is separated");
   require(enc.boss.emulsion==EmulsionState::Separating,"the window is still open after the second egg");
  }
  // The cage's weak opening: a player standing in it is not stunned.
  {
   TonkotsuTitanEncounter enc(BossId::TonkotsuTitan,600,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=2; pl.z=3.5f; pl.health=100;
   enc.boss.x=0; enc.boss.z=-2; enc.boss.cageWeakAngle=0;
   forceTelegraph(enc.boss,TonkotsuAttack::CollagenCage);
   for(int i=0;i<5;i++) enc.step(idle());
   require(pl.stunTicks==0 && pl.health==100,"a player in the weak opening is not stunned");
   // The same cage, the same angle, the center: stunned.
   TonkotsuTitanEncounter enc2(BossId::TonkotsuTitan,600,350,1);
   enc2.applyBuilds(builds);
   auto& pl2=enc2.arena.players[0];
   pl2.x=0; pl2.z=3.5f; pl2.health=100;
   enc2.boss.x=0; enc2.boss.z=-2; enc2.boss.cageWeakAngle=0;
   forceTelegraph(enc2.boss,TonkotsuAttack::CollagenCage);
   for(int i=0;i<5;i++) enc2.step(idle());
   require(pl2.stunTicks>0 && pl2.health==100,"a player at the cage center is stunned");
  }
 }
 std::cout<<"tonkotsu_emulsion checks="<<checks<<" PASS\n"; return 0;
}

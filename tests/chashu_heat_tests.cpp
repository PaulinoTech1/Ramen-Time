// The Chashu Emperor, reworked (Three Boars PIG-01): heat-control
// states. The Fire Boar runs hotter the longer the fight goes: heat
// rises by 1 every time an attack completes (capped at Overheat, 3),
// and only a fully-charged egg cools him (1 heat per charged hit;
// uncharged eggs never cool). As heat rises his attacks come faster
// (Impact bursts earlier, Render widens sooner, Roast rolls faster);
// at Overheat he vents and eggs deal +50%. Damage numbers never change
// with heat, the solo HP stays 550, and he still never stuns, poisons,
// or grabs: mechanics-first difficulty, no HP inflation, no one-shot.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/chashu_emperor.h"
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
// Drive a ChashuEmperor to a chosen attack's Execute phase with the
// telegraph already set up (impact circle / roll target as the Approach
// transition would set them for a target at (0, 3.5), boss at (0, -2)).
// Heat is left untouched, so callers set it before or after.
static void forceTelegraph(ChashuEmperor& w,ChashuAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==ChashuAttack::BraisedImpact) {
  w.impactX=0; w.impactZ=3.5f; w.impactMarked=true;
 } else if(a==ChashuAttack::RollingRoast) {
  w.rollX=0; w.rollZ=3.5f;
 }
}
// Step one full attack cycle (Approach 60 + telegraph + execute +
// recovery) from Approach, returning the attack that ran.
static ChashuAttack runCycle(ChashuEmperor& w,const std::array<CombatantView,12>& v) {
 for(int i=0;i<60;i++) w.step(v);
 require(w.state==BossState::Telegraph,"a cycle starts in Telegraph");
 const ChashuAttack a=w.attack;
 for(int i=0;i<ChashuEmperor::telegraphTicks(a)+ChashuEmperor::executeTicks(a)+ChashuEmperor::recoveryTicks(a);i++) w.step(v);
 require(w.state==BossState::Approach,"a cycle ends back in Approach");
 return a;
}
int main() {
 // --- Heat starts at Simmer (0), and the four states are named ---
 {
  ChashuEmperor w;
  require(w.heat==0 && w.heatState()==ChashuHeat::Simmer,"heat starts at Simmer (0)");
  require(w.impactBurstTick()==30,"Simmer bursts at execute tick 30");
  require(w.renderDurationTicks()==120,"Simmer renders over 120 ticks");
  require(w.rollSpeed()==.12f,"Simmer rolls at 0.12/tick");
  require(w.eggDamageTaken(11,false)==11,"Simmer takes base egg damage");
 }
 // --- Heat rises by 1 per completed attack, capped at Overheat (3) ---
 {
  ChashuEmperor w;
  auto v=viewsAt(0,3.5f);
  runCycle(w,v);
  require(w.heat==1 && w.heatState()==ChashuHeat::Warm,"one completed attack: Warm (1)");
  runCycle(w,v);
  require(w.heat==2 && w.heatState()==ChashuHeat::Boil,"two completed attacks: Boil (2)");
  runCycle(w,v);
  require(w.heat==3 && w.heatState()==ChashuHeat::Overheat,"three completed attacks: Overheat (3)");
  runCycle(w,v);
  require(w.heat==3,"heat caps at Overheat (3), a fourth attack adds nothing");
 }
 // --- Braised Impact bursts earlier as heat rises: 30/25/20/15 ---
 {
  for(int heat=0;heat<=3;heat++) {
   ChashuEmperor w; w.heat=heat;
   require(w.impactBurstTick()==30-5*heat,"the burst tick is 30 - 5*heat");
   forceTelegraph(w,ChashuAttack::BraisedImpact);
   auto v=viewsAt(0,3.5f);
   w.step(v); // telegraph -> Execute
   require(w.state==BossState::Execute,"Braised Impact enters Execute");
   for(int i=0;i<w.impactBurstTick()-1;i++) w.step(v);
   require(!w.danger(0,3.5f),"the circle does not burst before the heat-adjusted tick");
   w.step(v);
   require(w.state==BossState::Execute && w.elapsed==w.impactBurstTick(),"the heat-adjusted burst tick is reached");
   require(w.danger(0,3.5f),"a player on the marked circle is in the burst");
   require(w.damage()==30,"the burst still deals 30 at any heat");
  }
 }
 // --- Fat Render widens sooner as heat rises: 120/90/60/30 ticks ---
 {
  for(int heat=0;heat<=3;heat++) {
   ChashuEmperor w; w.heat=heat; w.attack=ChashuAttack::FatRender; w.elapsed=0;
   require(w.renderDurationTicks()==120-30*heat,"the render duration is 120 - 30*heat ticks");
   require(w.renderRadius()==1.f,"the slick starts at radius 1.0 at any heat");
   w.elapsed=w.renderDurationTicks()/2;
   require(w.renderRadius()==2.f,"the slick is radius 2.0 halfway through at any heat");
   w.elapsed=w.renderDurationTicks();
   require(w.renderRadius()==3.f,"the slick reaches radius 3.0 at the end at any heat");
   w.elapsed=0;
   forceTelegraph(w,ChashuAttack::FatRender);
   auto near=viewsAt(0,-1.f); // 1.0 from the Emperor at (0,-2)
   w.step(near); // telegraph -> Execute
   w.step(near); // first Execute tick: the slick is live
   require(w.danger(0,-1.f),"a player inside the fresh slick is in danger at any heat");
   require(w.damage()==10,"the render still deals 10 at any heat");
  }
 }
 // --- Rolling Roast rolls faster as heat rises: 0.12/0.15/0.18/0.21 ---
 {
  for(int heat=0;heat<=3;heat++) {
   ChashuEmperor w; w.heat=heat;
   require(w.rollSpeed()==.12f+.03f*static_cast<float>(heat),"the roll speed is 0.12 + 0.03*heat");
   forceTelegraph(w,ChashuAttack::RollingRoast);
   auto v=viewsAt(0,3.5f);
   w.step(v); // telegraph -> Execute
   const float before=w.z;
   w.step(v); // first Execute tick: the roll starts
   require(w.z-before>w.rollSpeed()-.001f && w.z-before<w.rollSpeed()+.001f,"one roll tick moves the Emperor by the heat-adjusted speed");
   require(w.damage()==20,"the roll still deals 20 at any heat"); // balance pass 2026-12-09
  }
 }
 // --- Only a fully-charged egg cools him; uncharged eggs never cool ---
 {
  ChashuEmperor w; w.heat=2;
  w.onEggHit(false);
  require(w.heat==2,"an uncharged egg never cools him");
  w.onEggHit(true);
  require(w.heat==1,"a charged egg cools him by 1");
  w.onEggHit(true);
  require(w.heat==0,"a second charged egg cools him to Simmer");
  w.onEggHit(true);
  require(w.heat==0,"cooling floors at Simmer (0)");
  require(w.eggDamageTaken(11,false)==11 && w.eggDamageTaken(33,true)==33,"below Overheat, eggs deal base damage");
 }
 // --- Overheat vent: eggs deal +50% while he is overheated ---
 {
  ChashuEmperor w; w.heat=3;
  require(w.eggDamageTaken(11,false)==16,"an uncharged egg deals 16 vented (11 x 1.5)");
  require(w.eggDamageTaken(33,true)==49,"a charged egg deals 49 vented (33 x 1.5)");
  require(w.damage()==30,"the vent changes incoming damage only; his attacks still deal 30");
  w.defeat();
  require(w.heat==0,"defeat resets the heat");
 }
 // --- No stun, poison, or grab at any heat; no one-shot ever ---
 {
  ChashuEmperor w; w.heat=3;
  require(!w.stuns() && !w.poisons() && !w.grabs(),"Overheat still neither stuns, poisons, nor grabs");
  for(int heat=0;heat<=3;heat++) {
   w.heat=heat;
   for(auto a:{ChashuAttack::BraisedImpact,ChashuAttack::FatRender,ChashuAttack::RollingRoast}) {
    w.attack=a;
    require(w.damage()<100,"no Chashu attack one-shots a level-1 player (100 HP)");
   }
  }
 }
 // --- Encounter: the HP ceiling holds (550 solo), and the vent applies ---
 {
  std::array<BuildModifiers,12> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  // An uncharged egg deals 11 at Simmer and 16 at Overheat, and an
  // uncharged egg never cools him.
  {
   ChashuEmperorEncounter enc(BossId::ChashuEmperor,550,350,1);
   require(enc.bossMaxHealth==550,"solo Chashu Emperor still has 550 HP (the ceiling holds)");
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   enc.boss.x=0; enc.boss.z=-2; enc.boss.heat=3;
   auto in=idle(); in[0].fire=true; enc.step(in);
   const int before=enc.bossHealth;
   for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
   require(enc.bossHealth==before-16,"an uncharged egg deals 16 to the overheated Emperor");
   require(enc.boss.heat==3,"the uncharged egg did not cool him");
  }
  // A charged egg at Overheat deals the vented 49 and cools him to Boil.
  {
   ChashuEmperorEncounter enc(BossId::ChashuEmperor,550,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   enc.boss.x=0; enc.boss.z=-2; enc.boss.heat=3;
   enc.boss.state=BossState::Telegraph; enc.boss.timer=1000; // hold him still for the charge
   auto in=idle(); in[0].charge=true;
   for(int i=0;i<60;i++) enc.step(in); // full charge
   in[0].charge=false; enc.step(in); // release: the charged egg flies
   const int before=enc.bossHealth;
   for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
   require(enc.bossHealth==before-49,"a charged egg deals 49 to the overheated Emperor (33 x 1.5)");
   require(enc.boss.heat==2,"the charged egg cooled him to Boil (2)");
  }
  // A charged egg at Simmer deals the plain 33 and heat stays floored.
  {
   ChashuEmperorEncounter enc(BossId::ChashuEmperor,550,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   enc.boss.x=0; enc.boss.z=-2; enc.boss.heat=0;
   enc.boss.state=BossState::Telegraph; enc.boss.timer=1000;
   auto in=idle(); in[0].charge=true;
   for(int i=0;i<60;i++) enc.step(in);
   in[0].charge=false; enc.step(in);
   const int before=enc.bossHealth;
   for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
   require(enc.bossHealth==before-33,"a charged egg deals 33 at Simmer (no vent)");
   require(enc.boss.heat==0,"cooling floors at Simmer (0)");
  }
 }
 std::cout<<"chashu_heat checks="<<checks<<" PASS\n"; return 0;
}

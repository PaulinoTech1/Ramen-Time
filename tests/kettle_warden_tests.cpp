// The Kettle Warden (Canal District, regional chicken 1): the boss state
// machine (Pressure Debt, Vacuum Snap, Boiler Fatigue) and the
// RegionalBossEncounter wrapper (Arena player/egg physics + boss AI +
// egg-boss hits + boss-player damage + defeat + reward).
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/boss_progress.h"
#include "../gameplay/bosses/kettle_warden.h"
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
// Drive a KettleWarden to a chosen attack's Execute phase with the
// telegraph already set up (panels / suction / vessel as the Approach
// transition would set them for a target at (0, 3.5)).
static void forceTelegraph(KettleWarden& w,KettleAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==KettleAttack::PressureDebt) {
  w.panelCount=3;
  const float px[3]={0,2.5f,-2.5f},pz[3]={3.5f,3.5f,3.5f};
  for(int i=0;i<3;i++) { w.panelX[i]=px[i]; w.panelZ[i]=pz[i]; w.panelVented[i]=false; w.panelBurst[i]=false; }
 } else if(a==KettleAttack::VacuumSnap) {
  w.suctionX=0; w.suctionZ=3.5f; w.burstFired=false;
 } else {
  w.vesselStress=0; w.vesselRuptured=false;
 }
}
int main() {
 // --- Boss state machine: Approach walks, then Telegraph/Execute/Recovery ---
 {
  KettleWarden w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"Kettle Warden starts in Approach at (0,-2)");
  auto v=viewsAt(0,3.5f);
  // Approach: 60 ticks, walking slowly toward the player.
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==KettleWarden::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  const KettleAttack first=w.attack;
  // Telegraph -> Execute -> Recovery -> Approach.
  for(int i=0;i<KettleWarden::telegraphTicks(first);i++) w.step(v);
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<KettleWarden::executeTicks(first);i++) w.step(v);
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Approach,"recovery ends in Approach");
  // No immediate repeat of the same attack.
  KettleAttack seen[6]{};
  for(int k=0;k<6;k++) {
   for(int i=0;i<60;i++) w.step(v);
   seen[k]=w.attack;
   for(int i=0;i<KettleWarden::telegraphTicks(w.attack)+KettleWarden::executeTicks(w.attack)+60;i++) w.step(v);
  }
  for(int k=1;k<6;k++) require(seen[k]!=seen[k-1],"no immediate repeat of an attack");
 }
 // --- Pressure Debt: panels burst at execute tick 60; vented panels do not ---
 {
  KettleWarden w; forceTelegraph(w,KettleAttack::PressureDebt);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Pressure Debt enters Execute");
  // Vent panel 1 (at 1.5, 3.5) with an egg.
  require(w.ventPanelAt(2.5f,3.5f),"an egg over a panel vents it");
  require(w.panelVented[1] && !w.panelVented[0],"only the egged panel vents");
  require(!w.ventPanelAt(2.5f,3.5f),"a vented panel cannot vent twice");
  require(!w.ventPanelAt(5,5),"an egg far from any panel vents nothing");
  // Step to the burst tick (elapsed 60).
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==60,"burst tick reached");
  require(w.panelBurst[0] && !w.panelBurst[1] && w.panelBurst[2],"unvented panels burst; the vented panel does not");
  require(w.danger(0,3.5f),"a player on an unvented burst panel is in danger");
  require(!w.danger(2.5f,3.5f),"a player on the vented panel is safe");
  require(!w.danger(0,0),"a player far from the panels is safe");
  require(w.damage()==20,"Pressure Debt deals 20");
  w.step(v); // elapsed 61: the burst is over
  require(!w.danger(0,3.5f),"the burst only lasts one tick");
  require(!w.stuns() && !w.poisons() && !w.grabs(),"Pressure Debt neither stuns, poisons, nor grabs");
 }
 // --- Vacuum Snap: the burst fires at execute tick 45 toward the nearest player ---
 {
  KettleWarden w; forceTelegraph(w,KettleAttack::VacuumSnap);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.suctionActive(),"suction is active during the Vacuum Snap Execute");
  for(int i=0;i<45;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==45,"burst tick reached");
  require(w.burstFired,"the burst fired");
  require(w.danger(0,3.5f),"a player in the burst cone (directly ahead) is in danger");
  require(!w.danger(5,3.5f),"a player off to the side is outside the cone");
  require(w.damage()==15,"Vacuum Snap deals 15");
  w.step(v);
  require(!w.suctionActive(),"suction ends after the burst");
  require(!w.danger(0,3.5f),"the burst only lasts one tick");
 }
 // --- Boiler Fatigue: three strikes, the third ruptures the vessel ---
 {
  KettleWarden w; forceTelegraph(w,KettleAttack::BoilerFatigue);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  for(int i=0;i<20;i++) w.step(v);
  require(w.elapsed==20 && w.vesselStress==1 && !w.vesselRuptured,"first strike at tick 20 (stress 1)");
  for(int i=0;i<20;i++) w.step(v);
  require(w.elapsed==40 && w.vesselStress==2 && !w.vesselRuptured,"second strike at tick 40 (stress 2)");
  for(int i=0;i<20;i++) w.step(v);
  require(w.elapsed==60 && w.vesselStress==3 && w.vesselRuptured,"third strike at tick 60 ruptures the vessel");
  require(w.danger(0,-3.5f),"a player at the vessel is in the rupture");
  require(w.danger(2,-3.5f),"a player 2 units away is still in the radius-3 rupture");
  require(!w.danger(4,-3.5f),"a player 4 units away is outside the rupture");
  require(w.damage()==25,"Boiler Fatigue deals 25");
  w.step(v);
  require(!w.danger(0,-3.5f),"the rupture only lasts one tick");
 }
 // --- Defeat ---
 {
  KettleWarden w;
  w.defeat();
  require(w.state==BossState::Defeated,"defeat() sets Defeated");
  auto v=viewsAt(0,3.5f);
  w.step(v);
  require(w.state==BossState::Defeated,"a defeated boss does not step");
 }
 // --- Encounter: scaling, egg hits, boss damage, defeat, reward ---
 {
  // Solo: 400 HP. Duo: 550. Quad: 850. A fifth player does not add more.
  require(KettleWardenEncounter(BossId::KettleWarden,400,300,1).bossMaxHealth==400,"solo Kettle Warden has 400 HP");
  require(KettleWardenEncounter(BossId::KettleWarden,400,300,3).bossMaxHealth==550,"duo Kettle Warden has 550 HP");
  require(KettleWardenEncounter(BossId::KettleWarden,400,300,15).bossMaxHealth==850,"quad Kettle Warden has 850 HP");
  KettleWardenEncounter enc(BossId::KettleWarden,400,300,1);
  require(enc.bossHealth==400 && !enc.defeated,"encounter starts with full HP and undefeated");
  // Default builds (level-1 baseline) so damage is unmodified.
  std::array<BuildModifiers,12> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  enc.applyBuilds(builds);
  // Place player 0 next to the boss, facing it, and throw an egg.
  auto& pl=enc.arena.players[0];
  pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
  enc.boss.x=0; enc.boss.z=-2; // pin the boss (it walks during Approach)
  // Fire an uncharged egg at the boss.
  auto in=idle();
  in[0].fire=true;
  enc.step(in);
  // The egg needs ~27 ticks to travel 3 units at speed 12; step until it lands or 60 ticks pass.
  int before=enc.bossHealth;
  for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
  require(enc.bossHealth<before,"an egg thrown at the boss reduces its HP");
  require(enc.bossHealth==before-11,"an uncharged egg deals 11 (base 10 x Shoyu Tare +10%)");
  // Boss damage: force a Pressure Debt burst under the player.
  forceTelegraph(enc.boss,KettleAttack::PressureDebt);
  // Put a panel on the player and step to the burst.
  enc.boss.panelX[0]=pl.x; enc.boss.panelZ[0]=pl.z;
  enc.boss.panelVented[0]=false; enc.boss.panelBurst[0]=false;
  // The boss is in Telegraph; step through it and the Execute to the burst.
  for(int i=0;i<1+60;i++) enc.step(idle());
  require(pl.health<100,"the Pressure Debt burst damages a player standing on a panel");
  require(pl.health==100-20,"the burst deals exactly 20 (level-1 baseline, no defense)");
  // Defeat the boss by direct damage (eggs are slow; verify the defeat path).
  enc.bossHealth=5;
  // Throw another egg at the boss.
  pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12;
  enc.boss.x=0; enc.boss.z=-2;
  in=idle(); in[0].fire=true; enc.step(in);
  before=enc.bossHealth;
  for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
  require(enc.defeated && enc.boss.state==BossState::Defeated,"reducing the boss to 0 HP defeats it");
  require(enc.bossHealth==0,"boss HP floors at 0");
  // The defeat grants the Pressure Seal (via BossProgress).
  BossProgress prog;
  auto& rec=prog.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  rec.discovered=true; rec.encountered=true; rec.defeated=true; rec.restaurantLiberated=true; rec.bestPhase=1; rec.victoryCount=1;
  require(sealCount(prog)==1 && validBossProgress(prog),"the Kettle Warden defeat yields the Pressure Seal");
  // A defeated encounter does not step further.
  const int hp=enc.bossHealth;
  enc.step(idle());
  require(enc.bossHealth==hp,"a defeated encounter is inert");
 }
 // --- Regional separation: stacked players part, digits cannot overlap ---
 {
  // The encounter runs a non-combat arena, so the combat-only separation
  // never ran there: two players could share a spot and their overhead
  // numbers overlapped exactly (device finding 2026-11-24, Kettle Warden
  // at 12 players). The encounter sets separateParty, so the 0.64 rule
  // applies here too; the practice target stays disabled (0) and the
  // arena stays non-combat.
  KettleWardenEncounter enc(BossId::KettleWarden,400,300,4095);
  require(enc.arena.separateParty,"a regional encounter separates its party");
  require(!enc.arena.combat && enc.arena.targetHealth==0,"the regional arena is non-combat with the practice target disabled");
  enc.arena.players[9].x=0; enc.arena.players[9].z=3.5f;
  enc.arena.players[11].x=0; enc.arena.players[11].z=3.5f;
  enc.step(idle());
  const float dx=enc.arena.players[9].x-enc.arena.players[11].x,dz=enc.arena.players[9].z-enc.arena.players[11].z;
  require(dx*dx+dz*dz>=.4096f,"two players stacked in the Kettle Warden fight separate to 0.64 in one step");
  for(int i=0;i<59;i++) enc.step(idle());
  const float dx2=enc.arena.players[9].x-enc.arena.players[11].x,dz2=enc.arena.players[9].z-enc.arena.players[11].z;
  require(dx2*dx2+dz2*dz2>=.4096f,"the separation holds across sixty fight ticks");
 }
 // A friend on the boss, not charging, halves the hit on the cook who is charging.
 {
  KettleWardenEncounter bare(BossId::KettleWarden,400,300,1);
  auto& solo=bare.arena.players[0];
  solo.x=0; solo.z=0;
  bare.boss.x=2.f; bare.boss.z=0;
  forceTelegraph(bare.boss,KettleAttack::PressureDebt);
  bare.boss.panelX[0]=solo.x; bare.boss.panelZ[0]=solo.z;
  auto charge=idle(); charge[0].charge=true;
  for(int i=0;i<80 && solo.health==100;i++) bare.step(charge);
  require(solo.health==80,"a charging cook with nobody covering takes the full 20");
  KettleWardenEncounter enc(BossId::KettleWarden,400,300,3);
  auto& victim=enc.arena.players[0];
  auto& cover=enc.arena.players[1];
  victim.x=0; victim.z=0; cover.x=1.5f; cover.z=0; cover.charging=false;
  enc.boss.x=2.f; enc.boss.z=0;
  forceTelegraph(enc.boss,KettleAttack::PressureDebt);
  enc.boss.panelX[0]=victim.x; enc.boss.panelZ[0]=victim.z;
  for(int i=0;i<80 && victim.health==100;i++) enc.step(charge);
  require(victim.health==90,"a friend closer to the boss halves the hit on the charging cook");
 }
 std::cout<<"kettle_warden checks="<<checks<<" PASS\n"; return 0;
}

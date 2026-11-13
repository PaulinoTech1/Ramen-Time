// The Census Hen (Downtown Worcester, regional chicken 2) and Glassbeak
// (Worcester Common, regional chicken 3): the boss state machines
// (Temporary Audit, Unpaid Balance, Red Tape; Fractured Horizon, Prism
// Walk, Shattered Path) and the RegionalBossEncounter wrapper (Arena
// player/egg physics + boss AI + egg-boss hits + boss-player damage +
// defeat + reward).
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/boss_progress.h"
#include "../gameplay/bosses/census_hen.h"
#include "../gameplay/bosses/glassbeak.h"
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
// Drive a CensusHen to a chosen attack's Execute phase with the telegraph
// already set up (audit zone / debt orb / tape bands as the Approach
// transition would set them for a target at (0, 3.5)).
static void forceTelegraph(CensusHen& w,CensusAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==CensusAttack::TemporaryAudit) {
  w.auditX=0; w.auditZ=3.5f; w.auditActive=true;
 } else if(a==CensusAttack::UnpaidBalance) {
  w.debtX=0; w.debtZ=3.5f; w.debtArmed=true; w.debtSettled=false;
 } else {
  w.tapeZ[0]=2.f; w.tapeZ[1]=4.5f; w.tapeActive=true;
 }
}
// Drive a Glassbeak to a chosen attack's Execute phase with the telegraph
// already set up (sweep / prism points / shards as the Approach
// transition would set them for a target at (0, 3.5), boss at (0, -2)).
static void forceTelegraph(Glassbeak& w,GlassAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==GlassAttack::FracturedHorizon) {
  w.sweepZ=-4.f;
 } else if(a==GlassAttack::PrismWalk) {
  w.prismIndex=0;
 } else {
  const float sz[5]={-0.5f,1.f,2.5f,4.f,4.5f};
  for(int i=0;i<5;i++) { w.shardX[i]=0; w.shardZ[i]=sz[i]; }
  w.shardBurst=false;
 }
}
int main() {
 // --- Census Hen state machine: Approach walks, then Telegraph/Execute/Recovery ---
 {
  CensusHen w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"Census Hen starts in Approach at (0,-2)");
  auto v=viewsAt(0,3.5f);
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==CensusHen::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  const CensusAttack first=w.attack;
  for(int i=0;i<CensusHen::telegraphTicks(first);i++) w.step(v);
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<CensusHen::executeTicks(first);i++) w.step(v);
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<CensusHen::recoveryTicks(first);i++) w.step(v);
  require(w.state==BossState::Approach,"recovery ends in Approach");
  CensusAttack seen[6]{};
  for(int k=0;k<6;k++) {
   for(int i=0;i<60;i++) w.step(v);
   seen[k]=w.attack;
   for(int i=0;i<CensusHen::telegraphTicks(w.attack)+CensusHen::executeTicks(w.attack)+CensusHen::recoveryTicks(w.attack);i++) w.step(v);
  }
  for(int k=1;k<6;k++) require(seen[k]!=seen[k-1],"no immediate repeat of a Census attack");
 }
 // --- Temporary Audit: the zone stuns for the whole execution, 0 damage ---
 {
  CensusHen w; forceTelegraph(w,CensusAttack::TemporaryAudit);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Temporary Audit enters Execute");
  require(w.stuns(),"Temporary Audit stuns during Execute");
  require(!w.poisons() && !w.grabs(),"Temporary Audit neither poisons nor grabs");
  w.step(v); // first Execute tick: the audit zone is live
  require(w.danger(0,3.5f),"a player inside the audit zone is in danger");
  require(!w.danger(0,0),"a player outside the audit zone is safe");
  require(w.damage()==0,"Temporary Audit deals 0 direct damage");
  for(int i=0;i<100;i++) w.step(v);
  require(w.state==BossState::Execute && w.danger(0,3.5f),"the audit zone lasts through the long execution");
  for(int i=0;i<80;i++) w.step(v);
  require(w.state==BossState::Recovery,"the 180-tick audit execution ends in Recovery");
  require(!w.stuns(),"the audit stops stunning in Recovery");
 }
 // --- Unpaid Balance: the orb detonates at execute tick 30 unless paid ---
 {
  CensusHen w; forceTelegraph(w,CensusAttack::UnpaidBalance);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Unpaid Balance enters Execute");
  require(!w.danger(0,3.5f),"the debt does not detonate before tick 30");
  // Pay it with an egg before the detonation.
  require(w.ventPanelAt(0,3.5f),"an egg over the debt orb pays the balance");
  require(w.debtSettled,"the balance is settled");
  require(!w.ventPanelAt(0,3.5f),"a settled balance cannot be paid twice");
  for(int i=0;i<60;i++) w.step(v);
  require(!w.danger(0,3.5f),"a paid balance never detonates");
  require(w.damage()==10,"Unpaid Balance deals 10 when it detonates");
 }
 {
  CensusHen w; forceTelegraph(w,CensusAttack::UnpaidBalance);
  auto v=viewsAt(0,3.5f);
  require(!w.ventPanelAt(5,5),"an egg far from the orb pays nothing");
  w.step(v); // telegraph -> Execute
  for(int i=0;i<30;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==30,"detonation tick reached");
  require(w.danger(0,3.5f),"a player on the unpaid orb is in the detonation");
  require(!w.danger(0,0),"a player 3.5 units away is outside the radius-2 detonation");
  require(w.damage()==10,"Unpaid Balance deals 10");
  w.step(v);
  require(!w.danger(0,3.5f),"the detonation only lasts one tick");
 }
 // --- Red Tape: the bands poison for the whole execution, 0 damage ---
 {
  CensusHen w; forceTelegraph(w,CensusAttack::RedTape);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Red Tape enters Execute");
  require(w.poisons(),"Red Tape poisons during Execute");
  require(!w.stuns() && !w.grabs(),"Red Tape neither stuns nor grabs");
  w.step(v); // first Execute tick: the tape bands are live
  require(w.danger(0,2.f),"a player on the lower tape band is in danger");
  require(w.danger(0,4.5f),"a player on the upper tape band is in danger");
  require(!w.danger(0,3.5f),"a player between the bands is safe");
  require(w.damage()==0,"Red Tape deals 0 direct damage");
  w.step(v);
  require(w.danger(0,2.f),"the tape bands last through the execution");
 }
 // --- Census Hen defeat ---
 {
  CensusHen w;
  w.defeat();
  require(w.state==BossState::Defeated,"defeat() sets Defeated");
  auto v=viewsAt(0,3.5f);
  w.step(v);
  require(w.state==BossState::Defeated,"a defeated boss does not step");
  require(!w.stuns() && !w.poisons(),"a defeated Hen neither stuns nor poisons");
 }
 // --- Glassbeak state machine: Approach walks, then Telegraph/Execute/Recovery ---
 {
  Glassbeak w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"Glassbeak starts in Approach at (0,-2)");
  auto v=viewsAt(0,3.5f);
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==Glassbeak::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  const GlassAttack first=w.attack;
  for(int i=0;i<Glassbeak::telegraphTicks(first);i++) w.step(v);
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<Glassbeak::executeTicks(first);i++) w.step(v);
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<Glassbeak::recoveryTicks(first);i++) w.step(v);
  require(w.state==BossState::Approach,"recovery ends in Approach");
  GlassAttack seen[6]{};
  for(int k=0;k<6;k++) {
   for(int i=0;i<60;i++) w.step(v);
   seen[k]=w.attack;
   for(int i=0;i<Glassbeak::telegraphTicks(w.attack)+Glassbeak::executeTicks(w.attack)+Glassbeak::recoveryTicks(w.attack);i++) w.step(v);
  }
  for(int k=1;k<6;k++) require(seen[k]!=seen[k-1],"no immediate repeat of a Glassbeak attack");
 }
 // --- Fractured Horizon: the line sweeps z=-4 to z=4.5 over the execution ---
 {
  Glassbeak w; forceTelegraph(w,GlassAttack::FracturedHorizon);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Fractured Horizon enters Execute");
  require(!w.stuns() && !w.poisons() && !w.grabs(),"Fractured Horizon neither stuns, poisons, nor grabs");
  w.step(v); // first Execute tick: the line starts sweeping
  require(w.danger(0,-3.9f),"a player on the sweeping line is in danger");
  require(!w.danger(0,0),"a player ahead of the line is safe for now");
  require(w.damage()==15,"Fractured Horizon deals 15");
  for(int i=0;i<44;i++) w.step(v);
  require(w.elapsed==45,"mid-sweep reached");
  require(w.danger(0,0.3f),"the line has swept to the middle of the arena");
  require(!w.danger(0,-3.9f),"the line has left its starting edge");
  for(int i=0;i<45;i++) w.step(v);
  require(w.state==BossState::Recovery,"the 90-tick sweep ends in Recovery");
  require(!w.danger(0,4.4f),"the sweep is over in Recovery");
 }
 // --- Prism Walk: three blinks, each flash stuns within 2.0 for one tick ---
 {
  Glassbeak w; forceTelegraph(w,GlassAttack::PrismWalk);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Prism Walk enters Execute");
  require(w.stuns(),"Prism Walk stuns during Execute");
  w.step(v); // elapsed 1: first blink to (0, 2)
  require(w.x==0 && w.z==2.f,"the first blink lands on the middle prism point");
  require(w.danger(0,2.f),"a player at the landing point is in the flash");
  require(!w.danger(0,-2.f),"a player at the old point is outside the flash");
  require(w.damage()==0,"Prism Walk deals 0 direct damage");
  w.step(v); // elapsed 2: the flash is over
  require(!w.danger(0,2.f),"the flash only lasts one tick");
  for(int i=0;i<19;i++) w.step(v); // elapsed 21: second blink to (4, -2)
  require(w.x==4.f && w.z==-2.f,"the second blink lands on the east prism point");
  require(w.danger(4,-2.f),"a player at the east point is in the second flash");
  for(int i=0;i<20;i++) w.step(v); // elapsed 41: third blink to (-4, -2)
  require(w.x==-4.f && w.z==-2.f,"the third blink lands on the west prism point");
  for(int i=0;i<19;i++) w.step(v);
  require(w.state==BossState::Recovery,"the 60-tick prism walk ends in Recovery");
 }
 // --- Shattered Path: the shards shatter at execute tick 45 ---
 {
  Glassbeak w; forceTelegraph(w,GlassAttack::ShatteredPath);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Shattered Path enters Execute");
  for(int i=0;i<30;i++) w.step(v);
  require(!w.danger(0,1.f),"the shards do not shatter before tick 45");
  for(int i=0;i<15;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==45,"shatter tick reached");
  require(w.danger(0,1.f),"a player on a shard is in the shatter");
  require(w.danger(0,4.f),"a player on the far shard is in the shatter");
  require(!w.danger(2,1.f),"a player 2 units off the line is outside the shatter");
  require(w.damage()==18,"Shattered Path deals 18");
  w.step(v);
  require(!w.danger(0,1.f),"the shatter only lasts one tick");
 }
 // --- Glassbeak defeat ---
 {
  Glassbeak w;
  w.defeat();
  require(w.state==BossState::Defeated,"defeat() sets Defeated");
  auto v=viewsAt(0,3.5f);
  w.step(v);
  require(w.state==BossState::Defeated,"a defeated boss does not step");
 }
 // --- Encounters: scaling, egg hits, boss damage, defeat, reward ---
 {
  // Census Hen: solo 450, duo 800, quad 1500. Glassbeak: 500, 850, 1550.
  require(CensusHenEncounter(BossId::CensusHen,450,350,1).bossMaxHealth==450,"solo Census Hen has 450 HP");
  require(CensusHenEncounter(BossId::CensusHen,450,350,3).bossMaxHealth==800,"duo Census Hen has 800 HP");
  require(CensusHenEncounter(BossId::CensusHen,450,350,15).bossMaxHealth==1500,"quad Census Hen has 1500 HP");
  require(GlassbeakEncounter(BossId::Glassbeak,500,350,1).bossMaxHealth==500,"solo Glassbeak has 500 HP");
  require(GlassbeakEncounter(BossId::Glassbeak,500,350,3).bossMaxHealth==850,"duo Glassbeak has 850 HP");
  require(GlassbeakEncounter(BossId::Glassbeak,500,350,15).bossMaxHealth==1550,"quad Glassbeak has 1550 HP");
  std::array<BuildModifiers,12> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  // An uncharged egg deals 11 to each boss (base 10 x Shoyu Tare +10%).
  for(int boss=0;boss<2;boss++) {
   if(boss==0) {
    CensusHenEncounter enc(BossId::CensusHen,450,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.bossHealth==before-11,"an uncharged egg deals 11 to the Census Hen");
   } else {
    GlassbeakEncounter enc(BossId::Glassbeak,500,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.bossHealth==before-11,"an uncharged egg deals 11 to Glassbeak");
   }
  }
  // The Census Hen's Unpaid Balance detonates for 10 in the encounter.
  {
   CensusHenEncounter enc(BossId::CensusHen,450,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,CensusAttack::UnpaidBalance);
   enc.boss.debtX=pl.x; enc.boss.debtZ=pl.z; // the orb sits on the player
   for(int i=0;i<1+30;i++) enc.step(idle());
   require(pl.health==100-10,"the Unpaid Balance detonation deals exactly 10");
  }
  // An egg over the debt orb pays it: no detonation, no boss damage.
  {
   CensusHenEncounter enc(BossId::CensusHen,450,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=3.5f; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,CensusAttack::UnpaidBalance);
   auto in=idle(); in[0].fire=true; enc.step(in);
   for(int i=0;i<60;i++) enc.step(idle());
   require(enc.boss.debtSettled,"the egg paid the balance in the encounter");
   require(pl.health==100,"a paid balance never detonates");
   require(enc.bossHealth==450,"the paying egg never reaches the boss");
  }
  // The Census Hen's Temporary Audit stuns in the encounter.
  {
   CensusHenEncounter enc(BossId::CensusHen,450,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=3.5f; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,CensusAttack::TemporaryAudit);
   for(int i=0;i<5;i++) enc.step(idle());
   require(pl.stunTicks>0,"the audit stuns a player standing in the zone");
   require(pl.health==100,"the audit deals no direct damage");
  }
  // Glassbeak's Fractured Horizon hits once per sweep in the encounter.
  {
   GlassbeakEncounter enc(BossId::Glassbeak,500,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=0; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,GlassAttack::FracturedHorizon);
   for(int i=0;i<1+90;i++) enc.step(idle());
   require(pl.health==100-15,"the sweeping line hits exactly once per sweep (15)");
  }
  // Glassbeak's Shattered Path shatters for 18 in the encounter.
  {
   GlassbeakEncounter enc(BossId::Glassbeak,500,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,GlassAttack::ShatteredPath);
   for(int i=0;i<1+45;i++) enc.step(idle());
   require(pl.health==100-18,"the Shattered Path shatter deals exactly 18");
  }
  // Defeat either boss by direct damage; the seals follow in BossProgress.
  for(int boss=0;boss<2;boss++) {
   if(boss==0) {
    CensusHenEncounter enc(BossId::CensusHen,450,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    enc.bossHealth=5;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.defeated && enc.boss.state==BossState::Defeated,"reducing the Census Hen to 0 HP defeats it");
    require(enc.bossHealth==0,"boss HP floors at 0");
    const int hp=enc.bossHealth;
    enc.step(idle());
    require(enc.bossHealth==hp,"a defeated encounter is inert");
   } else {
    GlassbeakEncounter enc(BossId::Glassbeak,500,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    enc.bossHealth=5;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.defeated && enc.boss.state==BossState::Defeated,"reducing Glassbeak to 0 HP defeats it");
   }
  }
  BossProgress prog;
  auto& c=prog.bosses[static_cast<std::size_t>(BossId::CensusHen)];
  c.discovered=true; c.encountered=true; c.defeated=true; c.restaurantLiberated=true; c.bestPhase=1; c.victoryCount=1;
  require(sealCount(prog)==1 && validBossProgress(prog),"the Census Hen defeat yields the Ledger Seal");
  auto& g=prog.bosses[static_cast<std::size_t>(BossId::Glassbeak)];
  g.discovered=true; g.encountered=true; g.defeated=true; g.restaurantLiberated=true; g.bestPhase=1; g.victoryCount=1;
  require(sealCount(prog)==2 && validBossProgress(prog),"both new defeats yield two seals");
 }
 std::cout<<"census_glassbeak checks="<<checks<<" PASS\n"; return 0;
}

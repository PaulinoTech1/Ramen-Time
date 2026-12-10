// The three optional pig bosses (Susano M6): the Chashu Emperor
// (Kelley Square pork house), the Tonkotsu Titan (Canal broth lab),
// and the Truffle Tyrant (Worcester Common truffle house). The boss
// state machines (Braised Impact, Fat Render, Rolling Roast; Collagen
// Cage, Broth Tension, Emulsion Failure; Aromatic Overload, Perfect
// Plate, Critics' Rejection) and the RegionalBossEncounter wrapper
// (Arena player/egg physics + boss AI + egg-boss hits + boss-player
// damage + defeat + reward). Pigs grant no seal: the seal count is
// unchanged by a pig victory.
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/boss_progress.h"
#include "../gameplay/bosses/chashu_emperor.h"
#include "../gameplay/bosses/tonkotsu_titan.h"
#include "../gameplay/bosses/truffle_tyrant.h"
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
static void forceTelegraph(ChashuEmperor& w,ChashuAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==ChashuAttack::BraisedImpact) {
  w.impactX=0; w.impactZ=3.5f; w.impactMarked=true;
 } else if(a==ChashuAttack::RollingRoast) {
  w.rollX=0; w.rollZ=3.5f;
 }
}
// Drive a TonkotsuTitan to a chosen attack's Execute phase with the
// telegraph already set up (cage / slicks as the Approach transition
// would set them for a target at (0, 3.5), boss at (0, -2)).
static void forceTelegraph(TonkotsuTitan& w,TonkotsuAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==TonkotsuAttack::CollagenCage) {
  w.cageX=0; w.cageZ=3.5f; w.cageActive=true;
 } else if(a==TonkotsuAttack::EmulsionFailure) {
  w.slickX[0]=0; w.slickX[1]=0;
  w.slickZ[0]=2.f; w.slickZ[1]=4.5f; w.slickActive=true;
 }
}
// Drive a TruffleTyrant to a chosen attack's Execute phase with the
// telegraph already set up (plate as the Approach transition would set
// it for a target at (0, 3.5), boss at (0, -2)).
static void forceTelegraph(TruffleTyrant& w,TruffleAttack a) {
 w.state=BossState::Telegraph; w.attack=a; w.timer=1; w.target=0; w.elapsed=0; w.hitMask=0;
 w.directionX=0; w.directionZ=1;
 if(a==TruffleAttack::PerfectPlate) {
  w.plateX=0; w.plateZ=3.5f; w.plateMarked=true;
 }
}
int main() {
 // --- Chashu Emperor state machine: Approach walks, then Telegraph/Execute/Recovery ---
 {
  ChashuEmperor w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"Chashu Emperor starts in Approach at (0,-2)");
  auto v=viewsAt(0,3.5f);
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==ChashuEmperor::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  const ChashuAttack first=w.attack;
  for(int i=0;i<ChashuEmperor::telegraphTicks(first);i++) w.step(v);
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<ChashuEmperor::executeTicks(first);i++) w.step(v);
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<ChashuEmperor::recoveryTicks(first);i++) w.step(v);
  require(w.state==BossState::Approach,"recovery ends in Approach");
  ChashuAttack seen[6]{};
  for(int k=0;k<6;k++) {
   for(int i=0;i<60;i++) w.step(v);
   seen[k]=w.attack;
   for(int i=0;i<ChashuEmperor::telegraphTicks(w.attack)+ChashuEmperor::executeTicks(w.attack)+ChashuEmperor::recoveryTicks(w.attack);i++) w.step(v);
  }
  for(int k=1;k<6;k++) require(seen[k]!=seen[k-1],"no immediate repeat of a Chashu attack");
 }
 // --- Braised Impact: the marked circle bursts at execute tick 30 ---
 {
  ChashuEmperor w; forceTelegraph(w,ChashuAttack::BraisedImpact);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Braised Impact enters Execute");
  require(!w.stuns() && !w.poisons() && !w.grabs(),"Braised Impact neither stuns, poisons, nor grabs");
  require(!w.danger(0,3.5f),"the circle does not burst before tick 30");
  for(int i=0;i<30;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==30,"burst tick reached");
  require(w.danger(0,3.5f),"a player on the marked circle is in the burst");
  require(!w.danger(0,0),"a player 3.5 units away is outside the radius-2 burst");
  require(w.damage()==30,"Braised Impact deals 30");
  w.step(v);
  require(!w.danger(0,3.5f),"the burst only lasts one tick");
  for(int i=0;i<29;i++) w.step(v);
  require(w.state==BossState::Recovery,"the 60-tick impact execution ends in Recovery");
 }
 // --- Fat Render: the grease slick widens 1.0 -> 3.0 around the Emperor ---
 {
  ChashuEmperor w; forceTelegraph(w,ChashuAttack::FatRender);
  w.attack=ChashuAttack::FatRender; w.elapsed=0;
  require(w.renderRadius()==1.f,"the slick starts at radius 1.0");
  w.elapsed=60;
  require(w.renderRadius()==2.f,"the slick is radius 2.0 halfway through");
  w.elapsed=120;
  require(w.renderRadius()==3.f,"the slick ends at radius 3.0");
  w.elapsed=0;
  auto near=viewsAt(0,-1.f); // 1.0 from the Emperor at (0,-2)
  auto far=viewsAt(0,1.f); // 3.0 from the Emperor
  w.step(near); // telegraph -> Execute
  require(w.state==BossState::Execute,"Fat Render enters Execute");
  w.step(near); // first Execute tick: the slick is live
  require(w.danger(0,-1.f),"a player inside the fresh slick is in danger");
  require(!w.danger(0,1.f),"a player 3.0 away is outside the fresh slick");
  require(w.damage()==10,"Fat Render deals 10");
  for(int i=0;i<119;i++) w.step(near);
  require(w.state==BossState::Recovery,"the 120-tick render ends in Recovery");
  require(w.danger(0,1.f)==false,"the slick is gone in Recovery");
  (void)far;
 }
 // --- Rolling Roast: the Emperor rolls to the marked spot, contact hits ---
 {
  ChashuEmperor w; forceTelegraph(w,ChashuAttack::RollingRoast);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Rolling Roast enters Execute");
  w.step(v); // first Execute tick: the roll starts
  require(w.z>-2.f && w.z<-1.f,"the Emperor rolls toward the marked spot");
  require(w.danger(0,w.z),"a player on the rolling Emperor is in danger");
  require(!w.danger(0,3.5f),"a player at the far end is not hit yet");
  require(w.damage()==20,"Rolling Roast deals 20"); // balance pass 2026-12-09
  for(int i=0;i<44;i++) w.step(v);
  require(w.z>3.3f,"the Emperor arrives at the marked spot");
  for(int i=0;i<45;i++) w.step(v);
  require(w.state==BossState::Recovery,"the 90-tick roll ends in Recovery");
 }
 // --- Chashu Emperor defeat ---
 {
  ChashuEmperor w;
  w.defeat();
  require(w.state==BossState::Defeated,"defeat() sets Defeated");
  auto v=viewsAt(0,3.5f);
  w.step(v);
  require(w.state==BossState::Defeated,"a defeated boss does not step");
  require(!w.stuns() && !w.poisons(),"a defeated Emperor neither stuns nor poisons");
 }
 // --- Tonkotsu Titan state machine ---
 {
  TonkotsuTitan w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"Tonkotsu Titan starts in Approach at (0,-2)");
  auto v=viewsAt(0,3.5f);
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==TonkotsuTitan::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  const TonkotsuAttack first=w.attack;
  for(int i=0;i<TonkotsuTitan::telegraphTicks(first);i++) w.step(v);
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<TonkotsuTitan::executeTicks(first);i++) w.step(v);
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<TonkotsuTitan::recoveryTicks(first);i++) w.step(v);
  require(w.state==BossState::Approach,"recovery ends in Approach");
  TonkotsuAttack seen[6]{};
  for(int k=0;k<6;k++) {
   for(int i=0;i<60;i++) w.step(v);
   seen[k]=w.attack;
   for(int i=0;i<TonkotsuTitan::telegraphTicks(w.attack)+TonkotsuTitan::executeTicks(w.attack)+TonkotsuTitan::recoveryTicks(w.attack);i++) w.step(v);
  }
  for(int k=1;k<6;k++) require(seen[k]!=seen[k-1],"no immediate repeat of a Titan attack");
 }
 // --- Collagen Cage: the cage stuns for the whole execution, 0 damage ---
 {
  TonkotsuTitan w; forceTelegraph(w,TonkotsuAttack::CollagenCage);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Collagen Cage enters Execute");
  require(w.stuns(),"Collagen Cage stuns during Execute");
  require(!w.poisons() && !w.grabs(),"Collagen Cage neither poisons nor grabs");
  w.step(v); // first Execute tick: the cage is live
  require(w.danger(0,3.5f),"a player inside the cage is in danger");
  require(!w.danger(0,0),"a player outside the cage is safe");
  require(w.damage()==0,"Collagen Cage deals 0 direct damage");
  for(int i=0;i<88;i++) w.step(v);
  require(w.state==BossState::Execute && w.danger(0,3.5f),"the cage lasts through the execution");
  w.step(v);
  require(w.state==BossState::Recovery,"the 90-tick cage execution ends in Recovery");
  require(!w.stuns(),"the cage stops stunning in Recovery");
 }
 // --- Broth Tension: the ring bursts at execute tick 60 ---
 {
  TonkotsuTitan w; forceTelegraph(w,TonkotsuAttack::BrothTension);
  auto v=viewsAt(0,0); // 2.0 from the Titan at (0,-2)
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Broth Tension enters Execute");
  require(!w.danger(0,0),"the ring does not burst before tick 60");
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==60,"burst tick reached");
  require(w.danger(0,0),"a player inside the ring is in the burst");
  require(!w.danger(0,3.5f),"a player 5.5 away is outside the radius-3 burst");
  require(w.damage()==15,"Broth Tension deals 15");
  w.step(v);
  require(!w.danger(0,0),"the burst only lasts one tick");
 }
 // --- Emulsion Failure: the two slicks split at execute tick 60 ---
 {
  TonkotsuTitan w; forceTelegraph(w,TonkotsuAttack::EmulsionFailure);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Emulsion Failure enters Execute");
  for(int i=0;i<30;i++) w.step(v);
  require(!w.danger(0,2.f),"the slicks do not split before tick 60");
  for(int i=0;i<30;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==60,"split tick reached");
  require(w.danger(0,2.f),"a player on the lower slick is in the split");
  require(w.danger(0,4.5f),"a player on the upper slick is in the split");
  require(!w.danger(2,2.f),"a player 2 units off the line is outside the split");
  require(w.damage()==15,"Emulsion Failure deals 15");
  w.step(v);
  require(!w.danger(0,2.f),"the split only lasts one tick");
 }
 // --- Tonkotsu Titan defeat ---
 {
  TonkotsuTitan w;
  w.defeat();
  require(w.state==BossState::Defeated,"defeat() sets Defeated");
  auto v=viewsAt(0,3.5f);
  w.step(v);
  require(w.state==BossState::Defeated,"a defeated boss does not step");
 }
 // --- Truffle Tyrant state machine ---
 {
  TruffleTyrant w;
  require(w.state==BossState::Approach && w.x==0 && w.z==-2,"Truffle Tyrant starts in Approach at (0,-2)");
  auto v=viewsAt(0,3.5f);
  for(int i=0;i<60;i++) w.step(v);
  require(w.state==BossState::Telegraph,"Approach ends in Telegraph after 60 ticks");
  require(w.timer==TruffleTyrant::telegraphTicks(w.attack),"telegraph timer matches the chosen attack");
  const TruffleAttack first=w.attack;
  for(int i=0;i<TruffleTyrant::telegraphTicks(first);i++) w.step(v);
  require(w.state==BossState::Execute,"telegraph ends in Execute");
  for(int i=0;i<TruffleTyrant::executeTicks(first);i++) w.step(v);
  require(w.state==BossState::Recovery,"execute ends in Recovery");
  for(int i=0;i<TruffleTyrant::recoveryTicks(first);i++) w.step(v);
  require(w.state==BossState::Approach,"recovery ends in Approach");
  TruffleAttack seen[6]{};
  for(int k=0;k<6;k++) {
   for(int i=0;i<60;i++) w.step(v);
   seen[k]=w.attack;
   for(int i=0;i<TruffleTyrant::telegraphTicks(w.attack)+TruffleTyrant::executeTicks(w.attack)+TruffleTyrant::recoveryTicks(w.attack);i++) w.step(v);
  }
  for(int k=1;k<6;k++) require(seen[k]!=seen[k-1],"no immediate repeat of a Tyrant attack");
 }
 // --- Aromatic Overload: the cloud poisons for the whole execution, 0 damage ---
 {
  TruffleTyrant w; forceTelegraph(w,TruffleAttack::AromaticOverload);
  auto v=viewsAt(0,0); // 2.0 from the Tyrant at (0,-2)
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Aromatic Overload enters Execute");
  require(w.poisons(),"Aromatic Overload poisons during Execute");
  require(!w.stuns() && !w.grabs(),"Aromatic Overload neither stuns nor grabs");
  w.step(v); // first Execute tick: the cloud is live
  require(w.danger(0,0),"a player inside the cloud is in danger");
  require(!w.danger(0,3.5f),"a player outside the cloud is safe");
  require(w.damage()==0,"Aromatic Overload deals 0 direct damage");
  w.step(v);
  require(w.danger(0,0),"the cloud lasts through the execution");
 }
 // --- Perfect Plate: the plate is served at execute tick 45 ---
 {
  TruffleTyrant w; forceTelegraph(w,TruffleAttack::PerfectPlate);
  auto v=viewsAt(0,3.5f);
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Perfect Plate enters Execute");
  require(!w.danger(0,3.5f),"the plate is not served before tick 45");
  for(int i=0;i<45;i++) w.step(v);
  require(w.state==BossState::Execute && w.elapsed==45,"serve tick reached");
  require(w.danger(0,3.5f),"a player on the marked plate is served");
  require(!w.danger(0,0),"a player 3.5 units away is outside the radius-1.5 plate");
  require(w.damage()==15,"Perfect Plate deals 15");
  w.step(v);
  require(!w.danger(0,3.5f),"the serving only lasts one tick");
 }
 // --- Critics' Rejection: the shove is live for the whole execution, 0 damage ---
 {
  TruffleTyrant w; forceTelegraph(w,TruffleAttack::CriticsRejection);
  auto v=viewsAt(0,0); // 2.0 from the Tyrant at (0,-2)
  w.step(v); // telegraph -> Execute
  require(w.state==BossState::Execute,"Critics' Rejection enters Execute");
  require(w.grabs(),"Critics' Rejection grabs (shoves) during Execute");
  require(!w.stuns() && !w.poisons(),"Critics' Rejection neither stuns nor poisons");
  w.step(v); // first Execute tick: the wave is live
  require(w.danger(0,0),"a player within 3.0 of the Tyrant is in the wave");
  require(!w.danger(0,3.5f),"a player outside the wave is safe");
  require(w.damage()==0,"Critics' Rejection deals 0 direct damage");
  w.step(v);
  require(w.danger(0,0),"the wave lasts through the execution");
 }
 // --- Truffle Tyrant defeat ---
 {
  TruffleTyrant w;
  w.defeat();
  require(w.state==BossState::Defeated,"defeat() sets Defeated");
  auto v=viewsAt(0,3.5f);
  w.step(v);
  require(w.state==BossState::Defeated,"a defeated boss does not step");
  require(!w.grabs() && !w.poisons(),"a defeated Tyrant neither shoves nor poisons");
 }
 // --- Encounters: scaling, egg hits, boss damage, defeat, reward ---
 {
  // Chashu Emperor: solo 550, duo 900, quad 1600. Tonkotsu Titan: 600,
  // 950, 1650. Truffle Tyrant: 650, 1000, 1700.
  require(ChashuEmperorEncounter(BossId::ChashuEmperor,550,350,1).bossMaxHealth==550,"solo Chashu Emperor has 550 HP");
  require(ChashuEmperorEncounter(BossId::ChashuEmperor,550,350,3).bossMaxHealth==900,"duo Chashu Emperor has 900 HP");
  require(ChashuEmperorEncounter(BossId::ChashuEmperor,550,350,15).bossMaxHealth==1600,"quad Chashu Emperor has 1600 HP");
  require(TonkotsuTitanEncounter(BossId::TonkotsuTitan,600,350,1).bossMaxHealth==600,"solo Tonkotsu Titan has 600 HP");
  require(TonkotsuTitanEncounter(BossId::TonkotsuTitan,600,350,3).bossMaxHealth==950,"duo Tonkotsu Titan has 950 HP");
  require(TonkotsuTitanEncounter(BossId::TonkotsuTitan,600,350,15).bossMaxHealth==1650,"quad Tonkotsu Titan has 1650 HP");
  require(TruffleTyrantEncounter(BossId::TruffleTyrant,650,350,1).bossMaxHealth==650,"solo Truffle Tyrant has 650 HP");
  require(TruffleTyrantEncounter(BossId::TruffleTyrant,650,350,3).bossMaxHealth==1000,"duo Truffle Tyrant has 1000 HP");
  require(TruffleTyrantEncounter(BossId::TruffleTyrant,650,350,15).bossMaxHealth==1700,"quad Truffle Tyrant has 1700 HP");
  std::array<BuildModifiers,12> builds{};
  for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
  // An uncharged egg deals 11 to each pig (base 10 x Shoyu Tare +10%).
  for(int boss=0;boss<3;boss++) {
   if(boss==0) {
    ChashuEmperorEncounter enc(BossId::ChashuEmperor,550,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.bossHealth==before-11,"an uncharged egg deals 11 to the Chashu Emperor");
   } else if(boss==1) {
    TonkotsuTitanEncounter enc(BossId::TonkotsuTitan,600,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.bossHealth==before-11,"an uncharged egg deals 11 to the Tonkotsu Titan");
   } else {
    TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.bossHealth==before-11,"an uncharged egg deals 11 to the Truffle Tyrant");
   }
  }
  // The Chashu Emperor's Braised Impact bursts for 30 in the encounter.
  {
   ChashuEmperorEncounter enc(BossId::ChashuEmperor,550,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=3.5f; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,ChashuAttack::BraisedImpact);
   enc.boss.impactX=pl.x; enc.boss.impactZ=pl.z; // the circle sits on the player
   for(int i=0;i<1+30;i++) enc.step(idle());
   require(pl.health==100-30,"the Braised Impact burst deals exactly 30");
  }
  // The Chashu Emperor's Fat Render hits once (10) in the encounter.
  {
   ChashuEmperorEncounter enc(BossId::ChashuEmperor,550,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=-1.f; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,ChashuAttack::FatRender);
   for(int i=0;i<10;i++) enc.step(idle());
   require(pl.health==100-10,"the Fat Render slick hits exactly once (10)");
  }
  // The Tonkotsu Titan's Collagen Cage stuns in the encounter.
  {
   TonkotsuTitanEncounter enc(BossId::TonkotsuTitan,600,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=3.5f; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,TonkotsuAttack::CollagenCage);
   for(int i=0;i<5;i++) enc.step(idle());
   require(pl.stunTicks>0,"the cage stuns a player standing in it");
   require(pl.health==100,"the cage deals no direct damage");
  }
  // The Tonkotsu Titan's Broth Tension ring bursts for 12 in the encounter.
  {
   TonkotsuTitanEncounter enc(BossId::TonkotsuTitan,600,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=0; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,TonkotsuAttack::BrothTension);
   for(int i=0;i<1+60;i++) enc.step(idle());
   require(pl.health==100-15,"the Broth Tension ring deals exactly 15");
  }
  // The Truffle Tyrant's Aromatic Overload poisons in the encounter.
  {
   TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=0; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,TruffleAttack::AromaticOverload);
   for(int i=0;i<5;i++) enc.step(idle());
   require(pl.poisonDoses==1,"the cloud poisons a player standing in it");
   require(pl.health==100,"the cloud deals no direct damage");
  }
  // The Truffle Tyrant's Critics' Rejection shoves in the encounter.
  {
   TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,1);
   enc.applyBuilds(builds);
   auto& pl=enc.arena.players[0];
   pl.x=0; pl.z=0; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
   forceTelegraph(enc.boss,TruffleAttack::CriticsRejection);
   for(int i=0;i<5;i++) enc.step(idle());
   require(pl.z==4.f,"the rejection shoves the player 4 units from the Tyrant");
   require(pl.health==100,"the rejection deals no direct damage");
  }
  // Defeat each pig by direct damage; no seal follows a pig victory.
  for(int boss=0;boss<3;boss++) {
   if(boss==0) {
    ChashuEmperorEncounter enc(BossId::ChashuEmperor,550,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    enc.bossHealth=5;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.defeated && enc.boss.state==BossState::Defeated,"reducing the Chashu Emperor to 0 HP defeats it");
    require(enc.bossHealth==0,"boss HP floors at 0");
    const int hp=enc.bossHealth;
    enc.step(idle());
    require(enc.bossHealth==hp,"a defeated encounter is inert");
   } else if(boss==1) {
    TonkotsuTitanEncounter enc(BossId::TonkotsuTitan,600,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    enc.bossHealth=5;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.defeated && enc.boss.state==BossState::Defeated,"reducing the Tonkotsu Titan to 0 HP defeats it");
   } else {
    TruffleTyrantEncounter enc(BossId::TruffleTyrant,650,350,1);
    enc.applyBuilds(builds);
    auto& pl=enc.arena.players[0];
    pl.x=0; pl.z=1; pl.facingX=0; pl.facingZ=-1; pl.inventory=12; pl.health=100;
    enc.boss.x=0; enc.boss.z=-2;
    enc.bossHealth=5;
    auto in=idle(); in[0].fire=true; enc.step(in);
    int before=enc.bossHealth;
    for(int i=0;i<60 && enc.bossHealth==before;i++) enc.step(idle());
    require(enc.defeated && enc.boss.state==BossState::Defeated,"reducing the Truffle Tyrant to 0 HP defeats it");
   }
  }
  // Pigs grant no seal: three pig defeats still count zero seals, and
  // the registry records the pigs as optional (no seal, not campaign).
  BossProgress prog;
  const BossId pigIds[3]={BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant};
  for(const auto id:pigIds) {
   auto& r=prog.bosses[static_cast<std::size_t>(id)];
   r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
   const auto* def=bossDef(id);
   require(def!=nullptr && std::string(def->seal).empty() && !def->requiredForCampaign,"a pig boss carries no seal and is not campaign-required");
  }
  require(sealCount(prog)==0 && validBossProgress(prog),"three pig defeats yield no seals");
  require(validBossRegistry(),"the registry still validates with the pigs playable");
 }
 std::cout<<"pigs checks="<<checks<<" PASS\n"; return 0;
}

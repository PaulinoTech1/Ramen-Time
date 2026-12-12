// Hunger indicator, Task 2: every campaign boss fight starts from the
// party's hunger tier, and every encounter end (win or wipe) takes the
// per-encounter step. The scripted opening fight and Boss Suite fights
// are excluded; restarts are not encounter ends.
#include "gameplay/session.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"hunger_encounter assertion failed: "<<what<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
using ramen::BossId;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
void tick(ramen::Session& s,const Inputs& in,unsigned presence=15) { s.arena.setPresence(presence); s.step(in,presence); }
void finishOpening(ramen::Session& s) {
 int guard=0;
 while(!s.opening.fightReady() && guard++<100000) { auto in=idle(); for(int t=0;t<ramen::kOpeningMinLineTicks;t++) tick(s,in); in[0].interact=true; tick(s,in); tick(s,idle()); }
}
void winFight(ramen::Session& s) { s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true; s.arena.boss.defeat(); s.arena.boss.ordinary=true; tick(s,idle()); }
void acknowledgeGeno(ramen::Session& s,unsigned mask=15) {
 auto input=idle();
 if(s.genoScene.active) { for(int t=0;t<390;t++) s.step(input,mask); input[0].interact=true; s.step(input,mask); input[0].interact=false; s.step(input,mask); }
 if(s.domainShowScene.active) { for(int t=0;t<600;t++) s.step(input,mask); input[0].interact=true; s.step(input,mask); input[0].interact=false; s.step(input,mask); }
}
void resolveIntro(ramen::Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=ramen::QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==ramen::QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
void winRegional(ramen::Session& s,unsigned presence) {
 resolveIntro(s,presence);
 s.regional->setBossHealth(1);
 auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
 auto fire=idle(); fire[0].fire=true; s.step(fire,presence);
 for(int t=0;t<300 && s.regionalActive();t++) s.step(idle(),presence);
 require(!s.regionalActive(),"the regional fight ends on the killing egg");
}
}
int main() {
 { ramen::Session s; s.meal.diners[0].fullness=10; // Starving
   require(s.startRegionalFight(BossId::KettleWarden,1),"fight starts");
   const auto& p=s.regional->arena().players[0];
   require(p.health==90*s.regional->arena().build[0].maxHealth/100 && p.inventory==9,"Starving: 90% build HP, 9 eggs"); }
 { ramen::Session s; s.meal.diners[0].fullness=95; require(s.startRegionalFight(BossId::KettleWarden,1),"fight starts");
   require(s.regional->arena().players[0].inventory==16,"Full: 16 eggs"); }
 { ramen::Session s; s.meal.diners[0].fullness=70; s.startRegionalFight(BossId::KettleWarden,1); winRegional(s,1);
   require(s.meal.diners[0].fullness==55 && (s.hungerGrowlAfterFight&1u)!=0,"win: -15, Satisfied->Peckish growl queued"); }
 { ramen::Session s; s.meal.diners[0].fullness=40; s.startRegionalFight(BossId::KettleWarden,1); resolveIntro(s,1);
   s.regional->arena().players[0].health=0; for(int t=0;t<10 && s.regionalActive();t++) s.step(idle(),1);
   require(!s.regionalActive() && s.meal.diners[0].fullness==25 && s.hungerGrowlAfterFight==0u,"wipe: -15, no tier drop, no growl"); }
 { ramen::Session s; s.meal.diners[0].fullness=40; s.startRegionalFight(BossId::KettleWarden,1); resolveIntro(s,1);
   require(s.restartRegionalFight(1) && s.meal.diners[0].fullness==40,"restart: no step"); }
 { // suite fights ignore hunger entirely (start and end)
   ramen::Session s; s.meal.diners[0].fullness=10; s.enterBossSuite();
   require(s.launchSuiteFight(BossId::KettleWarden,1),"the suite fight starts");
   require(s.regional->arena().players[0].inventory!=9,"suite start: hunger not applied");
   for(int t=0;t<30;t++) s.step(idle(),1);
   for(int t=0;t<10 && s.regionalActive();t++) { s.regional->setBossHealth(0); s.step(idle(),1); }
   require(!s.regionalActive() && s.suite.resultVictory,"the suite win latches");
   require(s.meal.diners[0].fullness==10 && s.hungerGrowlAfterFight==0u,"suite win: no step");
   auto confirm=idle(); confirm[0].interact=true; s.step(confirm,1); s.step(idle(),1);
   require(s.launchSuiteFight(BossId::KettleWarden,1) || s.regionalActive(),"the suite fight runs again");
   for(int t=0;t<10;t++) s.step(idle(),1);
   s.regional->arena().players[0].health=0;
   for(int t=0;t<10 && s.regionalActive();t++) s.step(idle(),1);
   require(!s.regionalActive() && !s.suite.resultVictory,"the suite defeat latches");
   require(s.meal.diners[0].fullness==10 && s.hungerGrowlAfterFight==0u,"suite wipe: no step"); }
 { // the scripted opening loss does not count
   ramen::Session s; finishOpening(s); const int before=s.meal.diners[0].fullness; for(auto& p:s.arena.players) p.health=0; tick(s,idle());
   require(s.meal.diners[0].fullness==before && s.hungerGrowlAfterFight==0u,"opening loss: no step"); }
 { // the scripted opening win does not count either
   ramen::Session s; finishOpening(s); const int before=s.meal.diners[0].fullness; winFight(s);
   require(s.progress.openingVictory && s.meal.diners[0].fullness==before,"opening win: no step"); }
 { // a Market rematch counts: each present player pays 15
   ramen::Session s; finishOpening(s); winFight(s); acknowledgeGeno(s);
   for(int i=0;i<4;i++) s.meal.diners[static_cast<std::size_t>(i)].fullness=70;
   s.startHungryFight(15);
   require(s.progress.kind==ramen::RunKind::Rematch,"the Market rematch starts");
   winFight(s);
   for(int i=0;i<4;i++) require(s.meal.diners[static_cast<std::size_t>(i)].fullness==55,"Market rematch win: -15 each present player");
   require((s.hungerGrowlAfterFight&15u)==15u,"Market rematch: growls queued for the tier drop"); }
 std::cout<<"hunger_encounter tests passed ("<<checks<<" checks)\n";
 return 0;
}

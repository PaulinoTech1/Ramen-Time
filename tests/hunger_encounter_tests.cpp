// Hunger indicator, Task 2: every campaign boss fight starts from the
// party's hunger tier, and every encounter end (win or wipe) takes the
// per-encounter step. The scripted opening fight and Boss Suite fights
// are excluded; restarts are not encounter ends.
#include "gameplay/session.h"
#include "gameplay/opening.h"
#include <cstdlib>
#include <iostream>
#include <memory>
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
void exploreIn(ramen::Session& s,ramen::AreaId area,unsigned presence=1) {
 s.opening.stage=ramen::OpeningStage::Fight;
 s.progress.beginRun(ramen::RunKind::Opening);
 s.arena=ramen::makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=ramen::RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
void guardedPortland(ramen::Session& s) { exploreIn(s,ramen::AreaId::PortlandStreet,1); s.progress.defeats=1; s.progress.result=ramen::RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true; s.refreshGateGuards(); }
void requireText(const std::string& got,const char* want,const char* what) { ++checks; if(got!=want) { std::cerr<<"hunger_encounter assertion failed: "<<what<<"\nGOT: "<<got<<"\n"; std::exit(1); } }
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
   require(s.progress.result==ramen::RunResult::Defeat,"the opening loss really happened");
   require(s.meal.diners[0].fullness==before && s.hungerGrowlAfterFight==0u,"opening loss: no step"); }
 { // F2: a participant who left the regional fight early still pays; a never-present diner does not
   ramen::Session s; s.meal.diners[0].fullness=70; s.meal.diners[1].fullness=70; s.meal.diners[2].fullness=70;
   require(s.startRegionalFight(BossId::KettleWarden,3),"two-player fight starts");
   resolveIntro(s,3);
   for(int t=0;t<5;t++) s.step(idle(),1); // slot 2 leaves mid-fight
   s.regional->setBossHealth(1);
   auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
   auto fire=idle(); fire[0].fire=true; s.step(fire,1);
   for(int t=0;t<300 && s.regionalActive();t++) s.step(idle(),1);
   require(!s.regionalActive(),"the fight ends");
   require(s.meal.diners[0].fullness==55 && s.meal.diners[1].fullness==55,"leaver and stayer both lose 15");
   require(s.meal.diners[2].fullness==70,"a never-present diner is untouched"); }
 { // F1: a fight ending beside a guarded gate does not double-growl; leaving re-arms
   auto sp=std::make_unique<ramen::Session>(); auto& s=*sp;
   exploreIn(s,ramen::AreaId::Canal,1); s.progress.genoGreeted=true; s.refreshGateGuards();
   const auto& canal=ramen::kAreas[static_cast<std::size_t>(ramen::AreaId::Canal)];
   s.world.walkers[0]={canal.eastGateX-2.24f,0.f}; s.meal.diners[0].fullness=30;
   s.step(idle(),1);
   if(!s.regional.has_value()) require(s.startRegionalFight(BossId::KettleWarden,1),"fight starts");
   resolveIntro(s,1);
   s.regional->arena().players[0].health=0; for(int t=0;t<10 && s.regionalActive();t++) s.step(idle(),1);
   require(!s.regionalActive() && s.meal.diners[0].fullness==15,"the wipe drops P1 to Starving");
   require((s.hungerGrowlAfterFight&1u)!=0,"post-fight growl queued");
   s.hungerGrowlNow=0u; for(int t=0;t<3;t++) s.step(idle(),1);
   require(s.nearBossGate(0),"P1 still stands at the gate");
   require((s.hungerGrowlNow&1u)==0,"no second growl at the gate after the fight");
   s.world.walkers[0]={0.f,0.f}; s.step(idle(),1); s.step(idle(),1);
   s.world.walkers[0]={canal.eastGateX,0.f}; s.step(idle(),1);
   require((s.hungerGrowlNow&1u)!=0,"leaving and returning re-arms the reminder"); }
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
  { // prompt text capture (Task 3 refactor must leave these byte-identical)
   auto s=std::make_unique<ramen::Session>(); guardedPortland(*s);
   const auto& portland=ramen::kAreas[static_cast<std::size_t>(ramen::AreaId::PortlandStreet)];
   s->world.walkers[0]={portland.eastGateX-2.5f,0.f};
   requireText(s->gatePromptLines(1),"P1 (June) [LOCKED GATE] A boss guards the east gate. Press Square (Collect) to return to the Market.","prompt: Portland approach");
   s->world.walkers[0]={portland.eastGateX,0.f};
   requireText(s->gatePromptLines(1),"P1 (June) [LOCKED GATE] A boss guards the east gate. Press Square (Collect) to return to the Market.","prompt: Portland in disc");
   auto m=std::make_unique<ramen::Session>(); exploreIn(*m,ramen::AreaId::Market,1); m->progress.defeats=1; m->progress.result=ramen::RunResult::Defeat; m->progress.openingVictory=false; m->progress.genoGreeted=true; m->world.visited=0xFFFF; m->refreshGateGuards();
   const auto& market=ramen::kAreas[static_cast<std::size_t>(ramen::AreaId::Market)];
   m->world.walkers[0]={market.eastGateX-2.5f,0.f};
   requireText(m->gatePromptLines(1),"P1 (June) NEAR STREET - East street: Canal District ahead. A boss waits just inside. The house challenge is optional; no seal hangs on it. Press Square to return to the Market if you need to leave.","prompt: Market approach");
   m->world.walkers[0]={market.eastGateX,0.f};
   requireText(m->gatePromptLines(1),"P1 (June) AT GATE - East street: Canal District. Walk east to go. A boss waits just inside. The house challenge is optional; no seal hangs on it. Press Square to return to the Market if you need to leave.","prompt: Market in disc"); }
  { // Task 3: one growl on arriving at a guarded gate, re-armed by leaving
   auto s=std::make_unique<ramen::Session>(); guardedPortland(*s); s->meal.diners[0].fullness=10;
   const auto& portland=ramen::kAreas[static_cast<std::size_t>(ramen::AreaId::PortlandStreet)];
   s->world.walkers[0]={0.f,0.f}; tick(*s,idle(),1);
   require(s->hungerGrowlNow==0u,"gate: far from any gate, silent");
   s->world.walkers[0]={portland.eastGateX,0.f}; tick(*s,idle(),1);
   require((s->hungerGrowlNow&1u)!=0,"gate: Starving at a guarded gate growls on arrival");
   s->hungerGrowlNow=0u; for(int t=0;t<30;t++) tick(*s,idle(),1);
   require(s->hungerGrowlNow==0u,"gate: standing there does not repeat the growl");
   s->world.walkers[0]={0.f,0.f}; tick(*s,idle(),1); tick(*s,idle(),1);
   s->world.walkers[0]={portland.eastGateX,0.f}; tick(*s,idle(),1);
   require((s->hungerGrowlNow&1u)!=0,"gate: leaving and returning growls again");
   auto f=std::make_unique<ramen::Session>(); guardedPortland(*f); f->meal.diners[0].fullness=40;
   f->world.walkers[0]={portland.eastGateX,0.f}; for(int t=0;t<5;t++) tick(*f,idle(),1);
   require(f->hungerGrowlNow==0u,"gate: not Starving never growls"); }
 { // Task 3: one growl on Challenge again at the open counter
   auto s=std::make_unique<ramen::Session>(); exploreIn(*s,ramen::AreaId::Market,1); s->meal.diners[0].fullness=10;
   require(s->openCounter(),"counter opens"); s->meal.diners[0].cursor=ramen::kActionFightAgain;
   tick(*s,idle(),1);
   require((s->hungerGrowlNow&1u)!=0,"counter: Starving on Challenge again growls");
   s->hungerGrowlNow=0u; for(int t=0;t<20;t++) tick(*s,idle(),1);
   require(s->hungerGrowlNow==0u,"counter: once only");
   auto f=std::make_unique<ramen::Session>(); exploreIn(*f,ramen::AreaId::Market,1); f->meal.diners[0].fullness=40;
   f->openCounter(); f->meal.diners[0].cursor=ramen::kActionFightAgain; for(int t=0;t<5;t++) tick(*f,idle(),1);
   require(f->hungerGrowlNow==0u,"counter: not Starving never growls"); }
 { // Task 4: the H mark is visible only for a Starving diner while exploring.
  auto s=std::make_unique<ramen::Session>(); exploreIn(*s,ramen::AreaId::Market,1);
  s->meal.diners[0].fullness=40;
  require(!s->hungerMarkVisible(0),"mark: not Starving is hidden");
  s->meal.diners[0].fullness=10;
  require(s->hungerMarkVisible(0),"mark: Starving while exploring is shown");
  require(!s->hungerMarkVisible(12),"mark: out-of-range seat is hidden");
  s->regional.emplace(ramen::KettleWardenEncounter{BossId::KettleWarden,1u,0u});
  require(!s->hungerMarkVisible(0),"mark: hidden during a regional fight");
  s->regional.reset(); require(s->hungerMarkVisible(0),"mark: shown again once the fight is gone");
  s->genoScene.active=true; require(!s->hungerMarkVisible(0),"mark: hidden during the Geno scene");
  s->genoScene.active=false; s->domainShowScene.active=true; require(!s->hungerMarkVisible(0),"mark: hidden during the domain show");
  s->domainShowScene.active=false; s->videoPending=1; require(!s->hungerMarkVisible(0),"mark: hidden while a video cutscene is pending");
  s->videoPending=0; require(s->hungerMarkVisible(0),"mark: back after the cutscenes"); }
 std::cout<<"hunger_encounter tests passed ("<<checks<<" checks)\n";
 return 0;
}

// A6c: the poltriumph rescue. The production P2 to P3 ending QTE is the
// black-hole group mash run under the poltriumph def pointer: it names no
// ricochet target, names no rescuer, and presents no rescue prompt, so no
// player ever faces a rescue they cannot reach. The registry def keeps
// its Dodge plus rescue-Confirm data as the QTE mechanism fixture (the
// acceptance matrix exercises the rescue through it), and this suite pins
// both halves: the started sequence never carries a rescue prompt, and the
// rescue mechanism itself works when a sequence is started the way qte.h
// requires (stopOnMiss false, rescuer named). The Phoenix control pins the
// other phase QTE the same way.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void enterEntrance(Session& s) { s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=0; }
static void runToFight(Session& s,Inputs in,unsigned presence) {
 int ticks=0; for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(in,presence);
 require(s.opening.fightReady(),"the opening reaches the fight");
}
static void awaitPrompt(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the prompt opens");
}
static void awaitFinish(Session& s,unsigned presence) {
 int qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the QTE finishes and the cinematic is consumed");
}
static void stagePoltriumph(Session& s,unsigned presence) {
 enterEntrance(s); runToFight(s,idle(),presence);
 s.arena.boss.enterPhoenix();
 for(int i=0;i<3;i++) s.arena.players[i].health=100;
 s.arena.players[0].x=0; s.arena.players[0].z=-2;
 s.arena.players[1].x=1; s.arena.players[1].z=0;
 s.arena.players[2].x=-1; s.arena.players[2].z=0;
 s.arena.targetHealth=0; s.step(idle(),presence);
 require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="poltriumph","the active cinematic is the Poltriumph rebound");
 require(s.phaseCinematicTarget==-1,"the mash names no ricochet target");
}
int main() {
 // --- The started poltriumph sequence is the mash: no rescue prompt. ---
 {
  HEAP_SESSION(s); stagePoltriumph(s,7);
  const auto* def=cinematicDefById("poltriumph");
  require(s.cinematicDef==def && def->promptCount==2,"the def pointer stays poltriumph with its two-prompt data");
  awaitPrompt(s,7);
  require(s.cinematic.promptCount==1 && s.cinematic.prompts[0].action==QteAction::Mash,"the started sequence is the one-prompt mash, not the def prompts");
  bool rescuePrompt=false;
  for(int i=0;i<s.cinematic.promptCount;i++) rescuePrompt=rescuePrompt||s.cinematic.prompts[static_cast<std::size_t>(i)].rescueOnly;
  require(!rescuePrompt,"no started prompt is a rescue prompt");
  require(s.cinematic.rescuePlayer==-1 && !s.cinematic.rescueAttempted,"no rescuer is named and no rescue is attempted");
  for(int k=0;k<12;k++) { auto in=idle(); for(int i=0;i<3;i++) in[static_cast<std::size_t>(i)].dodge=true; s.step(in,7); s.step(idle(),7); }
  awaitFinish(s,7);
  require(!s.cinematic.rescueAttempted && !s.cinematic.rescueSucceeded,"a finished mash attempted no rescue");
  require(s.arena.boss.ringDodgeMask==7u,"a mash success exempts every masher");
 }
 // --- A failed mash opens no rescue prompt either. ---
 {
  HEAP_SESSION(s); stagePoltriumph(s,7);
  awaitPrompt(s,7);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ResultAnimation,"the mash prompt resolves on its deadline");
  require(s.cinematic.stopOnMiss && !s.cinematic.rescueAttempted,"the failed mash keeps stopOnMiss and opens no rescue");
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==0u,"a failed mash exempts nobody");
 }
 // --- The rescue mechanism works when started per the qte.h contract. ---
 // The registry def's rescue runs with stopOnMiss false and a named
 // rescuer: the target fails, the rescuer's Confirm mitigates, and
 // anyFailure sticks. This proves the production absence of a rescue is
 // the mash path choice, not broken rescue machinery.
 {
  const auto* def=cinematicDefById("poltriumph");
  require(def!=nullptr && def->promptCount==2 && def->prompts[1].rescueOnly && def->prompts[1].windowTicks==59,"the registry def keeps its 59-tick rescue Confirm as mechanism data");
  QtePrompt ps[2]={def->prompts[0],def->prompts[1]};
  ps[0].targetPlayer=1;
  QteSequence q; q.stopOnMiss=false; q.setRescuePlayer(0);
  require(q.begin(ps,2,true),"the rescue-bearing sequence begins");
  for(int t=0;t<2000 && !q.finished;t++) {
   auto in=idle();
   if(q.current==1 && q.state==QteState::AwaitingInput) in[0].interact=(t%2==0);
   q.step(in,3);
  }
  require(q.finished && q.current==1,"the rescue prompt runs after the targeted failure");
  require(q.failed(),"the rescue mitigates but anyFailure sticks");
  require(q.rescueAttempted && q.rescueSucceeded && q.results[0].success,"the rescuer succeeds the rescue prompt");
 }
 // --- Phoenix control: no rescue prompt, no rescuer, same contract. ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
  for(int i=0;i<4;i++) { s.arena.players[i].health=100; s.arena.players[i].x=-0.75f+0.5f*static_cast<float>(i); s.arena.players[i].z=-2.f; }
  s.arena.targetHealth=0; s.step(idle(),1);
  awaitPrompt(s,1);
  require(s.cinematic.promptCount==2 && s.cinematic.prompts[0].action==QteAction::Dodge && s.cinematic.prompts[1].action==QteAction::Confirm,"the Phoenix runs its two registry prompts");
  require(!s.cinematic.prompts[0].rescueOnly && !s.cinematic.prompts[1].rescueOnly,"neither Phoenix prompt is a rescue prompt");
  require(s.cinematic.rescuePlayer==-1 && s.cinematic.stopOnMiss,"the Phoenix names no rescuer and keeps stopOnMiss");
 }
 std::cout<<"poltriumph-rescue checks="<<checks<<" PASS\n"; return 0;
}

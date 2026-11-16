// Phase-transition cinematics (Cinematic M15/M16): the Phoenix awakening
// and Poltriumph rebound QTEs, driven through Session. The Arena freezes
// while the cutscene runs; success exempts the player from the transition
// ring (30 damage, radius 3.0); the Poltriumph ending QTE is the
// black-hole group mash (12 presses, no ricochet target, no rescue);
// the ring shake fires on the ring tick.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/checkpoint.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void enterEntrance(Session& s) { s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=0; }
static int runToFight(Session& s,Inputs in,unsigned presence=1) {
 int ticks=0; for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(in,presence);
 require(s.opening.fightReady(),"the opening reaches the fight"); return ticks;
}
// Step until the QTE reaches AwaitingInput (or the bound is hit).
static void awaitPrompt(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the prompt opens");
}
// Step until the QTE finishes and the outcome is applied. The outcome
// consumes the cinematic (cinematicDef=nullptr and the sequence resets) in
// the same tick the QTE finishes, so finished itself is never observable
// after the fact; the cleared def is the completion signal.
static void awaitFinish(Session& s,unsigned presence) {
 int qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the QTE finishes and the cinematic is consumed");
}
// Step until the boss enters the Approach state of the given phase (the
// transition-completion tick, when the ring fires) and return the ticks.
static int awaitPhaseApproach(Session& s,unsigned presence,int phase) {
 int qt=0;
 for(;qt<500 && !(s.arena.boss.phase==phase && s.arena.boss.state==BossState::Approach);qt++) s.step(idle(),presence);
 require(s.arena.boss.phase==phase && s.arena.boss.state==BossState::Approach,"the transition completes");
 return qt;
}
// Place the players inside the transition-ring radius (3.0 of the boss at
// (0,-2)) and reset their health to 100 (the Fourth Egg fails on idle
// inputs, costing 20, and the fight may have nicked them).
static void stageRing(Session& s,unsigned presence) {
 for(int i=0;i<4;i++) if((presence&(1u<<i))!=0) {
  s.arena.players[i].health=100;
  s.arena.players[i].x=-0.75f+0.5f*static_cast<float>(i);
  s.arena.players[i].z=-2.f;
 }
}
// Press an action for the given players (a fresh edge: idle between presses).
static void press(Session& s,unsigned presence,const char* action) {
 auto in=idle();
 for(int i=0;i<4;i++) if((presence&(1u<<i))!=0) {
  if(std::string(action)=="dodge") in[static_cast<std::size_t>(i)].dodge=true;
  else if(std::string(action)=="confirm") in[static_cast<std::size_t>(i)].interact=true;
 }
 s.step(in,presence);
}
int main() {
 // Real damage resolves inside Arena::step, not before Session::step.
 for(int phase=1;phase<=2;phase++) {
  Session s; s.opening=MarketOpening::afterOrder(); s.fortune.page=3;
  s.arena.setPresence(1); s.arena.boss.phase=phase;
  s.arena.boss.state=BossState::Recovery; s.arena.boss.timer=60;
  s.arena.boss.height=0; s.arena.targetHealth=1;
  auto& egg=s.arena.eggs[0]; egg.active=true; egg.x=s.arena.boss.x;
  egg.z=s.arena.boss.z; egg.owner=0; egg.damage=10;
  s.step(idle(),1);
  require(!egg.active,"a real projectile depletes the phase health");
  s.step(idle(),1);
  require(s.cinematicActive(),"projectile-triggered transition starts its QTE");
  const auto state=saveArenaState(s.arena);
  s.step(idle(),1);
  require(saveArenaState(s.arena)==state,"Arena stays frozen throughout the transition QTE");
 }
 // --- Phoenix: the QTE starts when phase-1 health hits zero; the Arena freezes ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0;
  s.step(idle(),1);
  require(s.cinematicActive(),"the Phoenix cinematic starts when phase-1 health hits zero");
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="phoenix_awakening","the active cinematic is the Phoenix awakening");
  require(s.arena.boss.state!=BossState::Transition && s.arena.targetHealth==0,"the Arena freezes while the Phoenix QTE runs");
  require(s.phoenixCinematicDone,"the Phoenix cinematic is marked done at trigger time");
 }
 // --- Phoenix success: all prompts succeed, the ring is dodged, the shake fires ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  awaitPrompt(s,1);
  press(s,1,"dodge");
  require(s.cinematic.results[0].success,"the Phoenix Dodge press succeeds");
  awaitPrompt(s,1);
  press(s,1,"confirm");
  require(s.cinematic.results[0].success,"the Phoenix Confirm press succeeds");
  awaitFinish(s,1);
  require(s.cinematicDef==nullptr,"the cinematic is consumed when the QTE finishes");
  require(s.arena.boss.ringDodgeMask==1u,"a Phoenix success exempts the player from the ring");
  awaitPhaseApproach(s,1,2);
  require(s.arena.players[0].health==100,"a Phoenix success takes no ring damage");
  require(s.camera.shakeTicks>0,"the transition ring shakes the camera");
  s.step(idle(),1); // the mask clears on the tick after the ring (GoldenChicken::step sees the spent ring)
  require(s.arena.boss.ringDodgeMask==0u,"the ring-dodge mask is spent after the ring fires");
 }
 // --- Phoenix failure: one player fails both prompts, the others dodge the ring ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),7); stageRing(s,7);
  s.arena.targetHealth=0; s.step(idle(),1);
  awaitPrompt(s,7);
  auto oneDodger=idle();oneDodger[0].dodge=true;s.step(oneDodger,7); // all players remain present; only player 0 dodges
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ResultAnimation,"the Phoenix Dodge prompt resolves on its deadline");
  require(s.cinematic.results[0].success && !s.cinematic.results[1].success && !s.cinematic.results[2].success,"only the dodger succeeds the Phoenix Dodge prompt");
  awaitPrompt(s,7);
  require(s.cinematic.everFailed[1] && s.cinematic.everFailed[2],"failed players have exhausted their attempt before the next prompt");
  auto survivor=idle();survivor[0].interact=true;s.step(survivor,7);
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==1u,"only the successful player is exempt from the ring");
  awaitPhaseApproach(s,7,2);
  require(s.arena.players[0].health==100,"the successful player takes no ring damage");
  require(s.arena.players[1].health==51 && s.arena.players[2].health==51,"each failing player takes 49 ring damage in a three-player encounter");
 }
 // --- Phoenix: the first miss ends the sequence and lands one ring hit ---
 // (everFailed records failures across the whole sequence; results[] alone
 // only holds the last prompt, which this player succeeded, so this case
 // is what proves the exemption needs every prompt, not just the last.)
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  awaitPrompt(s,1);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),1); // no Dodge: the deadline expires
  require(s.cinematic.state==QteState::ResultAnimation,"the Phoenix Dodge prompt resolves on its deadline");
  require(s.cinematic.current==0 && s.cinematic.stopOnMiss,"a missed first prompt cannot be retried or rescued by the follow-up");
  awaitFinish(s,1);
  require(s.arena.boss.ringDodgeMask==0u,"a player who fails any Phoenix prompt is not exempt, even after succeeding the last one");
  awaitPhaseApproach(s,1,2);
  require(s.arena.players[0].health==70,"a player who fails any Phoenix prompt takes the ring damage");
 }
 // --- Poltriumph: the ending QTE is the black-hole group mash; every masher is exempt ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix(); // phase 2, so the next transition is 2 to 3
  for(int i=0;i<3;i++) { s.arena.players[i].health=100; }
  s.arena.players[0].x=0; s.arena.players[0].z=-2; // nearest to the boss: no longer a target
  s.arena.players[1].x=1; s.arena.players[1].z=0;
  s.arena.players[2].x=-1; s.arena.players[2].z=0;
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.cinematicActive(),"the Poltriumph cinematic starts when phase-2 health hits zero");
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="poltriumph","the active cinematic is the Poltriumph rebound");
  require(s.phaseCinematicTarget==-1,"the mash names no ricochet target");
  awaitPrompt(s,7);
  require(s.cinematic.promptCount==1 && s.cinematic.prompts[0].action==QteAction::Mash,"the ending QTE is the black-hole mash");
  require(s.cinematic.prompts[0].mashThreshold==12,"the mash needs twelve presses");
  for(int k=0;k<12;k++) { auto in=idle(); for(int i=0;i<3;i++) in[static_cast<std::size_t>(i)].dodge=true; s.step(in,7); s.step(idle(),7); }
  awaitFinish(s,7);
  require(s.cinematicDef==nullptr,"the Poltriumph cinematic is consumed when the QTE finishes");
  require(s.arena.boss.ringDodgeMask==7u,"a mash success exempts every masher");
  awaitPhaseApproach(s,7,3);
  require(s.arena.players[0].health==100 && s.arena.players[1].health==100 && s.arena.players[2].health==100,"mash success takes no ring damage");
 }
 // --- Poltriumph: an unanswered mash lands the ring on everyone ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix();
  for(int i=0;i<3;i++) { s.arena.players[i].health=100; }
  s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.players[1].x=1; s.arena.players[1].z=0;
  s.arena.players[2].x=-1; s.arena.players[2].z=0;
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.phaseCinematicTarget==-1,"the mash names no ricochet target");
  awaitPrompt(s,7);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7); // nobody mashes: the deadline expires
  require(s.cinematic.state==QteState::ResultAnimation,"the mash prompt resolves on its deadline");
  require(s.cinematic.stopOnMiss && !s.cinematic.rescueAttempted,"the failed mash opens no rescue prompt");
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==0u,"a failed mash exempts nobody");
  awaitPhaseApproach(s,7,3);
  require(s.arena.players[0].health==51 && s.arena.players[1].health==51 && s.arena.players[2].health==51,"a failed mash takes the ring damage normally");
 }
 // --- Poltriumph solo: eleven presses fail, the ring lands ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.boss.enterPhoenix();
  s.arena.players[0].health=100; s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.phaseCinematicTarget==-1,"the solo mash names no ricochet target");
  awaitPrompt(s,1);
  for(int k=0;k<11;k++) { auto in=idle(); in[0].dodge=true; s.step(in,1); s.step(idle(),1); }
  require(s.cinematic.mashCount(0)==11 && !s.cinematic.results[0].responded,"eleven presses do not resolve the mash");
  awaitFinish(s,1);
  require(!s.cinematic.rescueSucceeded && s.arena.boss.ringDodgeMask==0u,"a failed mash is not exempt");
  awaitPhaseApproach(s,1,3);
  require(s.arena.players[0].health==70,"a failed solo mash takes the ring damage");
 }
 // --- No cinematic when the fight is a legacy single-phase fixture ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.finalPhase=1; // legacy: the boss is defeated at phase 1, no transition
  s.arena.targetHealth=0; s.step(idle(),1);
  require(!s.cinematicActive(),"no phase cinematic runs in a single-phase fight");
  require(s.arena.boss.state==BossState::Defeated,"the single-phase boss is defeated directly");
 }
 // A-A8 pin (Grok G-037): the A-A2 audit rests on the invariant that
 // no def Session starts with stopOnMiss has a targeted prompt
 // followed by a non-rescue prompt. The four stopOnMiss start sites
 // are startCloseQte (closeQteDef), startPhaseCinematic for
 // phoenix_awakening, startPhaseCinematic for poltriumph (which runs
 // the black-hole mash prompts under the poltriumph def pointer, so
 // blackHoleQteDef is pinned alongside poltriumph), and the Fourth Egg
 // trigger (session.h). A new stopOnMiss start site must add its def
 // here: the pin cannot enumerate start sites mechanically, so this
 // list IS the audit scope and this comment is the maintenance contract.
 {
  const CinematicDef* defs[5]={cinematicDefById("fourth_egg"),cinematicDefById("phoenix_awakening"),cinematicDefById("poltriumph"),&Session::blackHoleQteDef(),&Session::closeQteDef()};
  for(const CinematicDef* def:defs) {
   require(def!=nullptr,"the A-A8 pin covers a real def");
   for(int i=0;i+1<def->promptCount;i++) {
    const QtePrompt& pr=def->prompts[static_cast<std::size_t>(i)];
    const bool targeted=pr.targetPlayer>=0 || pr.runtimeTarget;
    require(!targeted || def->prompts[static_cast<std::size_t>(i+1)].rescueOnly,"no targeted prompt in a stopOnMiss def is followed by a non-rescue prompt");
   }
  }
 }
 // --- Video prefix: Phoenix success, same outcome code as the beat path ---
 {
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.videoPending==1,"video Phoenix: the video pends at the P1 to P2 trigger");
  require(s.reportVideoEnded(1,0),"video Phoenix: completion hands off to the QTE");
  require(s.cinematicDef==cinematicDefById("phoenix_awakening"),"video Phoenix: the def pointer is the registry Phoenix def");
  require(s.cinematic.state==QteState::CinematicStart && s.cinematic.stateTicks==0,"video Phoenix: the QTE opens fresh");
  require(s.cinematic.promptCount==2 && s.cinematic.prompts[0].action==QteAction::Dodge && s.cinematic.prompts[0].windowTicks==94 && s.cinematic.prompts[1].action==QteAction::Confirm && s.cinematic.prompts[1].windowTicks==74,"video Phoenix: the registry prompts run verbatim");
  require(s.cinematic.stopOnMiss && s.cinematic.rescuePlayer==-1 && !s.cinematic.rescueAttempted,"video Phoenix: stopOnMiss set, rescue cleared");
  require(s.phaseCinematicTarget==-1,"video Phoenix: no runtime target");
  awaitPrompt(s,1);
  press(s,1,"dodge");
  require(s.cinematic.results[0].success,"video Phoenix: the Dodge press succeeds");
  awaitPrompt(s,1);
  press(s,1,"confirm");
  require(s.cinematic.results[0].success,"video Phoenix: the Confirm press succeeds");
  awaitFinish(s,1);
  require(s.arena.boss.ringDodgeMask==1u,"video Phoenix: success exempts the player from the ring");
  awaitPhaseApproach(s,1,2);
  require(s.arena.players[0].health==100,"video Phoenix: success takes no ring damage");
  require(s.camera.shakeTicks>0,"video Phoenix: the transition ring shakes the camera");
  s.step(idle(),1);
  require(s.arena.boss.ringDodgeMask==0u,"video Phoenix: the ring-dodge mask is spent after the ring fires");
 }
 // --- Video prefix: Phoenix mask computation (one dodger, two failures) ---
 {
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),7); stageRing(s,7);
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.reportVideoEnded(1,0),"video Phoenix mask: completion hands off");
  awaitPrompt(s,7);
  auto oneDodger=idle();oneDodger[0].dodge=true;s.step(oneDodger,7);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ResultAnimation,"video Phoenix mask: the Dodge prompt resolves on its deadline");
  require(s.cinematic.results[0].success && !s.cinematic.results[1].success && !s.cinematic.results[2].success,"video Phoenix mask: only the dodger succeeds");
  awaitPrompt(s,7);
  require(s.cinematic.everFailed[1] && s.cinematic.everFailed[2],"video Phoenix mask: failed players exhausted their attempt before the next prompt");
  auto survivor=idle();survivor[0].interact=true;s.step(survivor,7);
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==1u,"video Phoenix mask: only the successful player is exempt");
  awaitPhaseApproach(s,7,2);
  require(s.arena.players[0].health==100,"video Phoenix mask: the successful player takes no ring damage");
  require(s.arena.players[1].health==51 && s.arena.players[2].health==51,"video Phoenix mask: each failing player takes 49 ring damage");
 }
 // --- Video prefix: Phoenix stopOnMiss (missed first prompt ends the sequence) ---
 {
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.reportVideoEnded(1,0),"video Phoenix stopOnMiss: completion hands off");
  awaitPrompt(s,1);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),1);
  require(s.cinematic.state==QteState::ResultAnimation,"video Phoenix stopOnMiss: the Dodge prompt resolves on its deadline");
  require(s.cinematic.current==0 && s.cinematic.stopOnMiss,"video Phoenix stopOnMiss: a missed first prompt cannot be retried");
  awaitFinish(s,1);
  require(s.arena.boss.ringDodgeMask==0u,"video Phoenix stopOnMiss: a missed prompt exempts nobody");
  awaitPhaseApproach(s,1,2);
  require(s.arena.players[0].health==70,"video Phoenix stopOnMiss: the missed prompt takes the ring damage");
 }
 // --- Video prefix: Poltriumph mash; the registry prompts are NOT started ---
 {
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix();
  for(int i=0;i<3;i++) { s.arena.players[i].health=100; }
  s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.players[1].x=1; s.arena.players[1].z=0;
  s.arena.players[2].x=-1; s.arena.players[2].z=0;
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.videoPending==2,"video mash: the video pends at the P2 to P3 trigger");
  require(s.reportVideoEnded(2,0),"video mash: completion hands off");
  require(s.cinematicDef==cinematicDefById("poltriumph"),"video mash: the def pointer stays poltriumph");
  require(s.phaseCinematicTarget==-1,"video mash: the mash names no ricochet target");
  require(s.cinematicDef->promptCount==2 && s.cinematicDef->prompts[0].action==QteAction::Dodge,"video mash: the registry poltriumph def still carries its Dodge+Confirm data");
  require(s.cinematic.promptCount==1 && s.cinematic.prompts[0].action==QteAction::Mash,"video mash: the registry poltriumph prompts are not started; the mash runs instead");
  require(s.cinematic.prompts[0].targetPlayer==-1 && s.cinematic.prompts[0].mashThreshold==12 && s.cinematic.prompts[0].windowTicks==150,"video mash: the mash is a group prompt with 12 presses in 150 ticks");
  require(s.cinematic.stopOnMiss && s.cinematic.rescuePlayer==-1 && !s.cinematic.rescueAttempted && !s.cinematic.rescueSucceeded,"video mash: stopOnMiss set, rescue cleared");
  awaitPrompt(s,7);
  for(int k=0;k<12;k++) { auto in=idle(); for(int i=0;i<3;i++) in[static_cast<std::size_t>(i)].dodge=true; s.step(in,7); s.step(idle(),7); }
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==7u,"video mash: success exempts every masher");
  awaitPhaseApproach(s,7,3);
  require(s.arena.players[0].health==100 && s.arena.players[1].health==100 && s.arena.players[2].health==100,"video mash: success takes no ring damage");
 }
 // --- Video prefix: an unanswered mash lands the ring; no rescue opens ---
 {
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix();
  for(int i=0;i<3;i++) { s.arena.players[i].health=100; }
  s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.players[1].x=1; s.arena.players[1].z=0;
  s.arena.players[2].x=-1; s.arena.players[2].z=0;
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.reportVideoEnded(2,0),"video mash failure: completion hands off");
  awaitPrompt(s,7);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ResultAnimation,"video mash failure: the mash resolves on its deadline");
  require(s.cinematic.stopOnMiss && !s.cinematic.rescueAttempted,"video mash failure: the failed mash opens no rescue prompt");
  awaitFinish(s,7);
  require(!s.cinematic.rescueSucceeded && s.arena.boss.ringDodgeMask==0u,"video mash failure: a failed mash is not exempt and no rescue succeeded");
  awaitPhaseApproach(s,7,3);
  require(s.arena.players[0].health==51 && s.arena.players[1].health==51 && s.arena.players[2].health==51,"video mash failure: the failed mash takes the ring damage");
 }
 // --- Video prefix: solo mash, eleven presses fail ---
 {
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.boss.enterPhoenix();
  s.arena.players[0].health=100; s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.reportVideoEnded(2,0),"video solo mash: completion hands off");
  awaitPrompt(s,1);
  for(int k=0;k<11;k++) { auto in=idle(); in[0].dodge=true; s.step(in,1); s.step(idle(),1); }
  require(s.cinematic.mashCount(0)==11 && !s.cinematic.results[0].responded,"video solo mash: eleven presses do not resolve the mash");
  awaitFinish(s,1);
  require(!s.cinematic.rescueSucceeded && s.arena.boss.ringDodgeMask==0u,"video solo mash: a failed mash is not exempt");
  awaitPhaseApproach(s,1,3);
  require(s.arena.players[0].health==70,"video solo mash: a failed solo mash takes the ring damage");
 }
 // --- Video prefix: disconnect timeout during the mash is non-lethal (D3) ---
 {
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.boss.enterPhoenix();
  s.arena.players[0].health=100; s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.reportVideoEnded(2,0),"video disconnect-timeout: completion hands off");
  awaitPrompt(s,1);
  require(s.cinematic.prompts[0].action==QteAction::Mash,"video disconnect-timeout: the prompt is the mash");
  auto disc=idle(); disc[0].connected=false;
  int qt=0; for(;qt<800 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(disc,1);
  require(s.cinematic.state==QteState::ResultAnimation,"video disconnect-timeout: the suspended prompt times out");
  require(s.cinematic.disconnectTimeout && s.cinematic.everDisconnected[0],"video disconnect-timeout: the timeout is recorded with the disconnect");
  require(s.cinematic.suspendTicks>kQteDisconnectTimeoutTicks,"video disconnect-timeout: the suspend clock passed 600 ticks");
  require(!s.cinematic.rescueAttempted,"video disconnect-timeout: the timeout opens no rescue");
  awaitFinish(s,1);
  require(s.arena.boss.ringDodgeMask==1u,"video disconnect-timeout: the timeout failure keeps the ring dodge");
  awaitPhaseApproach(s,1,3);
  require(s.arena.players[0].health==100,"video disconnect-timeout: the timeout failure takes no ring damage");
 }
 std::cout<<"phase-cinematic: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}

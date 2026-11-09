// Phase-transition cinematics (Cinematic M15/M16): the Phoenix awakening
// and Poltriumph rebound QTEs, driven through Session. The Arena freezes
// while the QTE runs; success exempts the player from the transition ring
// (30 damage, radius 3.0); a successful rescue mitigates the target's
// failure; the ring shake fires on the ring tick.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/checkpoint.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,4>;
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
  press(s,1,"dodge"); // only player 0 dodges; players 1 and 2 let the deadline expire
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ResultAnimation,"the Phoenix Dodge prompt resolves on its deadline");
  require(s.cinematic.results[0].success && !s.cinematic.results[1].success && !s.cinematic.results[2].success,"only the dodger succeeds the Phoenix Dodge prompt");
  awaitPrompt(s,7);
  press(s,1,"confirm"); // only player 0 confirms
  qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ResultAnimation,"the Phoenix Confirm prompt resolves on its deadline");
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==1u,"only the successful player is exempt from the ring");
  awaitPhaseApproach(s,7,2);
  require(s.arena.players[0].health==100,"the successful player takes no ring damage");
  require(s.arena.players[1].health==51 && s.arena.players[2].health==51,"each failing player takes 49 ring damage in a three-player encounter");
 }
 // --- Phoenix: a player who fails the Dodge but succeeds the Confirm is still caught by the ring ---
 // (everFailed records failures across the whole sequence; results[] alone
 // only holds the last prompt, which this player succeeded, so this case
 // is what proves the exemption needs every prompt, not just the last.)
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  awaitPrompt(s,1);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),1); // no Dodge: the deadline expires
  require(s.cinematic.state==QteState::ResultAnimation,"the Phoenix Dodge prompt resolves on its deadline");
  awaitPrompt(s,1);
  press(s,1,"confirm"); // the player succeeds the Confirm prompt
  require(s.cinematic.results[0].success,"the player succeeds the Phoenix Confirm prompt");
  awaitFinish(s,1);
  require(s.arena.boss.ringDodgeMask==0u,"a player who fails any Phoenix prompt is not exempt, even after succeeding the last one");
  awaitPhaseApproach(s,1,2);
  require(s.arena.players[0].health==70,"a player who fails any Phoenix prompt takes the ring damage");
 }
 // --- Poltriumph: the runtime target is the nearest living player; success exempts only the target ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix(); // phase 2, so the next transition is 2 to 3
  for(int i=0;i<3;i++) { s.arena.players[i].health=100; }
  s.arena.players[0].x=0; s.arena.players[0].z=-2; // the target: nearest to the boss
  s.arena.players[1].x=1; s.arena.players[1].z=0;
  s.arena.players[2].x=-1; s.arena.players[2].z=0;
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.cinematicActive(),"the Poltriumph cinematic starts when phase-2 health hits zero");
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="poltriumph","the active cinematic is the Poltriumph rebound");
  require(s.phaseCinematicTarget==0,"the ricochet target is the nearest living player");
  awaitPrompt(s,7);
  press(s,1,"dodge"); // only the target dodges
  awaitFinish(s,7);
  require(s.cinematicDef==nullptr,"the Poltriumph cinematic is consumed when the QTE finishes");
  require(s.arena.boss.ringDodgeMask==1u,"a Poltriumph success exempts only the ricochet target");
  awaitPhaseApproach(s,7,3);
  require(s.arena.players[0].health==100,"the ricochet target takes no ring damage");
  require(s.arena.players[1].health==51 && s.arena.players[2].health==51,"the other players take the ring damage normally");
 }
 // --- Poltriumph rescue: the target fails, the rescuer confirms, the target is exempt ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix();
  for(int i=0;i<3;i++) { s.arena.players[i].health=100; }
  s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.players[1].x=1; s.arena.players[1].z=0;
  s.arena.players[2].x=-1; s.arena.players[2].z=0;
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.phaseCinematicTarget==0,"the ricochet target is the nearest living player");
  awaitPrompt(s,7);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7); // the target does nothing: the deadline expires
  require(s.cinematic.state==QteState::ResultAnimation,"the Poltriumph Dodge prompt resolves on its deadline");
  awaitPrompt(s,7); // the rescue prompt opens for the rescuer (player 1)
  require(s.cinematic.rescueAttempted,"the rescue runs after the targeted failure");
  press(s,2,"confirm"); // only the rescuer confirms
  // (rescueSucceeded is set when the rescue prompt's ResultAnimation ends
  // and is consumed by the outcome in the same tick the QTE finishes, so
  // it is not observable after the fact; the ring-dodge mask below is the
  // proof the rescue mitigated the failure.)
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==1u,"a successful rescue exempts the ricochet target");
  awaitPhaseApproach(s,7,3);
  require(s.arena.players[0].health==100,"the rescued target takes no ring damage");
  require(s.arena.players[1].health==51 && s.arena.players[2].health==51,"the rescuer and the bystander take the ring damage normally");
 }
 // --- Poltriumph solo: no rescuer, the target fails and takes the ring ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.boss.enterPhoenix();
  s.arena.players[0].health=100; s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.phaseCinematicTarget==0,"the solo ricochet target is the only player");
  awaitPrompt(s,1);
  int qt=0; for(;qt<200 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),1); // no dodge: the deadline expires
  awaitFinish(s,1);
  require(!s.cinematic.rescueSucceeded && s.arena.boss.ringDodgeMask==0u,"with no rescuer a failed target is not exempt");
  awaitPhaseApproach(s,1,3);
  require(s.arena.players[0].health==70,"a failed solo target takes the ring damage");
 }
 // --- No cinematic when the fight is a legacy single-phase fixture ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.finalPhase=1; // legacy: the boss is defeated at phase 1, no transition
  s.arena.targetHealth=0; s.step(idle(),1);
  require(!s.cinematicActive(),"no phase cinematic runs in a single-phase fight");
  require(s.arena.boss.state==BossState::Defeated,"the single-phase boss is defeated directly");
 }
 std::cout<<"phase-cinematic: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}

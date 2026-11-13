// The Fourth Egg (Cinematic Combat and Visual Overhaul, Section 6):
// the opening entrance's interactive dodge QTE, driven through Session.
// Success takes no damage; failure takes 20 (never lethal); each present
// player resolves independently; a disconnected player takes no damage;
// the QTE always completes inside the entrance stage.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
// Drive a session to the opening entrance (the chicken has arrived).
static void enterEntrance(Session& s) {
 s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=0;
}
// Step until the fight begins (or the bound is hit). Returns the ticks used.
static int runToFight(Session& s,Inputs in,unsigned presence=1) {
 int ticks=0;
 for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(in,presence);
 require(s.opening.fightReady(),"the opening reaches the fight");
 return ticks;
}
int main() {
 // --- The QTE triggers at tick 135 and the entrance clock freezes ---
 {
  Session s; enterEntrance(s);
  auto in=idle();
  for(int i=0;i<135;i++) s.step(in,1);
  require(s.opening.entranceTicks==135 && !s.cinematicActive(),"no cinematic before the trigger tick");
  s.step(in,1); // tick 135: trigger fires, entrance advances to 136
  require(s.cinematicActive(),"the Fourth Egg cinematic starts at entrance tick 135");
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="fourth_egg","the active cinematic is the Fourth Egg");
  require(s.cinematic.state==QteState::PromptPreparation,"the Fourth Egg skips the prelude: the entrance already is the cinematic");
  const int frozen=s.opening.entranceTicks;
  for(int i=0;i<20;i++) s.step(in,1);
  require(s.opening.entranceTicks==frozen,"the entrance clock freezes while the QTE runs");
 }
 // --- Success: dodge, no damage, the fight begins normally ---
 {
  Session s; enterEntrance(s);
  auto in=idle();
  for(int i=0;i<136;i++) s.step(in,1); // trigger fires
  require(s.cinematicActive(),"the cinematic is active");
  for(int i=0;i<15;i++) s.step(in,1); // PromptPreparation -> AwaitingInput
  require(s.cinematic.state==QteState::AwaitingInput,"the prompt opens");
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
  require(s.cinematic.results[0].success,"the Dodge press succeeds");
  int qt=0; for(;qt<500 && !s.cinematic.finished;qt++) s.step(idle(),1);
  require(s.cinematic.finished && s.opening.stage==OpeningStage::Entrance,"the QTE finishes inside the entrance");
  runToFight(s,idle(),1);
  require(s.arena.players[0].health==100,"a successful dodge takes no damage");
  require(s.cinematicDef==nullptr,"the cinematic is consumed when the fight begins");
 }
 // --- Failure: no input, 20 damage, still nonlethal ---
 {
  Session s; enterEntrance(s);
  auto in=idle();
  int qt=0; for(;qt<1000 && !s.cinematic.finished;qt++) s.step(in,1);
  require(s.cinematic.failed() && s.opening.stage==OpeningStage::Entrance,"an unanswered Fourth Egg fails inside the entrance");
  runToFight(s,idle(),1);
  require(s.arena.players[0].health==80,"a failed Fourth Egg deals exactly 20 damage");
  require(s.arena.players[0].health>0,"the tutorial failure is never lethal");
 }
 // --- Wrong input fails ---
 {
  Session s; enterEntrance(s);
  auto in=idle();
  for(int i=0;i<136;i++) s.step(in,1);
  for(int i=0;i<15;i++) s.step(in,1);
  auto wrong=idle(); wrong[0].interact=true; s.step(wrong,1); // Confirm instead of Dodge
  require(s.cinematic.results[0].responded && !s.cinematic.results[0].success,"Confirm during the Dodge prompt fails");
  runToFight(s,idle(),1);
  require(s.arena.players[0].health==80,"the wrong input takes the 20 damage");
 }
 // --- Group: each present player resolves independently ---
 {
  Session s; enterEntrance(s);
  auto in=idle();
  for(int i=0;i<136;i++) s.step(in,3);
  for(int i=0;i<15;i++) s.step(in,3);
  auto d0=idle(); d0[0].dodge=true; s.step(d0,3); // Player 1 dodges, Player 2 does not
  require(s.cinematic.results[0].success && !s.cinematic.results[1].responded,"Player 1 succeeds while Player 2 is still pending");
  runToFight(s,idle(),3);
  require(s.arena.players[0].health==100 && s.arena.players[1].health==80,"the dodger is unharmed, the silent player takes 20");
 }
 // --- A disconnected player takes no damage ---
 {
  Session s; enterEntrance(s);
  auto in=idle();
  for(int i=0;i<136;i++) s.step(in,1);
  for(int i=0;i<15;i++) s.step(in,1);
  auto gone=idle(); gone[0].connected=false;
  for(int i=0;i<kQteDisconnectTimeoutTicks+5;i++) s.step(gone,1); // the 10 s disconnect timeout
  require(s.cinematic.disconnectTimeout,"the disconnect times out");
  runToFight(s,idle(),1);
  require(s.arena.players[0].health==100,"a disconnected player takes no QTE damage");
 }
 // --- The QTE runs once per entrance ---
 {
  Session s; enterEntrance(s);
  runToFight(s,idle(),1); // the Fourth Egg ran and failed
  require(s.cinematicDoneThisEntrance,"the Fourth Egg ran for this entrance");
  require(s.arena.players[0].health==80,"the failure damage applied once");
 }
 // --- The camera follows the Fourth Egg in a real Session (M5) ---
 {
  Session s; enterEntrance(s);
  auto in=idle();
  require(s.camera.frame().zoom==1.f,"the camera starts at the gameplay frame");
  for(int i=0;i<135;i++) s.step(in,1);
  s.step(in,1); // trigger fires
  require(s.cinematicActive(),"the Fourth Egg is active for the camera test");
  bool moved=false;
  for(int i=0;i<250 && !s.opening.fightReady();i++) { s.step(in,1); if(s.camera.frame().zoom!=1.f) moved=true; } // the QTE (105) plus the entrance's remaining ticks (104)
  require(moved,"the camera moves off the gameplay frame during the Fourth Egg in Session");
  require(s.opening.fightReady(),"the fight begins after the Fourth Egg");
  // Failure shakes the camera (the strike lands); the shake ends.
  require(s.camera.shakeTicks>0,"the Fourth Egg failure shakes the camera");
  for(int i=0;i<30;i++) s.step(in,1);
  require(s.camera.shakeTicks==0,"the strike shake ends");
 }
 // --- Reduced motion pins the Session camera during the Fourth Egg (M5) ---
 {
  Session s; s.reducedMotion=true; enterEntrance(s);
  auto in=idle();
  for(int i=0;i<135;i++) s.step(in,1);
  s.step(in,1);
  for(int i=0;i<250 && !s.opening.fightReady();i++) s.step(in,1); // the QTE (105) plus the entrance's remaining ticks (104)
  s.step(in,1); // one more tick: the strike shake set at fight start is cleared by the reduced-motion update
  require(s.camera.frame().zoom==1.f && s.camera.shakeTicks==0,"reduced motion keeps the Session camera at the gameplay frame, shake included");
 }
 std::cout<<"fourth_egg tests: "<<checks<<" checks passed\n";
 return 0;
}

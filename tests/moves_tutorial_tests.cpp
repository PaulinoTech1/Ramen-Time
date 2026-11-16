// Feel Alive Batch E: the focused playable moves tutorial. The offer,
// every lesson driven through the real Session transitions, skip
// behavior, the QTE lesson (answered and timed out), disconnects, the
// full-party card fallback, save/restore transience, and the
// no-campaign-leak guarantee.
#include <iostream>
#include <cmath>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static Session freshGame() { Session s; s.opening=MarketOpening::newGame(); return s; }
// Accept the offer with a fresh Dodge edge (release tick first).
static void acceptOffer(Session& s,unsigned presence) {
 s.step(idle(),presence);
 auto in=idle(); in[0].dodge=true;
 s.step(in,presence);
 require(s.tutorial.active,"a fresh Dodge edge accepts the offer");
}
// Steer player 0 toward (tx,tz) until within range, or the cap.
static void steerTo(Session& s,float tx,float tz,unsigned presence,int cap=600) {
 for(int t=0;t<cap;t++) {
  const auto& p=s.arena.players[0];
  const float dx=tx-p.x,dz=tz-p.z;
  if(dx*dx+dz*dz<.09f) return;
  const float len=std::sqrt(dx*dx+dz*dz);
  auto in=idle(); in[0].x=dx/len; in[0].z=dz/len;
  s.step(in,presence);
 }
}
// Skip the current lesson with a Dodge edge (release tick first).
static void skipLesson(Session& s,unsigned presence) {
 s.step(idle(),presence);
 auto in=idle(); in[0].dodge=true;
 s.step(in,presence);
 s.step(idle(),presence);
}
// Device-faithful frame: native.cpp clears dodge/fire/cancel/collect
// after the first step of each frame, so a Java one-shot Dodge pulse
// reaches exactly one session step. A steps==0 frame steps nothing (the
// one-shot persists on the Java side and lands on the next stepped
// frame). Tutorial-entry investigation, 2026-11-15.
static void frame(Session& s,Inputs in,unsigned presence,int steps) {
 for(int t=0;t<steps;t++) { s.step(in,presence); for(auto& i:in) { i.fire=false; i.dodge=false; i.cancel=false; i.collect=false; } }
}
int main() {
 // --- The offer: due on arrival page 0, accepts on a fresh Dodge edge ---
 {
  Session s=freshGame();
  require(s.tutorialOfferDue(),"the offer is due on arrival page 0");
  require(!s.tutorial.active,"the tutorial starts inactive");
  s.step(idle(),1);
  require(s.tutorialOfferDue(),"idling keeps the offer due");
  auto in=idle(); in[0].dodge=true;
  s.step(in,1);
  require(s.tutorial.active && s.tutorial.lesson==TutorialLesson::Move,"a fresh Dodge edge starts the tutorial at the Move lesson");
  require(s.tutorial.decided,"accepting decides the offer");
  require(!s.arena.combat && s.arena.targetHealth==100 && s.arena.allowRevive,"the tutorial uses a non-combat practice arena with revive enabled");
  require(s.arena.players[0].inventory==4,"the practice arena starts with ammo");
  require(s.opening.stage==OpeningStage::OutsideMarket && s.opening.arrivalPage==0,"beginning the tutorial leaves the opening untouched");
  require(!s.tutorialOfferDue(),"the offer is not due while the tutorial runs");
 }
 // --- A dodge held from before the offer never accepts it ---
 {
  Session s=freshGame();
  auto held=idle(); held[0].dodge=true;
  for(int t=0;t<30;t++) s.step(held,1);
  require(!s.tutorial.active,"a held Dodge never accepts the offer");
  s.step(idle(),1);
  s.step(held,1);
  require(s.tutorial.active,"release plus a fresh press accepts");
 }
 // --- Confirm falls through: declining advances the arrival, ending the offer ---
 {
  Session s=freshGame();
  for(int t=0;t<95;t++) s.step(idle(),1); // the read gate opens
  auto in=idle(); in[0].interact=true;
  s.step(in,1);
  require(s.opening.arrivalPage==1,"Confirm turns the arrival page");
  require(!s.tutorial.active && !s.tutorialOfferDue(),"declining ends the offer without starting the tutorial");
 }
 // --- Device-faithful entry: Java one-shot Dodge pulses through frames ---
 {
  Session s=freshGame();
  for(int f=0;f<120;f++) frame(s,idle(),1,1);
  auto in=idle(); in[0].dodge=true;
  frame(s,in,1,1);
  require(s.tutorial.active,"a one-shot Dodge pulse after idling enters the tutorial");
 }
 {
  Session s=freshGame();
  auto in=idle(); in[0].dodge=true;
  frame(s,in,1,1); // a first-frame press meets the all-true release guard
  require(!s.tutorial.active,"a first-frame Dodge press is swallowed by the release guard (intended)");
  frame(s,idle(),1,1);
  frame(s,in,1,1);
  require(s.tutorial.active,"release plus a fresh one-shot press enters");
 }
 {
  Session s=freshGame();
  for(int f=0;f<40;f++) frame(s,idle(),1,3);
  auto in=idle(); in[0].dodge=true;
  frame(s,in,1,3);
  require(s.tutorial.active,"a one-shot press inside a 3-step frame enters");
 }
 {
  Session s=freshGame();
  for(int f=0;f<60;f++) frame(s,idle(),1,1);
  auto in=idle(); in[0].dodge=true;
  frame(s,in,1,0); frame(s,in,1,0); // steps==0 renders: the press persists
  frame(s,in,1,1);
  require(s.tutorial.active,"a press surviving steps==0 frames enters");
 }
 {
  Session s=freshGame();
  for(int f=0;f<60;f++) frame(s,idle(),1,1);
  auto in=idle(); in[0].dodge=true; in[0].cancel=true;
  frame(s,in,1,1);
  require(!s.tutorial.active,"a Dodge pulse sharing a frame with Cancel is ignored");
  frame(s,idle(),1,1);
  auto clean=idle(); clean[0].dodge=true;
  frame(s,clean,1,1);
  require(s.tutorial.active,"the next clean press enters");
 }
 // --- The prompt names the button that works ---
 {
  require(contains(tutorialOfferLine(),"Press {Dodge} for a minute of moves practice"),"the offer names the Dodge button for entry");
  require(contains(tutorialOfferLine(),"{Confirm} to start lunch"),"the offer names Confirm for declining");
 }
 // --- The full lesson walkthrough, solo, through real Session transitions ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  // Move: walk.
  for(int t=0;t<60 && s.tutorial.lesson==TutorialLesson::Move;t++) { auto in=idle(); in[0].x=1; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Pickup,"walking completes the Move lesson, and the egg refill comes next");
  require(s.arena.players[0].inventory==0,"the Pickup lesson starts with empty hands");
  // Pickup: steer back to the pad, press Collect, wait for the reload.
  steerTo(s,Arena::pad(0),Arena::padZ(0),1);
  for(int t=0;t<150 && s.tutorial.lesson==TutorialLesson::Pickup;t++) { auto in=idle(); in[0].collect=true; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Aim,"pressing Collect at the pile completes the Pickup lesson");
  require(s.arena.players[0].inventory>0,"the player leaves the Pickup lesson holding eggs");
  // Aim: aim the right stick.
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Aim;t++) { auto in=idle(); in[0].aimX=1; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Throw,"aiming completes the Aim lesson");
  // Throw: one egg.
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Throw;t++) { auto in=idle(); in[0].fire=true; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::HitTarget,"throwing completes the Throw lesson");
  // Hit the target: steer to (0,2), aim downrange, fire, wait for the egg.
  steerTo(s,0,2,1);
  { auto in=idle(); in[0].aimX=0; in[0].aimZ=-1; in[0].fire=true; s.step(in,1); }
  for(int t=0;t<180 && s.tutorial.lesson==TutorialLesson::HitTarget;t++) s.step(idle(),1);
  require(s.tutorial.lesson==TutorialLesson::Dodge,"hitting the target completes the HitTarget lesson");
  require(s.arena.targetHealth==100,"the target resets for the next lesson");
  // Dodge: one dodge.
  s.step(idle(),1);
  { auto in=idle(); in[0].dodge=true; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Charge,"dodging completes the Dodge lesson (it does not skip it)");
  // Charge: hold to full, release, watch for the charged egg.
  for(int t=0;t<70;t++) { auto in=idle(); in[0].charge=true; s.step(in,1); }
  require(s.tutorial.chargeReadySeen,"holding Charge reaches full charge");
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Charge;t++) s.step(idle(),1);
  require(s.tutorial.lesson==TutorialLesson::Guard,"releasing a full charge completes the Charge lesson");
  // Guard: hold Guard for half a second.
  for(int t=0;t<40 && s.tutorial.lesson==TutorialLesson::Guard;t++) { auto in=idle(); in[0].guard=true; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Revive,"holding Guard completes the Guard lesson");
  // Revive: hold Confirm beside the downed partner, standing still.
  require(s.tutorial.partnerSlot==1,"the training partner is the lowest unoccupied slot");
  require(s.arena.players[1].present && s.arena.players[1].health==0,"the partner is present and downed");
  for(int t=0;t<150 && s.tutorial.lesson==TutorialLesson::Revive;t++) { auto in=idle(); in[0].interact=true; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Cure,"holding Confirm revives the partner");
  // Cure: hold Confirm beside the poisoned partner.
  require(s.arena.players[1].poisonDoses==1 && s.arena.players[1].health>0,"the partner is poisoned for the Cure lesson");
  for(int t=0;t<150 && s.tutorial.lesson==TutorialLesson::Cure;t++) { auto in=idle(); in[0].interact=true; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::SoyCard,"holding Confirm cures the partner");
  require(s.tutorial.partnerSlot<0 && !s.arena.players[1].present,"the partner is restored when the lessons end");
  // Soy card: Confirm advances.
  s.step(idle(),1);
  { auto in=idle(); in[0].interact=true; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Qte,"Confirm advances the soy card");
  // QTE: answer both group prompts with fresh pulsed edges.
  for(int t=0;t<900 && s.tutorial.lesson==TutorialLesson::Qte;t++) {
   auto in=idle();
   const auto& q=s.tutorial.qte;
   if(q.state==QteState::AwaitingInput && t%2==0) {
    if(q.activePrompt().action==QteAction::Dodge) in[0].dodge=true;
    else if(q.activePrompt().action==QteAction::Confirm) in[0].interact=true;
   }
   s.step(in,1);
  }
  require(s.tutorial.lesson==TutorialLesson::Done,"answering both prompts completes the QTE lesson");
  require(s.tutorial.qteRan && s.tutorial.qteSucceeded,"both practice prompts were answered clean");
  // Completion card: Confirm ends the tutorial; the opening resumes untouched.
  s.step(idle(),1);
  { auto in=idle(); in[0].interact=true; s.step(in,1); }
  require(!s.tutorial.active && s.tutorial.decided,"Confirm on the completion card ends the tutorial");
  require(s.opening.stage==OpeningStage::OutsideMarket && s.opening.arrivalPage==0,"the opening is exactly where the tutorial found it");
  require(!s.tutorialOfferDue(),"the tutorial never re-offers after completion");
  // No campaign leak: no XP, no levels, no mastery, no hunger, no result.
  require(s.levels[0].level==1 && s.levels[0].xp==0,"the tutorial grants no XP");
  bool masteryClean=true; for(const auto& m:s.mastery) for(int xp:m.xp) masteryClean=masteryClean && xp==0;
  require(masteryClean,"the tutorial grants no mastery XP");
  require(s.progress.result==RunResult::Active,"the tutorial records no fight result");
 }
 // --- Skip behavior: Dodge skips every lesson except Dodge and QTE ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::Pickup,"Dodge skips the Move lesson");
  skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::Dodge,"skips walk the lesson list");
  s.step(idle(),1);
  { auto in=idle(); in[0].dodge=true; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Charge,"Dodge on the Dodge lesson completes it, never skips it");
  skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::SoyCard,"skips reach the soy card");
  skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::Qte,"Dodge skips the soy card");
  // The QTE lesson ignores Dodge-skips and completes on timeout.
  for(int t=0;t<600 && s.tutorial.lesson==TutorialLesson::Qte;t++) { auto in=idle(); in[0].dodge=(t%2==0); s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Done,"the QTE lesson completes on timeout even with Dodge mashing");
  require(s.tutorial.qteRan,"the timed-out QTE ran to completion");
 }
 // --- An empty hand is topped up outside the Pickup lesson (play-test 2026-11-16) ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  for(int i=0;i<4;i++) skipLesson(s,1); // Move, Pickup, Aim, Throw
  require(s.tutorial.lesson==TutorialLesson::HitTarget,"skips reach the HitTarget lesson");
  s.arena.players[0].inventory=0; // every egg missed
  s.step(idle(),1);
  require(s.arena.players[0].inventory==4,"HitTarget refills an empty hand so the player can keep throwing");
 }
 // --- Any present player's success advances; disconnects strand nobody ---
 {
  Session s=freshGame();
  acceptOffer(s,3);
  auto gone=idle(); gone[0].connected=false; gone[0].cancel=true;
  for(int t=0;t<10;t++) s.step(gone,3); // P1 gone before the lesson starts
  for(int t=0;t<60 && s.tutorial.lesson==TutorialLesson::Move;t++) { auto in=idle(); in[0].connected=false; in[0].cancel=true; in[1].x=1; s.step(in,3); }
  require(s.tutorial.lesson==TutorialLesson::Pickup,"a second player advances the lesson after the first disconnects");
  { s.step(idle(),3); auto in=idle(); in[1].dodge=true; s.step(in,3); s.step(idle(),3); }
  require(s.tutorial.lesson==TutorialLesson::Aim,"the second player can skip the Pickup lesson");
  // Everyone disconnects: no progress, no crash; reconnecting resumes.
  auto allGone=idle(); for(auto& i:allGone) { i.connected=false; i.cancel=true; }
  for(int t=0;t<30;t++) s.step(allGone,3);
  require(s.tutorial.active && s.tutorial.lesson==TutorialLesson::Aim,"an all-disconnect freeze changes nothing");
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Aim;t++) { auto in=idle(); in[1].aimX=1; s.step(in,3); }
  require(s.tutorial.lesson==TutorialLesson::Throw,"reconnecting resumes the tutorial");
 }
 // --- A full party turns the partner lessons into cards ---
 {
  Session s=freshGame();
  acceptOffer(s,4095);
  for(int i=0;i<8;i++) skipLesson(s,4095); // Move..Guard
  require(s.tutorial.lesson==TutorialLesson::Revive,"skips reach the Revive lesson");
  require(s.tutorial.partnerSlot<0,"a full party has no spare training partner");
  require(contains(tutorialText(s.tutorial),"words only"),"the full-party Revive lesson says it is words only");
  s.step(idle(),4095);
  { auto in=idle(); in[0].interact=true; s.step(in,4095); }
  require(s.tutorial.lesson==TutorialLesson::Cure,"Confirm advances the Revive card");
  s.step(idle(),4095);
  { auto in=idle(); in[0].interact=true; s.step(in,4095); }
  require(s.tutorial.lesson==TutorialLesson::SoyCard,"Confirm advances the Cure card");
 }
 // --- Save/restore: the tutorial is transient, the offer returns, the opening is intact ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  for(int t=0;t<60 && s.tutorial.lesson==TutorialLesson::Move;t++) { auto in=idle(); in[0].x=1; s.step(in,1); }
  require(s.tutorial.lesson==TutorialLesson::Pickup,"the tutorial advanced before the save");
  const auto savedOpening=saveOpeningState(s.opening);
  Session restored;
  MarketOpening opened;
  require(loadOpeningState(savedOpening,opened),"the opening record loads");
  restored.opening=opened;
  require(!restored.tutorial.active && restored.tutorialOfferDue(),"a restore re-offers the tutorial exactly once");
  require(restored.opening.stage==OpeningStage::OutsideMarket && restored.opening.arrivalPage==0,"the restored opening is intact");
 }
 // --- The fight handoff replaces the practice arena ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  for(int i=0;i<11;i++) skipLesson(s,1); // Move..SoyCard
  for(int t=0;t<600 && s.tutorial.lesson==TutorialLesson::Qte;t++) s.step(idle(),1); // timeout
  s.step(idle(),1);
  { auto in=idle(); in[0].interact=true; s.step(in,1); }
  require(!s.tutorial.active,"the tutorial is done");
  require(!s.arena.combat,"the practice arena is still live before the handoff");
  s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=kOpeningEntranceTicks-1; s.cinematicDoneThisEntrance=true;
  s.step(idle(),1);
  require(s.arena.combat && s.arena.finalPhase==3,"the opening handoff replaces the practice arena with the real fight");
  require(s.progress.kind==RunKind::Opening,"the handoff starts the opening run");
 }
 // --- Text: lesson numbering, binding tokens, no pipe separators, offer line ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  const auto text=tutorialText(s.tutorial);
  require(text.rfind("MOVES PRACTICE\n",0)==0,"the tutorial text starts with its title");
  require(contains(text,"Lesson 1 of 12"),"the first lesson is numbered");
  require(contains(text,"{Dodge}: skip this lesson"),"the skip footer names the Dodge binding token");
  require(!contains(text," | "),"tutorial text has no pipe separators");
  const auto offer=tutorialOfferLine();
  require(contains(offer,"{Dodge}") && contains(offer,"{Confirm}"),"the offer line names both bindings as tokens");
  for(int i=0;i<11;i++) skipLesson(s,1);
  for(int t=0;t<600 && s.tutorial.lesson==TutorialLesson::Qte;t++) s.step(idle(),1);
  const auto done=tutorialText(s.tutorial);
  require(contains(done,"{Map}") && contains(done,"{Explore}") && contains(done,"{Pause}"),"the completion card explains the map, explore, and pause bindings");
  require(contains(done,"scooter"),"the completion card mentions the scooter");
  require(contains(done,"missed prompt"),"the timed-out QTE reports honestly on the completion card");
  require(!contains(done,"Lesson 13"),"the completion card is not numbered as a lesson");
 }
 // --- The practice def is not in the cinematic registry ---
 {
  require(validCinematicRegistry(),"the registry stays valid with the tutorial present");
  require(cinematicDefById("moves_tutorial")==nullptr,"the practice def is local to the tutorial, never registered");
  const auto& def=MovesTutorial::practiceDef();
  require(std::string(def.id)=="moves_tutorial","the practice def carries the tutorial id");
 }
 std::cout<<"moves_tutorial_tests: "<<checks<<" checks passed\n";
 return 0;
}

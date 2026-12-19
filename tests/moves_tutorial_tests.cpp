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
// Walkthrough tests acknowledge completed actions between lesson checks.
static void performAndAcknowledge(Session& s,const Inputs& in,unsigned presence) {
 s.step(in,presence);
 if(!s.tutorial.awaitingConfirm) return;
 auto confirm=idle();
 for(unsigned i=0;i<12;i++) confirm[i].connected=in[i].connected;
 s.step(confirm,presence);
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && confirm[i].connected) {
  confirm[i].interact=true;
  s.step(confirm,presence);
  break;
 }
}
static void acknowledge(MovesTutorial& tutorial,Arena& arena,unsigned presence) {
 tutorial.step(idle(),presence,arena);
 auto in=idle(); in[std::countr_zero(presence)].interact=true;
 tutorial.step(in,presence,arena);
}
static bool contains(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
static Session freshGame() { Session s; s.opening=MarketOpening::newGame(); return s; }
// Accept the offer with a fresh Dodge edge (release tick first).
static void acceptOffer(Session& s,unsigned presence) {
 performAndAcknowledge(s,idle(),presence);
 auto in=idle(); in[0].dodge=true;
 performAndAcknowledge(s,in,presence);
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
  performAndAcknowledge(s,in,presence);
 }
}
// Skip the current lesson deliberately: Dodge, Confirm, and R1 Throw never skip a live lesson.
// A card advances on a fresh Confirm (`interact`) edge; a live lesson skips on a fresh
// dual-shoulder Guard + Explore/Aim (`guard && aimHold`) hold of kTutorialSkipHoldTicks.
static void skipLesson(Session& s,unsigned presence) {
 performAndAcknowledge(s,idle(),presence);
 if(s.tutorial.cardLesson()) {
  auto in=idle(); in[0].interact=true;
  performAndAcknowledge(s,in,presence);
 } else {
  auto in=idle(); in[0].guard=true; in[0].aimHold=true;
  for(int t=0;t<kTutorialSkipHoldTicks+5;t++) performAndAcknowledge(s,in,presence);
 }
 performAndAcknowledge(s,idle(),presence);
}
// Device-faithful frame: native.cpp clears dodge/fire/cancel/collect
// after the first step of each frame, so a Java one-shot Dodge pulse
// reaches exactly one session step. A steps==0 frame steps nothing (the
// one-shot persists on the Java side and lands on the next stepped
// frame). Tutorial-entry investigation, 2026-11-15.
static void frame(Session& s,Inputs in,unsigned presence,int steps) {
 for(int t=0;t<steps;t++) { performAndAcknowledge(s,in,presence); for(auto& i:in) { i.fire=false; i.dodge=false; i.cancel=false; i.collect=false; } }
}
// Drive a fresh session to the Charge lesson, the way the walkthrough
// does. The session arrives in the Charge lesson on the tick the Dodge
// lesson completes, with dodgeHeld set by requireRelease.
static void driveToCharge(Session& s) {
 acceptOffer(s,1);
 for(int t=0;t<60 && s.tutorial.lesson==TutorialLesson::Move;t++) { auto in=idle(); in[0].x=1; performAndAcknowledge(s,in,1); }
 steerTo(s,Arena::pad(0),Arena::padZ(0),1);
 for(int t=0;t<150 && s.tutorial.lesson==TutorialLesson::Pickup;t++) { auto in=idle(); in[0].collect=true; performAndAcknowledge(s,in,1); }
 for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Aim;t++) { auto in=idle(); in[0].aimX=1; performAndAcknowledge(s,in,1); }
 { auto in=idle(); in[0].lockToggle=true; performAndAcknowledge(s,in,1); }
 for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Throw;t++) { auto in=idle(); in[0].fire=true; performAndAcknowledge(s,in,1); }
 steerTo(s,0,2,1);
 { auto in=idle(); in[0].aimX=0; in[0].aimZ=-1; in[0].fire=true; performAndAcknowledge(s,in,1); }
 for(int t=0;t<180 && s.tutorial.lesson==TutorialLesson::HitTarget;t++) performAndAcknowledge(s,idle(),1);
 performAndAcknowledge(s,idle(),1);
 { auto in=idle(); in[0].dodge=true; performAndAcknowledge(s,in,1); }
}
// Continue from the Charge lesson to the Poison lesson, holding Confirm
// from the Revive lesson onward without ever releasing it, the way a
// player who revives and cures by holding Confirm arrives at Poison.
static void driveToPoisonHoldingConfirm(Session& s) {
 driveToCharge(s);
 for(int t=0;t<70;t++) { auto in=idle(); in[0].charge=true; performAndAcknowledge(s,in,1); }
 for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Charge;t++) performAndAcknowledge(s,idle(),1);
 skipLesson(s,1);
 for(int t=0;t<40 && s.tutorial.lesson==TutorialLesson::Guard;t++) { auto in=idle(); in[0].guard=true; performAndAcknowledge(s,in,1); }
 for(auto lesson:{TutorialLesson::Revive,TutorialLesson::Cure}) {
  require(s.tutorial.lesson==lesson,"the solo bot enters each recovery lesson");
  auto in=idle(); in[0].interact=true;
  for(int t=0;t<90;t++) s.step(in,1);
  require(s.tutorial.awaitingConfirm,"a completed recovery waits for acknowledgement");
  s.step(idle(),1);
  s.step(in,1);
 }
}
int main() {
 // The campaign keeps hands-on drills and one explicit acknowledgement per drill.
 {
  Session s=freshGame(); s.setCompleteGameMode(true); acceptOffer(s,1);
  require(s.tutorial.roosterAfterPractice && contains(s.fieldManualHudText(1),"Lesson 1 of 9"),"opening uses nine hands-on drills");
  int stepNum=1;
  for(auto lesson:kOpeningPracticeLessons) {
   require(s.tutorial.lesson==lesson,"short opening uses the expected lesson order");
   if(lesson==TutorialLesson::Done) break;
   s.tutorial.advance(s.arena,1);
   require(contains(s.tutorial.stepAttributionLine(),"Lesson "+std::to_string(stepNum)+":"),"opening step credit matches sequential lesson count");
   ++stepNum;
  }
  s.step(idle(),1);
  auto confirm=idle(); confirm[0].interact=true;
  s.step(confirm,1);
  require(s.tutorialBoss.active && s.tutorialBoss.step==TutorialStep::WinAndContinue,
          "opening enters the final Rooster spar without repeating basics");
  auto chord=idle(); chord[0].guard=chord[0].aimHold=true;
  s.step(idle(),1);
  for(int tick=0;tick<kPracticeRoosterQuickExitTicks;tick++) s.step(chord,1);
  require(!s.tutorialBoss.active && s.tutorialBoss.skipped,"one hold leaves the final spar");
  s.tutorialBoss.start();
  s.tutorialBoss.quickSparring=true;
  s.tutorialBoss.step=TutorialStep::WinAndContinue;
  for(int hit=0;hit<3;hit++) {
   s.arena.eggs[0]={s.tutorialBoss.bossX,s.tutorialBoss.bossZ+.3f,0.f,-14.f,0.f,0,true,30,.9f,.5f,true,false};
   s.step(idle(),1);
  }
  require(s.tutorialBoss.awaitingConfirm && s.tutorialBoss.bossHp==0,"the final spar waits for acknowledgement after the winning hit");
  s.step(idle(),1);
  s.step(confirm,1);
  require(!s.tutorialBoss.active && s.tutorialBoss.completed && !s.progress.openingVictory,
          "acknowledgement returns to lunch without awarding campaign victory");
 }
 {
  Session s=freshGame(); s.setCompleteGameMode(true); acceptOffer(s,1);
  auto walk=idle(); walk[0].x=1;
  for(int tick=0;tick<60 && !s.tutorial.awaitingConfirm;tick++) s.step(walk,1);
  require(s.tutorial.awaitingConfirm && s.tutorial.lesson==TutorialLesson::Move,"completion still waits for the player");
  auto chord=idle(); chord[0].guard=chord[0].aimHold=true;
  s.step(idle(),1);
  for(int tick=1;tick<kOpeningPracticeExitTicks;tick++) s.step(chord,1);
  require(s.tutorial.active,"a short hold cannot leave the tutorial");
  s.step(chord,1);
  require(!s.tutorial.active && !s.tutorialBoss.active && s.opening.arrivalActive(),
          "one deliberate hold exits the entire opening tutorial even at acknowledgement");
  s.startFieldManual(1);
  require(contains(s.fieldManualHudText(1),"Lesson 1 of 21"),"Settings still opens the full Field Manual");
 }
 // Sparse slots and disconnects must never leave a phantom body.
 {
  Arena a(false); MovesTutorial t; t.begin(0x21,a,false);
  t.lesson=TutorialLesson::Revive; t.enterLesson(a,0x21);
  require(t.partnerSlot==0 && a.players[0].health==0 && !a.players[1].present,
          "revive targets a real slot in a sparse party");
  auto in=idle(); in[0].connected=false;
  t.step(in,0x21,a);
  require(!a.players[0].present && a.players[0].health>0 && t.practiceBot>=0,
          "disconnect clears the body and introduces the solo bot");
  t.step(idle(),0x21,a);
  require(!t.cardLesson() && t.partnerSlot==0,"reconnecting restores live practice");
 }
 // A solo or unstacked release cannot complete co-op charge.
 {
  Arena a(false); MovesTutorial t; t.begin(3,a,false);
  t.lesson=TutorialLesson::ChargeTogether; t.enterLesson(a,3);
  a.players[0].x=0; a.players[1].x=.5f; a.players[0].z=a.players[1].z=2;
  auto in=idle(); in[0].charge=true;
  for(int tick=0;tick<65;tick++) t.step(in,3,a);
  for(int tick=0;tick<15;tick++) t.step(idle(),3,a);
  require(t.lesson==TutorialLesson::ChargeTogether,"solo charged shot does not pass co-op practice");
  in[1].charge=true;
  for(int tick=0;tick<65;tick++) t.step(in,3,a);
  require(chargeStackGroups(a).groupSize[0]==2,"connected players enter a real charge stack");
  t.step(idle(),3,a);
  require(t.awaitingConfirm && t.lesson==TutorialLesson::ChargeTogether,"a stacked shot waits for Confirm");
  acknowledge(t,a,3);
  require(t.lesson==TutorialLesson::Guard && !a.stackEnabled,"a stacked full charge passes and disables practice stacking");
 }
 // --- The offer: due on arrival page 0, accepts on a fresh Dodge edge ---
 {
  Session s=freshGame();
  require(s.tutorialOfferDue(),"the offer is due on arrival page 0");
  require(!s.tutorial.active,"the tutorial starts inactive");
  performAndAcknowledge(s,idle(),1);
  require(s.tutorialOfferDue(),"idling keeps the offer due");
  auto in=idle(); in[0].dodge=true;
  performAndAcknowledge(s,in,1);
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
  for(int t=0;t<30;t++) performAndAcknowledge(s,held,1);
  require(!s.tutorial.active,"a held Dodge never accepts the offer");
  performAndAcknowledge(s,idle(),1);
  performAndAcknowledge(s,held,1);
  require(s.tutorial.active,"release plus a fresh press accepts");
 }
 // --- H-FH-1: Confirm falls through to the page turn, but the offer is
 // re-offered on the next arrival page while undecided; paging past
 // page 0 no longer ends the offer silently for the session. ---
 {
  Session s=freshGame();
  for(int t=0;t<95;t++) performAndAcknowledge(s,idle(),1); // the read gate opens
  auto in=idle(); in[0].interact=true;
  performAndAcknowledge(s,in,1);
  require(s.opening.arrivalPage==1,"Confirm turns the arrival page");
  require(!s.tutorial.active && s.tutorialOfferDue(),"H-FH-1: turning the page re-offers the tutorial without starting it");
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
  require(contains(tutorialOfferLine(),"Press {Dodge} for moves practice"),"the offer names the Dodge button for entry");
  require(!contains(tutorialOfferLine(),"(X)") && !contains(tutorialOfferLine(),"(Circle)"),"the offer names each button once, as its token");
  require(contains(tutorialOfferLine(),"press {Confirm} to start lunch"),"the offer names Confirm for declining");
 }
 // --- The full lesson walkthrough, solo, through real Session transitions ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  // Move: walk.
  for(int t=0;t<60 && s.tutorial.lesson==TutorialLesson::Move;t++) { auto in=idle(); in[0].x=1; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Pickup,"walking completes the Move lesson, and the egg refill comes next");
  require(s.arena.players[0].inventory==0,"the Pickup lesson starts with empty hands");
  // Pickup: steer back to the pad, press Collect, wait for the reload.
  steerTo(s,Arena::pad(0),Arena::padZ(0),1);
  for(int t=0;t<150 && s.tutorial.lesson==TutorialLesson::Pickup;t++) { auto in=idle(); in[0].collect=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Aim,"pressing Collect at the pile completes the Pickup lesson");
  require(s.arena.players[0].inventory>0,"the player leaves the Pickup lesson holding eggs");
  // Aim: aim the right stick.
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Aim;t++) { auto in=idle(); in[0].aimX=1; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::LockOn,"aiming completes the Aim lesson");
  // Lock-on: the lesson publishes the practice target as the fight
  // target; one R3 press locks on and completes the lesson, and the
  // facing snaps toward the target (0,-2).
  require(s.arena.fightTargetValid && s.arena.fightTargetX==0 && s.arena.fightTargetZ==-2,"the Lock-on lesson publishes the practice target as the fight target");
  { auto in=idle(); in[0].lockToggle=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Throw,"pressing R3 locks on and completes the Lock-on lesson");
  require(!s.arena.fightTargetValid,"leaving the Lock-on lesson clears the fight target");
  { const auto& p=s.arena.players[0]; const float dx=0-p.x,dz=-2-p.z,dl=std::sqrt(dx*dx+dz*dz); require(dl>0.05f && (p.facingX*dx+p.facingZ*dz)/dl>0.99f,"the lock snaps facing toward the practice target"); }
  // Throw: one egg.
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Throw;t++) { auto in=idle(); in[0].fire=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::HitTarget,"throwing completes the Throw lesson");
  // Hit the target: steer to (0,2), aim downrange, fire, wait for the egg.
  steerTo(s,0,2,1);
  { auto in=idle(); in[0].aimX=0; in[0].aimZ=-1; in[0].fire=true; performAndAcknowledge(s,in,1); }
  for(int t=0;t<180 && s.tutorial.lesson==TutorialLesson::HitTarget;t++) performAndAcknowledge(s,idle(),1);
  require(s.tutorial.lesson==TutorialLesson::Dodge,"hitting the target completes the HitTarget lesson");
  require(s.arena.targetHealth==100,"the target resets for the next lesson");
  // Dodge: one dodge.
  performAndAcknowledge(s,idle(),1);
  { auto in=idle(); in[0].dodge=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Charge,"dodging completes the Dodge lesson (it does not skip it)");
  // Charge: hold to full, release, watch for the charged egg.
  for(int t=0;t<70;t++) { auto in=idle(); in[0].charge=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.chargeReadySeen,"holding Charge reaches full charge");
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Charge;t++) performAndAcknowledge(s,idle(),1);
  require(s.tutorial.lesson==TutorialLesson::ChargeTogether,"releasing a full charge completes the Charge lesson");
  require(s.tutorial.practiceBot>=0,"a bot joins solo charge practice");
  for(int t=0;t<70;t++) { auto in=idle(); in[0].charge=true; performAndAcknowledge(s,in,1); }
  performAndAcknowledge(s,idle(),1);
  require(s.tutorial.lesson==TutorialLesson::Guard,"the player's stacked shot completes solo charge practice");
  // Guard: hold Guard for half a second.
  for(int t=0;t<40 && s.tutorial.lesson==TutorialLesson::Guard;t++) { auto in=idle(); in[0].guard=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Revive,"holding Guard completes the Guard lesson");
  for(auto lesson:{TutorialLesson::Revive,TutorialLesson::Cure}) {
   require(s.tutorial.lesson==lesson && s.tutorial.partnerSlot==s.tutorial.practiceBot && s.tutorial.practiceBot>=0,
           "the solo bot plays the recovery target");
   auto in=idle(); in[0].interact=true;
   for(int tick=0;tick<95;tick++) s.step(in,1);
   require(s.tutorial.awaitingConfirm && s.tutorial.lesson==lesson,"held Confirm cannot advance the completed lesson");
   s.step(idle(),1);
   s.step(in,1);
  }
  require(s.tutorial.lesson==TutorialLesson::Poison && !s.arena.players[1].present,
          "fresh Confirm advances and removes the bot");
  // Poison: the player is poisoned on entry; Guard+Interact cures.
  require(s.arena.players[0].poisonDoses==1,"the Poison lesson poisons the player on entry");
  const int antidotesBefore=s.meal.diners[0].antidotes;
  performAndAcknowledge(s,idle(),1); // release first: a pre-held combo must not complete the lesson
  { auto in=idle(); in[0].guard=true; in[0].interact=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::TeamPlay,"Guard+Interact cures the practice poison and completes the Poison lesson");
  require(s.arena.players[0].poisonDoses==0,"the practice cure clears the doses");
  require(s.meal.diners[0].antidotes==antidotesBefore,"the practice cure consumes no antidote");
  // Cards: BossReading, Hunger, Builder, Cooking, SoyCard, VisitClock.
  const TutorialLesson cards[7]={TutorialLesson::TeamPlay,TutorialLesson::BossReading,TutorialLesson::Hunger,TutorialLesson::Builder,TutorialLesson::Cooking,TutorialLesson::SoyCard,TutorialLesson::VisitClock};
  for(int c=0;c<7;c++) {
   require(s.tutorial.lesson==cards[c],"the card lessons run in order");
   performAndAcknowledge(s,idle(),1);
   { auto in=idle(); in[0].interact=true; performAndAcknowledge(s,in,1); }
  }
  require(s.tutorial.lesson==TutorialLesson::Qte,"Confirm advances the last card to the QTE lesson");
  // QTE: answer both group prompts with fresh pulsed edges.
  for(int t=0;t<900 && s.tutorial.lesson==TutorialLesson::Qte;t++) {
   auto in=idle();
   const auto& q=s.tutorial.qte;
   if(q.state==QteState::AwaitingInput && t%2==0) {
    if(q.activePrompt().action==QteAction::Dodge) in[0].dodge=true;
    else if(q.activePrompt().action==QteAction::Confirm) in[0].interact=true;
   }
   performAndAcknowledge(s,in,1);
  }
  require(s.tutorial.lesson==TutorialLesson::Done,"answering both prompts completes the QTE lesson");
  require(s.tutorial.qteRan && s.tutorial.qteSucceeded,"both practice prompts were answered clean");
  // Completion card: Confirm ends the tutorial; the opening resumes untouched.
  performAndAcknowledge(s,idle(),1);
  { auto in=idle(); in[0].interact=true; performAndAcknowledge(s,in,1); }
  require(!s.tutorial.active && s.tutorial.decided,"Confirm on the completion card ends the tutorial");
  require(s.opening.stage==OpeningStage::OutsideMarket && s.opening.arrivalPage==0,"the opening is exactly where the tutorial found it");
  require(!s.tutorialOfferDue(),"the tutorial never re-offers after completion");
  // No campaign leak: no XP, no levels, no mastery, no hunger, no result.
  require(s.levels[0].level==1 && s.levels[0].xp==0,"the tutorial grants no XP");
  bool masteryClean=true; for(const auto& m:s.mastery) for(int xp:m.xp) masteryClean=masteryClean && xp==0;
  require(masteryClean,"the tutorial grants no mastery XP");
  require(s.progress.result==RunResult::Active,"the tutorial records no fight result");
 }
 // --- Skip behavior (tutorial rework, Boss 2026-11-24): Dodge never
 // skips or advances a lesson; a deliberate Confirm hold skips a live
 // lesson and a Confirm edge advances a card. ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::Pickup,"a deliberate Confirm hold skips the Move lesson");
  skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::Dodge,"skips walk the lesson list");
  performAndAcknowledge(s,idle(),1);
  { auto in=idle(); in[0].dodge=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Charge,"Dodge on the Dodge lesson completes it through the taught action");
  skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::SoyCard,"skips reach the soy card");
  skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::VisitClock,"Confirm advances the soy card");
  skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::Qte,"Confirm advances the visit-clock card");
  // The QTE lesson ignores Dodge mashing and completes on timeout.
  for(int t=0;t<600 && s.tutorial.lesson==TutorialLesson::Qte;t++) { auto in=idle(); in[0].dodge=(t%2==0); performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Done,"the QTE lesson completes on timeout even with Dodge mashing");
  require(s.tutorial.qteRan,"the timed-out QTE ran to completion");
 }
 // --- Rework regression: Circle (Dodge) mashing never advances a lesson ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  // Twenty fresh Dodge pulses on the Move lesson: still Move.
  for(int p=0;p<20;p++) { auto in=idle(); in[0].dodge=true; performAndAcknowledge(s,in,1); performAndAcknowledge(s,idle(),1); }
  require(s.tutorial.lesson==TutorialLesson::Move,"Circle mashing does not advance the Move lesson");
  // Mixed adversarial input on Pickup: Dodge pulses plus Fire pulses
  // (no eggs to throw) never advance it either.
  skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::Pickup,"the deliberate hold reaches Pickup");
  for(int p=0;p<20;p++) { auto in=idle(); in[0].dodge=true; in[0].fire=true; performAndAcknowledge(s,in,1); performAndAcknowledge(s,idle(),1); }
  require(s.tutorial.lesson==TutorialLesson::Pickup,"mixed Dodge and Fire mashing does not advance the Pickup lesson");
  // Dodge pulses on a card lesson do not advance it; a Confirm edge does.
  skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); skipLesson(s,1); // Pickup, Aim, LockOn, Throw, HitTarget, Dodge
  require(s.tutorial.lesson==TutorialLesson::Charge,"holds walk to the Charge lesson");
  skipLesson(s,1);
  require(s.tutorial.lesson==TutorialLesson::ChargeTogether,"the hold reaches the shared-charge lesson");
  for(int p=0;p<20;p++) { auto in=idle(); in[0].dodge=true; performAndAcknowledge(s,in,1); performAndAcknowledge(s,idle(),1); }
  require(s.tutorial.lesson==TutorialLesson::ChargeTogether,"Circle mashing does not advance shared charge");
  performAndAcknowledge(s,idle(),1);
  { auto in=idle(); in[0].interact=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::ChargeTogether,"Confirm does not advance unfinished shared charge");
 }
 // --- Rework regression: the deliberate skip needs a fresh L1+L2 hold (Confirm hold never skips!) ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  performAndAcknowledge(s,idle(),1);
  auto confirmHold=idle(); confirmHold[0].interact=true;
  for(int t=0;t<200;t++) performAndAcknowledge(s,confirmHold,1);
  require(s.tutorial.lesson==TutorialLesson::Move,"holding Confirm never accidentally skips a live lesson");
  performAndAcknowledge(s,idle(),1);
  auto held=idle(); held[0].guard=true; held[0].aimHold=true;
  for(int t=0;t<kTutorialSkipHoldTicks-1;t++) performAndAcknowledge(s,held,1);
  require(s.tutorial.lesson==TutorialLesson::Move,"89 held ticks do not skip");
  performAndAcknowledge(s,held,1);
  require(s.tutorial.lesson==TutorialLesson::Pickup,"the 90th held tick skips");
  // A hold carried into the lesson (no fresh edge) never skips, even
  // held far past the threshold: the press above is still down.
  for(int t=0;t<240;t++) performAndAcknowledge(s,held,1);
  require(s.tutorial.lesson==TutorialLesson::Pickup,"a carried L1+L2 hold never skips");
  performAndAcknowledge(s,idle(),1);
  for(int t=0;t<kTutorialSkipHoldTicks;t++) performAndAcknowledge(s,held,1);
  require(s.tutorial.lesson==TutorialLesson::Aim,"release plus a fresh L1+L2 hold skips");
 }
 // --- An empty hand is topped up outside the Pickup lesson (play-test 2026-11-16) ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  for(int i=0;i<5;i++) skipLesson(s,1); // Move, Pickup, Aim, LockOn, Throw
  require(s.tutorial.lesson==TutorialLesson::HitTarget,"skips reach the HitTarget lesson");
  s.arena.players[0].inventory=0; // every egg missed
  performAndAcknowledge(s,idle(),1);
  require(s.arena.players[0].inventory>=4,"HitTarget refills an empty hand so the player can keep throwing"); // the top-up grants 4; standing on the pad, the arena refill may add one more
 }
 // --- Stuck holds name their recovery (DEV-131/DEV-138 batch, hardware Test 04) ---
 // Charge: holding R2 across a dodge latches chargeBlocked and the held
 // R2 is ignored until released. The lesson stays on Charge, the hold
 // never charges, and the text names the release-and-hold-again
 // recovery; releasing and holding fresh completes the lesson.
 {
  Session s=freshGame();
  driveToCharge(s);
  require(s.tutorial.lesson==TutorialLesson::Charge,"the drive reaches the Charge lesson");
  // Circle held continuously from the Dodge-completion tick: the held
  // Circle re-dodges when the cooldown expires, latching
  // chargeBlocked while R2 is still held. (Dodge no longer skips, so
  // the lesson stays on Charge either way; the latch is the pin.)
  for(int t=0;t<130;t++) { auto in=idle(); in[0].charge=true; in[0].dodge=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Charge,"a held R2 across a dodge does not complete or skip the Charge lesson");
  require(!s.tutorial.chargeReadySeen && s.arena.players[0].chargeTicks==0 && s.arena.players[0].chargeBlocked,"a held R2 across a dodge never charges");
  require(s.tutorial.chargeStuckSeen && contains(tutorialText(s.tutorial),"release {Charge} and hold it again"),"the Charge lesson names the release-and-hold-again recovery while the hold is stuck");
  performAndAcknowledge(s,idle(),1);
  for(int t=0;t<70;t++) { auto in=idle(); in[0].charge=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.chargeReadySeen,"releasing and holding Charge fresh reaches full charge");
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Charge;t++) performAndAcknowledge(s,idle(),1);
  require(s.tutorial.lesson==TutorialLesson::ChargeTogether,"releasing a full charge completes the Charge lesson");
 }
 // Poison: carrying the Confirm hold out of Cure (which is completed by
 // holding Confirm) and adding Guard never fires, because requireRelease
 // filled antidoteHeld on entry. The lesson stays on Poison, the doses
 // stay, and the text names the release-and-press-again recovery;
 // releasing and pressing fresh cures.
 {
  Session s=freshGame();
  driveToPoisonHoldingConfirm(s);
  require(s.tutorial.lesson==TutorialLesson::Poison,"the drive reaches the Poison lesson with Confirm still held");
  require(s.arena.players[0].poisonDoses==1,"the Poison lesson poisons the player on entry");
  for(int t=0;t<30;t++) { auto in=idle(); in[0].guard=true; in[0].interact=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::Poison,"a carried Guard+Confirm hold does not cure the practice poison");
  require(s.arena.players[0].poisonDoses==1,"the carried hold leaves the doses in place");
  require(s.tutorial.antidoteStuckSeen && contains(tutorialText(s.tutorial),"release {Guard} and {Confirm}, then hold them together again"),"the Poison lesson names the release-and-press-again recovery while the hold is stuck");
  performAndAcknowledge(s,idle(),1);
  { auto in=idle(); in[0].guard=true; in[0].interact=true; performAndAcknowledge(s,in,1); }
  require(s.tutorial.lesson==TutorialLesson::TeamPlay,"a fresh Guard+Confirm press cures the practice poison");
  require(s.arena.players[0].poisonDoses==0,"the fresh cure clears the doses");
 }
 // --- Any present player's success advances; disconnects strand nobody ---
 {
  Session s=freshGame();
  acceptOffer(s,3);
  auto gone=idle(); gone[0].connected=false; gone[0].cancel=true;
  for(int t=0;t<10;t++) performAndAcknowledge(s,gone,3); // P1 gone before the lesson starts
  for(int t=0;t<60 && s.tutorial.lesson==TutorialLesson::Move;t++) { auto in=idle(); in[0].connected=false; in[0].cancel=true; in[1].x=1; performAndAcknowledge(s,in,3); }
  require(s.tutorial.lesson==TutorialLesson::Pickup,"a second player advances the lesson after the first disconnects");
  { performAndAcknowledge(s,idle(),3); auto in=idle(); in[1].guard=true; in[1].aimHold=true; for(int t=0;t<kTutorialSkipHoldTicks;t++) performAndAcknowledge(s,in,3); performAndAcknowledge(s,idle(),3); }
  require(s.tutorial.lesson==TutorialLesson::Aim,"the second player can skip the Pickup lesson with a deliberate hold");
  // Everyone disconnects: no progress, no crash; reconnecting resumes.
  auto allGone=idle(); for(auto& i:allGone) { i.connected=false; i.cancel=true; }
  for(int t=0;t<30;t++) performAndAcknowledge(s,allGone,3);
  require(s.tutorial.active && s.tutorial.lesson==TutorialLesson::Aim,"an all-disconnect freeze changes nothing");
  for(int t=0;t<10 && s.tutorial.lesson==TutorialLesson::Aim;t++) { auto in=idle(); in[1].aimX=1; performAndAcknowledge(s,in,3); }
  require(s.tutorial.lesson==TutorialLesson::LockOn,"reconnecting resumes the tutorial at the Lock-on lesson");
  { auto in=idle(); in[1].lockToggle=true; performAndAcknowledge(s,in,3); }
  require(s.tutorial.lesson==TutorialLesson::Throw,"an R3 press completes the Lock-on lesson");
 }
 // --- Every connected player gets a turn in a full party. ---
 {
  Session s=freshGame();
  acceptOffer(s,4095);
  for(int i=0;i<10;i++) skipLesson(s,4095);
  for(auto lesson:{TutorialLesson::Revive,TutorialLesson::Cure}) {
   for(int target=0;target<12;target++) {
    require(s.tutorial.lesson==lesson && s.tutorial.partnerSlot==target && !s.tutorial.cardLesson(),
            "each connected slot takes a practical turn");
    int fallen=0;
    for(const auto& player:s.arena.players) if(player.present && player.health==0) ++fallen;
    require(fallen==(lesson==TutorialLesson::Revive?1:0),"only the current revive target is down");
    auto in=idle(); in[target==0?1:0].interact=true;
    for(int tick=0;tick<90;tick++) performAndAcknowledge(s,in,4095);
   }
  }
  require(s.tutorial.lesson==TutorialLesson::Poison,"all partner turns lead to self-cure");
  // The Poison lesson is live even with a full party: every present
  // player is poisoned, and Guard+Interact cures the presser.
  require(s.arena.players[0].poisonDoses==1 && s.arena.players[11].poisonDoses==1,"the full-party Poison lesson poisons every present player");
  performAndAcknowledge(s,idle(),4095);
  { auto in=idle(); in[0].guard=true; in[0].interact=true; performAndAcknowledge(s,in,4095); }
  require(s.tutorial.lesson==TutorialLesson::TeamPlay,"Guard+Interact completes the full-party Poison lesson");
  // The card run to the soy card: TeamPlay, BossReading, Hunger, Builder, Cooking.
  for(int c=0;c<5;c++) {
   performAndAcknowledge(s,idle(),4095);
   { auto in=idle(); in[0].interact=true; performAndAcknowledge(s,in,4095); }
  }
  require(s.tutorial.lesson==TutorialLesson::SoyCard,"Confirm advances the card run to the soy card");
 }
 // --- Save/restore: the tutorial is transient, the offer returns, the opening is intact ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  for(int t=0;t<60 && s.tutorial.lesson==TutorialLesson::Move;t++) { auto in=idle(); in[0].x=1; performAndAcknowledge(s,in,1); }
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
  for(int i=0;i<20;i++) skipLesson(s,1); // Move..VisitClock
  for(int t=0;t<600 && s.tutorial.lesson==TutorialLesson::Qte;t++) performAndAcknowledge(s,idle(),1); // timeout
  performAndAcknowledge(s,idle(),1);
  { auto in=idle(); in[0].interact=true; performAndAcknowledge(s,in,1); }
  require(!s.tutorial.active,"the tutorial is done");
  require(!s.arena.combat,"the practice arena is still live before the handoff");
  s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=kOpeningEntranceTicks-1; s.cinematicDoneThisEntrance=true;
  performAndAcknowledge(s,idle(),1);
  require(s.arena.combat && s.arena.finalPhase==3,"the opening handoff replaces the practice arena with the real fight");
  require(s.progress.kind==RunKind::Opening,"the handoff starts the opening run");
 }
 // --- Text: lesson numbering, binding tokens, no pipe separators, offer line ---
 {
  Session s=freshGame();
  acceptOffer(s,1);
  const auto text=tutorialText(s.tutorial);
  require(text.rfind("MOVES PRACTICE\n",0)==0,"the tutorial text starts with its title");
  require(contains(text,"Lesson 1 of 21"),"the first lesson is numbered");
  require(contains(text,"Hold {Guard} + {Explore} to skip this lesson"),"the skip footer names the deliberate Guard + Explore hold");
  require(!contains(text,"{Dodge}: skip"),"no lesson names Dodge as the skip");
  require(!contains(text," | "),"tutorial text has no pipe separators");
  const auto offer=tutorialOfferLine();
  require(contains(offer,"{Dodge}") && contains(offer,"{Confirm}"),"the offer line names both bindings as tokens");
  for(int i=0;i<20;i++) skipLesson(s,1);
  for(int t=0;t<600 && s.tutorial.lesson==TutorialLesson::Qte;t++) performAndAcknowledge(s,idle(),1);
  const auto done=tutorialText(s.tutorial);
  require(contains(done,"{Map}") && contains(done,"{Explore}") && contains(done,"{Pause}"),"the completion card explains the map, explore, and pause bindings");
  require(contains(done,"scooter"),"the completion card mentions the scooter");
  require(contains(done,"missed prompt"),"the timed-out QTE reports honestly on the completion card");
  require(!contains(done,"Lesson 13"),"the completion card is not numbered as a lesson");
 }
 // --- Teach batch (H-FH-2): lesson count/order, Lock-on mechanics,
 // Poison mechanics, card-lesson text pins, and the C2 gating sweep. ---
 {
  require(kTutorialLessonCount==21,"teach: 21 lessons");
  // Order and titles, driven through tutorialText directly.
  const char* titles[21]={"Walk","Pick up eggs","Aim","Lock-on","Throw","Hit the target","Dodge","Charge","Charge stacking","Guard","Revive","Cure poison","Poison and antidote","Team play","Read the boss","Eat before a fight","Strengthen your bowl","Cook a bowl","Soy sauces","The story runs on visits","Quick prompts"};
  const TutorialLesson order[21]={TutorialLesson::Move,TutorialLesson::Pickup,TutorialLesson::Aim,TutorialLesson::LockOn,TutorialLesson::Throw,TutorialLesson::HitTarget,TutorialLesson::Dodge,TutorialLesson::Charge,TutorialLesson::ChargeTogether,TutorialLesson::Guard,TutorialLesson::Revive,TutorialLesson::Cure,TutorialLesson::Poison,TutorialLesson::TeamPlay,TutorialLesson::BossReading,TutorialLesson::Hunger,TutorialLesson::Builder,TutorialLesson::Cooking,TutorialLesson::SoyCard,TutorialLesson::VisitClock,TutorialLesson::Qte};
  std::string all;
  for(int i=0;i<21;i++) {
   MovesTutorial t; t.lesson=order[i];
   const auto text=tutorialText(t);
   require(contains(text,(std::string("Lesson ")+std::to_string(i+1)+" of 21: "+titles[i]).c_str()),"teach: lesson order and title");
   all+=text+"\n";
  }
  MovesTutorial done; done.lesson=TutorialLesson::Done;
  all+=tutorialText(done);
  // Cards: the six new words-only lessons plus SoyCard and Done; the
  // live lessons (Move, LockOn, Poison, QTE) are not cards.
  for(auto l:{TutorialLesson::ChargeTogether,TutorialLesson::TeamPlay,TutorialLesson::BossReading,TutorialLesson::Hunger,TutorialLesson::Builder,TutorialLesson::Cooking,TutorialLesson::VisitClock,TutorialLesson::SoyCard,TutorialLesson::Done}) {
   MovesTutorial t; t.lesson=l; require(t.cardLesson(),"teach: the words-only lesson is a card");
  }
  for(auto l:{TutorialLesson::Move,TutorialLesson::LockOn,TutorialLesson::Poison,TutorialLesson::Qte}) {
   MovesTutorial t; t.lesson=l; require(!t.cardLesson(),"teach: the live lesson is not a card");
  }
  // Lock-on text: R3/L2 literals (HudText.readable has no Lock-on/Aim
  // tokens, so the design's literal fallback applies), durations, and
  // the touch note. No boss/venue/quest name in the lesson itself.
  {
   MovesTutorial t; t.lesson=TutorialLesson::LockOn;
   const auto text=tutorialText(t);
   require(contains(text,"R3") && contains(text,"L2"),"teach: the Lock-on lesson names R3 and L2 literally");
   require(contains(text,"3 seconds") && contains(text,"2 seconds"),"teach: the Lock-on lesson states the lock and cooldown durations");
   require(contains(text,"touch: tap Lock-on"),"teach: the Lock-on lesson names its touch button");
   require(!contains(text,"Golden Chicken") && !contains(text,"Kettle"),"teach: the Lock-on lesson names no boss");
  }
  // Charge-together card: touching, half a second, still, max three,
  // 1.5x, words-only.
  {
   MovesTutorial t; t.lesson=TutorialLesson::ChargeTogether;
   const auto text=tutorialText(t);
   require(contains(text,"stand touching") && contains(text,"half a second") && contains(text,"stand still"),"teach: the stack card states touching, timing, and stillness");
   require(contains(text,"three") && contains(text,"1.5"),"teach: the stack card states the three-max and the 1.5x");
   require(contains(text,"Press {Confirm}"),"teach: the solo stack card offers a second-player option");
  }
  // Co-op text (fix batch 2026-12-10, item 4): the stack card names
  // the seed window and the still rule exactly (the window runs from
  // the first charger, and being shoved never breaks a stack); Revive
  // and Cure state the range, the channel, and the result; the Team
  // Play card teaches share, setup, regroup, and Broth Flow.
  {
   // Stack card, both variants: seed window + shoved-does-not-break.
   {
    MovesTutorial t; t.lesson=TutorialLesson::ChargeTogether;
    const auto text=tutorialText(t,3u,false);
    require(contains(text,"first charger"),"coop: the stack card names the first-charger seed window");
    require(contains(text,"shoved"),"coop: the stack card says being shoved does not break the stack");
    require(contains(text,"three") && contains(text,"1.5"),"coop: the partner stack card keeps the three-max and the 1.5x");
   }
   {
    MovesTutorial t; t.lesson=TutorialLesson::ChargeTogether;
    const auto text=tutorialText(t);
    require(contains(text,"first charger") && contains(text,"shoved"),"coop: the solo stack card names the seed window and the shove rule");
   }
   // Revive: range, channel, result, cover, crew.
   {
    MovesTutorial t; t.lesson=TutorialLesson::Revive; t.partnerSlot=1;
    const auto text=tutorialText(t,3u,true);
    require(contains(text,"1.75") && contains(text,"1.5 seconds"),"coop: the Revive lesson states the 1.75 range and the 1.5 s channel");
    require(contains(text,"50 health"),"coop: the Revive lesson states the 50 HP result");
    require(contains(text,"half damage"),"coop: the Revive lesson states the revive cover");
    require(contains(text,"companion"),"coop: the Revive lesson names the crew revive with crew on");
   }
   {
    MovesTutorial t; t.lesson=TutorialLesson::Revive; t.partnerSlot=1;
    const auto text=tutorialText(t,1u,false);
    require(contains(text,"Second Wind") && contains(text,"3 seconds"),"coop: the Revive lesson names Second Wind for solo crew-off play");
   }
   // Cure: range, channel, crew, final-phase bound.
   {
    MovesTutorial t; t.lesson=TutorialLesson::Cure; t.partnerSlot=1;
    const auto text=tutorialText(t,3u,true);
    require(contains(text,"1.75") && contains(text,"1.5 seconds"),"coop: the Cure lesson states the 1.75 range and the 1.5 s channel");
    require(contains(text,"final phase"),"coop: the Cure lesson states the final-phase bound on teammate cure");
    require(contains(text,"companion"),"coop: the Cure lesson names the crew cure with crew on");
   }
   // Team Play card: share, setup, regroup, Broth Flow.
   {
    MovesTutorial t; t.lesson=TutorialLesson::TeamPlay;
    const auto text=tutorialText(t);
    require(contains(text,"Team play"),"coop: the Team Play card exists");
    require(contains(text,"Share a supply") && contains(text,"{Guard}") && contains(text,"{Confirm}") && contains(text,"1 egg"),"coop: the Team Play card teaches Share a Supply");
    require(contains(text,"Set up a partner") && contains(text,"25%") && contains(text,"1.5 seconds"),"coop: the Team Play card teaches the team opening");
    const auto party=tutorialText(t,3u);
    require(contains(party,"Set up a teammate") && contains(party,"the party throws faster"),"coop: with a party the Team Play card addresses teammates");
    require(!contains(text,"teammate") && !contains(text,"the party"),"coop: solo, the Team Play card never addresses a party");
    require(contains(text,"Regroup") && contains(text,"{Dodge}"),"coop: the Team Play card teaches Regroup");
    require(contains(text,"Broth Flow") && contains(text,"8 seconds"),"coop: the Team Play card teaches Broth Flow");
    require(t.cardLesson(),"coop: Team Play is a words-only card");
    require(tutorialButtonFor(t)==TutorialButton::Confirm,"coop: Team Play shows Confirm");
   }
  }
  // Poison text: 2-ticket cost, 6-carry cap, half-second tick,
  // contagion at 2 doses.
  {
   MovesTutorial t; t.lesson=TutorialLesson::Poison;
   const auto text=tutorialText(t);
   require(contains(text,"2 noodle tickets") && contains(text,"up to 6"),"teach: the Poison lesson states the antidote cost and carry cap");
   require(contains(text,"every half second") && contains(text,"2 doses"),"teach: the Poison lesson states the tick and contagion");
  }
  // Boss-reading card: 600/phase, 1800 total, 30 per hit, 60 hits;
  // telegraphs, floor shapes, phase/lock-break; the three generic
  // patterns with no boss name but the Golden Chicken (the numbers
  // paragraph names the opening fight by design; the sweep below
  // pins that it appears nowhere else).
  {
   MovesTutorial t; t.lesson=TutorialLesson::BossReading;
   const auto text=tutorialText(t);
   require(contains(text,"600 health") && contains(text,"1800 in all") && contains(text,"30") && contains(text,"60 full-charge hits"),"teach: the boss card states the 600/1800/30/60 numbers");
   require(contains(text,"wind-up") && contains(text,"marked shape") && contains(text,"every lock breaks"),"teach: the boss card states telegraphs, floor shapes, and the lock-break");
   require(contains(text,"vent it") && contains(text,"do not stand in the line") && contains(text,"breaks on the third"),"teach: the boss card states the three generic patterns");
   require(!contains(text,"Kettle") && !contains(text,"Canal"),"teach: the boss card names no Kettle and no venue");
  }
  // Hunger card: the four tier rows match tierOf/fightStartFor.
  {
   MovesTutorial t; t.lesson=TutorialLesson::Hunger;
   const auto text=tutorialText(t);
   require(contains(text,"Starving (under 20 fullness): 90% health, 9 eggs") && contains(text,"Peckish (20 to 59): full health, 12 eggs"),"teach: the hunger card states the Starving and Peckish rows");
   require(contains(text,"Satisfied (60 to 89): full health, 14 eggs") && contains(text,"Full (90 and up): full health, 16 eggs"),"teach: the hunger card states the Satisfied and Full rows");
   require(fightStartFor(tierOf(0)).health==90 && fightStartFor(tierOf(0)).eggs==9,"teach: the Starving row matches fightStartFor");
   require(fightStartFor(tierOf(40)).health==100 && fightStartFor(tierOf(40)).eggs==12,"teach: the Peckish row matches fightStartFor");
   require(fightStartFor(tierOf(60)).eggs==14 && fightStartFor(tierOf(90)).eggs==16,"teach: the Satisfied and Full rows match fightStartFor");
   require(contains(text,"You start Peckish") && contains(text,"cannot eat once you are Full"),"teach: the hunger card states the Peckish start and the too-full bound");
   // The card used to say food "slowly drains while you fight"; nothing
   // ticks fullness down over time. Each boss fight's end (win or wipe,
   // the opening excluded) takes kHungerPerEncounter, so the card states
   // that number and what it means from the starting fullness.
   require(contains(text,("Each boss fight after the opening, won or lost, uses "+std::to_string(kHungerPerEncounter)+" fullness").c_str()),"teach: the hunger card states the per-fight cost");
   require(contains(text,("from your starting "+std::to_string(kStartFullness)+", two fights leave you Starving").c_str()),"teach: the hunger card states two fights from the start reach Starving");
   require(tierOf(kStartFullness-kHungerPerEncounter)!=HungerTier::Starving && tierOf(kStartFullness-2*kHungerPerEncounter)==HungerTier::Starving,"teach: two fights from the start is exactly when Starving begins");
   require(!contains(text,"slowly drains") && !contains(text,"during one"),"teach: the hunger card no longer claims fullness drains during a fight");
   { Restaurant r; r.diners[0].fullness=kStartFullness; r.encounterEnded(1u); require(r.diners[0].fullness==kStartFullness-kHungerPerEncounter,"teach: one encounter costs kHungerPerEncounter"); }
  }
  // Builder card: the Bowl Builder, four sections, seven attributes.
  {
   MovesTutorial t; t.lesson=TutorialLesson::Builder;
   const auto text=tutorialText(t);
   require(contains(text,"Bowl Builder") && contains(text,"Bowl, Ingredients, Techniques, and Attributes"),"teach: the Builder card names the Builder and its four sections");
   require(contains(text,"Vitality (more health)") && contains(text,"Strength (harder eggs)") && contains(text,"Culinary Mastery (stronger synergies)"),"teach: the Builder card names the attributes with effects");
  }
  // Cook card: heat band, hold-to-heat, scorch, 25 XP milestone,
  // no-ticket/no-ingredient cost. (Design note: the exact lesson text
  // says "keep it in the band" without the 80-95 numbers; the band
  // itself is pinned against kCookingHeatBandMin/Max below.)
  {
   MovesTutorial t; t.lesson=TutorialLesson::Cooking;
   const auto text=tutorialText(t);
   require(contains(text,"hold {Confirm} to heat") && contains(text,"in the band") && contains(text,"scorch"),"teach: the Cook card states hold-to-heat, the band, and scorch");
   require(kCookingHeatBandMin==80 && kCookingHeatBandMax==95,"teach: the heat band is 80-95");
   require(contains(text,"25 experience") && contains(text,"no tickets and no ingredients"),"teach: the Cook card states the 25 XP milestone and the zero cost");
  }
  // Soy card: no counter reference, no cook promise; exclusion,
  // buy-vs-earn, three example effects matching kSoy.
  {
   MovesTutorial t; t.lesson=TutorialLesson::SoyCard;
   const auto text=tutorialText(t);
   require(!contains(text,"counter") && !contains(text,"cook explains"),"teach: the reworded soy lesson drops the counter reference and the cook promise");
   require(contains(text,"not part of this first fight") && contains(text,"buy sauces with noodle tickets") && contains(text,"earn rarer ones from quests"),"teach: the soy lesson states the exclusion and the buy-vs-earn split");
   require(contains(text,"Light makes you walk faster") && contains(text,"Aged makes your eggs hit harder") && contains(text,"Antivenom keeps poison to one dose"),"teach: the soy lesson states the three example effects");
   require(std::string(kSoy[static_cast<std::size_t>(Soy::Light)].effect).find("faster walking")!=std::string::npos,"teach: the Light effect matches kSoy");
   require(std::string(kSoy[static_cast<std::size_t>(Soy::Aged)].effect).find("25% more damage")!=std::string::npos,"teach: the Aged effect matches kSoy");
   require(std::string(kSoy[static_cast<std::size_t>(Soy::Antivenom)].effect).find("one dose")!=std::string::npos,"teach: the Antivenom effect matches kSoy");
  }
  // Visit-clock card: visits-not-clock, counter-visit advance,
  // per-place advance, waiting does not advance; no venue/quest/boss.
  {
   MovesTutorial t; t.lesson=TutorialLesson::VisitClock;
   const auto text=tutorialText(t);
   require(contains(text,"run on visits, not on the clock") && contains(text,"come back to the counter"),"teach: the visit card states visits-not-clock and counter-visit advance");
   require(contains(text,"return to their places") && contains(text,"Waiting does not move it"),"teach: the visit card states per-place advance and that waiting does not advance it");
   require(!contains(text,"Kuru Kuru") && !contains(text,"Canal") && !contains(text,"Golden Chicken"),"teach: the visit card names no venue or boss");
  }
  // Offer line: no time claim, only Dodge/Confirm.
  require(!contains(tutorialOfferLine(),"a minute"),"teach: the offer line drops the time claim");
  require(contains(tutorialOfferLine(),"{Dodge}") && contains(tutorialOfferLine(),"{Confirm}"),"teach: the offer line names only Dodge/Confirm");
  // Gating sweep: no quest title, no boss name but the Golden Chicken
  // (Lesson 14's numbers paragraph names the opening fight, and the
  // Done card's campaign sentence is the D7-3 carve-out), and no venue
  // label from the quest records appears anywhere in the tutorial.
  {
   for(int q=0;q<kQuestCount;q++) require(!contains(all,kQuestRecords[static_cast<std::size_t>(q)].title),"teach sweep: no quest title appears in the tutorial");
   for(int b=0;b<kBossCount;b++) {
    const auto* def=bossDef(static_cast<BossId>(b));
    if(def==nullptr || def->displayName==nullptr) continue;
    if(std::string(def->displayName).find("Golden Chicken")!=std::string::npos) continue; // the opening fight, named by Lesson 14 and the Done card
    require(!contains(all,def->displayName),"teach sweep: no other boss name appears in the tutorial");
   }
   int golden=0; for(std::size_t at=0;(at=all.find("Golden Chicken",at))!=std::string::npos;at+=1) golden++;
   require(golden==2,"teach sweep: Golden Chicken appears exactly twice (Lesson 14 numbers, Done card)");
   for(int q=0;q<kQuestCount;q++) {
    const auto& rec=kQuestRecords[static_cast<std::size_t>(q)];
    const auto* tgt=&rec.defaultTarget;
    if(tgt->kind!=TargetKind::Venue || tgt->key==nullptr) continue;
    std::string label; bool hp=false; float x=0,z=0;
    if(!resolveVenueLabel(static_cast<AreaId>(tgt->ref),tgt->key,label,hp,x,z)) continue;
    require(!contains(all,label.c_str()),"teach sweep: no venue label appears in the tutorial");
   }
  }
  // Lock-on mechanics, direct fixture: lock, auto-clear, cooldown,
  // damage break, exit clears the target.
  {
   Arena arena(false); MovesTutorial t; t.begin(1,arena);
   t.lesson=TutorialLesson::LockOn; t.enterLesson(arena,1);
   require(arena.fightTargetValid,"lock-on: the lesson publishes the fight target on entry");
   { auto in=idle(); in[0].lockToggle=true; t.step(in,1,arena); }
   acknowledge(t,arena,1);
   require(t.lesson==TutorialLesson::Throw,"lock-on: R3 completes the lesson");
   require(!arena.fightTargetValid,"lock-on: leaving clears the fight target");
   // The timers run at the arena level on a fresh lock: publish, lock, idle.
   Arena a4(false); a4.fightTargetValid=true; a4.fightTargetX=0; a4.fightTargetZ=-2; a4.setPresence(1);
   { auto in=idle(); in[0].lockToggle=true; a4.step(in); }
   require(a4.players[0].lockedOn,"lock-on: R3 locks at the arena level");
   { const auto& p=a4.players[0]; const float dx=0-p.x,dz=-2-p.z,dl=std::sqrt(dx*dx+dz*dz); require(dl>0.05f && (p.facingX*dx+p.facingZ*dz)/dl>0.99f,"lock-on: the lock snaps facing toward the target"); }
   for(int i=0;i<179;i++) a4.step(idle());
   require(a4.players[0].lockedOn,"lock-on: the lock holds before 180 ticks");
   a4.step(idle());
   require(!a4.players[0].lockedOn && a4.players[0].lockCooldownTicks>0,"lock-on: the lock auto-clears after 180 ticks and starts the cooldown");
   { auto in=idle(); in[0].lockToggle=true; a4.step(in); }
   require(!a4.players[0].lockedOn,"lock-on: a toggle inside the 120-tick cooldown does not re-lock");
   for(int i=0;i<120;i++) a4.step(idle());
   { auto in=idle(); in[0].lockToggle=true; a4.step(in); }
   require(a4.players[0].lockedOn,"lock-on: a toggle after the cooldown re-locks");
   a4.players[0].health=50; // below lockPrevHealth: damage breaks the lock
   a4.step(idle());
   require(!a4.players[0].lockedOn,"lock-on: damage breaks the lock");
   { auto in=idle(); in[0].lockToggle=true; a4.step(in); }
   require(!a4.players[0].lockedOn,"lock-on: the damage break restarts the cooldown");
   // Dodge breaks the lock at the arena level (the tutorial step
   // would skip the lesson instead, so this is arena-only).
   for(int i=0;i<120;i++) a4.step(idle());
   { auto in=idle(); in[0].lockToggle=true; a4.step(in); }
   require(a4.players[0].lockedOn,"lock-on: re-locked for the dodge check");
   { auto in=idle(); in[0].dodge=true; a4.step(in); }
   require(!a4.players[0].lockedOn,"lock-on: starting a dodge breaks the lock");
  }
  // Poison mechanics, direct fixture: entry poisons, Guard alone and
  // Interact alone do nothing, a pre-held combo does nothing, a fresh
  // Guard+Interact edge cures; the poison tick drains 1 HP per dose
  // every 30 ticks while the lesson runs.
  {
   Arena arena(false); MovesTutorial t; t.begin(1,arena);
   t.lesson=TutorialLesson::Poison; t.enterLesson(arena,1);
   require(arena.players[0].poisonDoses==1 && arena.players[0].poisonTicks==0,"poison: entry poisons the player");
   { auto in=idle(); in[0].guard=true; t.step(in,1,arena); }
   require(t.lesson==TutorialLesson::Poison,"poison: Guard alone does not cure");
   { auto in=idle(); in[0].interact=true; t.step(in,1,arena); }
   require(t.lesson==TutorialLesson::Poison,"poison: Interact alone does not cure");
   t.step(idle(),1,arena); // release
   { auto in=idle(); in[0].guard=true; in[0].interact=true; t.step(in,1,arena); }
   acknowledge(t,arena,1);
   require(t.lesson==TutorialLesson::TeamPlay,"poison: a fresh Guard+Interact edge cures and completes");
   require(arena.players[0].poisonDoses==0,"poison: the edge clears the doses");
   // A combo held from before entry never fires (release required).
   Arena a2(false); MovesTutorial u; u.begin(1,a2);
   u.lesson=TutorialLesson::Poison; u.enterLesson(a2,1);
   { auto in=idle(); in[0].guard=true; in[0].interact=true; u.step(in,1,a2); }
   require(u.lesson==TutorialLesson::Poison && a2.players[0].poisonDoses==1,"poison: a pre-held combo does not cure");
   // The tick: 30 idle steps drain exactly 1 HP at 1 dose.
   Arena a3(false); MovesTutorial v; v.begin(1,a3);
   v.lesson=TutorialLesson::Poison; v.enterLesson(a3,1);
   for(int i=0;i<30;i++) v.step(idle(),1,a3);
   require(a3.players[0].health==99 && v.lesson==TutorialLesson::Poison,"poison: 1 HP per dose every 30 ticks while the lesson runs");
  }
 }
 // --- Tutorial rework (Boss 2026-11-24): thrown eggs render, every
 // taught button has a large animated visual, and each lesson names
 // its live environment. ---
 {
  // Thrown eggs: the shared draw derivation lists exactly the active
  // eggs, in flight, so every scene drawing through it shows them.
  {
   Arena arena(false); MovesTutorial t; t.begin(1,arena);
   t.lesson=TutorialLesson::Throw; t.enterLesson(arena,1);
   std::array<ThrownEggDraw,128> draws{};
   require(thrownEggDraws(arena,draws)==0,"rework: no eggs in flight before the throw");
   { auto in=idle(); in[0].aimX=0; in[0].aimZ=-1; in[0].fire=true; t.step(in,1,arena); }
   require(t.awaitingConfirm && t.lesson==TutorialLesson::Throw,"rework: the throw waits for acknowledgement");
   const int n=thrownEggDraws(arena,draws);
   require(n==1,"rework: the thrown egg is in the draw list");
   require(draws[0].y>0.15f && draws[0].y<3.f && std::isfinite(draws[0].x) && std::isfinite(draws[0].z),"rework: the drawn egg is in flight above the floor");
   for(int i=0;i<180;i++) { t.step(idle(),1,arena); if(t.awaitingConfirm) acknowledge(t,arena,1); }
   acknowledge(t,arena,1);
   require(thrownEggDraws(arena,draws)==0,"rework: a spent egg leaves the draw list");
  }
  // Button visuals: every lesson maps to a button; every button
  // builds a large glyph; the press animation moves geometry; the
  // shapes are pairwise distinct (shape and position, never colour).
  {
   auto signature=[](const Model& m) {
    std::string sig=std::to_string(m.parts.size());
    for(const auto& p:m.parts) { const auto b=meshBounds(p.mesh); sig+="|"+std::to_string(static_cast<int>(std::lround((b.minX+b.maxX)*50.f)))+","+std::to_string(static_cast<int>(std::lround((b.minY+b.maxY)*50.f)))+","+std::to_string(static_cast<int>(std::lround((b.minZ+b.maxZ)*50.f))); }
    return sig;
   };
   const TutorialButton buttons[10]={TutorialButton::LeftStick,TutorialButton::RightStick,TutorialButton::Collect,TutorialButton::LockOn,TutorialButton::Throw,TutorialButton::Dodge,TutorialButton::Charge,TutorialButton::Guard,TutorialButton::Confirm,TutorialButton::GuardConfirm};
   std::string sigs[10];
   for(int i=0;i<10;i++) {
    const auto m=buildTutorialButtonModel(buttons[i],0,0,3.05f,-3.2f);
    require(m.parts.size()>=10,"rework: the button glyph has a plate, brackets, and a shape");
    float minX=1e9f,maxX=-1e9f,minY=1e9f,maxY=-1e9f;
    for(const auto& p:m.parts) { const auto b=meshBounds(p.mesh); minX=std::min(minX,b.minX); maxX=std::max(maxX,b.maxX); minY=std::min(minY,b.minY); maxY=std::max(maxY,b.maxY); }
    require(maxX-minX>=1.6f && maxY-minY>=1.6f,"rework: the button glyph is large (at least 1.6 world units)");
    const auto m2=buildTutorialButtonModel(buttons[i],30,0,3.05f,-3.2f);
    require(m2.parts.size()==m.parts.size(),"rework: the animation never changes the part count");
    require(signature(m)!=signature(m2),"rework: the button glyph animates between press phases");
    sigs[i]=signature(m);
   }
   for(int i=0;i<10;i++) for(int j=i+1;j<10;j++) require(sigs[i]!=sigs[j],"rework: every button shape is distinct");
   const TutorialLesson order[21]={TutorialLesson::Move,TutorialLesson::Pickup,TutorialLesson::Aim,TutorialLesson::LockOn,TutorialLesson::Throw,TutorialLesson::HitTarget,TutorialLesson::Dodge,TutorialLesson::Charge,TutorialLesson::ChargeTogether,TutorialLesson::Guard,TutorialLesson::Revive,TutorialLesson::Cure,TutorialLesson::Poison,TutorialLesson::TeamPlay,TutorialLesson::BossReading,TutorialLesson::Hunger,TutorialLesson::Builder,TutorialLesson::Cooking,TutorialLesson::SoyCard,TutorialLesson::VisitClock,TutorialLesson::Qte};
   for(int i=0;i<21;i++) { MovesTutorial t; t.lesson=order[i]; require(tutorialButtonFor(t)!=TutorialButton::None,"rework: every lesson has a button visual"); }
   MovesTutorial done; done.lesson=TutorialLesson::Done;
   require(tutorialButtonFor(done)==TutorialButton::Confirm,"rework: the completion card shows Confirm");
   require(tutorialButtonPress(0)==0.f && tutorialButtonPress(30)==1.f && tutorialButtonPress(60)==0.f,"rework: the press cycle is a 60-tick triangle wave");
  }
  // Environment: each lesson names what is actually in the practice
  // scene (market hall, stalls, piles, pads, target, partner).
  {
   const char* env[21]={"market hall practice space","stack of eggs by your colored pad","practice target stands ahead","bar sits above it","cross the practice space","bar above it empties","open floor","practice target ahead","Press {Confirm}","target ahead does not attack","down on the floor","A connected player is poisoned","practice only","use in fights and districts","No boss is here","no food in this practice space","Builder is not in this practice space","no pot in this practice space","No soy case stands in this practice space","still in the practice space","big button picture above the practice target"};
   const TutorialLesson order[21]={TutorialLesson::Move,TutorialLesson::Pickup,TutorialLesson::Aim,TutorialLesson::LockOn,TutorialLesson::Throw,TutorialLesson::HitTarget,TutorialLesson::Dodge,TutorialLesson::Charge,TutorialLesson::ChargeTogether,TutorialLesson::Guard,TutorialLesson::Revive,TutorialLesson::Cure,TutorialLesson::Poison,TutorialLesson::TeamPlay,TutorialLesson::BossReading,TutorialLesson::Hunger,TutorialLesson::Builder,TutorialLesson::Cooking,TutorialLesson::SoyCard,TutorialLesson::VisitClock,TutorialLesson::Qte};
   for(int i=0;i<21;i++) { MovesTutorial t; t.lesson=order[i]; t.partnerSlot=1; require(contains(tutorialText(t),env[i]),"rework: the lesson names its live environment"); }
   MovesTutorial move; move.lesson=TutorialLesson::Move;
   require(contains(tutorialText(move),"stalls line the back wall") && contains(tutorialText(move),"egg piles sit by the colored pads"),"rework: the first lesson describes the whole practice scene");
   for(int i=0;i<21;i++) { MovesTutorial t; t.lesson=order[i]; require(!contains(tutorialText(t),"{Dodge}: skip"),"rework: no lesson offers Dodge as the skip"); }
  }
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

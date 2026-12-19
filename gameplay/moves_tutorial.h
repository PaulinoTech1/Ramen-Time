#pragma once
#include <array>
#include <bit>
#include <cmath>
#include <string>
#include "arena.h"
#include "players.h"
#include "qte.h"
#include "cinematic.h"
#include "mesh.h"
namespace ramen {
// Feel Alive Batch E: the focused playable moves tutorial. Transient,
// never saved: it runs once per fresh campaign, offered on the arrival
// pages until the opening fight starts (H-FH-1 re-offer; see
// Session::tutorialOfferDue), using session.arena as a non-combat
// practice arena. The QTE lesson states only code-verified consequences
// (R6.6.3): practice misses cost nothing, the opening prompt costs
// 20, and a missed phase prompt can defeat a hurt player. Any present
// player's success advances a lesson (the opening-dialogue
// convention). Lessons use the REAL arena and the REAL QTE: the
// predicates watch arena events, counters, and positions, never
// scripted flags. The arena is discarded when the opening hands off
// to the real fight, so nothing here can leak into the campaign:
// mastery never drains (the tutorial steps the arena directly, never
// through the fight path), hunger never ticks, and no record changes.
// Voice: C4 is still unanswered, so the tutorial is text only; it
// assumes no voice approach. The Android touch controls use the same
// Arena inputs as controller bindings. Lessons still offer a skip.
// Pickup follows Move (play-test 2026-11-16): the player refills at the
// pile before any throwing lesson, so eggs are never a mystery.
enum class TutorialLesson { Move, Pickup, Aim, LockOn, Throw, HitTarget, Dodge, Charge, ChargeTogether, Guard, Revive, Cure, Poison, TeamPlay, BossReading, Hunger, Builder, Cooking, SoyCard, VisitClock, Qte, Done };
inline constexpr int kTutorialLessonCount=21; // Done is the completion card, not a lesson
// Tutorial rework + Finished-Product Refinement:
// - Dodge (Circle), Throw (R1), and Confirm (X) NEVER accidentally skip a live lesson.
// - A live lesson is skipped ONLY by a deliberate fresh dual-shoulder hold of
//   Guard (L1) + Explore/Aim (L2) (`guard && aimHold`) for kTutorialSkipHoldTicks (1.5s at 60 Hz).
// - Card lessons advance on a fresh Confirm (`interact`) edge only (never `fire` / R1 throw).
// - Every completed lesson records `lastCompletedLesson` and `lastActorSlot` so both the HUD
//   and TTS explicitly credit the exact character (June, Theo, Wren, ...) who performed the step.
inline constexpr int kTutorialSkipHoldTicks=90;
inline constexpr int kOpeningPracticeExitTicks=30;
inline constexpr std::array kOpeningPracticeLessons{
 TutorialLesson::Move,TutorialLesson::Pickup,TutorialLesson::LockOn,TutorialLesson::HitTarget,
 TutorialLesson::ChargeTogether,TutorialLesson::Revive,TutorialLesson::Cure,
 TutorialLesson::Poison,TutorialLesson::Qte,TutorialLesson::Done
};
struct MovesTutorial {
 bool active{};
 bool decided{}; // the offer was answered by accepting; prevents a re-offer after completion
 TutorialLesson lesson{TutorialLesson::Move};
 // The offer watch: a dodge held from before the offer must not
 // accept it, so the held state starts all-true (release required).
 std::array<bool,12> offerDodgeHeld{{true,true,true,true,true,true,true,true,true,true,true,true}};
 std::array<bool,12> dodgeHeld{},confirmHeld{},interactHeld{},skipComboHeld{};
 int skipHoldTicks{}; // consecutive ticks of a fresh Guard+Explore (L1+L2) hold toward a deliberate skip
 bool skipFresh{}; // a fresh L1+L2 edge was seen this lesson; a carried hold never chain-skips
 int lastCompletedLesson{-1}; // TutorialLesson ordinal just completed, or -1
 int lastActorSlot{-1}; // 0..11 player slot who completed lastCompletedLesson, or -1
 int lastStepCreditTicks{0}; // HUD attribution banner timer
 bool lastAdvanceWasSkip{false};
 std::array<float,12> moveWalked{},movePrevX{},movePrevZ{}; // Move lesson: distance walked on non-dodging ticks; dodge displacement never completes it
 std::array<float,12> spawnX{},spawnZ{};
 std::array<bool,12> antidoteHeld{}; // Poison lesson: Guard+Interact edge tracker (Session::useAntidote shape); practice-only, never touches meal.diners
 int lessonTicks{};
 int guardTicks{}; // consecutive ticks any present player held Guard
 bool chargeReadySeen{}; // the charge lesson reached full charge; the release throw completes it
 bool chargeStuckSeen{}; // a held Charge is being ignored: the arena chargeBlocked latch is set (a dodge while the button was held) and the hold never clears it until released. The lesson text names the release-and-hold-again recovery (DEV-131/DEV-138 batch, hardware Test 04: one R2 hold did not advance Charge).
 bool antidoteStuckSeen{}; // a held Guard+Confirm is being ignored: the pair was already held when the Poison lesson began, so requireRelease's edge tracker suppresses it until released. The lesson text names the release-and-press-again recovery (same batch: the antidote action was skipped after Revive/Cure, which are completed by holding Confirm).
 int partnerSlot{-1}; // the training-partner slot (lowest non-present slot), or -1 when the party is full
 unsigned practicePresence{}, reservedPresence{}, completedPartners{};
 int practiceBot{-1};
 int completedActor{-1};
 bool awaitingConfirm{}, roosterAfterPractice{};
 int collectPressTick{-1},collectPressPlayer{-1},collectPressInventory{};
 QteSequence qte{};
 bool qteStarted{},qteRan{},qteSucceeded{};
 void requireRelease() { dodgeHeld.fill(true); confirmHeld.fill(true); antidoteHeld.fill(true); interactHeld.fill(true); skipComboHeld.fill(true); skipHoldTicks=0; skipFresh=false; }
 static const char* lessonShortTitle(TutorialLesson l) {
  switch(l) {
   case TutorialLesson::Move:           return "Walk";
   case TutorialLesson::Pickup:         return "Pick up eggs";
   case TutorialLesson::Aim:            return "Aim";
   case TutorialLesson::LockOn:         return "Lock-on";
   case TutorialLesson::Throw:          return "Throw";
   case TutorialLesson::HitTarget:      return "Hit the target";
   case TutorialLesson::Dodge:          return "Dodge";
   case TutorialLesson::Charge:         return "Charge";
   case TutorialLesson::ChargeTogether: return "Charge stacking";
   case TutorialLesson::Guard:          return "Guard";
   case TutorialLesson::Revive:         return "Revive";
   case TutorialLesson::Cure:           return "Cure poison";
   case TutorialLesson::Poison:         return "Poison and antidote";
   case TutorialLesson::TeamPlay:        return "Team play";
   case TutorialLesson::BossReading:    return "Read the boss";
   case TutorialLesson::Hunger:         return "Eat before a fight";
   case TutorialLesson::Builder:        return "Strengthen your bowl";
   case TutorialLesson::Cooking:        return "Cook a bowl";
   case TutorialLesson::SoyCard:        return "Soy sauces";
   case TutorialLesson::VisitClock:     return "The story runs on visits";
   case TutorialLesson::Qte:            return "Quick prompts";
   case TutorialLesson::Done:           return "Moves practice";
  }
  return "Lesson";
 }
 int lessonNumber(TutorialLesson target) const {
  if(roosterAfterPractice) {
   const auto it=std::find(kOpeningPracticeLessons.begin(),kOpeningPracticeLessons.end(),target);
   if(it!=kOpeningPracticeLessons.end()) return static_cast<int>(it-kOpeningPracticeLessons.begin())+1;
  }
  return static_cast<int>(target)+1;
 }
 std::string stepAttributionLine() const {
  if(lastCompletedLesson<0 || lastCompletedLesson>=kTutorialLessonCount || lastActorSlot<0 || lastActorSlot>=12) return "";
  const unsigned slot=static_cast<unsigned>(lastActorSlot);
  const auto completed=static_cast<TutorialLesson>(lastCompletedLesson);
  const int num=lessonNumber(completed);
  if(lastAdvanceWasSkip) {
   return std::string(playerName(slot))+" (P"+std::to_string(slot+1)+") skipped Lesson "+std::to_string(num)+": "+lessonShortTitle(completed)+".";
  }
  return std::string(playerName(slot))+" (P"+std::to_string(slot+1)+") completed Lesson "+std::to_string(num)+": "+lessonShortTitle(completed)+"!";
 }
 // The offer watch. Returns true on a fresh Dodge edge. Never
 // consumes Confirm: the press falls through to the opening.
 bool offerStep(const std::array<Input,12>& in,unsigned presence) {
  bool accept=false;
  for(unsigned i=0;i<12;i++) {
   const bool present=(presence&(1u<<i))!=0 && in[i].connected;
   if(!present) { offerDodgeHeld[i]=true; continue; } // a joiner holding Dodge must release first
   const bool down=!in[i].cancel && in[i].dodge;
   accept=accept||(down && !offerDodgeHeld[i]); offerDodgeHeld[i]=down;
  }
  return accept;
 }
 void begin(unsigned presence,Arena& arena,bool movingTarget=true) {
  active=true; decided=true; lesson=TutorialLesson::Move; lessonTicks=0;
  arena=Arena(false); // the practice arena: target at (0,-2), pads, no boss
  arena.targetMoves=movingTarget;
  arena.resetTargetStats();
  arena.setPresence(presence&4095u);
  arena.allowRevive=true; // the regional-encounter mechanism; the revive/cure block runs here
  arena.targetHealth=100;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { arena.players[i].inventory=4; spawnX[i]=arena.players[i].x; spawnZ[i]=arena.players[i].z; movePrevX[i]=arena.players[i].x; movePrevZ[i]=arena.players[i].z; moveWalked[i]=0; }
  practicePresence=reservedPresence=presence&4095u; completedPartners=0;
  awaitingConfirm=false; completedActor=-1; roosterAfterPractice=false; practiceBot=-1;
  partnerSlot=-1; guardTicks=0; chargeReadySeen=false; chargeStuckSeen=false; antidoteStuckSeen=false; collectPressTick=-1; collectPressPlayer=-1;
  lastCompletedLesson=-1; lastActorSlot=-1; lastStepCreditTicks=0; lastAdvanceWasSkip=false;
  qte.reset(); qteStarted=false; qteRan=false; qteSucceeded=false;
  requireRelease();
 }
 void finish(Arena& arena) {
  clearPartner(arena); clearBot(arena); arena.stackEnabled=false; qte.reset();
  arena.targetMoves=false;
  arena.resetTargetStats();
  active=false; decided=true; lesson=TutorialLesson::Done;
 }
 bool present(unsigned i,unsigned presence) const { return i<12 && (presence&(1u<<i))!=0; }
 // Take turns using actual player slots. Keep a helper standing and place
 // the target within reach even when the party was spread out.
 void setupPartner(Arena& arena,unsigned presence) {
  clearPartner(arena);
  const unsigned remaining=presence&~completedPartners;
  if(remaining==0) return;
  const unsigned helper=std::popcount(presence)==1?std::countr_zero(presence):
   std::countr_zero(presence&~(1u<<std::countr_zero(remaining)));
  partnerSlot=std::popcount(presence)==1?addBot(arena,presence):std::countr_zero(remaining);
  if(partnerSlot<0) return;
  auto& p=arena.players[static_cast<unsigned>(partnerSlot)];
  const auto& h=arena.players[helper];
  arena.cancelActions(partnerSlot);
  p.x=std::clamp(h.x+.5f,-7.f,7.f); p.z=h.z;
  p.health=lesson==TutorialLesson::Revive?0:100;
  p.poisonDoses=lesson==TutorialLesson::Cure?1:0;
  p.poisonTicks=0;
  arena.poisonAgeTicks[static_cast<unsigned>(partnerSlot)]=0;
 }
 void clearPartner(Arena& arena) {
  if(partnerSlot<0) return;
  if(partnerSlot<0) return;
  auto& p=arena.players[static_cast<unsigned>(partnerSlot)];
  if(p.health==0) p.health=100;
  p.poisonDoses=0; p.poisonTicks=0;
  partnerSlot=-1;
 }
 int addBot(Arena& arena,unsigned presence) {
  const unsigned freeSlots=(~reservedPresence)&4095u;
  if(freeSlots==0) return -1;
  practiceBot=std::countr_zero(freeSlots);
  auto& bot=arena.players[static_cast<unsigned>(practiceBot)];
  bot=Player{};
  bot.present=true;
  bot.connected=true;
  const auto& human=arena.players[std::countr_zero(presence)];
  bot.x=std::clamp(human.x+.5f,-7.f,7.f); bot.z=human.z;
  bot.inventory=4;
  return practiceBot;
 }
 void clearBot(Arena& arena) {
  if(practiceBot<0) return;
  arena.cancelActions(practiceBot);
  auto& bot=arena.players[static_cast<unsigned>(practiceBot)];
  bot=Player{};
  bot.present=false;
  bot.x=Arena::pad(practiceBot); bot.z=Arena::padZ(practiceBot);
  practiceBot=-1;
 }
 void markComplete(int actor) {
  completedActor=actor;
  awaitingConfirm=true;
 }
 bool cardLesson() const {
  if(lesson==TutorialLesson::ChargeTogether) return practicePresence==0;
  if(lesson==TutorialLesson::Revive || lesson==TutorialLesson::Cure) return partnerSlot<0;
  return lesson==TutorialLesson::SoyCard || lesson==TutorialLesson::Done ||
   lesson==TutorialLesson::TeamPlay || lesson==TutorialLesson::BossReading ||
   lesson==TutorialLesson::Hunger || lesson==TutorialLesson::Builder ||
   lesson==TutorialLesson::Cooking || lesson==TutorialLesson::VisitClock;
 }
 void enterLesson(Arena& arena,unsigned presence) {
  practicePresence=presence; completedPartners=0;
  awaitingConfirm=false; completedActor=-1;
  arena.stackEnabled=lesson==TutorialLesson::ChargeTogether && presence!=0;
  if(arena.stackEnabled && std::popcount(presence)==1) addBot(arena,presence);
  lessonTicks=0; guardTicks=0; chargeReadySeen=false; chargeStuckSeen=false; antidoteStuckSeen=false; collectPressTick=-1; collectPressPlayer=-1;
  requireRelease();
  arena.targetHealth=100; // the target is endlessly re-hittable; every lesson starts fresh
  for(unsigned i=0;i<12;i++) if(present(i,presence)) {
   auto& p=arena.players[i];
   if(lesson==TutorialLesson::Pickup) { p.inventory=0; p.pickupCooldown=1.f; } // empty hands send the player to the pile; time to press Collect first
   else if(p.inventory<4) p.inventory=4; // every lesson starts with ammo
  }
  if(lesson==TutorialLesson::Revive || lesson==TutorialLesson::Cure) setupPartner(arena,presence);
  // Teach batch (H-FH-2): the Lock-on lesson publishes the practice
  // target as the fight target on entry only (the practice arena is
  // non-combat, so R3 does nothing there otherwise); advance() clears
  // it on leaving the lesson. The Poison lesson poisons every present
  // player in the practice arena only; the step predicate clears
  // practice doses itself and never calls Session::useAntidote() or
  // touches meal.diners.
  if(lesson==TutorialLesson::LockOn) { arena.fightTargetValid=true; arena.fightTargetX=0; arena.fightTargetZ=-2; }
  if(lesson==TutorialLesson::Poison) for(unsigned i=0;i<12;i++) if(present(i,presence)) { arena.players[i].poisonDoses=1; arena.players[i].poisonTicks=0; }
  if(lesson==TutorialLesson::Qte) { qte.reset(); qteStarted=false; }
 }
 void advance(Arena& arena,unsigned presence,int actorSlot=-1,bool wasSkip=false) {
  if(lesson!=TutorialLesson::Done) {
   int resolvedActor=actorSlot;
   if(resolvedActor<0 || resolvedActor>=12) {
    for(unsigned i=0;i<12;i++) if(present(i,presence)) { resolvedActor=static_cast<int>(i); break; }
   }
   lastCompletedLesson=static_cast<int>(lesson);
   lastActorSlot=resolvedActor;
   lastStepCreditTicks=210;
   lastAdvanceWasSkip=wasSkip;
  }
  const bool leavingPartner=lesson==TutorialLesson::Revive || lesson==TutorialLesson::Cure;
  if(leavingPartner) clearPartner(arena);
  clearBot(arena);
  if(lesson==TutorialLesson::Poison) for(auto& player:arena.players) { player.poisonDoses=0; player.poisonTicks=0; }
  if(lesson==TutorialLesson::LockOn) arena.endFightTarget(); // the practice target publishes only for the Lock-on lesson; later lessons have no phantom target
  if(lesson==TutorialLesson::HitTarget) arena.targetHealth=100; // the target is endlessly re-hittable
  if(lesson==TutorialLesson::Done) { finish(arena); return; }
  if(roosterAfterPractice) {
   const auto current=std::find(kOpeningPracticeLessons.begin(),kOpeningPracticeLessons.end(),lesson);
   lesson=(current==kOpeningPracticeLessons.end())?TutorialLesson::Done:*std::next(current);
  } else lesson=static_cast<TutorialLesson>(static_cast<int>(lesson)+1);
  enterLesson(arena,presence);
 }
 void step(const std::array<Input,12>& in,unsigned presence,Arena& arena) {
  if(!active) return;
  presence&=4095u;
  if(lastStepCreditTicks>0) --lastStepCreditTicks;
  for(unsigned i=0;i<12;i++) if(!in[i].connected) presence&=~(1u<<i);
  if(practicePresence!=presence) {
   const unsigned joined=presence&~practicePresence;
   practicePresence=presence;
   if(!awaitingConfirm && (lesson==TutorialLesson::Revive || lesson==TutorialLesson::Cure)) {
    if(practiceBot>=0 || partnerSlot<0 || !present(static_cast<unsigned>(partnerSlot),presence) || std::popcount(presence)<2) {
     clearPartner(arena);
     clearBot(arena);
     setupPartner(arena,presence);
     requireRelease();
    }
   }
   if(lesson==TutorialLesson::ChargeTogether && !awaitingConfirm) {
    clearBot(arena);
    if(std::popcount(presence)==1) addBot(arena,presence);
   }
   if(lesson==TutorialLesson::Poison) for(unsigned i=0;i<12;i++) if(present(i,joined)) {
    arena.players[i].poisonDoses=1; arena.players[i].poisonTicks=0;
   }
  }
  if(awaitingConfirm && practiceBot>=0 && present(static_cast<unsigned>(practiceBot),presence)) clearBot(arena);
  auto practiceIn=in;
  unsigned arenaPresence=presence;
  if(practiceBot>=0 && presence!=0) {
   const unsigned bot=static_cast<unsigned>(practiceBot);
   arenaPresence|=1u<<bot;
   practiceIn[bot]=Input{};
   practiceIn[bot].connected=true;
   if(lesson==TutorialLesson::ChargeTogether && !awaitingConfirm) {
    const unsigned human=std::countr_zero(presence);
    const auto& player=arena.players[human];
    const bool still=std::abs(in[human].x)<kChargeStackStillAxis && std::abs(in[human].z)<kChargeStackStillAxis;
    if(!arena.players[bot].charging) {
     arena.players[bot].x=std::clamp(player.x+.5f,-7.f,7.f);
     arena.players[bot].z=player.z;
    }
    practiceIn[bot].charge=in[human].charge && !in[human].cancel && !in[human].dodge && still;
   }
  }
  arena.setPresence(arenaPresence);
  arena.stackEnabled=lesson==TutorialLesson::ChargeTogether && std::popcount(arenaPresence)>1;
  bool dodgeEdge=false,confirmEdge=false,skipComboEdge=false,skipComboAny=false;
  int confirmActor=-1,skipActor=-1;
  for(unsigned i=0;i<12;i++) {
   const bool connected=present(i,presence) && in[i].connected && !in[i].cancel;
   const bool dodgeDown=connected && in[i].dodge;
   dodgeEdge=dodgeEdge||(dodgeDown && !dodgeHeld[i]); dodgeHeld[i]=dodgeDown;
   // Card advance uses Confirm (`interact`) ONLY — never `fire` (R1 Throw), so a trailing
   // throw from a live lesson can never accidentally skip an upcoming card lesson!
   const bool confirmDown=connected && in[i].interact;
   if(confirmDown && !confirmHeld[i]) { confirmEdge=true; if(confirmActor<0) confirmActor=static_cast<int>(i); }
   confirmHeld[i]=!connected || confirmDown;
   const bool interactDown=connected && in[i].interact;
   interactHeld[i]=interactDown;
   // Deliberate non-accidental skip: hold Guard (L1) + Explore/Aim (L2) together.
   const bool comboDown=connected && in[i].guard && in[i].aimHold;
   if(comboDown && !skipComboHeld[i]) { skipComboEdge=true; if(skipActor<0) skipActor=static_cast<int>(i); }
   skipComboHeld[i]=comboDown;
   if(comboDown && skipActor<0) skipActor=static_cast<int>(i);
   skipComboAny=skipComboAny||comboDown;
  }
  if(roosterAfterPractice) {
   if(skipComboEdge) { skipFresh=true; skipHoldTicks=0; }
   if(!skipComboAny) { skipFresh=false; skipHoldTicks=0; }
   if(skipFresh && skipComboAny && ++skipHoldTicks>=kOpeningPracticeExitTicks) {
    roosterAfterPractice=false;
    finish(arena);
    return;
   }
  }
  if(awaitingConfirm) {
   if(confirmEdge) advance(arena,presence,completedActor,false);
   return;
  }
  (void)dodgeEdge;
  // Deliberate skip (live lessons only): a fresh Guard (L1) + Explore/Aim (L2) press,
  // then a continuous hold of kTutorialSkipHoldTicks (1.5s). Never collides with Confirm,
  // Revive, Cure, Antidote (L1+X), Charge (R2), or Throw (R1).
  if(!roosterAfterPractice && !cardLesson() && lesson!=TutorialLesson::Qte) {
   if(skipComboEdge) { skipFresh=true; skipHoldTicks=0; }
   if(skipFresh && skipComboAny) { if(++skipHoldTicks>=kTutorialSkipHoldTicks) { advance(arena,presence,skipActor,true); return; } }
   else if(!skipComboAny) { skipHoldTicks=0; skipFresh=false; }
  }
  if(lessonTicks<100000) ++lessonTicks;
  if(cardLesson()) {
   arena.clearEvents(); arena.step(in); // the practice space stays alive behind the card
   if(confirmEdge) advance(arena,presence,confirmActor,false);
   return;
  }
  if(lesson==TutorialLesson::Qte) {
   if(!qteStarted) {
    const QtePrompt prompts[2]={{QteAction::Dodge,-1,156},{QteAction::Confirm,-1,156}};
    qteStarted=qte.begin(prompts,2,true); // group prompts, the tutorial window, no prelude
    qte.stopOnMiss=false;
    if(!qteStarted) { advance(arena,presence,-1,false); return; } // a broken def must never strand the tutorial
   }
   int qteActor=-1;
   for(unsigned i=0;i<12;i++) if(present(i,presence) && in[i].connected && !in[i].cancel && (in[i].dodge || in[i].interact)) { qteActor=static_cast<int>(i); break; }
   if(qteActor>=0) lastActorSlot=qteActor;
   arena.clearEvents(); arena.step(in);
   qte.step(in,presence);
   if(qte.finished) { qteRan=true; qteSucceeded=qte.succeeded(); markComplete(lastActorSlot); }
   return;
  }
  // Practice never strands an empty hand: outside the Pickup lesson an
  // empty player is topped back up, so "keep throwing until one lands"
  // always has eggs to throw.
  if(lesson!=TutorialLesson::Pickup) for(unsigned i=0;i<12;i++) if(present(i,presence) && arena.players[i].inventory==0) arena.players[i].inventory=4;
  arena.clearEvents(); arena.step(practiceIn);
  bool complete=false;
  int completingActor=-1;
  switch(lesson) {
   case TutorialLesson::Move:
    // Only stick walking counts: distance is accumulated on ticks
    // where the player is not dodging, so Circle mashing (which
    // displaces the player through the dodge) can never complete the
    // lesson that teaches walking.
    for(unsigned i=0;i<12;i++) if(present(i,presence)) { const auto& p=arena.players[i]; const float dx=p.x-movePrevX[i],dz=p.z-movePrevZ[i]; if(!p.evading) moveWalked[i]+=std::sqrt(dx*dx+dz*dz); movePrevX[i]=p.x; movePrevZ[i]=p.z; if(moveWalked[i]>.5f) { complete=true; if(completingActor<0) completingActor=static_cast<int>(i); } }
    break;
   case TutorialLesson::Aim:
    for(unsigned i=0;i<12;i++) if(present(i,presence)) { const float ax=Arena::safe(in[i].aimX),az=Arena::safe(in[i].aimZ); if(ax*ax+az*az>.0225f) { complete=true; if(completingActor<0) completingActor=static_cast<int>(i); } }
    break;
   case TutorialLesson::LockOn:
    for(unsigned i=0;i<12;i++) if(present(i,presence) && arena.players[i].lockedOn) { complete=true; if(completingActor<0) completingActor=static_cast<int>(i); }
    break;
   case TutorialLesson::Throw:
    for(unsigned i=0;i<12;i++) if(present(i,presence) && (arena.players[i].events&2u)!=0) { complete=true; if(completingActor<0) completingActor=static_cast<int>(i); }
    break;
   case TutorialLesson::HitTarget:
    if(arena.targetHealth<100) {
     complete=true;
     completingActor=(arena.lastTargetHitPlayer>=0 && arena.lastTargetHitPlayer<12)?arena.lastTargetHitPlayer:-1;
    }
    break;
   case TutorialLesson::Dodge:
    for(unsigned i=0;i<12;i++) if(present(i,presence) && (arena.players[i].events&8u)!=0) { complete=true; if(completingActor<0) completingActor=static_cast<int>(i); }
    break;
   case TutorialLesson::Charge: {
    // A full charge, then the release throw: only a full-charge egg
    // completes the lesson, so a dodge-cancel plus a normal throw
    // never counts. chargeReadySeen drives the "Charged!" text.
    for(unsigned i=0;i<12;i++) if(present(i,presence) && (arena.players[i].events&16u)!=0) chargeReadySeen=true;
    chargeStuckSeen=false;
    for(unsigned i=0;i<12;i++) if(present(i,presence) && in[i].connected && !in[i].cancel && in[i].charge && arena.players[i].chargeBlocked && !arena.players[i].charging) chargeStuckSeen=true;
    for(const auto& e:arena.eggs) if(e.active && e.fullCharge && e.owner>=0 && e.owner<12 && present(static_cast<unsigned>(e.owner),presence)) { complete=true; if(completingActor<0) completingActor=e.owner; }
    break;
   }
   case TutorialLesson::ChargeTogether: {
    for(const auto& e:arena.eggs) if(e.active && e.fullCharge && e.stacked && e.owner>=0 && e.owner<12 &&
       present(static_cast<unsigned>(e.owner),presence) && (arena.players[static_cast<unsigned>(e.owner)].events&2u)!=0) {
     complete=true; completingActor=e.owner; break;
    }
    break;
   }
   case TutorialLesson::Guard: {
    int guardPlayer=-1;
    for(unsigned i=0;i<12;i++) if(present(i,presence) && arena.players[i].guarding && !in[i].aimHold) { if(guardPlayer<0) guardPlayer=static_cast<int>(i); }
    guardTicks=(guardPlayer>=0)?guardTicks+1:0;
    if(guardTicks>=30) { complete=true; completingActor=guardPlayer; }
    break;
   }
   case TutorialLesson::Pickup: {
    for(unsigned i=0;i<12;i++) if(present(i,presence)) {
     const auto& p=arena.players[i];
     const float dx=p.x-Arena::pad(static_cast<int>(i)),dz=p.z-Arena::padZ(static_cast<int>(i));
     if(collectPressTick<0 && in[i].collect && dx*dx+dz*dz<1.f) { collectPressTick=lessonTicks; collectPressPlayer=static_cast<int>(i); collectPressInventory=p.inventory; }
    }
    if(collectPressTick>=0) {
     auto& p=arena.players[static_cast<std::size_t>(collectPressPlayer)];
     if(p.inventory>collectPressInventory) { complete=true; completingActor=collectPressPlayer; }
     else if(lessonTicks-collectPressTick>60) { p.inventory=0; collectPressTick=-1; collectPressPlayer=-1; } // stale press: room to reload again, press again
    }
    break;
   }
   case TutorialLesson::Revive:
   case TutorialLesson::Cure: {
    const auto& target=arena.players[static_cast<unsigned>(partnerSlot)];
    const unsigned result=lesson==TutorialLesson::Revive?128u:16384u;
    if((target.events&result)!=0) {
     for(unsigned i=0;i<12;i++) if(present(i,presence) && (arena.players[i].events&256u)!=0) {
      completingActor=static_cast<int>(i); break;
     }
     completedPartners|=practiceBot>=0?presence:(1u<<partnerSlot);
     complete=(presence&~completedPartners)==0;
     if(!complete) setupPartner(arena,presence);
    } else if(lesson==TutorialLesson::Cure && target.poisonDoses==0) {
     clearBot(arena);
     setupPartner(arena,presence); // Practice poison expiring does not count as a cure.
    }
    break;
   }
   case TutorialLesson::Poison: {
    antidoteStuckSeen=false;
    for(unsigned i=0;i<12;i++) if(present(i,presence)) {
     const bool held=in[i].connected && !in[i].cancel && in[i].guard && in[i].interact;
     if(held && !antidoteHeld[i] && arena.players[i].poisonDoses>0) { arena.players[i].poisonDoses=0; arena.players[i].poisonTicks=0; complete=true; if(completingActor<0) completingActor=static_cast<int>(i); }
     if(held && antidoteHeld[i] && arena.players[i].poisonDoses>0) antidoteStuckSeen=true;
     antidoteHeld[i]=held;
    }
    break;
   }
   default: break;
  }
  if(complete) markComplete(completingActor);
 }
 // The QTE cue is visible (the JNI cinematicText branch reads this).
 bool qteVisible() const { return active && lesson==TutorialLesson::Qte && qteStarted && qte.active() && qte.promptVisible(); }
 // The local cinematic def for the practice prompts. NOT in
 // kCinematicDefs: it has no boss, trigger, or camera timeline, and
 // validCinematicRegistry must never see it.
 static const CinematicDef& practiceDef() {
  static const CinematicDef def{"moves_tutorial","","","",{},0,"","","",false};
  return def;
 }
};
// Large button visuals (Boss 2026-11-24): every taught button gets a
// large animated glyph in the practice scene, not text alone. The
// glyph is built from the game's box-segment vocabulary (the
// player_number precedent): a dark plate with a white shape glyph in
// the x-y plane facing the fixed oblique camera. Identity is carried
// by SHAPE and POSITION (ring, cross, square outline, shoulder plate
// with left/right notch ticks, stick disc with an orbiting dot); the
// HUD text names the player's real binding beside it. Colour is never
// the only channel: every glyph is white on the same dark plate. The
// animation is a deterministic press cycle of lessonTicks: the glyph
// face sinks toward the plate and the corner brackets breathe
// outward, so the motion reads by position, not by a colour pulse.
// The renderer passes tick 0 under reduced motion (a static glyph).
enum class TutorialButton { None, LeftStick, RightStick, Collect, LockOn, Throw, Dodge, Charge, Guard, Confirm, GuardConfirm };
inline TutorialButton tutorialButtonFor(const MovesTutorial& t) {
 if(t.awaitingConfirm) return TutorialButton::Confirm;
 switch(t.lesson) {
  case TutorialLesson::Move: return TutorialButton::LeftStick;
  case TutorialLesson::Pickup: return TutorialButton::Collect;
  case TutorialLesson::Aim: return TutorialButton::RightStick;
  case TutorialLesson::LockOn: return TutorialButton::LockOn;
  case TutorialLesson::Throw: case TutorialLesson::HitTarget: return TutorialButton::Throw;
  case TutorialLesson::Dodge: return TutorialButton::Dodge;
  case TutorialLesson::Charge: case TutorialLesson::ChargeTogether: return TutorialButton::Charge;
  case TutorialLesson::Guard: return TutorialButton::Guard;
  case TutorialLesson::Revive: case TutorialLesson::Cure: return TutorialButton::Confirm;
  case TutorialLesson::Poison: return TutorialButton::GuardConfirm;
  case TutorialLesson::Qte:
   if(t.qteStarted && t.qte.active() && t.qte.activePrompt().action==QteAction::Confirm) return TutorialButton::Confirm;
   return TutorialButton::Dodge; // the first practice prompt is Dodge
  case TutorialLesson::BossReading: case TutorialLesson::TeamPlay: case TutorialLesson::Hunger: case TutorialLesson::Builder:
  case TutorialLesson::Cooking: case TutorialLesson::SoyCard: case TutorialLesson::VisitClock:
  case TutorialLesson::Done: return TutorialButton::Confirm;
 }
 return TutorialButton::None;
}
// The press phase of the glyph animation: 0 (released) to 1 (fully
// pressed) over a 60-tick cycle, a triangle wave of the lesson tick.
inline float tutorialButtonPress(int ticks) {
 const int phase=((ticks%60)+60)%60;
 return phase<30?static_cast<float>(phase)/30.f:static_cast<float>(60-phase)/30.f;
}
inline Model buildTutorialButtonModel(TutorialButton button,int ticks,float cx,float cy,float cz) {
 Model m;
 if(button==TutorialButton::None) return m;
 const float press=tutorialButtonPress(ticks);
 auto add=[&](float x,float y,float z,float hx,float hy,float hz,float r,float g,float b) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),cx+x,cy+y,cz+z,0),r,g,b});
 };
 // The plate: 1.7 x 1.7 world units, dark like the number plates.
 add(0,0,0,.85f,.85f,.05f,.12f,.12f,.12f);
 // Corner brackets breathe outward with the press phase.
 const float br=.72f+press*.07f;
 for(float sx:{-1.f,1.f}) for(float sy:{-1.f,1.f}) {
  add(sx*br,sy*(br-.14f),.07f,.05f,.16f,.03f,.75f,.75f,.75f);
  add(sx*(br-.14f),sy*br,.07f,.16f,.05f,.03f,.75f,.75f,.75f);
 }
 const float fz=.10f+(1.f-press)*.07f; // the glyph face sinks toward the plate as it presses
 const float wr=.95f,wg=.95f,wb=.92f;
 auto ring=[&](float ox,float oy,float radius,int n,float boxHalf) {
  for(int i=0;i<n;i++) { const float a=static_cast<float>(i)*6.2831853f/static_cast<float>(n); add(ox+std::cos(a)*radius,oy+std::sin(a)*radius,fz,boxHalf,boxHalf,.03f,wr,wg,wb); }
 };
 auto cross=[&](float ox,float oy,float step) {
  for(int k=-4;k<=4;k++) { add(ox+static_cast<float>(k)*step,oy+static_cast<float>(k)*step,fz,.07f,.07f,.03f,wr,wg,wb); if(k!=0) add(ox+static_cast<float>(k)*step,oy-static_cast<float>(k)*step,fz,.07f,.07f,.03f,wr,wg,wb); }
 };
 auto shoulder=[&](float ox,float oy,float plateHY,int ticks2,float side) {
  add(ox,oy+.18f,fz,.52f,plateHY,.03f,wr,wg,wb); // the shoulder plate
  for(int i=0;i<ticks2;i++) add(ox+side*(.34f-static_cast<float>(i)*.2f),oy-.22f,fz,.06f,.12f,.03f,wr,wg,wb); // notch ticks on the button's own side
 };
 auto stick=[&](float ox,float oy,float markerSide) {
  ring(ox,oy,.42f,12,.07f);
  const float a=static_cast<float>(((ticks%60)+60)%60)*6.2831853f/60.f;
  add(ox+std::cos(a)*.2f,oy+std::sin(a)*.2f,fz+.02f,.09f,.09f,.03f,wr,wg,wb); // the orbiting stick dot
  add(ox+markerSide*.58f,oy+.58f,fz,.06f,.06f,.03f,wr,wg,wb); // position marker: left stick top-left, right stick top-right
 };
 switch(button) {
  case TutorialButton::Dodge: ring(0,0,.45f,12,.075f); break; // Circle: a ring
  case TutorialButton::Confirm: cross(0,0,.11f); break; // Cross: an X
  case TutorialButton::Collect: // Square: a square outline
   add(0,.4f,fz,.46f,.07f,.03f,wr,wg,wb); add(0,-.4f,fz,.46f,.07f,.03f,wr,wg,wb);
   add(-.4f,0,fz,.07f,.46f,.03f,wr,wg,wb); add(.4f,0,fz,.07f,.46f,.03f,wr,wg,wb);
   break;
  case TutorialButton::Throw: shoulder(0,0,.16f,1,1.f); break; // R1: right shoulder, one tick
  case TutorialButton::Guard: shoulder(0,0,.16f,1,-1.f); break; // L1: left shoulder, one tick
  case TutorialButton::Charge: { // R2: taller right shoulder; the fill bar rises with the press cycle
   shoulder(0,.08f,.28f,2,1.f);
   const float fill=.05f+press*.4f;
   add(0,-.52f+fill/2,fz,.4f,fill/2,.03f,wr,wg,wb);
   break;
  }
  case TutorialButton::LockOn: // R3: stick disc with a centre dot inside a ring
   ring(0,0,.48f,12,.06f); ring(0,0,.26f,8,.06f); add(0,0,fz+.02f,.09f,.09f,.03f,wr,wg,wb);
   break;
  case TutorialButton::LeftStick: stick(0,0,-1.f); break;
  case TutorialButton::RightStick: stick(0,0,1.f); break;
  case TutorialButton::GuardConfirm: // L1 + Cross: two small glyphs with a plus bar between
   shoulder(-.42f,.05f,.1f,1,-1.f); cross(.42f,0,.06f);
   add(0,0,fz,.05f,.16f,.03f,wr,wg,wb); add(0,0,fz,.16f,.05f,.03f,wr,wg,wb);
   break;
  case TutorialButton::None: break;
 }
 return m;
}
// The tutorial text for the opening-text surface. First line is the
// title; {Action} tokens render through HudText.readable with the
// player's real bindings. No " | " separators (readable rewrites them).
inline std::string tutorialText(const MovesTutorial& t,unsigned presence=1u,bool companionsOn=false) {
 int presentCount=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++presentCount;
 const bool hasPartner=presentCount>1 || companionsOn;
 std::string out="MOVES PRACTICE\n";
 if(t.lastStepCreditTicks>0) {
  const std::string credit=t.stepAttributionLine();
  if(!credit.empty()) out+=credit+"\n";
 }
 if(t.lesson==TutorialLesson::Done) {
  if(t.qteRan) out+=t.qteSucceeded?"Practice prompts: clean. Every prompt was answered.\n":"Practice prompts: a prompt was missed. In a real fight, a missed prompt means a hit.\n";
  out+="You know the moves.\nThe campaign: fourteen seal holders across Worcester, then the Golden Chicken rematch, and what lies past it.\n{Map} shows the map. {Explore} leaves the Market. {Dodge} mounts or dismounts the scooter (2x walking speed, outdoors only). {Pause} pauses.\n";
  out+=t.roosterAfterPractice?"Press {Confirm} to face the Practice Rooster.":"Press {Confirm} to continue.";
  return out;
 }
 const int n=t.lessonNumber(t.lesson);
 const int total=t.roosterAfterPractice?static_cast<int>(kOpeningPracticeLessons.size())-1:kTutorialLessonCount;
 out+="Lesson "+std::to_string(n)+" of "+std::to_string(total)+": ";
 if(t.awaitingConfirm) {
  out+="Practice complete";
  out+="\nStep complete. Press {Confirm} to continue.";
  if(t.roosterAfterPractice) out+="\nHold {Guard} + {Explore} to skip the tutorial.";
  return out;
 }
 switch(t.lesson) {
  case TutorialLesson::Move: out+="Walk\nYou are in the market hall practice space: stalls line the back wall, egg piles sit by the colored pads, and the practice target stands ahead.\nWalk with the left stick. (touch: swipe the left side, or use the direction buttons)"; break;
  case TutorialLesson::Aim: out+="Aim\nAim with the right stick. Your facing follows your aim, and eggs fly where you face. The practice target stands ahead of you. (touch: hold Aim and drag in the direction you want to face)"; break;
  case TutorialLesson::LockOn: out+="Lock-on\nPress R3 to lock on to the practice target ahead of you; its bar sits above it. Your aim follows it while the lock holds.\nA lock lasts about 3 seconds. Taking a hit, dodging, or aiming by hand for a while breaks it, and then you wait about 2 seconds before you can lock on again. Hold L2 to aim by hand without breaking the lock. (touch: tap Lock-on)"; break;
  case TutorialLesson::Throw: out+="Throw\nPress {Throw} to throw an egg. Watch it cross the practice space toward where you face. (touch: tap the right side)"; break;
  case TutorialLesson::HitTarget: out+=t.roosterAfterPractice
   ?"Hit the moving target\nTrack it with the right stick and press {Throw}. The hit counts when your egg lands, so aim ahead as it moves."
   :"Hit the target\nThrow an egg at the practice target ahead of you. The bar above it empties as eggs land. The target resets, so keep throwing until one lands."; break;
  case TutorialLesson::Dodge: out+="Dodge\nPress {Dodge} to dodge. The practice space is open floor, and a dodge carries you a short distance across it and avoids hits. (touch: DODGE / BACK)"; break;
  case TutorialLesson::Charge:
   out+="Charge\n";
   out+=t.chargeReadySeen?"Charged! Release {Charge} to throw a charged egg toward the practice target ahead. (touch: release Charge)":"Hold {Charge} until the charge is ready, then release to throw a charged egg toward the practice target ahead. A charged egg hits harder. Getting hit or dodging drops the charge: release {Charge} and hold it again to restart. Releasing while guarding means the charge is kept until Guard lifts, then the egg leaves on its own. (touch: hold Charge, then release it to throw)";
   if(t.chargeStuckSeen && !t.chargeReadySeen) out+="\nThat hold is not charging: release {Charge} and hold it again.";
   break;
  case TutorialLesson::ChargeTogether:
   if(t.practiceBot>=0) out+="Charge together\nThe practice bot will charge beside you. Stand still, hold {Charge} until full, then release. A stacked egg hits 1.5 times as hard.";
   else if(!hasPartner) out+="Charge stacking\nAlone, a charged egg hits for its own damage. A stacked charge boosts each egg to 1.5 times as hard (up to three can stack): stand touching, start charging within half a second of the first charger, and stand still while you charge. Moving or dodging breaks the stack, but being shoved does not.\nPress {Confirm} to continue.";
   else if(!t.cardLesson()) out+="Charge together\nAlone, a charged egg hits for its own damage. With partners, charge together for more: stand touching, start charging within half a second of the first charger, and stand still while you charge. Up to three can stack, and each stacked egg hits 1.5 times as hard. Moving or dodging breaks the stack, but being shoved does not.\nStand beside another connected player. Hold {Charge} together until fully charged, then release together to throw.";
   else out+="Charge stacking\nAlone, a charged egg hits for its own damage. Charging with a partner boosts each stacked egg to 1.5 times as hard (up to three can stack): stand touching, start charging within half a second of the first charger, and stand still while you charge (moving or dodging breaks the stack, but being shoved does not). With crew companions on or in co-op, they will join your charge.\nPress {Confirm} to continue.";
   break;
  case TutorialLesson::Guard: out+="Guard\nHold {Guard} to brace. Guarding halves boss damage and blocks thrown eggs. Nothing in this practice space hits you; the target ahead does not attack. (touch: hold Guard)"; break;
  case TutorialLesson::Pickup: out+="Pick up eggs\nYou have no eggs yet. Your egg pile is the stack of eggs by your colored pad. Walk back to it and press {Collect} to pick some up. In a fight, eggs run out, and the piles refill them. (touch: PICK UP EGGS)"; break;
  case TutorialLesson::Revive: {
   const std::string crewLine=companionsOn
    ?" With crew companions on, a companion will come and revive you the same way when you go down."
    :" Playing solo with the crew off, Second Wind in the lobby gets you back up once per fight at 50 health after 3 seconds down.";
   out+="Revive\n";
   if(t.practiceBot>=0) { out+="The practice bot is down beside you. Stand still within 1.75 units and hold {Confirm} for 1.5 seconds to revive them at 50 health with 1 second of protection."+crewLine; break; }
   out+=t.partnerSlot>=0?"A connected player is down on the floor. Take turns reviving every connected player. Stand next to them, within 1.75 units, and hold {Confirm} for 1.5 seconds to revive them at 50 health with 1 second of protection. You must stand still; getting hit, dodging, or moving breaks the hold. Poison does not break it: you can revive and cure even while you are poisoned.\nWhile you hold, you and your partner take half damage."+crewLine+" (touch: hold INTERACT)":"Revive: stand beside a downed teammate, within 1.75 units, and hold {Confirm} for 1.5 seconds to revive them at 50 health with 1 second of protection. You must stand still; getting hit, dodging, or moving breaks the hold. Poison does not break it: you can revive and cure even while you are poisoned.\nWhile you hold, you and your teammate take half damage."+crewLine+" Press {Confirm} to continue.";
   break;
  }
  case TutorialLesson::Cure: {
   const std::string crewLine=companionsOn
    ?" With crew companions on, a companion will come and cure you the same way when you are poisoned."
    :"";
   out+="Cure poison\n";
   if(t.practiceBot>=0) { out+="The practice bot is poisoned. Stand still within 1.75 units and hold {Confirm} for 1.5 seconds to cure them. In the final phase of a boss fight, use {Guard} + {Confirm} to cure yourself."+crewLine; break; }
   out+=t.partnerSlot>=0?"A connected player is poisoned. Take turns curing every connected player. Stand next to them, within 1.75 units, and hold {Confirm} for 1.5 seconds to cure them. You must stand still; getting hit, dodging, or moving breaks the hold, but poison does not: you can cure even while you are poisoned. In a boss's final phase a partner cannot cure you, so cure yourself with {Guard} + {Confirm} instead."+crewLine+" (touch: hold INTERACT)":"Cure: stand beside a poisoned teammate, within 1.75 units, and hold {Confirm} for 1.5 seconds to cure them. You must stand still; getting hit, dodging, or moving breaks the hold, but poison does not: you can cure even while you are poisoned. In a boss's final phase a teammate cannot cure you, so cure yourself with {Guard} + {Confirm} instead."+crewLine+" Press {Confirm} to continue.";
   break;
  }
  case TutorialLesson::Poison: {
   if(hasPartner) {
    out+="Poison and antidote\nYou are poisoned. Poison drains 1 health per dose every half second, and at 2 doses it spreads to a teammate standing close to you. This poison is practice only and stays in this space.\nHold {Guard} and {Confirm} together to cure yourself. In every fight, the first one and every boss after it, that spends one antidote, so buy antidotes first: 2 noodle tickets each, up to 6. A teammate can also cure you by standing close and holding {Confirm}.";
    if(t.antidoteStuckSeen) out+="\nThat hold did not count: release {Guard} and {Confirm}, then hold them together again.";
   } else {
    out+="Poison and antidote\nYou are poisoned. Poison drains 1 health per dose every half second, and stacks up to 2 doses. This poison is practice only and stays in this space.\nHold {Guard} and {Confirm} together to cure yourself. In every fight, the first one and every boss after it, that spends one antidote, so buy antidotes first: 2 noodle tickets each, up to 6.";
    if(t.antidoteStuckSeen) out+="\nThat hold did not count: release {Guard} and {Confirm}, then hold them together again.";
   }
   break;
  }
  case TutorialLesson::TeamPlay:
   // Solo wording says "partner" (the solo text sweep forbids group
   // address such as "teammate" or "the party" for a lone player).
   if(hasPartner) out+="Team play\nFour ways to help your team, all in a real fight. These techniques are explained here for use in fights and districts.\nShare a supply: hold {Guard} + {Confirm} beside a teammate with no eggs, within 2.2 units, to hand them 1 egg.\nSet up a teammate: dodge a boss strike while the boss is winding up, and for 1.5 seconds your teammate's next hit deals 25% more damage.\nRegroup: out in the districts, hold {Guard} + {Dodge} to call the party back to you.\nBroth Flow: sharing, setting up, and covering a revive fill the Broth Flow meter; when it fills, the party throws faster for 8 seconds.\nPress {Confirm} to continue.";
   else out+="Team play\nFour ways to help your team, all in a real fight. These techniques are explained here for use in fights and districts.\nShare a supply: hold {Guard} + {Confirm} beside a partner with no eggs, within 2.2 units, to hand them 1 egg.\nSet up a partner: dodge a boss strike while the boss is winding up, and for 1.5 seconds your partner's next hit deals 25% more damage.\nRegroup: out in the districts, hold {Guard} + {Dodge} to call your partners back to you.\nBroth Flow: sharing, setting up, and covering a revive fill the Broth Flow meter; when it fills, you and your partners throw faster for 8 seconds.\nPress {Confirm} to continue.";
   break;
  case TutorialLesson::BossReading: out+="Read the boss\nEvery boss attack starts with a short wind-up. The floor shows where the hit lands: a marked shape is damage, so step out of it before it fires. No boss is here.\nAlone, the first Golden Chicken carries 600 health in each of its three phases, 1800 in all. A full-charge egg deals 30, so that is 60 full-charge hits alone. More players, a tougher bird. When the fight changes phase it says so, and every lock breaks.\nSome bosses mark the floor. Throw an egg across a marked panel to vent it before it bursts. Some pull loose eggs toward one point, then fire along a line: do not stand in the line. Some strike a vessel three times: it breaks on the third, so move clear before then.\nPress {Confirm} to continue."; break;
  case TutorialLesson::Hunger: out+="Eat before a fight\nFood sets how you start a fight. Starving (under 20 fullness): 90% health, 9 eggs. Peckish (20 to 59): full health, 12 eggs. Satisfied (60 to 89): full health, 14 eggs. Full (90 and up): full health, 16 eggs. You start Peckish, and you cannot eat once you are Full. Each boss fight after the opening, won or lost, uses 15 fullness; from your starting 40, two fights leave you Starving. Eat before a rematch. There is no food in this practice space.\nPress {Confirm} to continue."; break;
  case TutorialLesson::Builder: out+="Strengthen your bowl\n\"Strengthen your bowl and equipment\" means: open the Bowl Builder and spend what you have earned. It has four parts: Bowl, Ingredients, Techniques, and Attributes. Attributes are Vitality (more health), Strength (harder eggs), Agility (faster walking, quicker dodge), Technique (faster charge), Endurance (shorter stuns), Precision (faster eggs), and Culinary Mastery (stronger synergies). Only things you own can be equipped. You earn more from quests, from levels, and from tasting at the counter.\nThe Builder is not in this practice space. Press {Confirm} to continue."; break;
  case TutorialLesson::Cooking: out+="Cook a bowl\nCooking is how you learn recipes, earn experience, and unlock ingredients. Pick a broth, noodles, and tare, then hold {Confirm} to heat the pot and release to cool: keep it in the band and do not let it scorch. The first bowl you finish with each broth earns 25 experience. Cooking costs no tickets and no ingredients. The cook shows you how.\nThere is no pot in this practice space. Press {Confirm} to continue."; break;
  case TutorialLesson::SoyCard: out+="Soy sauces\nSoy sauces change how you fight. They are not part of this first fight. After it, you will find the soy case: buy sauces with noodle tickets, or earn rarer ones from quests. Each sauce does one thing: read it before you equip it. Light makes you walk faster, Aged makes your eggs hit harder, and Antivenom keeps poison to one dose.\nNo soy case stands in this practice space. Press {Confirm} to continue."; break;
  case TutorialLesson::VisitClock: out+="The story runs on visits\nQuests and regulars run on visits, not on the clock. Every time you come back to the counter, the counter stories move a step: regulars change, quests advance. Other stories move when you return to their places. Coming back is how the story advances. Waiting does not move it.\nYou are still in the practice space. Press {Confirm} to continue."; break;
  case TutorialLesson::Qte: out+="Quick prompts\nWatch for the big prompt and the big button picture above the practice target. Press the button it names before time runs out.\nThis one is practice: missing here costs nothing. In a real fight, a missed prompt costs health: the opening prompt costs 20, and a missed phase prompt can defeat a hurt player."; break;
  default: break;
 }
 if(t.roosterAfterPractice) out+="\nHold {Guard} + {Explore} to skip the tutorial.";
 else if(!t.cardLesson() && t.lesson!=TutorialLesson::Qte) {
  out+=t.skipHoldTicks>10
   ?"\nSkipping lesson... keep holding {Guard} + {Explore}"
   :"\nHold {Guard} + {Explore} to skip this lesson";
 }
 return out;
}
// The offer line, appended to the arrival page text while the offer is due.
inline std::string tutorialOfferLine() {
 return "\n\nNew here? Press {Dodge} for moves practice, or press {Confirm} to start lunch."; // tokens only: "{Confirm} (X)" read "press X (X)" (2026-12-14)
}
}

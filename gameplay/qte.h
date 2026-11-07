// Quick-time events: interactive cinematic input sequences (Cinematic
// Combat and Visual Overhaul, Sections 3-5, 10-12). All timing is
// simulation ticks at 60 Hz; a QTE never reads wall-clock time.
// The QTE never applies damage itself: it resolves to an outcome, and
// the caller applies the consequence exactly once from that outcome.
// Fairness rules enforced here, not by convention:
//   - The prompt is visible during PromptPreparation BEFORE the deadline
//     starts (AwaitingInput). The deadline clock only runs while the
//     prompt is visible and the target is connected.
//   - A button held from before the prompt does not count: only a fresh
//     press (down now, up on the previous tick) resolves a prompt.
//   - A wrong mapped action (dodge when confirm is required, the
//     opposite direction, ...) fails that player immediately.
//   - A disconnected target suspends the deadline instead of failing:
//     the player is never killed solely because the controller
//     disappeared. A suspend longer than 600 ticks (10 s) ends the
//     prompt as a disconnect-timeout failure, and the caller must treat
//     that failure as non-lethal (disconnectTimeout flag).
//   - Pause freezes everything: step() with paused=true advances nothing.
//   - A sequence always terminates: every prompt ends at its deadline,
//     and the state machine always reaches ReturnToGameplay.
// QTE state is TRANSIENT and is never persisted. If the game is saved
// mid-cinematic, the cinematic restarts from its trigger boundary on
// load (a phase transition re-arms; the opening entrance re-triggers).
// That is the save/resume boundary (Section 37): no RTCINEMATIC record.
#pragma once
#include <array>
#include <cstdint>
#include "arena.h" // Input
namespace ramen {
enum class QteAction { Dodge, Confirm, DirectionLeft, DirectionRight, HoldRelease };
enum class QteState { Inactive, CinematicStart, CameraTransition, PromptPreparation, AwaitingInput, ResultAnimation, NextSequenceOrFinish, ReturnToGameplay };
// State durations in ticks (60 Hz). The prompt is visible from
// PromptPreparation onward, so the player sees the command for 15 ticks
// (0.25 s) before the deadline starts.
inline constexpr int kQteCinematicStartTicks=30;
inline constexpr int kQteCameraTransitionTicks=30;
inline constexpr int kQtePromptPreparationTicks=15;
inline constexpr int kQteResultAnimationTicks=30;
inline constexpr int kQteDisconnectTimeoutTicks=600; // 10 s suspended, then a non-lethal failure
// Window bounds in ticks. The directive's difficulty table in seconds:
// Tutorial 1.5-2.0 (90-120), Standard 1.0-1.5 (60-90), Advanced 0.8-1.2
// (48-72), Extreme 0.65-1.0 (39-60). Nothing below 39 ticks (0.65 s) is
// a legal window: the device and controller cannot reliably support it.
inline constexpr int kQteMinWindowTicks=39;
inline constexpr int kQteMaxWindowTicks=120;
struct QtePrompt {
 QteAction action{QteAction::Dodge};
 int targetPlayer{-1}; // 0-3: one player; -1: every present player (group)
 int windowTicks{60}; // deadline once the prompt is visible
 int holdTicks{0}; // HoldRelease: ticks the hold must be maintained before release
 bool runtimeTarget{}; // the caller sets targetPlayer at trigger time (e.g. Poltriumph's ricochet target)
};
struct QtePlayerResult {
 bool responded{}; // this player resolved the active prompt (success or failure)
 bool success{};
 bool disconnected{}; // currently disconnected (deadline suspended for this player)
};
// Previous-tick levels of every prompt action, per player. Wrong-action
// detection needs fresh edges for all of them, not just the prompt's own
// action, and a button held from before the prompt must never count.
struct QtePrevInput { bool dodge{}, confirm{}, left{}, right{}, charge{}; };
struct QteSequence {
 std::array<QtePrompt,5> prompts{}; // five: the Susano Chicken has five stages
 int promptCount{};
 int current{};
 QteState state{QteState::Inactive};
 int stateTicks{};
 int ticksInPrompt{}; // deadline clock: only advances while visible and connected
 int suspendTicks{}; // ticks the active prompt has been suspended by disconnect
 std::array<QtePlayerResult,4> results{};
 std::array<QtePrevInput,4> prev{}; // previous-tick levels of every prompt action, per player
 std::array<bool,4> holdArmed{}; // HoldRelease: the hold started after the prompt (no stale hold)
 std::array<int,4> holdTicksHeld{}; // HoldRelease: ticks held so far, per player
 bool anyFailure{};
 bool disconnectTimeout{};
 bool finished{};
 void reset() { *this=QteSequence{}; }
 bool active() const { return state!=QteState::Inactive && !finished; }
 const QtePrompt& activePrompt() const { return prompts[static_cast<std::size_t>(current)]; }
 // The prompt is on screen (and readable) from PromptPreparation through
 // ResultAnimation. The deadline runs only in AwaitingInput.
 bool promptVisible() const {
  return state==QteState::PromptPreparation || state==QteState::AwaitingInput || state==QteState::ResultAnimation;
 }
 int deadlineRemaining() const {
  if(state!=QteState::AwaitingInput) return 0;
  return std::max(0,activePrompt().windowTicks-ticksInPrompt);
 }
 bool succeeded() const { return finished && !anyFailure; }
 bool failed() const { return finished && anyFailure; }
 // Begin a sequence. Returns false when the definition is unusable
 // (no prompts, too many, a runtime target left unset, a window out of
 // range): the caller must not start a broken cinematic.
 // skipPrelude starts at PromptPreparation instead of CinematicStart:
 // the Fourth Egg uses it because the opening entrance already IS the
 // cinematic prelude (the market goes quiet, the chicken arrives).
 bool begin(const QtePrompt* ps,int n,bool skipPrelude=false) {
  if(n<1 || n>5 || ps==nullptr) return false;
  for(int i=0;i<n;i++) {
   if(ps[static_cast<std::size_t>(i)].windowTicks<kQteMinWindowTicks || ps[static_cast<std::size_t>(i)].windowTicks>kQteMaxWindowTicks) return false;
   if(ps[static_cast<std::size_t>(i)].action==QteAction::HoldRelease && ps[static_cast<std::size_t>(i)].holdTicks>=ps[static_cast<std::size_t>(i)].windowTicks) return false;
   if(ps[static_cast<std::size_t>(i)].runtimeTarget && ps[static_cast<std::size_t>(i)].targetPlayer<0) return false;
   if(!ps[static_cast<std::size_t>(i)].runtimeTarget && ps[static_cast<std::size_t>(i)].targetPlayer<-1) return false;
   if(ps[static_cast<std::size_t>(i)].targetPlayer>3) return false;
  }
  reset();
  for(int i=0;i<n;i++) prompts[static_cast<std::size_t>(i)]=ps[static_cast<std::size_t>(i)];
  promptCount=n;
  state=skipPrelude?QteState::PromptPreparation:QteState::CinematicStart;
  return true;
 }
 void step(const std::array<Input,4>& in,unsigned presence,bool paused=false) {
  if(state==QteState::Inactive || finished || paused) return;
  presence&=15u;
  ++stateTicks;
  switch(state) {
   case QteState::CinematicStart:
    if(stateTicks>=kQteCinematicStartTicks) { state=QteState::CameraTransition; stateTicks=0; }
    return;
   case QteState::CameraTransition:
    if(stateTicks>=kQteCameraTransitionTicks) { state=QteState::PromptPreparation; stateTicks=0; }
    return;
   case QteState::PromptPreparation:
    if(stateTicks>=kQtePromptPreparationTicks) {
     // The deadline starts now, with the prompt already visible. Seed the
     // edge detectors from the CURRENT input levels so a button held from
     // before the prompt cannot resolve it (or fail it).
     for(unsigned i=0;i<4;i++) { prev[i]={in[i].dodge,in[i].interact,in[i].x<-0.5f,in[i].x>0.5f,in[i].charge}; holdArmed[i]=!in[i].charge; holdTicksHeld[i]=0; results[i]=QtePlayerResult{}; }
     ticksInPrompt=0; suspendTicks=0;
     state=QteState::AwaitingInput; stateTicks=0;
    }
    return;
   case QteState::AwaitingInput: {
    const auto& pr=activePrompt();
    bool anyTarget=false, anySuspended=false;
    for(unsigned i=0;i<4;i++) {
     if(!isTarget(static_cast<int>(i),pr,presence)) continue;
     anyTarget=true;
     if(!in[i].connected) { results[i].disconnected=true; anySuspended=true; continue; }
     results[i].disconnected=false;
     if(results[i].responded) continue;
     stepPlayer(in[i],static_cast<int>(i),pr);
    }
    bool allResponded=true;
    for(unsigned i=0;i<4;i++) if(isTarget(static_cast<int>(i),pr,presence) && !results[i].responded) allResponded=false;
    if(!anyTarget) { // no living target (everyone disconnected or absent): fail safe, non-lethal
     anyFailure=true; disconnectTimeout=true; state=QteState::ResultAnimation; stateTicks=0; return;
    }
    if(anySuspended) {
     ++suspendTicks;
     if(suspendTicks>kQteDisconnectTimeoutTicks) {
      for(unsigned i=0;i<4;i++) if(isTarget(static_cast<int>(i),pr,presence) && !results[i].responded) { results[i].responded=true; results[i].success=false; }
      anyFailure=true; disconnectTimeout=true; state=QteState::ResultAnimation; stateTicks=0;
     }
     return; // the deadline does not advance while suspended
    }
    ++ticksInPrompt;
    if(allResponded) { state=QteState::ResultAnimation; stateTicks=0; return; }
    if(ticksInPrompt>=pr.windowTicks) {
     for(unsigned i=0;i<4;i++) if(isTarget(static_cast<int>(i),pr,presence) && !results[i].responded) { results[i].responded=true; results[i].success=false; }
     anyFailure=true; state=QteState::ResultAnimation; stateTicks=0;
    }
    return;
   }
   case QteState::ResultAnimation:
    if(stateTicks>=kQteResultAnimationTicks) {
     if(current+1<promptCount) {
      ++current; state=QteState::PromptPreparation; stateTicks=0; // the camera is already placed; next prompt follows directly
     } else {
      state=QteState::ReturnToGameplay; stateTicks=0;
     }
    }
    return;
   case QteState::NextSequenceOrFinish:
    state=QteState::ReturnToGameplay; stateTicks=0;
    return;
   case QteState::ReturnToGameplay:
    finished=true;
    return;
   case QteState::Inactive: return;
  }
 }
 // Display text for the active prompt. The C++ side emits the ACTION;
 // the Java HUD maps it to the player's configured button label
 // (Controllers.buttons), so a remapped controller shows its own button.
 static const char* promptText(QteAction a) {
  switch(a) {
   case QteAction::Dodge: return "DODGE!";
   case QteAction::Confirm: return "PRESS CONFIRM!";
   case QteAction::DirectionLeft: return "DODGE LEFT!";
   case QteAction::DirectionRight: return "DODGE RIGHT!";
   case QteAction::HoldRelease: return "HOLD, THEN RELEASE!";
  }
  return "";
 }
 private:
 static bool isTarget(int player,const QtePrompt& pr,unsigned presence) {
  if((presence&(1u<<static_cast<unsigned>(player)))==0) return false;
  return pr.targetPlayer<0 || pr.targetPlayer==player;
 }
 // One player's input for one tick of the active prompt. A fresh press of
 // the required action succeeds; a fresh press of any other prompt action
 // fails that player immediately. Charge/fire/collect never fail a
 // non-HoldRelease prompt (they are not prompt actions), and a button
 // held from before the prompt never counts (all edges are seeded at
 // AwaitingInput entry).
 void stepPlayer(const Input& in,int player,const QtePrompt& pr) {
  auto& pv=prev[static_cast<std::size_t>(player)];
  const bool dodgeEdge=in.dodge && !pv.dodge;
  const bool confirmEdge=in.interact && !pv.confirm;
  const bool leftEdge=in.x<-0.5f && !pv.left;
  const bool rightEdge=in.x>0.5f && !pv.right;
  const bool chargeReleased=!in.charge && pv.charge;
  pv={in.dodge,in.interact,in.x<-0.5f,in.x>0.5f,in.charge};
  auto& r=results[static_cast<std::size_t>(player)];
  if(pr.action==QteAction::HoldRelease) {
   const bool wasArmed=holdArmed[static_cast<std::size_t>(player)];
   if(!wasArmed && chargeReleased) holdArmed[static_cast<std::size_t>(player)]=true; // a stale hold must be released and re-pressed
   if(holdArmed[static_cast<std::size_t>(player)] && in.charge) holdTicksHeld[static_cast<std::size_t>(player)]=std::min(pr.windowTicks,holdTicksHeld[static_cast<std::size_t>(player)]+1);
   if(chargeReleased && wasArmed) { // the release that arms the hold does not itself resolve the prompt
    r.responded=true; r.success=holdTicksHeld[static_cast<std::size_t>(player)]>=pr.holdTicks;
    if(!r.success) anyFailure=true;
   }
   return;
  }
  const bool fresh=pr.action==QteAction::Dodge?dodgeEdge:pr.action==QteAction::Confirm?confirmEdge:pr.action==QteAction::DirectionLeft?leftEdge:rightEdge;
  if(fresh) { r.responded=true; r.success=true; return; }
  const bool wrong=(pr.action!=QteAction::Dodge && dodgeEdge) || (pr.action!=QteAction::Confirm && confirmEdge) || (pr.action!=QteAction::DirectionLeft && leftEdge) || (pr.action!=QteAction::DirectionRight && rightEdge);
  if(wrong) { r.responded=true; r.success=false; anyFailure=true; }
 }
};
// The number of ticks a finished sequence needs at most: every state has
// a bounded duration and every prompt ends at its deadline.
inline int qteMaxTicks(const QteSequence& q) {
 int total=0;
 for(int i=0;i<q.promptCount;i++) total+=kQtePromptPreparationTicks+q.prompts[static_cast<std::size_t>(i)].windowTicks+kQteResultAnimationTicks;
 return kQteCinematicStartTicks+kQteCameraTransitionTicks+total+1;
}
} // namespace ramen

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
//     EXCEPTION: mash prompts ignore wrong presses entirely (only
//     dodge edges count toward the threshold); frantic mashing must
//     never fail on a stray button.
//   - A disconnected target suspends the deadline instead of failing:
//     the player is never killed solely because the controller
//     disappeared. A suspend longer than 600 ticks (10 s) ends the
//     prompt as a disconnect-timeout failure, and the caller must treat
//     that failure as non-lethal (disconnectTimeout flag). A target
//     that disconnects at any point during a prompt is recorded in
//     everDisconnected for that prompt, and the caller must not apply
//     a lethal outcome to that player even if they reconnect before
//     the deadline: the leftover window is not a fair chance, and the
//     current disconnected flag alone forgets the suspension on
//     reconnect (Grok G-026 H-2).
//   - Pause freezes everything: step() with paused=true advances nothing.
//   - A sequence always terminates: every prompt ends at its deadline,
//     and the state machine always reaches ReturnToGameplay.
// Cooperative rescue (M4, Section 12): a prompt marked rescueOnly runs
// only after the previous TARGETED prompt failed, only when a rescuer is
// named (setRescuePlayer), never after a disconnect timeout, and never
// for a group failure. A rescue that succeeds MITIGATES the failure (the
// caller applies the non-lethal outcome); it does not erase it:
// anyFailure stays true and succeeded() stays false. The rescue prompt
// is an ordinary prompt (fresh-press, disconnect, and pause rules apply).
// Reachable only with stopOnMiss=false and a named rescuer. No
// production Session sequence presents a rescue prompt: the phase QTEs
// name no rescuer, and the poltriumph path runs the mash prompts, not
// the rescue-bearing def prompts.
// Mash prompts (the BlackHole void escape): the player must press Dodge
// mashThreshold times before the deadline. Only fresh dodge edges count
// (a held button counts zero, as with every prompt); wrong presses are
// ignored, never failures. The player resolves the moment the threshold
// is reached; the deadline failing below threshold fails that player.
// QTE state is TRANSIENT and is never persisted. If the game is saved
// mid-cinematic, the cinematic restarts from its trigger boundary on
// load (a phase transition re-arms; the opening entrance re-triggers).
// That is the save/resume boundary (Section 37): no RTCINEMATIC record.
#pragma once
#include <array>
#include <cstdint>
#include "arena.h" // Input
namespace ramen {
enum class QteAction { Dodge, Confirm, DirectionLeft, DirectionRight, HoldRelease, Mash };
enum class QteState { Inactive, CinematicStart, CameraTransition, PromptPreparation, AwaitingInput, ResultAnimation, NextSequenceOrFinish, ReturnToGameplay };
// State durations in ticks (60 Hz). The prompt is visible from
// PromptPreparation onward, so the player sees the command for 15 ticks
// (0.25 s) before the deadline starts.
inline constexpr int kQteCinematicStartTicks=30;
inline constexpr int kQteCameraTransitionTicks=30;
inline constexpr int kQtePromptPreparationTicks=15;
inline constexpr int kQteResultAnimationTicks=30;
inline constexpr int kQteDisconnectTimeoutTicks=600; // 10 s suspended, then a non-lethal failure
// Window bounds in ticks. The directive's difficulty table in seconds,
// scaled +30% by Boss device verdict 2026-11-15 (every response window
// grew 30%, rounded to the nearest tick; the black-hole mash window was
// set directly to 150 ticks / 2.5 s by the same verdict):
// Tutorial 1.95-2.6 (117-156), Standard 1.3-1.95 (78-117), Advanced
// 1.04-1.56 (62-94), Extreme 0.85-1.3 (51-78). Nothing below 39 ticks
// (0.65 s) is a legal window: the device and controller cannot reliably
// support it. The cap admits the largest legal window (the tutorial
// practice prompts at 156); the mash window (150) sits under it.
inline constexpr int kQteMinWindowTicks=39;
inline constexpr int kQteMaxWindowTicks=156;
struct QtePrompt {
 QteAction action{QteAction::Dodge};
 int targetPlayer{-1}; // 0-11: one player; -1: every present player (group)
 int windowTicks{60}; // deadline once the prompt is visible
 int holdTicks{0}; // HoldRelease: ticks the hold must be maintained before release
 bool runtimeTarget{}; // the caller sets targetPlayer at trigger time (e.g. the close QTE's nearest player). Poltriumph names no target: its ending QTE is the group mash.
 bool rescueOnly{}; // M4: this prompt only runs as a rescue after the previous targeted prompt failed (see QteSequence)
 int mashThreshold{0}; // Mash: fresh dodge presses required before the deadline (must be >=1; ignored by other actions)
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
 int windowBonus{}; // Longer prompts adds this many ticks, still capped at the legal maximum
 int suspendTicks{}; // ticks the active prompt has been suspended by disconnect
 std::array<QtePlayerResult,12> results{};
 std::array<QtePrevInput,12> prev{}; // previous-tick levels of every prompt action, per player
 std::array<bool,12> holdArmed{}; // HoldRelease: the hold started after the prompt (no stale hold)
 std::array<int,12> holdTicksHeld{}; // HoldRelease: ticks held so far, per player
 std::array<int,12> mashCounts{}; // Mash: fresh dodge presses so far, per player (reset at each prompt)
 // AAA Slice 4.3: Universal Accessibility — Hold-to-Mash fills mash prompts smoothly while holding Dodge or Confirm.
 bool holdToMashEnabled{false};
 std::array<int,12> mashHoldTicks{};
 // Fresh dodge presses counted for a player on the active mash prompt.
 int mashCount(int player) const { return player>=0 && player<12?mashCounts[static_cast<std::size_t>(player)]:0; }
 bool anyFailure{};
 bool stopOnMiss{}; // Opt-in encounter rule: one miss ends the event; no rescue.
 bool disconnectTimeout{};
 bool finished{};
 std::array<bool,12> everFailed{}; // per-player: failed any prompt in this sequence (a rescue prompt's rescuer is recorded too; the caller decides what it exempts)
 std::array<bool,12> everFairFailed{}; // D3: per-player: failed a prompt WITHOUT disconnecting during it. everDisconnected resets at each prompt start, so a caller judging a multi-prompt sequence cannot tell a tainted failure from a fair one from everFailed alone; this accumulator records fair failures only, so a disconnect-tainted failure never costs a lethal outcome (H-2) while a later fair failure still does. Accumulated in ResultAnimation next to everFailed, from the same membership condition.
 std::array<bool,12> everDisconnected{}; // per-player: disconnected during the ACTIVE prompt (reset at each prompt start). Sticky across a reconnect: the caller must not apply a lethal outcome to such a player (H-2).
 std::array<bool,12> promptTargets{}; // target set of the active prompt, snapshotted when the deadline starts (PromptPreparation to AwaitingInput) and intersected with presence when the prompt resolves. ResultAnimation judges this set, so a player who joins after the deadline started is never failed for a window they never saw (Grok G-028 A-M2), and a player who joins during ResultAnimation is never failed without a prompt (L-1). A player who leaves mid-prompt is removed from the set at leave time and can never re-enter it (Grok G-033 L-A1).
 // M4 cooperative rescue: the player who may attempt a rescue if a
 // targeted prompt fails. Set with setRescuePlayer before begin(), or
 // while the sequence runs before the rescue prompt starts. -1 clears
 // (no rescue). The rescuer must be a living present player other than
 // the target; the caller picks (Session knows positions and health).
 // A rescue that succeeds MITIGATES the failure (the caller applies the
 // non-lethal outcome); it does not erase it: anyFailure stays true and
 // succeeded() stays false. The rescue never runs after a disconnect
 // timeout (that failure is already non-lethal) and never runs for a
 // group prompt failure (each player resolves independently).
 int rescuePlayer{-1};
 bool rescueAttempted{};
 bool rescueSucceeded{};
 unsigned lastPresence{}; // presence mask from the latest step()
 // The player who may attempt a rescue (0-11); -1 clears.
 void setRescuePlayer(int player) { rescuePlayer=(player>=0 && player<12)?player:-1; }
 void reset() { *this=QteSequence{}; }
 bool active() const { return state!=QteState::Inactive && !finished; }
 const QtePrompt& activePrompt() const { return prompts[static_cast<std::size_t>(current)]; }
 // The effective deadline window for a prompt: its window plus the
 // Longer prompts bonus, capped at the legal maximum. Every reader of
 // a deadline (step, the countdown, the camera, the whole-sequence
 // bound, the HUD seconds) goes through this one helper, so the bonus
 // can never move the deadline without moving its displays. With a
 // zero bonus it returns the window unchanged.
 int effectiveWindowTicks(int windowTicks) const { return std::min(kQteMaxWindowTicks,windowTicks+windowBonus); }
 // The prompt is on screen (and readable) from PromptPreparation through
 // ResultAnimation. The deadline runs only in AwaitingInput.
 bool promptVisible() const {
  return state==QteState::PromptPreparation || state==QteState::AwaitingInput || state==QteState::ResultAnimation;
 }
 int deadlineRemaining() const {
  if(state!=QteState::AwaitingInput) return 0;
  return std::max(0,effectiveWindowTicks(activePrompt().windowTicks)-ticksInPrompt);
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
  if(ps[0].rescueOnly) return false; // a rescue needs a previous prompt to rescue from
  for(int i=0;i<n;i++) {
   if(ps[static_cast<std::size_t>(i)].windowTicks<kQteMinWindowTicks || ps[static_cast<std::size_t>(i)].windowTicks>kQteMaxWindowTicks) return false;
   if(ps[static_cast<std::size_t>(i)].action==QteAction::HoldRelease && ps[static_cast<std::size_t>(i)].holdTicks>=ps[static_cast<std::size_t>(i)].windowTicks) return false;
   if(ps[static_cast<std::size_t>(i)].action==QteAction::Mash && ps[static_cast<std::size_t>(i)].mashThreshold<1) return false;
   if(ps[static_cast<std::size_t>(i)].runtimeTarget && ps[static_cast<std::size_t>(i)].targetPlayer<0) return false;
   if(!ps[static_cast<std::size_t>(i)].runtimeTarget && ps[static_cast<std::size_t>(i)].targetPlayer<-1) return false;
   if(ps[static_cast<std::size_t>(i)].targetPlayer>11) return false;
  }
  // The named rescuer is caller configuration (set with setRescuePlayer),
  // not sequence state, so it survives the reset that begin() performs.
  const int namedRescue=rescuePlayer;
  const bool holdMash=holdToMashEnabled; // accessibility config, like the rescuer
  reset();
  rescuePlayer=namedRescue;
  holdToMashEnabled=holdMash;
  for(int i=0;i<n;i++) prompts[static_cast<std::size_t>(i)]=ps[static_cast<std::size_t>(i)];
  promptCount=n;
  state=skipPrelude?QteState::PromptPreparation:QteState::CinematicStart;
  return true;
 }
 // Observe a presence change without advancing the sequence (Grok
 // G-037 L-A7): performs ONLY the L-A1 removal, so a leave-and-return
 // or occupant swap entirely while paused cannot leave a stale
 // snapshot. No state transition, no tick advancement, no other
 // effect. Called from the paused branch of step() and from
 // Session::observeCinematicPresence on renders that advance no ticks.
 void observePresence(unsigned presence) {
  if(state!=QteState::AwaitingInput) return;
  presence&=4095u;
  for(unsigned i=0;i<12;i++) if(((presence>>i)&1u)==0) promptTargets[i]=false;
 }
 void step(const std::array<Input,12>& in,unsigned presence,bool paused=false) {
  if(state==QteState::Inactive || finished) return;
  if(paused) { observePresence(presence); return; }
  presence&=4095u;
  lastPresence=presence;
  if(stateTicks<100000) ++stateTicks; // soak depth 4: saturate corrupt state ticks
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
     // before the prompt cannot resolve it (or fail it), and snapshot the
     // target set: a player who joins after this tick never saw the full
     // window and must never be failed for it (Grok G-028 A-M2). A
     // player who leaves mid-prompt is removed from the snapshot at
     // leave time (Grok G-033 L-A1). The set is frozen from here:
     // nothing refreshes it after the per-tick loop, and the per-tick
     // L-A1 removal already intersects it with presence every tick,
     // so at resolution it holds exactly the players who stayed. The
     // old resolution-time freezeTargets was the identity function
     // (Grok G-037 verdict 4, 28000-run differential fuzz) and was
     // removed; the L-A4 exit membership tests are the safety net.
     for(unsigned i=0;i<12;i++) { prev[i]={in[i].dodge,in[i].interact,in[i].x<-0.5f,in[i].x>0.5f,in[i].charge}; holdArmed[i]=!in[i].charge; holdTicksHeld[i]=0; mashCounts[i]=0; mashHoldTicks[i]=0; results[i]=QtePlayerResult{}; everDisconnected[i]=false; promptTargets[i]=isTarget(static_cast<int>(i),activePrompt(),presence); }
     ticksInPrompt=0; suspendTicks=0;
     state=QteState::AwaitingInput; stateTicks=0;
    }
    return;
   case QteState::AwaitingInput: {
    const auto& pr=activePrompt();
    bool anyTarget=false, anySuspended=false;
    for(unsigned i=0;i<12;i++) {
     // Effective targets: the deadline-start snapshot. A player who
     // joined after the deadline started is never stepped (A-M2). A
     // player who leaves mid-prompt is removed from the snapshot
     // permanently (Grok G-033 L-A1): re-stepping a returned slot
     // with a stale prev and a nearly-expired window is the same
     // unfair window as A-M2, reached through leave/return instead
     // of join, and a different human inheriting the slot must not
     // inherit the original player's snapshot.
     if(!promptTargets[i]) continue;
     if((presence&(1u<<i))==0) { promptTargets[i]=false; continue; }
     anyTarget=true;
     if(!in[i].connected) { results[i].disconnected=true; everDisconnected[i]=true; if(!results[i].responded) anySuspended=true; continue; } // A-A7: a responded disconnect does not suspend the prompt (no 600-tick stall); everDisconnected still applies
     results[i].disconnected=false;
     if(results[i].responded) continue;
     stepPlayer(in[i],static_cast<int>(i),pr);
    }
    bool allResponded=true;
    for(unsigned i=0;i<12;i++) if(promptTargets[i] && (presence&(1u<<i))!=0 && !results[i].responded) allResponded=false;
    if(!anyTarget) { // no living target (everyone disconnected or absent): fail safe, non-lethal
     anyFailure=true; disconnectTimeout=true; state=QteState::ResultAnimation; stateTicks=0; return;
    }
    if(anySuspended) {
     if(suspendTicks<100000) ++suspendTicks; // soak depth 4
     if(suspendTicks>kQteDisconnectTimeoutTicks) {
      for(unsigned i=0;i<12;i++) if(promptTargets[i] && (presence&(1u<<i))!=0 && !results[i].responded) { results[i].responded=true; results[i].success=false; }
      anyFailure=true; disconnectTimeout=true; state=QteState::ResultAnimation; stateTicks=0;
     }
     return; // the deadline does not advance while suspended
    }
    if(stopOnMiss && pr.targetPlayer>=0 && anyFailure) {state=QteState::ResultAnimation;stateTicks=0;return;}
    if(ticksInPrompt<100000) ++ticksInPrompt; // soak depth 4
    if(allResponded) { state=QteState::ResultAnimation; stateTicks=0; return; }
    const int window=effectiveWindowTicks(pr.windowTicks);
    if(ticksInPrompt>=window) {
     for(unsigned i=0;i<12;i++) if(promptTargets[i] && (presence&(1u<<i))!=0 && !results[i].responded) { results[i].responded=true; results[i].success=false; }
     anyFailure=true; state=QteState::ResultAnimation; stateTicks=0;
    }
    return;
   }
   case QteState::ResultAnimation:
    if(stateTicks>=kQteResultAnimationTicks) {
     // Did the just-finished prompt fail? results[] still holds it.
     // A disconnect timeout is a failure of the just-finished prompt
     // even when the frozen set is empty (Grok G-033 A-A2): without
     // this, a rescueOnly prompt whose only target left mid-prompt
     // would record a rescue success nobody attempted. The other two
     // readers of justFailed are unaffected: the rescue-skip decision
     // ANDs with !disconnectTimeout, and the stopOnMiss early return
     // converges to the same terminal state in the same tick for every
     // production sequence (all stopOnMiss defs have at most two
     // prompts, and a rescue prompt runs only when no timeout fired;
     // audit 2026-11-12, pinned by the full gate).
     const bool justFailed=promptFailed() || disconnectTimeout;
     // Record per-player failures across the whole sequence, so a caller
     // can tell which players failed any prompt (the Phoenix ring
     // exemption uses this: a player must succeed every prompt to dodge
     // the ring; results[] alone only holds the last prompt). D3: the
     // fair-failure accumulator records the same failures except those
     // tainted by a disconnect during the prompt, so the lethal-outcome
     // callers can distinguish them after everDisconnected resets.
     for(unsigned i=0;i<12;i++) if(promptTargets[i] && (!stopOnMiss || results[i].responded) && !results[i].success) { everFailed[i]=true; if(!everDisconnected[i]) everFairFailed[i]=true; }
     if(prompts[static_cast<std::size_t>(current)].rescueOnly && !justFailed) rescueSucceeded=true;
     // Advance past rescue-only prompts that should not run. A rescue
     // runs only when the just-finished prompt was a targeted prompt
     // that failed (not a group failure, not a disconnect timeout, not
     // a rescue prompt itself failing) and a rescuer is named.
     const bool justTargeted=prompts[static_cast<std::size_t>(current)].targetPlayer>=0;
     const bool justWasRescue=prompts[static_cast<std::size_t>(current)].rescueOnly;
     bool survivor=false;
     for(unsigned i=0;i<12;i++)if((lastPresence&(1u<<i)) && !everFailed[i])survivor=true;
     if(stopOnMiss && ((justFailed && justTargeted) || !survivor)) {state=QteState::ReturnToGameplay;stateTicks=0;return;}
     int next=current+1;
     while(next<promptCount && prompts[static_cast<std::size_t>(next)].rescueOnly) {
      if(justFailed && justTargeted && !justWasRescue && !disconnectTimeout && rescuePlayer>=0) break; // the rescue runs
      ++next; // skip this rescue prompt
     }
     if(next>=promptCount) {
      state=QteState::ReturnToGameplay; stateTicks=0;
     } else {
      current=next;
      if(prompts[static_cast<std::size_t>(current)].rescueOnly) { prompts[static_cast<std::size_t>(current)].targetPlayer=rescuePlayer; rescueAttempted=true; }
      state=QteState::PromptPreparation; stateTicks=0; // the camera is already placed; next prompt follows directly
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
   case QteAction::Mash: return "MASH DODGE!";
  }
  return "";
 }
 private:
 bool isTarget(int player,const QtePrompt& pr,unsigned presence) const {
  if(stopOnMiss && everFailed[static_cast<unsigned>(player)])return false;
  if((presence&(1u<<static_cast<unsigned>(player)))==0) return false;
  return pr.targetPlayer<0 || pr.targetPlayer==player;
 }
 // Whether the just-finished prompt failed, from its recorded
 // per-player results. VALID ONLY at the end of ResultAnimation:
 // results[] still holds the just-finished prompt and promptTargets
 // is frozen there; during AwaitingInput results are incomplete and
 // the set is not yet frozen, so this must not be called there.
 // Judges the snapshotted target set, not the latest presence mask,
 // so a player who joined during ResultAnimation cannot fail a
 // prompt they never saw (L-1).
 bool promptFailed() const {
  for(unsigned i=0;i<12;i++) if(promptTargets[i] && !results[i].success) return true;
  return false;
 }
 // One player's input for one tick of the active prompt. A fresh press of
 // the required action succeeds; a fresh press of any other prompt action
 // fails that player immediately. EXCEPTION: mash prompts count fresh
 // dodge edges toward a threshold and ignore every other press.
 // Charge/fire/collect never fail a non-HoldRelease prompt (they are not
 // prompt actions), and a button held from before the prompt never counts
 // (all edges are seeded at AwaitingInput entry).
 void stepPlayer(const Input& in,int player,const QtePrompt& pr) {
  auto& pv=prev[static_cast<std::size_t>(player)];
  const bool dodgeEdge=in.dodge && !pv.dodge;
  const bool confirmEdge=in.interact && !pv.confirm;
  const bool leftEdge=in.x<-0.5f && !pv.left;
  const bool rightEdge=in.x>0.5f && !pv.right;
  const bool chargeReleased=!in.charge && pv.charge;
  pv={in.dodge,in.interact,in.x<-0.5f,in.x>0.5f,in.charge};
  auto& r=results[static_cast<std::size_t>(player)];
  // A cancelled input (focus loss, pause, or an interrupted touch) is
  // not a deliberate release or press. Restart only the in-flight hold.
  if(in.cancel) {
   holdTicksHeld[static_cast<std::size_t>(player)]=0;
   holdArmed[static_cast<std::size_t>(player)]=!in.charge;
   mashHoldTicks[static_cast<std::size_t>(player)]=0;
   return;
  }
  if(pr.action==QteAction::Mash) {
   // Only fresh dodge edges count; wrong presses are ignored, never
   // failures. With holdToMashEnabled (accessibility), holding Dodge or
   // Confirm also increments mash progress steadily every 12 ticks.
   if(dodgeEdge && ++mashCounts[static_cast<std::size_t>(player)]>=pr.mashThreshold) { r.responded=true; r.success=true; return; }
   if(holdToMashEnabled && (in.dodge || in.interact)) {
    if(++mashHoldTicks[static_cast<std::size_t>(player)]%12==0) {
     if(++mashCounts[static_cast<std::size_t>(player)]>=pr.mashThreshold) { r.responded=true; r.success=true; }
    }
   } else {
    mashHoldTicks[static_cast<std::size_t>(player)]=0;
   }
   return;
  }
  if(pr.action==QteAction::HoldRelease) {
   const bool wasArmed=holdArmed[static_cast<std::size_t>(player)];
   if(!wasArmed && chargeReleased) holdArmed[static_cast<std::size_t>(player)]=true; // a stale hold must be released and re-pressed
   // The cap below is a saturation bound for the held-tick counter,
   // not the deadline: the only reader compares the count against
   // holdTicks, and begin() requires holdTicks < windowTicks, so the
   // hold stays reachable with or without the window bonus. The
   // deadline itself lives in step(), via effectiveWindowTicks.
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
// a bounded duration and every prompt ends at its deadline. The bound
// applies the effective window PER PROMPT: the sequence's current bonus
// is added to each prompt's window and each sum is capped separately at
// the legal maximum, matching what step() enforces prompt by prompt.
// Production re-derives the bonus from the Longer prompts flag before
// every step, so the bonus is constant across the prompts of one run.
inline int qteMaxTicks(const QteSequence& q) {
 int total=0;
 for(int i=0;i<q.promptCount;i++) total+=kQtePromptPreparationTicks+q.effectiveWindowTicks(q.prompts[static_cast<std::size_t>(i)].windowTicks)+kQteResultAnimationTicks;
 return kQteCinematicStartTicks+kQteCameraTransitionTicks+total+1;
}
} // namespace ramen

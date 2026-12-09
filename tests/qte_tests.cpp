// QTE foundation tests (Cinematic Combat and Visual Overhaul, Section 36):
// trigger conditions, deadline timing, correct/incorrect/held input,
// multi-prompt sequences, success/failure, multiplayer targeting,
// group prompts, controller disconnect, pause, termination, and the
// five-prompt Susano framework proof.
#include <iostream>
#include <string>
#include "../gameplay/qte.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void runTo(QteSequence& q,QteState want,unsigned presence=1) {
 for(int i=0;i<400 && q.state!=want;i++) q.step(idle(),presence);
 require(q.state==want,"QTE reaches the expected state");
}
static void runToFinish(QteSequence& q,unsigned presence=1) {
 for(int i=0;i<qteMaxTicks(q)+10 && !q.finished;i++) q.step(idle(),presence);
 require(q.finished,"QTE terminates");
}
int main() {
 // --- State progression and prompt visibility ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  require(q.begin(&p,1),"a one-prompt sequence begins");
  require(q.state==QteState::CinematicStart && !q.promptVisible(),"the prompt is hidden during CinematicStart");
  for(int i=0;i<30;i++) q.step(idle(),1);
  require(q.state==QteState::CameraTransition,"CinematicStart lasts 30 ticks");
  for(int i=0;i<30;i++) q.step(idle(),1);
  require(q.state==QteState::PromptPreparation && q.promptVisible(),"the prompt is visible during PromptPreparation");
  require(q.deadlineRemaining()==0,"the deadline does not run during PromptPreparation");
  for(int i=0;i<15;i++) q.step(idle(),1);
  require(q.state==QteState::AwaitingInput && q.deadlineRemaining()==60,"the deadline starts at the full window once the prompt is visible");
 }
 // --- Deadline timing: no resolve before the window ends, failure at it ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  for(int i=0;i<59;i++) q.step(idle(),1);
  require(q.state==QteState::AwaitingInput && q.deadlineRemaining()==1,"59 ticks in, one tick of deadline remains");
  q.step(idle(),1);
  require(q.state==QteState::ResultAnimation && q.anyFailure && !q.results[0].success,"the prompt fails exactly at its deadline");
  runToFinish(q);
  require(q.failed(),"an unanswered prompt finishes as a failure");
 }
 // --- Correct input resolves success ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto in=idle(); in[0].dodge=true; q.step(in,1);
  require(q.results[0].responded && q.results[0].success,"a fresh dodge press succeeds");
  require(q.state==QteState::ResultAnimation,"success moves to ResultAnimation");
  runToFinish(q);
  require(q.succeeded(),"a resolved prompt finishes as a success");
 }
 // --- Incorrect input fails immediately ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto in=idle(); in[0].interact=true; q.step(in,1); // Confirm when Dodge was required
  require(q.results[0].responded && !q.results[0].success && q.anyFailure,"a fresh Confirm press during a Dodge prompt fails");
 }
 // --- A button held from before the prompt does not count ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1);
  auto held=idle(); held[0].dodge=true;
  for(int i=0;i<200 && q.state!=QteState::AwaitingInput;i++) q.step(held,1);
  require(q.state==QteState::AwaitingInput,"the prompt opens while Dodge is held");
  for(int i=0;i<10;i++) q.step(held,1);
  require(!q.results[0].responded,"a Dodge held from before the prompt does not resolve it");
  // Release and press again: now it counts.
  auto released=idle(); q.step(released,1);
  auto press=idle(); press[0].dodge=true; q.step(press,1);
  require(q.results[0].success,"release and re-press resolves the prompt");
 }
 // --- A wrong button held from before the prompt does not fail it ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1);
  auto held=idle(); held[0].interact=true; // Confirm held from before
  for(int i=0;i<200 && q.state!=QteState::AwaitingInput;i++) q.step(held,1);
  for(int i=0;i<10;i++) q.step(held,1);
  require(!q.results[0].responded,"a Confirm held from before the prompt does not fail it");
 }
 // --- Direction prompts ---
 {
  QteSequence q; QtePrompt p{QteAction::DirectionLeft,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto right=idle(); right[0].x=1.f; q.step(right,1);
  require(q.results[0].responded && !q.results[0].success,"dodging right when left was required fails");
  QteSequence q2; q2.begin(&p,1); runTo(q2,QteState::AwaitingInput);
  auto left=idle(); left[0].x=-1.f; q2.step(left,1);
  require(q2.results[0].success,"dodging left succeeds");
 }
 // --- HoldRelease: hold, then release ---
 {
  QtePrompt p{QteAction::HoldRelease,-1,60,30,false};
  QteSequence q; q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto hold=idle(); hold[0].charge=true;
  for(int i=0;i<30;i++) q.step(hold,1);
  q.step(idle(),1); // release after 30 held ticks
  require(q.results[0].responded && q.results[0].success,"holding 30 ticks then releasing succeeds");
  QteSequence q2; q2.begin(&p,1); runTo(q2,QteState::AwaitingInput);
  for(int i=0;i<10;i++) q2.step(hold,1);
  q2.step(idle(),1); // release after only 10 held ticks
  require(q2.results[0].responded && !q2.results[0].success,"releasing after 10 ticks fails the 30-tick hold");
  // A stale hold (held from before the prompt) must be released and re-pressed.
  QteSequence q3; q3.begin(&p,1);
  for(int i=0;i<200 && q3.state!=QteState::AwaitingInput;i++) q3.step(hold,1);
  for(int i=0;i<5;i++) q3.step(hold,1); // the stale hold is still down; the window is only 60 ticks, so keep the dance short
  require(!q3.results[0].responded,"a stale hold does not count toward the hold");
  q3.step(idle(),1); // release the stale hold: now armed
  for(int i=0;i<30;i++) q3.step(hold,1);
  q3.step(idle(),1);
  require(q3.results[0].success,"release, re-press, hold, release succeeds");

  QtePrompt cancelPrompt{QteAction::HoldRelease,-1,100,30,false};
  QteSequence q4; q4.begin(&cancelPrompt,1); runTo(q4,QteState::AwaitingInput);
  for(int i=0;i<30;i++) q4.step(hold,1);
  auto cancelled=idle(); cancelled[0].cancel=true;
  q4.step(cancelled,1);
  require(!q4.results[0].responded,"cancelling a completed hold does not count as a release");
  for(int i=0;i<30;i++) q4.step(hold,1);
  q4.step(idle(),1);
  require(q4.results[0].success,"a fresh hold after cancellation can succeed");
 }
 // --- Multi-prompt sequences ---
 {
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,-1,60,0,false},{QteAction::Confirm,-1,57,0,false}};
  q.begin(ps,2); runTo(q,QteState::AwaitingInput);
  auto d=idle(); d[0].dodge=true; q.step(d,1);
  require(q.current==0 && q.state==QteState::ResultAnimation,"the first prompt resolves");
  runTo(q,QteState::PromptPreparation); // second prompt follows directly (camera already placed)
  require(q.current==1,"the sequence advances to the second prompt");
  runTo(q,QteState::AwaitingInput);
  auto c=idle(); c[0].interact=true; q.step(c,1);
  require(q.results[0].success,"the second prompt resolves on Confirm");
  runToFinish(q);
  require(q.succeeded(),"a two-prompt sequence finishes as a success when both resolve");
 }
 // --- Targeted prompts: only the target's input counts ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,1,60,0,false}; // Player 2
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,15);
  auto p0=idle(); p0[0].dodge=true; q.step(p0,15);
  require(!q.results[0].responded && !q.anyFailure,"Player 1 pressing Dodge does not resolve Player 2's prompt");
  auto p0w=idle(); p0w[0].interact=true; q.step(p0w,15);
  require(!q.anyFailure,"Player 1 pressing Confirm does not fail Player 2's prompt");
  auto p1=idle(); p1[1].dodge=true; q.step(p1,15);
  require(q.results[1].success,"Player 2's own Dodge press succeeds");
 }
 // --- Group prompts: every present player resolves independently ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3); // players 0 and 1 present
  auto d0=idle(); d0[0].dodge=true; q.step(d0,3);
  require(q.results[0].success && !q.results[1].responded,"Player 1's success does not resolve Player 2");
  require(q.state==QteState::AwaitingInput,"the prompt waits for the remaining player");
  runToFinish(q,3);
  require(q.failed() && q.results[1].responded && !q.results[1].success,"the silent player fails at the deadline; the group fails");
  require(q.results[0].success,"the successful player's result is kept");
 }
 // --- Controller disconnect suspends the deadline; reconnect resumes ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto gone=idle(); gone[0].connected=false;
  for(int i=0;i<100;i++) q.step(gone,1);
  require(q.state==QteState::AwaitingInput && q.ticksInPrompt==0,"a disconnected target freezes the deadline");
  require(q.results[0].disconnected,"the disconnect is recorded");
  auto back=idle(); back[0].dodge=true; q.step(back,1);
  require(q.results[0].success,"reconnecting and pressing resolves the prompt");
 }
 // --- Disconnect timeout: a 10 s suspend ends non-lethally ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto gone=idle(); gone[0].connected=false;
  for(int i=0;i<kQteDisconnectTimeoutTicks+5;i++) q.step(gone,1);
  require(q.disconnectTimeout && q.anyFailure,"a 10 s disconnect ends the prompt as a disconnect timeout");
  require(q.state==QteState::ResultAnimation,"the timeout moves to ResultAnimation, never a softlock");
  runToFinish(q);
  require(q.failed(),"the timeout finishes as a failure the caller must treat as non-lethal");
 }
 // --- Pause freezes everything ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1);
  for(int i=0;i<100;i++) q.step(idle(),1,true); // paused
  require(q.state==QteState::CinematicStart && q.stateTicks==0,"a paused QTE does not advance at all");
  runTo(q,QteState::AwaitingInput);
  const int before=q.ticksInPrompt;
  for(int i=0;i<50;i++) q.step(idle(),1,true);
  require(q.ticksInPrompt==before,"a paused deadline does not advance");
 }
 // --- Termination is bounded, and begin() rejects broken definitions ---
 {
  QtePrompt badWindow{QteAction::Dodge,-1,20,0,false};
  QteSequence q; require(!q.begin(&badWindow,1),"a 20-tick window is rejected (below the 39-tick floor)");
  QtePrompt badWindow2{QteAction::Dodge,-1,200,0,false};
  require(!q.begin(&badWindow2,1),"a 200-tick window is rejected (above the 156-tick cap)");
  QtePrompt unsetTarget{QteAction::Dodge,-1,60,0,true};
  require(!q.begin(&unsetTarget,1),"a runtime target left unset is rejected");
  require(!q.begin(nullptr,0),"zero prompts is rejected");
  QtePrompt ps[2]={{QteAction::Dodge,-1,60,0,false},{QteAction::Confirm,-1,57,0,false}};
  q.begin(ps,2);
  int steps=0; while(!q.finished && steps<qteMaxTicks(q)+10) { q.step(idle(),1); ++steps; }
  require(q.finished && steps<=qteMaxTicks(q),"an unanswered two-prompt sequence terminates within its bound");
 }
 // --- Five-prompt sequences work (the Susano framework proof) ---
 {
  QteSequence q; QtePrompt ps[5]={
   {QteAction::Dodge,-1,60,0,false},{QteAction::Confirm,-1,60,0,false},
   {QteAction::DirectionLeft,-1,60,0,false},{QteAction::HoldRelease,-1,60,30,false},
   {QteAction::Dodge,-1,60,0,false}};
  require(q.begin(ps,5),"a five-prompt sequence begins (five Susano stages)");
  int steps=0; while(!q.finished && steps<qteMaxTicks(q)+10) { q.step(idle(),1); ++steps; }
  require(q.finished && steps<=qteMaxTicks(q),"an unanswered five-prompt sequence terminates within its bound");
 }
 // --- Cooperative rescue (M4, Section 12) ---
 // A targeted Dodge for Player 2, then a rescue Confirm for Player 3.
 {
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,1,60,0,false,false},{QteAction::Confirm,-1,45,0,false,true}};
  q.setRescuePlayer(2);
  require(q.begin(ps,2),"a sequence with a rescue prompt begins");
  runTo(q,QteState::AwaitingInput,15);
  runToFinish(q,15); // no input: the target fails at the deadline
  require(q.failed() && q.rescueAttempted,"a targeted failure triggers the rescue prompt");
  require(q.rescueSucceeded==false,"an unanswered rescue does not succeed");
  // The rescue ran and failed: the original failure stands.
  require(q.anyFailure,"the target's failure stands after a failed rescue");
 }
 {
  // The rescuer succeeds: the failure is mitigated, not erased.
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,1,60,0,false,false},{QteAction::Confirm,-1,45,0,false,true}};
  q.setRescuePlayer(2);
  q.begin(ps,2); runTo(q,QteState::AwaitingInput,15);
  for(int i=0;i<60;i++) q.step(idle(),15); // the target fails at the deadline
  require(q.state==QteState::ResultAnimation,"the failed prompt shows its result");
  runTo(q,QteState::AwaitingInput,15); // the rescue prompt opens for Player 3
  require(q.current==1 && q.activePrompt().targetPlayer==2,"the rescue prompt targets the named rescuer");
  auto c=idle(); c[2].interact=true; q.step(c,15);
  require(q.results[2].success,"the rescuer's Confirm press succeeds");
  runToFinish(q,15);
  require(q.rescueSucceeded && q.anyFailure && !q.succeeded(),"a successful rescue mitigates the failure without erasing it");
 }
 {
  // The rescue is skipped when the target succeeds.
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,1,60,0,false,false},{QteAction::Confirm,-1,45,0,false,true}};
  q.setRescuePlayer(2);
  q.begin(ps,2); runTo(q,QteState::AwaitingInput,15);
  auto d=idle(); d[1].dodge=true; q.step(d,15);
  runToFinish(q,15);
  require(q.succeeded() && !q.rescueAttempted,"a successful target skips the rescue entirely");
 }
 {
  // The rescue is skipped when no rescuer is named.
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,1,60,0,false,false},{QteAction::Confirm,-1,45,0,false,true}};
  q.begin(ps,2); runTo(q,QteState::AwaitingInput,15);
  runToFinish(q,15);
  require(q.failed() && !q.rescueAttempted,"a targeted failure with no named rescuer skips the rescue");
 }
 {
  // A group failure never triggers a rescue.
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,-1,60,0,false,false},{QteAction::Confirm,-1,45,0,false,true}};
  q.setRescuePlayer(2);
  q.begin(ps,2); runTo(q,QteState::AwaitingInput,3);
  auto d0=idle(); d0[0].dodge=true; q.step(d0,3); // Player 1 dodges, Player 2 does not
  runToFinish(q,3);
  require(q.failed() && !q.rescueAttempted,"a group failure never triggers a rescue");
 }
 {
  // No rescue after a disconnect timeout (that failure is already non-lethal).
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,1,60,0,false,false},{QteAction::Confirm,-1,45,0,false,true}};
  q.setRescuePlayer(2);
  q.begin(ps,2); runTo(q,QteState::AwaitingInput,15);
  auto gone=idle(); gone[1].connected=false;
  for(int i=0;i<kQteDisconnectTimeoutTicks+5;i++) q.step(gone,15);
  runToFinish(q,15);
  require(q.disconnectTimeout && !q.rescueAttempted,"a disconnect timeout never triggers a rescue");
 }
 {
  // The failed target's input is ignored during the rescue prompt.
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,1,60,0,false,false},{QteAction::Confirm,-1,45,0,false,true}};
  q.setRescuePlayer(2);
  q.begin(ps,2); runTo(q,QteState::AwaitingInput,15);
  for(int i=0;i<60;i++) q.step(idle(),15); // the target fails
  runTo(q,QteState::AwaitingInput,15); // the rescue prompt opens
  auto targetPress=idle(); targetPress[1].interact=true; q.step(targetPress,15);
  require(!q.results[1].responded,"the failed target cannot resolve the rescue prompt");
  auto rescuePress=idle(); rescuePress[2].interact=true; q.step(rescuePress,15);
  require(q.results[2].success,"the rescuer resolves the rescue prompt");
  runToFinish(q,15);
  require(q.rescueSucceeded,"the rescue succeeds after the target's ignored press");
 }
 {
  // begin() rejects a rescue-only first prompt.
  QteSequence q; QtePrompt bad{QteAction::Confirm,-1,45,0,false,true};
  require(!q.begin(&bad,1),"a rescue-only first prompt is rejected");
 }
 // --- Mash prompts (the BlackHole void escape): count fresh dodge edges ---
 // A press is one tick down plus one tick released: the release tick makes
 // the next press a fresh edge.
 auto mashPresses=[&](QteSequence& q,int n,unsigned presence=1,int player=0) {
  for(int i=0;i<n;i++) {
   auto press=idle(); press[static_cast<std::size_t>(player)].dodge=true; q.step(press,presence);
   q.step(idle(),presence);
  }
 };
 {
  QteSequence q; QtePrompt p{QteAction::Mash,-1,60,0,false,false,3};
  require(q.begin(&p,1),"a mash prompt with a threshold begins");
  runTo(q,QteState::AwaitingInput);
  mashPresses(q,2);
  require(!q.results[0].responded && q.mashCount(0)==2,"two presses count but do not resolve a threshold-3 mash");
  mashPresses(q,1);
  require(q.results[0].responded && q.results[0].success,"the third press resolves the mash immediately");
  require(q.state==QteState::ResultAnimation,"resolving the only target ends the prompt");
  runToFinish(q);
  require(q.succeeded(),"a completed mash finishes as a success");
 }
 {
  // Holding Dodge counts only the initial press: no repeat counting.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,60,0,false,false,3};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto held=idle(); held[0].dodge=true;
  for(int i=0;i<30;i++) q.step(held,1);
  require(q.mashCount(0)==1 && !q.results[0].responded,"holding Dodge for 30 ticks counts exactly one press");
  q.step(idle(),1); // release
  mashPresses(q,2);
  require(q.results[0].success,"release and re-press counts after a hold");
 }
 {
  // Wrong presses are ignored, never failures, on mash prompts only.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,60,0,false,false,3};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto wrong=idle(); wrong[0].interact=true; q.step(wrong,1);
  require(!q.results[0].responded && !q.anyFailure,"a Confirm press during a mash prompt neither resolves nor fails");
  auto left=idle(); left[0].x=-1.f; q.step(left,1);
  auto right=idle(); right[0].x=1.f; q.step(right,1);
  require(!q.results[0].responded && !q.anyFailure,"direction presses during a mash prompt are ignored too");
  mashPresses(q,3);
  require(q.results[0].success && !q.anyFailure,"the mash still succeeds after ignored wrong presses");
  // The strict rule still applies to ordinary prompts.
  QteSequence strict; QtePrompt d{QteAction::Dodge,-1,60,0,false};
  strict.begin(&d,1); runTo(strict,QteState::AwaitingInput);
  strict.step(wrong,1);
  require(strict.results[0].responded && !strict.results[0].success,"a Confirm press during a Dodge prompt still fails immediately");
 }
 {
  // Threshold boundary: 11 of 12 fails at the deadline, 12 succeeds.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,90,0,false,false,12};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  mashPresses(q,11);
  require(!q.results[0].responded && q.mashCount(0)==11,"eleven presses leave a threshold-12 mash unresolved");
  runToFinish(q);
  require(q.failed() && !q.results[0].success,"eleven of twelve fails at the deadline");
  QteSequence q2; q2.begin(&p,1); runTo(q2,QteState::AwaitingInput);
  mashPresses(q2,12);
  require(q2.results[0].success,"twelve presses resolve the mash");
 }
 {
  // Per-player independence: one player mashes out, the other does not.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,60,0,false,false,3};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  mashPresses(q,3,3,0);
  require(q.results[0].success && !q.results[1].responded,"Player 1's completed mash does not resolve Player 2");
  require(q.state==QteState::AwaitingInput,"the prompt waits for the remaining player");
  runToFinish(q,3);
  require(q.failed() && !q.results[1].success && q.results[0].success,"the silent player fails at the deadline; the successful result is kept");
  require(!q.everFailed[0] && q.everFailed[1],"everFailed records exactly the player who failed");
 }
 {
  // Deadline-start snapshot (Grok G-028 A-M2): a player who joins at
  // tick 88 of a 90-tick mash window is not a target and is never
  // failed, even though only 2 ticks remain for 12 presses. The
  // snapshot is taken when the deadline starts, not refreshed.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,90,0,false,false,12};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  require(q.promptTargets[0] && !q.promptTargets[1],"the snapshot holds only the players present when the deadline started");
  for(int i=0;i<88;i++) q.step(idle(),1);
  require(q.ticksInPrompt==88,"the deadline runs 88 ticks before the join");
  auto joinPress=idle(); joinPress[1].dodge=true; q.step(joinPress,3); // tick 89: the joiner presses
  require(q.mashCount(1)==0,"the joiner's press is never counted: they were never a target");
  runToFinish(q,3);
  require(q.promptTargets[0] && !q.promptTargets[1],"the joiner never enters the frozen target set");
  require(q.everFailed[0] && !q.everFailed[1],"only the original silent player fails; the joiner is not failed");
 }
 {
  // Leaving mid-prompt is not judged: the frozen set intersects the
  // snapshot with presence at resolution, so a player who left during
  // the prompt is not failed for it.
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  for(int i=0;i<10;i++) q.step(idle(),3);
  runToFinish(q,1); // Player 2 leaves at tick 10 and stays gone
  require(q.everFailed[0] && !q.everFailed[1],"only the player present at resolution fails; the leaver is not judged");
 }
 {
  // Leave and return (Grok G-033 L-A1): a player who leaves at tick
  // 10 and returns at tick 88 of a 90-tick mash window is removed
  // from the snapshot at leave time and never re-stepped: no presses
  // counted, no failure for the 2-tick leftover window.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,90,0,false,false,12};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  for(int i=0;i<10;i++) q.step(idle(),3);
  require(q.promptTargets[1],"the leaver is in the snapshot before leaving");
  for(int i=0;i<78;i++) q.step(idle(),1); // Player 2 gone from tick 10 to tick 88
  require(!q.promptTargets[1],"leaving mid-prompt removes the slot from the snapshot permanently");
  require(q.ticksInPrompt==88,"the deadline runs 88 ticks before the return");
  auto ret=idle(); ret[1].dodge=true; q.step(ret,3); // tick 89: the returner presses
  require(q.mashCount(1)==0,"the returner's press is never counted: the slot left the snapshot");
  runToFinish(q,3);
  require(q.everFailed[0] && !q.everFailed[1],"only the original silent player fails; the returner is not failed");
 }
 {
  // Slot inheritance (G-033 L-A1, second consequence): a new
  // occupant of a vacated slot must not inherit the original
  // player's snapshot or stale prev. The original player leaves; a
  // new occupant joins the same slot and presses Confirm during a
  // Dodge prompt: the press is not judged against the old snapshot.
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  for(int i=0;i<10;i++) q.step(idle(),3);
  for(int i=0;i<5;i++) q.step(idle(),1); // slot 1 vacated
  require(!q.promptTargets[1],"the vacated slot left the snapshot");
  auto wrong=idle(); wrong[1].interact=true; q.step(wrong,3); // new occupant presses Confirm
  require(!q.results[1].responded && !q.anyFailure,"the new occupant's press is not judged against the old snapshot");
  runToFinish(q,3);
  require(q.everFailed[0] && !q.everFailed[1],"only the original silent player fails; the new occupant is not failed");
 }
 {
  // A rescue nobody attempted does not succeed (Grok G-033 A-A2):
  // the rescuer leaves mid-rescue-prompt, so the prompt ends with an
  // empty frozen set and a disconnect timeout. The rescue must not
  // be recorded as a success.
  QteSequence q; QtePrompt ps[2]={{QteAction::Dodge,1,60,0,false,false},{QteAction::Confirm,-1,45,0,false,true}};
  q.setRescuePlayer(2);
  q.begin(ps,2); runTo(q,QteState::AwaitingInput,15);
  for(int i=0;i<60;i++) q.step(idle(),15); // the target fails at the deadline
  runTo(q,QteState::AwaitingInput,15); // the rescue prompt opens for Player 3
  require(q.current==1 && q.activePrompt().targetPlayer==2,"the rescue prompt targets the named rescuer");
  q.step(idle(),11); // the rescuer leaves: presence without bit 2
  require(q.state==QteState::ResultAnimation && q.disconnectTimeout,"the vacated rescue prompt ends as a disconnect timeout");
  runToFinish(q,11);
  require(q.rescueAttempted && !q.rescueSucceeded,"a rescue nobody attempted is not recorded as a success");
  require(q.failed(),"the sequence still finishes as a failure");
 }
 {
  // Exit (1) !anyTarget membership (G-033 L-A4): every target leaves
  // mid-prompt, so the prompt ends with an empty judged set and a
  // disconnect timeout; nobody is failed, and a player who joins
  // during ResultAnimation never enters the set.
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  for(int i=0;i<10;i++) q.step(idle(),3);
  q.step(idle(),0); // everyone leaves
  require(q.state==QteState::ResultAnimation && q.disconnectTimeout,"no living target ends the prompt as a disconnect timeout");
  require(!q.promptTargets[0] && !q.promptTargets[1],"the judged set is empty when every target left");
  q.step(idle(),4); // a new player joins during ResultAnimation
  runToFinish(q,4);
  require(!q.everFailed[0] && !q.everFailed[1] && !q.everFailed[2],"nobody is failed when every target left, including the ResultAnimation joiner");
 }
 {
  // Exit (2) suspend-timeout membership (G-033 L-A4): one target
  // disconnects and suspends the prompt past the timeout while the
  // other target left mid-prompt. Only the suspended target is
  // judged; the leaver is not.
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  for(int i=0;i<10;i++) q.step(idle(),3);
  auto gone=idle(); gone[0].connected=false;
  for(int i=0;i<kQteDisconnectTimeoutTicks+5;i++) q.step(gone,1); // P1 left; P0 suspended
  require(q.state==QteState::ResultAnimation && q.disconnectTimeout,"the suspend timeout ends the prompt");
  require(q.promptTargets[0] && !q.promptTargets[1],"the judged set holds the suspended target, not the leaver");
  runToFinish(q,1);
  require(q.everFailed[0] && !q.everFailed[1],"only the suspended target fails; the leaver is not judged");
 }
 {
  // Exit (3) stopOnMiss membership (G-033 L-A4): a targeted prompt
  // under stopOnMiss ends the moment the target misses. The
  // non-target present player is never in the set, and a player who
  // joins during ResultAnimation never enters it.
  QteSequence q; QtePrompt p{QteAction::Dodge,0,60,0,false};
  q.begin(&p,1); q.stopOnMiss=true; runTo(q,QteState::AwaitingInput,3);
  require(q.promptTargets[0] && !q.promptTargets[1],"a targeted prompt snapshots only its target");
  auto wrong=idle(); wrong[0].interact=true; q.step(wrong,3); // the target presses Confirm: immediate miss
  require(q.state==QteState::ResultAnimation,"a stopOnMiss miss ends the prompt at once");
  require(q.promptTargets[0] && !q.promptTargets[1],"the judged set still holds only the target");
  q.step(idle(),7); // a third player joins during ResultAnimation
  runToFinish(q,7);
  require(q.everFailed[0] && !q.everFailed[1] && !q.everFailed[2],"only the missing target fails");
 }
 {
  // Exit (4) allResponded membership (G-033 L-A4): one target
  // responds and leaves; the remaining target responds, so the
  // prompt resolves before the deadline with the leaver out of the
  // judged set and the successful result kept.
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  auto one=idle(); one[1].dodge=true; q.step(one,3); // P1 resolves
  require(q.results[1].success,"the first target resolves");
  q.step(idle(),1); // P1 leaves before resolution
  require(!q.promptTargets[1],"the leaver is out of the snapshot before resolution");
  auto zero=idle(); zero[0].dodge=true; q.step(zero,1); // P0 resolves
  require(q.state==QteState::ResultAnimation && q.ticksInPrompt<60,"allResponded resolves before the deadline");
  runToFinish(q,1);
  require(q.succeeded() && !q.everFailed[0] && !q.everFailed[1],"the prompt succeeds with nobody failed");
 }
 {
  // A press held from before the prompt counts zero, even across the
  // PromptPreparation boundary: edges are seeded at AwaitingInput entry.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,60,0,false,false,2};
  q.begin(&p,1);
  auto held=idle(); held[0].dodge=true;
  for(int i=0;i<200 && q.state!=QteState::AwaitingInput;i++) q.step(held,1);
  require(q.state==QteState::AwaitingInput,"the prompt opens while Dodge is held");
  for(int i=0;i<10;i++) q.step(held,1);
  require(q.mashCount(0)==0,"a Dodge held from before the prompt counts zero");
  q.step(idle(),1);
  mashPresses(q,2);
  require(q.results[0].success,"release and re-press counts");
 }
 {
  // Disconnect suspends the mash deadline and preserves the count.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,60,0,false,false,3};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  mashPresses(q,1);
  const int frozen=q.ticksInPrompt;
  auto gone=idle(); gone[0].connected=false;
  for(int i=0;i<100;i++) q.step(gone,1);
  require(q.ticksInPrompt==frozen && q.mashCount(0)==1,"a disconnect freezes the mash deadline and keeps the count");
  q.step(idle(),1); // reconnect (release tick first: the held state was never down)
  mashPresses(q,2);
  require(q.results[0].success,"reconnecting and finishing the mash succeeds");
 }
 {
  // Disconnect timeout on a mash prompt ends as a non-lethal failure.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,60,0,false,false,3};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  auto gone=idle(); gone[0].connected=false;
  for(int i=0;i<kQteDisconnectTimeoutTicks+5;i++) q.step(gone,1);
  require(q.disconnectTimeout && q.anyFailure,"a 10 s disconnect ends the mash prompt as a disconnect timeout");
  runToFinish(q);
  require(q.failed(),"the timeout finishes as a failure the caller must treat as non-lethal");
 }
 {
  // Pause freezes a mash deadline.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,60,0,false,false,3};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput);
  mashPresses(q,1);
  const int before=q.ticksInPrompt;
  for(int i=0;i<50;i++) q.step(idle(),1,true);
  require(q.ticksInPrompt==before && q.mashCount(0)==1,"a paused mash deadline and count do not advance");
 }
 {
  // begin() rejects a mash prompt without a threshold; counts reset
  // between prompts in a multi-prompt sequence.
  QteSequence q; QtePrompt bad{QteAction::Mash,-1,60,0,false,false,0};
  require(!q.begin(&bad,1),"a mash prompt with threshold 0 is rejected");
  QtePrompt ps[2]={{QteAction::Mash,-1,60,0,false,false,2},{QteAction::Mash,-1,60,0,false,false,2}};
  require(q.begin(ps,2),"a two-mash sequence begins");
  runTo(q,QteState::AwaitingInput);
  mashPresses(q,2);
  require(q.results[0].success,"the first mash resolves");
  runTo(q,QteState::AwaitingInput);
  require(q.current==1 && q.mashCount(0)==0,"the second mash starts at zero presses");
  mashPresses(q,2);
  runToFinish(q);
  require(q.succeeded(),"both mashes resolve the sequence");
 }
 {
  // L-A7 pause probe (Grok G-037): a slot absent for 300 paused
  // steps, then present, is removed from the snapshot. The paused
  // branch observes presence without advancing anything.
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  require(q.promptTargets[0] && q.promptTargets[1],"both targets are snapshotted at the deadline start");
  const int frozen=q.ticksInPrompt;
  for(int i=0;i<300;i++) q.step(idle(),1,true); // paused; P1 absent
  require(q.state==QteState::AwaitingInput && q.ticksInPrompt==frozen,"300 paused steps advance nothing");
  require(q.promptTargets[0] && !q.promptTargets[1],"the paused absence removes the slot from the snapshot");
  q.step(idle(),3); // P1 returns on a live tick
  require(!q.promptTargets[1],"the removal is permanent within the prompt: the returner is not re-judged");
  runToFinish(q,3);
  require(q.failed() && q.everFailed[0] && !q.everFailed[1],"the returner is never failed; the silent target is");
 }
 {
  // observePresence is removal-only: it never advances state, never
  // adds a target, and is a no-op outside AwaitingInput.
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1);
  q.observePresence(0);
  require(q.state==QteState::CinematicStart && q.stateTicks==0,"observePresence is a no-op before the prompt opens");
  runTo(q,QteState::AwaitingInput,1);
  const int frozen=q.ticksInPrompt;
  q.observePresence(15);
  require(q.promptTargets[0] && !q.promptTargets[1] && !q.promptTargets[2] && !q.promptTargets[3],"observePresence never adds a target");
  require(q.state==QteState::AwaitingInput && q.ticksInPrompt==frozen,"observePresence never transitions state or advances the deadline");
 }
 {
  // A-A7 (Grok G-037): a player who succeeds and THEN disconnects
  // must not stall the group prompt for the 600-tick disconnect
  // timeout. The prompt resolves promptly with success.
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  q.begin(&p,1); runTo(q,QteState::AwaitingInput,3);
  auto first=idle(); first[0].dodge=true; q.step(first,3); // P0 succeeds
  require(q.results[0].success,"the first target resolves");
  auto gone=idle(); gone[0].connected=false; gone[1].dodge=true; q.step(gone,3); // P0 disconnects; P1 succeeds
  require(q.results[1].success,"the second target resolves while the first is disconnected");
  require(q.state==QteState::ResultAnimation,"the prompt resolves at once instead of stalling for the timeout");
  require(!q.disconnectTimeout,"no disconnect timeout although a target disconnected after responding");
  runToFinish(q,3);
  require(q.succeeded() && !q.failed(),"succeed-then-disconnect finishes as a success");
  require(q.everDisconnected[0],"the H-2 everDisconnected protection still records the disconnect");
 }
 // --- Longer prompts (Pixel 0.1.23): windowBonus extends the deadline, capped at the legal maximum ---
 {
  QteSequence q; QtePrompt p{QteAction::Dodge,-1,60,0,false};
  require(q.windowBonus==0,"a fresh sequence carries no window bonus");
  q.begin(&p,1);
  // begin() resets the sequence, so the bonus is applied after begin, the
  // way stepCinematic re-derives it before every step.
  q.windowBonus=30;
  runTo(q,QteState::AwaitingInput);
  for(int i=0;i<59;i++) q.step(idle(),1);
  require(q.state==QteState::AwaitingInput && q.ticksInPrompt==59,"the deadline runs 59 ticks into the bonused window");
  for(int i=0;i<30;i++) q.step(idle(),1);
  require(q.state==QteState::AwaitingInput && q.ticksInPrompt==89,"the bonus holds the prompt 29 ticks past the base window");
  q.step(idle(),1);
  require(q.state==QteState::ResultAnimation && q.anyFailure,"the prompt fails exactly at the extended deadline");
  runToFinish(q);
  require(q.failed(),"an unanswered bonused prompt finishes as a failure");
 }
 {
  // The cap: a 150-tick mash window plus 30 gains only 6 ticks, never past 156.
  QteSequence q; QtePrompt p{QteAction::Mash,-1,150,0,false}; p.mashThreshold=12;
  q.begin(&p,1);
  q.windowBonus=30; // after begin: begin() resets the sequence (see above).
  runTo(q,QteState::AwaitingInput);
  for(int i=0;i<155;i++) q.step(idle(),1);
  require(q.state==QteState::AwaitingInput && q.ticksInPrompt==155,"the capped window holds to 156 ticks");
  q.step(idle(),1);
  require(q.state==QteState::ResultAnimation && q.anyFailure,"the prompt fails exactly at the capped deadline");
  runToFinish(q);
 }
 // --- The effective window: one helper for the deadline, the countdown, and the bound ---
 {
  QtePrompt p{QteAction::Dodge,-1,60,0,false};
  QteSequence q; q.begin(&p,1);
  require(q.effectiveWindowTicks(60)==60,"with no bonus the effective window is the window");
  q.windowBonus=30; // after begin, mirroring stepCinematic
  require(q.effectiveWindowTicks(60)==90,"a 30-tick bonus extends a 60-tick window to 90");
  require(q.effectiveWindowTicks(150)==156,"the bonus caps at the legal maximum of 156");
  runTo(q,QteState::AwaitingInput);
  require(q.deadlineRemaining()==90,"the countdown starts at the effective window, not the base window");
  for(int i=0;i<59;i++) q.step(idle(),1);
  require(q.deadlineRemaining()==31,"59 ticks in, 31 ticks of the bonused deadline remain");
  for(int i=0;i<30;i++) q.step(idle(),1);
  require(q.state==QteState::AwaitingInput && q.deadlineRemaining()==1,"the countdown reaches 1 tick at the extended deadline");
  q.step(idle(),1);
  require(q.state==QteState::ResultAnimation,"the prompt fails exactly when the bonused countdown hits zero");
  runToFinish(q);
  require(q.failed(),"an unanswered bonused prompt finishes as a failure");
 }
 {
  // The cap, read through the countdown: 150 plus 30 caps at 156.
  QtePrompt p{QteAction::Mash,-1,150,0,false}; p.mashThreshold=12;
  QteSequence q; q.begin(&p,1); q.windowBonus=30;
  runTo(q,QteState::AwaitingInput);
  require(q.deadlineRemaining()==156,"the capped countdown starts at 156");
 }
 {
  // qteMaxTicks applies the effective window per prompt, each capped
  // separately: 60 ticks of prelude, then prep + effective window +
  // result per prompt, plus 1. Two 60-tick prompts: 60 + 2*(15+90+30)
  // + 1 = 331 with the bonus, 271 without it.
  QtePrompt ps[2]={{QteAction::Dodge,-1,60,0,false},{QteAction::Confirm,-1,60,0,false}};
  QteSequence q; q.begin(ps,2);
  require(qteMaxTicks(q)==271,"with no bonus the bound is the base sum, 271");
  q.windowBonus=30;
  require(qteMaxTicks(q)==331,"with the bonus the bound sums the effective window per prompt, 331");
  QtePrompt capped[2]={{QteAction::Mash,-1,150,0,false},{QteAction::Dodge,-1,60,0,false}};
  capped[0].mashThreshold=12;
  QteSequence q2; q2.begin(capped,2); q2.windowBonus=30;
  require(qteMaxTicks(q2)==397,"each prompt caps separately: 60 + (15+156+30) + (15+90+30) + 1 = 397");
  int steps=0; while(!q2.finished && steps<qteMaxTicks(q2)+10) { q2.step(idle(),1); ++steps; }
  require(q2.finished && steps<=qteMaxTicks(q2),"an unanswered bonused two-prompt sequence terminates within its bound");
 }
 {
  // HoldRelease under the bonus: the deadline extends, the hold still
  // resolves, and the held-tick counter still saturates at the base
  // window (the clamp is not the deadline; see qte.h).
  QtePrompt p{QteAction::HoldRelease,-1,60,30,false};
  QteSequence q; q.begin(&p,1); q.windowBonus=30;
  runTo(q,QteState::AwaitingInput);
  auto hold=idle(); hold[0].charge=true;
  for(int i=0;i<70;i++) q.step(hold,1); // past the base 60, inside the effective 90
  require(q.state==QteState::AwaitingInput && q.holdTicksHeld[0]==60,"the hold survives past the base window and the counter saturates at 60");
  q.step(idle(),1); // release
  require(q.results[0].responded && q.results[0].success,"releasing after a long bonused hold succeeds");
 }
 std::cout<<"qte tests: "<<checks<<" checks passed\n";
 return 0;
}

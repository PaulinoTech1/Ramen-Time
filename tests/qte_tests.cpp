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
using Inputs=std::array<Input,4>;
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
  require(!q.begin(&badWindow2,1),"a 200-tick window is rejected (above the 120-tick cap)");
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
 std::cout<<"qte tests: "<<checks<<" checks passed\n";
 return 0;
}

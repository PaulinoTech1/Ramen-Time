// Golden phase-transition cutscenes (opening fight only, Boss 2026-11-16):
// the beat runner, the skip rule, the render-phase override, the sink
// choreography, the mash ending QTE for P2 to P3, the retry re-arm, and
// the rematch exclusion. The Arena freezes while the cutscene runs;
// success exempts the player from the transition ring (30 damage, radius
// 3.0) through the existing ringDodgeMask channel.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/checkpoint.h"
#include "../gameplay/models.h"
#include "../gameplay/replay.h"
// Stack (C9-2): Session is 30624 bytes, and this file declares 68 of
// them in one main(). MSVC gives each declaration its own stack slot
// (no cross-scope reuse), so the frame totals ~2 MB and overflows the
// default 1 MB stack (0xC00000FD; the same binary with an 8 MB stack
// passes all 1025 checks). Heap-allocate every test Session behind a
// reference: use sites read unchanged, destruction still runs at scope
// end, and no test semantics change. The in-game Session is a global,
// so this was never a gameplay crash.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static void near(float got,float want,const char* what) { checks++; if(std::abs(got-want)>1e-4f) { std::cout<<"FAIL: "<<what<<" (got "<<got<<", want "<<want<<")\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void enterEntrance(Session& s) { s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=0; }
static void runToFight(Session& s,Inputs in,unsigned presence=1) {
 int ticks=0; for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(in,presence);
 require(s.opening.fightReady(),"the opening reaches the fight");
}
static void awaitPrompt(Session& s,unsigned presence) {
 int qt=0; for(;qt<800 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the prompt opens");
}
static void awaitFinish(Session& s,unsigned presence) {
 int qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the QTE finishes and the cinematic is consumed");
}
static int awaitPhaseApproach(Session& s,unsigned presence,int phase) {
 int qt=0;
 for(;qt<500 && !(s.arena.boss.phase==phase && s.arena.boss.state==BossState::Approach);qt++) s.step(idle(),presence);
 require(s.arena.boss.phase==phase && s.arena.boss.state==BossState::Approach,"the transition completes");
 return qt;
}
static void stageRing(Session& s,unsigned presence) {
 for(int i=0;i<4;i++) if((presence&(1u<<i))!=0) {
  s.arena.players[i].health=100;
  s.arena.players[i].x=-0.75f+0.5f*static_cast<float>(i);
  s.arena.players[i].z=-2.f;
 }
}
// Mash dodge for the given players: fresh edges, release between presses.
static void mash(Session& s,unsigned presence,unsigned players,int count) {
 for(int k=0;k<count;k++) {
  auto in=idle(); for(int i=0;i<12;i++) if((players&(1u<<i))!=0) in[static_cast<std::size_t>(i)].dodge=true;
  s.step(in,presence);
  s.step(idle(),presence);
 }
}
// --- Video phase helpers (audit 11.7): compare the handoff state of a
// beat run against a video run from the same trigger, and pin the
// accepted camera/weather/clock drift explicitly. ---
static long clockTotal(const WorldClock& c) { return static_cast<long>(c.day)*86400L+static_cast<long>(c.minuteOfDay)*60L+static_cast<long>(c.tickInMinute); }
static bool weatherEqual(const Weather& a,const Weather& b) { return a.phase==b.phase && a.phaseTicks==b.phaseTicks && a.wetness==b.wetness && a.particleTick==b.particleTick; }
static bool cameraEqual(const CameraFrame& a,const CameraFrame& b) { return a.zoom==b.zoom && a.panX==b.panX && a.panZ==b.panZ && a.tiltY==b.tiltY && a.tiltZ==b.tiltZ && a.offsetY==b.offsetY; }
static bool runnerEqual(const TransitionCutscene& a,const TransitionCutscene& b) {
 if(a.beat!=b.beat || a.beatTicks!=b.beatTicks || a.fromPhase!=b.fromPhase || a.fallFromHeight!=b.fallFromHeight || a.baseHeight!=b.baseHeight || a.skipped!=b.skipped) return false;
 for(int i=0;i<12;i++) { const auto& x=a.prev[static_cast<std::size_t>(i)]; const auto& y=b.prev[static_cast<std::size_t>(i)]; if(x.aimHold!=y.aimHold) return false; }
 return true;
}
static bool qteEqual(const QteSequence& a,const QteSequence& b) {
 if(a.promptCount!=b.promptCount||a.current!=b.current||a.state!=b.state||a.stateTicks!=b.stateTicks||a.ticksInPrompt!=b.ticksInPrompt||a.suspendTicks!=b.suspendTicks||a.stopOnMiss!=b.stopOnMiss||a.disconnectTimeout!=b.disconnectTimeout||a.finished!=b.finished||a.anyFailure!=b.anyFailure||a.rescuePlayer!=b.rescuePlayer||a.rescueAttempted!=b.rescueAttempted||a.rescueSucceeded!=b.rescueSucceeded||a.lastPresence!=b.lastPresence) return false;
 for(int i=0;i<5;i++) { const auto& x=a.prompts[static_cast<std::size_t>(i)]; const auto& y=b.prompts[static_cast<std::size_t>(i)]; if(x.action!=y.action||x.targetPlayer!=y.targetPlayer||x.windowTicks!=y.windowTicks||x.holdTicks!=y.holdTicks||x.runtimeTarget!=y.runtimeTarget||x.rescueOnly!=y.rescueOnly||x.mashThreshold!=y.mashThreshold) return false; }
 for(int i=0;i<12;i++) {
  if(a.results[static_cast<std::size_t>(i)].responded!=b.results[static_cast<std::size_t>(i)].responded||a.results[static_cast<std::size_t>(i)].success!=b.results[static_cast<std::size_t>(i)].success||a.results[static_cast<std::size_t>(i)].disconnected!=b.results[static_cast<std::size_t>(i)].disconnected) return false;
  const auto& x=a.prev[static_cast<std::size_t>(i)]; const auto& y=b.prev[static_cast<std::size_t>(i)];
  if(x.dodge!=y.dodge||x.confirm!=y.confirm||x.left!=y.left||x.right!=y.right||x.charge!=y.charge) return false;
  if(a.mashCounts[static_cast<std::size_t>(i)]!=b.mashCounts[static_cast<std::size_t>(i)]||a.everFailed[static_cast<std::size_t>(i)]!=b.everFailed[static_cast<std::size_t>(i)]||a.everFairFailed[static_cast<std::size_t>(i)]!=b.everFairFailed[static_cast<std::size_t>(i)]||a.everDisconnected[static_cast<std::size_t>(i)]!=b.everDisconnected[static_cast<std::size_t>(i)]||a.promptTargets[static_cast<std::size_t>(i)]!=b.promptTargets[static_cast<std::size_t>(i)]||a.holdArmed[static_cast<std::size_t>(i)]!=b.holdArmed[static_cast<std::size_t>(i)]||a.holdTicksHeld[static_cast<std::size_t>(i)]!=b.holdTicksHeld[static_cast<std::size_t>(i)]) return false;
 }
 return true;
}
// Stage a fresh Session through the trigger tick of a phase transition.
// path 0: Session-first (burn-kill: targetHealth 0, boss pre-transition).
// path 1: Arena-first (egg-kill: beginTransition already ran).
// transition 1: P1 to P2 (Phoenix); 2: P2 to P3 (Poltriumph mash).
// The boss is airborne (height 1.8) so the beats run the full Fall.
static void stageTrigger(Session& s,bool armed,int path,int transition) {
 s.videoArmed=armed; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
 if(transition==2) s.arena.boss.enterPhoenix();
 s.arena.boss.height=1.8f;
 if(path==1) { s.arena.boss.beginTransition(transition+1); s.arena.targetHealth=600; }
 else s.arena.targetHealth=0;
 s.step(idle(),1);
}
int main() {
 // --- Beat runner: P1 to P2 sequence, durations, render state ---
 {
  TransitionCutscene c; auto in=idle();
  require(!c.active() && !c.inBeats(),"inactive before begin");
  require(c.renderPhase(1)==1 && c.renderYOffset()==0.f && !c.wingsRaised() && !c.wellActive() && c.ringProgress()<0.f,"inactive render state is the identity");
  c.begin(1,1.8f,1.8f,in); // pre-transition case: live height 1.8, fall renders from 1.8
  require(c.active() && c.inBeats() && c.beat==TransitionBeat::Fall,"the Fall beat opens");
  require(c.transitionTo()==2,"the new phase is 2");
  require(c.renderPhase(1)==1,"the Fall renders the OLD model");
  near(c.renderYOffset(),0.f,"the Fall starts at the live height (offset relative to the frozen height)");
  require(!c.wingsRaised() && !c.wellActive() && c.ringProgress()<0.f,"the Fall has no wings, well, or ring");
  require(c.beatDuration()==kTransitionFallTicks,"a real fall runs the full Fall duration");
  int t=0; for(;t<kTransitionFallTicks-1;t++) require(!c.step(in,1),"the Fall does not finish early");
  near(c.renderYOffset(),1.8f*(1.f-float(kTransitionFallTicks-1)/float(kTransitionFallTicks))-1.8f,"the Fall descends linearly toward the ground");
  require(!c.step(in,1),"the Fall ends into the Summon");
  require(c.beat==TransitionBeat::Summon,"the Summon follows the Fall");
  require(c.renderPhase(1)==1 && c.wingsRaised(),"the Summon renders the OLD model with wings raised");
  near(c.renderYOffset(),-1.8f,"the Summon holds the model grounded");
  require(c.beatDuration()==kTransitionSummonTicks,"the Summon duration");
  for(t=0;t<kTransitionSummonTicks-1;t++) require(!c.step(in,1),"the Summon does not finish early");
  require(!c.step(in,1),"the Summon ends into the Transform");
  require(c.beat==TransitionBeat::Transform,"the Transform follows the Summon");
  require(c.renderPhase(1)==2,"the Transform renders the NEW model");
  require(!c.wingsRaised() && c.ringProgress()==0.f,"the Transform opens the ring at zero");
  for(t=0;t<kTransitionTransformTicks/2;t++) c.step(in,1);
  near(c.ringProgress(),0.5f,"the Transform ring expands with beat progress");
  for(;t<kTransitionTransformTicks-1;t++) c.step(in,1);
  require(c.step(in,1),"the Transform finishes the beats");
  require(c.beat==TransitionBeat::Qte && c.active() && !c.inBeats(),"the beats hand off to the QTE");
  require(c.renderPhase(1)==2,"the QTE renders the NEW model");
  near(c.renderYOffset(),-1.8f,"the QTE holds the model grounded");
  require(!c.step(in,1),"stepping past the handoff changes nothing");
  c.reset();
  require(!c.active() && c.renderPhase(1)==1 && c.renderYOffset()==0.f,"reset restores the identity");
 }
 // --- Beat runner: P2 to P3 grounded (settle) + sink + emerge ---
 {
  TransitionCutscene c; auto in=idle();
  c.begin(2,0.f,0.f,in); // grounded phase 2: no fall, a breath, then the hole
  require(c.beatDuration()==kTransitionSettleTicks,"a grounded Fall is the short settle");
  near(c.renderYOffset(),0.f,"the settle holds the ground");
  int t=0; for(;t<kTransitionSettleTicks;t++) require(!c.step(in,1),"the settle runs");
  require(c.beat==TransitionBeat::Sink,"the Sink follows the settle");
  require(c.renderPhase(2)==2 && c.wellActive(),"the Sink renders the OLD model with the well active");
  require(c.beatDuration()==kTransitionSinkTicks,"the Sink duration");
  for(t=0;t<kTransitionSinkTicks/2;t++) c.step(in,1);
  near(c.renderYOffset(),-kTransitionSinkDepth*0.5f,"the Sink descends halfway");
  for(;t<kTransitionSinkTicks-1;t++) c.step(in,1);
  require(!c.step(in,1),"the Sink ends into the Emerge");
  require(c.beat==TransitionBeat::Emerge,"the Emerge follows the Sink");
  require(c.renderPhase(2)==3 && !c.wellActive(),"the Emerge renders the NEW model with the well closed");
  near(c.renderYOffset(),-kTransitionSinkDepth,"the Emerge starts fully submerged");
  require(c.ringProgress()==0.f,"the Emerge opens the ring at zero");
  for(t=0;t<kTransitionEmergeTicks;t++) { const bool done=c.step(in,1); if(t<kTransitionEmergeTicks-1) require(!done,"the Emerge runs"); else require(done,"the Emerge finishes the beats"); }
  require(c.beat==TransitionBeat::Qte,"the Emerge finishes the beats");
  require(c.renderPhase(2)==3,"the QTE renders the NEW model");
  near(c.renderYOffset(),0.f,"the QTE holds the model grounded");
 }
 // --- Beat runner: already-transitioned case (stash) renders from the stash ---
 {
  TransitionCutscene c; auto in=idle();
  c.begin(1,1.5f,0.f,in); // the Arena zeroed the live height; the stash says 1.5
  near(c.renderYOffset(),1.5f,"the stashed Fall starts at the stashed height");
  int t=0; for(;t<kTransitionFallTicks;t++) c.step(in,1);
  require(c.beat==TransitionBeat::Summon,"the stashed Fall ends into the Summon");
  near(c.renderYOffset(),0.f,"the stashed Fall lands on the ground");
 }
 // --- Skip: L2 (aimHold) is the only skip button, from every beat ---
 {
  for(int beat=0;beat<3;beat++) {
   TransitionCutscene c; auto in=idle();
   c.begin(1,0.f,0.f,in);
   for(int b=0;b<beat;b++) { int t=0; for(;t<c.beatDuration();t++) c.step(in,1); }
   auto edge=idle(); edge[0].aimHold=true;
   require(c.step(edge,1),"an L2 edge ends the beats");
   require(c.beat==TransitionBeat::Qte && c.skipped,"the skip hands off to the QTE");
   require(c.renderPhase(1)==2,"a skip snaps the transformation complete");
  }
 }
 // --- Skip: mashing the action buttons never skips (Boss 2026-11-17) ---
 {
  TransitionCutscene c; auto in=idle();
  c.begin(1,0.f,0.f,in);
  for(int t=0;t<20;t++) {
   auto mash=idle();
   if(t%2==0) { mash[0].dodge=true; mash[0].interact=true; mash[0].collect=true; mash[0].guard=true; mash[0].charge=true; mash[0].fire=true; }
   require(!c.step(mash,1),"mashing the action buttons never skips");
  }
  require(c.inBeats() && !c.skipped,"the beats keep running through a mash");
 }
 // --- Skip: held at begin, non-members, disconnect, presence ---
 {
  TransitionCutscene c; auto held=idle(); held[0].aimHold=true; held[0].interact=true;
  c.begin(1,0.f,0.f,held); // L2 held to aim from before the cutscene seeds the detector
  require(!c.step(held,1),"a held L2 never skips");
  auto rel=idle(); require(!c.step(rel,1),"a release never skips");
  auto edge=idle(); edge[0].aimHold=true;
  require(c.step(edge,1),"a fresh L2 press after release skips");
 }
 {
  TransitionCutscene c; auto in=idle();
  c.begin(1,0.f,0.f,in);
  auto cancel=idle(); cancel[0].cancel=true; // cancel is the disconnect marker, not a player button
  require(!c.step(cancel,1),"cancel never skips");
  auto sticks=idle(); sticks[0].lockToggle=true; sticks[0].x=1.f; sticks[0].z=-1.f;
  require(!c.step(sticks,1),"stick clicks and stick axes never skip");
  require(c.beat==TransitionBeat::Fall,"non-skip inputs leave the beats running");
  auto disc=idle(); disc[0].connected=false; disc[0].aimHold=true;
  require(!c.step(disc,1),"a disconnected player's edge never skips");
  // A reconnect with the button still held cannot phantom-skip: the
  // detectors tracked the levels across the disconnect, with no
  // intervening release. (Any idle step in between WOULD reset the
  // detector: a release followed by a press is a genuine fresh edge.)
  auto held=idle(); held[0].aimHold=true;
  require(!c.step(held,1),"a held L2 after reconnect never skips");
  auto rel=idle(); require(!c.step(rel,1),"a release never skips");
  auto edge=idle(); edge[0].aimHold=true;
  require(c.step(edge,1),"a fresh L2 press after release skips");
 }
 {
  // A non-present player's edge never skips, in a separate runner so
  // the absent slot's levels cannot contaminate the present slot.
  TransitionCutscene c; auto in=idle();
  c.begin(1,0.f,0.f,in);
  auto absent=idle(); absent[3].aimHold=true;
  require(!c.step(absent,1),"a non-present player's edge never skips");
  require(c.beat==TransitionBeat::Fall,"a non-present edge leaves the beats running");
 }
 // --- Skip during the Sink closes the well and grounds the model ---
 {
  TransitionCutscene c; auto in=idle();
  c.begin(2,0.f,0.f,in);
  int t=0; for(;t<c.beatDuration();t++) c.step(in,1);
  require(c.beat==TransitionBeat::Sink && c.wellActive(),"the Sink is running");
  for(t=0;t<10;t++) c.step(in,1);
  require(c.renderYOffset()<0.f,"the model is partway down");
  auto edge=idle(); edge[0].aimHold=true;
  require(c.step(edge,1),"a skip edge ends the Sink");
  require(!c.wellActive() && c.renderYOffset()==0.f && c.renderPhase(2)==3,"the skip closes the well and shows the new model grounded");
 }
 // --- QTE phase: edges belong to the prompt, not the runner ---
 {
  TransitionCutscene c; auto in=idle();
  c.begin(1,0.f,0.f,in);
  auto edge=idle(); edge[0].aimHold=true; c.step(edge,1);
  require(c.beat==TransitionBeat::Qte,"skipped to the QTE phase");
  require(!c.step(edge,1) && !c.step(idle(),1),"the runner ignores input once handed off");
 }
 // --- Stash: beginTransition captures, completion/defeat clear, never serialized ---
 {
  GoldenChicken b; b.height=1.8f;
  b.beginTransition(2);
  require(b.transitionStartHeight==1.8f && b.height==0.f,"beginTransition stashes the height before zeroing it");
  require(b.phase==2 && b.state==BossState::Transition,"the transition itself is unchanged");
  for(int t=0;t<90;t++) { std::array<CombatantView,12> v{}; v[0].active=true; b.step(v); } // step() idles with no active combatant; one live player runs the timer
  require(b.state==BossState::Approach && b.transitionStartHeight==0.f,"completion clears the stash");
  GoldenChicken d; d.height=1.2f; d.beginTransition(3);
  require(d.transitionStartHeight==1.2f,"the stash captures for the 2 to 3 transition too");
  d.defeat();
  require(d.transitionStartHeight==0.f,"defeat clears the stash");
  Arena a1(true),a2(true);
  a1.boss.transitionStartHeight=1.5f; a2.boss.transitionStartHeight=0.f;
  require(saveArenaState(a1)==saveArenaState(a2),"the stash is never serialized");
  Arena a3(true); a3.boss.height=1.5f; a3.boss.beginTransition(2);
  require(validState(a3),"a mid-transition arena still validates (height 0, stash invisible)");
 }
 // --- Session: Phoenix cutscene runs beats, then the QTE; the Arena freezes ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.boss.height=1.8f; // airborne when the phase ends
  s.arena.targetHealth=0;
  s.step(idle(),1);
  require(s.cinematicActive(),"the cutscene starts when phase-1 health hits zero");
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="phoenix_awakening","the active cinematic is the Phoenix awakening");
  require(s.transitionCutscene.beat==TransitionBeat::Fall,"the beats open with the Fall");
  require(s.cinematic.state==QteState::Inactive,"the QTE has not begun during the beats");
  require(s.arena.boss.state!=BossState::Transition && s.arena.targetHealth==0,"the Arena freezes while the cutscene runs");
  require(s.phoenixCinematicDone,"the Phoenix cinematic is marked done at trigger time");
  require(s.transitionCutscene.fallFromHeight==1.8f,"the Fall renders from the live height");
  const auto frozen=saveArenaState(s.arena);
  s.step(idle(),1);
  require(saveArenaState(s.arena)==frozen,"the Arena stays frozen through the beats");
  // Step through the beats: Fall 45, Summon 60, Transform 30.
  int bt=0; for(;bt<200 && s.transitionCutscene.inBeats();bt++) s.step(idle(),1);
  require(!s.transitionCutscene.inBeats() && s.cinematic.state!=QteState::Inactive,"the beats hand off to the QTE");
  require(s.cinematic.promptCount==2 && s.cinematic.prompts[0].action==QteAction::Dodge,"the Phoenix prompts run after the beats");
  awaitPrompt(s,1);
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
  require(s.cinematic.results[0].success,"the Phoenix Dodge press succeeds");
  awaitPrompt(s,1);
  auto confirm=idle(); confirm[0].interact=true; s.step(confirm,1);
  require(s.cinematic.results[0].success,"the Phoenix Confirm press succeeds");
  awaitFinish(s,1);
  require(!s.transitionCutscene.active(),"the outcome consumes the cutscene");
  require(s.arena.boss.ringDodgeMask==1u,"a Phoenix success exempts the player from the ring");
  awaitPhaseApproach(s,1,2);
  require(s.arena.players[0].health==100,"a Phoenix success takes no ring damage");
 }
 // --- Session: the stash path (Arena began the transition first) ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
  s.arena.boss.height=1.5f;
  s.arena.boss.beginTransition(2); // the egg-kill case: the transition started inside Arena::step
  s.arena.targetHealth=600;
  s.step(idle(),1);
  require(s.transitionCutscene.active(),"the already-started transition still gets its cutscene");
  require(s.transitionCutscene.fallFromHeight==1.5f,"the Fall renders from the stashed height");
  // The trigger tick begins the beats AND advances them once (the QTE's
  // begin+step shape), so the offset is already one tick down the Fall.
  near(s.transitionCutscene.renderYOffset(),1.5f*(1.f-1.f/float(kTransitionFallTicks)),"the stashed Fall starts at the stashed height");
 }
 // --- Session: P2 to P3 runs the group mash; success exempts every masher ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix();
  stageRing(s,7);
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.cinematicActive(),"the Poltriumph cutscene starts when phase-2 health hits zero");
  require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="poltriumph","the def pointer stays poltriumph");
  require(s.phaseCinematicTarget==-1,"the mash names no ricochet target");
  require(s.transitionCutscene.beat==TransitionBeat::Fall,"the beats open with the settle");
  int bt=0; for(;bt<200 && s.transitionCutscene.inBeats();bt++) s.step(idle(),7);
  require(s.cinematic.promptCount==1 && s.cinematic.prompts[0].action==QteAction::Mash,"the ending QTE is the black-hole mash");
  require(s.cinematic.prompts[0].targetPlayer==-1 && s.cinematic.prompts[0].mashThreshold==12,"the mash is a group prompt with 12 presses");
  require(s.cinematic.prompts[0].windowTicks==150,"the mash window is 2.5 s");
  awaitPrompt(s,7);
  mash(s,7,7,12); // all three players mash
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==7u,"mash success exempts every masher");
  awaitPhaseApproach(s,7,3);
  require(s.arena.players[0].health==100 && s.arena.players[1].health==100 && s.arena.players[2].health==100,"mash success takes no ring damage");
 }
 // --- Session: mash failure (idle) lands the ring on everyone ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix();
  stageRing(s,7);
  s.arena.targetHealth=0; s.step(idle(),7);
  awaitPrompt(s,7);
  awaitFinish(s,7); // nobody mashes: the deadline expires
  require(s.arena.boss.ringDodgeMask==0u,"a failed mash exempts nobody");
  awaitPhaseApproach(s,7,3);
  require(s.arena.players[0].health==51 && s.arena.players[1].health==51 && s.arena.players[2].health==51,"each failing player takes 49 ring damage in a three-player encounter");
 }
 // --- Session: a partial mash (11 presses) fails; 12 succeeds ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
  s.arena.boss.enterPhoenix();
  stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  awaitPrompt(s,1);
  mash(s,1,1,11);
  require(s.cinematic.mashCount(0)==11,"eleven presses count but do not resolve");
  require(!s.cinematic.results[0].responded,"eleven presses leave the player unresolved");
  auto edge=idle(); edge[0].dodge=true; s.step(edge,1);
  require(s.cinematic.results[0].responded && s.cinematic.results[0].success,"the twelfth press resolves the mash");
  awaitFinish(s,1);
  require(s.arena.boss.ringDodgeMask==1u,"twelve presses exempt the player");
 }
 // --- Session: skip during the beats jumps to the QTE; the QTE is not skippable ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.transitionCutscene.inBeats(),"the beats are running");
  auto edge=idle(); edge[0].aimHold=true; s.step(edge,1);
  require(!s.transitionCutscene.inBeats() && s.transitionCutscene.skipped,"one L2 edge skips the remaining beats");
  require(s.cinematic.state!=QteState::Inactive,"the QTE begins on the skip tick");
  awaitPrompt(s,1);
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
  require(s.cinematic.results[0].success,"the prompt still needs its own press after a skip");
 }
 // --- Session: retries replay the cinematics (done flags reset on fight start) ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.phoenixCinematicDone,"the first fight runs the Phoenix cinematic");
  awaitFinish(s,1);
  s.startHungryFight(1);
  require(!s.phoenixCinematicDone && !s.poltriumphCinematicDone,"a retry re-arms both cinematics");
  require(!s.transitionCutscene.active(),"a retry clears the cutscene");
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.cinematicActive() && s.phoenixCinematicDone,"the retry replays the Phoenix cinematic");
 }
 // --- Session: restartFight re-arms too ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
  s.arena.targetHealth=0; s.step(idle(),1);
  awaitFinish(s,1);
  require(s.phoenixCinematicDone,"the first fight ran the cinematic");
  s.restartFight(1);
  require(!s.phoenixCinematicDone && !s.poltriumphCinematicDone,"restartFight re-arms both cinematics");
 }
 // --- Session: no cinematic when the whole party is down ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
  s.arena.players[0].health=0;
  s.arena.targetHealth=0; s.step(idle(),1);
  require(!s.cinematicActive() && s.cinematicDef==nullptr,"no cinematic runs with no living player");
  require(s.arena.boss.state==BossState::Transition,"the transition proceeds without the cinematic");
 }
 // --- Session: disconnect during the beats never stalls them ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  auto disc=idle(); disc[0].connected=false;
  int bt=0; for(;bt<200 && s.transitionCutscene.inBeats();bt++) s.step(disc,1);
  require(!s.transitionCutscene.inBeats(),"the beats complete on schedule with a disconnected player");
  require(s.cinematic.state!=QteState::Inactive,"the QTE begins after the beats");
 }
 // --- Session: 12-player mash, all succeed ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),4095);
  s.arena.boss.enterPhoenix();
  for(int i=0;i<12;i++) { s.arena.players[i].health=100; s.arena.players[i].x=0; s.arena.players[i].z=-2.f; }
  s.arena.targetHealth=0; s.step(idle(),4095);
  awaitPrompt(s,4095);
  mash(s,4095,4095,12);
  awaitFinish(s,4095);
  require(s.arena.boss.ringDodgeMask==4095u,"a 12-player mash success exempts the whole party");
 }
 // --- Camera: close-up during the beats, pinned under reduced motion ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
  s.arena.targetHealth=0; s.step(idle(),1); // trigger tick: the camera still has last tick's state
  s.step(idle(),1); // the close-up lands on the next tick
  const auto f=s.camera.frame();
  require(f.zoom==1.6f,"the beats hold the close-up zoom");
  require(f.panX==std::clamp(s.arena.boss.x,-8.f,8.f) && f.panZ==std::clamp(s.arena.boss.z,-8.f,8.f),"the beats hold the close-up on the boss");
  HEAP_SESSION(r); r.reducedMotion=true; enterEntrance(r); runToFight(r,idle(),1);
  r.arena.targetHealth=0; r.step(idle(),1); r.step(idle(),1);
  const auto g=r.camera.frame(); const auto base=gameplayCameraFrame();
  require(g.zoom==base.zoom && g.panX==base.panX && g.panZ==base.panZ && g.tiltY==base.tiltY && g.tiltZ==base.tiltZ && g.offsetY==base.offsetY,"reduced motion pins the gameplay frame during the beats");
 }
 // --- Render helper: phase override, windup, offset, inactive identity ---
 {
  GoldenChicken b; b.phase=1; b.state=BossState::Approach; b.height=0;
  GoldenChicken b2; b2.phase=2; b2.state=BossState::Approach; b2.height=0;
  const auto m1=buildTransitionChickenModel(b,600,30,0.f,600,1,false,0.f);
  const auto d1=buildChickenModel(b,600,30,0.f,false,600);
  require(m1.parts.size()==d1.parts.size(),"the inactive helper builds the same part count");
  bool same=true;
  for(std::size_t i=0;i<m1.parts.size() && same;i++) {
   if(m1.parts[i].mesh.vertices.size()!=d1.parts[i].mesh.vertices.size()) { same=false; break; }
   for(std::size_t v=0;v<m1.parts[i].mesh.vertices.size();v++) {
    const auto& a=m1.parts[i].mesh.vertices[v]; const auto& c=d1.parts[i].mesh.vertices[v];
    if(a.x!=c.x || a.y!=c.y || a.z!=c.z) { same=false; break; }
   }
  }
  require(same,"the inactive helper is exactly buildChickenModel");
  const auto over=buildTransitionChickenModel(b,600,30,0.f,600,2,false,0.f);
  const auto direct=buildChickenModel(b2,600,30,0.f,false,600);
  require(over.parts.size()==direct.parts.size(),"the phase override builds the new phase's parts");
  const auto bbOver=modelBounds(over), bbDirect=modelBounds(direct);
  require(bbOver.minX==bbDirect.minX && bbOver.maxY==bbDirect.maxY,"the phase override matches the direct build");
  const auto bb1=modelBounds(m1);
  require(bbOver.maxY!=bb1.maxY || bbOver.minX!=bb1.minX,"the override model differs from the old phase model");
  GoldenChicken tele; tele.phase=1; tele.state=BossState::Telegraph; tele.height=0;
  const auto raised=buildTransitionChickenModel(b,600,30,0.f,600,1,true,0.f);
  const auto teleDirect=buildChickenModel(tele,600,30,0.f,false,600);
  require(raised.parts.size()==teleDirect.parts.size(),"the windup build matches the Telegraph build's parts");
  const auto bbRaised=modelBounds(raised), bbTele=modelBounds(teleDirect);
  require(bbRaised.maxY==bbTele.maxY && bbRaised.minY==bbTele.minY,"wingsRaised renders the windup pose");
  const auto sunk=buildTransitionChickenModel(b,600,30,0.f,600,1,false,-1.5f);
  const auto bbSunk=modelBounds(sunk);
  near(bbSunk.minY,bb1.minY-1.5f,"the Y offset translates the model minimum");
  near(bbSunk.maxY,bb1.maxY-1.5f,"the Y offset translates the model maximum");
  // The sink depth covers every grounded model, anime and legacy, at
  // every sampled tick: a -4.0 offset puts the whole model below y=0.
  for(int ph=1;ph<=3;ph++) {
   GoldenChicken g; g.phase=ph; g.state=BossState::Approach; g.height=0;
   for(int t=0;t<120;t+=7) {
    const auto am=buildChickenModel(g,600,t,0.f,false);
    require(modelBounds(am).maxY<=kTransitionSinkDepth,"every anime model fits under the sink depth");
    const auto lm=buildLegacyChickenModel(g,600,t,0.f,false);
    require(modelBounds(lm).maxY<=kTransitionSinkDepth,"every legacy model fits under the sink depth");
   }
  }
 }
 // --- Save mid-cutscene: the record validates and the transition re-arms ---
 {
  HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
  s.arena.boss.height=1.8f;
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.transitionCutscene.inBeats(),"the beats are running");
  const auto text=saveArenaState(s.arena);
  Arena restored; require(loadArenaState(text,restored),"the mid-cutscene record loads");
  require(validState(restored),"the mid-cutscene record validates");
  require(!restored.boss.blackHoleActive && restored.boss.height>=0.f && restored.boss.height<=2.2f,"no cutscene state leaks into the record");
  require(restored.targetHealth==0,"the restored arena still owes the transition");
  Inputs in=idle(); restored.step(in);
  require(restored.boss.state==BossState::Transition,"the restored arena re-arms the transition");
 }
 // --- Replay determinism: identical scripted runs hash identically ---
 {
  auto drive=[]() {
   HEAP_SESSION(s); enterEntrance(s); runToFight(s,idle(),1);
   s.arena.boss.height=1.2f;
   s.arena.targetHealth=0; s.step(idle(),1);
   auto edge=idle(); edge[0].aimHold=true; s.step(edge,1); // skip the beats on the same tick in both runs
   awaitPrompt(s,1);
   auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
   awaitPrompt(s,1);
   auto confirm=idle(); confirm[0].interact=true; s.step(confirm,1);
   awaitFinish(s,1);
   awaitPhaseApproach(s,1,2);
   return replayStateHash(s);
  };
  require(drive()==drive(),"identical scripted runs through the cutscene hash identically");
 }
 // --- Rematch exclusion: regional transitions run no cutscene ---
 {
  HEAP_SESSION(s);
  int n=0;
  for(const auto& def:kBossDefs) {
   if(std::string(def.tier)!="regional" || n>=14) continue;
   auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
   r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
   ++n;
  }
  require(s.startGoldenRematch(1),"the rematch starts");
  int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),1);
  require(s.cinematic.state==QteState::AwaitingInput,"the rematch intro prompt opens");
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
  qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),1);
  require(s.cinematicDef==nullptr,"the rematch intro finishes");
  s.regional->setBossHealth(800);
  s.step(idle(),1);
  require(s.regional->bossPhase()==2 && s.regional->bossState()==static_cast<int>(BossState::Transition),"the rematch enters phase 2");
  require(!s.transitionCutscene.active() && s.cinematicDef==nullptr,"the rematch phase transition runs no cutscene");
  qt=0; for(;qt<300 && s.regional->bossState()!=static_cast<int>(BossState::Approach);qt++) { s.regional->arena().players[0].health=100; s.step(idle(),1); }
  require(s.regional->bossPhase()==2,"the rematch transition completes");
  s.regional->setBossHealth(400);
  s.step(idle(),1);
  require(s.regional->bossPhase()==3 && s.regional->bossState()==static_cast<int>(BossState::Transition),"the rematch enters phase 3");
  require(!s.transitionCutscene.active() && s.cinematicDef==nullptr,"the rematch phase 3 transition runs no cutscene");
 }
 // --- Video (V1): pending entry via BOTH trigger paths, both transitions, plus the unarmed control ---
 {
  for(int path=0;path<2;path++) for(int tr=1;tr<=2;tr++) {
   HEAP_SESSION(s); stageTrigger(s,true,path,tr);
   const std::string tag="video entry path "+std::to_string(path)+" transition "+std::to_string(tr);
   require(s.videoPending==tr,(tag+": the pending video id matches the transition").c_str());
   require(s.transitionCutscene.beat==TransitionBeat::Fall && s.transitionCutscene.beatTicks==0,(tag+": the runner sits frozen at Fall").c_str());
   require(s.transitionCutscene.fromPhase==tr,(tag+": fromPhase is the completed phase").c_str());
   require(s.transitionCutscene.fallFromHeight==1.8f && s.transitionCutscene.baseHeight==(path==1?0.f:1.8f),(tag+": the begin captures match the trigger path").c_str());
   require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)==(tr==1?"phoenix_awakening":"poltriumph"),(tag+": the def pointer is set").c_str());
   require(tr==1?s.phoenixCinematicDone:s.poltriumphCinematicDone,(tag+": the done flag is set at trigger time").c_str());
   require(s.cinematic.state==QteState::Inactive,(tag+": the QTE has not begun during the video").c_str());
   require(s.phaseCinematicTarget==-1,(tag+": no runtime target").c_str());
  }
  // The trigger tick seeds prev[] from its own inputs: a button held
  // on the trigger tick is seeded held and the trigger scan does not
  // skip on it.
  HEAP_SESSION(held); held.videoArmed=true; enterEntrance(held); runToFight(held,idle(),1);
  held.arena.boss.height=1.8f; held.arena.targetHealth=0;
  auto grip=idle(); grip[0].aimHold=true; grip[0].interact=true;
  held.step(grip,1);
  require(held.videoPending==1,"video: L2 held on the trigger tick does not skip");
  require(held.transitionCutscene.prev[0].aimHold,"video: prev is seeded from the trigger tick inputs");
  // Unarmed control: the default Session runs the beats exactly as
  // before, and the trigger tick advances the first beat tick.
  HEAP_SESSION(plain); stageTrigger(plain,false,0,1);
  require(!plain.videoArmed && plain.videoPending==0,"video: unarmed means no pending video");
  require(plain.transitionCutscene.beat==TransitionBeat::Fall && plain.transitionCutscene.beatTicks==1,"video: the unarmed trigger tick advances the first beat tick");
 }
 // --- Video (V1, live Arena-first): a real projectile kill enters the video phase ---
 {
  HEAP_SESSION(s); s.videoArmed=true;
  s.opening=MarketOpening::afterOrder(); s.fortune.page=3;
  s.arena.setPresence(1); s.arena.boss.phase=1;
  s.arena.boss.state=BossState::Recovery; s.arena.boss.timer=60;
  s.arena.boss.height=0; s.arena.targetHealth=1;
  auto& egg=s.arena.eggs[0]; egg.active=true; egg.x=s.arena.boss.x; egg.z=s.arena.boss.z; egg.owner=0; egg.damage=10;
  s.step(idle(),1);
  require(!egg.active,"video: the live projectile depletes the phase health");
  require(s.arena.boss.state==BossState::Transition,"video: the Arena begins the transition inside its own step");
  s.step(idle(),1);
  require(s.videoPending==1,"video: the live egg-kill enters the video phase on the next Session step");
  require(s.arena.boss.transitionTo==2 && s.transitionCutscene.fallFromHeight==0.f,"video: the live egg-kill fall renders from the stash");
 }
 // --- Video (V2): zero-tick freeze over 1000 scan steps ---
 {
  HEAP_SESSION(s); stageTrigger(s,true,0,1);
  const auto frozen=saveArenaState(s.arena);
  const int frozenTicks=static_cast<int>(s.arena.ticks);
  const auto frozenClock=s.clock; const auto frozenWeather=s.weather;
  const auto frozenSeed=s.arena.boss.seed; const auto frozenFrame=s.camera.frame();
  const auto frozenHash=replayStateHash(s);
  for(int t=0;t<1000;t++) s.step(idle(),1);
  require(s.videoPending==1,"video freeze: still pending after 1000 scans");
  require(s.transitionCutscene.beat==TransitionBeat::Fall && s.transitionCutscene.beatTicks==0,"video freeze: the runner never advances");
  require(saveArenaState(s.arena)==frozen,"video freeze: the arena record is bit-identical");
  require(s.arena.ticks==frozenTicks,"video freeze: arena.ticks never advances");
  require(clockTotal(s.clock)==clockTotal(frozenClock) && s.clock.day==frozenClock.day,"video freeze: the clock never advances");
  require(weatherEqual(s.weather,frozenWeather),"video freeze: the weather never advances");
  require(s.arena.boss.seed==frozenSeed,"video freeze: the boss seed is untouched (no RNG consumption)");
  require(cameraEqual(s.camera.frame(),frozenFrame),"video freeze: the camera frame never advances");
  require(replayStateHash(s)==frozenHash,"video freeze: the replay hash never moves");
  require(s.cinematic.state==QteState::Inactive && s.cinematicDef!=nullptr,"video freeze: the QTE stays unbegun with the def held");
 }
 // --- Video (V3): skip-scan parity at the runner level ---
 {
  // scanSkip on an inactive runner, and after the handoff, is a no-op.
  TransitionCutscene dead; auto in=idle(); in[0].aimHold=true;
  require(!dead.scanSkip(in,1) && !dead.active(),"video scan: an inactive runner never reports a skip");
  TransitionCutscene done; done.begin(1,0.f,0.f,idle()); done.jumpToQte(false);
  require(!done.scanSkip(in,1) && done.beat==TransitionBeat::Qte,"video scan: a handed-off runner never reports a skip");
  // jumpToQte on an inactive runner is a no-op.
  TransitionCutscene noop; noop.jumpToQte(true);
  require(!noop.active(),"video scan: jumpToQte on an inactive runner changes nothing");
  // L2 skips from the scan, and the scan itself never advances the
  // beats or jumps: the caller hands off.
  {
   TransitionCutscene c; c.begin(1,1.8f,1.8f,idle());
   require(!c.scanSkip(idle(),1),"video scan: idle scans never skip");
   require(c.beat==TransitionBeat::Fall && c.beatTicks==0,"video scan: idle scans never advance the beats");
   auto edge=idle(); edge[0].aimHold=true;
   require(c.scanSkip(edge,1),"video scan: L2 skips");
   require(c.beat==TransitionBeat::Fall && c.beatTicks==0 && !c.skipped,"video scan: the scan reports the edge without jumping");
   c.jumpToQte(true);
   require(c.beat==TransitionBeat::Qte && c.beatTicks==0 && c.skipped,"video scan: jumpToQte lands the QTE state");
   require(c.fromPhase==1 && c.fallFromHeight==1.8f && c.baseHeight==1.8f,"video scan: jumpToQte preserves the begin captures");
   require(c.renderPhase(1)==2 && c.renderYOffset()==-1.8f && !c.wingsRaised() && !c.wellActive() && c.ringProgress()<0.f,"video scan: jumpToQte lands the terminal render frame");
  }
  // Non-members never skip, and never disturb the runner.
  {
   TransitionCutscene c; c.begin(1,0.f,0.f,idle());
   auto cancel=idle(); cancel[0].cancel=true;
   require(!c.scanSkip(cancel,1),"video scan: cancel never skips");
   auto sticks=idle(); sticks[0].lockToggle=true; sticks[0].x=1.f; sticks[0].z=-1.f; sticks[0].aimX=-1.f; sticks[0].aimZ=1.f;
   require(!c.scanSkip(sticks,1),"video scan: lockToggle and axes never skip");
   for(int t=0;t<20;t++) {
    auto mash=idle();
    if(t%2==0) { mash[0].dodge=true; mash[0].interact=true; mash[0].collect=true; mash[0].guard=true; mash[0].charge=true; mash[0].fire=true; }
    require(!c.scanSkip(mash,1),"video scan: mashing the action buttons never skips");
   }
   require(c.beat==TransitionBeat::Fall && c.beatTicks==0,"video scan: non-skip inputs leave the runner frozen");
  }
  // Held before the trigger, reconnect-held, disconnected, non-present.
  {
   TransitionCutscene c; auto grip=idle(); grip[0].aimHold=true; grip[0].fire=true;
   c.begin(1,0.f,0.f,grip);
   require(!c.scanSkip(grip,1),"video scan: held-before-trigger never skips");
   auto disc=idle(); disc[0].connected=false; disc[0].aimHold=true;
   require(!c.scanSkip(disc,1),"video scan: a disconnected edge never skips");
   auto held=idle(); held[0].aimHold=true;
   require(!c.scanSkip(held,1),"video scan: reconnect-held never skips");
   require(!c.scanSkip(idle(),1),"video scan: a release never skips");
   auto edge=idle(); edge[0].aimHold=true;
   require(c.scanSkip(edge,1),"video scan: a fresh press after release skips");
  }
  {
   TransitionCutscene c; c.begin(1,0.f,0.f,idle());
   auto absent=idle(); absent[3].aimHold=true;
   require(!c.scanSkip(absent,1),"video scan: a non-present edge never skips");
  }
  {
   // Separate runner: a scan with presence 1 would consume slot 11's
   // edge into prev[] before the presence-4095 scan ever sees it.
   TransitionCutscene c; c.begin(1,0.f,0.f,idle());
   auto slot11=idle(); slot11[11].aimHold=true;
   require(c.scanSkip(slot11,4095),"video scan: slot 11 skips when present");
  }
  {
   TransitionCutscene c; c.begin(1,0.f,0.f,idle());
   auto slot11=idle(); slot11[11].aimHold=true;
   require(!c.scanSkip(slot11,1),"video scan: slot 11 needs presence to skip");
  }
 }
 // --- Video (V3): skip parity through Session::step during the video ---
 {
  {
   HEAP_SESSION(s); stageTrigger(s,true,0,1);
   auto edge=idle(); edge[0].aimHold=true;
   s.step(edge,1);
   require(s.videoPending==0 && s.transitionCutscene.skipped && s.transitionCutscene.beat==TransitionBeat::Qte,"video: L2 skips through Session::step");
   require(s.cinematic.state!=QteState::Inactive,"video: the skip hands off to the QTE in the same tick");
  }
  {
   HEAP_SESSION(s); stageTrigger(s,true,0,1);
   auto cancel=idle(); cancel[0].cancel=true; s.step(cancel,1);
   require(s.videoPending==1,"video: cancel never skips through Session::step");
   auto sticks=idle(); sticks[0].lockToggle=true; sticks[0].x=1.f; s.step(sticks,1);
   require(s.videoPending==1,"video: lock-on and axes never skip through Session::step");
   for(int t=0;t<20;t++) {
    auto mash=idle();
    if(t%2==0) { mash[0].dodge=true; mash[0].interact=true; mash[0].collect=true; mash[0].guard=true; mash[0].charge=true; mash[0].fire=true; }
    s.step(mash,1);
   }
   require(s.videoPending==1,"video: mashing the action buttons never skips through Session::step");
   auto disc=idle(); disc[0].connected=false; disc[0].aimHold=true; s.step(disc,1);
   require(s.videoPending==1,"video: a disconnected edge never skips through Session::step");
   auto absent=idle(); absent[3].aimHold=true; s.step(absent,1);
   require(s.videoPending==1,"video: a non-present edge never skips through Session::step");
  }
  {
   HEAP_SESSION(s); s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),4095);
   s.arena.boss.height=1.8f; s.arena.targetHealth=0; s.step(idle(),4095);
   require(s.videoPending==1,"video: 12-player trigger enters the video phase");
   auto edge=idle(); edge[11].aimHold=true; s.step(edge,4095);
   require(s.videoPending==0 && s.transitionCutscene.skipped,"video: slot 11 skips through Session::step");
  }
 }
 // --- Video (V4): handoff equality vs the beat path, drift pinned explicitly ---
 {
  for(int path=0;path<2;path++) for(int tr=1;tr<=2;tr++) {
   const std::string tag="handoff path "+std::to_string(path)+" transition "+std::to_string(tr);
   HEAP_SESSION(beat); stageTrigger(beat,false,path,tr);
   HEAP_SESSION(video); stageTrigger(video,true,path,tr);
   // The two trigger ticks agree on everything except the runner's
   // beatTicks (the beat path consumed one beat tick; the scan did not).
   require(saveArenaState(beat.arena)==saveArenaState(video.arena),(tag+": trigger arena states agree").c_str());
   require(clockTotal(beat.clock)==clockTotal(video.clock),(tag+": trigger clocks agree").c_str());
   require(weatherEqual(beat.weather,video.weather),(tag+": trigger weather agrees").c_str());
   require(cameraEqual(beat.camera.frame(),video.camera.frame()),(tag+": trigger camera frames agree").c_str());
   require(beat.transitionCutscene.beatTicks==1 && video.transitionCutscene.beatTicks==0,(tag+": only beatTicks differs at the trigger").c_str());
   const auto triggerClock=video.clock; const auto triggerWeather=video.weather; const auto triggerFrame=video.camera.frame();
   const int totalBeats=tr==1?kTransitionFallTicks+kTransitionSummonTicks+kTransitionTransformTicks:kTransitionFallTicks+kTransitionSinkTicks+kTransitionEmergeTicks;
   int counted=0;
   for(;counted<300 && beat.transitionCutscene.inBeats();counted++) beat.step(idle(),1);
   require(!beat.transitionCutscene.inBeats(),(tag+": the beat run reaches the QTE").c_str());
   require(counted==totalBeats-1,(tag+": the beat run consumes exactly the remaining beat ticks").c_str());
   for(int t=0;t<50;t++) video.step(idle(),1);
   require(video.reportVideoEnded(tr,0),(tag+": completion is accepted").c_str());
   require(video.videoPending==0 && beat.videoPending==0,(tag+": neither run has a pending video at the QTE").c_str());
   // Gameplay / QTE / runner states are IDENTICAL.
   require(saveArenaState(beat.arena)==saveArenaState(video.arena),(tag+": arena records are identical at the QTE").c_str());
   require(beat.arena.ticks==video.arena.ticks,(tag+": arena ticks are identical at the QTE").c_str());
   require(beat.arena.boss.seed==video.arena.boss.seed && beat.arena.boss.timer==video.arena.boss.timer && beat.arena.boss.transitionStartHeight==video.arena.boss.transitionStartHeight && beat.arena.boss.attack==video.arena.boss.attack && beat.arena.boss.hitMask==video.arena.boss.hitMask && beat.arena.boss.ringDodgeMask==video.arena.boss.ringDodgeMask,(tag+": boss transient fields are identical at the QTE").c_str());
   require(replayArenaHash(beat.arena)==replayArenaHash(video.arena),(tag+": arena hashes are identical at the QTE").c_str());
   require(beat.cinematicDef==video.cinematicDef && beat.phaseCinematicTarget==video.phaseCinematicTarget,(tag+": def pointer and target are identical at the QTE").c_str());
   require(qteEqual(beat.cinematic,video.cinematic),(tag+": QTE objects are identical at the QTE").c_str());
   require(runnerEqual(beat.transitionCutscene,video.transitionCutscene),(tag+": runner states are identical at the QTE").c_str());
   require(video.transitionCutscene.beat==TransitionBeat::Qte && video.transitionCutscene.beatTicks==0 && !video.transitionCutscene.skipped,(tag+": the video handoff lands at Qte, unskipped").c_str());
   require(video.cinematic.state==QteState::CinematicStart && video.cinematic.stateTicks==0 && video.cinematic.stopOnMiss && video.cinematic.rescuePlayer==-1,(tag+": the QTE opens fresh with stopOnMiss and no rescuer").c_str());
   near(video.arena.boss.height+video.transitionCutscene.renderYOffset(),0.f,(tag+": the rendered height is exactly 0 at the QTE").c_str());
   require(video.transitionCutscene.renderPhase(video.arena.boss.phase)==tr+1 && !video.transitionCutscene.wingsRaised() && !video.transitionCutscene.wellActive() && video.transitionCutscene.ringProgress()<0.f,(tag+": the render frame is the new model, grounded, no wings, well, or ring").c_str());
   // DRIFT, asserted explicitly: the beat path advanced clock and
   // weather by exactly the counted beat steps; the video path
   // advanced neither. This 1-2 in-game-minute lag is the accepted
   // cost of wall-clock video (audit section 8), pinned, not accidental.
   require(clockTotal(beat.clock)-clockTotal(triggerClock)==counted,(tag+": the beat clock advances exactly the beat-step count").c_str());
   require(clockTotal(video.clock)==clockTotal(triggerClock),(tag+": the video clock never advances").c_str());
   require(clockTotal(beat.clock)-clockTotal(video.clock)==counted,(tag+": the clock drift equals the beat-step count").c_str());
   {
    WorldClock expect=triggerClock; for(int t=0;t<counted;t++) expect.step();
    require(expect.day==beat.clock.day && expect.minuteOfDay==beat.clock.minuteOfDay && expect.tickInMinute==beat.clock.tickInMinute,(tag+": the beat clock equals the trigger clock stepped forward").c_str());
    Weather wExpect=triggerWeather; for(int t=0;t<counted;t++) wExpect.step();
    require(weatherEqual(wExpect,beat.weather),(tag+": the beat weather equals the trigger weather stepped forward").c_str());
   }
   require(weatherEqual(video.weather,triggerWeather),(tag+": the video weather never advances").c_str());
   require(!weatherEqual(beat.weather,video.weather),(tag+": the weather drift is real").c_str());
   require(replayStateHash(beat)!=replayStateHash(video),(tag+": the full-session hash differs by clock/weather drift only").c_str());
   if(path==0) {
    // Session-first: the trigger tick had no close-up yet, the beat
    // ticks hold it, and the video ticks freeze the gameplay frame.
    require(beat.camera.frame().zoom==1.6f,(tag+": the beat path holds the close-up at the QTE").c_str());
    require(cameraEqual(video.camera.frame(),triggerFrame),(tag+": the video camera stays frozen at the trigger frame").c_str());
    require(!cameraEqual(beat.camera.frame(),video.camera.frame()),(tag+": the camera drift is real on the Session-first path").c_str());
   } else {
    // Arena-first: the trigger tick already held the close-up (the
    // boss was in Transition), so both paths show the same frame.
    require(beat.camera.frame().zoom==1.6f && video.camera.frame().zoom==1.6f,(tag+": both paths hold the close-up at the QTE").c_str());
    require(cameraEqual(beat.camera.frame(),video.camera.frame()),(tag+": the camera frames agree on the Arena-first path").c_str());
   }
  }
 }
 // --- Video (V5): error fallback runs the full beats; no phantom skip after a partial scan ---
 {
  HEAP_SESSION(s); s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.boss.height=1.8f; s.arena.targetHealth=0;
  auto grip=idle(); grip[0].aimHold=true;
  s.step(grip,1); // trigger tick with the button held: prev seeds held
  require(s.videoPending==1,"video fallback: a button held at the trigger tick does not skip");
  const auto triggerArena=saveArenaState(s.arena);
  const auto triggerClock=s.clock;
  for(int t=0;t<10;t++) s.step(grip,1); // partial scan with the button still held: prev tracks the hold
  require(s.videoPending==1,"video fallback: a held button never skips during the scan");
  require(s.reportVideoEnded(1,1),"video fallback: the error report is accepted");
  require(s.videoPending==0 && s.transitionCutscene.beat==TransitionBeat::Fall && s.transitionCutscene.beatTicks==0,"video fallback: the runner restarts at Fall with zero ticks");
  s.step(grip,1); // first beat step, same held button: no phantom skip
  require(s.transitionCutscene.inBeats() && !s.transitionCutscene.skipped,"video fallback: no phantom skip on the first beat step after a partial scan");
  int counted=1;
  for(;counted<300 && s.transitionCutscene.inBeats();counted++) s.step(idle(),1);
  require(counted==kTransitionFallTicks+kTransitionSummonTicks+kTransitionTransformTicks,"video fallback: the beats run their full durations from Fall");
  require(s.cinematic.state!=QteState::Inactive,"video fallback: the beats hand off to the QTE");
  require(saveArenaState(s.arena)==triggerArena,"video fallback: the arena is still the frozen trigger state at the QTE");
  // Same terminal state as an unarmed run, except the clock: the
  // fallback needed one more beat step than the unarmed run (whose
  // trigger tick consumed a beat tick), so the clock leads by exactly
  // one tick. That single tick is pinned, not hand-waved.
  HEAP_SESSION(plain); stageTrigger(plain,false,0,1);
  for(int t=0;t<300 && plain.transitionCutscene.inBeats();t++) plain.step(idle(),1);
  require(saveArenaState(s.arena)==saveArenaState(plain.arena),"video fallback: the arena matches the unarmed terminal state");
  require(qteEqual(s.cinematic,plain.cinematic),"video fallback: the QTE matches the unarmed terminal state");
  require(runnerEqual(s.transitionCutscene,plain.transitionCutscene),"video fallback: the runner matches the unarmed terminal state");
  require(clockTotal(s.clock)-clockTotal(plain.clock)==1,"video fallback: the clock leads the unarmed run by exactly one tick");
  require(clockTotal(triggerClock)==clockTotal(plain.clock)-(kTransitionFallTicks+kTransitionSummonTicks+kTransitionTransformTicks-1),"video fallback: the trigger clock anchors both runs");
  // An error report for the OTHER transition, and an error after the
  // handoff, are both no-ops.
  HEAP_SESSION(wrong); stageTrigger(wrong,true,0,1);
  require(!wrong.reportVideoEnded(2,1) && wrong.videoPending==1,"video fallback: a wrong-id error never clears the pending video");
  require(wrong.reportVideoEnded(1,0),"video fallback: the correct completion still works after a wrong-id error");
  require(!wrong.reportVideoEnded(1,1),"video fallback: an error after the handoff is a no-op");
 }
 // --- Video (V6): idempotency: double completion, completion after skip, wrong id ---
 {
  HEAP_SESSION(s); stageTrigger(s,true,0,1);
  require(s.reportVideoEnded(1,0),"video idempotency: the first completion is accepted");
  for(int t=0;t<10;t++) s.step(idle(),1);
  require(s.cinematic.state==QteState::CinematicStart && s.cinematic.stateTicks==10,"video idempotency: the QTE prelude advances after the handoff");
  require(!s.reportVideoEnded(1,0),"video idempotency: a double completion is rejected");
  require(s.cinematic.stateTicks==10 && s.cinematic.promptCount==2,"video idempotency: a double completion never re-arms the QTE");
  require(!s.reportVideoEnded(2,0),"video idempotency: a wrong-id completion is rejected");
  require(!s.reportVideoEnded(0,0),"video idempotency: a zero-id completion is rejected");
  HEAP_SESSION(skip); stageTrigger(skip,true,0,1);
  auto edge=idle(); edge[0].aimHold=true; skip.step(edge,1);
  require(skip.transitionCutscene.skipped,"video idempotency: the skip hands off first");
  for(int t=0;t<5;t++) skip.step(idle(),1);
  require(!skip.reportVideoEnded(1,0),"video idempotency: a completion after a skip is rejected");
  require(skip.cinematic.stateTicks==5 && skip.transitionCutscene.skipped,"video idempotency: a completion after a skip never re-arms or un-skips");
  HEAP_SESSION(unk); stageTrigger(unk,true,0,1);
  require(!unk.reportVideoEnded(1,7) && unk.videoPending==1,"video idempotency: an unknown reason is a no-op that keeps the video pending");
  require(unk.reportVideoEnded(1,0),"video idempotency: the video still completes after an unknown reason");
  HEAP_SESSION(twice); stageTrigger(twice,true,0,1);
  twice.endVideoPhase(false);
  require(twice.videoPending==0 && twice.cinematic.state!=QteState::Inactive,"video idempotency: endVideoPhase hands off directly");
  for(int t=0;t<3;t++) twice.step(idle(),1);
  twice.endVideoPhase(false);
  require(twice.cinematic.stateTicks==3,"video idempotency: a second endVideoPhase is a no-op");
  HEAP_SESSION(reset); stageTrigger(reset,true,0,1);
  reset.startHungryFight(1);
  require(reset.videoPending==0 && !reset.transitionCutscene.active(),"video idempotency: a restart clears the pending video");
  require(!reset.reportVideoEnded(1,0),"video idempotency: a stale completion after a reset is rejected");
  HEAP_SESSION(never); stageTrigger(never,false,0,1);
  require(!never.reportVideoEnded(1,0),"video idempotency: a completion with nothing pending is rejected");
 }
 // --- Video (V7): skip on the exact end frame, both orders ---
 {
  // Skip-then-complete: the skip wins, the completion is stale.
  HEAP_SESSION(a); stageTrigger(a,true,0,1);
  auto edge=idle(); edge[0].aimHold=true; a.step(edge,1);
  require(a.transitionCutscene.skipped && a.videoPending==0,"video end-frame: the skip hands off");
  require(!a.reportVideoEnded(1,0),"video end-frame: the completion after the skip is stale");
  for(int t=0;t<5;t++) a.step(idle(),1);
  require(a.cinematic.stateTicks==5 && a.transitionCutscene.skipped,"video end-frame: exactly one handoff, skipped, QTE armed once");
  // Complete-then-skip: the completion wins; the edge lands in the
  // QTE prelude, which reads no input, and never leaks into the prompt.
  HEAP_SESSION(b); stageTrigger(b,true,0,1);
  require(b.reportVideoEnded(1,0),"video end-frame: the completion hands off");
  require(!b.transitionCutscene.skipped,"video end-frame: a completion is not a skip");
  auto both=edge; both[0].interact=true; both[0].dodge=true; // L2 plus prompt buttons: none may leak
  b.step(both,1);
  require(!b.transitionCutscene.skipped && b.transitionCutscene.beat==TransitionBeat::Qte,"video end-frame: the edge after completion never re-hands-off");
  require(b.cinematic.state==QteState::CinematicStart && b.cinematic.stateTicks==1,"video end-frame: the QTE prelude advances exactly one tick");
  awaitPrompt(b,1);
  require(!b.cinematic.results[0].responded,"video end-frame: the completion-tick edge never resolves the prompt");
  auto dodge=idle(); dodge[0].dodge=true; b.step(dodge,1);
  require(b.cinematic.results[0].success,"video end-frame: the prompt still needs its own press");
 }
 // --- Video (V8): rematch exclusion while armed ---
 {
  HEAP_SESSION(s); s.videoArmed=true;
  int n=0;
  for(const auto& def:kBossDefs) {
   if(std::string(def.tier)!="regional" || n>=14) continue;
   auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
   r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
   ++n;
  }
  require(s.startGoldenRematch(1),"video rematch: the rematch starts while armed");
  int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),1);
  require(s.cinematic.state==QteState::AwaitingInput,"video rematch: the rematch intro prompt opens");
  require(s.videoPending==0,"video rematch: the intro runs no video");
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
  qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),1);
  require(s.cinematicDef==nullptr,"video rematch: the rematch intro finishes");
  s.regional->setBossHealth(800);
  s.step(idle(),1);
  require(s.regional->bossPhase()==2,"video rematch: the rematch enters phase 2");
  require(s.videoPending==0 && !s.transitionCutscene.active() && s.cinematicDef==nullptr,"video rematch: the phase 2 transition runs no video and no cutscene");
  qt=0; for(;qt<300 && s.regional->bossState()!=static_cast<int>(BossState::Approach);qt++) { s.regional->arena().players[0].health=100; s.step(idle(),1); }
  s.regional->setBossHealth(400);
  s.step(idle(),1);
  require(s.regional->bossPhase()==3,"video rematch: the rematch enters phase 3");
  require(s.videoPending==0 && !s.transitionCutscene.active() && s.cinematicDef==nullptr,"video rematch: the phase 3 transition runs no video and no cutscene");
  require(s.videoArmed,"video rematch: arming survives the rematch untouched");
 }
 // --- Video (V9): retry re-arms, mid-video restart clears, restore clears, re-trigger replays ---
 {
  HEAP_SESSION(s); stageTrigger(s,true,0,1);
  require(s.reportVideoEnded(1,0),"video retry: the first fight plays the video");
  awaitFinish(s,1);
  s.startHungryFight(1);
  require(!s.phoenixCinematicDone && !s.poltriumphCinematicDone,"video retry: a retry re-arms both cinematics");
  require(!s.transitionCutscene.active() && s.videoPending==0,"video retry: a retry clears the runner and the pending video");
  require(s.videoArmed,"video retry: arming survives the retry");
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.videoPending==1 && s.phoenixCinematicDone,"video retry: the retry replays the video");
  // Restart from the pause menu mid-video clears the pending video.
  HEAP_SESSION(mid); stageTrigger(mid,true,0,1);
  require(mid.videoPending==1,"video retry: the video is pending before the restart");
  mid.restartFight(1);
  require(mid.videoPending==0 && !mid.transitionCutscene.active() && !mid.phoenixCinematicDone,"video retry: restartFight clears the pending video mid-video");
  require(mid.cinematicDef==nullptr && mid.cinematic.state==QteState::Inactive && mid.phaseCinematicTarget==-1,"video retry: restartFight clears the stale cinematic (no freeze-branch strand)");
  mid.arena.targetHealth=0; mid.step(idle(),1);
  require(mid.videoPending==1,"video retry: the restarted fight replays the video");
  // Regression: the same restart mid-BEATS (unarmed) used to strand
  // the Session with the def set and an unbegun QTE, freezing the
  // arena forever. The fix is in the shared reset path, so the beats
  // variant is pinned alongside the video variant.
  HEAP_SESSION(beats); stageTrigger(beats,false,0,1);
  beats.restartFight(1);
  require(beats.cinematicDef==nullptr && !beats.transitionCutscene.active(),"video retry: restartFight clears the stale cinematic mid-beats");
  const int ticksBefore=static_cast<int>(beats.arena.ticks);
  for(int t=0;t<10;t++) beats.step(idle(),1);
  require(beats.arena.ticks>ticksBefore,"video retry: the fight steps again after a mid-beats restart (no strand)");
  beats.arena.targetHealth=0; beats.step(idle(),1);
  require(beats.cinematicDef!=nullptr && beats.videoPending==0 && beats.transitionCutscene.inBeats(),"video retry: the restarted fight replays the beats");
  // Direct startHungryFight mid-video (counter retry / quest entry).
  HEAP_SESSION(hungry); stageTrigger(hungry,true,0,1);
  hungry.startHungryFight(1);
  require(hungry.cinematicDef==nullptr && hungry.videoPending==0 && !hungry.transitionCutscene.active(),"video retry: startHungryFight clears the stale cinematic mid-video");
  hungry.arena.targetHealth=0; hungry.step(idle(),1);
  require(hungry.videoPending==1,"video retry: the fight restarted via startHungryFight replays the video");
  // A progress restore clears the pending video (the fresh Session
  // re-triggers from the boundary instead).
  HEAP_SESSION(rs); stageTrigger(rs,true,0,1);
  rs.beginProgressRestore();
  require(rs.videoPending==0 && !rs.transitionCutscene.active(),"video retry: beginProgressRestore clears the pending video");
  require(!rs.reportVideoEnded(1,0),"video retry: a stale completion after a restore is rejected");
 }
 // --- Video (V10): reduced motion enters the video phase identically ---
 {
  HEAP_SESSION(r); r.reducedMotion=true; stageTrigger(r,true,0,1);
  HEAP_SESSION(c); stageTrigger(c,true,0,1);
  require(r.videoPending==c.videoPending && r.videoPending==1,"video reduced-motion: the video phase is entered identically");
  require(runnerEqual(r.transitionCutscene,c.transitionCutscene),"video reduced-motion: the runner state is identical");
  require(r.cinematicDef==c.cinematicDef && r.phoenixCinematicDone==c.phoenixCinematicDone,"video reduced-motion: the def and done flag are identical");
  const auto base=gameplayCameraFrame();
  for(int t=0;t<20;t++) r.step(idle(),1);
  const auto rf=r.camera.frame();
  require(rf.zoom==base.zoom && rf.panX==base.panX && rf.panZ==base.panZ && rf.tiltY==base.tiltY && rf.tiltZ==base.tiltZ && rf.offsetY==base.offsetY,"video reduced-motion: the camera stays pinned to the gameplay frame during the video");
  require(r.reportVideoEnded(1,0),"video reduced-motion: the video completes");
  for(int t=0;t<10;t++) r.step(idle(),1);
  const auto qf=r.camera.frame();
  require(qf.zoom==base.zoom && qf.panX==base.panX && qf.panZ==base.panZ,"video reduced-motion: the camera stays pinned during the following QTE");
  HEAP_SESSION(sk); sk.reducedMotion=true; stageTrigger(sk,true,0,1);
  auto edge=idle(); edge[0].aimHold=true; sk.step(edge,1);
  require(sk.transitionCutscene.skipped && sk.videoPending==0,"video reduced-motion: skip works identically");
 }
 // --- Video (V11): 12-player video + mash ---
 {
  HEAP_SESSION(s); s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),4095);
  s.arena.boss.enterPhoenix();
  for(int i=0;i<12;i++) { s.arena.players[i].health=100; s.arena.players[i].x=0; s.arena.players[i].z=-2.f; }
  s.arena.targetHealth=0; s.step(idle(),4095);
  require(s.videoPending==2,"video 12-player: the P2 to P3 video pends for the full party");
  for(int t=0;t<30;t++) s.step(idle(),4095);
  require(s.reportVideoEnded(2,0),"video 12-player: the video completes");
  awaitPrompt(s,4095);
  bool allTargets=true; for(int i=0;i<12;i++) allTargets=allTargets && s.cinematic.promptTargets[static_cast<std::size_t>(i)];
  require(allTargets,"video 12-player: all 12 players are prompt targets after the video");
  require(s.cinematic.promptCount==1 && s.cinematic.prompts[0].action==QteAction::Mash,"video 12-player: the following QTE is the group mash");
  mash(s,4095,4095,12);
  awaitFinish(s,4095);
  require(s.arena.boss.ringDodgeMask==4095u,"video 12-player: a 12-player mash after video exempts the whole party");
 }
 // --- Video (V12): save mid-video validates and re-triggers from the boundary ---
 {
  HEAP_SESSION(s); stageTrigger(s,true,0,1);
  for(int t=0;t<100;t++) s.step(idle(),1);
  require(s.videoPending==1 && s.transitionCutscene.inBeats(),"video save: the video is pending mid-video");
  const auto text=saveArenaState(s.arena);
  Arena restored; require(loadArenaState(text,restored),"video save: the mid-video record loads");
  require(validState(restored),"video save: the mid-video record validates");
  require(!restored.boss.blackHoleActive && restored.boss.height>=0.f && restored.boss.height<=2.2f,"video save: no video state leaks into the record");
  require(restored.targetHealth==0,"video save: the restored arena still owes the transition");
  Inputs in=idle(); restored.step(in);
  require(restored.boss.state==BossState::Transition,"video save: the restored arena re-arms the transition");
  // A fresh armed Session restored from the record re-triggers the
  // video from the boundary.
  HEAP_SESSION(fresh); enterEntrance(fresh); runToFight(fresh,idle(),1);
  fresh.arena=restored; fresh.arena.setPresence(1); fresh.videoArmed=true;
  fresh.step(idle(),1);
  require(fresh.videoPending==1 && fresh.cinematicDef!=nullptr && std::string(fresh.cinematicDef->id)=="phoenix_awakening","video save: the restore re-triggers the video from the boundary");
 }
 // --- Video (V13): disconnect during the video, reconnect-held, then D3 in the following QTE ---
 {
  HEAP_SESSION(s); stageTrigger(s,true,0,1);
  auto disc=idle(); disc[0].connected=false; disc[0].aimHold=true;
  for(int t=0;t<50;t++) s.step(disc,1);
  require(s.videoPending==1 && !s.transitionCutscene.skipped,"video disconnect: a disconnected-only player never stalls or skips the video");
  auto held=idle(); held[0].aimHold=true;
  s.step(held,1);
  require(s.videoPending==1,"video disconnect: reconnect-held never skips");
  s.step(idle(),1);
  require(s.videoPending==1,"video disconnect: a release never skips");
  auto edge=idle(); edge[0].aimHold=true; s.step(edge,1);
  require(s.videoPending==0 && s.transitionCutscene.skipped,"video disconnect: a fresh press after reconnect skips");
  // D3 after a video prefix: the disconnect-tainted Phoenix failure
  // keeps the ring dodge (the full variants live in
  // disconnect_fairness_tests).
  HEAP_SESSION(d); d.videoArmed=true; enterEntrance(d); runToFight(d,idle(),3); stageRing(d,3);
  d.arena.targetHealth=0; d.step(idle(),3);
  auto vdisc=idle(); vdisc[0].connected=false;
  for(int t=0;t<10;t++) d.step(vdisc,3);
  require(d.videoPending==1,"video disconnect: the video waits out a disconnect");
  require(d.reportVideoEnded(1,0),"video disconnect: the video completes after the disconnect");
  awaitPrompt(d,3);
  for(int t=0;t<20;t++) d.step(vdisc,3);
  auto dodge=idle(); dodge[0].connected=false; dodge[1].dodge=true; d.step(dodge,3);
  int qt=0; for(;qt<300 && d.cinematic.state==QteState::AwaitingInput;qt++) d.step(idle(),3);
  require(d.cinematic.state==QteState::ResultAnimation,"video disconnect: the Phoenix Dodge prompt resolves on its deadline");
  awaitPrompt(d,3);
  auto confirm=idle(); confirm[1].interact=true; d.step(confirm,3);
  awaitFinish(d,3);
  require(d.arena.boss.ringDodgeMask==3u,"video disconnect: a tainted failure after video keeps the ring dodge (D3)");
  awaitPhaseApproach(d,3,2);
  require(d.arena.players[0].health==100 && d.arena.players[1].health==100,"video disconnect: neither player takes ring damage after a tainted failure");
 }
 // --- Video (V14): all-down guard: armed, no living player, no video ---
 {
  HEAP_SESSION(a); a.videoArmed=true; enterEntrance(a); runToFight(a,idle(),1);
  a.arena.players[0].health=0;
  a.arena.targetHealth=0; a.step(idle(),1);
  require(a.videoPending==0 && !a.cinematicActive() && a.cinematicDef==nullptr,"video all-down: no video runs with no living player");
  require(a.arena.boss.state==BossState::Transition,"video all-down: the transition proceeds without the video");
  require(!a.phoenixCinematicDone,"video all-down: the done flag is not consumed");
 }
 // --- Video (V15): steps=0 renders during the video change nothing and consume no edge ---
 {
  HEAP_SESSION(s); stageTrigger(s,true,0,1);
  const auto before=s.transitionCutscene.prev;
  const auto frozenArena=saveArenaState(s.arena);
  const long frozenClock=clockTotal(s.clock); const auto frozenWeather=s.weather; const auto frozenFrame=s.camera.frame();
  auto edge=idle(); edge[0].aimHold=true; edge[0].fire=true;
  for(int t=0;t<10;t++) s.observeCinematicPresence(edge,1);
  s.observeCinematicPresence(edge,0);
  require(s.videoPending==1 && s.transitionCutscene.beat==TransitionBeat::Fall && s.transitionCutscene.beatTicks==0,"video steps=0: renders never advance the video phase");
  bool prevSame=true;
  for(int i=0;i<12;i++) { const auto& x=s.transitionCutscene.prev[static_cast<std::size_t>(i)]; const auto& y=before[static_cast<std::size_t>(i)]; prevSame=prevSame && x.aimHold==y.aimHold; }
  require(prevSame,"video steps=0: renders never touch the skip detectors");
  require(saveArenaState(s.arena)==frozenArena && clockTotal(s.clock)==frozenClock && weatherEqual(s.weather,frozenWeather) && cameraEqual(s.camera.frame(),frozenFrame),"video steps=0: renders change no sim state");
  s.step(edge,1);
  require(s.videoPending==0 && s.transitionCutscene.skipped,"video steps=0: the edge survives the renders and skips on the next stepped tick");
 }
 // --- Video (D1): replay-opening mid-video clears the video/cinematic state and the opening steps again ---
 {
  HEAP_SESSION(s); stageTrigger(s,true,0,1);
  require(s.videoPending==1 && s.cinematicDef!=nullptr && s.transitionCutscene.active(),"D1 replay: the video is pending before the replay");
  // Pause model: steps=0 renders while the video is paused change
  // nothing (the Java player stays paused and invisible meanwhile).
  auto edge=idle(); edge[0].dodge=true;
  for(int t=0;t<10;t++) s.observeCinematicPresence(edge,1);
  require(s.videoPending==1,"D1 replay: renders leave the video pending");
  // The host mirror of the replay path: startOpening(false) clears the
  // cinematic state through the new Session method and resets the
  // opening, then resetArena() replaces the arena. (The Java half
  // stops the player in showReplayOpeningDialog, mirroring
  // restartPractice; that half is device-verified only.)
  s.clearCinematicStateForReplayOpening();
  s.opening=MarketOpening::newGame();
  s.arena=makeOpeningFight(); s.meal.counterOpen=false;
  require(s.videoPending==0,"D1 replay: the replay clears the pending video");
  require(!s.transitionCutscene.active(),"D1 replay: the replay resets the runner");
  require(s.cinematicDef==nullptr && s.cinematic.state==QteState::Inactive && s.phaseCinematicTarget==-1,"D1 replay: the replay clears the def, the QTE, and the target");
  require(s.videoArmed,"D1 replay: the replay does not disarm the video phase");
  require(s.phoenixCinematicDone,"D1 replay: the clear does not rearm the done flags (the opening-completion path rearms on reaching the fight)");
  const int arrivalBefore=s.opening.arrivalTicks;
  for(int t=0;t<10;t++) s.step(idle(),1);
  require(s.opening.arrivalTicks>arrivalBefore,"D1 replay: the opening steps again after the replay (no scan-branch freeze)");
  require(s.videoPending==0 && s.cinematicDef==nullptr,"D1 replay: the replayed opening stays clear of video state");
  // The beats variant of the same hole: an unarmed replay mid-beats
  // used to strand the def/runner too (the opening still stepped, but
  // the stale cinematic state survived). The same clear covers it.
  HEAP_SESSION(beats); stageTrigger(beats,false,0,1);
  require(beats.transitionCutscene.inBeats() && beats.cinematicDef!=nullptr,"D1 replay: the beats are running before the replay");
  beats.clearCinematicStateForReplayOpening();
  beats.opening=MarketOpening::newGame();
  beats.arena=makeOpeningFight(); beats.meal.counterOpen=false;
  require(!beats.transitionCutscene.active() && beats.cinematicDef==nullptr && beats.cinematic.state==QteState::Inactive && beats.phaseCinematicTarget==-1,"D1 replay: the replay clears the beats state too");
  const int beatsArrival=beats.opening.arrivalTicks;
  for(int t=0;t<10;t++) beats.step(idle(),1);
  require(beats.opening.arrivalTicks>beatsArrival,"D1 replay: the opening steps again after a mid-beats replay");
 }
 // --- Video (C5-1): dodge edges pressed during the video never leak into the mash count ---
 {
  // Disconnected dodge edges during the video: the scan consumes them
  // into prev[] (no skip: the slot is disconnected), and the mash
  // still starts at zero and needs exactly 12 fresh presses.
  HEAP_SESSION(s); stageTrigger(s,true,0,2);
  require(s.videoPending==2,"C5-1: the P2 to P3 video pends");
  auto disc=idle(); disc[0].connected=false;
  for(int k=0;k<20;k++) { auto press=disc; press[0].dodge=true; s.step(press,1); s.step(disc,1); }
  require(s.videoPending==2 && !s.transitionCutscene.skipped,"C5-1: disconnected dodge edges during the video never skip");
  require(s.reportVideoEnded(2,0),"C5-1: the video completes");
  awaitPrompt(s,1);
  require(s.cinematic.prompts[0].action==QteAction::Mash && s.cinematic.prompts[0].mashThreshold==12,"C5-1: the following prompt is the 12-press mash");
  require(s.cinematic.mashCount(0)==0 && !s.cinematic.results[0].responded,"C5-1: the mash count is zero at the prompt after video-phase edges");
  mash(s,1,1,11);
  require(s.cinematic.mashCount(0)==11 && !s.cinematic.results[0].responded,"C5-1: eleven fresh presses do not resolve the mash");
  mash(s,1,1,1);
  require(s.cinematic.mashCount(0)==12 && s.cinematic.results[0].responded && s.cinematic.results[0].success,"C5-1: exactly twelve fresh presses resolve the mash");
  // Connected variant: the first edge skips the video, and the edges
  // pressed through the QTE prelude (which reads no input) count for
  // nothing either.
  HEAP_SESSION(t); stageTrigger(t,true,0,2);
  auto edge=idle(); edge[0].aimHold=true; t.step(edge,1);
  require(t.videoPending==0 && t.transitionCutscene.skipped,"C5-1: the first connected L2 edge skips the video");
  for(int k=0;k<20;k++) { auto press=idle(); press[0].dodge=true; t.step(press,1); t.step(idle(),1); }
  awaitPrompt(t,1);
  require(t.cinematic.mashCount(0)==0 && !t.cinematic.results[0].responded,"C5-1: prelude presses count nothing at the prompt");
  mash(t,1,1,11);
  require(t.cinematic.mashCount(0)==11 && !t.cinematic.results[0].responded,"C5-1: eleven fresh presses after a skip do not resolve");
  mash(t,1,1,1);
  require(t.cinematic.results[0].responded && t.cinematic.results[0].success,"C5-1: the twelfth fresh press after a skip resolves");
 }
 // --- Video (C5-2): dodge held from the video through the prelude, connected, never resolves at seeding ---
 {
  HEAP_SESSION(s); s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.boss.enterPhoenix();
  s.arena.boss.height=1.8f; s.arena.targetHealth=0;
  auto grip=idle(); grip[0].dodge=true;
  s.step(grip,1); // trigger tick with dodge held: seeded held, no skip
  require(s.videoPending==2,"C5-2: the video pends with dodge held at the trigger");
  for(int t=0;t<20;t++) s.step(grip,1); // held through the video
  require(s.videoPending==2 && !s.transitionCutscene.skipped,"C5-2: the held button never skips during the video");
  require(s.reportVideoEnded(2,0),"C5-2: the video completes");
  int qt=0; for(;qt<200 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(grip,1); // held through the whole 75-tick prelude
  require(s.cinematic.state==QteState::AwaitingInput,"C5-2: the mash prompt opens with dodge still held");
  require(s.cinematic.prev[0].dodge,"C5-2: seeding sees the button held");
  require(s.cinematic.mashCount(0)==0 && !s.cinematic.results[0].responded,"C5-2: the held button never resolves at seeding");
  s.step(idle(),1); // release
  require(s.cinematic.mashCount(0)==0 && !s.cinematic.results[0].responded,"C5-2: the release counts nothing");
  auto press=idle(); press[0].dodge=true; s.step(press,1);
  require(s.cinematic.mashCount(0)==1 && !s.cinematic.results[0].responded,"C5-2: the first fresh press after release counts exactly once");
  s.step(idle(),1);
  mash(s,1,1,11);
  require(s.cinematic.mashCount(0)==12 && s.cinematic.results[0].responded && s.cinematic.results[0].success,"C5-2: eleven more fresh presses resolve the mash");
 }
 // --- Video (C5-3): restart during a LIVE phase QTE discards it with the fight; no zombie outcome ---
 {
  // Restart mid-prelude.
  HEAP_SESSION(pre); stageTrigger(pre,true,0,1);
  require(pre.reportVideoEnded(1,0),"C5-3 prelude: the video hands off");
  for(int t=0;t<10;t++) pre.step(idle(),1);
  require(pre.cinematic.state==QteState::CinematicStart && pre.cinematic.stateTicks==10,"C5-3 prelude: the QTE is mid-prelude");
  pre.restartFight(1);
  require(pre.cinematicDef==nullptr && pre.cinematic.state==QteState::Inactive && !pre.transitionCutscene.active() && pre.videoPending==0 && pre.phaseCinematicTarget==-1,"C5-3 prelude: restart discards the live prelude QTE");
  require(!pre.phoenixCinematicDone && !pre.poltriumphCinematicDone,"C5-3 prelude: restart re-arms");
  const int preTicks=static_cast<int>(pre.arena.ticks);
  for(int t=0;t<20;t++) pre.step(idle(),1);
  require(pre.arena.ticks>preTicks,"C5-3 prelude: the fresh fight steps");
  require(pre.arena.boss.ringDodgeMask==0u,"C5-3 prelude: no zombie ring-dodge mask on the fresh fight");
  require(pre.cinematicDef==nullptr,"C5-3 prelude: no zombie QTE reappears");
  pre.arena.targetHealth=0; pre.step(idle(),1);
  require(pre.videoPending==1,"C5-3 prelude: the restarted fight replays the video");
  // Restart at AwaitingInput, before any press.
  HEAP_SESSION(live); stageTrigger(live,true,0,1);
  require(live.reportVideoEnded(1,0),"C5-3 live: the video hands off");
  awaitPrompt(live,1);
  require(live.cinematic.state==QteState::AwaitingInput,"C5-3 live: the prompt is live");
  live.restartFight(1);
  require(live.cinematicDef==nullptr && live.cinematic.state==QteState::Inactive && !live.transitionCutscene.active() && live.videoPending==0 && live.phaseCinematicTarget==-1,"C5-3 live: restart discards the live prompt");
  const int liveTicks=static_cast<int>(live.arena.ticks);
  for(int t=0;t<20;t++) live.step(idle(),1);
  require(live.arena.ticks>liveTicks,"C5-3 live: the fresh fight steps");
  require(live.arena.boss.ringDodgeMask==0u,"C5-3 live: no zombie ring-dodge mask on the fresh fight");
  live.arena.targetHealth=0; live.step(idle(),1);
  require(live.videoPending==1,"C5-3 live: the restarted fight replays the video");
  // Restart after a successful first prompt, before the outcome: the
  // recorded success must not zombie-apply to the fresh fight.
  HEAP_SESSION(won); stageTrigger(won,true,0,1);
  require(won.reportVideoEnded(1,0),"C5-3 partial: the video hands off");
  awaitPrompt(won,1);
  auto dodge=idle(); dodge[0].dodge=true; won.step(dodge,1);
  require(won.cinematic.results[0].success,"C5-3 partial: the first prompt succeeds before the restart");
  require(!won.cinematic.finished,"C5-3 partial: the sequence has not finished (no outcome applied yet)");
  won.restartFight(1);
  require(won.cinematicDef==nullptr && won.cinematic.state==QteState::Inactive,"C5-3 partial: restart discards the partially resolved QTE");
  for(int t=0;t<20;t++) won.step(idle(),1);
  require(won.arena.boss.ringDodgeMask==0u,"C5-3 partial: the pre-restart success exempts nobody on the fresh fight");
  won.arena.targetHealth=0; won.step(idle(),1);
  require(won.videoPending==1,"C5-3 partial: the restarted fight replays the video");
 }
 // --- Video (C5-4): top-of-step deferrals: map close, gate-guard refresh, NPC cycle latch ---
 {
  // Map-owner disconnect during the video: the close is deferred to
  // the first post-handoff tick, not applied during the video.
  HEAP_SESSION(m); stageTrigger(m,true,0,1);
  m.map.open=true; m.map.owner=0;
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<10;t++) m.step(disc,1);
  require(m.videoPending==1,"C5-4 map: the video waits out the disconnect");
  require(m.map.open && m.map.owner==0,"C5-4 map: the map stays open while the video branch defers the close");
  require(m.reportVideoEnded(1,0),"C5-4 map: the video completes");
  m.step(disc,1);
  require(!m.map.open && m.map.owner==-1,"C5-4 map: the map closes on the first post-handoff tick");
  // Gate guards: the mask is stale during the video and recomputed
  // from unchanged progress on the first post-handoff tick.
  HEAP_SESSION(g); stageTrigger(g,true,0,1);
  g.refreshGateGuards();
  const unsigned expectMask=g.world.gateBlockMask;
  const auto expectNames=g.world.gateGuardName;
  g.world.gateBlockMask=expectMask^0xfu;
  g.world.gateGuardName.fill("stale");
  for(int t=0;t<10;t++) g.step(idle(),1);
  require(g.videoPending==1,"C5-4 guards: the video is pending");
  require(g.world.gateBlockMask==(expectMask^0xfu) && std::string(g.world.gateGuardName[0])=="stale","C5-4 guards: the stale guard state survives the video steps");
  require(g.reportVideoEnded(1,0),"C5-4 guards: the video completes");
  g.step(idle(),1);
  require(g.world.gateBlockMask==expectMask,"C5-4 guards: the first post-handoff tick recomputes the mask from unchanged progress");
  bool namesOk=true; for(int i=0;i<4;i++) namesOk=namesOk && g.world.gateGuardName[static_cast<std::size_t>(i)]==expectNames[static_cast<std::size_t>(i)];
  require(namesOk,"C5-4 guards: the first post-handoff tick recomputes the guard names");
  // NPC cycle latch: a stick held through the video freezes the latch,
  // re-tracks on the first post-handoff tick (one edge tick, consumed
  // only by the exploring branch, unreachable during the QTE/fight),
  // and produces no spurious cycle on return to exploration.
  HEAP_SESSION(n); stageTrigger(n,true,0,1);
  auto stick=idle(); stick[0].aimX=1.f;
  require(!n.npcCycleLatch[0] && n.npcCycleEdge[0]==0,"C5-4 latch: the latch starts clear");
  for(int t=0;t<20;t++) n.step(stick,1);
  require(n.videoPending==1 && !n.transitionCutscene.skipped,"C5-4 latch: a held stick never skips");
  require(!n.npcCycleLatch[0] && n.npcCycleEdge[0]==0,"C5-4 latch: the latch and edge stay frozen during the video");
  const auto selBeforeQte=n.npcSelections;
  require(n.reportVideoEnded(1,0),"C5-4 latch: the video completes");
  n.step(stick,1);
  require(n.npcCycleLatch[0] && n.npcCycleEdge[0]==1,"C5-4 latch: the first post-handoff tick re-tracks the latch (one edge tick)");
  n.step(stick,1);
  require(n.npcCycleLatch[0] && n.npcCycleEdge[0]==0,"C5-4 latch: the held stick produces no further edge");
  int qt=0; for(;qt<1000 && n.cinematicDef!=nullptr;qt++) n.step(stick,1);
  require(n.cinematicDef==nullptr,"C5-4 latch: the QTE resolves with the stick held");
  bool selSame=true; for(int i=0;i<12;i++) selSame=selSame && n.npcSelections[static_cast<std::size_t>(i)].kind==selBeforeQte[static_cast<std::size_t>(i)].kind && n.npcSelections[static_cast<std::size_t>(i)].id==selBeforeQte[static_cast<std::size_t>(i)].id && n.npcSelections[static_cast<std::size_t>(i)].has==selBeforeQte[static_cast<std::size_t>(i)].has;
  require(selSame,"C5-4 latch: the one edge tick cycles nothing while the fight runs");
  n.world.enter(1); // return to exploration with the stick still held
  n.step(stick,1);
  require(n.npcCycleEdge[0]==0 && n.npcCycleLatch[0],"C5-4 latch: no edge on the exploration-entry tick");
  const auto selAtEntry=n.npcSelections;
  n.step(stick,1);
  require(n.npcCycleEdge[0]==0,"C5-4 latch: no edge on the following exploration tick");
  selSame=true; for(int i=0;i<12;i++) selSame=selSame && n.npcSelections[static_cast<std::size_t>(i)].kind==selAtEntry[static_cast<std::size_t>(i)].kind && n.npcSelections[static_cast<std::size_t>(i)].id==selAtEntry[static_cast<std::size_t>(i)].id && n.npcSelections[static_cast<std::size_t>(i)].has==selAtEntry[static_cast<std::size_t>(i)].has;
  require(selSame,"C5-4 latch: no spurious cycle on return to exploration");
 }
 // --- Video (C5-5): error/completion reported while paused (host model: between observeCinematicPresence calls) ---
 {
  // Error between renders: the fallback beats then run their full
  // durations from Fall on stepped ticks.
  HEAP_SESSION(e); stageTrigger(e,true,0,1);
  auto edge=idle(); edge[0].dodge=true; edge[0].fire=true;
  for(int t=0;t<5;t++) e.observeCinematicPresence(edge,1);
  require(e.videoPending==1,"C5-5 error: the video is pending across the renders");
  require(e.reportVideoEnded(1,1),"C5-5 error: the error report is accepted between renders");
  for(int t=0;t<5;t++) e.observeCinematicPresence(edge,1);
  require(e.videoPending==0 && e.transitionCutscene.beat==TransitionBeat::Fall && e.transitionCutscene.beatTicks==0,"C5-5 error: renders after the error advance nothing");
  int counted=0;
  for(;counted<300 && e.transitionCutscene.inBeats();counted++) e.step(idle(),1);
  require(counted==kTransitionFallTicks+kTransitionSummonTicks+kTransitionTransformTicks,"C5-5 error: stepped ticks run the full beats after a paused error");
  require(e.cinematic.state!=QteState::Inactive,"C5-5 error: the beats hand off to the QTE");
  // Completion between renders: stepped ticks then run the QTE
  // prelude from tick zero.
  HEAP_SESSION(c); stageTrigger(c,true,0,1);
  for(int t=0;t<5;t++) c.observeCinematicPresence(edge,1);
  require(c.reportVideoEnded(1,0),"C5-5 completion: the completion is accepted between renders");
  require(c.cinematic.state==QteState::CinematicStart && c.cinematic.stateTicks==0,"C5-5 completion: the QTE opens at tick zero");
  for(int t=0;t<5;t++) c.observeCinematicPresence(edge,1);
  require(c.cinematic.state==QteState::CinematicStart && c.cinematic.stateTicks==0,"C5-5 completion: renders after completion advance nothing");
  for(int t=0;t<10;t++) c.step(idle(),1);
  require(c.cinematic.state==QteState::CinematicStart && c.cinematic.stateTicks==10,"C5-5 completion: stepped ticks run the QTE prelude");
  awaitPrompt(c,1);
  require(c.cinematic.state==QteState::AwaitingInput,"C5-5 completion: the prompt opens after the paused completion");
 }
 // --- Video (C5-6): one Session::step during the video performs exactly one scan ---
 {
  // Runner level: one scan consumes the edge; a second scan with the
  // same inputs reports nothing. (scanSkip is idempotent for a fixed
  // input set, so the Session-level pins below go through the
  // handoff-tick QTE state and the trigger-tick edge timing.)
  TransitionCutscene c; c.begin(1,1.8f,1.8f,idle());
  auto edge=idle(); edge[0].aimHold=true;
  require(c.scanSkip(edge,1),"C5-6: the first scan reports the edge");
  require(!c.scanSkip(edge,1),"C5-6: a second scan with the same inputs reports nothing (prev consumed)");
  require(c.beat==TransitionBeat::Fall && c.beatTicks==0 && !c.skipped,"C5-6: scans never advance the beats or jump");
  // Session level: the skip step hands off WITHOUT stepping the QTE
  // in the same tick, proving the top-of-step scan returns before
  // the fight branch can step the QTE.
  HEAP_SESSION(s); stageTrigger(s,true,0,1);
  s.step(edge,1);
  require(s.videoPending==0 && s.transitionCutscene.beat==TransitionBeat::Qte && s.transitionCutscene.skipped,"C5-6: the skip hands off");
  require(s.cinematic.state==QteState::CinematicStart && s.cinematic.stateTicks==0,"C5-6: the handoff tick does not also step the QTE (single scan + early return)");
  s.step(idle(),1);
  require(s.cinematic.stateTicks==1,"C5-6: the QTE steps from the next tick");
  // Trigger-tick timing: the trigger tick's scan consumes the held
  // input exactly once (seeded, no skip); a fresh edge on a later
  // stepped tick skips.
  HEAP_SESSION(t); t.videoArmed=true; enterEntrance(t); runToFight(t,idle(),1); stageRing(t,1);
  t.arena.boss.height=1.8f; t.arena.targetHealth=0;
  auto grip=idle(); grip[0].aimHold=true;
  t.step(grip,1);
  require(t.videoPending==1,"C5-6: the trigger tick seeds the hold and does not skip");
  t.step(grip,1);
  require(t.videoPending==1,"C5-6: the held button does not skip on the next scan");
  t.step(idle(),1);
  require(t.videoPending==1,"C5-6: the release does not skip");
  t.step(edge,1);
  require(t.videoPending==0 && t.transitionCutscene.skipped,"C5-6: a fresh edge after release skips");
  require(t.cinematic.state==QteState::CinematicStart && t.cinematic.stateTicks==0,"C5-6: the skip handoff tick does not step the QTE");
 }
 std::cout<<"transition-cutscene: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}

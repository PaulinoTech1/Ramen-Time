// Golden phase-transition cutscenes (opening fight only, Boss 2026-11-16):
// the beat runner, the skip rule, the render-phase override, the sink
// choreography, the mash ending QTE for P2 to P3, the retry re-arm, and
// the rematch exclusion. The Arena freezes while the cutscene runs;
// success exempts the player from the transition ring (30 damage, radius
// 3.0) through the existing ringDodgeMask channel.
#include <cmath>
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/checkpoint.h"
#include "../gameplay/models.h"
#include "../gameplay/replay.h"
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
 // --- Skip: every member of the skip set, from every beat ---
 {
  const char* names[6]={"dodge","interact","collect","guard","charge","fire"};
  for(int m=0;m<6;m++) {
   for(int beat=0;beat<3;beat++) {
    TransitionCutscene c; auto in=idle();
    c.begin(1,0.f,0.f,in);
    for(int b=0;b<beat;b++) { int t=0; for(;t<c.beatDuration();t++) c.step(in,1); }
    auto edge=idle();
    if(m==0) edge[0].dodge=true; else if(m==1) edge[0].interact=true; else if(m==2) edge[0].collect=true;
    else if(m==3) edge[0].guard=true; else if(m==4) edge[0].charge=true; else edge[0].fire=true;
    require(c.step(edge,1),"a skip edge ends the beats");
    require(c.beat==TransitionBeat::Qte && c.skipped,"the skip hands off to the QTE");
    require(c.renderPhase(1)==2,"a skip snaps the transformation complete");
    (void)names;
   }
  }
 }
 // --- Skip: held at begin, non-members, disconnect, presence ---
 {
  TransitionCutscene c; auto held=idle(); held[0].dodge=true; held[0].interact=true;
  c.begin(1,0.f,0.f,held); // buttons held from before the cutscene seed the detectors
  require(!c.step(held,1),"a held button never skips");
  auto rel=idle(); require(!c.step(rel,1),"a release never skips");
  auto edge=idle(); edge[0].dodge=true;
  require(c.step(edge,1),"a fresh press after release skips");
 }
 {
  TransitionCutscene c; auto in=idle();
  c.begin(1,0.f,0.f,in);
  auto cancel=idle(); cancel[0].cancel=true; // cancel is the disconnect marker, not a player button
  require(!c.step(cancel,1),"cancel never skips");
  auto sticks=idle(); sticks[0].lockToggle=true; sticks[0].aimHold=true; sticks[0].x=1.f; sticks[0].z=-1.f;
  require(!c.step(sticks,1),"stick clicks and stick axes never skip");
  require(c.beat==TransitionBeat::Fall,"non-skip inputs leave the beats running");
  auto disc=idle(); disc[0].connected=false; disc[0].dodge=true;
  require(!c.step(disc,1),"a disconnected player's edge never skips");
  // A reconnect with the button still held cannot phantom-skip: the
  // detectors tracked the levels across the disconnect, with no
  // intervening release. (Any idle step in between WOULD reset the
  // detector: a release followed by a press is a genuine fresh edge.)
  auto held=idle(); held[0].dodge=true;
  require(!c.step(held,1),"a held button after reconnect never skips");
  auto rel=idle(); require(!c.step(rel,1),"a release never skips");
  auto edge=idle(); edge[0].dodge=true;
  require(c.step(edge,1),"a fresh press after release skips");
 }
 {
  // A non-present player's edge never skips, in a separate runner so
  // the absent slot's levels cannot contaminate the present slot.
  TransitionCutscene c; auto in=idle();
  c.begin(1,0.f,0.f,in);
  auto absent=idle(); absent[3].dodge=true;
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
  auto edge=idle(); edge[0].interact=true;
  require(c.step(edge,1),"a skip edge ends the Sink");
  require(!c.wellActive() && c.renderYOffset()==0.f && c.renderPhase(2)==3,"the skip closes the well and shows the new model grounded");
 }
 // --- QTE phase: edges belong to the prompt, not the runner ---
 {
  TransitionCutscene c; auto in=idle();
  c.begin(1,0.f,0.f,in);
  auto edge=idle(); edge[0].dodge=true; c.step(edge,1);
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
  Session s; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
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
  Session s; enterEntrance(s); runToFight(s,idle(),1);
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
  Session s; enterEntrance(s); runToFight(s,idle(),7);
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
  Session s; enterEntrance(s); runToFight(s,idle(),7);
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
  Session s; enterEntrance(s); runToFight(s,idle(),1);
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
  Session s; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.transitionCutscene.inBeats(),"the beats are running");
  auto edge=idle(); edge[0].interact=true; s.step(edge,1);
  require(!s.transitionCutscene.inBeats() && s.transitionCutscene.skipped,"one edge skips the remaining beats");
  require(s.cinematic.state!=QteState::Inactive,"the QTE begins on the skip tick");
  awaitPrompt(s,1);
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
  require(s.cinematic.results[0].success,"the prompt still needs its own press after a skip");
 }
 // --- Session: retries replay the cinematics (done flags reset on fight start) ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1);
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
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.targetHealth=0; s.step(idle(),1);
  awaitFinish(s,1);
  require(s.phoenixCinematicDone,"the first fight ran the cinematic");
  s.restartFight(1);
  require(!s.phoenixCinematicDone && !s.poltriumphCinematicDone,"restartFight re-arms both cinematics");
 }
 // --- Session: no cinematic when the whole party is down ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.players[0].health=0;
  s.arena.targetHealth=0; s.step(idle(),1);
  require(!s.cinematicActive() && s.cinematicDef==nullptr,"no cinematic runs with no living player");
  require(s.arena.boss.state==BossState::Transition,"the transition proceeds without the cinematic");
 }
 // --- Session: disconnect during the beats never stalls them ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  auto disc=idle(); disc[0].connected=false;
  int bt=0; for(;bt<200 && s.transitionCutscene.inBeats();bt++) s.step(disc,1);
  require(!s.transitionCutscene.inBeats(),"the beats complete on schedule with a disconnected player");
  require(s.cinematic.state!=QteState::Inactive,"the QTE begins after the beats");
 }
 // --- Session: 12-player mash, all succeed ---
 {
  Session s; enterEntrance(s); runToFight(s,idle(),4095);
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
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.targetHealth=0; s.step(idle(),1); // trigger tick: the camera still has last tick's state
  s.step(idle(),1); // the close-up lands on the next tick
  const auto f=s.camera.frame();
  require(f.zoom==1.6f,"the beats hold the close-up zoom");
  require(f.panX==std::clamp(s.arena.boss.x,-8.f,8.f) && f.panZ==std::clamp(s.arena.boss.z,-8.f,8.f),"the beats hold the close-up on the boss");
  Session r; r.reducedMotion=true; enterEntrance(r); runToFight(r,idle(),1);
  r.arena.targetHealth=0; r.step(idle(),1); r.step(idle(),1);
  const auto g=r.camera.frame(); const auto base=gameplayCameraFrame();
  require(g.zoom==base.zoom && g.panX==base.panX && g.panZ==base.panZ && g.tiltY==base.tiltY && g.tiltZ==base.tiltZ && g.offsetY==base.offsetY,"reduced motion pins the gameplay frame during the beats");
 }
 // --- Render helper: phase override, windup, offset, inactive identity ---
 {
  GoldenChicken b; b.phase=1; b.state=BossState::Approach; b.height=0;
  GoldenChicken b2; b2.phase=2; b2.state=BossState::Approach; b2.height=0;
  const auto m1=buildTransitionChickenModel(b,600,30,0.f,600,1,false,0.f);
  const auto d1=buildChickenModel(b,600,30,0.f,true,600);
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
  const auto direct=buildChickenModel(b2,600,30,0.f,true,600);
  require(over.parts.size()==direct.parts.size(),"the phase override builds the new phase's parts");
  const auto bbOver=modelBounds(over), bbDirect=modelBounds(direct);
  require(bbOver.minX==bbDirect.minX && bbOver.maxY==bbDirect.maxY,"the phase override matches the direct build");
  const auto bb1=modelBounds(m1);
  require(bbOver.maxY!=bb1.maxY || bbOver.minX!=bb1.minX,"the override model differs from the old phase model");
  GoldenChicken tele; tele.phase=1; tele.state=BossState::Telegraph; tele.height=0;
  const auto raised=buildTransitionChickenModel(b,600,30,0.f,600,1,true,0.f);
  const auto teleDirect=buildChickenModel(tele,600,30,0.f,true,600);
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
  Session s; enterEntrance(s); runToFight(s,idle(),1);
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
   Session s; enterEntrance(s); runToFight(s,idle(),1);
   s.arena.boss.height=1.2f;
   s.arena.targetHealth=0; s.step(idle(),1);
   auto edge=idle(); edge[0].dodge=true; s.step(edge,1); // skip the beats on the same tick in both runs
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
  Session s;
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
 std::cout<<"transition-cutscene: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}

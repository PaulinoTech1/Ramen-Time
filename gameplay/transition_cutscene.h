// Golden phase-transition cutscenes (opening fight only, Boss 2026-11-16):
// the beat runner that plays the non-interactive beats between a phase
// defeat and the ending QTE. P1 to P2: the chicken falls to the ground,
// summons black flames from its hands (read as wing tips raised and
// spread: no hands exist), and coats itself. P2 to P3: the chicken falls
// into its own black hole and emerges deranged green.
//
// The runner is TRANSIENT Session state, like QteSequence: it is never
// serialized, never hashed, and a save mid-cutscene restarts from the
// trigger boundary (the transition re-arms; the beats replay). The
// checkpoint validator FORCES this shape: boss height must stay in
// [0, 2.2] (a negative sink height would fail validation on load) and
// blackHoleActive requires phase 2 + Execute + the BlackHole attack (a
// cutscene well set on the boss would fail validation too). So the sink
// is a RENDER offset applied after model validation (the farewell
// pattern in models.h), the well is a transient Session flag drawn by
// native.cpp at the boss position, and the boss state is never touched.
//
// Skip: a fresh L2 edge (aimHold), read native-side during the
// non-interactive beats or the video, skips the remaining beats and
// starts the ending QTE. L2 is the ONLY skip button (Boss 2026-11-17):
// mashing the action buttons (dodge, interact, collect, guard, charge,
// fire) through a phase change ate the Depths video in 0.09 s on the
// Pixel, so action buttons never skip. L2 held to aim when the phase
// ends is seeded held, so only a release and a fresh press skips.
// Cancel is NOT a player button (Java sets it on device disconnect)
// and never skips; lockToggle never skips; stick axes never skip
// (a held stick must not eat the cutscene). Once the ending QTE prompt
// is live it is NOT skippable: the runner has handed off to QteSequence
// and edges belong to the prompt. Pause freezes beats because the Java
// pause overlay stops Session::step entirely (no step runs, no beat
// advances, no edge is observed). Disconnects do not stall beats (beats
// are timed, not input-gated); a disconnected player's edges never
// count, and the edge detectors keep tracking levels across a disconnect
// so a reconnect with the button still held cannot phantom-skip. The
// ending QTE keeps its own disconnect-suspend rules (qte.h).
//
// Determinism: the runner is a pure function of inputs plus state. No
// RNG, no wall clock. Skip edges come from the recorded input slots, so
// a replay re-simulates the same beats and the same skip.
//
// Pre-rendered video phase: when Session::videoPending is set, the
// runner stays frozen at Fall (beatTicks 0) while Java plays a
// wall-clock video, and scanSkip() provides beat-identical skip
// without advancing beats; jumpToQte() lands the ending-QTE render
// state on handoff. The video phase is entered only when armed (see
// session.h); unarmed, this file behaves exactly as before.
#pragma once
#include <algorithm>
#include <array>
#include <string>
#include "arena.h" // Input
namespace ramen {
// Beat durations in ticks (60 Hz). Named constants, pinned in tests, so
// retuning a beat is a one-line change.
inline constexpr int kTransitionFallTicks=45; // the fall from flight height (0.75 s)
inline constexpr int kTransitionSettleTicks=15; // already grounded: a breath before the next beat (0.25 s)
inline constexpr int kTransitionSummonTicks=60; // wings rise, flames summoned (1.0 s)
inline constexpr int kTransitionTransformTicks=30; // the model swap, ringed (0.5 s)
inline constexpr int kTransitionSinkTicks=60; // the fall into the black hole (1.0 s)
inline constexpr int kTransitionEmergeTicks=45; // the deranged rise (0.75 s)
// The sink depth: the model validators cap every valid Golden model at
// 4.0 units tall, so a 4.0 render offset submerges any valid model fully
// below the floor plane. Pinned against the anime builders in tests.
inline constexpr float kTransitionSinkDepth=4.f;
// Previous-tick level of the skip button (L2), per player. Seeded from
// the trigger tick's inputs so L2 held from before the cutscene never
// counts as a skip edge (the QTE's seeding rule, applied to beats).
struct TransitionSkipPrev { bool aimHold{}; };
enum class TransitionBeat { Inactive, Fall, Summon, Transform, Sink, Emerge, Qte };
struct TransitionCutscene {
 TransitionBeat beat{TransitionBeat::Inactive};
 int fromPhase{0}; // 1 or 2: the phase that just ended; the new phase is fromPhase+1
 int beatTicks{0}; // ticks elapsed in the current beat
 float fallFromHeight{0.f}; // the height the fall renders FROM (live height, or the stashed pre-transition height)
 float baseHeight{0.f}; // the gameplay height baked into the model build (frozen while the Arena is frozen)
 std::array<TransitionSkipPrev,12> prev{};
 bool skipped{false}; // a skip edge ended the beats (observability for tests and the report)
 bool active() const { return beat!=TransitionBeat::Inactive; }
 bool inBeats() const { return active() && beat!=TransitionBeat::Qte; }
 int transitionTo() const { return fromPhase+1; }
 void reset() { *this=TransitionCutscene{}; }
 // Begin the beats for a completed phase. fallFrom is the height the
 // fall renders from: the live boss height when the cinematic starts
 // before the transition, the stashed pre-transition height when the
 // Arena already began it (beginTransition zeroes the live height).
 // base is the live gameplay height at trigger time: the render offset
 // is RELATIVE to it (the model builds at the frozen gameplay height),
 // so the fall never double-counts height when the transition has not
 // begun yet. Both are clamped to the checkpoint height range.
 void begin(int completedPhase,float fallFrom,float base,const std::array<Input,12>& in) {
  reset();
  fromPhase=completedPhase;
  fallFromHeight=std::clamp(fallFrom,0.f,2.2f);
  baseHeight=std::clamp(base,0.f,2.2f);
  beat=TransitionBeat::Fall;
  seedPrev(in);
 }
 void seedPrev(const std::array<Input,12>& in) {
  for(int i=0;i<12;i++) prev[static_cast<std::size_t>(i)]={in[static_cast<std::size_t>(i)].aimHold};
 }
 // One scan of every slot: updates prev[] for every slot (so a reconnect
 // with L2 still held cannot phantom-skip) and reports whether any
 // present, connected player made a fresh L2 edge.
 bool skipEdge(const std::array<Input,12>& in,unsigned presence) {
  presence&=4095u;
  bool skip=false;
  for(unsigned i=0;i<12;i++) {
   const auto& cur=in[i];
   auto& pv=prev[i];
   const bool edge=cur.aimHold && !pv.aimHold;
   pv={cur.aimHold};
   if(edge && (presence&(1u<<i))!=0 && cur.connected) skip=true;
  }
  return skip;
 }
 int beatDuration() const {
  switch(beat) {
   case TransitionBeat::Fall: return fallFromHeight>0.05f?kTransitionFallTicks:kTransitionSettleTicks;
   case TransitionBeat::Summon: return kTransitionSummonTicks;
   case TransitionBeat::Transform: return kTransitionTransformTicks;
   case TransitionBeat::Sink: return kTransitionSinkTicks;
   case TransitionBeat::Emerge: return kTransitionEmergeTicks;
   default: return 0;
  }
 }
 // Progress through the current beat, 0..1. The QTE phase reports 1.
 float beatProgress() const {
  if(beat==TransitionBeat::Qte) return 1.f;
  const int d=beatDuration();
  if(d<=0) return 0.f;
  return std::clamp(static_cast<float>(beatTicks)/static_cast<float>(d),0.f,1.f);
 }
 // Advance one tick. Returns true exactly once, on the tick the beats
 // finish (the caller begins the ending QTE). A skip edge finishes the
 // beats immediately, from any beat. Inactive or already handed off:
 // returns false and changes nothing.
 bool step(const std::array<Input,12>& in,unsigned presence) {
  if(!inBeats()) return false;
  if(skipEdge(in,presence)) { skipped=true; beat=TransitionBeat::Qte; beatTicks=0; return true; }
  ++beatTicks;
  if(beatTicks<beatDuration()) return false;
  beatTicks=0;
  switch(beat) {
   case TransitionBeat::Fall: beat=fromPhase==1?TransitionBeat::Summon:TransitionBeat::Sink; return false;
   case TransitionBeat::Summon: beat=TransitionBeat::Transform; return false;
   case TransitionBeat::Transform: beat=TransitionBeat::Qte; return true;
   case TransitionBeat::Sink: beat=TransitionBeat::Emerge; return false;
   case TransitionBeat::Emerge: beat=TransitionBeat::Qte; return true;
   default: return false;
  }
 }
 // Scan for a skip edge WITHOUT advancing the beats: the pre-rendered
 // video phase waits on wall-clock playback while the runner stays
 // frozen at Fall, but skip must behave exactly as during beats. Same
 // set, same seeding, same presence/connected gating as step(): prev[]
 // updates for every slot on every scan, so a reconnect with the
 // button still held cannot phantom-skip, and a disconnect never
 // stalls the video. Returns true when a skip edge fired. Inactive or
 // already handed off: returns false and changes nothing, like step().
 bool scanSkip(const std::array<Input,12>& in,unsigned presence) {
  if(!inBeats()) return false;
  return skipEdge(in,presence);
 }
 // Jump the frozen runner to the ending-QTE render state: the video
 // handoff lands exactly on the beat path's terminal frame (new model,
 // rendered height 0, no wings, no well, no ring) by preserving the
 // begin() captures and writing only beat/beatTicks/skipped. Inactive:
 // no-op.
 void jumpToQte(bool wasSkipped) {
  if(!active()) return;
  beat=TransitionBeat::Qte; beatTicks=0; skipped=wasSkipped;
 }
 // The phase the renderer draws. During the fall, summon, and sink the
 // OLD model renders (the transformation has not happened yet); from the
 // transform beat on, including the ending QTE, the NEW model renders
 // (a skip snaps the transformation complete: the player asked to pass
 // it). Inactive: the gameplay phase, unchanged.
 int renderPhase(int gameplayPhase) const {
  if(!active()) return gameplayPhase;
  switch(beat) {
   case TransitionBeat::Fall: case TransitionBeat::Summon: case TransitionBeat::Sink: return fromPhase;
   default: return fromPhase+1;
  }
 }
 // The render Y offset for the boss model, applied after validation
 // (the farewell pattern), RELATIVE to the frozen gameplay height: the
 // rendered height is gameplay height + offset. The fall descends from
 // the captured height to the ground; the summon, transform, and QTE
 // hold the model grounded (offset -base); the sink descends below the
 // floor into the well; the emerge rises back out. Zero when inactive.
 // Boundary note: when the transition has not begun yet, the outcome
 // tick resets the runner while gameplay height is still live, so a
 // render landing exactly between the outcome and the Arena's next step
 // (which zeroes height in beginTransition) shows one frame at the live
 // height. The steps loop almost always runs both in one frame; the
 // artifact is one frame, same class as the transition tick's own snap.
 float renderYOffset() const {
  if(!active()) return 0.f;
  const float p=beatProgress();
  switch(beat) {
   case TransitionBeat::Fall: return fallFromHeight*(1.f-p)-baseHeight;
   case TransitionBeat::Sink: return -baseHeight-kTransitionSinkDepth*p;
   case TransitionBeat::Emerge: return -baseHeight-kTransitionSinkDepth*(1.f-p);
   default: return -baseHeight;
  }
 }
 // The summon beat renders the wings raised (the engine windup pose, via
 // the render copy's Telegraph state): wing tips up and spread, the only
 // way "flames from the hands" can read with no hands and no IK.
 bool wingsRaised() const { return beat==TransitionBeat::Summon; }
 // The sink beat draws the black-hole well AT the boss (the existing well
 // geometry, transient, no gameplay effect: the Arena is frozen and the
 // pull loop never runs during the cutscene).
 bool wellActive() const { return beat==TransitionBeat::Sink; }
 // The transformation ring's expansion, 0..1, during the transform and
 // emerge beats; -1 when no beat ring draws. The existing transition
 // ring (frozen timer, static radius) is suppressed while beats run, so
 // exactly one ring owns the visual.
 float ringProgress() const {
  if(beat==TransitionBeat::Transform || beat==TransitionBeat::Emerge) return beatProgress();
  return -1.f;
 }
};
// Display text for the transition beats, for the Java HUD (Batch P2,
// A10): the transition title plus the skip token, or empty when the
// beats are not running. The beats carry no QTE prompt (the ending
// QTE begins only when the beats finish), so cinematicDisplay
// returns empty throughout the beats and the HUD had no signal that
// a skippable cutscene was running. The token is content-free: Java
// strips it, shows the title, and composes the skip line from the
// player's own Explore binding (FightHudPolicy). The token never
// matches a QTE action, so the central cue stays hidden during the
// beats. During the video phase the runner stays frozen at Fall
// with inBeats() true, so the text is served then too; the video
// overlay covers the HUD while it plays, and the line reads again
// the moment the beats resume. An out-of-range transition target
// serves nothing (fail closed, no title, no token).
inline std::string transitionBeatDisplay(const TransitionCutscene& t) {
 if(!t.inBeats()) return "";
 if(t.transitionTo()==2) return "PHOENIX FLOWER\nSKIPPABLE";
 if(t.transitionTo()==3) return "POLTRIUMPH\nSKIPPABLE";
 return "";
}
} // namespace ramen

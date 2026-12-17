#pragma once
// The Medicinal Bowl (story quest 9), made playable: the blind trial.
//
// The researcher's results are modest; her colleague's are large and,
// she says carefully, "optimistic". At the counter she asks the party
// to help her run a blind trial. In the Market's south-east corner she
// sets covered bowls on a trestle table and lifts one lid: that bowl
// holds the Vinegar Tare. Her colleague then swaps the bowls around,
// faster each round, and when the swapping stops, shouts which bowl the
// tare is in. Stand on the mat in front of the bowl you tracked to make
// the call. Six rounds: three bowls, then four.
//
// The game in it: the swaps are always honest, but her colleague is
// right only twice in six rounds, and loudest when wrong. A player who
// follows the bowl beats the claims; one who follows the shouting gets
// the colleague's hit rate. Walking along with the bowl during the
// swaps is allowed and is the trick: the call only locks once the
// swapping stops.
//
// The ending follows from the log, never from a menu pick:
//  - 5 or 6 calls right: "Responsible science" (option 0), and if at
//    least three of those were right where the colleague was wrong,
//    the debrief also offers "The fraud is exposed" (option 1). That
//    one is a real choice: it costs the researcher her collaborator
//    and pays nothing. (With the colleague right only twice, any log
//    with five right holds at least three such calls; the count keeps
//    the condition honest if the tuning changes.)
//  - 3 or 4 right: "Inconclusive" (option 2).
//  - fewer: nothing to show yet; run the trial again.
//
// Chain state lives in QuestLog.marks[9] (persisted in RTQUEST): bit 7
// marks the trial format, the branch stage advanceParam (3) masks the
// step (1 = trialling, 2 = logged), bits 2..4 hold the right calls and
// bits 5..6 the contradictions (capped at 3). A byte without bit 7
// reads as a fresh quest. The result stage carries 0. The run itself
// is transient.
//
// Theme strand (docs/narrative/ramen_society.md): the pharmaceutical
// people who measure what a bowl does to a body, and the gap between a
// careful claim and an exciting one. Fiction; asserts no real fact and
// names no real person.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "arena.h"
#include "quest_records.h"
#include "quests.h"
#include "world.h"
namespace ramen {
inline constexpr int kMedicinalQuest=9;
inline constexpr int kTrialRounds=6;
inline constexpr int kTrialMaxBowls=4;
inline constexpr int kTrialFormatBit=0x80;
inline constexpr int kTrialCorrectShift=2, kTrialCorrectMask=0x1C;
inline constexpr int kTrialContraShift=5, kTrialContraMask=0x60, kTrialContraCap=3;
inline constexpr int kTrialResponsible=5;  // right calls for option 0
inline constexpr int kTrialExpose=3;       // right-where-he-was-wrong calls that also open option 1
inline constexpr int kTrialInconclusive=3; // right calls for option 2
inline constexpr int kTrialColleagueRight=2; // rounds the colleague's claim is right, of six
// The trestle table in the Market's south-east corner: clear of the
// south gate (|x| < 1.35 at z 8.78), the storm rally spot (2, 4), the
// WooBox cabinet (5.2, 5.2), the debate square and every roster NPC.
inline constexpr float kTrialTableX=3.3f, kTrialTableZ=7.0f, kTrialBowlSpacing=1.0f;
inline constexpr float kTrialMatZ=6.1f, kTrialMatRadius=0.42f;
inline constexpr float kTrialStartX=3.3f, kTrialStartZ=5.2f, kTrialStartRadius=0.5f;
inline constexpr int kTrialStartDwell=45;
inline constexpr float kTrialResearcherX=3.3f, kTrialResearcherZ=7.75f;
inline constexpr float kTrialColleagueX=5.75f, kTrialColleagueZ=7.0f;
// Timing, in ticks (60 a second).
inline constexpr int kTrialShowTicks=100;   // the tare's lid is up
inline constexpr int kTrialCallTicks=420;   // 7 s to stand at a bowl once the swapping stops
inline constexpr int kTrialLockTicks=36;    // 0.6 s standing at one mat locks the call
inline constexpr int kTrialRevealTicks=100; // the lid comes up on the call
inline constexpr float kTrialSwapArc=0.38f; // how far a moving bowl swings off the row
struct TrialRoundDef { int bowls; int swaps; int swapTicks; };
inline constexpr std::array<TrialRoundDef,kTrialRounds> kTrialRoundDefs{{
 {3,3,40},{3,4,34},{4,4,34},{4,5,30},{4,6,28},{4,7,26},
}};

inline int trialStepMask() {
 const QuestRecord* rec=questRecord(kMedicinalQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int trialMarks(const QuestLog& log) { return static_cast<int>(log.marks[static_cast<std::size_t>(kMedicinalQuest)]); }
inline int trialChainStep(const QuestLog& log) {
 const int m=trialMarks(log);
 if((m&kTrialFormatBit)==0) return 0;
 const int step=m&trialStepMask();
 return step<=2?step:0;
}
inline bool trialRunning(const QuestLog& log) { return trialChainStep(log)==1; }
inline bool trialLogged(const QuestLog& log) { return trialChainStep(log)==2; }
inline int trialCorrect(const QuestLog& log) { return trialLogged(log)?std::min(kTrialRounds,(trialMarks(log)&kTrialCorrectMask)>>kTrialCorrectShift):0; }
inline int trialContradictions(const QuestLog& log) { return trialLogged(log)?(trialMarks(log)&kTrialContraMask)>>kTrialContraShift:0; }
inline void trialStart(QuestLog& log) {
 log.marks[static_cast<std::size_t>(kMedicinalQuest)]=static_cast<std::uint8_t>(kTrialFormatBit|(1&trialStepMask()));
}
inline void trialRecord(QuestLog& log,int correct,int contradictions) {
 const int c=std::clamp(correct,0,kTrialRounds), k=std::clamp(contradictions,0,kTrialContraCap);
 log.marks[static_cast<std::size_t>(kMedicinalQuest)]=static_cast<std::uint8_t>(kTrialFormatBit|(2&trialStepMask())|(c<<kTrialCorrectShift)|(k<<kTrialContraShift));
}
// The ending the log earns from "Show her the log", in the record's
// option order (0 responsible science, 2 inconclusive), or -1.
inline int trialEarnedOptionFor(bool logged,int correct) {
 if(!logged) return -1;
 if(correct>=kTrialResponsible) return 0;
 if(correct>=kTrialInconclusive) return 2;
 return -1;
}
inline bool trialExposeEarnedFor(bool logged,int correct,int contradictions) {
 return logged && correct>=kTrialResponsible && contradictions>=kTrialExpose;
}
inline int trialEarnedOption(const QuestLog& log) { return trialEarnedOptionFor(trialLogged(log),trialCorrect(log)); }
inline bool trialExposeEarned(const QuestLog& log) { return trialExposeEarnedFor(trialLogged(log),trialCorrect(log),trialContradictions(log)); }
inline bool trialQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kMedicinalQuest)]==2 && log.choices[static_cast<std::size_t>(kMedicinalQuest)]==0;
}
// Bowl slot x on the table, west to east.
inline float trialSlotX(int slot,int bowls) {
 return kTrialTableX+(static_cast<float>(slot)-static_cast<float>(bowls-1)*0.5f)*kTrialBowlSpacing;
}
inline bool trialOnStart(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return false;
 const float dx=x-kTrialStartX,dz=z-kTrialStartZ;
 return dx*dx+dz*dz<=kTrialStartRadius*kTrialStartRadius;
}
// The mat a position stands on, or -1.
inline int trialMatAt(float x,float z,int bowls) {
 for(int s=0;s<bowls;s++) {
  const float dx=x-trialSlotX(s,bowls),dz=z-kTrialMatZ;
  if(dx*dx+dz*dz<=kTrialMatRadius*kTrialMatRadius) return s;
 }
 return -1;
}

// --- The trial run (transient). ---
enum class TrialPhase { Show, Shuffle, Call, Reveal };
enum class TrialEvent { None, RoundStart, Shuffling, Claim, Right, Wrong, Finished };
struct MedicinalTrialRun {
 bool active{};
 int round{};
 TrialPhase phase{TrialPhase::Show};
 int phaseTicks{};
 std::array<int,kTrialMaxBowls> at{}; // at[slot] = bowl id; bowl 0 holds the tare
 int swapA{-1}, swapB{-1}, swapsDone{}, swapTick{};
 std::array<std::uint8_t,kTrialRounds> colleagueRight{};
 int claim{-1}, called{-1}, lockSlot{-1}, lockTicks{};
 int correct{}, contradictions{}, followed{}, colleagueHits{};
 bool lastRight{}; int lastTare{-1};
 std::array<std::int8_t,kTrialRounds> results{}; // per round: 0 not yet, 1 right, -1 wrong
 std::uint32_t rng{1};
 std::uint32_t next() { rng=rng*1664525u+1013904223u; return rng>>8; }
 const TrialRoundDef& def() const { return kTrialRoundDefs[static_cast<std::size_t>(std::clamp(round,0,kTrialRounds-1))]; }
 int bowls() const { return def().bowls; }
 void start(int attempt) {
  *this=MedicinalTrialRun{};
  active=true;
  // Deterministic per attempt: a retry is a new trial, never the same one.
  rng=static_cast<std::uint32_t>(std::max(0,attempt))*2654435761u+0x51ED270Bu;
  // The colleague is right in exactly two of the six rounds.
  for(int k=0;k<kTrialColleagueRight;) {
   const int r=static_cast<int>(next()%static_cast<std::uint32_t>(kTrialRounds));
   if(colleagueRight[static_cast<std::size_t>(r)]==0) { colleagueRight[static_cast<std::size_t>(r)]=1; ++k; }
  }
  beginRound();
 }
 void abandon() { *this=MedicinalTrialRun{}; }
 void beginRound() {
  phase=TrialPhase::Show; phaseTicks=0;
  for(int s=0;s<kTrialMaxBowls;s++) at[static_cast<std::size_t>(s)]=s;
  // The tare starts in a random slot: bowl 0 trades places with it.
  const int start=static_cast<int>(next()%static_cast<std::uint32_t>(bowls()));
  std::swap(at[0],at[static_cast<std::size_t>(start)]);
  swapA=swapB=-1; swapsDone=0; swapTick=0;
  claim=called=lockSlot=-1; lockTicks=0;
 }
 int tareSlot() const {
  for(int s=0;s<bowls();s++) if(at[static_cast<std::size_t>(s)]==0) return s;
  return -1;
 }
 bool swapping() const { return phase==TrialPhase::Shuffle && swapA>=0; }
 float swapProgress() const { return swapping()?static_cast<float>(swapTick)/static_cast<float>(def().swapTicks):0.f; }
 // Where bowl id is drawn: its slot, or on its arc mid-swap. The bowl
 // leaving the west slot swings toward the player (+z); its partner
 // swings away, so two bowls never pass through each other.
 void bowlPosition(int id,float& x,float& z) const {
  const int n=bowls();
  int slot=0;
  for(int s=0;s<n;s++) if(at[static_cast<std::size_t>(s)]==id) slot=s;
  x=trialSlotX(slot,n); z=kTrialTableZ;
  if(!swapping()) return;
  const float t=swapProgress(), ease=t*t*(3.f-2.f*t), arc=std::sin(t*3.14159265f)*kTrialSwapArc;
  const int lo=std::min(swapA,swapB), hi=std::max(swapA,swapB);
  if(slot==lo) { x=trialSlotX(lo,n)+(trialSlotX(hi,n)-trialSlotX(lo,n))*ease; z=kTrialTableZ-arc; }
  else if(slot==hi) { x=trialSlotX(hi,n)+(trialSlotX(lo,n)-trialSlotX(hi,n))*ease; z=kTrialTableZ+arc; }
 }
 bool lidUp(int id) const {
  if(phase==TrialPhase::Show) return id==0;
  if(phase==TrialPhase::Reveal) return id==0 || (called>=0 && id==at[static_cast<std::size_t>(called)]);
  return false;
 }
 int ticksLeftToCall() const { return phase==TrialPhase::Call?std::max(0,kTrialCallTicks-phaseTicks):0; }
 int pickClaim() {
  const int tare=tareSlot(), n=bowls();
  if(colleagueRight[static_cast<std::size_t>(round)]!=0) return tare;
  const int off=1+static_cast<int>(next()%static_cast<std::uint32_t>(n-1));
  return (tare+off)%n;
 }
 // One exploration tick. walkers are this tick's positions; humans the
 // human slots (companions neither call nor stand on the mats).
 TrialEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return TrialEvent::None;
  ++phaseTicks;
  switch(phase) {
  case TrialPhase::Show:
   if(phaseTicks==1) return TrialEvent::RoundStart;
   if(phaseTicks>=kTrialShowTicks) { phase=TrialPhase::Shuffle; phaseTicks=0; return TrialEvent::Shuffling; }
   return TrialEvent::None;
  case TrialPhase::Shuffle: {
   const int n=bowls();
   if(swapA<0) {
    swapA=static_cast<int>(next()%static_cast<std::uint32_t>(n));
    swapB=(swapA+1+static_cast<int>(next()%static_cast<std::uint32_t>(n-1)))%n;
    swapTick=0;
   }
   if(++swapTick>=def().swapTicks) {
    std::swap(at[static_cast<std::size_t>(swapA)],at[static_cast<std::size_t>(swapB)]);
    swapA=swapB=-1; ++swapsDone;
    if(swapsDone>=def().swaps) {
     phase=TrialPhase::Call; phaseTicks=0; claim=pickClaim();
     return TrialEvent::Claim;
    }
   }
   return TrialEvent::None;
  }
  case TrialPhase::Call: {
   int mat=-1;
   for(unsigned i=0;i<12 && mat<0;i++) {
    if((humans&(1u<<i))==0) continue;
    mat=trialMatAt(walkers[i].x,walkers[i].z,bowls());
   }
   if(mat<0) { lockSlot=-1; lockTicks=0; }
   else if(mat==lockSlot) ++lockTicks;
   else { lockSlot=mat; lockTicks=1; }
   if(lockTicks>=kTrialLockTicks) called=lockSlot;
   else if(phaseTicks<kTrialCallTicks) return TrialEvent::None;
   // The call locks (or time runs out with no call): the lids come up.
   const int tare=tareSlot();
   lastTare=tare;
   lastRight=called>=0 && called==tare;
   if(claim==tare) ++colleagueHits;
   if(lastRight) { ++correct; if(claim!=tare) ++contradictions; }
   if(called>=0 && called==claim) ++followed;
   results[static_cast<std::size_t>(round)]=static_cast<std::int8_t>(lastRight?1:-1);
   phase=TrialPhase::Reveal; phaseTicks=0; lockSlot=-1; lockTicks=0;
   return lastRight?TrialEvent::Right:TrialEvent::Wrong;
  }
  case TrialPhase::Reveal:
   if(phaseTicks<kTrialRevealTicks) return TrialEvent::None;
   if(++round>=kTrialRounds) { round=kTrialRounds-1; active=false; return TrialEvent::Finished; }
   beginRound();
   return TrialEvent::None;
  }
  return TrialEvent::None;
 }
};

// --- Lines. ---
inline std::string trialBowlName(int slot) { return "bowl "+std::to_string(slot+1); }
inline std::string trialGoalText(const MedicinalTrialRun& run) {
 if(!run.active) return "";
 std::string out="The Medicinal Bowl: trial "+std::to_string(run.round+1)+" of "+std::to_string(kTrialRounds)+", "+std::to_string(run.correct)+" right.";
 switch(run.phase) {
 case TrialPhase::Show: out+=" She lifts one lid: that bowl holds the Vinegar Tare. Watch it."; break;
 case TrialPhase::Shuffle: out+=" Her colleague is swapping the bowls. Keep your eye on the tare."; break;
 case TrialPhase::Call:
  out+=" Stand on the mat in front of the tare's bowl. Her colleague says "+trialBowlName(run.claim)+". "
   +std::to_string((run.ticksLeftToCall()+59)/60)+" s left.";
  break;
 case TrialPhase::Reveal: out+=run.lastRight?" Right.":" Wrong."; break;
 }
 return out;
}
inline const char* trialClaimLine(int round) {
 static constexpr const char* lines[]={
  "\"Bowl {s}. I would stake the grant on it.\"",
  "\"{s}! The effect size is enormous.\"",
  "\"Obviously bowl {s}. Look at the steam.\"",
  "\"{s}. Our preliminary data is very preliminary, and very clear.\"",
  "\"Bowl {s}, with ninety-nine percent confidence. Roughly.\"",
  "\"{s}! Write it down before the data changes.\"",
 };
 return lines[((round%6)+6)%6];
}
inline std::string trialClaimText(const MedicinalTrialRun& run) {
 std::string line=trialClaimLine(run.round);
 const auto pos=line.find("{s}");
 if(pos!=std::string::npos) line.replace(pos,3,std::to_string(run.claim+1));
 return "Her colleague: "+line;
}
inline std::string trialRevealText(const MedicinalTrialRun& run) {
 if(run.called<0) return "No call. She lifts the lid on "+trialBowlName(run.lastTare)+": the tare. She writes \"no call\" in the log.";
 if(run.lastRight && run.claim!=run.lastTare) return "Right: "+trialBowlName(run.lastTare)+". Her colleague looks at the ceiling. She writes it down without smiling.";
 if(run.lastRight) return "Right: "+trialBowlName(run.lastTare)+". Her colleague says \"told you\". She writes that down too.";
 return "Wrong: plain broth. The tare was in "+trialBowlName(run.lastTare)+". She writes that down too.";
}
inline std::string trialFinishedText(const MedicinalTrialRun& run) {
 std::string out="Six trials. You called "+std::to_string(run.correct)+" right; her colleague, "+std::to_string(run.colleagueHits)+". ";
 out+=trialEarnedOptionFor(true,run.correct)<0?"That is not much of a log. Take it to the counter, or run the trial again.":"Take the log to the counter.";
 return out;
}
inline std::string trialWaitingLine() {
 return "The Medicinal Bowl: the researcher has set out covered bowls on the trestle table in the Market's south-east corner. Step onto the chalk X in front of it to start the blind trial.";
}
inline constexpr const char* kTrialLeftText="She covers the bowls. A blind trial has to run all six rounds; step back onto the chalk X when you are ready.";

// --- The brief and debrief at the counter. ---
enum class TrialStage { Closed, Brief, Debrief };
enum class TrialOutcome { Open, Started, Resolved, Closed };
enum class TrialRow { ShowLog, Expose, Again };
struct MedicinalModal {
 TrialStage stage{TrialStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1}; int attempts{};
 static constexpr int kMaxAttempts=3;
 bool canRetry() const { return attempts<kMaxAttempts; }
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=TrialStage::Closed; }
 void begin(TrialStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=TrialStage::Closed; requireRelease(); }
 // The debrief's rows: the log, the colleague's misses when earned,
 // then another run.
 static int rowCount(const QuestLog& log,TrialStage s) { return s==TrialStage::Debrief && trialExposeEarned(log)?3:2; }
 static TrialRow row(const QuestLog& log,int index) {
  if(index==0) return TrialRow::ShowLog;
  if(index==1 && trialExposeEarned(log)) return TrialRow::Expose;
  return TrialRow::Again;
 }
 TrialOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
  bool confirm=false,back=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; backHeld[i]=true; continue; } // joiner rule
   back=back || (in[i].dodge && !backHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); backHeld[i]=in[i].dodge;
   const bool down=in[i].interact || in[i].fire;
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(!open()) return TrialOutcome::Closed;
  const int rows=rowCount(log,stage);
  selection=((selection%rows)+rows)%rows;
  if(back) { close(); deferredAt=clock; return TrialOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+rows)%rows; return TrialOutcome::Open; }
  if(!confirm) return TrialOutcome::Open;
  if(stage==TrialStage::Brief) {
   if(selection==0) { trialStart(log); close(); deferredAt=clock; return TrialOutcome::Started; }
   close(); deferredAt=clock; return TrialOutcome::Closed;
  }
  const TrialRow r=row(log,selection);
  if(r==TrialRow::ShowLog) {
   const int earned=trialEarnedOption(log);
   if(earned<0 && (canRetry() || !trialLogged(log))) return TrialOutcome::Open; // nothing to show yet while retries remain
   option=earned>=0?earned:2; return TrialOutcome::Resolved;
  }
  if(r==TrialRow::Expose) { option=1; return TrialOutcome::Resolved; }
  if(!canRetry() && trialLogged(log)) { close(); deferredAt=clock; return TrialOutcome::Closed; }
  trialStart(log); close(); deferredAt=clock; return TrialOutcome::Started;
 }
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[The Medicinal Bowl] ";
  if(stage==TrialStage::Debrief) {
   const int earned=trialEarnedOption(log);
   if(!trialLogged(log)) out+="Her log is open at a blank page. The trial runs at the trestle table in the Market's south-east corner: step onto the chalk X in front of it.\n";
   else {
    out+="Your log: "+std::to_string(trialCorrect(log))+" of "+std::to_string(kTrialRounds)+" calls right.";
    out+=earned==0?" The careful result holds. The tare does what she said it does, and nothing more."
     :earned==2?" Some of it holds. It is not conclusive."
     :" That is not enough to show anyone.";
    if(trialExposeEarned(log)) out+=" You were right "+std::to_string(trialContradictions(log))+" times where her colleague was loudly wrong.";
    out+="\n";
   }
   const int rows=rowCount(log,stage);
   for(int k=0;k<rows;k++) {
    out+=std::string(selection==k?"> ":"  ");
    const TrialRow r=row(log,k);
    if(r==TrialRow::ShowLog) out+="Show her the log"+std::string(earned<0 && (canRetry() || !trialLogged(log))?" (call more bowls right first)":earned<0?" (inconclusive: the trial failed)":"");
    else if(r==TrialRow::Expose) out+="Show her where her colleague was wrong";
    else if(!canRetry() && trialLogged(log)) out+="Not now (all 3 trials used)";
    else out+=trialLogged(log)?"Run the trial again ("+std::to_string(kMaxAttempts-attempts)+" left)":"Go and run the trial";
    out+="\n";
   }
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  out+="She sets out covered bowls. 'One of these holds the Vinegar Tare. My colleague moves them. You tell me where it went. Blind, so the claims cannot help it.'\n";
  out+="In the Market's south-east corner, step onto the chalk X at the trestle table. Watch the lid she lifts and follow that bowl through the swaps, then stand on the mat in front of it. Her colleague will tell you where it is. Her colleague is optimistic.\n";
  out+=std::string(selection==0?"> ":"  ")+"Run the trial\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};

inline bool validMedicinalTrial() {
 if(trialStepMask()!=3) return false;
 if((trialStepMask()&(kTrialFormatBit|kTrialCorrectMask|kTrialContraMask))!=0) return false;
 if((kTrialRounds<<kTrialCorrectShift)>kTrialCorrectMask) return false;
 if((kTrialContraCap<<kTrialContraShift)>kTrialContraMask) return false;
 for(const auto& d:kTrialRoundDefs) if(d.bowls<3 || d.bowls>kTrialMaxBowls || d.swaps<1 || d.swapTicks<12) return false;
 // Mats never overlap, and the start X is on no mat.
 for(int n=3;n<=kTrialMaxBowls;n++) {
  if(trialSlotX(1,n)-trialSlotX(0,n)<2.f*kTrialMatRadius) return false;
  if(trialMatAt(kTrialStartX,kTrialStartZ,n)>=0) return false;
 }
 const QuestRecord* rec=questRecord(kMedicinalQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 // Legacy and corrupt bytes read as a fresh quest.
 for(int m=0;m<256;m++) {
  QuestLog log; log.marks[static_cast<std::size_t>(kMedicinalQuest)]=static_cast<std::uint8_t>(m);
  if((m&kTrialFormatBit)==0 && trialChainStep(log)!=0) return false;
 }
 return kTrialColleagueRight<kTrialRounds;
}
}

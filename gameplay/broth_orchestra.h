#pragma once
// The Broth Orchestra (story quest 18), made playable. The music
// student at the counter has written a piece for pots, and the first
// rehearsal was a disaster. The player conducts the second one: a
// rhythm run at the counter, twenty notes in four phrases that speed
// up, each note a pot to strike on the beat:
//   Left pot  = left stick, Right pot = right stick,
//   Lid       = Confirm (Cross/R1), Ladle = Dodge (Circle).
// Collect stops the rehearsal at any time and goes back to the brief.
// The ending follows from the performance, never from a menu pick:
//  - 80% of the best score or more (32 of 40: a perfect strike is
//    worth 2, a good one 1), and the last phrase (the encore) with no
//    miss: "An enormous performance" (option 1);
//  - 15 of the 20 notes struck: "Artistic success" (option 0);
//  - below that, the player may keep rehearsing, or let the piece be
//    "A quiet failure" (option 2, no reward).
// Every result offers another rehearsal first, so a better ending is
// always one more try away.
//
// Timing (60 ticks per second): a note is a hit within +-20 ticks of
// its beat (a 41-tick window, above qte.h's 39-tick floor for what
// the device and controller can support), and perfect within +-7.
// Beats are never closer than 42 ticks, so two windows never overlap
// and every press is judged against exactly one note. A press on the
// right pot inside the window scores 2 (perfect) or 1 (good); the
// wrong pot inside the window misses that note; a press with no note
// in reach breaks the streak and costs nothing else. A note whose
// window closes unplayed is a miss.
//
// Any present player may strike a pot (the party plays the orchestra
// together); only the host's Confirm decides a menu line. The
// rehearsal is transient: no save record, nothing in QuestLog.marks.
// The choice and the Pot-Room Shoyu reward flow through storyChoose,
// which guards against a second grant.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "arena.h"
#include "quests.h"
namespace ramen {
inline constexpr int kBrothQuest=18;
enum class BrothPot : std::uint8_t { Left, Right, Lid, Ladle };
inline constexpr int kBrothPhrases=4;
inline constexpr int kBrothPhraseNotes=5;
inline constexpr int kBrothNotes=kBrothPhrases*kBrothPhraseNotes;
inline constexpr int kBrothHitTicks=20;
inline constexpr int kBrothPerfectTicks=7;
inline constexpr int kBrothCountInBeats=3;
// Ticks per beat for each phrase: the piece speeds up toward the encore.
inline constexpr std::array<int,kBrothPhrases> kBrothPhraseBeat{{66,56,48,42}};
inline constexpr std::array<BrothPot,kBrothNotes> kBrothScore{{
 BrothPot::Left,BrothPot::Right,BrothPot::Left,BrothPot::Right,BrothPot::Lid,
 BrothPot::Left,BrothPot::Left,BrothPot::Right,BrothPot::Lid,BrothPot::Ladle,
 BrothPot::Right,BrothPot::Left,BrothPot::Lid,BrothPot::Right,BrothPot::Ladle,
 BrothPot::Left,BrothPot::Right,BrothPot::Lid,BrothPot::Ladle,BrothPot::Lid}};
inline constexpr int kBrothMaxScore=2*kBrothNotes;
inline constexpr int kBrothEnormousScore=32; // 80%
inline constexpr int kBrothSuccessHits=15;   // 15 of 20 notes struck on the right pot in time
inline constexpr int kBrothMaxAttempts=3;    // up to 3 rehearsals before the show locks in
inline const char* brothPotName(BrothPot p) {
 switch(p) { case BrothPot::Left: return "LEFT POT"; case BrothPot::Right: return "RIGHT POT"; case BrothPot::Lid: return "LID"; case BrothPot::Ladle: return "LADLE"; }
 return "?";
}
inline const char* brothPotButton(BrothPot p) {
 switch(p) { case BrothPot::Left: return "stick left"; case BrothPot::Right: return "stick right"; case BrothPot::Lid: return "{Confirm} / {Throw}"; case BrothPot::Ladle: return "{Dodge}"; } // tokens: the HUD draws the pad's own buttons (2026-12-14)
 return "?";
}
// The tick each note sounds on, counted from the start of the count-in.
inline constexpr int brothNoteTick(int note) {
 int t=kBrothCountInBeats*kBrothPhraseBeat[0];
 for(int k=0;k<note;k++) t+=kBrothPhraseBeat[static_cast<std::size_t>(k/kBrothPhraseNotes)];
 return t;
}
inline constexpr int kBrothLength=brothNoteTick(kBrothNotes-1)+kBrothHitTicks+30;
inline constexpr bool validBrothScore() {
 for(int k=1;k<kBrothNotes;k++) if(brothNoteTick(k)-brothNoteTick(k-1)<2*kBrothHitTicks+2) return false; // windows never overlap
 return 2*kBrothHitTicks+1>=39 && brothNoteTick(0)-kBrothHitTicks>0;
}
static_assert(validBrothScore(),"broth orchestra timing: every window legal, no two windows overlap");
enum class BrothJudge : std::uint8_t { None, Perfect, Good, Miss, WrongPot, Stray };
// One rehearsal.
struct BrothRehearsal {
 bool active{}; int tick{}; int score{}; int streak{}; int bestStreak{};
 int perfects{}, goods{}, misses{}; bool encoreClean{true};
 std::array<BrothJudge,kBrothNotes> judged{};
 BrothJudge lastJudge{BrothJudge::None}; int lastJudgeTick{-1000};
 std::array<bool,12> lidHeld{}, leftHeld{}, rightHeld{}, ladleHeld{};
 void start() { *this=BrothRehearsal{}; active=true; lidHeld.fill(true); leftHeld.fill(true); rightHeld.fill(true); ladleHeld.fill(true); }
 int nextNote() const { for(int k=0;k<kBrothNotes;k++) if(judged[static_cast<std::size_t>(k)]==BrothJudge::None) return k; return kBrothNotes; }
 int phrase() const { const int n=nextNote(); return n>=kBrothNotes?kBrothPhrases-1:n/kBrothPhraseNotes; }
 void judge(int note,BrothJudge j) {
  judged[static_cast<std::size_t>(note)]=j; lastJudge=j; lastJudgeTick=tick;
  if(j==BrothJudge::Perfect || j==BrothJudge::Good) {
   score+=j==BrothJudge::Perfect?2:1; (j==BrothJudge::Perfect?perfects:goods)++;
   bestStreak=std::max(bestStreak,++streak);
  } else { ++misses; streak=0; if(note/kBrothPhraseNotes==kBrothPhrases-1) encoreClean=false; }
 }
 // One tick. presence is the mask of players who may strike (humans
 // in the room). Returns true while the rehearsal runs.
 bool step(const std::array<Input,12>& in,unsigned presence) {
  if(!active) return false;
  for(unsigned i=0;i<12;i++) {
   const bool on=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   const bool lid=on && (in[i].interact || in[i].fire);
   const bool left=on && Arena::safe(in[i].x)<-.5f;
   const bool right=on && Arena::safe(in[i].x)>.5f;
   const bool ladle=on && in[i].dodge;
   const bool lidEdge=lid && !lidHeld[i], leftEdge=left && !leftHeld[i], rightEdge=right && !rightHeld[i], ladleEdge=ladle && !ladleHeld[i];
   lidHeld[i]=lid; leftHeld[i]=on && Arena::safe(in[i].x)<-.3f; rightHeld[i]=on && Arena::safe(in[i].x)>.3f; ladleHeld[i]=ladle;
   const BrothPot pots[4]={BrothPot::Left,BrothPot::Right,BrothPot::Lid,BrothPot::Ladle};
   const bool edges[4]={leftEdge,rightEdge,lidEdge,ladleEdge};
   for(int p=0;p<4;p++) {
    if(!edges[p]) continue;
    const int n=nextNote();
    if(n<kBrothNotes && std::abs(tick-brothNoteTick(n))<=kBrothHitTicks) {
     if(kBrothScore[static_cast<std::size_t>(n)]!=pots[p]) judge(n,BrothJudge::WrongPot);
     else judge(n,std::abs(tick-brothNoteTick(n))<=kBrothPerfectTicks?BrothJudge::Perfect:BrothJudge::Good);
    } else { streak=0; lastJudge=BrothJudge::Stray; lastJudgeTick=tick; }
   }
  }
  // A window that closed unplayed is a miss.
  for(int n=nextNote();n<kBrothNotes && tick>brothNoteTick(n)+kBrothHitTicks;n=nextNote()) judge(n,BrothJudge::Miss);
  ++tick;
  if(tick>=kBrothLength) { active=false; return false; }
  return true;
 }
 // -1 quiet failure territory, else the earned branch option.
 int earnedOption() const {
  if(score>=kBrothEnormousScore && encoreClean) return 1;
  if(perfects+goods>=kBrothSuccessHits) return 0;
  return -1;
 }
};
enum class BrothStage { Closed, Brief, Playing, Result };
enum class BrothOutcome { Open, Resolved, Closed };
struct BrothModal {
 BrothStage stage{BrothStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1};
 int attempts{}; int bestScore{-1};
 BrothRehearsal run;
 std::array<bool,12> confirmHeld{}, navHeld{}, collectHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); collectHeld.fill(true); }
 bool open() const { return stage!=BrothStage::Closed; }
 void begin() { stage=BrothStage::Brief; selection=0; option=-1; requireRelease(); }
 void close() { stage=BrothStage::Closed; run.active=false; requireRelease(); }
 bool canRetry() const { return attempts<kBrothMaxAttempts; }
 int optionCount() const { return stage==BrothStage::Result?(canRetry()?3:2):2; }
 BrothOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,int hostSlot=-1) {
  if(stage==BrothStage::Playing) {
   bool stop=false;
   for(unsigned i=0;i<12;i++) {
    const bool on=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
    const bool down=on && in[i].collect;
    if(down && !collectHeld[i]) stop=true;
    collectHeld[i]=down;
   }
   if(stop) { run.active=false; stage=BrothStage::Brief; selection=0; requireRelease(); return BrothOutcome::Open; }
   if(!run.step(in,presence)) { ++attempts; bestScore=std::max(bestScore,run.score); stage=BrothStage::Result; selection=0; requireRelease(); }
   return BrothOutcome::Open;
  }
  bool confirm=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; collectHeld[i]=true; continue; } // joiner rule
   const bool down=in[i].interact || in[i].fire;
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   collectHeld[i]=in[i].collect;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage!=BrothStage::Brief && stage!=BrothStage::Result) { close(); return BrothOutcome::Closed; }
  const int count=optionCount();
  selection=((selection%count)+count)%count;
  if(nav!=0) { selection=(selection+nav+count)%count; return BrothOutcome::Open; } // never decide a line scrolled to unread
  if(!confirm) return BrothOutcome::Open;
  if(stage==BrothStage::Brief) {
   if(selection==0) { stage=BrothStage::Playing; run.start(); requireRelease(); return BrothOutcome::Open; }
   close(); deferredAt=clock; return BrothOutcome::Closed;
  }
  // Result: 0 decide (the earned ending, or the quiet failure),
  // 1 rehearse again (while attempts < kBrothMaxAttempts), last not now.
  if(selection==0) { const int e=run.earnedOption(); option=e>=0?e:2; return BrothOutcome::Resolved; }
  if(canRetry() && selection==1) { stage=BrothStage::Playing; run.start(); requireRelease(); return BrothOutcome::Open; }
  close(); deferredAt=clock; return BrothOutcome::Closed;
 }
 // The approach bar for the next note: the cursor runs toward the
 // beat mark '|' and the window is the bracketed span.
 static std::string bar(int tick,int note) {
  const int beat=brothNoteTick(note);
  constexpr int cells=24, span=72; // ticks across the bar before the beat
  const int before=std::clamp(beat-tick,-kBrothHitTicks,span);
  std::string s(static_cast<std::size_t>(cells+1),'.');
  const int markAt=cells-kBrothHitTicks*cells/(span+kBrothHitTicks);
  const int cursor=std::clamp(cells-((before+kBrothHitTicks)*cells)/(span+kBrothHitTicks),0,cells);
  s[static_cast<std::size_t>(markAt)]='|';
  s[static_cast<std::size_t>(cursor)]='o';
  return "["+s+"]";
 }
 static const char* judgeText(BrothJudge j) {
  switch(j) { case BrothJudge::Perfect: return "Perfect!"; case BrothJudge::Good: return "Good."; case BrothJudge::Miss: return "Missed."; case BrothJudge::WrongPot: return "Wrong pot!"; case BrothJudge::Stray: return "Off the beat."; default: return ""; }
 }
 std::string text(const std::array<const char*,2>& beats,const std::array<const char*,3>& options) const {
  std::string out="[The Broth Orchestra] ";
  if(stage==BrothStage::Playing) {
   const int n=run.nextNote();
   if(run.tick<brothNoteTick(0)-kBrothHitTicks) {
    const int left=(brothNoteTick(0)-run.tick+kBrothPhraseBeat[0]-1)/kBrothPhraseBeat[0];
    out+="The student raises her ladle. "+std::to_string(std::max(1,left))+"...\n";
   } else out+=std::string(run.phrase()==kBrothPhrases-1?"Encore":"Phrase "+std::to_string(run.phrase()+1)+" of "+std::to_string(kBrothPhrases-1))+" | Score "+std::to_string(run.score)+" | Streak "+std::to_string(run.streak)+"\n";
   if(n<kBrothNotes) {
    const BrothPot p=kBrothScore[static_cast<std::size_t>(n)];
    out+=std::string("Strike: ")+brothPotName(p)+" ("+brothPotButton(p)+") "+bar(run.tick,n)+"\n";
    out+="Then:";
    for(int k=n+1;k<std::min(kBrothNotes,n+4);k++) out+=std::string(" ")+brothPotName(kBrothScore[static_cast<std::size_t>(k)]);
    out+="\n";
   } else out+="The last note rings out.\n";
   if(run.tick-run.lastJudgeTick<30) out+=std::string(judgeText(run.lastJudge))+"\n";
   out+="Stick left/right: pots | Cross/R1: lid | Circle: ladle | Collect: stop.";
   return out;
  }
  if(stage==BrothStage::Result) {
   const int e=run.earnedOption();
   out+="Rehearsal "+std::to_string(std::min(attempts,kBrothMaxAttempts))+" of "+std::to_string(kBrothMaxAttempts)+" ends. Score "+std::to_string(run.score)+" of "+std::to_string(kBrothMaxScore)+" ("+std::to_string(run.perfects)+" perfect, "+std::to_string(run.goods)+" good, "+std::to_string(run.misses)+" missed, best streak "+std::to_string(run.bestStreak)+").\n";
   if(e==1) out+="The pots ring true through the encore. She is already planning something enormous.\n";
   else if(e==0) out+=std::string("It holds together. ")+(run.encoreClean?"":"The encore wobbled. ")+"She calls it a success.\n";
   else out+=canRetry()?"It falls apart again. She has "+std::to_string(kBrothMaxAttempts-attempts)+" rehearsal left before curtain time.\n":"All 3 rehearsals fell apart. Curtain time is here — the show goes on as a quiet failure.\n";
   const char* decide=e==1?options[1]:e==0?options[0]:options[2];
   out+=std::string(selection==0?"> ":"  ")+"Perform it: "+decide+"\n";
   if(canRetry()) {
    out+=std::string(selection==1?"> ":"  ")+"Rehearse again ("+std::to_string(kBrothMaxAttempts-attempts)+" left; 80% + clean encore for biggest show)\n";
    out+=std::string(selection==2?"> ":"  ")+"Not now\n";
   } else {
    out+=std::string(selection==1?"> ":"  ")+"Not now\n";
   }
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  out+="She hands you the ladle: conduct the second rehearsal. Twenty notes in four phrases, faster each time. Strike each pot on the beat:\n";
  out+="Left pot: stick left | Right pot: stick right | Lid: Cross/R1 | Ladle: Circle.\n";
  if(bestScore>=0) out+="Your best so far: "+std::to_string(bestScore)+" of "+std::to_string(kBrothMaxScore)+".\n";
  out+=std::string(selection==0?"> ":"  ")+"Conduct the rehearsal\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide.";
  return out;
 }
};
} // namespace ramen

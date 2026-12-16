#pragma once
// The Great Ramen Debate (story quest 6): playable reasoning.
// The authored beats establish three claims about the rule against four
// ajitama on one bowl; the branch is a two-step argument, not a menu pick.
// First the player chooses which position to argue, then which evidence
// supports it. Only a sound argument reaches the authored outcome: the
// correct evidence for a position is the claim from the beats that states
// it, and each position has exactly one. A wrong support collapses the
// argument: no choice is recorded, no reward is granted, and the debate
// reopens on the next counter visit (the player is never forced into an
// outcome they argued badly for). The modal is blocking while open, like
// the story modal it replaces for quest 6. The collapse is a deferral,
// and since Phase 10 the Position stage also offers Not now, a clean
// deferral that does not require a deliberate wrong answer.
// The Debate is transient modal state, never persisted. The choice and
// the reward live in the QuestLog / CampaignProgress via storyChoose,
// which still guards against a second grant.
#include <array>
#include <string>
#include "arena.h"
namespace ramen {
enum class DebateStage { Closed, Position, Support, Collapsed };
enum class DebateOutcome { Open, Resolved, Collapsed, Closed };
// The three pieces of evidence, drawn from the debate beats. Each one
// states the claim of one team: the defending team's need count, the
// third team's chicken exhibit, the attacking team's unanswered
// question. The display order deliberately does not mirror the
// position order, and the rewarded position's evidence is not under
// the opening cursor: mashing Confirm from the first frame argues
// "unjustified" with the need count and collapses, so the argument
// has to be read to be won.
inline constexpr std::array<const char*,3> kDebateEvidence{{
 "The defending team counts the people who need four eggs, and finds almost none.",
 "The third team diagrams a chicken and labels it EXHIBIT A.",
 "The attacking team asked for one example of harm. The room had none.",
}};
// correctSupport[position] is the evidence that supports that position:
// 0 unjustified -> the unanswered harm question (2); 1 reasonable ->
// the need count (0); 2 chickens -> the chicken exhibit (1).
inline constexpr std::array<int,3> kDebateCorrectSupport{{2,0,1}};
// A collapsed argument is answered, not explained: the team whose
// evidence was borrowed (or whose claim it undercuts) says why it
// does not carry the position, in its own voice, without handing
// over the evidence that would. Indexed [position][support]; the
// diagonal (matching evidence) is never shown.
inline constexpr std::array<std::array<const char*,3>,3> kDebateRebuttal{{
 {{"The defending team shrugs. How many people need four eggs says nothing about harm, and harm was your whole case. Your argument falls apart.",
   "The third team taps EXHIBIT A. A chicken on a diagram is not proof the rule is unjustified; it is proof they own a marker. Your argument falls apart.",
   ""}},
 {{"",
   "The defending team shakes its head. A diagram is not a headcount, and reasonable was a claim about people. Your argument falls apart.",
   "The attacking team leans in. No example of harm does not count who needs four; it argues the other side. Your argument falls apart."}},
 {{"The third team objects. Counting appetites does not indict the chickens; it barely indicts lunch. Your argument falls apart.",
   "",
   "The attacking team objects. An unanswered question does not put the chickens on trial; it leaves the rule standing there. Your argument falls apart."}},
}};
inline constexpr int kDebateMaxCollapses=2;
struct Debate {
 DebateStage stage{DebateStage::Closed};
 int position{-1}; int support{-1}; int selection{}; int closedAt{-1};
 int collapses{}; bool failedOut{};
 // Slot whose Confirm edge last acted (attribution for the caller;
 // the generic branch path records its confirmer the same way).
 int confirmSlot{-1};
 std::array<bool,12> confirmHeld{}, navHeld{}, wasPresent{};
 // The tick the modal opens, a Circle press already in flight was
 // aimed at whatever was on screen before the debate (leaving the
 // counter, joining): it must not defer the debate for the whole
 // visit before anyone has seen it. Confirm/nav already require
 // release on open; dodge is a one-shot, so the opening tick simply
 // does not hear it.
 bool justOpened{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 bool open() const { return stage!=DebateStage::Closed; }
 void begin() { stage=DebateStage::Position; position=-1; support=-1; selection=0; confirmSlot=-1; justOpened=true; requireRelease(); }
 void close() { stage=DebateStage::Closed; requireRelease(); }
 // One tick of the modal. Resolved: the player picked the correct support
 // for their position (the caller records the choice via storyChoose).
 // Collapsed: the support was wrong; the argument falls apart, closedAt
 // is set so the debate is not re-offered until the next visit. Closed:
 // the collapse notice was dismissed (or the modal was never open).
 DebateOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,int hostSlot=-1) {
  const bool opening=justOpened; justOpened=false;
  // A corrupt stage fails closed back to the positions: it read as
  // Support in the confirm path, so a garbage stage with a valid
  // position and the correct evidence resolved the debate.
  if(stage!=DebateStage::Closed && stage!=DebateStage::Position &&
     stage!=DebateStage::Support && stage!=DebateStage::Collapsed) {
   stage=DebateStage::Position; position=-1; support=-1; selection=0;
   requireRelease(); return DebateOutcome::Open;
  }
  bool confirm=false; int nav=0; bool dodge=false;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   const bool down=connected && (in[i].interact || in[i].fire);
   // Host authority (Phase F): when hostSlot names a slot, only that
   // slot's confirm resolves the debate; nav stays shared deliberation.
   // hostSlot<0 is the legacy any-player rule. Edge tracking still runs
   // for every slot, so a held button never fires on a later handoff.
   // A slot newly present this tick (joining or returning) holding
   // Confirm fires no edge: mashing to join must not argue a position,
   // present evidence, or dismiss a collapse unread. It must release
   // first, like every stage transition already required.
   const bool fresh=connected && !wasPresent[i]; wasPresent[i]=connected;
   if(down && !confirmHeld[i] && !fresh && (hostSlot<0 || static_cast<int>(i)==hostSlot)) {
    if(!confirm) confirmSlot=static_cast<int>(i);
    confirm=true;
   }
   confirmHeld[i]=down;
   const float z=connected?Arena::safe(in[i].z):0.f;
   const int direction=z<-.5f?-1:z>.5f?1:0;
   // Nav stays shared deliberation, but a fresh slot's held stick
   // must not move the cursor unread on its join tick either; the
   // latch below still records the held stick, so it must return
   // toward neutral before it can move the cursor.
   if(direction!=0 && !navHeld[i] && !fresh && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
   // Dodge is a one-shot (the native frame clears it after one step),
   // so a true level here is a fresh Circle press. Backing out is
   // non-destructive, so any present player may do it, host or not:
   // it is also the escape when the host slot is absent. A fresh
   // slot's press is spent joining, though: it must not back out of
   // Support, defer from Position, or dismiss a collapse unread.
   if(connected && in[i].dodge && !fresh && !opening) dodge=true;
  }
  if(stage==DebateStage::Collapsed) {
   if(confirm || dodge) {
    if(failedOut) { position=1; return DebateOutcome::Resolved; }
    close(); return DebateOutcome::Closed;
   }
   return DebateOutcome::Open;
  }
  if(stage==DebateStage::Closed) return DebateOutcome::Closed;
  // Circle backs out, and wins over a same-tick Confirm: backing out
  // is the safe action, and a mash artifact must never argue or
  // present evidence by accident. From Support it returns to the
  // positions with the cursor on the argued one, so a mis-picked
  // position is corrected instead of forcing a deliberate collapse
  // or an unwanted win. From Position it is the Not now deferral.
  if(dodge) {
   if(stage==DebateStage::Support) {
    selection=position>=0 && position<3?position:0; position=-1; support=-1;
    stage=DebateStage::Position; requireRelease(); return DebateOutcome::Open;
   }
   closedAt=clock; close(); return DebateOutcome::Closed;
  }
  // Phase 10 (polish): the Position stage has a fourth option, Not now,
  // so the player can defer the debate cleanly without collapsing (the
  // collapse was the only exit, and it required a deliberate wrong
  // answer). The Support stage keeps three evidence options.
  const int count=stage==DebateStage::Position?4:3;
  // A corrupt cursor wraps into range instead of arguing a position
  // that does not exist (selection 99 set position 99, and the
  // evidence lookup then read out of bounds).
  selection=((selection%count)+count)%count;
  if(nav!=0) selection=(selection+nav+count)%count;
  // A nav edge and a Confirm edge on the same tick move only: the
  // Confirm was pressed against the selection shown before the move
  // (possibly by another player's stick), so it must not argue or
  // present the newly shown line unread. The held latch above has
  // already consumed the edge; a fresh press confirms what is shown.
  if(nav!=0 || !confirm) return DebateOutcome::Open;
  if(stage==DebateStage::Position) {
   if(selection==3) { closedAt=clock; close(); return DebateOutcome::Closed; }
   position=selection; selection=0; stage=DebateStage::Support; requireRelease(); return DebateOutcome::Open;
  }
  // A corrupt argued position fails closed: back to the positions to
  // re-argue, never an out-of-bounds evidence read that could resolve
  // or collapse the debate on garbage.
  if(position<0 || position>=3) {
   selection=0; position=-1; support=-1;
   stage=DebateStage::Position; requireRelease(); return DebateOutcome::Open;
  }
  support=selection;
  if(support==kDebateCorrectSupport[static_cast<std::size_t>(position)]) return DebateOutcome::Resolved;
  ++collapses;
  if(collapses>=kDebateMaxCollapses) failedOut=true;
  stage=DebateStage::Collapsed; closedAt=clock; requireRelease(); return DebateOutcome::Collapsed;
 }
 // Modal text. positions are the three authored option texts for quest 6.
 // A Closed debate renders the entry (Position) menu, so the text is the
 // debate menu from the first frame the branch is pending, before begin().
 std::string text(const std::array<const char*,3>& positions) const {
  std::string out="[The Great Ramen Debate] ";
  if(stage==DebateStage::Collapsed) {
   const char* rebuttal=(position>=0 && position<3 && support>=0 && support<3)
    ? kDebateRebuttal[static_cast<std::size_t>(position)][static_cast<std::size_t>(support)] : "";
   out+=(rebuttal!=nullptr && *rebuttal)
    ? rebuttal
    : "Your argument falls apart. That evidence does not support your position.";
   if(failedOut) out+="\nStrike 2 of 2: the moderator calls time. You lost the debate (no Clear Table Shoyu).\nCross/R1 or Circle: accept ruling.";
   else out+="\nStrike "+std::to_string(collapses)+" of "+std::to_string(kDebateMaxCollapses)+": one more collapsed argument loses the debate.\nCross/R1 or Circle: return to the counter.";
   return out;
  }
  if(stage==DebateStage::Support) {
   // Restate the argued position: the evidence choice is a matching
   // task, and the player should not have to hold the position text
   // in memory from the previous screen to read it.
   const int cursor=((selection%3)+3)%3;
   if(position>=0 && position<3 && positions[static_cast<std::size_t>(position)]!=nullptr) out+="Your position: "+std::string(positions[static_cast<std::size_t>(position)])+"\n";
   out+="Support your argument. Which evidence backs it?\n";
   for(int i=0;i<3;i++) out+=std::string(i==cursor?"> ":"  ")+kDebateEvidence[static_cast<std::size_t>(i)]+"\n";
   out+="Left stick up/down: choose | Cross/R1: present it | Circle: back to positions.";
   return out;
  }
  const int cursor=((selection%4)+4)%4;
  out+="The debate teams ask. Make your argument:\n";
  for(int i=0;i<3;i++) out+=std::string(i==cursor?"> ":"  ")+(positions[static_cast<std::size_t>(i)]!=nullptr?positions[static_cast<std::size_t>(i)]:"")+"\n";
  out+=std::string(cursor==3?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: argue it | Circle: not now.";
  return out;
 }
};
inline bool validDebate() {
 for(int i=0;i<3;i++) {
  if(!kDebateEvidence[static_cast<std::size_t>(i)] || !*kDebateEvidence[static_cast<std::size_t>(i)]) return false;
  if(kDebateCorrectSupport[static_cast<std::size_t>(i)]<0 || kDebateCorrectSupport[static_cast<std::size_t>(i)]>=3) return false;
 }
 // Each position has exactly one correct support, and every evidence
 // supports exactly one position (a bijection, no ambiguous match).
 std::array<bool,3> used{};
 for(int i=0;i<3;i++) {
  const int s=kDebateCorrectSupport[static_cast<std::size_t>(i)];
  if(used[static_cast<std::size_t>(s)]) return false;
  used[static_cast<std::size_t>(s)]=true;
 }
 // Every mismatch has a rebuttal; matching evidence has none, so a
 // collapse is always answered and a win is never narrated as one.
 for(int p=0;p<3;p++) for(int s=0;s<3;s++) {
  const char* r=kDebateRebuttal[static_cast<std::size_t>(p)][static_cast<std::size_t>(s)];
  if(r==nullptr) return false;
  const bool matching=s==kDebateCorrectSupport[static_cast<std::size_t>(p)];
  if(matching==(*r!='\0')) return false;
 }
 return true;
}
}

#pragma once
// The Last Bowl competition (story quest 23): register, cook, judged.
// The elderly chef has announced a competition: the last bowl of Worcester.
// The player registers, cooks an entry, and the entry is judged against
// transparent criteria by three judges with different priorities. The
// engineer score is Technique, and it is NOT objectively superior: no judge
// weights it above 30, and its average weight across the judges is below
// 17, so a technique-maximizing bowl does not win on its own. A balanced
// bowl, and one made for a person, scores with the chef and the Cook.
//
// Chain state lives in QuestLog.marks[23] (the per-quest scratch byte,
// persisted in RTQUEST): bits 0-1 the step (0 Announced, 1 Registered,
// 2 Judged), bit 2 the entry earned the highest praise (the chef's card
// says 'remember'). The judging itself is transient: the judges' scores
// are shown in the modal when the bowl is cooked, and only the praise flag
// persists. The choice and the The Old Chef's Shoyu reward flow through
// storyChoose, which still guards against a second grant. The step
// mask and the praise flag bit live in the quest record's branch
// and result stage advanceParams; the accessors read them from the
// stage definitions (R1 M5 step 4).
#include <array>
#include <string>
#include "arena.h"
#include "cooking.h"
#include "quest_records.h"
#include "quests.h"
namespace ramen {
// Chain state (QuestLog.marks[23]). The step mask is the branch
// stage advanceParam and the praise flag bit is the result stage
// advanceParam in the quest record; the accessors read them from
// the stage definitions. A missing record reads step 0, no praise.
inline constexpr int kCompetitionRememberThreshold=75; // a Good bowl or better earns the highest praise
inline int competitionChainStep(const QuestLog& log) {
 const QuestRecord* rec=questRecord(23);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 return static_cast<int>(log.marks[23]) & (branch!=nullptr?branch->advanceParam:0);
}
inline bool competitionEarnedPraise(const QuestLog& log) {
 const QuestRecord* rec=questRecord(23);
 const QuestStageDef* result=rec!=nullptr?questStage(*rec,rec->dialogueHooks.resultStage):nullptr;
 return result!=nullptr && (static_cast<int>(log.marks[23]) & result->advanceParam)!=0;
}
inline void competitionSetRegistered(QuestLog& log) { log.marks[23]=1; }
inline void competitionSetJudged(QuestLog& log,bool remember) {
 const QuestRecord* rec=questRecord(23);
 const QuestStageDef* result=rec!=nullptr?questStage(*rec,rec->dialogueHooks.resultStage):nullptr;
 log.marks[23]=static_cast<std::uint8_t>(2 | (remember && result!=nullptr?result->advanceParam:0));
}
// The judges. Weights sum to 100 per judge and are shown to the player
// before cooking, so the criteria are transparent. Technique (the engineer
// score) is 10 / 30 / 10: the craft judge values it, the other two do not
// let it decide the bowl.
struct CompetitionJudge { const char* name; const char* priority; int wTexture,wBalance,wTemperature,wComposition,wTechnique; };
inline constexpr std::array<CompetitionJudge,3> kCompetitionJudges{{
 {"The elderly chef","the bowl as a whole, made for a person",15,30,15,30,10},
 {"Chef Okafor","craft and execution",30,15,10,15,30},
 {"The Cook","a hot, satisfying bowl for a regular",15,25,30,20,10},
}};
struct CompetitionJudging { int scores[3]{}; int overall{}; bool remember{}; };
inline int competitionJudgeScore(const CompetitionJudge& j,const BowlEvaluation& e) {
 const auto field=[](int v){ return v<0?0:v>100?100:v; }; // corrupt evaluation fields clamp to the judged range, never overflow or score past 100
 return (j.wTexture*field(e.texture) + j.wBalance*field(e.balance) + j.wTemperature*field(e.temperature) + j.wComposition*field(e.composition) + j.wTechnique*field(e.technique))/100;
}
inline CompetitionJudging judgeCompetitionBowl(const BowlEvaluation& e) {
 CompetitionJudging r; int total=0;
 for(int i=0;i<3;i++) { r.scores[static_cast<std::size_t>(i)]=competitionJudgeScore(kCompetitionJudges[static_cast<std::size_t>(i)],e); total+=r.scores[static_cast<std::size_t>(i)]; }
 r.overall=total/3; r.remember=r.overall>=kCompetitionRememberThreshold; return r;
}
inline bool validCompetition() {
 for(const auto& j:kCompetitionJudges) if(j.wTexture+j.wBalance+j.wTemperature+j.wComposition+j.wTechnique!=100) return false;
 // Technique is never the deciding criterion for the panel as a whole.
 const int avgTechnique=(kCompetitionJudges[0].wTechnique+kCompetitionJudges[1].wTechnique+kCompetitionJudges[2].wTechnique)/3;
 return avgTechnique<17 && kCompetitionRememberThreshold==75;
}
enum class CompetitionStage { Closed, Register, Cook, Judged, Branch };
enum class CompetitionOutcome { Open, CookRequested, Resolved, Closed };
struct CompetitionModal {
 CompetitionStage stage{CompetitionStage::Closed};
 int selection{};
 int option{-1}; // branch option picked (for Resolved)
 CompetitionJudging pending{}; // the judging for the bowl just cooked (set by the Session)
 bool hasPending{false}; // a bowl was cooked and judged, awaiting the Judged stage
 int deferredAt{-1}; // visit the player deferred on; not re-offered until the next visit
 bool openCooking{false}; // the player chose to cook; the caller opens the cooking modal
 std::array<bool,12> confirmHeld{}, navHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 bool open() const { return stage!=CompetitionStage::Closed; }
 void begin(CompetitionStage s) { stage=s; selection=0; option=-1; openCooking=false; requireRelease(); }
 void close() { stage=CompetitionStage::Closed; openCooking=false; hasPending=false; requireRelease(); } // leave means leave: a pending judging must not reopen behind the player
 // One tick of the modal. Register advances the chain (marks step 1);
 // Cook requests the cooking modal (CookRequested); Judged records the
 // entry (marks step 2 + praise flag); Branch resolves to the chosen
 // option (Resolved). The caller records the choice via storyChoose.
 // "Not now" defers to the next visit.
 CompetitionOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
  bool confirm=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; continue; } // joiner rule: an absent slot must release first, so joining holding Confirm never resolves unread
   const bool down=in[i].interact || in[i].fire;
   // Host authority (Phase F): when hostSlot names a slot, only that
   // slot's confirm resolves the competition; nav stays shared
   // deliberation. hostSlot<0 is the legacy any-player rule. Edge
   // tracking still runs for every slot, so a held button never fires
   // on a later handoff.
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage==CompetitionStage::Closed) return CompetitionOutcome::Closed;
  if(stage!=CompetitionStage::Register && stage!=CompetitionStage::Cook && stage!=CompetitionStage::Judged && stage!=CompetitionStage::Branch) { close(); return CompetitionOutcome::Closed; } // corrupt stage fails closed, never falls into the branch resolve
  const int count=stage==CompetitionStage::Branch?5:2;
  selection=((selection%count)+count)%count; // corrupt selection wraps into the shown lines, never resolves an unshown option
  const bool praise=competitionEarnedPraise(log);
  if(nav!=0) {
   int next=selection;
   // Move, skipping the highest-praise option when it is unavailable (the
   // entry did not earn it).
   do { next=(next+nav+count)%count; } while(stage==CompetitionStage::Branch && next==4 && !praise);
   selection=next;
   return CompetitionOutcome::Open; // nav+confirm same tick moves only: never confirm a line scrolled unread this tick
  }
  if(!confirm) return CompetitionOutcome::Open;
  if(stage==CompetitionStage::Register) {
   if(selection==0) { competitionSetRegistered(log); stage=CompetitionStage::Cook; selection=0; requireRelease(); return CompetitionOutcome::Open; }
   close(); deferredAt=clock; return CompetitionOutcome::Closed;
  }
  if(stage==CompetitionStage::Cook) {
   // Set openCooking after close(): close() clears it.
   if(selection==0) { close(); openCooking=true; return CompetitionOutcome::CookRequested; }
   close(); deferredAt=clock; return CompetitionOutcome::Closed;
  }
  if(stage==CompetitionStage::Judged) {
   if(selection==0) { competitionSetJudged(log,pending.remember); hasPending=false; stage=CompetitionStage::Branch; selection=0; requireRelease(); return CompetitionOutcome::Open; }
   hasPending=false; close(); openCooking=true; return CompetitionOutcome::CookRequested;
  }
  // Branch: the highest-praise option (4) is unavailable without the praise flag.
  if(selection==4 && !praise) return CompetitionOutcome::Open;
  option=selection; return CompetitionOutcome::Resolved;
 }
 // Modal text. beats are the four authored beats, options the five authored
 // branch options. A Closed modal renders the entry (Register) menu, so the
 // text is the modal text from the first frame the chain is pending, before
 // begin(). The Cook stage lists the judges and their priorities, so the
 // criteria are transparent before the player cooks.
 std::string text(const std::array<const char*,4>& beats,const std::array<const char*,5>& options,bool praise) const {
  if(stage!=CompetitionStage::Closed && stage!=CompetitionStage::Register && stage!=CompetitionStage::Cook && stage!=CompetitionStage::Judged && stage!=CompetitionStage::Branch) return "";
  const int count=stage==CompetitionStage::Branch?5:2;
  const int sel=((selection%count)+count)%count;
  std::string out="[The Last Bowl] ";
  if(stage==CompetitionStage::Cook) {
   out+=std::string(beats[1])+"\n";
   out+="The judges, and what each values:\n";
   for(const auto& j:kCompetitionJudges) out+=std::string(" - ")+j.name+": "+j.priority+".\n";
   out+=std::string(sel==0?"> ":"  ")+"Cook your competition entry\n";
   out+=std::string(sel==1?"> ":"  ")+"Not now\n";
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  if(stage==CompetitionStage::Judged) {
   out+=std::string(beats[2])+"\n";
   out+="The chef tastes every bowl. The judges score yours:\n";
   for(int i=0;i<3;i++) out+=std::string(" - ")+kCompetitionJudges[static_cast<std::size_t>(i)].name+": "+std::to_string(pending.scores[static_cast<std::size_t>(i)])+"\n";
   out+="Overall: "+std::to_string(pending.overall)+". The chef's card says '"+std::string(pending.remember?"remember":"close")+"'.\n";
   // A 'close' card names what a 'remember' card takes and what it
   // opens, while "Cook another entry" is still on the menu
   // (2026-12-18). The Branch only marks the lost ending afterwards.
   if(!pending.remember) out+="A 'remember' card ("+std::to_string(kCompetitionRememberThreshold)+" overall or better) opens one more ending. Cook another entry to try for it.\n";
   out+=std::string(sel==0?"> ":"  ")+"See the results\n";
   out+=std::string(sel==1?"> ":"  ")+"Cook another entry\n";
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  if(stage==CompetitionStage::Branch) {
   out+=std::string(beats[3])+"\n";
   for(int i=0;i<5;i++) {
    out+=std::string(i==sel?"> ":"  ")+options[static_cast<std::size_t>(i)];
    if(i==4 && !praise) out+=" (the card did not say 'remember')";
    out+="\n";
   }
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  // Register (or Closed, the entry menu).
  out+=std::string(beats[0])+"\n";
  out+=std::string(sel==0?"> ":"  ")+"Register for the competition\n";
  out+=std::string(sel==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide.";
  return out;
 }
};
}

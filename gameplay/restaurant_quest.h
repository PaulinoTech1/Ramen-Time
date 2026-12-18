#pragma once
// The Ramen That Saved the Restaurant (story quest 15): a playable chain.
// The restaurant across town is struggling; the problem is not the ramen,
// it is that nobody knows it is there. The chain is event-gated, not
// visit-gated: the player tastes the food, cooks a signature bowl for the
// competition, and enters it. Each step advances on the player's action,
// never on a visit count. The bittersweet ending stays possible: Closure
// is always available at the branch, and the Recovery win is only
// available when the entry bowl was strong enough to win on the broth
// alone (overall 60 or better, the Solid threshold). A weak entry can be
// re-cooked before entering; once entered, the outcome is chosen.
//
// Chain state lives in QuestLog.marks[15] (the per-quest scratch byte,
// persisted in RTQUEST): bits 0-1 the step (0 Discover, 1 Tasted,
// 2 Entered), bit 2 the entry bowl was Solid+. The modal itself is
// transient, never persisted. The choice and the The Regular's Shoyu reward flow
// through storyChoose, which still guards against a second grant. The step
// mask and the solid flag bit live in the quest record's branch and
// result stage advanceParams; the accessors read them from the stage
// definitions (R1 M5 step 4).
#include <array>
#include <string>
#include "arena.h"
#include "quest_records.h"
#include "quests.h"
namespace ramen {
// Chain state (QuestLog.marks[15]). The step mask is the branch
// stage advanceParam and the solid flag bit is the result stage
// advanceParam in the quest record; the accessors read them from
// the stage definitions. A missing record reads step 0, not solid.
inline constexpr int kRestaurantMinSolidOverall=60;
inline int restaurantChainStep(const QuestLog& log) {
 const QuestRecord* rec=questRecord(15);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 return static_cast<int>(log.marks[15]) & (branch!=nullptr?branch->advanceParam:0);
}
inline bool restaurantEntrySolid(const QuestLog& log) {
 const QuestRecord* rec=questRecord(15);
 const QuestStageDef* result=rec!=nullptr?questStage(*rec,rec->dialogueHooks.resultStage):nullptr;
 return result!=nullptr && (static_cast<int>(log.marks[15]) & result->advanceParam)!=0;
}
inline void restaurantSetTasted(QuestLog& log) { log.marks[15]=1; }
inline void restaurantSetEntered(QuestLog& log,bool solid) {
 const QuestRecord* rec=questRecord(15);
 const QuestStageDef* result=rec!=nullptr?questStage(*rec,rec->dialogueHooks.resultStage):nullptr;
 log.marks[15]=static_cast<std::uint8_t>(2 | (solid && result!=nullptr?result->advanceParam:0));
}
inline const char* restaurantGrade(int overall) {
 if(overall>=90) return "Exceptional";
 if(overall>=75) return "Good bowl";
 if(overall>=60) return "Solid bowl";
 if(overall>=40) return "Edible";
 return "Needs work";
}
enum class RestaurantStage { Closed, Taste, Help, Enter, Branch };
enum class RestaurantOutcome { Open, CookRequested, Resolved, Closed };
struct RestaurantModal {
 RestaurantStage stage{RestaurantStage::Closed};
 int selection{};
 int option{-1}; // branch option picked (for Resolved)
 int pendingOverall{-1}; // bowl just cooked, awaiting the Enter decision
 int deferredAt{-1}; // visit the player deferred on; not re-offered until the next visit
 bool openCooking{false}; // the player chose to cook; the caller opens the cooking modal
 std::array<bool,12> confirmHeld{}, navHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 bool open() const { return stage!=RestaurantStage::Closed; }
 void begin(RestaurantStage s) { stage=s; selection=0; option=-1; openCooking=false; requireRelease(); }
 void close() { stage=RestaurantStage::Closed; openCooking=false; requireRelease(); }
 // The Branch cursor never rests on a Recovery that a weak entry closed
 // (2026-12-18). It started there, so the first Confirm did nothing and
 // the menu gave no sign why; a restored Branch (begin) did the same.
 int effectiveSelection(bool solid) const { return stage==RestaurantStage::Branch && !solid && selection==0?1:selection; }
 // One tick of the modal. Taste advances the chain (marks step 1); Help
 // and Enter request the cooking modal (CookRequested); Enter records the
 // entry (marks step 2 + solid flag); Branch resolves to the chosen
 // option (Resolved) or stays on a disabled Recovery. The caller records
 // the choice via storyChoose. "Not now" defers to the next visit.
 RestaurantOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
  bool confirm=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   const bool down=connected && (in[i].interact || in[i].fire);
   // Host authority (Phase F): when hostSlot names a slot, only that
   // slot's confirm resolves the chain; nav stays shared deliberation.
   // hostSlot<0 is the legacy any-player rule. Edge tracking still runs
   // for every slot, so a held button never fires on a later handoff.
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=connected?Arena::safe(in[i].z):0.f;
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage==RestaurantStage::Closed) return RestaurantOutcome::Closed;
  const int count=stage==RestaurantStage::Branch?4:2;
  const bool solid=restaurantEntrySolid(log);
  selection=effectiveSelection(solid);
  if(nav!=0) {
   int next=selection;
   // Move, skipping the Recovery option when it is unavailable (the entry
   // bowl was not strong enough to win on the broth alone).
   do { next=(next+nav+count)%count; } while(stage==RestaurantStage::Branch && next==0 && !solid);
   selection=next;
  }
  if(!confirm) return RestaurantOutcome::Open;
  if(stage==RestaurantStage::Taste) {
   if(selection==0) { restaurantSetTasted(log); stage=RestaurantStage::Help; selection=0; requireRelease(); return RestaurantOutcome::Open; }
   close(); deferredAt=clock; return RestaurantOutcome::Closed;
  }
  if(stage==RestaurantStage::Help) {
   // Set openCooking after close(): close() clears it.
   if(selection==0) { close(); openCooking=true; return RestaurantOutcome::CookRequested; }
   close(); deferredAt=clock; return RestaurantOutcome::Closed;
  }
  if(stage==RestaurantStage::Enter) {
   if(selection==0) { const bool solidEntry=pendingOverall>=kRestaurantMinSolidOverall; restaurantSetEntered(log,solidEntry); pendingOverall=-1; stage=RestaurantStage::Branch; selection=solidEntry?0:1; requireRelease(); return RestaurantOutcome::Open; }
   pendingOverall=-1; close(); openCooking=true; return RestaurantOutcome::CookRequested; // set after close(): close() clears it
  }
  // Branch: Recovery (option 0) is unavailable without a solid entry.
  if(selection==0 && !solid) return RestaurantOutcome::Open;
  option=selection; return RestaurantOutcome::Resolved;
 }
 // Modal text. beats are the three authored beats, options the four
 // authored branch options. A Closed modal renders the entry (Taste) menu,
 // so the text is the modal text from the first frame the chain is
 // pending, before begin().
 std::string text(const std::array<const char*,3>& beats,const std::array<const char*,4>& options,bool solid) const {
  std::string out="[The Ramen That Saved the Restaurant] ";
  if(stage==RestaurantStage::Help) {
   out+=std::string(beats[1])+"\n";
   out+=std::string(selection==0?"> ":"  ")+"Cook a signature bowl for the competition\n";
   out+=std::string(selection==1?"> ":"  ")+"Not now\n";
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  if(stage==RestaurantStage::Enter) {
   out+="Your signature bowl scored "+std::to_string(pendingOverall)+" ("+restaurantGrade(pendingOverall)+"). ";
   // A weak bowl names the target before the player commits: the
   // Recovery ending needs a Solid bowl, and cooking again is the way.
   out+=pendingOverall>=kRestaurantMinSolidOverall?"Strong enough to win on the broth alone.\n":"Not strong enough to win on the broth alone. A Solid bowl ("+std::to_string(kRestaurantMinSolidOverall)+" or better) would be; enter this one and the Recovery ending closes.\n";
   out+=std::string(selection==0?"> ":"  ")+"Enter the competition with this bowl\n";
   out+=std::string(selection==1?"> ":"  ")+"Cook another bowl\n";
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  if(stage==RestaurantStage::Branch) {
   out+=std::string(beats[2])+"\n";
   const int shown=effectiveSelection(solid);
   for(int i=0;i<4;i++) {
    out+=std::string(i==shown?"> ":"  ")+options[static_cast<std::size_t>(i)];
    if(i==0 && !solid) out+=" (closed: the entry bowl was too weak)"; // the entry is final; the old "(needs a stronger bowl)" read as if cooking again could still open it
    out+="\n";
   }
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  // Taste (or Closed, the entry menu).
  out+=std::string(beats[0])+"\n";
  out+=std::string(selection==0?"> ":"  ")+"Taste the food\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide.";
  return out;
 }
};
inline bool validRestaurantQuest() {
 // The chain encoding fits the one scratch byte: step 0-2 in bits 0-1,
 // the solid flag in bit 2; no other bits are used. The encoding
 // lives in the quest record's stage definitions (R1 M5 step 4).
 const QuestRecord* rec=questRecord(15);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 const QuestStageDef* result=rec!=nullptr?questStage(*rec,rec->dialogueHooks.resultStage):nullptr;
 return branch!=nullptr && result!=nullptr && (branch->advanceParam==3) && (result->advanceParam==4) && (kRestaurantMinSolidOverall==60);
}
}

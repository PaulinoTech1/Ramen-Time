#pragma once
// The shop at 2:13 AM (story quest 13, Part XVIII): one late-night
// encounter, made playable. The player discovers a restaurant that
// appears at an unusual hour, reaches it at 2:13 AM in-game time, cooks
// a bowl for the chef, and resolves the story branch. The authored
// mystery is untouched: the shop is a pop-up, or empty by day, or an
// underground competition, and the player chooses which it was.
//
// World-clock based, never wall clock. The shop is open from 2:13 AM to
// 3:00 AM in-game time (minuteOfDay 133 to 180). The clock advances one
// minute per 60 ticks while the player plays, so the shop is reachable by
// playing into the night and recurs nightly; the player is never asked to
// leave the game running for hours. A visit at the wrong hour shows the
// empty street and the hour to come back.
//
// Chain state lives in QuestLog.marks[13] (the per-quest scratch byte,
// persisted in RTQUEST): step 0 Rumor, 1 Saw the light, 2 Cooked (the
// branch is open). The choice and the After-Close Shoyu reward flow through
// storyChoose, which guards against a second grant. The step mask lives
// in the quest record's branch stage advanceParam; lateNightChainStep
// reads it from the stage definition (R1 M5 step 4).
#include <array>
#include <string>
#include "arena.h"
#include "quest_records.h"
#include "quests.h"
namespace ramen {
// 2:13 AM is minuteOfDay 133; the shop is gone by 3:00 AM (180).
inline constexpr int kLateNightOpenMinute=133;
inline constexpr int kLateNightCloseMinute=180;
inline bool lateNightShopOpen(int minuteOfDay) { return minuteOfDay>=kLateNightOpenMinute && minuteOfDay<kLateNightCloseMinute; }
// Chain state (QuestLog.marks[13]). The step mask is the branch
// stage advanceParam in the quest record; the accessor reads it
// from the stage definition. A missing record reads step 0.
inline int lateNightChainStep(const QuestLog& log) {
 const QuestRecord* rec=questRecord(13);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 return static_cast<int>(log.marks[13]) & (branch!=nullptr?branch->advanceParam:0);
}
inline void lateNightSetSawLight(QuestLog& log) { log.marks[13]=1; }
inline void lateNightSetCooked(QuestLog& log) { log.marks[13]=2; }
enum class LateNightStage { Closed, Rumor, Shop, Branch };
enum class LateNightOutcome { Open, CookRequested, Resolved, Closed };
struct LateNightModal {
 LateNightStage stage{LateNightStage::Closed};
 int selection{};
 int option{-1}; // branch option picked (for Resolved)
 bool notHere{false}; // the player went at the wrong hour; the street is empty
 int deferredAt{-1}; // visit the player deferred on; not re-offered until the next visit
 bool openCooking{false}; // the player chose to cook; the caller opens the cooking modal
 std::array<bool,12> confirmHeld{}, navHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 bool open() const { return stage!=LateNightStage::Closed; }
 void begin(LateNightStage s) { stage=s; selection=0; option=-1; notHere=false; openCooking=false; requireRelease(); }
 void close() { stage=LateNightStage::Closed; openCooking=false; requireRelease(); }
 LateNightOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,int minuteOfDay,QuestLog& log,int hostSlot=-1) {
  bool confirm=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   const bool down=connected && (in[i].interact || in[i].fire);
   // Host authority (Phase F): when hostSlot names a slot, only that
   // slot's confirm resolves the late-night choice; nav stays shared
   // deliberation. hostSlot<0 is the legacy any-player rule. Edge
   // tracking still runs for every slot, so a held button never fires
   // on a later handoff.
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=connected?Arena::safe(in[i].z):0.f;
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage==LateNightStage::Closed) return LateNightOutcome::Closed;
  const int count=stage==LateNightStage::Branch?3:2;
  if(nav!=0) selection=(selection+nav+count)%count;
  if(!confirm) return LateNightOutcome::Open;
  if(stage==LateNightStage::Rumor) {
   // The player already saw the empty street (notHere). A further confirm
   // goes when the shop is now open, or acknowledges it and leaves (defers
   // to the next visit) when it is still the wrong hour, so the modal
   // never traps the player at the wrong hour.
   if(notHere) {
    if(lateNightShopOpen(minuteOfDay)) { lateNightSetSawLight(log); stage=LateNightStage::Shop; selection=0; notHere=false; requireRelease(); return LateNightOutcome::Open; }
    close(); deferredAt=clock; return LateNightOutcome::Closed;
   }
   if(selection==0) {
    if(lateNightShopOpen(minuteOfDay)) { lateNightSetSawLight(log); stage=LateNightStage::Shop; selection=0; notHere=false; requireRelease(); return LateNightOutcome::Open; }
    notHere=true; requireRelease(); return LateNightOutcome::Open;
   }
   close(); deferredAt=clock; return LateNightOutcome::Closed;
  }
  if(stage==LateNightStage::Shop) {
   // Set openCooking after close(): close() clears it.
   if(selection==0) { close(); openCooking=true; return LateNightOutcome::CookRequested; }
   close(); deferredAt=clock; return LateNightOutcome::Closed;
  }
  // Branch: the three authored outcomes.
  option=selection; return LateNightOutcome::Resolved;
 }
 // Modal text. beats are the two authored beats, options the three authored
 // branch options. A Closed modal renders the entry (Rumor) menu, so the
 // text is the modal text from the first frame the chain is pending, before
 // begin(). The Rumor stage shows the empty street when the player went at
 // the wrong hour.
 std::string text(const std::array<const char*,2>& beats,const std::array<const char*,3>& options,int minuteOfDay) const {
  std::string out="[The shop at 2:13 AM] ";
  if(stage==LateNightStage::Shop) {
   out+=std::string(beats[1])+"\n";
   out+=std::string(selection==0?"> ":"  ")+"Cook a bowl for the chef\n";
   out+=std::string(selection==1?"> ":"  ")+"Not now\n";
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  if(stage==LateNightStage::Branch) {
   out+="The chef tastes your bowl. She nods. Then she tells you what the shop is.\n";
   for(int i=0;i<3;i++) out+=std::string(i==selection?"> ":"  ")+options[static_cast<std::size_t>(i)]+"\n";
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  // Rumor (or Closed, the entry menu).
  out+=std::string(beats[0])+"\n";
  if(notHere && !lateNightShopOpen(minuteOfDay)) out+="The street is empty. The shop is not here now. It opens at 2:13 AM.\n";
  out+=std::string(selection==0?"> ":"  ")+"Go at 2:13 AM\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide.";
  return out;
 }
};
}

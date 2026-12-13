#pragma once
// The Last Noodle (story quest 5), made playable.
// The student's taxonomy has forty categories and has never met a
// noodle outside the counter. The brief sends the party to the city's
// four noodle makers (City Pantry vendors, city_pantry.h) for field
// samples. A sample comes with the vendor's usual gift, only in the
// vendor's hours; each one gets its folds counted, because no two
// bowls share the same folds. Abe's night extruder sometimes closes a
// noodle on itself into a knot, and a knot is in none of her
// categories.
//
// The ending follows from what was brought back, never from a menu
// pick:
//  - the knot among the samples: "Boundaries are ambiguous; that is
//    fine" (option 0).
//  - two or more samples, no knot: everything fit, and the framework
//    "becomes the official standard" (option 2).
//  - fewer than two: "The taxonomy was a shelter" (option 1).
//
// Theme strands (docs/narrative/ramen_society.md): the statistician's
// "no two bowls share the same folds", and the mathematicians who
// study the topology of noodles for fun. Fiction; asserts no real fact.
//
// Chain state lives in QuestLog.marks[5] (persisted in RTQUEST): the
// branch stage advanceParam (3) masks the step (1 = collecting) and
// bits 4..7 hold the samples. The result stage carries 0.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "arena.h"
#include "city_pantry.h"
#include "quest_records.h"
#include "quests.h"
namespace ramen {
inline constexpr int kNoodleQuest=5;
inline constexpr int kNoodleSampleCount=4;
inline constexpr int kNoodleSampleShift=4;
inline constexpr int kNoodleSampleMask=0xF0;
inline constexpr int kKnotSample=3; // Abe's
struct NoodleSampleDef {
 int vendor;           // index into kPantryVendors
 const char* name;     // the sample, for the debrief
 const char* where;    // how the brief names the maker
 const char* found;    // what the fold count shows
};
inline constexpr std::array<NoodleSampleDef,kNoodleSampleCount> kNoodleSamples{{
 {0,"Auntie Lan's thin alkaline noodle","Auntie Lan's noodle press cart at the Market, in the morning",
  "Sample for the student: a thin alkaline noodle. You count the folds in the bag: 37. Category 4, straight-cut, alkaline. It fits."},
 {1,"Wojtek's high-hydration noodle","Wojtek at the bakery back door in Kelley Square, before dawn",
  "Sample for the student: a high-hydration noodle, still soft. You count the folds: 52. No bowl you have seen had 52. Category 11. It fits, barely."},
 {5,"Pia's thick wavy noodle","Pia's pasta window on Shrewsbury Street, late afternoon",
  "Sample for the student: a thick wavy noodle. You count the folds: 19, each one a wave. Category 23, the one with the footnote about pasta. It fits."},
 {7,"Abe's knotted noodle","Abe's shop-door extruder on Norwich Street, late at night",
  "Sample for the student: one of Abe's noodles came out of the die and closed on itself. It has no ends. You count the folds and get a different number every time you start. It is a knot, and it is in none of her forty categories."},
}};
inline int noodleStepMask() {
 const QuestRecord* rec=questRecord(kNoodleQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline bool noodleCollecting(const QuestLog& log) { return (static_cast<int>(log.marks[kNoodleQuest]) & noodleStepMask())==1; }
inline int noodleSampleBits(const QuestLog& log) { return (static_cast<int>(log.marks[kNoodleQuest]) & kNoodleSampleMask)>>kNoodleSampleShift; }
inline bool noodleSampleHeld(const QuestLog& log,int k) { return k>=0 && k<kNoodleSampleCount && (noodleSampleBits(log)&(1<<k))!=0; }
inline int noodleSamplesHeld(const QuestLog& log) { int n=0; for(int k=0;k<kNoodleSampleCount;k++) if(noodleSampleHeld(log,k)) ++n; return n; }
inline void noodleStartCollecting(QuestLog& log) {
 log.marks[kNoodleQuest]=static_cast<std::uint8_t>((static_cast<int>(log.marks[kNoodleQuest]) & kNoodleSampleMask) | (1 & noodleStepMask()));
}
inline void noodleTakeSample(QuestLog& log,int k) {
 if(k<0 || k>=kNoodleSampleCount) return;
 log.marks[kNoodleQuest]=static_cast<std::uint8_t>(static_cast<int>(log.marks[kNoodleQuest]) | (1<<(k+kNoodleSampleShift)));
}
// The option the samples earn, in the record's option order:
// 0 ambiguous boundaries, 1 a shelter, 2 the official standard.
inline int noodleEarnedOption(int bits) {
 if((bits&(1<<kKnotSample))!=0) return 0;
 int n=0; for(int k=0;k<kNoodleSampleCount;k++) if((bits&(1<<k))!=0) ++n;
 return n>=2?2:1;
}
inline bool noodleQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kNoodleQuest)]==2 && log.choices[static_cast<std::size_t>(kNoodleQuest)]==0 && noodleCollecting(log);
}
// The sample this pantry vendor still owes the student, or -1.
inline int noodleSampleForVendor(const QuestLog& log,int vendor) {
 if(!noodleQuestLive(log)) return -1;
 for(int k=0;k<kNoodleSampleCount;k++) if(kNoodleSamples[static_cast<std::size_t>(k)].vendor==vendor) return noodleSampleHeld(log,k)?-1:k;
 return -1;
}
inline std::string noodleSampleTakenText(const QuestLog& log,int k) {
 if(k<0 || k>=kNoodleSampleCount) return "";
 const int n=noodleSamplesHeld(log);
 std::string out=kNoodleSamples[static_cast<std::size_t>(k)].found;
 out+="\nThe Last Noodle: "+std::to_string(n)+" of 4 samples. ";
 out+=n>=kNoodleSampleCount?"That is every maker. The student is at the counter.":"Bring them to the student when you are ready, or keep collecting.";
 return out;
}
inline bool validNoodleSamples() {
 if(noodleStepMask()!=3 || (noodleStepMask()&kNoodleSampleMask)!=0) return false;
 const QuestRecord* rec=questRecord(kNoodleQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 for(int a=0;a<kNoodleSampleCount;a++) {
  const int v=kNoodleSamples[static_cast<std::size_t>(a)].vendor;
  if(v<0 || v>=kPantryVendorCount) return false;
  const std::string id=kPantryVendors[static_cast<std::size_t>(v)].ingredientId;
  if(id.find("noodles")==std::string::npos) return false; // every sample maker makes noodles
  for(int b=a+1;b<kNoodleSampleCount;b++) if(kNoodleSamples[static_cast<std::size_t>(b)].vendor==v) return false;
 }
 QuestLog log; noodleStartCollecting(log);
 if(!noodleCollecting(log) || noodleSamplesHeld(log)!=0) return false;
 for(int k=0;k<kNoodleSampleCount;k++) { noodleTakeSample(log,k); if(!noodleSampleHeld(log,k) || noodleSamplesHeld(log)!=k+1 || !noodleCollecting(log)) return false; }
 return noodleEarnedOption(0)==1 && noodleEarnedOption(1)==1 && noodleEarnedOption(3)==2 && noodleEarnedOption(7)==2 && noodleEarnedOption(8)==0 && noodleEarnedOption(15)==0;
}
enum class NoodleStage { Closed, Brief, Debrief };
enum class NoodleOutcome { Open, Started, Resolved, Closed };
struct NoodleModal {
 NoodleStage stage{NoodleStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1};
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=NoodleStage::Closed; }
 void begin(NoodleStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=NoodleStage::Closed; requireRelease(); }
 int count() const { return 2; }
 NoodleOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return NoodleOutcome::Closed;
  selection=((selection%2)+2)%2;
  if(back) { close(); deferredAt=clock; return NoodleOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+2)%2; return NoodleOutcome::Open; }
  if(!confirm) return NoodleOutcome::Open;
  if(selection==0) {
   if(stage==NoodleStage::Brief) { noodleStartCollecting(log); close(); deferredAt=clock; return NoodleOutcome::Started; }
   option=noodleEarnedOption(noodleSampleBits(log)); return NoodleOutcome::Resolved;
  }
  close(); deferredAt=clock; return NoodleOutcome::Closed;
 }
 std::string text(const std::array<const char*,3>& beats,const QuestLog& log) const {
  std::string out="[The Last Noodle] ";
  if(stage==NoodleStage::Debrief) {
   const int n=noodleSamplesHeld(log);
   out+="She clears a space between the categories. You have "+std::to_string(n)+" of the 4 samples";
   if(n>0) {
    out+=":";
    bool first=true;
    for(int k=0;k<kNoodleSampleCount;k++) if(noodleSampleHeld(log,k)) { out+=(first?" ":", ")+std::string(kNoodleSamples[static_cast<std::size_t>(k)].name); first=false; }
   }
   out+=".\n";
   if(n<kNoodleSampleCount) {
    out+="Still to collect:";
    for(int k=0;k<kNoodleSampleCount;k++) if(!noodleSampleHeld(log,k)) out+="\n - "+std::string(kNoodleSamples[static_cast<std::size_t>(k)].where);
    out+="\n";
   }
   out+=std::string(selection==0?"> ":"  ")+"Show her the samples\n";
   out+=std::string(selection==1?"> ":"  ")+"Keep collecting\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[2])+"\n";
  out+="She wants field samples, to test the taxonomy against noodles it has not met. The city's noodle makers:";
  for(const auto& d:kNoodleSamples) out+="\n - "+std::string(d.where);
  out+="\nAsk each maker for a sample when their stall is open.\n";
  out+=std::string(selection==0?"> ":"  ")+"Collect samples\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};
} // namespace ramen

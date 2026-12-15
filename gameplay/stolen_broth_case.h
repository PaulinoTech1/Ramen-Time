#pragma once
// The Stolen Broth (story quest 8), made playable. A restaurant owner
// believes a rival is selling his broth. He gives the player a jar of
// his own as the reference and three leads; the player goes out and
// gathers the evidence, each piece in its own district and at its own
// hours:
//  - the rival's broth, sold from a cart on Portland Street in the
//    evening (5 PM to 11 PM);
//  - the bones both kitchens buy, unloaded on Norwich Street in the
//    early morning (5 AM to 10 AM);
//  - the old employee's notes, left in a bench box in Elm Park (any
//    hour).
// Back at the counter the lab bench reads what the player brought,
// with honest chemistry: two broths with the same pH prove less than
// they seem, because the bones set most of it. The ending follows from
// the evidence held, never from a menu pick:
//  - broth, bones and notes: "Reconciliation and licensing" (option 0).
//    The full picture: same supplier, his recipe in her hand, and the
//    one step the rival skipped. Something to settle, not to fight.
//  - broth and notes, no bones: "It was betrayal" (option 1). Proof of
//    copying without the context that would have softened it.
//  - broth and bones, no notes: "The recipe becomes universal" (option
//    3). The chemistry says anyone with those bones lands close; he
//    publishes it himself.
//  - anything less: "Insufficient evidence" (option 2).
// The player chooses when to stop gathering.
//
// Theme strand (docs/narrative/ramen_society.md): chemistry, the pursuit
// of better ramen through broth pH and what the noodle is made of.
//
// Chain state lives in QuestLog.marks[8] (the per-quest scratch byte,
// persisted in RTQUEST): the branch stage advanceParam (3) masks the
// step (1 = investigating), and bits 4..6 hold the evidence. The
// result stage carries 0. The choice flows through storyChoose, which
// guards the Supplier's Shoyu against a second grant.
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
inline constexpr int kBrothCaseQuest=8;
inline constexpr int kBrothEvidenceCount=3;
inline constexpr int kBrothEvidenceShift=4;
inline constexpr int kBrothEvidenceMask=0x70;
inline constexpr float kBrothEvidenceRadius2=2.25f; // 1.5 units, the pantry's reach
enum BrothEvidence { kRivalBroth=0, kSupplierBones=1, kEmployeeNotes=2 };
struct BrothEvidenceDef {
 AreaId area; float x,z;
 int openHour, closeHour; // the window, wrapping midnight; equal means any hour
 const char* name;    // for the prompt and the debrief list
 const char* lead;    // how the owner put it, in the brief
 const char* found;   // what the player sees when they take it
 const char* closed;  // what the spot says out of hours
 const char* lab;     // what the lab bench reads from it
 float r,g,b;
};
inline constexpr std::array<BrothEvidenceDef,kBrothEvidenceCount> kBrothEvidence{{
 {AreaId::PortlandStreet,-0.5f,4.0f,17,23,"the rival's broth cart",
  "the rival sells it from a cart by the train station, evenings",
  "The rival's cart is doing good business. You buy a pint of the broth to go. It smells right. That is the problem.",
  "The rival's cart is shuttered. A chalk sign on the lid: OPEN 5 PM TO 11 PM.",
  "The rival's broth reads pH 6.0, his own 5.9, each plus or minus 0.1. The same within the error. On its own that proves little: half the shoyu in the city reads like that.",
  0.70f,0.30f,0.18f},
 {AreaId::NorwichStreet,-2.5f,1.0f,5,10,"the supplier's bone crates",
  "both kitchens buy bones from the same supplier; the truck unloads on Norwich Street early in the morning",
  "The supplier's driver lets you take a bag of the bones both kitchens buy. 'Same bones for everybody,' he says. 'What they do with them is their business.'",
  "The loading dock is empty. The supplier's truck comes in the early morning, 5 AM to 10 AM.",
  "The bones, simmered plain with nothing added, already read pH 5.9. Anyone who buys from that truck starts close to his broth before they do anything clever.",
  0.82f,0.78f,0.66f},
 {AreaId::ElmPark,-5.5f,0.5f,0,0,"the bench box of notes",
  "the employee who left used to sit in Elm Park after shifts and write, in a box under the bench",
  "Under the bench, a tin box of kitchen notes. His recipe, in her handwriting, copied in a hurry. The second blanching of the bones is missing.",
  "",
  "Her notes are his recipe with the second blanching missing. That step is what keeps a broth clear. The rival's broth is cloudy in exactly that way.",
  0.46f,0.48f,0.52f},
}};
inline bool brothEvidenceOpen(const BrothEvidenceDef& d,int hour) {
 if(d.openHour==d.closeHour) return true;
 if(d.openHour<d.closeHour) return hour>=d.openHour && hour<d.closeHour;
 return hour>=d.openHour || hour<d.closeHour;
}
inline int brothCaseStepMask() {
 const QuestRecord* rec=questRecord(kBrothCaseQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline bool brothCaseInvestigating(const QuestLog& log) { return (static_cast<int>(log.marks[kBrothCaseQuest]) & brothCaseStepMask())==1; }
inline int brothEvidenceBits(const QuestLog& log) { return (static_cast<int>(log.marks[kBrothCaseQuest]) & kBrothEvidenceMask)>>kBrothEvidenceShift; }
inline bool brothEvidenceHeld(const QuestLog& log,int e) { return e>=0 && e<kBrothEvidenceCount && (brothEvidenceBits(log)&(1<<e))!=0; }
inline int brothEvidenceCountHeld(const QuestLog& log) { int n=0; for(int e=0;e<kBrothEvidenceCount;e++) if(brothEvidenceHeld(log,e)) ++n; return n; }
inline void brothCaseStart(QuestLog& log) {
 log.marks[kBrothCaseQuest]=static_cast<std::uint8_t>((static_cast<int>(log.marks[kBrothCaseQuest]) & kBrothEvidenceMask) | (1 & brothCaseStepMask()));
}
inline void brothCaseTake(QuestLog& log,int e) {
 if(e<0 || e>=kBrothEvidenceCount) return;
 log.marks[kBrothCaseQuest]=static_cast<std::uint8_t>(static_cast<int>(log.marks[kBrothCaseQuest]) | (1<<(e+kBrothEvidenceShift)));
}
// The option the evidence earns, in the record's option order:
// 0 reconciliation, 1 betrayal, 2 insufficient, 3 universal.
inline int brothCaseEarnedOption(int bits) {
 const bool rival=(bits&(1<<kRivalBroth))!=0,bones=(bits&(1<<kSupplierBones))!=0,notes=(bits&(1<<kEmployeeNotes))!=0;
 if(rival && bones && notes) return 0;
 if(rival && notes) return 1;
 if(rival && bones) return 3;
 return 2;
}
inline bool brothCaseLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kBrothCaseQuest)]==2 && log.choices[static_cast<std::size_t>(kBrothCaseQuest)]==0 && brothCaseInvestigating(log);
}
// The untaken piece of evidence in this area within reach, or -1.
inline int nearestBrothEvidence(const QuestLog& log,AreaId area,float x,float z) {
 if(!brothCaseLive(log)) return -1;
 int best=-1; float bestD=kBrothEvidenceRadius2;
 for(int e=0;e<kBrothEvidenceCount;e++) {
  const auto& d=kBrothEvidence[static_cast<std::size_t>(e)];
  if(d.area!=area || brothEvidenceHeld(log,e)) continue;
  const float dx=x-d.x,dz=z-d.z,d2=dx*dx+dz*dz;
  if(d2<=bestD) { bestD=d2; best=e; }
 }
 return best;
}
inline std::string brothEvidencePrompt(int e,bool open) {
 if(e<0 || e>=kBrothEvidenceCount) return "";
 const auto& d=kBrothEvidence[static_cast<std::size_t>(e)];
 return std::string(open?"Press Confirm to take a sample from ":"Press Confirm to look at ")+d.name+".";
}
inline std::string brothEvidenceTakenText(const QuestLog& log,int e) {
 if(e<0 || e>=kBrothEvidenceCount) return "";
 const int n=brothEvidenceCountHeld(log);
 std::string out=kBrothEvidence[static_cast<std::size_t>(e)].found;
 out+="\nThe Stolen Broth: "+std::to_string(n)+" of 3 pieces of evidence. ";
 out+=n>=kBrothEvidenceCount?"That is everything. The owner is at the counter.":"Take it to the counter when you are ready, or keep gathering.";
 return out;
}
inline bool validBrothCase() {
 if(brothCaseStepMask()!=3 || (brothCaseStepMask()&kBrothEvidenceMask)!=0) return false;
 const QuestRecord* rec=questRecord(kBrothCaseQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=4) return false;
 QuestLog log; brothCaseStart(log);
 if(!brothCaseInvestigating(log) || brothEvidenceCountHeld(log)!=0) return false;
 for(int e=0;e<kBrothEvidenceCount;e++) { brothCaseTake(log,e); if(!brothEvidenceHeld(log,e) || brothEvidenceCountHeld(log)!=e+1 || !brothCaseInvestigating(log)) return false; }
 if(brothCaseEarnedOption(7)!=0 || brothCaseEarnedOption(5)!=1 || brothCaseEarnedOption(3)!=3) return false;
 for(int bits:{0,1,2,4,6}) if(brothCaseEarnedOption(bits)!=2) return false;
 return true;
}
enum class BrothCaseStage { Closed, Brief, Debrief };
enum class BrothCaseOutcome { Open, Started, Resolved, Closed };
struct BrothCaseModal {
 BrothCaseStage stage{BrothCaseStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1};
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=BrothCaseStage::Closed; }
 void begin(BrothCaseStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=BrothCaseStage::Closed; requireRelease(); }
 BrothCaseOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return BrothCaseOutcome::Closed;
  selection=((selection%2)+2)%2;
  if(back) { close(); deferredAt=clock; return BrothCaseOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+2)%2; return BrothCaseOutcome::Open; } // never decide a line scrolled to unread
  if(!confirm) return BrothCaseOutcome::Open;
  if(selection==0) {
   if(stage==BrothCaseStage::Brief) { brothCaseStart(log); close(); deferredAt=clock; return BrothCaseOutcome::Started; }
   option=brothCaseEarnedOption(brothEvidenceBits(log)); return BrothCaseOutcome::Resolved;
  }
  close(); deferredAt=clock; return BrothCaseOutcome::Closed;
 }
 std::string text(const std::array<const char*,3>& beats,const QuestLog& log) const {
  std::string out="[The Stolen Broth] ";
  if(stage==BrothCaseStage::Debrief) {
   const int bits=brothEvidenceBits(log);
   out+="The owner clears a corner of the counter for a lab bench: a pH meter, two glasses, his own broth as the reference.";
   if(bits==0) out+=" You have nothing to put next to it yet.";
   for(int e=0;e<kBrothEvidenceCount;e++) if(brothEvidenceHeld(log,e)) out+="\n - "+std::string(kBrothEvidence[static_cast<std::size_t>(e)].lab);
   if((bits&(1<<kRivalBroth))!=0 && (bits&(1<<kEmployeeNotes))!=0) out+="\n - Side by side, the rival's broth is cloudy where his is clear. The missing step shows in the glass.";
   out+="\n";
   if(brothEvidenceCountHeld(log)<kBrothEvidenceCount) {
    out+="Still out there:";
    for(int e=0;e<kBrothEvidenceCount;e++) if(!brothEvidenceHeld(log,e)) out+="\n - "+std::string(kBrothEvidence[static_cast<std::size_t>(e)].lead);
    out+="\n";
   }
   out+=std::string(selection==0?"> ":"  ")+"Show him what the bench says\n";
   out+=std::string(selection==1?"> ":"  ")+"Keep gathering\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[2])+"\n";
  out+="He hands you a jar of his own broth as the reference. Three things would tell you more:";
  for(const auto& d:kBrothEvidence) out+="\n - "+std::string(d.lead);
  out+="\nBring back what you can. The bench will say what it proves, and no more.\n";
  out+=std::string(selection==0?"> ":"  ")+"Take the case\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};
} // namespace ramen

#pragma once
// The Ramen That Never Arrived (story quest 22), made playable.
// A bowl sits on the counter for ticket 31, and the customer never
// came. The employee will not throw it away. The brief gives the one
// place the order slip names; the party follows the customer's
// evening through the city, one sighting at a time. Each sighting
// says where the next one is, so the trail is followed by word, not
// by markers, and two of the three keep hours.
//
// The ending follows from how far the trail was followed, never from
// a menu pick:
//  - all three sightings: "A mundane explanation" (option 0). The
//    customer is found, an hour late, apologizing.
//  - one or two: "Unclear" (option 2).
//  - none: "A sad ending" (option 1).
//
// Theme strand (docs/narrative/ramen_society.md): the economy is
// measured in the distribution of ramen. The customer was a courier
// who spent the evening carrying other people's bowls, and the bowl
// that never arrived is a hole in the city's count. Fiction set in
// real districts; it asserts no real fact.
//
// Chain state lives in QuestLog.marks[22] (persisted in RTQUEST): the
// branch stage advanceParam (3) masks the step (1 = following), and
// bits 4..5 hold how many sightings are found (0..3), always in order.
// The result stage carries 0. The choice flows through storyChoose.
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
inline constexpr int kBowlQuest=22;
inline constexpr int kBowlSightingCount=3;
inline constexpr int kBowlSightingShift=4;
inline constexpr int kBowlSightingMask=0x30;
inline constexpr float kBowlSightingRadius2=2.25f; // 1.5 units, the pantry's reach
struct BowlSightingDef {
 AreaId area; float x,z;
 int openHour,closeHour; // open while openHour <= h < closeHour (wraps); equal means any hour
 const char* name;   // what it is, for the debrief and the prompt
 const char* lead;   // how the previous step names it
 const char* found;  // what the player sees
 const char* closed; // out of hours
 float r,g,b;
};
inline constexpr std::array<BowlSightingDef,kBowlSightingCount> kBowlSightings{{
 {AreaId::ShrewsburyStreet,0.0f,6.5f,16,23,"the bus shelter",
  "the bus shelter on Shrewsbury Street, where the slip says the order was placed, in the evening",
  "The bus shelter. Someone has ringed the Lake line on the timetable in pencil, and written 31 under it, the number on the ticket. On the bench, a courier's tally slip: three bowls marked delivered, a fourth marked 'mine, later.'",
  "The shelter is dark and the timetable is unreadable. The evening buses run from 4 PM to 11 PM.",
  0.40f,0.52f,0.62f},
 {AreaId::QuinsigamondLake,6.0f,6.5f,0,0,"the boathouse bench",
  "the boathouse bench at the lake, where the evening route ends",
  "Two empty takeout bowls stacked on the boathouse bench, from two other shops, both signed for in the same hand. Whoever ordered the bowl spent the evening carrying everyone else's. The second slip says the run is counted at the Exchange board in Kelley Square.",
  "",
  0.55f,0.42f,0.30f},
 {AreaId::KelleySquare,-2.5f,-7.0f,6,18,"the Exchange board",
  "the Exchange board in Kelley Square, where the city counts its bowls, open in the daytime",
  "The Exchange board, where the city chalks up how many bowls went where. Under last night's count: one courier short, one bowl unclaimed. The courier's name is the name on ticket 31. The shift ran long. They never got to eat.",
  "The Exchange board is shuttered for the night. The counters chalk it up from 6 AM to 6 PM.",
  0.20f,0.30f,0.24f},
}};
inline bool bowlSightingOpen(const BowlSightingDef& d,int hour) {
 if(d.openHour==d.closeHour) return true;
 const int h=((hour%24)+24)%24;
 return d.openHour<d.closeHour?(h>=d.openHour && h<d.closeHour):(h>=d.openHour || h<d.closeHour);
}
inline int bowlStepMask() {
 const QuestRecord* rec=questRecord(kBowlQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline bool bowlFollowing(const QuestLog& log) { return (static_cast<int>(log.marks[kBowlQuest]) & bowlStepMask())==1; }
inline int bowlSightingsFound(const QuestLog& log) { return std::min((static_cast<int>(log.marks[kBowlQuest]) & kBowlSightingMask)>>kBowlSightingShift,kBowlSightingCount); }
inline void bowlStartTrail(QuestLog& log) {
 log.marks[kBowlQuest]=static_cast<std::uint8_t>((static_cast<int>(log.marks[kBowlQuest]) & kBowlSightingMask) | (1 & bowlStepMask()));
}
// Sightings are found in order: only the next one counts.
inline void bowlMarkSighting(QuestLog& log,int s) {
 if(s!=bowlSightingsFound(log) || s>=kBowlSightingCount) return;
 const int keep=static_cast<int>(log.marks[kBowlQuest]) & ~kBowlSightingMask;
 log.marks[kBowlQuest]=static_cast<std::uint8_t>(keep | ((s+1)<<kBowlSightingShift));
}
// The option the trail earns, in the record's option order:
// 0 "A mundane explanation", 1 "A sad ending", 2 "Unclear".
inline int bowlEarnedOption(int found) { return found>=kBowlSightingCount?0:found>=1?2:1; }
inline bool bowlQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kBowlQuest)]==2 && log.choices[static_cast<std::size_t>(kBowlQuest)]==0 && bowlFollowing(log);
}
// The next sighting, if it is in this area within reach of (x,z), or -1.
inline int nearestBowlSighting(const QuestLog& log,AreaId area,float x,float z) {
 if(!bowlQuestLive(log)) return -1;
 const int s=bowlSightingsFound(log);
 if(s>=kBowlSightingCount) return -1;
 const auto& d=kBowlSightings[static_cast<std::size_t>(s)];
 if(d.area!=area) return -1;
 const float dx=x-d.x,dz=z-d.z;
 return dx*dx+dz*dz<=kBowlSightingRadius2?s:-1;
}
inline std::string bowlSightingPrompt(int s,bool open) {
 if(s<0 || s>=kBowlSightingCount) return "";
 return std::string("Press Confirm to look at ")+kBowlSightings[static_cast<std::size_t>(s)].name+(open?".":" (closed).");
}
inline std::string bowlSightingFoundText(const QuestLog& log,int s) {
 if(s<0 || s>=kBowlSightingCount) return "";
 const int n=bowlSightingsFound(log);
 std::string out=kBowlSightings[static_cast<std::size_t>(s)].found;
 out+="\nTicket 31: "+std::to_string(n)+" of 3 sightings. ";
 if(n>=kBowlSightingCount) out+="You know who it was for. The bowl is still on the counter.";
 else out+="Next: "+std::string(kBowlSightings[static_cast<std::size_t>(n)].lead)+".";
 return out;
}
inline bool validUnclaimedBowl() {
 if(bowlStepMask()!=3 || (bowlStepMask()&kBowlSightingMask)!=0) return false;
 const QuestRecord* rec=questRecord(kBowlQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 QuestLog log; bowlStartTrail(log);
 if(!bowlFollowing(log) || bowlSightingsFound(log)!=0) return false;
 bowlMarkSighting(log,1); if(bowlSightingsFound(log)!=0) return false; // out of order is ignored
 for(int s=0;s<kBowlSightingCount;s++) { bowlMarkSighting(log,s); if(bowlSightingsFound(log)!=s+1 || !bowlFollowing(log)) return false; }
 for(int a=0;a<kBowlSightingCount;a++) for(int b=a+1;b<kBowlSightingCount;b++) if(kBowlSightings[static_cast<std::size_t>(a)].area==kBowlSightings[static_cast<std::size_t>(b)].area) return false;
 return bowlEarnedOption(3)==0 && bowlEarnedOption(2)==2 && bowlEarnedOption(1)==2 && bowlEarnedOption(0)==1;
}
inline const char* bowlDebriefLine(int found) {
 if(found>=kBowlSightingCount) return "You tell her about the shelter, the boathouse and the board. She reads the name off the ticket again, slower. 'A courier,' she says. 'Carrying everyone's but their own.'";
 if(found>=1) return "You tell her what you found. It is the start of a story, not the end of one. She keeps the ticket on the rail.";
 return "You have nothing to tell her. The bowl has gone cold. She looks at it a while longer.";
}
enum class BowlStage { Closed, Brief, Debrief };
enum class BowlOutcome { Open, Started, Resolved, Closed };
struct BowlModal {
 BowlStage stage{BowlStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1};
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=BowlStage::Closed; }
 void begin(BowlStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=BowlStage::Closed; requireRelease(); }
 int count() const { return 2; }
 BowlOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return BowlOutcome::Closed;
  selection=((selection%2)+2)%2;
  if(back) { close(); deferredAt=clock; return BowlOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+2)%2; return BowlOutcome::Open; }
  if(!confirm) return BowlOutcome::Open;
  if(selection==0) {
   if(stage==BowlStage::Brief) { bowlStartTrail(log); close(); deferredAt=clock; return BowlOutcome::Started; }
   option=bowlEarnedOption(bowlSightingsFound(log)); return BowlOutcome::Resolved;
  }
  close(); deferredAt=clock; return BowlOutcome::Closed;
 }
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[The Ramen That Never Arrived] ";
  if(stage==BowlStage::Debrief) {
   const int n=bowlSightingsFound(log);
   out+="The bowl is still on the counter. You have followed the trail "+std::to_string(n)+" of 3 steps";
   if(n>0) {
    out+=":";
    for(int s=0;s<n;s++) out+=(s==0?" ":", ")+std::string(kBowlSightings[static_cast<std::size_t>(s)].name);
   }
   out+=".\n";
   if(n<kBowlSightingCount) out+="Next on the trail: "+std::string(kBowlSightings[static_cast<std::size_t>(n)].lead)+".\n";
   out+=std::string(selection==0?"> ":"  ")+"Tell her what you found\n";
   out+=std::string(selection==1?"> ":"  ")+"Keep following\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  out+="The order slip has one place on it: "+std::string(kBowlSightings[0].lead)+". Follow the customer's evening from there.\n";
  out+=std::string(selection==0?"> ":"  ")+"Follow the ticket\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};
} // namespace ramen

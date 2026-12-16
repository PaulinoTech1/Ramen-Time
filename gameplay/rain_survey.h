#pragma once
// The Topology of Rain (story quest 4), made playable: the gutter
// survey.
//
// The mathematician's model predicts rain, and it predicts where the
// rain goes. The brief at the counter hands the party his sample bowl.
// When the rain comes, the Market hall's awning drains through five
// spouts along its south edge, numbered 1 to 5 from the west wall, and
// he calls from his table which spout will drip next. The water swells
// at the real spout for a moment before it falls. Catch the drop in
// the bowl by standing under the spout when it lands.
//
// The game in it: his call comes early and is mostly wrong; the swell
// is always right but late; and the puddles under the spouts are older
// than his model. They show where the water usually goes (the base
// rate). A player who stands where the puddles are deepest and reacts
// to the swell catches most of the drops; a player who chases his
// calls catches few and believes in the model.
//
// The ending follows from the log, never from a menu pick:
//  - followed his calls on most drips: "Encourage him" (option 1).
//  - caught 9 or more of the 15 drops: "Show him the log" (option 0,
//    the Base Rate achievement).
//  - caught 4 to 8: "Wait for the specific prediction" (option 2).
//  - fewer: nothing to show yet; survey again on the next rain.
//
// Chain state lives in QuestLog.marks[4] (persisted in RTQUEST): bit 7
// marks the survey format (older saves kept a rain-day tally in this
// byte, and any byte without bit 7 reads as a fresh quest), the branch
// stage advanceParam (3) masks the step (1 = surveying, 2 = logged),
// bits 2..5 hold the catches and bit 6 whether you followed his calls.
// The result stage carries 0. The run itself is transient.
//
// Theme strands (docs/narrative/ramen_society.md): the quantitative
// people who measure everything about ramen, and the mathematician
// whose model skips the base rate. Fiction; asserts no real fact.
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
inline constexpr int kRainQuest=4;
inline constexpr int kRainSpoutCount=5;
inline constexpr int kRainDrips=15;
inline constexpr int kRainLeadTicks=90;      // he opens the notebook before the first call
inline constexpr int kRainCycleTicks=90;     // one drip: his call at 0, the swell at kRainSwellAt, the drop at the end
inline constexpr int kRainSwellAt=54;        // 36 ticks (0.6 s) of truthful warning
inline constexpr float kRainSpoutZ=-1.0f;    // the drops land just south of the awning edge (z=-1.5)
inline constexpr float kRainCatchRadius=0.55f;
inline constexpr float kRainFollowRadius=0.9f;
inline constexpr int kRainShowLog=9;          // catches for option 0
inline constexpr int kRainInconclusive=4;     // catches for option 2
inline constexpr int kRainFollowedDrips=8;    // more than half the drips at his call: option 1
inline constexpr int kRainFormatBit=0x80;
inline constexpr int kRainFollowedBit=0x40;
inline constexpr int kRainCatchShift=2;
inline constexpr int kRainCatchMask=0x3C;
// The spouts, west to east. Weight is how often the water goes there
// (percent): the awning pitches toward spouts 2 and 3. The puddle
// under each spout is drawn to that size, so the base rate is on the
// ground for anyone who looks.
struct RainSpoutDef { float x; int weight; const char* where; };
inline constexpr std::array<RainSpoutDef,kRainSpoutCount> kRainSpouts{{
 {-4.f,6,"by the west gate"},
 {-2.f,36,"west of center"},
 {0.f,30,"at the center"},
 {2.f,18,"east of center"},
 {4.f,10,"by the east gate"},
}};
inline int rainStepMask() {
 const QuestRecord* rec=questRecord(kRainQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int rainMarks(const QuestLog& log) { return static_cast<int>(log.marks[kRainQuest]); }
// A byte without the format bit is an older save's rain-day tally:
// it reads as a fresh quest (step 0, no log).
inline int rainChainStep(const QuestLog& log) { const int m=rainMarks(log); return (m&kRainFormatBit)==0?0:(m&rainStepMask()); }
inline bool rainSurveying(const QuestLog& log) { return rainChainStep(log)==1; }
inline bool rainLogged(const QuestLog& log) { return rainChainStep(log)==2; }
inline int rainCatches(const QuestLog& log) { return rainLogged(log)?(rainMarks(log)&kRainCatchMask)>>kRainCatchShift:0; }
inline bool rainFollowed(const QuestLog& log) { return rainLogged(log) && (rainMarks(log)&kRainFollowedBit)!=0; }
inline void rainStartSurvey(QuestLog& log) {
 log.marks[kRainQuest]=static_cast<std::uint8_t>(kRainFormatBit | (1 & rainStepMask()));
}
inline void rainRecord(QuestLog& log,int catches,bool followed) {
 const int c=std::clamp(catches,0,kRainDrips);
 log.marks[kRainQuest]=static_cast<std::uint8_t>(kRainFormatBit | (2 & rainStepMask()) | (c<<kRainCatchShift) | (followed?kRainFollowedBit:0));
}
// The option the log earns, in the record's option order (0 show him
// the log, 1 encourage him, 2 wait for the specific prediction), or -1
// with nothing worth showing.
inline int rainEarnedOptionFor(bool logged,int catches,bool followed) {
 if(!logged) return -1;
 if(followed) return 1;
 if(catches>=kRainShowLog) return 0;
 if(catches>=kRainInconclusive) return 2;
 return -1;
}
inline int rainEarnedOption(const QuestLog& log) { return rainEarnedOptionFor(rainLogged(log),rainCatches(log),rainFollowed(log)); }
inline bool rainQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kRainQuest)]==2 && log.choices[static_cast<std::size_t>(kRainQuest)]==0;
}
inline bool rainNearSpoutLine(AreaId area,float x,float z) {
 return area==AreaId::Market && std::abs(x)<=5.f && z>=-2.2f && z<=0.4f;
}
// --- The survey run (transient). ---
enum class RainEvent { None, Call, Swell, Caught, Missed, Finished };
struct RainSurveyRun {
 bool active{};
 int ticks{};                   // since the start, lead included
 int drip{};                    // the drip in play, 0..kRainDrips-1
 int catches{}, callsRight{}, follows{};
 std::array<std::uint8_t,kRainDrips> actual{}, calls{};
 std::array<std::uint8_t,kRainSpoutCount> landed{}; // where the water went this run
 int lastCaught{-1};            // the spout of the last caught drop, for the bowl's splash
 void start(int attempt) {
  *this=RainSurveyRun{};
  active=true;
  // Deterministic per attempt: a retry is a new rain, never the same one.
  std::uint32_t seed=static_cast<std::uint32_t>(std::max(0,attempt))*2654435761u+0x9E3779B9u;
  const auto next=[&seed]{ seed=seed*1664525u+1013904223u; return seed>>8; };
  for(int k=0;k<kRainDrips;k++) {
   int roll=static_cast<int>(next()%100u),pick=kRainSpoutCount-1;
   for(int s=0;s<kRainSpoutCount;s++) { roll-=kRainSpouts[static_cast<std::size_t>(s)].weight; if(roll<0) { pick=s; break; } }
   actual[static_cast<std::size_t>(k)]=static_cast<std::uint8_t>(pick);
   // His model reads the curvature of the last drop and calls two
   // spouts over. It sounds rigorous. It ignores where water goes.
   calls[static_cast<std::size_t>(k)]=static_cast<std::uint8_t>(k==0?2:(actual[static_cast<std::size_t>(k-1)]+2)%kRainSpoutCount);
  }
 }
 void abandon() { active=false; }
 bool leadIn() const { return ticks<kRainLeadTicks; }
 int cycleTick() const { return leadIn()?-1:(ticks-kRainLeadTicks)%kRainCycleTicks; }
 int called() const { return active && !leadIn()?static_cast<int>(calls[static_cast<std::size_t>(std::min(drip,kRainDrips-1))]):-1; }
 int swelling() const { return active && !leadIn() && cycleTick()>=kRainSwellAt?static_cast<int>(actual[static_cast<std::size_t>(std::min(drip,kRainDrips-1))]):-1; }
 float swellAmount() const { return swelling()<0?0.f:static_cast<float>(cycleTick()-kRainSwellAt)/static_cast<float>(kRainCycleTicks-kRainSwellAt); }
 bool followed() const { return follows>=kRainFollowedDrips; }
 int earnedOption() const { return rainEarnedOptionFor(true,catches,followed()); }
 static bool near(const std::array<WorldWalker,12>& walkers,unsigned humans,float x,float z,float r) {
  for(unsigned i=0;i<12;i++) {
   if((humans&(1u<<i))==0) continue;
   const float dx=walkers[i].x-x,dz=walkers[i].z-z;
   if(dx*dx+dz*dz<=r*r) return true;
  }
  return false;
 }
 RainEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return RainEvent::None;
  ++ticks;
  if(leadIn()) return RainEvent::None;
  const int t=cycleTick();
  const auto k=static_cast<std::size_t>(drip);
  if(t==0) return RainEvent::Call;
  if(t==kRainSwellAt) {
   const auto& call=kRainSpouts[calls[k]];
   if(near(walkers,humans,call.x,kRainSpoutZ,kRainFollowRadius)) ++follows;
   return RainEvent::Swell;
  }
  if(t!=kRainCycleTicks-1) return RainEvent::None;
  // The drop lands.
  const int spout=actual[k];
  const auto& def=kRainSpouts[static_cast<std::size_t>(spout)];
  ++landed[static_cast<std::size_t>(spout)];
  if(calls[k]==actual[k]) ++callsRight;
  const bool caught=near(walkers,humans,def.x,kRainSpoutZ,kRainCatchRadius);
  if(caught) { ++catches; lastCaught=spout; }
  ++drip;
  if(drip>=kRainDrips) { active=false; return RainEvent::Finished; }
  return caught?RainEvent::Caught:RainEvent::Missed;
 }
};
inline std::string rainSpoutName(int s) { return "spout "+std::to_string(s+1); }
// The guide line while the survey runs: the count, his call, and the
// swell when it shows. The swell is the line that matters, so it
// leads once it is up.
inline std::string rainSurveyGoalText(const RainSurveyRun& run) {
 if(!run.active) return "";
 if(run.leadIn()) return "The Topology of Rain: the gutters are filling. He opens his notebook. Stand under the awning edge with the bowl.";
 std::string out="The Topology of Rain: drop "+std::to_string(std::min(run.drip+1,kRainDrips))+" of "+std::to_string(kRainDrips)+", caught "+std::to_string(run.catches)+".";
 const int sw=run.swelling();
 if(sw>=0) out+=" Water is swelling at "+rainSpoutName(sw)+"!";
 out+=" He calls "+rainSpoutName(run.called())+".";
 return out;
}
inline const char* rainCallLine(int drip) {
 static constexpr const char* lines[]={
  "\"Spout {s}. The curvature is unambiguous.\"",
  "\"{s}. Trust the model.\"",
  "\"Spout {s}, to within a tolerance I will not bore you with.\"",
  "\"{s}. I can feel the gradient.\"",
  "\"{s}! The last drop practically told me.\"",
 };
 return lines[((drip%5)+5)%5];
}
inline std::string rainCallText(const RainSurveyRun& run) {
 std::string line=rainCallLine(run.drip);
 const auto pos=line.find("{s}");
 if(pos!=std::string::npos) line.replace(pos,3,std::to_string(run.called()+1));
 return "The mathematician: "+line;
}
inline std::string rainFinishedText(const RainSurveyRun& run) {
 std::string out="Fifteen drops. You caught "+std::to_string(run.catches)+". His calls were right "+std::to_string(run.callsRight)+" times. ";
 out+=run.earnedOption()<0?"That is not much of a log. Go back to the counter, or wait for the next rain.":"Take the log to the counter.";
 return out;
}
// --- The brief and debrief at the counter. ---
enum class RainStage { Closed, Brief, Debrief };
enum class RainOutcome { Open, Started, Resolved, Closed };
struct RainModal {
 RainStage stage{RainStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1}; int attempts{};
 static constexpr int kMaxAttempts=3;
 bool canRetry() const { return attempts<kMaxAttempts; }
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=RainStage::Closed; }
 void begin(RainStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=RainStage::Closed; requireRelease(); }
 RainOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return RainOutcome::Closed;
  selection=((selection%2)+2)%2;
  if(back) { close(); deferredAt=clock; return RainOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+2)%2; return RainOutcome::Open; }
  if(!confirm) return RainOutcome::Open;
  if(stage==RainStage::Brief) {
   if(selection==0) { rainStartSurvey(log); close(); deferredAt=clock; return RainOutcome::Started; }
   close(); deferredAt=clock; return RainOutcome::Closed;
  }
  // Debrief: 0 shows him the log (only once it earned something),
  // 1 goes back out (clearing the old log, so the next run replaces it).
  if(selection==0) {
   const int earned=rainEarnedOption(log);
   if(earned<0 && (canRetry() || !rainLogged(log))) return RainOutcome::Open; // nothing to show yet while retries remain
   option=earned>=0?earned:2; return RainOutcome::Resolved;
  }
  if(!canRetry() && rainLogged(log)) { close(); deferredAt=clock; return RainOutcome::Closed; }
  rainStartSurvey(log); close(); deferredAt=clock; return RainOutcome::Started;
 }
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[The Topology of Rain] ";
  if(stage==RainStage::Debrief) {
   const int earned=rainEarnedOption(log);
   if(!rainLogged(log)) out+="His notebook is open at a blank page. The survey runs in the rain: stand at the awning edge in the Market and catch the drops in his bowl.\n";
   else {
    out+="Your log: "+std::to_string(rainCatches(log))+" of "+std::to_string(kRainDrips)+" drops caught";
    out+=rainFollowed(log)?", most of them where he called.":".";
    out+=earned==0?" The water went where the puddles said it would, not where he said."
     :earned==1?" You ran where he called. He has noticed."
     :earned==2?" Some of it fits him, some of it fits the puddles. It is not conclusive."
     :" That is not enough to show anyone.";
    out+="\n";
   }
   out+=std::string(selection==0?"> ":"  ")+"Show him the log"+(earned<0 && (canRetry() || !rainLogged(log))?" (catch more drops first)":earned<0?" (inconclusive — survey failed)":"")+"\n";
   if(!canRetry() && rainLogged(log)) out+=std::string(selection==1?"> ":"  ")+"Not now (all 3 surveys used)\n";
   else out+=std::string(selection==1?"> ":"  ")+(rainLogged(log)?"Survey the next rain instead ("+std::to_string(kMaxAttempts-attempts)+" left)":"Go and wait for rain")+"\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  out+="He hands you a sample bowl. 'When it rains, the awning drains through five spouts. I will call where each drop falls. You catch it. The model will be vindicated.'\n";
  out+="In the Market, stand at the awning edge when it rains. His call comes first. The water swells at the real spout just before it drops. The puddles under the spouts are older than his model.\n";
  out+=std::string(selection==0?"> ":"  ")+"Take the bowl\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};
inline bool validRainSurvey() {
 if(rainStepMask()!=3) return false;
 if((rainStepMask()&(kRainFormatBit|kRainFollowedBit|kRainCatchMask))!=0) return false;
 if((kRainDrips<<kRainCatchShift)>kRainCatchMask) return false;
 int total=0;
 for(int s=0;s<kRainSpoutCount;s++) {
  const auto& d=kRainSpouts[static_cast<std::size_t>(s)];
  if(d.weight<=0 || !rainNearSpoutLine(AreaId::Market,d.x,kRainSpoutZ)) return false;
  if(s>0 && d.x<=kRainSpouts[static_cast<std::size_t>(s-1)].x) return false;
  total+=d.weight;
 }
 if(total!=100) return false;
 const QuestRecord* rec=questRecord(kRainQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 QuestLog log;
 if(rainChainStep(log)!=0) return false;
 for(int legacy=1;legacy<128;legacy++) { log.marks[kRainQuest]=static_cast<std::uint8_t>(legacy); if(rainChainStep(log)!=0 || rainLogged(log) || rainEarnedOption(log)!=-1) return false; }
 rainStartSurvey(log); if(!rainSurveying(log) || rainLogged(log)) return false;
 for(int c=0;c<=kRainDrips;c++) for(int f=0;f<2;f++) {
  rainRecord(log,c,f!=0);
  if(!rainLogged(log) || rainCatches(log)!=c || rainFollowed(log)!=(f!=0)) return false;
 }
 return rainEarnedOptionFor(false,15,false)==-1 && rainEarnedOptionFor(true,15,true)==1 && rainEarnedOptionFor(true,9,false)==0
  && rainEarnedOptionFor(true,8,false)==2 && rainEarnedOptionFor(true,4,false)==2 && rainEarnedOptionFor(true,3,false)==-1;
}
} // namespace ramen

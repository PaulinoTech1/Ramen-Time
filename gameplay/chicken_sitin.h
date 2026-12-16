#pragma once
// The Great Chicken Sit-In (story quest 21), made playable.
// Protesters sit in a ring in front of the Market's counter, for the
// right to four ajitama on one bowl. The chicken sits in the middle,
// in protest of the protesters, and starts rolling its eggs out of
// the ring, one at a time, toward the restaurant: the Market counter
// along the north wall. The protesters cannot break the sit-in to save
// them. The party can: an egg is caught by running into it once it is
// past the ring and before it cracks against the counter.
//
// The ending follows from the sit-in, never from a menu pick:
//  - five or more of the eight eggs saved: "Order four ajitama"
//    (option 2). Four go in a bowl, the party walks in and orders
//    them, and the fight is on (Session::storyChoiceFight starts it).
//    The Counter-Lip Shoyu reward flows through storyChoose.
//  - two to four saved: "An ordinary explanation" (option 0).
//  - none or one: "An absurd escalation" (option 1): broken eggs at
//    the counter draw more chickens, and more protesters.
// The debrief also offers the sit-in again, so a bad run is never the
// last word. The sit-in and its debrief open only on Confirm at the
// ring: a pending branch never takes the stick from a walking player.
//
// The run is readable: the chicken turns and the egg wobbles at the
// ring edge for kSitInWobbleTicks before it rolls, and a chalk line on
// the ground marks the lane. Eggs speed up; the last two roll at once,
// down opposite lanes, so a lone player can save every egg only with
// a very good read, and a party can split the ring.
//
// Theme strand (docs/narrative/ramen_society.md): the four-ajitama
// rule and the Ramenomy. The signs say it in the languages of the
// people who live around the Market. Fiction; it asserts no real fact.
//
// Chain state lives in QuestLog.marks[21] (persisted in RTQUEST): the
// branch stage advanceParam (3) masks the step (0 not sat, 2 sat), the
// result stage advanceParam (12) masks the earned option, and bits
// 4..7 hold how many eggs were saved (0..8). The sit-in itself is
// transient Session state, never saved: a game closed mid-sit-in
// offers it again.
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
inline constexpr int kSitInQuest=21;
inline constexpr float kSitInX=-0.5f, kSitInZ=-5.6f;  // the chicken, in front of the Market's counter (the north wall)
inline constexpr float kSitInRingRadius=0.9f;         // the protesters sit here; eggs start here
inline constexpr float kSitInCatchFrom=1.4f;          // an egg is catchable once this far out
inline constexpr float kSitInStepZ=-8.3f;             // the counter's step: an egg that gets here cracks (walkers reach -8.38)
inline constexpr float kSitInCatchReach2=0.36f;       // 0.6 units, a player running into it
inline constexpr float kSitInPressReach2=3.61f;       // 1.9 units: Confirm at the ring
inline constexpr int kSitInEggs=8;
inline constexpr int kSitInSaveGoal=5;
inline constexpr int kSitInWobbleTicks=45;            // 0.75 s: the chicken turns, the egg wobbles
inline constexpr int kSitInLanes=6;
inline constexpr std::array<float,kSitInLanes> kSitInLaneX{{-2.6f,-1.7f,-0.8f,0.2f,1.2f,2.2f}};
inline constexpr int kSitInSavedShift=4;
inline constexpr int kSitInSavedMask=0xF0;
struct SitInEggDef { int start; int lane; float speed; };
// The schedule (ticks from the start). Speeds in units per tick: a
// walk is 0.06, so the first egg gives a lone player about two and a
// half seconds from its wobble to the counter, and the last ones
// about one and a half.
inline constexpr std::array<SitInEggDef,kSitInEggs> kSitInSchedule{{
 {60,3,0.028f},{210,0,0.030f},{350,5,0.032f},{480,1,0.034f},
 {600,4,0.036f},{710,2,0.038f},{840,0,0.036f},{840,5,0.036f},
}};
inline int sitInMask(bool result) {
 const QuestRecord* rec=questRecord(kSitInQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,result?rec->dialogueHooks.resultStage:rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int sitInMaskShift(int mask) { int shift=0; while(mask!=0 && (mask&1)==0) { mask>>=1; ++shift; } return shift; }
inline bool sitInSat(const QuestLog& log) { return (static_cast<int>(log.marks[kSitInQuest]) & sitInMask(false))==2; }
inline int sitInEarnedOption(const QuestLog& log) { const int mask=sitInMask(true); return std::min((static_cast<int>(log.marks[kSitInQuest]) & mask)>>sitInMaskShift(mask),2); }
inline int sitInSaved(const QuestLog& log) { return std::min((static_cast<int>(log.marks[kSitInQuest]) & kSitInSavedMask)>>kSitInSavedShift,kSitInEggs); }
// The option the eggs earn, in the record's option order:
// 0 "An ordinary explanation", 1 "An absurd escalation", 2 "Order four ajitama".
inline int sitInOptionFor(int saved) { return saved>=kSitInSaveGoal?2:saved>=2?0:1; }
inline void sitInRecord(QuestLog& log,int saved) {
 saved=std::clamp(saved,0,kSitInEggs);
 const int mask=sitInMask(true);
 log.marks[kSitInQuest]=static_cast<std::uint8_t>((2 & sitInMask(false)) | ((sitInOptionFor(saved)<<sitInMaskShift(mask)) & mask) | ((saved<<kSitInSavedShift) & kSitInSavedMask));
}
inline bool sitInNearRing(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return false;
 const float dx=x-kSitInX,dz=z-kSitInZ;
 return dx*dx+dz*dz<=kSitInPressReach2;
}
enum class SitInEggState { Waiting, Wobble, Rolling, Caught, Cracked };
struct SitInEgg {
 SitInEggState state{SitInEggState::Waiting};
 float dirX{},dirZ{-1.f},length{},dist{};
 float x() const { return kSitInX+dirX*dist; }
 float z() const { return kSitInZ+dirZ*dist; }
};
enum class SitInEvent { None, Wobble, Caught, Cracked, Finished };
// The sit-in (transient, never saved). mirror flips every lane left
// for right, so a second sit-in is not the first one memorized.
struct SitIn {
 bool active{}; int ticks{}; bool mirror{};
 std::array<SitInEgg,kSitInEggs> eggs{};
 int lastEgg{-1}; int lastCatcher{-1};
 void start(bool mirrored) {
  *this=SitIn{}; active=true; mirror=mirrored;
  for(int e=0;e<kSitInEggs;e++) {
   const auto& d=kSitInSchedule[static_cast<std::size_t>(e)];
   const int lane=mirror?kSitInLanes-1-d.lane:d.lane;
   const float ex=kSitInLaneX[static_cast<std::size_t>(lane)]-kSitInX, ez=kSitInStepZ-kSitInZ;
   const float len=std::sqrt(ex*ex+ez*ez);
   auto& egg=eggs[static_cast<std::size_t>(e)];
   egg.dirX=ex/len; egg.dirZ=ez/len; egg.length=len; egg.dist=kSitInRingRadius;
  }
 }
 void abandon() { *this=SitIn{}; }
 int saved() const { int n=0; for(const auto& e:eggs) if(e.state==SitInEggState::Caught) ++n; return n; }
 int cracked() const { int n=0; for(const auto& e:eggs) if(e.state==SitInEggState::Cracked) ++n; return n; }
 int toCome() const { return kSitInEggs-saved()-cracked(); }
 bool finished() const { return toCome()==0; }
 // One exploration tick. walkers and humans are the human slots this
 // tick. Returns the most notable event of the tick (Finished first).
 SitInEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return SitInEvent::None;
  SitInEvent ev=SitInEvent::None;
  ++ticks;
  for(int e=0;e<kSitInEggs;e++) {
   auto& egg=eggs[static_cast<std::size_t>(e)];
   const auto& d=kSitInSchedule[static_cast<std::size_t>(e)];
   if(egg.state==SitInEggState::Waiting && ticks>=d.start) { egg.state=SitInEggState::Wobble; if(ev==SitInEvent::None) ev=SitInEvent::Wobble; }
   if(egg.state==SitInEggState::Wobble && ticks>=d.start+kSitInWobbleTicks) egg.state=SitInEggState::Rolling;
   if(egg.state!=SitInEggState::Rolling) continue;
   egg.dist=std::min(egg.dist+d.speed,egg.length);
   if(egg.dist>=kSitInCatchFrom) {
    for(unsigned i=0;i<12;i++) {
     if((humans&(1u<<i))==0) continue;
     const float dx=walkers[i].x-egg.x(),dz=walkers[i].z-egg.z();
     if(dx*dx+dz*dz<=kSitInCatchReach2) { egg.state=SitInEggState::Caught; lastEgg=e; lastCatcher=static_cast<int>(i); ev=SitInEvent::Caught; break; }
    }
   }
   if(egg.state==SitInEggState::Rolling && egg.dist>=egg.length) { egg.state=SitInEggState::Cracked; lastEgg=e; if(ev!=SitInEvent::Caught) ev=SitInEvent::Cracked; }
  }
  if(finished()) ev=SitInEvent::Finished;
  return ev;
 }
};
inline std::string sitInGoalText(const SitIn& s) {
 std::string out="The Great Chicken Sit-In: "+std::to_string(s.saved())+" saved, "+std::to_string(s.cracked())+" cracked, "+std::to_string(s.toCome())+" to come. ";
 bool wobbling=false;
 for(const auto& e:s.eggs) if(e.state==SitInEggState::Wobble) wobbling=true;
 out+=wobbling?"The chicken is turning: watch the chalk line.":"Run into an egg past the protesters, before it reaches the counter.";
 return out;
}
inline const char* sitInOutcomeLine(int saved) {
 if(saved>=kSitInSaveGoal) return "You come back with your hat full of eggs. Four for a bowl. The rest go back to the chicken, who sits on them and says nothing. The protesters look at the restaurant door. Then at you.";
 if(saved>=2) return "Some eggs made it. Some are on the counter's step. A protester with a clipboard explains the rule, calmly, to anyone who asks. Nobody asks twice.";
 return "Egg on the step, egg on the counter, egg on a parked scooter. Other chickens are coming to see. So are other protesters.";
}
inline const char* sitInCaughtLine(int saved) {
 static constexpr std::array<const char*,4> lines{{
  "Caught. The protesters cheer in five languages and do not stand up.",
  "Caught. The chicken watches you put it in your hat. Nobody knows whose side it is on now.",
  "Caught. A sign goes up: FOUR IS A HUMAN RIGHT. Someone has crossed out FOUR and written FIVE.",
  "Caught. The restaurant owner is watching through the window, very still.",
 }};
 return lines[static_cast<std::size_t>(std::max(0,saved)%4)];
}
inline const char* sitInCrackedLine(int cracked) {
 static constexpr std::array<const char*,3> lines{{
  "Cracked on the counter's step. A pigeon is interested.",
  "Cracked. The chicken looks at the counter, then at the protesters, as if this is their fault.",
  "Cracked. Somebody counts it on a napkin. The Ramenomy is down one egg.",
 }};
 return lines[static_cast<std::size_t>(std::max(0,cracked)%3)];
}
// What stands in the Market for this quest, for the world view. The
// ring and the chicken appear with the beats and stay until the
// branch is chosen; the ending leaves its own trace.
struct SitInScene { bool protesters{}; int chickens{}; bool extraCrowd{}; };
inline SitInScene sitInScene(const QuestLog& log,int marketVisits,bool running) {
 SitInScene s;
 const auto q=static_cast<std::size_t>(kSitInQuest);
 if(running) { s.protesters=true; s.chickens=1; return s; }
 if(log.stages[q]==2 && log.choices[q]==0) {
  s.protesters=marketVisits>=4;
  s.chickens=marketVisits>=5?1:0;
  return s;
 }
 if(log.stages[q]==3) {
  if(log.choices[q]==1) s.chickens=1;                                     // everyone went home; the chicken stays
  else if(log.choices[q]==2) { s.protesters=true; s.chickens=4; s.extraCrowd=true; } // more of everyone
 }
 return s;
}
enum class SitInStage { Closed, Brief, Debrief };
enum class SitInOutcome { Open, SitRequested, Resolved, Closed };
struct SitInModal {
 SitInStage stage{SitInStage::Closed};
 int selection{}; int option{-1};
 bool startSitIn{false};
 int attempts{};          // sit-ins started this session; odd attempts run mirrored
 static constexpr int kMaxAttempts=3;
 bool canRetry() const { return attempts<kMaxAttempts; }
 bool lastWalkedOff{false}; // the last sit-in was abandoned (the brief says so)
 std::array<bool,12> confirmHeld{}, navHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 bool open() const { return stage!=SitInStage::Closed; }
 void begin(SitInStage s) { stage=s; selection=0; option=-1; startSitIn=false; requireRelease(); }
 void close() { stage=SitInStage::Closed; requireRelease(); }
 int optionCount() const { return stage==SitInStage::Debrief?(canRetry()?3:2):2; }
 SitInOutcome step(const std::array<Input,12>& in,unsigned presence,const QuestLog& log,int hostSlot=-1) {
  bool confirm=false,back=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; continue; } // joiner rule
   if(in[i].dodge && (hostSlot<0 || static_cast<int>(i)==hostSlot)) back=true; // Dodge is a one-shot
   const bool down=in[i].interact || in[i].fire;
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage!=SitInStage::Brief && stage!=SitInStage::Debrief) { close(); return SitInOutcome::Closed; }
  if(stage==SitInStage::Debrief && !sitInSat(log)) stage=SitInStage::Brief; // a debrief with nothing to tell is the brief
  const int count=optionCount();
  selection=((selection%count)+count)%count;
  if(back) { close(); return SitInOutcome::Closed; } // backing out wins over a same-tick Confirm
  if(nav!=0) { selection=(selection+nav+count)%count; return SitInOutcome::Open; }
  if(!confirm) return SitInOutcome::Open;
  if(stage==SitInStage::Brief) {
   if(selection==0) { close(); startSitIn=true; return SitInOutcome::SitRequested; }
   close(); return SitInOutcome::Closed;
  }
  if(selection==0) { option=sitInEarnedOption(log); return SitInOutcome::Resolved; }
  if(canRetry() && selection==1) { close(); startSitIn=true; return SitInOutcome::SitRequested; }
  close(); return SitInOutcome::Closed;
 }
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[The Great Chicken Sit-In] ";
  if(stage==SitInStage::Debrief && sitInSat(log)) {
   const int saved=sitInSaved(log);
   out+="You saved "+std::to_string(saved)+" of "+std::to_string(kSitInEggs)+" eggs. "+sitInOutcomeLine(saved)+"\n";
   const int earned=sitInEarnedOption(log);
   out+=std::string(selection==0?"> ":"  ")+(earned==2?"Walk in and order four ajitama (starts a fight)":"Tell the protesters how it went")+"\n";
   if(canRetry()) {
    out+=std::string(selection==1?"> ":"  ")+"Sit in again ("+std::to_string(kMaxAttempts-attempts)+" left)\n";
    out+=std::string(selection==2?"> ":"  ")+"Not now\n";
   } else {
    out+=std::string(selection==1?"> ":"  ")+"Not now (all 3 sit-ins used)\n";
   }
   if(earned==2) out+="The choice is final. The bowl comes with a fight, and the Counter-Lip Shoyu wiped off that counter comes with you.\n";
   else out+=std::string("Telling them is final. Sit in again and save ")+std::to_string(kSitInSaveGoal)+" eggs to order four.\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[0])+" "+beats[1]+"\n";
  if(lastWalkedOff) out+="Last time you left the ring early. The eggs kept rolling.\n";
  out+="The signs say it in English, Vietnamese, Portuguese, Spanish and Twi. Then the chicken starts rolling its eggs out of the ring, one at a time, toward the restaurant. The protesters will not break the sit-in to save them.\n";
  out+="You can. Run into an egg once it is past the protesters, before it cracks against the counter. The chicken turns and the egg wobbles before it rolls, and the chalk shows its lane. Eight eggs; save "+std::to_string(kSitInSaveGoal)+" and you have a bowl's worth.\n";
  out+=std::string(selection==0?"> ":"  ")+"Sit in with them\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};
inline bool validChickenSitIn() {
 const int step=sitInMask(false),result=sitInMask(true);
 if(step!=3 || result!=12 || (step&result)!=0 || ((step|result)&kSitInSavedMask)!=0) return false;
 const QuestRecord* rec=questRecord(kSitInQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3 || rec->trigger!=QuestTrigger::Market) return false;
 if(sitInOptionFor(8)!=2 || sitInOptionFor(5)!=2 || sitInOptionFor(4)!=0 || sitInOptionFor(2)!=0 || sitInOptionFor(1)!=1 || sitInOptionFor(0)!=1) return false;
 for(int saved=0;saved<=kSitInEggs;saved++) {
  QuestLog log; sitInRecord(log,saved);
  if(!sitInSat(log) || sitInSaved(log)!=saved || sitInEarnedOption(log)!=sitInOptionFor(saved)) return false;
 }
 for(std::size_t e=0;e<kSitInSchedule.size();e++) {
  const auto& d=kSitInSchedule[e];
  if(d.lane<0 || d.lane>=kSitInLanes || d.speed<=0.f || d.speed>=kWalkSpeedPerTick) return false; // an egg is always slower than a walk
  if(e>0 && d.start<kSitInSchedule[e-1].start) return false;
 }
 for(float lx:kSitInLaneX) if(std::abs(lx)>kWalkBoundX-0.5f) return false;
 return kSitInStepZ>-8.38f && kSitInCatchFrom>kSitInRingRadius;
}
} // namespace ramen

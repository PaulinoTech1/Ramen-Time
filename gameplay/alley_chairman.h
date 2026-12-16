#pragma once
// The Alleyway Chairman (story quest 12), made playable.
// A cat sits by the Market's side door, watching it. The regulars call
// it the Chairman. In this alley, standing is counted in saucers of
// broth, and the Chairman has never taken one from a stranger. The
// regulars at their crate hand the party a saucer and the rules:
//  - when the Chairman looks at you, nobody moves. Its ears twitch
//    first (kChairmanTwitchTicks), and sometimes it twitches and does
//    not turn;
//  - reach it and press Confirm to set the saucer down, then hold
//    still while it decides (kChairmanSitTicks);
//  - three flinches and it leaves. A flinch while it is looking sends
//    it to another spot in the alley, and the saucer back to the hand.
//
// The ending follows from the approach, never from a menu pick:
//  - it took the saucer: "The Chairman accepts" (option 0);
//  - three flinches, or it got bored first: "The Chairman declines"
//    (option 1).
// The debrief at the crate also offers "The Chairman is just a cat"
// (option 2) as a choice anyone can make, and the approach again, so
// a bad run is never the last word. Every ending pays the same
// achievement; what differs is what the alley remembers.
//
// Only human players count: an AI companion never flinches for the
// party. A coasting scooter is moving. The approach opens only on
// Confirm at the crate, so a pending branch never takes the stick.
//
// Theme strand (docs/narrative/ramen_society.md): ramen as luck, and
// an economy counted in bowls. Fiction; it asserts no real fact.
//
// Chain state lives in QuestLog.marks[12] (persisted in RTQUEST): the
// branch stage advanceParam (3) masks the step (0 not tried, 2 tried),
// the result stage advanceParam (12) masks the earned option, bits 4..5
// hold the flinches (0..3) and bit 6 marks a run the cat got bored of.
// The approach itself is transient Session state, never saved.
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
inline constexpr int kChairmanQuest=12;
inline constexpr float kChairmanCrateX=-6.2f, kChairmanCrateZ=6.2f; // the regulars' crate, against the west wall clear of Geno and the front door
inline constexpr int kChairmanSpots=3;
struct ChairmanSpotDef { float x,z; const char* name; };
// The spots run up the east wall, 6 to 7 units apart, so a flinch
// costs real ground: the cat hops to the next one and the walk starts
// over from wherever you froze. Each stays outside every Market talk
// radius (Silas at (5,0), Vera's walk-up at (6,-3)) and the planter.
inline constexpr std::array<ChairmanSpotDef,kChairmanSpots> kChairmanSpotDefs{{
 {5.4f,8.2f,"the side door"},
 {6.6f,1.8f,"the dumpster lid"},
 {6.5f,-5.4f,"the fire escape step"},
}};
inline constexpr float kChairmanPressReach2=2.25f;   // 1.5 units: Confirm at the crate
inline constexpr float kChairmanSaucerReach2=0.81f;  // 0.9 units: close enough to set the saucer down
inline constexpr float kChairmanMoveEpsilon=0.004f;  // per tick; a walk is 0.06, so a nudged stick still counts
inline constexpr int kChairmanTwitchTicks=30;        // 0.5 s of ears before it turns
inline constexpr int kChairmanGraceTicks=4;          // the first frames of a look forgive a stopping stride
inline constexpr int kChairmanSitTicks=150;          // 2.5 s of holding still beside the saucer
inline constexpr int kChairmanFlinchLimit=3;
inline constexpr int kChairmanBoredTicks=3600;       // a minute, and it gets bored first
inline constexpr int kChairmanFlinchShift=4;
inline constexpr int kChairmanFlinchMask=0x30;
inline constexpr int kChairmanBoredBit=0x40;
inline int chairmanMask(bool result) {
 const QuestRecord* rec=questRecord(kChairmanQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,result?rec->dialogueHooks.resultStage:rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int chairmanMaskShift(int mask) { int shift=0; while(mask!=0 && (mask&1)==0) { mask>>=1; ++shift; } return shift; }
inline bool chairmanTried(const QuestLog& log) { return (static_cast<int>(log.marks[kChairmanQuest]) & chairmanMask(false))==2; }
inline int chairmanEarnedOption(const QuestLog& log) { const int mask=chairmanMask(true); return std::min((static_cast<int>(log.marks[kChairmanQuest]) & mask)>>chairmanMaskShift(mask),1); }
inline int chairmanFlinches(const QuestLog& log) { return (static_cast<int>(log.marks[kChairmanQuest]) & kChairmanFlinchMask)>>kChairmanFlinchShift; }
inline bool chairmanBored(const QuestLog& log) { return (static_cast<int>(log.marks[kChairmanQuest]) & kChairmanBoredBit)!=0; }
inline void chairmanRecord(QuestLog& log,bool accepted,int flinches,bool bored) {
 flinches=std::clamp(flinches,0,kChairmanFlinchLimit);
 const int mask=chairmanMask(true);
 log.marks[kChairmanQuest]=static_cast<std::uint8_t>((2 & chairmanMask(false)) | (((accepted?0:1)<<chairmanMaskShift(mask)) & mask)
  | ((flinches<<kChairmanFlinchShift) & kChairmanFlinchMask) | (bored && !accepted?kChairmanBoredBit:0));
}
inline bool chairmanNearCrate(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return false;
 const float dx=x-kChairmanCrateX,dz=z-kChairmanCrateZ;
 return dx*dx+dz*dz<=kChairmanPressReach2;
}
enum class ChairmanPhase { Away, Twitch, Look, Sit };
enum class ChairmanEvent { None, Twitch, Look, Flinch, SaucerDown, Accepted, Left, Bored };
// The approach (transient, never saved). The timings come from a small
// generator seeded by the attempt, so no two approaches share a rhythm
// and a test can replay one exactly.
struct ChairmanRun {
 bool active{}; int ticks{};
 ChairmanPhase phase{ChairmanPhase::Away};
 int phaseTicks{}, phaseLen{}, cycle{};
 bool fakeTwitch{};
 int spot{}; int flinches{}; bool saucerDown{};
 bool accepted{}, bored{};
 int lastFlincher{-1};
 std::uint32_t rng{1};
 std::array<WorldWalker,12> last{};
 unsigned seen{};
 std::uint32_t next() { rng=rng*1664525u+1013904223u; return rng>>8; }
 // Red light, green light: whoever it caught starts the walk over. The
 // cat takes the spot farthest from the flincher (never the one it is on).
 int farthestSpotFrom(const WorldWalker& w) const {
  int best=spot; float bestD=-1.f;
  for(int k=0;k<kChairmanSpots;k++) {
   if(k==spot) continue;
   const float dx=kChairmanSpotDefs[static_cast<std::size_t>(k)].x-w.x,dz=kChairmanSpotDefs[static_cast<std::size_t>(k)].z-w.z,d=dx*dx+dz*dz;
   if(d>bestD) { bestD=d; best=k; }
  }
  return best;
 }
 void start(int attempt,const std::array<WorldWalker,12>& walkers) {
  *this=ChairmanRun{}; active=true;
  rng=static_cast<std::uint32_t>(attempt)*2654435761u+12345u;
  phase=ChairmanPhase::Away; phaseLen=120; // the first window is the longest, but not long enough to cross the yard in one go
  last=walkers; seen=4095u;
 }
 void abandon() { *this=ChairmanRun{}; }
 float x() const { return kChairmanSpotDefs[static_cast<std::size_t>(spot)].x; }
 float z() const { return kChairmanSpotDefs[static_cast<std::size_t>(spot)].z; }
 bool finished() const { return accepted || bored || flinches>=kChairmanFlinchLimit; }
 bool watching() const { return phase==ChairmanPhase::Look || phase==ChairmanPhase::Sit; }
 void toAway() { phase=ChairmanPhase::Away; phaseTicks=0; phaseLen=60+static_cast<int>(next()%91u); ++cycle; }
 // One exploration tick. walkers and humans are this tick's positions
 // and human slots; confirmEdges marks the humans who pressed Confirm.
 ChairmanEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans,unsigned confirmEdges) {
  if(!active || finished()) return ChairmanEvent::None;
  ++ticks; ++phaseTicks;
  int mover=-1;
  for(unsigned i=0;i<12;i++) {
   const bool human=(humans&(1u<<i))!=0;
   if(human && (seen&(1u<<i))!=0) {
    const float dx=walkers[i].x-last[i].x,dz=walkers[i].z-last[i].z;
    if(dx*dx+dz*dz>kChairmanMoveEpsilon*kChairmanMoveEpsilon && mover<0) mover=static_cast<int>(i);
   }
   last[i]=walkers[i];
  }
  seen=humans; // a joiner's first position is never a flinch
  // The saucer: Confirm beside the cat, any time but while it already sits.
  if(phase!=ChairmanPhase::Sit) for(unsigned i=0;i<12;i++) {
   if((humans&confirmEdges&(1u<<i))==0) continue;
   const float dx=walkers[i].x-x(),dz=walkers[i].z-z();
   if(dx*dx+dz*dz<=kChairmanSaucerReach2) { saucerDown=true; phase=ChairmanPhase::Sit; phaseTicks=0; phaseLen=kChairmanSitTicks; return ChairmanEvent::SaucerDown; }
  }
  if(watching() && phaseTicks>kChairmanGraceTicks && mover>=0) {
   ++flinches; lastFlincher=mover;
   if(flinches>=kChairmanFlinchLimit) { active=false; return ChairmanEvent::Left; }
   if(phase==ChairmanPhase::Look) { spot=farthestSpotFrom(walkers[static_cast<std::size_t>(mover)]); saucerDown=false; } // it hops as far from you as the alley allows; the saucer comes back to the hand
   toAway();
   return ChairmanEvent::Flinch;
  }
  if(ticks>=kChairmanBoredTicks) { bored=true; active=false; return ChairmanEvent::Bored; }
  if(phaseTicks<phaseLen) return ChairmanEvent::None;
  switch(phase) {
   case ChairmanPhase::Away:
    fakeTwitch=cycle>=2 && next()%3u==0u;
    phase=ChairmanPhase::Twitch; phaseTicks=0; phaseLen=kChairmanTwitchTicks;
    return ChairmanEvent::Twitch;
   case ChairmanPhase::Twitch:
    if(fakeTwitch) { toAway(); return ChairmanEvent::None; }
    phase=ChairmanPhase::Look; phaseTicks=0; phaseLen=60+static_cast<int>(next()%61u);
    return ChairmanEvent::Look;
   case ChairmanPhase::Look: toAway(); return ChairmanEvent::None;
   case ChairmanPhase::Sit: accepted=true; active=false; return ChairmanEvent::Accepted;
  }
  return ChairmanEvent::None;
 }
};
inline std::string chairmanGoalText(const ChairmanRun& r) {
 std::string out="The Alleyway Chairman, at "+std::string(kChairmanSpotDefs[static_cast<std::size_t>(r.spot)].name)+": ";
 switch(r.phase) {
  case ChairmanPhase::Away: out+=r.saucerDown?"it is watching the door. Get back beside the saucer.":"it is watching the door. Move."; break;
  case ChairmanPhase::Twitch: out+="its ears twitch. Stop."; break;
  case ChairmanPhase::Look: out+="it is looking at you. Nobody moves."; break;
  case ChairmanPhase::Sit: out+="the saucer is down. Hold still while it decides."; break;
 }
 out+=" Flinches: "+std::to_string(r.flinches)+" of "+std::to_string(kChairmanFlinchLimit)+".";
 return out;
}
inline std::string chairmanFlinchLine(const ChairmanRun& r) {
 static constexpr std::array<const char*,2> lines{{
  "It saw that. The Chairman is now on %s, facing the door again. Flinches: %d of 3.",
  "It saw that, and it is not impressed. The Chairman settles on %s. Flinches: %d of 3.",
 }};
 std::string out=lines[static_cast<std::size_t>(std::max(0,r.flinches-1)%2)];
 const auto at=out.find("%s"); out.replace(at,2,kChairmanSpotDefs[static_cast<std::size_t>(r.spot)].name);
 const auto n=out.find("%d"); out.replace(n,2,std::to_string(r.flinches));
 return out;
}
inline const char* chairmanSitFlinchLine() { return "Somebody moved. The Chairman looks away from the saucer and back at the door. It has not left. Press Confirm beside it to try again."; }
inline const char* chairmanOutcomeLine(const QuestLog& log) {
 if(chairmanEarnedOption(log)==0) {
  if(chairmanFlinches(log)==0) return "The Chairman sniffs the saucer, drinks, and looks at you for a long time. Then it closes its eyes. The regulars stop talking. One of them writes your name inside a matchbook.";
  return "The Chairman drinks the saucer dry and does not look at you at all, which the regulars say is better. One of them claps once, quietly.";
 }
 if(chairmanBored(log)) return "The Chairman got bored before you got close. It walks off down the alley with its tail up. The regulars say that is not a no. It is not a yes either.";
 return "The Chairman goes over the fence the way water goes downhill. The saucer stays. A regular picks it up, drinks it, and says, 'It happens.'";
}
// What stands in the Market for this quest, for the world view.
struct ChairmanScene { bool cat{}; int spot{}; bool saucer{}; bool regulars{}; bool regularsSaucers{}; };
inline ChairmanScene chairmanScene(const QuestLog& log,int marketVisits,const ChairmanRun& run) {
 ChairmanScene s;
 const auto q=static_cast<std::size_t>(kChairmanQuest);
 if(run.active) { s.cat=true; s.spot=run.spot; s.saucer=run.saucerDown; s.regulars=true; return s; }
 if(log.stages[q]==2 && log.choices[q]==0) {
  s.cat=marketVisits>=1;
  s.saucer=marketVisits>=2;          // beat 2: a tribute it has not acknowledged
  s.regulars=marketVisits>=1;
  s.regularsSaucers=marketVisits>=3; // the approach is on offer
  return s;
 }
 if(log.stages[q]==3) {
  s.regulars=true;
  if(log.choices[q]==1) { s.cat=true; s.saucer=true; }          // accepted: it keeps the side door, saucer and all
  else if(log.choices[q]==2) { s.saucer=true; }                 // declined: an empty saucer by the door
  else if(log.choices[q]==3) { s.cat=true; }                    // just a cat
 }
 return s;
}
enum class ChairmanStage { Closed, Brief, Debrief };
enum class ChairmanOutcome { Open, ApproachRequested, Resolved, Closed };
struct ChairmanModal {
 ChairmanStage stage{ChairmanStage::Closed};
 int selection{}; int option{-1};
 bool startApproach{false};
 int attempts{};
 static constexpr int kMaxAttempts=3;
 bool canRetry() const { return attempts<kMaxAttempts; }
 bool lastWalkedOff{false};
 std::array<bool,12> confirmHeld{}, navHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 bool open() const { return stage!=ChairmanStage::Closed; }
 void begin(ChairmanStage s) { stage=s; selection=0; option=-1; startApproach=false; requireRelease(); }
 void close() { stage=ChairmanStage::Closed; requireRelease(); }
 int optionCount() const { return stage==ChairmanStage::Debrief?(canRetry()?4:3):2; }
 ChairmanOutcome step(const std::array<Input,12>& in,unsigned presence,const QuestLog& log,int hostSlot=-1) {
  bool confirm=false,back=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; continue; } // joiner rule
   if(in[i].dodge && (hostSlot<0 || static_cast<int>(i)==hostSlot)) back=true;
   const bool down=in[i].interact || in[i].fire;
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage!=ChairmanStage::Brief && stage!=ChairmanStage::Debrief) { close(); return ChairmanOutcome::Closed; }
  if(stage==ChairmanStage::Debrief && !chairmanTried(log)) stage=ChairmanStage::Brief; // nothing to tell yet
  const int count=optionCount();
  selection=((selection%count)+count)%count;
  if(back) { close(); return ChairmanOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+count)%count; return ChairmanOutcome::Open; }
  if(!confirm) return ChairmanOutcome::Open;
  if(stage==ChairmanStage::Brief) {
   if(selection==0) { close(); startApproach=true; return ChairmanOutcome::ApproachRequested; }
   close(); return ChairmanOutcome::Closed;
  }
  if(selection==0) { option=chairmanEarnedOption(log); return ChairmanOutcome::Resolved; }
  if(selection==1) { option=2; return ChairmanOutcome::Resolved; }
  if(canRetry() && selection==2) { close(); startApproach=true; return ChairmanOutcome::ApproachRequested; }
  close(); return ChairmanOutcome::Closed;
 }
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[The Alleyway Chairman] ";
  if(stage==ChairmanStage::Debrief && chairmanTried(log)) {
   out+=std::string(chairmanOutcomeLine(log))+"\n";
   const bool accepted=chairmanEarnedOption(log)==0;
   out+=std::string(selection==0?"> ":"  ")+(accepted?"Sit with the Chairman":"Leave the alley to the Chairman")+"\n";
   out+=std::string(selection==1?"> ":"  ")+"Say it out loud: it is just a cat\n";
   if(canRetry()) {
    out+=std::string(selection==2?"> ":"  ")+"Try the saucer again ("+std::to_string(kMaxAttempts-attempts)+" left)\n";
    out+=std::string(selection==3?"> ":"  ")+"Not now\n";
   } else {
    out+=std::string(selection==2?"> ":"  ")+"Not now (all 3 approaches used)\n";
   }
   out+="The choice is final.\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[0])+" "+beats[1]+"\n";
  if(lastWalkedOff) out+="Last time you left the Market halfway. The Chairman noticed.\n";
  out+="The regulars hand you a saucer of broth. In this alley, standing is counted in saucers, and the Chairman has never taken one from a stranger. A cat that drinks your broth, they say, means your next bowl comes out right.\n";
  out+="Their rules: when the Chairman looks at you, nobody moves. Its ears twitch first, and sometimes it twitches and does not turn. Reach it and press Confirm to set the saucer down, then hold still while it decides. Three flinches and it leaves. A scooter coasts, so walk.\n";
  out+=std::string(selection==0?"> ":"  ")+"Take the saucer\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};
inline bool validAlleyChairman() {
 if(chairmanMask(false)!=3 || chairmanMask(true)!=12) return false;
 if((chairmanMask(false)|chairmanMask(true))&(kChairmanFlinchMask|kChairmanBoredBit)) return false;
 const QuestRecord* rec=questRecord(kChairmanQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3 || rec->trigger!=QuestTrigger::Market) return false;
 for(int f=0;f<=kChairmanFlinchLimit;f++) for(int a=0;a<2;a++) for(int b=0;b<2;b++) {
  QuestLog log; chairmanRecord(log,a!=0,f,b!=0);
  if(!chairmanTried(log) || chairmanEarnedOption(log)!=(a!=0?0:1) || chairmanFlinches(log)!=f || chairmanBored(log)!=(b!=0 && a==0)) return false;
 }
 for(const auto& s:kChairmanSpotDefs) {
  if(std::abs(s.x)>kWalkBoundX || std::abs(s.z)>kWalkBoundZ) return false;
  const float cx=s.x-kChairmanCrateX,cz=s.z-kChairmanCrateZ;
  if(cx*cx+cz*cz<36.f) return false; // a real walk from the crate
 }
 return kChairmanSitTicks>kChairmanGraceTicks && kChairmanTwitchTicks>kChairmanGraceTicks;
}
} // namespace ramen

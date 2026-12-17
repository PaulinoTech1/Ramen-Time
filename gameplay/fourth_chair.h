#pragma once
// The Fourth Chair (story quest 19), made playable: keeping the table.
//
// Four friends have met at the Market for years. Today there are three:
// Ines, Bo and Pell, at a four-top by the counter's west end, with a
// fourth bowl steaming in front of an empty chair. June, the fourth, had
// a falling-out with them a while ago. Nobody says so.
//
// Sit in the empty chair and the meal begins. The friends eat for two
// minutes, and the table needs two things from you at once:
//  - The teapot. It runs dry. Take it from their table, fill it at the
//    hot water urn at the counter's east end, and stop at their table to
//    pour. Leave it dry too long and the talk dies, and one of them
//    remembers somewhere they have to be.
//  - June. Some time in the first minute she comes in by the front door
//    and stands there. If nobody goes to her she goes back out. Walk to
//    her and she follows you, slowly; three times on the way she stops
//    where she can see them, and you wait with her until she is ready.
//    Leave her standing too long and she goes.
//
// The ending follows from the meal, never from a menu pick:
//  - June sits in the fourth chair: "Reconciliation" (option 0).
//  - two of them leave: "A separation" (option 1).
//  - the meal ends with all three still there, the tea never let go, and
//    no June: Ines and Bo finally say it, "A romantic revelation"
//    (option 2).
//  - anything else (one of them left, no June): nothing to tell the cook
//    yet; sit with them again. After three sittings the chair just stays
//    empty: "Ambiguous" (option 3).
//
// Chain state lives in QuestLog.marks[19] (persisted in RTQUEST): bit 7
// marks the format, the branch stage advanceParam (3) masks the step
// (1 = sitting with them, 2 = logged), and bits 2..3 hold the earned
// ending plus one (0 = nothing earned). A byte without bit 7 reads as a
// fresh quest. The result stage carries 0. The meal itself is transient.
//
// Tone: a quiet place. Nobody here has died; a friendship went wrong and
// might go right. The friends are made up.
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
inline constexpr int kChairQuest=19;
inline constexpr int kChairFormatBit=0x80;
inline constexpr int kChairEndShift=2, kChairEndMask=0x0C;
// Their four-top, by the counter's west end: clear of the counter
// (|x| < 2.95 at z < -8.38), the Loom sign (-4.8, -8.3), the chicken
// sit-in's ring (-0.5, -5.6), the crazy regular (-1, -3.5), the Listening
// bench (-4.2, -5.8) and the heat lamp at the pass (0, -7.75).
inline constexpr float kChairTableX=-2.6f, kChairTableZ=-6.6f;
inline constexpr float kChairSeatOff=0.62f;                       // chair centres from the table's centre
inline constexpr float kChairEmptyX=kChairTableX+kChairSeatOff, kChairEmptyZ=kChairTableZ; // the fourth chair, facing the hall
inline constexpr float kChairSitRadius=0.45f;
inline constexpr int kChairSitDwell=45;
inline constexpr float kChairPotRadius=1.1f;   // the teapot is taken from, and poured at, this close to their table
inline constexpr float kChairAwayRadius=1.5f;  // and this far away first, so every pour is an arrival
inline constexpr int kChairPotDwell=24;        // stand this long to take the pot, fill it, or pour it
inline constexpr float kChairStillStep=0.01f;
// The hot water urn at the counter's east end.
inline constexpr float kChairUrnX=3.6f, kChairUrnZ=-7.9f, kChairUrnRadius=0.8f;
// June, just inside the front door.
inline constexpr float kChairJuneX=-4.4f, kChairJuneZ=6.8f;
inline constexpr float kChairJuneMeet=1.0f, kChairJuneLag=1.0f, kChairJuneLose=3.5f, kChairJuneSpeed=0.04f;
inline constexpr float kChairJuneSeat=1.3f;    // she sits once she is this close to the fourth chair (more than she lags, so leading her there seats her)
inline constexpr std::array<float,3> kChairJuneStops{{9.f,6.f,3.f}}; // where she stops, by distance from their table
inline constexpr float kChairJuneCalm=1.2f;    // stand this close while she stops
// Timing, in ticks (60 a second).
inline constexpr int kChairMealTicks=7200;     // two minutes of eating
inline constexpr int kChairPotTicks=900;       // a full pot lasts 15 s
inline constexpr int kChairDryTicks=600;       // 10 s dry and one of them leaves
inline constexpr int kChairJuneFrom=1800, kChairJuneTo=3600; // she comes in somewhere in this window
inline constexpr int kChairJuneDoorTicks=2400; // and goes back out if nobody comes to her
inline constexpr int kChairJuneAloneTicks=900; // left standing on the way, she goes
inline constexpr int kChairJuneCalmTicks=90;   // waiting with her at a stop
inline constexpr int kChairSeatedBeat=240;     // after June sits, the meal goes on a little, then ends
inline constexpr int kChairLeavesToEnd=2;
inline constexpr std::array<const char*,3> kChairFriends{{"Ines","Bo","Pell"}};

inline int chairStepMask() {
 const QuestRecord* rec=questRecord(kChairQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int chairMarks(const QuestLog& log) { return static_cast<int>(log.marks[static_cast<std::size_t>(kChairQuest)]); }
inline int chairChainStep(const QuestLog& log) {
 const int m=chairMarks(log);
 if((m&kChairFormatBit)==0) return 0;
 const int step=m&chairStepMask();
 return step<=2?step:0;
}
inline bool chairSitting(const QuestLog& log) { return chairChainStep(log)==1; }
inline bool chairLogged(const QuestLog& log) { return chairChainStep(log)==2; }
// The ending the meal earned, in the record's option order, or -1.
inline int chairEarnedOption(const QuestLog& log) { return chairLogged(log)?((chairMarks(log)&kChairEndMask)>>kChairEndShift)-1:-1; }
inline void chairStart(QuestLog& log) {
 log.marks[static_cast<std::size_t>(kChairQuest)]=static_cast<std::uint8_t>(kChairFormatBit|(1&chairStepMask()));
}
inline void chairRecord(QuestLog& log,int earned) {
 const int code=std::clamp(earned,-1,2)+1;
 log.marks[static_cast<std::size_t>(kChairQuest)]=static_cast<std::uint8_t>(kChairFormatBit|(2&chairStepMask())|(code<<kChairEndShift));
}
inline int chairEarnedFor(bool juneSat,int leaves,bool mealDone) {
 if(juneSat) return 0;
 if(leaves>=kChairLeavesToEnd) return 1;
 if(mealDone && leaves==0) return 2;
 return -1;
}
inline bool chairQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kChairQuest)]==2 && log.choices[static_cast<std::size_t>(kChairQuest)]==0;
}
inline bool chairOnSeat(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return false;
 const float dx=x-kChairEmptyX,dz=z-kChairEmptyZ;
 return dx*dx+dz*dz<=kChairSitRadius*kChairSitRadius;
}
inline float chairTableDistance(float x,float z) { return std::hypot(x-kChairTableX,z-kChairTableZ); }
inline bool chairAtUrn(float x,float z) { return std::hypot(x-kChairUrnX,z-kChairUrnZ)<=kChairUrnRadius; }

// --- The meal (transient). ---
enum class ChairEvent { None, Begin, PotDry, Took, Filled, Poured, FriendLeft, JuneArrives, JuneFollows, JuneStops, JuneReady, JuneWaits, JuneGone, JuneSits, Finished };
enum class PotState : std::uint8_t { OnTable, Carried, Full };
enum class JuneState : std::uint8_t { Away, AtDoor, Following, Stopped, Waiting, Gone, Seated };
struct ChairRun {
 bool active{};
 int tick{};
 int pot{kChairPotTicks};    // ticks of tea left in the pot
 int dry{};                  // ticks the pot has been empty on the table
 PotState potState{PotState::OnTable};
 int potCarrier{-1};
 bool armed{};               // the carrier has stepped away from the table since taking the pot
 int potDwell{};             // standing still at the table (take or pour) or the urn (fill)
 int pours{}, leaves{};
 std::array<bool,3> present{{true,true,true}};
 float lastX{}, lastZ{};
 JuneState june{JuneState::Away};
 float juneX{kChairJuneX}, juneZ{kChairJuneZ};
 int juneAt{}, juneTicks{}, juneLeader{-1}, juneStop{}, juneCalm{};
 int seatedAt{-1};
 std::uint32_t rng{1};
 std::uint32_t next() { rng=rng*1664525u+1013904223u; return rng>>8; }
 bool juneSeated() const { return june==JuneState::Seated; }
 bool mealDone() const { return tick>=kChairMealTicks; }
 int earned() const { return chairEarnedFor(juneSeated(),leaves,mealDone()); }
 void start(int attempt) {
  *this=ChairRun{};
  active=true;
  rng=static_cast<std::uint32_t>(std::max(0,attempt))*2654435761u+0x9E3779B9u;
  juneAt=kChairJuneFrom+static_cast<int>(next()%static_cast<std::uint32_t>(kChairJuneTo-kChairJuneFrom+1));
 }
 void abandon() { *this=ChairRun{}; }
 template<class Note> void stepPot(const std::array<WorldWalker,12>& walkers,unsigned humans,Note& note) {
  if(potCarrier>=0 && (humans&(1u<<static_cast<unsigned>(potCarrier)))==0) { // a carrier who left puts it back
   potState=PotState::OnTable; potCarrier=-1; armed=false; potDwell=0;
  }
  if(potState==PotState::OnTable) {
   int taker=-1;
   for(unsigned i=0;i<12 && taker<0;i++) {
    if((humans&(1u<<i))==0) continue;
    if(chairTableDistance(walkers[i].x,walkers[i].z)<=kChairPotRadius) taker=static_cast<int>(i);
   }
   // Take it from the table by standing there a moment while it runs low.
   if(taker>=0 && pot<kChairPotTicks/2) {
    const auto& w=walkers[static_cast<std::size_t>(taker)];
    const bool still=std::hypot(w.x-lastX,w.z-lastZ)<kChairStillStep;
    lastX=w.x; lastZ=w.z;
    if(still && ++potDwell>=kChairPotDwell) {
     potState=PotState::Carried; potCarrier=taker; armed=false; potDwell=0; note(ChairEvent::Took);
    }
   } else potDwell=0;
   if(taker>=0 && potDwell==0) { lastX=walkers[static_cast<std::size_t>(taker)].x; lastZ=walkers[static_cast<std::size_t>(taker)].z; }
  } else {
   const auto& w=walkers[static_cast<std::size_t>(potCarrier)];
   const bool still=std::hypot(w.x-lastX,w.z-lastZ)<kChairStillStep;
   lastX=w.x; lastZ=w.z;
   const float d=chairTableDistance(w.x,w.z);
   if(d>=kChairAwayRadius) armed=true;
   if(potState==PotState::Carried && chairAtUrn(w.x,w.z) && still) {
    if(++potDwell>=kChairPotDwell) { potState=PotState::Full; potDwell=0; note(ChairEvent::Filled); }
   } else if(potState==PotState::Full && armed && d<=kChairPotRadius && still) {
    if(++potDwell>=kChairPotDwell) {
     potState=PotState::OnTable; potCarrier=-1; armed=false; potDwell=0;
     pot=kChairPotTicks; dry=0; ++pours; note(ChairEvent::Poured);
    }
   } else potDwell=0;
  }
  // What is in their cups lasts as long as the pot would have, wherever
  // the pot is, so taking it early to refill costs nothing.
  if(pot>0) { if(--pot==0) { dry=0; if(potState==PotState::OnTable) note(ChairEvent::PotDry); } }
  else ++dry;
  if(pot==0 && dry>=kChairDryTicks && !juneSeated()) {
   for(int k=2;k>=0;k--) if(present[static_cast<std::size_t>(k)]) { present[static_cast<std::size_t>(k)]=false; break; }
   ++leaves; dry=0; note(ChairEvent::FriendLeft);
  }
 }
 template<class Note> void stepJune(const std::array<WorldWalker,12>& walkers,unsigned humans,Note& note) {
  auto moveToward=[this](float tx,float tz,float s) {
   const float dx=tx-juneX,dz=tz-juneZ,d=std::hypot(dx,dz);
   if(d<=s) { juneX=tx; juneZ=tz; } else { juneX+=dx/d*s; juneZ+=dz/d*s; }
  };
  auto nearest=[&](float& best)->int {
   int who=-1; best=1e9f;
   for(unsigned i=0;i<12;i++) {
    if((humans&(1u<<i))==0) continue;
    const float d=std::hypot(walkers[i].x-juneX,walkers[i].z-juneZ);
    if(d<best) { best=d; who=static_cast<int>(i); }
   }
   return who;
  };
  float near=0.f; const int who=nearest(near);
  switch(june) {
   case JuneState::Away:
    if(tick>=juneAt && !mealDone()) { june=JuneState::AtDoor; juneTicks=0; juneX=kChairJuneX; juneZ=kChairJuneZ; note(ChairEvent::JuneArrives); }
    return;
   case JuneState::AtDoor:
    if(who>=0 && near<=kChairJuneMeet) { june=JuneState::Following; juneLeader=who; juneTicks=0; note(ChairEvent::JuneFollows); return; }
    if(++juneTicks>=kChairJuneDoorTicks) { june=JuneState::Gone; note(ChairEvent::JuneGone); }
    return;
   case JuneState::Following: {
    if(juneLeader<0 || (humans&(1u<<static_cast<unsigned>(juneLeader)))==0) { june=JuneState::Waiting; juneLeader=-1; juneTicks=0; note(ChairEvent::JuneWaits); return; }
    const auto& w=walkers[static_cast<std::size_t>(juneLeader)];
    const float d=std::hypot(w.x-juneX,w.z-juneZ);
    if(d>kChairJuneLose) { june=JuneState::Waiting; juneLeader=-1; juneTicks=0; note(ChairEvent::JuneWaits); return; }
    if(d>kChairJuneLag) moveToward(w.x,w.z,std::min(kChairJuneSpeed,d-kChairJuneLag));
    const float td=chairTableDistance(juneX,juneZ);
    if(juneStop<static_cast<int>(kChairJuneStops.size()) && td<=kChairJuneStops[static_cast<std::size_t>(juneStop)]) {
     ++juneStop; june=JuneState::Stopped; juneCalm=0; juneTicks=0; note(ChairEvent::JuneStops); return;
    }
    if(std::hypot(juneX-kChairEmptyX,juneZ-kChairEmptyZ)<=kChairJuneSeat) {
     june=JuneState::Seated; juneX=kChairEmptyX; juneZ=kChairEmptyZ; juneLeader=-1; seatedAt=tick; note(ChairEvent::JuneSits);
    }
    return;
   }
   case JuneState::Stopped:
    if(who>=0 && near<=kChairJuneCalm) {
     juneTicks=0;
     if(++juneCalm>=kChairJuneCalmTicks) { june=JuneState::Following; juneLeader=who; note(ChairEvent::JuneReady); }
    } else {
     juneCalm=0;
     if(++juneTicks>=kChairJuneAloneTicks) { june=JuneState::Gone; note(ChairEvent::JuneGone); }
    }
    return;
   case JuneState::Waiting:
    if(who>=0 && near<=kChairJuneMeet) { june=JuneState::Following; juneLeader=who; juneTicks=0; note(ChairEvent::JuneFollows); return; }
    if(++juneTicks>=kChairJuneAloneTicks) { june=JuneState::Gone; note(ChairEvent::JuneGone); }
    return;
   case JuneState::Gone:
    moveToward(kChairJuneX,kChairJuneZ+1.6f,kChairJuneSpeed); // back out the door
    return;
   case JuneState::Seated:
    return;
  }
 }
 ChairEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return ChairEvent::None;
  ChairEvent ev=ChairEvent::None;
  auto note=[&ev](ChairEvent e) {
   const bool weighty=e==ChairEvent::FriendLeft || e==ChairEvent::JuneSits || e==ChairEvent::JuneArrives || e==ChairEvent::JuneGone || e==ChairEvent::Finished;
   if(ev!=ChairEvent::Finished && (ev==ChairEvent::None || weighty)) ev=e;
  };
  if(tick==0) note(ChairEvent::Begin);
  if(!juneSeated()) stepPot(walkers,humans,note);
  stepJune(walkers,humans,note);
  ++tick;
  const bool over=(juneSeated() && tick-seatedAt>=kChairSeatedBeat) || leaves>=kChairLeavesToEnd || (mealDone() && !juneSeated());
  if(over) { active=false; note(ChairEvent::Finished); }
  return ev;
 }
};

// --- Lines. ---
inline std::string chairGoalText(const ChairRun& run) {
 if(!run.active) return "";
 std::string out="The Fourth Chair: ";
 if(run.juneSeated()) return out+"June is sitting down. Nobody makes a speech.";
 const int left=std::max(0,(kChairMealTicks-run.tick+59)/60);
 out+=std::to_string(3-run.leaves)+" of them at the table, "+std::to_string(left)+" s of the meal left. ";
 switch(run.potState) {
  case PotState::Carried: out+="Fill the teapot at the hot water urn by the counter's east end."; break;
  case PotState::Full: out+=run.armed?"Stop at their table to pour.":"The pot is full."; break;
  case PotState::OnTable:
   out+=run.pot==0?"The teapot is dry. Take it from their table.":run.pot<kChairPotTicks/2?"The teapot is running low.":"The tea is hot.";
   break;
 }
 switch(run.june) {
  case JuneState::AtDoor: out+=" Someone is standing just inside the front door."; break;
  case JuneState::Following: out+=" June is walking with you."; break;
  case JuneState::Stopped: out+=" June has stopped. Stand with her."; break;
  case JuneState::Waiting: out+=" June is waiting where you left her."; break;
  default: break;
 }
 return out;
}
inline std::string chairEventText(const ChairRun& run,ChairEvent ev) {
 switch(ev) {
  case ChairEvent::Begin: return "You sit in the fourth chair. Ines pours you tea without asking. \"She always sat there,\" Pell says, and nobody says anything else for a while.";
  case ChairEvent::PotDry: return "The teapot is dry. Bo shakes it anyway, as if it might change its mind.";
  case ChairEvent::Took: return "You take the teapot. The hot water urn is at the counter's east end.";
  case ChairEvent::Filled: return "The pot is full and heavy. Take it back to their table.";
  case ChairEvent::Poured:
   switch(run.pours) {
    case 1: return "You pour. Pell tells the story about the umbrella again, and the others let him.";
    case 2: return "You pour. Ines laughs at something Bo says, and then stops laughing, and looks at him.";
    case 3: return "You pour. Bo has started passing Ines the chili oil before she asks for it.";
    default: return "You pour. The talk goes on without needing anyone to start it.";
   }
  case ChairEvent::FriendLeft: return run.leaves>=kChairLeavesToEnd?"Bo remembers he has somewhere to be. Ines finishes her tea alone, then goes too.":"Pell looks at the dry pot, then at his phone. \"I should go,\" he says. Nobody stops him.";
  case ChairEvent::JuneArrives: return "Someone has come in by the front door and is standing there, not coming any further. Pell sees her first, and looks away.";
  case ChairEvent::JuneFollows: return "\"I was just passing,\" June says. She was not just passing. She walks with you, slowly.";
  case ChairEvent::JuneStops: return "June stops. She can see them from here. Stand with her a moment.";
  case ChairEvent::JuneReady: return "\"Okay,\" June says, to nobody. She keeps walking.";
  case ChairEvent::JuneWaits: return "June stays where you left her, looking at the door.";
  case ChairEvent::JuneGone: return "June goes back out the front door.";
  case ChairEvent::JuneSits: return "June sits in the fourth chair. Ines pushes the fourth bowl across to her. It is still warm.";
  default: return "";
 }
}
inline std::string chairFinishedText(const ChairRun& run) {
 const int e=run.earned();
 if(e==0) return "Four of them at the table. Tell the cook at the counter.";
 if(e==1) return "The table is empty but for the fourth bowl. Tell the cook at the counter.";
 if(e==2) return "The bowls are empty. Ines and Bo are holding hands under the table and pretending they are not. Tell the cook at the counter.";
 return "They finish quietly, one chair more empty than before. Tell the cook at the counter, or sit with them again.";
}
inline std::string chairWaitingLine() {
 return "The Fourth Chair: Ines, Bo and Pell are at the four-top by the counter's west end. Sit in the empty chair to start.";
}
inline constexpr const char* kChairLeftText="You get up from the fourth chair. They keep eating. The chair is still there when you are ready.";

// --- The brief and debrief at the counter. ---
enum class ChairStage { Closed, Brief, Debrief };
enum class ChairOutcome { Open, Started, Resolved, Closed };
struct ChairModal {
 ChairStage stage{ChairStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1}; int attempts{};
 static constexpr int kMaxAttempts=3;
 static constexpr int kFallback=3;
 bool canRetry() const { return attempts<kMaxAttempts; }
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=ChairStage::Closed; }
 void begin(ChairStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=ChairStage::Closed; requireRelease(); }
 ChairOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return ChairOutcome::Closed;
  constexpr int rows=2;
  selection=((selection%rows)+rows)%rows;
  if(back) { close(); deferredAt=clock; return ChairOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+rows)%rows; return ChairOutcome::Open; }
  if(!confirm) return ChairOutcome::Open;
  if(stage==ChairStage::Brief) {
   if(selection==0) { chairStart(log); close(); deferredAt=clock; return ChairOutcome::Started; }
   close(); deferredAt=clock; return ChairOutcome::Closed;
  }
  if(selection==0) {
   const int earned=chairEarnedOption(log);
   if(earned<0 && (canRetry() || !chairLogged(log))) return ChairOutcome::Open; // nothing to tell yet while sittings remain
   option=earned>=0?earned:kFallback; return ChairOutcome::Resolved;
  }
  if(!canRetry() && chairLogged(log)) { close(); deferredAt=clock; return ChairOutcome::Closed; }
  chairStart(log); close(); deferredAt=clock; return ChairOutcome::Started;
 }
 std::string text(const std::array<const char*,3>& beats,const QuestLog& log) const {
  std::string out="[The Fourth Chair] ";
  if(stage==ChairStage::Debrief) {
   const int earned=chairEarnedOption(log);
   if(!chairLogged(log)) out+="They are still at the four-top by the counter's west end. The fourth chair is empty.\n";
   else out+=std::string(earned==0?"June came back to the table."
    :earned==1?"They left one at a time, and the fourth bowl went cold."
    :earned==2?"The tea never ran out, and Ines and Bo finally said it."
    :"One of them left early. The others finished quietly.")+"\n";
   out+=std::string(selection==0?"> ":"  ")+"Tell the cook how it went"+std::string(earned<0 && (canRetry() || !chairLogged(log))?" (sit with them first)":earned<0?" (the chair stays empty)":"")+"\n";
   out+=std::string(selection==1?"> ":"  ");
   if(!canRetry() && chairLogged(log)) out+="Not now (all 3 sittings used)";
   else out+=chairLogged(log)?"Sit with them again ("+std::to_string(kMaxAttempts-attempts)+" left)":"Go and sit with them";
   out+="\nLeft stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[2])+"\n";
  out+="The cook nods at the four-top by the counter's west end. 'Sit with them. The empty chair is fine. Keep their tea going; the hot water urn is at my east end.' She looks at the front door, then back at the pot. 'And if June comes in, go and get her. She will not come over on her own.'\n";
  out+=std::string(selection==0?"> ":"  ")+"Sit with them\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};

inline bool validFourthChair() {
 if(chairStepMask()!=3) return false;
 if((chairStepMask()&(kChairFormatBit|kChairEndMask))!=0) return false;
 if((3<<kChairEndShift)!=kChairEndMask) return false;
 // The urn and June's door are reachable and out of reach of the table;
 // the fourth chair is in reach of the pot; her stops are in order and
 // the last one is outside the seat.
 if(chairTableDistance(kChairEmptyX,kChairEmptyZ)>kChairPotRadius) return false;
 if(kChairAwayRadius<=kChairPotRadius) return false;
 if(chairTableDistance(kChairUrnX,kChairUrnZ)<=kChairAwayRadius+kChairUrnRadius) return false;
 if(!(kChairUrnZ>-8.38f && std::abs(kChairUrnX)>2.95f && std::abs(kChairUrnX)<kWalkBoundX)) return false;
 if(std::abs(kChairJuneX)>kWalkBoundX || std::abs(kChairJuneZ)>kWalkBoundZ) return false;
 if(chairTableDistance(kChairJuneX,kChairJuneZ)<=kChairJuneStops[0]) return false;
 for(std::size_t k=1;k<kChairJuneStops.size();k++) if(kChairJuneStops[k]>=kChairJuneStops[k-1]) return false;
 if(kChairJuneStops.back()<=kChairSeatOff+kChairJuneSeat) return false;
 if(kChairJuneLose<=kChairJuneLag+0.5f || kChairJuneSeat<kChairJuneLag+0.2f) return false;
 if(!(kChairJuneFrom<kChairJuneTo && kChairJuneTo+kChairJuneDoorTicks<kChairMealTicks)) return false;
 const QuestRecord* rec=questRecord(kChairQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=4) return false;
 for(int m=0;m<256;m++) {
  QuestLog log; log.marks[static_cast<std::size_t>(kChairQuest)]=static_cast<std::uint8_t>(m);
  if((m&kChairFormatBit)==0 && chairChainStep(log)!=0) return false;
 }
 return true;
}
}

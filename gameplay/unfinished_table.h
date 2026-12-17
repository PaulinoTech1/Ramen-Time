#pragma once
// The Unfinished Table (story quest 14), made playable: setting her place.
//
// An older customer orders the same bowl every week, sits at the small
// table by the Market's front door, and leaves the second bowl across
// from him untouched. The third week he eats half of his and says it
// was her favorite. At the counter the cook tells the party what the
// regulars all know: her things are still all over this market. People
// kept them. When he remembers one, bring it to the table.
//
// Sit on the stool at the end of his table and he starts to remember
// her, one thing at a time, in no fixed order: the chili oil she put on
// everything, the paper flower from the planters, the teaspoon she ate
// ramen with, the crossword she never finished, the umbrella she never
// opened indoors, the napkin she folded into a bird. Each of the six is
// somewhere in the hall, marked by a small glint. Stand on one for a
// moment to pick it up (one each; stand on its own spot again to put it
// back).
// Bring the thing he is remembering to his table and he sets it at her
// place.
//
// The game in it: you can only hear him at the table, and her things
// are far from it, so every memory is a walk across the hall and back
// before he lets it go (25 seconds). The order changes every sitting,
// so a thing carried back early is a guess. And a woman named Dolores
// walks the hall's south-east side alone, the way she has every Sunday
// for years. Once he is on his third memory, walk up to her and she
// follows you, slowly; bring her to the chair at the end of his table
// and she sits down. Leading her costs memory time, in the middle of the
// sitting. That is the choice, and it is made on the floor.
//
// Nothing here is lost loudly. A memory he gives up on is one he shakes
// his head at ("She would laugh at me for looking"), and the sitting
// goes on.
//
// The ending follows from the log, never from a menu pick:
//  - 4 or more of her things at her place, and Dolores at the table:
//    "A new friendship" (option 1).
//  - 4 or more, on his own: "Quiet remembrance" (option 0).
//  - fewer: nothing to tell the cook yet; sit with him again. After
//    three sittings a thin log settles as "He stops appearing"
//    (option 2).
//
// Chain state lives in QuestLog.marks[14] (persisted in RTQUEST): bit 7
// marks the format, the branch stage advanceParam (3) masks the step
// (1 = sitting with him, 2 = logged), bits 2..4 hold the things set at
// her place and bit 5 records that Dolores sat down. A byte without
// bit 7 reads as a fresh quest. The result stage carries 0. The sitting
// itself is transient.
//
// This is a quiet place (the project rule for grief): no noise, no
// enemies, no score, no failure line. The man, his wife and Dolores are
// made up.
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
inline constexpr int kTableQuest=14;
inline constexpr int kTableThings=6;
inline constexpr int kTableFormatBit=0x80;
inline constexpr int kTablePlacedShift=2, kTablePlacedMask=0x1C;
inline constexpr int kTableFriendBit=0x20;
inline constexpr int kTableRemembered=4; // things at her place for an ending
// The small table by the front door: clear of the front door (-4, 7.8),
// the south gate's posts (+-1.35, 8.78) and trigger, Geno (-3, 4), the
// visionary (0, 4.5) and the egg preacher (-3, 3.5).
inline constexpr float kTableX=-1.6f, kTableZ=6.6f;
inline constexpr float kTableManX=-2.15f, kTableHerX=-1.05f;
inline constexpr float kTableStoolX=-1.6f, kTableStoolZ=5.8f, kTableStoolRadius=0.45f;
inline constexpr int kTableStoolDwell=45;
inline constexpr float kTableFriendChairX=-1.6f, kTableFriendChairZ=7.35f;
inline constexpr float kTableEarshot=1.6f;     // within this of the table you can hear him
inline constexpr float kTablePlaceRadius=1.1f; // carry her thing this close and he takes it
inline constexpr float kTablePickRadius=0.55f; // stand this close to a thing to pick it up
inline constexpr int kTablePickDwell=24;       // for this long (0.4 s); walking straight past is about 18
inline constexpr float kTableFriendMeet=0.8f;  // walk this close to Dolores and she follows
inline constexpr float kTableFriendLag=0.9f;   // she keeps this far behind
inline constexpr float kTableFriendLose=3.0f;  // further than this and she stops to wait
inline constexpr float kTableFriendSeat=1.3f;  // this close to the chair and she sits (more than her lag, so standing at the chair is enough)
inline constexpr float kTableFriendSpeed=0.045f; // slower than a walk (0.06)
inline constexpr float kTableFriendWander=0.012f;
inline constexpr int kTableFriendFrom=3;      // she comes over only once he is on his third memory
// Timing, in ticks (60 a second).
inline constexpr int kTableLeadTicks=150;   // he sets her bowl down before the first memory
inline constexpr int kTableWindowTicks=1500; // 25 s to bring a thing before he lets it go
inline constexpr int kTableGapTicks=120;    // a quiet moment between memories
inline constexpr int kTableFadingTicks=300; // the last 5 s: "he is starting to let it go"
struct TableThingDef { const char* name; const char* where; const char* memory; const char* placed; float x, z; };
inline constexpr std::array<TableThingDef,kTableThings> kTableThingDefs{{
 {"a jar of chili oil", "on the end of Auntie Lan's stall",
  "\"She put chili oil on everything. Then she said it was hot. Every time, like it was news.\"",
  "He turns the jar so the label faces her chair. \"Too much,\" he says, the way she would have.",
  5.8f,-6.6f},
 {"a paper flower", "by the planter on the west side",
  "\"Sundays she took a flower from the planters by the door. The man who kept them pretended not to see. After a while he started leaving one out.\"",
  "He stands the paper flower in her water glass. It leans. She would have fixed it. He leaves it leaning.",
  -6.0f,4.6f},
 {"a teaspoon", "at the counter's west end",
  "\"She ate ramen with a teaspoon. She said the big spoon was for people in a hurry.\"",
  "He sets the teaspoon by her bowl, on the left, where she kept it.",
  -3.4f,-7.6f},
 {"a newspaper folded to the crossword", "against the north-west wall",
  "\"She did the crossword in pen and never finished it. She said a finished one was no use to anybody.\"",
  "He smooths the crossword flat beside her bowl. Four across is still empty. He does not fill it in.",
  -6.4f,-4.2f},
 {"a green umbrella", "hooked under the rain spouts",
  "\"She brought her umbrella rain or shine and hooked it on the back of her chair. Forty years, and she never once opened it in here.\"",
  "He hooks the umbrella on the back of her chair. It sways, and settles.",
  -2.2f,-0.4f},
 {"a napkin folded into a lopsided crane", "on the ledge in the south-east corner",
  "\"She folded her napkin into a bird every time. It never looked like a bird. I always told her it looked like a bird.\"",
  "He sets the crane by her bowl. \"It looks like a bird,\" he says.",
  4.6f,8.4f},
}};
// Dolores's walk, a slow loop on the hall's south-east side.
struct TableWaypoint { float x, z; };
inline constexpr std::array<TableWaypoint,4> kTableFriendLoop{{ {4.0f,4.0f}, {4.4f,6.4f}, {2.4f,6.2f}, {2.2f,4.4f} }};

inline int tableStepMask() {
 const QuestRecord* rec=questRecord(kTableQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int tableMarks(const QuestLog& log) { return static_cast<int>(log.marks[static_cast<std::size_t>(kTableQuest)]); }
inline int tableChainStep(const QuestLog& log) {
 const int m=tableMarks(log);
 if((m&kTableFormatBit)==0) return 0;
 const int step=m&tableStepMask();
 return step<=2?step:0;
}
inline bool tableSitting(const QuestLog& log) { return tableChainStep(log)==1; }
inline bool tableLogged(const QuestLog& log) { return tableChainStep(log)==2; }
inline int tablePlaced(const QuestLog& log) { return tableLogged(log)?std::min(kTableThings,(tableMarks(log)&kTablePlacedMask)>>kTablePlacedShift):0; }
inline bool tableFriendSat(const QuestLog& log) { return tableLogged(log) && (tableMarks(log)&kTableFriendBit)!=0; }
inline void tableStart(QuestLog& log) {
 log.marks[static_cast<std::size_t>(kTableQuest)]=static_cast<std::uint8_t>(kTableFormatBit|(1&tableStepMask()));
}
inline void tableRecord(QuestLog& log,int placed,bool friendSat) {
 const int p=std::clamp(placed,0,kTableThings);
 log.marks[static_cast<std::size_t>(kTableQuest)]=static_cast<std::uint8_t>(kTableFormatBit|(2&tableStepMask())|(p<<kTablePlacedShift)|(friendSat?kTableFriendBit:0));
}
// The ending "Tell the cook" earns, in the record's option order
// (0 quiet remembrance, 1 a new friendship), or -1.
inline int tableEarnedOptionFor(bool logged,int placed,bool friendSat) {
 if(!logged || placed<kTableRemembered) return -1;
 return friendSat?1:0;
}
inline int tableEarnedOption(const QuestLog& log) { return tableEarnedOptionFor(tableLogged(log),tablePlaced(log),tableFriendSat(log)); }
inline bool tableQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kTableQuest)]==2 && log.choices[static_cast<std::size_t>(kTableQuest)]==0;
}
inline bool tableOnStool(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return false;
 const float dx=x-kTableStoolX,dz=z-kTableStoolZ;
 return dx*dx+dz*dz<=kTableStoolRadius*kTableStoolRadius;
}
inline float tableDistance(float x,float z) {
 const float dx=x-kTableX,dz=z-kTableZ;
 return std::sqrt(dx*dx+dz*dz);
}

// --- The sitting (transient). ---
enum class TableEvent { None, Begin, Remember, Picked, PutBack, NotYet, Placed, LetGo, FriendFollows, FriendNotYet, FriendWaits, FriendSits, Finished };
enum class TableThingState : std::uint8_t { Waiting, Placed, LetGo };
enum class TableFriendState : std::uint8_t { Wandering, Following, Waiting, Seated };
struct TableRun {
 bool active{};
 int tick{};
 std::array<int,kTableThings> order{};       // the memories, in this sitting's order
 int memory{-1};                             // index into order of the open memory, or -1
 int memoryTicks{};                          // ticks the open memory has been open
 int nextMemory{};                           // the next index into order to open
 int gapTicks{};                             // quiet ticks left before the next memory may open
 std::array<TableThingState,kTableThings> things{};
 std::array<std::int8_t,12> carrying{};      // per slot: the thing carried, or -1
 std::array<std::int8_t,12> toldNotYet{};    // per slot: NotYet already said for this carry
 std::array<std::int16_t,12> dwell{};        // per slot: ticks stood on a spot
 std::array<std::int8_t,12> offSpot{};       // per slot: has stepped off the carried thing's spot
 std::array<std::int8_t,12> justReturned{};  // per slot: the thing just put back, not picked up again until stepped off
 int placed{}, letGo{};
 bool inEarshot{};
 TableFriendState friendState{TableFriendState::Wandering};
 float friendX{kTableFriendLoop[0].x}, friendZ{kTableFriendLoop[0].z};
 int friendWaypoint{1}, friendLeader{-1};
 bool friendDeclined{}; // she said not yet to whoever is standing with her
 int lastThing{-1};                          // the thing the last event names
 std::uint32_t rng{1};
 std::uint32_t next() { rng=rng*1664525u+1013904223u; return rng>>8; }
 int openThing() const { return memory>=0?order[static_cast<std::size_t>(memory)]:-1; }
 bool friendSeated() const { return friendState==TableFriendState::Seated; }
 bool carried(int thing) const {
  for(const auto c:carrying) if(c==thing) return true;
  return false;
 }
 // A thing is on its spot (and can be picked up) while it waits, nobody
 // has it, and he has not let it go.
 bool onSpot(int thing) const { return things[static_cast<std::size_t>(thing)]==TableThingState::Waiting && !carried(thing); }
 bool remembered(int thing) const {
  for(int k=0;k<nextMemory && k<kTableThings;k++) if(order[static_cast<std::size_t>(k)]==thing) return true;
  return false;
 }
 void start(int attempt) {
  *this=TableRun{};
  active=true;
  carrying.fill(-1); justReturned.fill(-1);
  // Deterministic per attempt: another sitting remembers in another
  // order.
  rng=static_cast<std::uint32_t>(std::max(0,attempt))*2654435761u+0x9E3779B9u;
  for(int k=0;k<kTableThings;k++) order[static_cast<std::size_t>(k)]=k;
  for(int k=kTableThings-1;k>0;k--) std::swap(order[static_cast<std::size_t>(k)],order[static_cast<std::size_t>(next()%static_cast<std::uint32_t>(k+1))]);
  gapTicks=kTableLeadTicks;
 }
 void abandon() { *this=TableRun{}; }
 // One exploration tick. walkers are this tick's positions; humans the
 // human slots (companions neither carry nor lead). Returns the tick's
 // event; the log keeps every count.
 TableEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return TableEvent::None;
  TableEvent ev=TableEvent::None;
  auto note=[&ev,this](TableEvent e,int thing=-1) {
   // A placed thing or a memory let go outranks everything else said
   // in the same tick, and the end outranks those.
   const bool weighty=e==TableEvent::Placed || e==TableEvent::LetGo || e==TableEvent::Finished || e==TableEvent::FriendSits;
   if(ev==TableEvent::None || weighty) { if(ev!=TableEvent::Finished) { ev=e; if(thing>=0) lastThing=thing; } }
  };
  if(tick==0) note(TableEvent::Begin);
  inEarshot=false;
  for(unsigned i=0;i<12;i++) {
   if((humans&(1u<<i))==0) continue;
   if(tableDistance(walkers[i].x,walkers[i].z)<=kTableEarshot) { inEarshot=true; break; }
  }
  // A slot that left drops what it carried back on its spot.
  for(unsigned i=0;i<12;i++) if((humans&(1u<<i))==0) { carrying[i]=-1; toldNotYet[i]=0; offSpot[i]=0; justReturned[i]=-1; dwell[i]=0; }
  // Picking up: empty-handed, stand on a thing's spot for a moment
  // (walking straight past does not pick it up). To put a thing back,
  // carry it back to its own spot and stand there a moment, after
  // stepping off it once.
  for(unsigned i=0;i<12;i++) {
   if((humans&(1u<<i))==0) continue;
   auto near=[&](int t) {
    const auto& d=kTableThingDefs[static_cast<std::size_t>(t)];
    const float dx=walkers[i].x-d.x, dz=walkers[i].z-d.z;
    return dx*dx+dz*dz<=kTablePickRadius*kTablePickRadius;
   };
   int here=-1;
   if(carrying[i]>=0) {
    const int t=carrying[i];
    if(!near(t)) offSpot[i]=1;
    else if(offSpot[i]!=0) here=t;
   } else {
    for(int t=0;t<kTableThings && here<0;t++) if(onSpot(t) && t!=justReturned[i] && near(t)) here=t;
    if(justReturned[i]>=0 && !near(justReturned[i])) justReturned[i]=-1;
   }
   if(here<0) { dwell[i]=0; continue; }
   if(++dwell[i]<kTablePickDwell) continue;
   dwell[i]=0;
   if(carrying[i]>=0) { carrying[i]=-1; toldNotYet[i]=0; offSpot[i]=0; justReturned[i]=static_cast<std::int8_t>(here); note(TableEvent::PutBack,here); }
   else { carrying[i]=static_cast<std::int8_t>(here); toldNotYet[i]=0; offSpot[i]=0; note(TableEvent::Picked,here); }
  }
  // Bringing a thing to the table.
  const int open=openThing();
  for(unsigned i=0;i<12;i++) {
   if((humans&(1u<<i))==0 || carrying[i]<0) continue;
   if(tableDistance(walkers[i].x,walkers[i].z)>kTablePlaceRadius) continue;
   const int t=carrying[i];
   if(t==open) {
    things[static_cast<std::size_t>(t)]=TableThingState::Placed; carrying[i]=-1; ++placed;
    memory=-1; memoryTicks=0; gapTicks=kTableGapTicks;
    note(TableEvent::Placed,t);
   } else if(toldNotYet[i]==0) {
    toldNotYet[i]=1; note(TableEvent::NotYet,t);
   }
  }
  // The open memory runs its time; then he lets it go.
  if(memory>=0) {
   if(++memoryTicks>=kTableWindowTicks) {
    const int t=openThing();
    things[static_cast<std::size_t>(t)]=TableThingState::LetGo;
    for(auto& c:carrying) if(c==t) c=-1;
    ++letGo; memory=-1; memoryTicks=0; gapTicks=kTableGapTicks;
    note(TableEvent::LetGo,t);
   }
  } else if(gapTicks>0) {
   --gapTicks;
  } else if(nextMemory<kTableThings) {
   // He remembers the next thing only to someone sitting with him.
   if(inEarshot) { memory=nextMemory++; memoryTicks=0; note(TableEvent::Remember,openThing()); }
  } else {
   active=false; note(TableEvent::Finished);
  }
  stepFriend(walkers,humans,note);
  ++tick;
  return ev;
 }
 template<class Note> void stepFriend(const std::array<WorldWalker,12>& walkers,unsigned humans,Note& note) {
  if(friendState==TableFriendState::Seated) return;
  auto towards=[this](float x,float z,float speed) {
   const float dx=x-friendX, dz=z-friendZ;
   const float d=std::sqrt(dx*dx+dz*dz);
   if(d<=1e-4f) return d;
   const float s=std::min(speed,d);
   friendX+=dx/d*s; friendZ+=dz/d*s;
   return d-s;
  };
  // Meeting her: any human within reach, while she wanders or waits.
  // Until he is on his third memory she says not yet: the table is
  // still his.
  if(friendState!=TableFriendState::Following) {
   bool someone=false;
   for(unsigned i=0;i<12;i++) {
    if((humans&(1u<<i))==0) continue;
    const float dx=walkers[i].x-friendX, dz=walkers[i].z-friendZ;
    if(dx*dx+dz*dz>kTableFriendMeet*kTableFriendMeet) continue;
    someone=true;
    if(nextMemory<kTableFriendFrom) { if(!friendDeclined) { friendDeclined=true; note(TableEvent::FriendNotYet); } break; }
    friendState=TableFriendState::Following; friendLeader=static_cast<int>(i); note(TableEvent::FriendFollows); break;
   }
   if(!someone) friendDeclined=false;
  }
  if(friendState==TableFriendState::Wandering) {
   const auto& w=kTableFriendLoop[static_cast<std::size_t>(friendWaypoint)];
   if(towards(w.x,w.z,kTableFriendWander)<=0.02f) friendWaypoint=(friendWaypoint+1)%static_cast<int>(kTableFriendLoop.size());
   return;
  }
  if(friendState==TableFriendState::Following) {
   if(friendLeader<0 || (humans&(1u<<static_cast<unsigned>(friendLeader)))==0) { friendState=TableFriendState::Waiting; friendLeader=-1; note(TableEvent::FriendWaits); return; }
   const auto& l=walkers[static_cast<std::size_t>(friendLeader)];
   const float dx=l.x-friendX, dz=l.z-friendZ;
   const float d=std::sqrt(dx*dx+dz*dz);
   if(d>kTableFriendLose) { friendState=TableFriendState::Waiting; friendLeader=-1; note(TableEvent::FriendWaits); return; }
   if(d>kTableFriendLag) { const float s=std::min(kTableFriendSpeed,d-kTableFriendLag); friendX+=dx/d*s; friendZ+=dz/d*s; }
   const float cx=kTableFriendChairX-friendX, cz=kTableFriendChairZ-friendZ;
   if(cx*cx+cz*cz<=kTableFriendSeat*kTableFriendSeat) {
    friendState=TableFriendState::Seated; friendLeader=-1; friendX=kTableFriendChairX; friendZ=kTableFriendChairZ;
    note(TableEvent::FriendSits);
   }
  }
 }
};

// --- Lines. ---
inline std::string tableGoalText(const TableRun& run,int slot=0) {
 if(!run.active) return "";
 std::string out="The Unfinished Table: "+std::to_string(run.placed)+" of her things at her place. ";
 const int open=run.openThing();
 if(open>=0) {
  out+=kTableThingDefs[static_cast<std::size_t>(open)].memory;
  out+=run.memoryTicks>=kTableWindowTicks-kTableFadingTicks?" He is starting to let it go.":" He is waiting for it.";
 } else if(run.tick<kTableLeadTicks) out+="He sets her bowl down across from him.";
 else if(run.gapTicks>0) out+="He is quiet for a moment.";
 else if(!run.inEarshot) out+="He is waiting for someone to sit with him.";
 if(slot>=0 && slot<12 && run.carrying[static_cast<std::size_t>(slot)]>=0)
  out+=std::string(" You are carrying ")+kTableThingDefs[static_cast<std::size_t>(run.carrying[static_cast<std::size_t>(slot)])].name+".";
 return out;
}
inline std::string tableEventText(const TableRun& run,TableEvent ev) {
 const int t=run.lastThing;
 const TableThingDef* d=t>=0 && t<kTableThings?&kTableThingDefs[static_cast<std::size_t>(t)]:nullptr;
 switch(ev) {
  case TableEvent::Begin: return "He sets her bowl down across from him and moves her chair out a little. \"She liked room,\" he says.";
  case TableEvent::Remember: return d!=nullptr?d->memory:"";
  case TableEvent::Picked: return d!=nullptr?std::string("You pick up ")+d->name+", "+d->where+".":"";
  case TableEvent::PutBack: return d!=nullptr?std::string("You put ")+d->name+" back where it was kept.":"";
  case TableEvent::NotYet: return "He looks at it a long time. \"That is hers,\" he says. \"Not yet.\"";
  case TableEvent::Placed: return d!=nullptr?d->placed:"";
  case TableEvent::LetGo: return "He shakes his head. \"It does not matter,\" he says. \"She would laugh at me for looking.\"";
  case TableEvent::FriendFollows: return "Dolores looks at you, then at the table by the door, and comes along, slowly.";
  case TableEvent::FriendNotYet: return "Dolores smiles and shakes her head. \"Not yet, dear. He is still setting her place.\" Ask her again once he has remembered a few things.";
  case TableEvent::FriendWaits: return "Dolores stops. \"Slower, dear,\" she says. She waits for you to come back for her.";
  case TableEvent::FriendSits: return "Dolores sits down at the end of his table, the way she has sat two tables over for years. Today she says hello. He says hello back.";
  default: return "";
 }
}
inline std::string tableFinishedText(const TableRun& run) {
 std::string out="He finishes his half of the bowl. "+std::to_string(run.placed)+" of her things are at her place.";
 if(run.friendSeated()) out+=" Dolores is still at the end of the table.";
 out+=tableEarnedOptionFor(true,run.placed,run.friendSeated())<0?" Tell the cook at the counter, or sit with him again.":" Tell the cook at the counter.";
 return out;
}
inline std::string tableWaitingLine() {
 return "The Unfinished Table: he is at the small table by the Market's front door. Sit on the stool at the end of his table to start.";
}
inline constexpr const char* kTableLeftText="He watches you go. Her things go back where people kept them. Sit at his table again when you are ready.";

// --- The brief and debrief at the counter. ---
enum class TableStage { Closed, Brief, Debrief };
enum class TableOutcome { Open, Started, Resolved, Closed };
struct TableModal {
 TableStage stage{TableStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1}; int attempts{};
 static constexpr int kMaxAttempts=3;
 bool canRetry() const { return attempts<kMaxAttempts; }
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=TableStage::Closed; }
 void begin(TableStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=TableStage::Closed; requireRelease(); }
 TableOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return TableOutcome::Closed;
  constexpr int rows=2;
  selection=((selection%rows)+rows)%rows;
  if(back) { close(); deferredAt=clock; return TableOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+rows)%rows; return TableOutcome::Open; }
  if(!confirm) return TableOutcome::Open;
  if(stage==TableStage::Brief) {
   if(selection==0) { tableStart(log); close(); deferredAt=clock; return TableOutcome::Started; }
   close(); deferredAt=clock; return TableOutcome::Closed;
  }
  if(selection==0) {
   const int earned=tableEarnedOption(log);
   if(earned<0 && (canRetry() || !tableLogged(log))) return TableOutcome::Open; // nothing to tell yet while sittings remain
   option=earned>=0?earned:2; return TableOutcome::Resolved;
  }
  if(!canRetry() && tableLogged(log)) { close(); deferredAt=clock; return TableOutcome::Closed; }
  tableStart(log); close(); deferredAt=clock; return TableOutcome::Started;
 }
 std::string text(const std::array<const char*,3>& beats,const QuestLog& log) const {
  std::string out="[The Unfinished Table] ";
  if(stage==TableStage::Debrief) {
   const int earned=tableEarnedOption(log);
   if(!tableLogged(log)) out+="He is still at the small table by the front door. Sit on the stool at the end of it.\n";
   else {
    out+=std::to_string(tablePlaced(log))+" of her "+std::to_string(kTableThings)+" things are at her place.";
    out+=earned==1?" Dolores sat down at his table, and stayed."
     :earned==0?" He sat with them a long time."
     :" Most of them are still where people kept them.";
    out+="\n";
   }
   out+=std::string(selection==0?"> ":"  ")+"Tell the cook how it went"+std::string(earned<0 && (canRetry() || !tableLogged(log))?" (set more of her place first)":earned<0?" (he did not stay long)":"")+"\n";
   out+=std::string(selection==1?"> ":"  ");
   if(!canRetry() && tableLogged(log)) out+="Not now (all 3 sittings used)";
   else out+=tableLogged(log)?"Sit with him again ("+std::to_string(kMaxAttempts-attempts)+" left)":"Go and sit with him";
   out+="\nLeft stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[2])+"\n";
  out+="The cook leans over the counter. 'Her things are all over this market,' she says quietly. 'People kept them. A spoon here, a flower there. When he remembers one, bring it to his table.'\n";
  out+="Sit on the stool at the end of his table by the front door. Her things are marked around the hall: stand on one for a moment to pick it up (stand on its spot again to put it back), and bring the one he is remembering before he lets it go. Dolores walks the south-east side alone; once he has remembered a few things, she will follow you if you go and get her.\n";
  out+=std::string(selection==0?"> ":"  ")+"Sit with him\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};

inline bool validUnfinishedTable() {
 if(tableStepMask()!=3) return false;
 if((tableStepMask()&(kTableFormatBit|kTablePlacedMask|kTableFriendBit))!=0) return false;
 if((kTableThings<<kTablePlacedShift)>kTablePlacedMask) return false;
 if((kTablePlacedMask&kTableFriendBit)!=0) return false;
 // The stool is in earshot and in reach of the table; the friend's
 // chair is in earshot; every thing and every waypoint is inside the
 // walk bounds, clear of the counter, out of earshot, and apart from
 // the others.
 if(tableDistance(kTableStoolX,kTableStoolZ)>=kTablePlaceRadius) return false;
 if(tableDistance(kTableFriendChairX,kTableFriendChairZ)>=kTableEarshot) return false;
 auto inside=[](float x,float z) { return std::abs(x)<=kWalkBoundX-0.3f && std::abs(z)<=kWalkBoundZ-0.3f && !(std::abs(x)<2.95f+0.3f && z< -8.38f+0.3f); };
 for(int a=0;a<kTableThings;a++) {
  const auto& d=kTableThingDefs[static_cast<std::size_t>(a)];
  if(!inside(d.x,d.z) || tableDistance(d.x,d.z)<=kTableEarshot+1.f) return false;
  for(int b=a+1;b<kTableThings;b++) {
   const auto& e=kTableThingDefs[static_cast<std::size_t>(b)];
   if(std::hypot(d.x-e.x,d.z-e.z)<=2.f*kTablePickRadius+0.5f) return false;
  }
 }
 for(const auto& w:kTableFriendLoop) if(!inside(w.x,w.z) || tableDistance(w.x,w.z)<=kTableEarshot) return false;
 if(kTableFriendSpeed>=0.06f || kTableFriendSeat<=kTableFriendLag+0.2f || kTableFriendLag>=kTableFriendLose || kTableFriendMeet>=kTableFriendLose) return false;
 if(kTableFadingTicks>=kTableWindowTicks) return false;
 if(static_cast<float>(kTablePickDwell)*0.06f<=2.f*kTablePickRadius) return false; // walking straight past never picks up
 const QuestRecord* rec=questRecord(kTableQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 // Legacy and corrupt bytes read as a fresh quest.
 for(int m=0;m<256;m++) {
  QuestLog log; log.marks[static_cast<std::size_t>(kTableQuest)]=static_cast<std::uint8_t>(m);
  if((m&kTableFormatBit)==0 && tableChainStep(log)!=0) return false;
 }
 if(kTableFriendFrom<1 || kTableFriendFrom>=kTableThings) return false;
 return kTableRemembered>0 && kTableRemembered<=kTableThings;
}
}

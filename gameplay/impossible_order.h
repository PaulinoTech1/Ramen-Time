#pragma once
// The Impossible Ramen Order (story quest 16), made playable: the
// temperature run.
//
// A customer has spent two hours ordering a bowl that does not exist
// yet. His list of requirements contradicts itself in three places. He
// is aware of this. "That is the point," he says. At the counter the
// cook hands the party his bowl and gives up.
//
// He sits at a two-top in the middle of the Market's north half. Sit on
// the stool across from him and he reads the list, one requirement at a
// time, in a new order each sitting. Every requirement is about how hot
// the bowl is when it reaches him, and the hall does the cooking: under
// the heat lamp at the counter's pass the bowl heats up, at the ice
// chest in the south-east corner it cools down, and anywhere else it
// drifts back toward the room's temperature. Carry the bowl out, bring
// it back to his table, stop there, and he judges it on arrival
// (walking past him is not serving). A miss gets a
// reason ("Warm, yes. Not hot.") and another try; after 30 seconds he
// crosses the requirement off and reads the next.
//
// Three requirements are sane: hot enough to fog his glasses, warm the
// way a kitchen is warm at closing, cool enough to drink in one go.
// Three are the contradictions, and each has a literal reading that a
// player can satisfy on the floor:
//  - "Scalding. And frozen." The bowl has to have been both on the way
//    to him: the lamp, then the ice (or the other way round).
//  - "Hotter than it is now. Also colder." Both, by a clear margin, on
//    one trip.
//  - "Exactly as it is now. But it must have been somewhere." It has to
//    visit the lamp and the ice and arrive at the temperature it left
//    at.
//
// The ending follows from the log, never from a menu pick:
//  - 2 or more of the contradictions met: "Absurd perfection"
//    (option 1).
//  - otherwise 2 or more of the sane ones met: "A practical compromise"
//    (option 0).
//  - fewer: nothing to tell the cook yet; sit with him again. After
//    three sittings the philosopher at the next table has been
//    listening the whole time, and a thin log settles as "A
//    philosophical disaster" (option 2).
//
// Chain state lives in QuestLog.marks[16] (persisted in RTQUEST): bit 7
// marks the format, the branch stage advanceParam (3) masks the step
// (1 = sitting with him, 2 = logged), bits 2..3 hold the sane
// requirements met and bits 4..5 the contradictions met. A byte without
// bit 7 reads as a fresh quest. The result stage carries 0. The sitting
// itself is transient.
//
// Theme strand (docs/narrative/ramen_society.md): the quantitative and
// the philosophical bowl, the order as a thought experiment. The
// customer and the philosopher are made up.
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
inline constexpr int kOrderQuest=16;
inline constexpr int kOrderReqs=6, kOrderSane=3;
inline constexpr int kOrderFormatBit=0x80;
inline constexpr int kOrderSaneShift=2, kOrderSaneMask=0x0C;
inline constexpr int kOrderOddShift=4, kOrderOddMask=0x30;
inline constexpr int kOrderEarn=2; // requirements of one kind met for its ending
// His two-top, in the middle of the Market's north half: clear of the
// counter (|x| < 2.95 at z < -8.38), the cook (0, -3.3), the chicken
// sit-in's ring (-0.5, -5.6), the customer by the regular's stool
// (4.1, -2.8), Okafor (3, -2), Auntie Lan's cart (4.5, -6) and the
// Kunitz sign (4.8, -8.3).
inline constexpr float kOrderTableX=2.2f, kOrderTableZ=-5.4f;
inline constexpr float kOrderManX=2.72f;
inline constexpr float kOrderStoolX=2.2f, kOrderStoolZ=-4.5f, kOrderStoolRadius=0.45f;
inline constexpr int kOrderStoolDwell=45;
inline constexpr float kOrderServeRadius=1.1f; // stop with the bowl this close to his table and he judges it
inline constexpr float kOrderAwayRadius=1.5f;  // and this far away first, so every judging is an arrival
inline constexpr float kOrderTakeRadius=1.1f;  // an unattended bowl on his table is taken up from this close
inline constexpr int kOrderServeDwell=20;      // stop at his table this long and he takes the bowl: walking past is not serving
inline constexpr float kOrderStillStep=0.01f;  // what counts as stopped, per tick
// The hall's kitchen: the heat lamp at the counter's pass and the ice
// chest in the south-east corner, east of the WooBox cabinet so the walk
// between them is clear.
inline constexpr float kOrderLampX=0.f, kOrderLampZ=-7.75f, kOrderLampRadius=1.2f;
inline constexpr float kOrderIceX=6.3f, kOrderIceZ=6.3f, kOrderIceRadius=1.2f; // off the WooBox cabinet's line (5.2, 5.2) from the lamp and his table
inline constexpr float kOrderRoom=50.f;    // the hall's temperature, in the bowl's own degrees
inline constexpr float kOrderHeatRate=0.6f; // per tick under the lamp or in the ice
inline constexpr float kOrderDrift=0.004f; // per tick, the share of the gap to the room that closes
// Timing, in ticks (60 a second).
inline constexpr int kOrderLeadTicks=120;
inline constexpr int kOrderWindowTicks=1800; // 30 s a requirement
inline constexpr int kOrderGapTicks=90;
// Sane bands and contradiction margins.
inline constexpr float kOrderFogLo=80.f, kOrderFogHi=98.f;
inline constexpr float kOrderWarmLo=55.f, kOrderWarmHi=70.f;
inline constexpr float kOrderCoolLo=22.f, kOrderCoolHi=40.f;
inline constexpr float kOrderScald=90.f, kOrderFrozen=12.f;
inline constexpr float kOrderMargin=25.f;
inline constexpr float kOrderCeil=97.f, kOrderFloor=3.f; // a bowl near the top or bottom still has somewhere to go
inline constexpr float kOrderSameBand=4.f;
enum class OrderReq : std::uint8_t { Fog, Warm, Cool, ScaldFrozen, HotterColder, SameDifferent };
inline constexpr std::array<const char*,kOrderReqs> kOrderReqLines{{
 "\"Hot enough to fog my glasses. Not so hot it is a dare.\"",
 "\"Warm. Not hot. Warm the way a kitchen is warm at closing.\"",
 "\"Cool enough to drink in one go. I have a train.\" He does not have a train.",
 "\"Scalding. And frozen. Both. I am aware.\"",
 "\"Hotter than it is now. Also colder than it is now. That is the point.\"",
 "\"Exactly as it is now. But it must have been somewhere.\"",
}};
inline constexpr std::array<const char*,kOrderReqs> kOrderReqMet{{
 "His glasses fog. He waits for them to clear, and nods once. \"That is hot.\"",
 "He holds the bowl in both hands for a while. \"Closing time,\" he says.",
 "He drinks it in one go, and does not run for any train.",
 "He looks into the bowl as if it might still be either. \"Scalding,\" he writes. \"Frozen.\" He underlines both.",
 "\"It has been hotter than this,\" he says, \"and colder than this. And now it is this.\" He seems moved.",
 "\"It is exactly as it was,\" he says, \"and it has been to the lamp and the ice.\" He writes TECHNICALLY at the top of the list.",
}};

inline int orderStepMask() {
 const QuestRecord* rec=questRecord(kOrderQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int orderMarks(const QuestLog& log) { return static_cast<int>(log.marks[static_cast<std::size_t>(kOrderQuest)]); }
inline int orderChainStep(const QuestLog& log) {
 const int m=orderMarks(log);
 if((m&kOrderFormatBit)==0) return 0;
 const int step=m&orderStepMask();
 return step<=2?step:0;
}
inline bool orderSitting(const QuestLog& log) { return orderChainStep(log)==1; }
inline bool orderLogged(const QuestLog& log) { return orderChainStep(log)==2; }
inline int orderSaneMet(const QuestLog& log) { return orderLogged(log)?std::min(kOrderSane,(orderMarks(log)&kOrderSaneMask)>>kOrderSaneShift):0; }
inline int orderOddMet(const QuestLog& log) { return orderLogged(log)?std::min(kOrderReqs-kOrderSane,(orderMarks(log)&kOrderOddMask)>>kOrderOddShift):0; }
inline void orderStart(QuestLog& log) {
 log.marks[static_cast<std::size_t>(kOrderQuest)]=static_cast<std::uint8_t>(kOrderFormatBit|(1&orderStepMask()));
}
inline void orderRecord(QuestLog& log,int sane,int odd) {
 const int a=std::clamp(sane,0,kOrderSane), b=std::clamp(odd,0,kOrderReqs-kOrderSane);
 log.marks[static_cast<std::size_t>(kOrderQuest)]=static_cast<std::uint8_t>(kOrderFormatBit|(2&orderStepMask())|(a<<kOrderSaneShift)|(b<<kOrderOddShift));
}
// The ending "Tell the cook" earns, in the record's option order
// (0 practical compromise, 1 absurd perfection), or -1.
inline int orderEarnedOptionFor(bool logged,int sane,int odd) {
 if(!logged) return -1;
 if(odd>=kOrderEarn) return 1;
 if(sane>=kOrderEarn) return 0;
 return -1;
}
inline int orderEarnedOption(const QuestLog& log) { return orderEarnedOptionFor(orderLogged(log),orderSaneMet(log),orderOddMet(log)); }
inline bool orderQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kOrderQuest)]==2 && log.choices[static_cast<std::size_t>(kOrderQuest)]==0;
}
inline bool orderOnStool(AreaId area,float x,float z) {
 if(area!=AreaId::Market) return false;
 const float dx=x-kOrderStoolX,dz=z-kOrderStoolZ;
 return dx*dx+dz*dz<=kOrderStoolRadius*kOrderStoolRadius;
}
inline float orderTableDistance(float x,float z) { return std::hypot(x-kOrderTableX,z-kOrderTableZ); }
inline bool orderAtLamp(float x,float z) { return std::hypot(x-kOrderLampX,z-kOrderLampZ)<=kOrderLampRadius; }
inline bool orderAtIce(float x,float z) { return std::hypot(x-kOrderIceX,z-kOrderIceZ)<=kOrderIceRadius; }
inline const char* orderTempWord(float t) {
 return t>=90.f?"scalding":t>=78.f?"hot":t>=55.f?"warm":t>=42.f?"room temperature":t>=22.f?"cool":t>=10.f?"cold":"frozen";
}
// How much hotter and colder "hotter than it is now, also colder" asks,
// from where the bowl started the trip: a clear margin each way, kept
// inside what the lamp and the ice can do.
inline float orderHotterGoal(float start) { return std::min(start+kOrderMargin,kOrderCeil); }
inline float orderColderGoal(float start) { return std::max(start-kOrderMargin,kOrderFloor); }
// One requirement against an arrival: the bowl's temperature now, and
// what this trip did to it.
struct OrderTrip { float start{kOrderRoom}, lo{kOrderRoom}, hi{kOrderRoom}; bool lamp{}, ice{}; };
inline bool orderMeets(OrderReq r,float t,const OrderTrip& trip) {
 switch(r) {
  case OrderReq::Fog: return t>=kOrderFogLo && t<=kOrderFogHi;
  case OrderReq::Warm: return t>=kOrderWarmLo && t<=kOrderWarmHi;
  case OrderReq::Cool: return t>=kOrderCoolLo && t<=kOrderCoolHi;
  case OrderReq::ScaldFrozen: return trip.hi>=kOrderScald && trip.lo<=kOrderFrozen;
  case OrderReq::HotterColder: return trip.hi>=orderHotterGoal(trip.start) && trip.lo<=orderColderGoal(trip.start);
  case OrderReq::SameDifferent: return trip.lamp && trip.ice && std::abs(t-trip.start)<=kOrderSameBand;
 }
 return false;
}
// Why an arrival missed, in his words.
inline std::string orderMissLine(OrderReq r,float t,const OrderTrip& trip) {
 switch(r) {
  case OrderReq::Fog: return t<kOrderFogLo?"\"My glasses are perfectly clear,\" he says. \"Hotter.\"":"\"That is a dare,\" he says. \"Slightly less.\"";
  case OrderReq::Warm: return t>kOrderWarmHi?"\"Warm, yes. Not hot. This is hot.\"":"\"This is not a kitchen at closing. This is a kitchen nobody came to.\" Warmer.";
  case OrderReq::Cool: return t>kOrderCoolHi?"\"I would miss my train,\" he says. Cooler.":"\"Too cold to drink in one go. I would be drinking it in several goes.\"";
  case OrderReq::ScaldFrozen: return trip.hi<kOrderScald && trip.lo>kOrderFrozen?"\"It has been neither,\" he says.":trip.hi<kOrderScald?"\"Frozen, yes. Scalding, no. Both, I said.\"":"\"Scalding, yes. Frozen, no. Both, I said.\"";
  case OrderReq::HotterColder: return "\"It has not been hot enough and cold enough on the way here,\" he says. \"Hotter than it was, and colder than it was. On the same trip.\"";
  case OrderReq::SameDifferent: return !(trip.lamp && trip.ice)?"\"It has not been anywhere,\" he says. \"The lamp and the ice, and back as it was.\"":"\"It has been somewhere,\" he says. \"But it is not as it was.\"";
 }
 return "";
}

// --- The sitting (transient). ---
enum class OrderEvent { None, Begin, Read, Handed, Met, Missed, CrossedOff, Finished };
struct OrderRun {
 bool active{};
 int tick{};
 std::array<OrderReq,kOrderReqs> order{};
 int req{-1};          // index into order of the requirement he is on, or -1
 int reqTicks{}, nextReq{}, gapTicks{};
 std::array<std::int8_t,kOrderReqs> results{}; // per requirement in order: 0 open, 1 met, -1 crossed off
 int saneMet{}, oddMet{};
 float temp{kOrderRoom};
 int carrier{-1};      // the slot carrying the bowl, or -1 when it is on his table
 bool armed{};         // the carrier has stepped away from his table since the last judging
 int serveTicks{};     // how long the carrier has stood at his table, armed
 float lastX{}, lastZ{};
 OrderTrip trip{};
 std::string lastLine;  // what he said at the last judging
 std::uint32_t rng{1};
 std::uint32_t next() { rng=rng*1664525u+1013904223u; return rng>>8; }
 OrderReq current() const { return req>=0?order[static_cast<std::size_t>(req)]:OrderReq::Fog; }
 bool reading() const { return req>=0; }
 void restartTrip() { trip=OrderTrip{temp,temp,temp,false,false}; }
 void start(int attempt) {
  *this=OrderRun{};
  active=true;
  rng=static_cast<std::uint32_t>(std::max(0,attempt))*2246822519u+0x27D4EB2Fu;
  for(int k=0;k<kOrderReqs;k++) order[static_cast<std::size_t>(k)]=static_cast<OrderReq>(k);
  for(int k=kOrderReqs-1;k>0;k--) std::swap(order[static_cast<std::size_t>(k)],order[static_cast<std::size_t>(next()%static_cast<std::uint32_t>(k+1))]);
  gapTicks=kOrderLeadTicks;
  restartTrip();
 }
 void abandon() { *this=OrderRun{}; }
 OrderEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return OrderEvent::None;
  OrderEvent ev=OrderEvent::None;
  auto note=[&ev](OrderEvent e) {
   const bool weighty=e==OrderEvent::Met || e==OrderEvent::Missed || e==OrderEvent::CrossedOff || e==OrderEvent::Finished;
   if(ev!=OrderEvent::Finished && (ev==OrderEvent::None || weighty)) ev=e;
  };
  if(tick==0) note(OrderEvent::Begin);
  // A carrier who left puts the bowl down on his table.
  if(carrier>=0 && (humans&(1u<<static_cast<unsigned>(carrier)))==0) { carrier=-1; armed=false; serveTicks=0; }
  // An unattended bowl is taken up by the first human at his table.
  if(carrier<0) {
   for(unsigned i=0;i<12;i++) {
    if((humans&(1u<<i))==0) continue;
    if(orderTableDistance(walkers[i].x,walkers[i].z)<=kOrderTakeRadius) { carrier=static_cast<int>(i); armed=false; serveTicks=0; lastX=walkers[i].x; lastZ=walkers[i].z; restartTrip(); note(OrderEvent::Handed); break; }
   }
  }
  // The hall cooks the bowl.
  if(carrier>=0) {
   const auto& w=walkers[static_cast<std::size_t>(carrier)];
   if(orderAtLamp(w.x,w.z)) { temp=std::min(100.f,temp+kOrderHeatRate); trip.lamp=true; }
   else if(orderAtIce(w.x,w.z)) { temp=std::max(0.f,temp-kOrderHeatRate); trip.ice=true; }
   else temp+=(kOrderRoom-temp)*kOrderDrift;
   trip.lo=std::min(trip.lo,temp); trip.hi=std::max(trip.hi,temp);
   const float d=orderTableDistance(w.x,w.z);
   const bool still=std::hypot(w.x-lastX,w.z-lastZ)<kOrderStillStep;
   lastX=w.x; lastZ=w.z;
   if(d>=kOrderAwayRadius) armed=true;
   if(armed && d<=kOrderServeRadius && still) ++serveTicks; else serveTicks=0;
   if(armed && serveTicks>=kOrderServeDwell) {
    armed=false; serveTicks=0;
    if(req>=0) {
     const OrderReq r=current();
     if(orderMeets(r,temp,trip)) {
      results[static_cast<std::size_t>(req)]=1;
      if(static_cast<int>(r)<kOrderSane) ++saneMet; else ++oddMet;
      lastLine=kOrderReqMet[static_cast<std::size_t>(r)];
      req=-1; reqTicks=0; gapTicks=kOrderGapTicks;
      note(OrderEvent::Met);
     } else {
      lastLine=orderMissLine(r,temp,trip);
      note(OrderEvent::Missed);
     }
    }
    restartTrip();
   }
  } else temp+=(kOrderRoom-temp)*kOrderDrift;
  // The list.
  if(req>=0) {
   if(++reqTicks>=kOrderWindowTicks) {
    results[static_cast<std::size_t>(req)]=-1;
    req=-1; reqTicks=0; gapTicks=kOrderGapTicks;
    note(OrderEvent::CrossedOff);
   }
  } else if(gapTicks>0) --gapTicks;
  else if(nextReq<kOrderReqs) { req=nextReq++; reqTicks=0; note(OrderEvent::Read); }
  else { active=false; note(OrderEvent::Finished); }
  ++tick;
  return ev;
 }
};

// --- Lines. ---
inline std::string orderGoalText(const OrderRun& run) {
 if(!run.active) return "";
 std::string out="The Impossible Order: ";
 if(run.reading()) {
  out+="requirement "+std::to_string(run.req+1)+" of "+std::to_string(kOrderReqs)+". "+kOrderReqLines[static_cast<std::size_t>(run.current())];
  const int left=(kOrderWindowTicks-run.reqTicks+59)/60;
  out+=" ("+std::to_string(left)+" s before he crosses it off.)";
 } else if(run.tick<kOrderLeadTicks) out+="he unfolds the list.";
 else out+="he is writing something down.";
 out+=" The bowl is "+std::to_string(static_cast<int>(std::lround(run.temp)))+" degrees, "+orderTempWord(run.temp)+".";
 if(run.carrier<0) out+=" It is on his table.";
 else if(run.reading() && run.armed) out+=" Stop at his table to set it down.";
 return out;
}
inline std::string orderEventText(const OrderRun& run,OrderEvent ev) {
 switch(ev) {
  case OrderEvent::Begin: return "He unfolds the list. It has been folded many times. \"The heat lamp at the pass,\" he says, \"and the ice chest in the corner. Everything else is the room.\"";
  case OrderEvent::Read: return kOrderReqLines[static_cast<std::size_t>(run.current())];
  case OrderEvent::Handed: return "You take up his bowl.";
  case OrderEvent::Met: case OrderEvent::Missed: return run.lastLine;
  case OrderEvent::CrossedOff: return "He crosses it off. \"Next,\" he says, pleased, as if that had been the test.";
  default: return "";
 }
}
inline std::string orderFinishedText(const OrderRun& run) {
 std::string out="He folds the list. "+std::to_string(run.saneMet)+" of the sane requirements met, "+std::to_string(run.oddMet)+" of the impossible ones.";
 out+=orderEarnedOptionFor(true,run.saneMet,run.oddMet)<0?" Tell the cook at the counter, or sit with him again.":" Tell the cook at the counter.";
 return out;
}
inline std::string orderWaitingLine() {
 return "The Impossible Order: he is at the two-top in the middle of the Market's north half, with his list. Sit on the stool across from him to start.";
}
inline constexpr const char* kOrderLeftText="He looks up from the list. \"We were nearly somewhere,\" he says. Sit across from him again when you are ready for all of it.";

// --- The brief and debrief at the counter. ---
enum class OrderStage { Closed, Brief, Debrief };
enum class OrderOutcome { Open, Started, Resolved, Closed };
struct OrderModal {
 OrderStage stage{OrderStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1}; int attempts{};
 static constexpr int kMaxAttempts=3;
 bool canRetry() const { return attempts<kMaxAttempts; }
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=OrderStage::Closed; }
 void begin(OrderStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=OrderStage::Closed; requireRelease(); }
 OrderOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return OrderOutcome::Closed;
  constexpr int rows=2;
  selection=((selection%rows)+rows)%rows;
  if(back) { close(); deferredAt=clock; return OrderOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+rows)%rows; return OrderOutcome::Open; }
  if(!confirm) return OrderOutcome::Open;
  if(stage==OrderStage::Brief) {
   if(selection==0) { orderStart(log); close(); deferredAt=clock; return OrderOutcome::Started; }
   close(); deferredAt=clock; return OrderOutcome::Closed;
  }
  if(selection==0) {
   const int earned=orderEarnedOption(log);
   if(earned<0 && (canRetry() || !orderLogged(log))) return OrderOutcome::Open; // nothing to tell yet while sittings remain
   option=earned>=0?earned:2; return OrderOutcome::Resolved;
  }
  if(!canRetry() && orderLogged(log)) { close(); deferredAt=clock; return OrderOutcome::Closed; }
  orderStart(log); close(); deferredAt=clock; return OrderOutcome::Started;
 }
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[The Impossible Ramen Order] ";
  if(stage==OrderStage::Debrief) {
   const int earned=orderEarnedOption(log);
   if(!orderLogged(log)) out+="He is still at the two-top with his list. Sit on the stool across from him.\n";
   else {
    out+=std::to_string(orderSaneMet(log))+" of the sane requirements met, "+std::to_string(orderOddMet(log))+" of the impossible ones.";
    out+=earned==1?" The impossible ones, on the floor, literally."
     :earned==0?" A bowl that meets most of it."
     :" The philosopher at the next table has started taking notes.";
    out+="\n";
   }
   out+=std::string(selection==0?"> ":"  ")+"Tell the cook how it went"+std::string(earned<0 && (canRetry() || !orderLogged(log))?" (meet more of the list first)":earned<0?" (the philosopher has thoughts)":"")+"\n";
   out+=std::string(selection==1?"> ":"  ");
   if(!canRetry() && orderLogged(log)) out+="Not now (all 3 sittings used)";
   else out+=orderLogged(log)?"Sit with him again ("+std::to_string(kMaxAttempts-attempts)+" left)":"Go and sit with him";
   out+="\nLeft stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  out+="The cook puts his bowl in your hands. 'I give up,' she says. 'You try. It is all about how hot it is when it gets to him.'\n";
  out+="Sit on the stool across from him at the two-top in the Market's north half. The heat lamp at the counter's pass heats the bowl, the ice chest in the south-east corner cools it, and the room pulls it back toward the middle. Carry it out, bring it back and stop at his table. Some of the list is impossible. Some of the impossible can be done literally.\n";
  out+=std::string(selection==0?"> ":"  ")+"Sit with him\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};

inline bool validImpossibleOrder() {
 if(orderStepMask()!=3) return false;
 if((orderStepMask()&(kOrderFormatBit|kOrderSaneMask|kOrderOddMask))!=0) return false;
 if((kOrderSane<<kOrderSaneShift)>kOrderSaneMask || ((kOrderReqs-kOrderSane)<<kOrderOddShift)>kOrderOddMask) return false;
 if((kOrderSaneMask&kOrderOddMask)!=0 || ((kOrderSaneMask|kOrderOddMask)&kOrderFormatBit)!=0) return false;
 // The stool is in serving reach of his table; the lamp and the ice are
 // reachable (inside the walk bounds, the lamp south of the counter's
 // front) and out of serving reach; the bands are ordered and inside
 // what the hall can do.
 if(orderTableDistance(kOrderStoolX,kOrderStoolZ)>kOrderServeRadius) return false;
 if(kOrderAwayRadius<=kOrderServeRadius) return false;
 if(!(kOrderLampZ> -8.38f && std::abs(kOrderLampX)<2.95f)) return false;
 if(std::abs(kOrderIceX)>kWalkBoundX || std::abs(kOrderIceZ)>kWalkBoundZ) return false;
 if(orderTableDistance(kOrderLampX,kOrderLampZ)<=kOrderAwayRadius+kOrderLampRadius) return false;
 if(orderTableDistance(kOrderIceX,kOrderIceZ)<=kOrderAwayRadius+kOrderIceRadius) return false;
 if(!(kOrderCoolLo<kOrderCoolHi && kOrderCoolHi<kOrderWarmLo && kOrderWarmLo<kOrderWarmHi && kOrderWarmHi<kOrderFogLo && kOrderFogLo<kOrderFogHi && kOrderFogHi<=100.f && kOrderCoolLo>0.f)) return false;
 if(!(kOrderFrozen>0.f && kOrderScald<100.f && kOrderRoom-kOrderMargin>0.f && kOrderRoom+kOrderMargin<100.f)) return false;
 const QuestRecord* rec=questRecord(kOrderQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 for(int m=0;m<256;m++) {
  QuestLog log; log.marks[static_cast<std::size_t>(kOrderQuest)]=static_cast<std::uint8_t>(m);
  if((m&kOrderFormatBit)==0 && orderChainStep(log)!=0) return false;
 }
 return kOrderEarn>0 && kOrderEarn<=kOrderSane;
}
}

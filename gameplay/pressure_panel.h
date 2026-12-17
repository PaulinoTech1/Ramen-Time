#pragma once
// The Perfect Pressure (story quest 7), made playable: the tasting panel.
//
// Two engineers have modeled the optimal ramen and never tasted it. Their
// spreadsheet predicts that everyone in the Market will rate the bowl 97.
// They have set up a pressure cooker on a table in the middle of the hall
// and they would like a batch run to spec.
//
// Start the batch at their table. The cook runs for fifty seconds, and
// the gauge climbs the whole time, faster toward the end. Stand on the
// valve plate beside the cooker to let steam out. Keep the gauge between
// 55 and 80 and the engineers are happy; let it reach 100 and the seal
// blows, the batch is scrap and they start over (twice, and they pack up
// for the day).
//
// Their model never asked anyone. Walk past the cooker and you pick up a
// tasting spoon of the broth; take it to one of the five people they have
// put on their panel, spread around the hall's corners, and stand with
// them while they taste. Chef Geno is in the hall too. Every trip away is
// time the gauge climbs with nobody at the valve.
//
// The ending follows from the batch, never from a menu pick:
//  - Chef Geno tasted it: "Ask a chef to taste it" (option 2).
//  - otherwise 4 or more of the panel tasted it: "Add tasting data to the
//    objective" (option 0).
//  - otherwise nobody tasted it and the gauge held the band for most of
//    the cook: "Tell them the model is the achievement" (option 1).
//  - anything else: nothing to tell the cook yet; run another batch.
//    After three batches the engineers frame the spreadsheet anyway
//    (option 1).
// The cooker-tuning challenge that follows the choice, and the rewards it
// gates, are unchanged.
//
// Chain state lives in QuestLog.marks[7] (persisted in RTQUEST) only
// while the branch is live: bit 7 marks the format, the branch stage
// advanceParam (3) masks the step (1 = running a batch, 2 = logged), and
// bits 2..3 hold the earned ending plus one (0 = nothing earned). A byte
// without bit 7 reads as a fresh quest. The debrief clears the byte when
// it resolves the choice, because after the choice marks[7] means "the
// cooker challenge was scrapped" (session.h derivePressureChallenge-
// Pending). The batch itself is transient.
//
// Theme strand (docs/narrative/ramen_society.md): the quantitative bowl
// against the tasted one. The engineers and the panel are made up.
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
inline constexpr int kPanelQuest=7;
inline constexpr int kPanelFormatBit=0x80;
inline constexpr int kPanelEndShift=2, kPanelEndMask=0x0C;
// The engineers' table, in the open middle of the hall: clear of Mara
// (0, -2), Abernathy (-4, 2), Geno (-3, 4), the egg preacher (-3, 3.5),
// the debate floor (1.5, 2.25), the rain spouts (z -1) and the golden
// rematch disc (-5, -2).
inline constexpr float kPanelTableX=-1.2f, kPanelTableZ=0.8f;
inline constexpr float kPanelStartRadius=0.9f;  // stand this close to their table to start the batch
inline constexpr int kPanelStartDwell=45;
inline constexpr float kPanelSpoonRadius=1.0f;  // walking this close to the cooker picks up a tasting spoon
inline constexpr float kPanelValveX=kPanelTableX, kPanelValveZ=kPanelTableZ+0.95f, kPanelValveRadius=0.45f;
// The panel: five people the engineers seated around the hall's corners,
// each at least 3.3 from the golden rematch disc so tasting never starts
// a fight. Chef Geno stands where he always does.
struct PanelSeat { const char* name; float x, z; };
inline constexpr std::array<PanelSeat,5> kPanelSeats{{
 {"Wen",1.8f,0.0f},        // across the debate floor's west edge
 {"Theo",2.8f,4.4f},       // south-east, short of the WooBox
 {"Rosa",-6.2f,-5.0f},     // north-west, past the Listening bench
 {"Kasia",6.2f,-4.2f},     // north-east, past the customer and Auntie Lan's cart
 {"Mr. Dube",-6.0f,8.2f},  // south-west, by the front door
}};
inline constexpr float kPanelGenoX=-3.f, kPanelGenoZ=4.f; // worcester_npcs.h kNpcDefs Geno
inline constexpr float kPanelTasteRadius=1.0f;
inline constexpr int kPanelTasteTicks=90;       // standing with them while they taste
inline constexpr int kPanelGenoTicks=150;       // he says nothing for a long moment
inline constexpr int kPanelTastersNeeded=4;
// The gauge.
inline constexpr float kPanelStartPressure=40.f;
inline constexpr float kPanelBandLo=55.f, kPanelBandHi=80.f, kPanelWarn=90.f, kPanelBurst=100.f;
inline constexpr float kPanelRiseStart=0.07f, kPanelRiseEnd=0.15f; // per tick, rising over the cook
inline constexpr float kPanelVent=0.40f;        // per tick while someone stands on the valve plate
inline constexpr int kPanelCookTicks=3000;      // fifty seconds
inline constexpr int kPanelBurstsToEnd=2;
inline constexpr float kPanelModelShare=0.8f;   // the band held for this share of the cook, untasted, is the model's ending
inline constexpr int kPanelEndBeat=60;

inline int panelStepMask() {
 const QuestRecord* rec=questRecord(kPanelQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int panelMarks(const QuestLog& log) { return static_cast<int>(log.marks[static_cast<std::size_t>(kPanelQuest)]); }
inline int panelChainStep(const QuestLog& log) {
 const int m=panelMarks(log);
 if((m&kPanelFormatBit)==0) return 0;
 const int step=m&panelStepMask();
 return step<=2?step:0;
}
inline bool panelRunning(const QuestLog& log) { return panelChainStep(log)==1; }
inline bool panelLogged(const QuestLog& log) { return panelChainStep(log)==2; }
inline int panelEarnedOption(const QuestLog& log) { return panelLogged(log)?((panelMarks(log)&kPanelEndMask)>>kPanelEndShift)-1:-1; }
inline void panelStart(QuestLog& log) {
 log.marks[static_cast<std::size_t>(kPanelQuest)]=static_cast<std::uint8_t>(kPanelFormatBit|(1&panelStepMask()));
}
inline void panelRecord(QuestLog& log,int earned) {
 const int code=std::clamp(earned,-1,2)+1;
 log.marks[static_cast<std::size_t>(kPanelQuest)]=static_cast<std::uint8_t>(kPanelFormatBit|(2&panelStepMask())|(code<<kPanelEndShift));
}
inline int panelEarnedFor(bool genoTasted,int tasters,float bandShare,bool cooked) {
 if(!cooked) return -1;
 if(genoTasted) return 2;
 if(tasters>=kPanelTastersNeeded) return 0;
 if(tasters==0 && bandShare>=kPanelModelShare) return 1;
 return -1;
}
inline bool panelQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kPanelQuest)]==2 && log.choices[static_cast<std::size_t>(kPanelQuest)]==0;
}
inline bool panelAtTable(AreaId area,float x,float z) {
 return area==AreaId::Market && std::hypot(x-kPanelTableX,z-kPanelTableZ)<=kPanelStartRadius;
}
inline bool panelOnValve(float x,float z) { return std::hypot(x-kPanelValveX,z-kPanelValveZ)<=kPanelValveRadius; }
inline float panelRise(int cookTick) {
 const float t=std::clamp(static_cast<float>(cookTick)/static_cast<float>(kPanelCookTicks),0.f,1.f);
 return kPanelRiseStart+(kPanelRiseEnd-kPanelRiseStart)*t;
}

// --- The batch (transient). ---
enum class PanelEvent { None, Begin, Spoon, Tasted, GenoTasted, Warning, Burst, PackedUp, Cooked, Finished };
struct PanelRun {
 bool active{};
 int tick{};
 int cookTick{};
 float pressure{kPanelStartPressure};
 int bandTicks{};
 int bursts{};
 bool warned{};
 std::array<bool,12> spoon{};
 std::array<int,12> tasteWith{};   // who each player is standing with (seat index, 5 = Geno, -1 none)
 std::array<int,12> tasteTicks{};
 std::array<bool,5> tasted{};
 int tasters{};
 bool genoTasted{};
 int lastTasted{-1};
 bool cooked{};
 int endAt{-1};
 bool ventOpen{};
 float bandShare() const { return static_cast<float>(bandTicks)/static_cast<float>(kPanelCookTicks); }
 int earned() const { return panelEarnedFor(genoTasted,tasters,bandShare(),cooked); }
 void start() { *this=PanelRun{}; active=true; tasteWith.fill(-1); }
 void abandon() { *this=PanelRun{}; tasteWith.fill(-1); }
 void restartBatch() {
  cookTick=0; pressure=kPanelStartPressure; bandTicks=0; warned=false;
  spoon.fill(false); tasteWith.fill(-1); tasteTicks.fill(0); tasted.fill(false); tasters=0; genoTasted=false; lastTasted=-1;
 }
 PanelEvent step(const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return PanelEvent::None;
  PanelEvent ev=PanelEvent::None;
  auto note=[&ev](PanelEvent e) {
   const bool weighty=e==PanelEvent::Burst || e==PanelEvent::PackedUp || e==PanelEvent::Cooked || e==PanelEvent::Finished || e==PanelEvent::GenoTasted || e==PanelEvent::Tasted || e==PanelEvent::Warning;
   if(ev!=PanelEvent::Finished && (ev==PanelEvent::None || ev==PanelEvent::Spoon || weighty)) ev=e;
  };
  if(tick==0) note(PanelEvent::Begin);
  ++tick;
  if(cooked || bursts>=kPanelBurstsToEnd) {
   if(tick-endAt>=kPanelEndBeat) { active=false; note(PanelEvent::Finished); }
   return ev;
  }
  // The valve, the spoons and the tasting.
  ventOpen=false;
  for(unsigned i=0;i<12;i++) {
   if((humans&(1u<<i))==0) { tasteWith[i]=-1; tasteTicks[i]=0; continue; }
   const float x=walkers[i].x,z=walkers[i].z;
   if(panelOnValve(x,z)) ventOpen=true;
   if(!spoon[i] && std::hypot(x-kPanelTableX,z-kPanelTableZ)<=kPanelSpoonRadius) { spoon[i]=true; note(PanelEvent::Spoon); }
   int with=-1;
   if(spoon[i]) {
    for(int k=0;k<5 && with<0;k++) {
     const auto& s=kPanelSeats[static_cast<std::size_t>(k)];
     if(!tasted[static_cast<std::size_t>(k)] && std::hypot(x-s.x,z-s.z)<=kPanelTasteRadius) with=k;
    }
    if(with<0 && !genoTasted && std::hypot(x-kPanelGenoX,z-kPanelGenoZ)<=kPanelTasteRadius+0.2f) with=5;
   }
   if(with!=tasteWith[i]) { tasteWith[i]=with; tasteTicks[i]=0; }
   if(with<0) continue;
   if(++tasteTicks[i]>=(with==5?kPanelGenoTicks:kPanelTasteTicks)) {
    spoon[i]=false; tasteWith[i]=-1; tasteTicks[i]=0;
    if(with==5) { genoTasted=true; note(PanelEvent::GenoTasted); }
    else { tasted[static_cast<std::size_t>(with)]=true; ++tasters; lastTasted=with; note(PanelEvent::Tasted); }
   }
  }
  // The gauge.
  pressure+=ventOpen?-kPanelVent:panelRise(cookTick);
  pressure=std::max(pressure,20.f);
  if(pressure>=kPanelBandLo && pressure<=kPanelBandHi) ++bandTicks;
  if(pressure>=kPanelWarn && !warned) { warned=true; note(PanelEvent::Warning); }
  if(pressure<kPanelWarn-10.f) warned=false;
  if(pressure>=kPanelBurst) {
   ++bursts;
   if(bursts>=kPanelBurstsToEnd) { endAt=tick; note(PanelEvent::PackedUp); return ev; }
   restartBatch(); note(PanelEvent::Burst); return ev;
  }
  if(++cookTick>=kPanelCookTicks) { cooked=true; endAt=tick; note(PanelEvent::Cooked); }
  return ev;
 }
};

// --- Lines. ---
inline std::string panelGoalText(const PanelRun& run,int slot=0) {
 if(!run.active) return "";
 std::string out="The Perfect Pressure: ";
 if(run.bursts>=kPanelBurstsToEnd) return out+"the engineers are packing up.";
 if(run.cooked) return out+"the batch is done. The engineers are reading the gauge log.";
 const int left=std::max(0,(kPanelCookTicks-run.cookTick+59)/60);
 out+="gauge "+std::to_string(static_cast<int>(run.pressure))+" (keep it 55-80, the seal blows at 100), "+std::to_string(left)+" s of the cook left. ";
 out+=run.ventOpen?"Venting. ":"Stand on the valve plate to vent. ";
 out+=std::to_string(run.tasters)+" of the 5 on their panel have tasted it";
 out+=run.genoTasted?", and Chef Geno has.":".";
 const std::size_t s=static_cast<std::size_t>(std::clamp(slot,0,11));
 if(run.spoon[s]) out+=" You have a tasting spoon: take it to someone.";
 else out+=" Walk past the cooker to pick up a tasting spoon.";
 return out;
}
inline const char* panelTasteLine(int seat) {
 switch(seat) {
  case 0: return "Wen tastes it. \"It's fine,\" she says, in the voice people use for a dentist's waiting room. The model had her at 97. They write down 61.";
  case 1: return "Theo tastes it twice to be sure. \"It tastes like it was made by someone who has read about ramen.\" They write down 48, then underline it.";
  case 2: return "Rosa tastes it and asks for salt. The model has no column for salt. One of the engineers starts a new one.";
  case 3: return "Kasia tastes it and smiles politely, which is worse. They write down 55 and a note: 'polite'.";
  case 4: return "Mr. Dube tastes it and tells them about his mother's broth for a while. They do not know where to write any of it down, so they write all of it down.";
  default: return "";
 }
}
inline std::string panelEventText(const PanelRun& run,PanelEvent ev) {
 switch(ev) {
  case PanelEvent::Begin: return "The engineers start the batch. The gauge reads 40 and climbs. \"Fifty seconds,\" one says. \"Fifty-five to eighty. The model is very clear.\"";
  case PanelEvent::Spoon: return "You pick up a tasting spoon of the broth. Their panel is spread around the hall.";
  case PanelEvent::Tasted: return run.lastTasted>=0?panelTasteLine(run.lastTasted):"";
  case PanelEvent::GenoTasted: return "Chef Geno tastes it and says nothing for a long moment. Then he walks to their table and turns the heat down himself.";
  case PanelEvent::Warning: return "The gauge passes 90 and the lid starts to rattle. Somebody get to the valve.";
  case PanelEvent::Burst: return "The seal blows with a bang and a cloud of steam. The batch is scrap. The engineers sigh and start another.";
  case PanelEvent::PackedUp: return "The seal blows again. The engineers look at each other and start packing up for the day.";
  case PanelEvent::Cooked: return "The timer goes. The batch is done.";
  default: return "";
 }
}
inline std::string panelFinishedText(const PanelRun& run) {
 const int e=run.earned();
 if(e==2) return "Chef Geno is showing them the difference between a number and a bowl. Tell the cook at the counter.";
 if(e==0) return "The engineers have a new column of numbers that do not agree with the old ones. Tell the cook at the counter.";
 if(e==1) return "The gauge log is a perfect band. Nobody tasted it. The engineers are delighted. Tell the cook at the counter.";
 if(run.bursts>=kPanelBurstsToEnd) return "The engineers have packed up for the day. Run another batch, or tell the cook at the counter.";
 return "The batch is done, but nobody can say what it proved. Run another batch, or tell the cook at the counter.";
}
inline std::string panelWaitingLine() {
 return "The Perfect Pressure: the engineers' pressure cooker is on a table in the middle of the Market. Stand at their table to start a batch.";
}
inline constexpr const char* kPanelLeftText="You step away from the engineers' table. They turn the cooker off and wait. Come back when you are ready.";

// --- The brief and debrief at the counter. ---
enum class PanelStage { Closed, Brief, Debrief };
enum class PanelOutcome { Open, Started, Resolved, Closed };
struct PanelModal {
 PanelStage stage{PanelStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1}; int attempts{};
 static constexpr int kMaxAttempts=3;
 static constexpr int kFallback=1;
 bool canRetry() const { return attempts<kMaxAttempts; }
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=PanelStage::Closed; }
 void begin(PanelStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=PanelStage::Closed; requireRelease(); }
 PanelOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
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
  if(!open()) return PanelOutcome::Closed;
  constexpr int rows=2;
  selection=((selection%rows)+rows)%rows;
  if(back) { close(); deferredAt=clock; return PanelOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+rows)%rows; return PanelOutcome::Open; }
  if(!confirm) return PanelOutcome::Open;
  if(stage==PanelStage::Brief) {
   if(selection==0) { panelStart(log); close(); deferredAt=clock; return PanelOutcome::Started; }
   close(); deferredAt=clock; return PanelOutcome::Closed;
  }
  if(selection==0) {
   const int earned=panelEarnedOption(log);
   if(earned<0 && (canRetry() || !panelLogged(log))) return PanelOutcome::Open; // nothing to tell yet while batches remain
   option=earned>=0?earned:kFallback; return PanelOutcome::Resolved;
  }
  if(!canRetry() && panelLogged(log)) { close(); deferredAt=clock; return PanelOutcome::Closed; }
  panelStart(log); close(); deferredAt=clock; return PanelOutcome::Started;
 }
 std::string text(const std::array<const char*,3>& beats,const QuestLog& log) const {
  std::string out="[The Perfect Pressure] ";
  if(stage==PanelStage::Debrief) {
   const int earned=panelEarnedOption(log);
   if(!panelLogged(log)) out+="The engineers' cooker is still on their table in the middle of the Market. No batch has run.\n";
   else out+=std::string(earned==0?"Their panel tasted it. The numbers do not agree with the model."
    :earned==1?"The gauge held its band and nobody tasted it. The model is very pleased with itself."
    :earned==2?"Chef Geno tasted it, then turned their heat down himself."
    :"The batch proved nothing anyone can name.")+"\n";
   out+=std::string(selection==0?"> ":"  ")+"Tell the cook how it went"+std::string(earned<0 && (canRetry() || !panelLogged(log))?" (run a batch first)":earned<0?" (they frame the spreadsheet)":"")+"\n";
   out+=std::string(selection==1?"> ":"  ");
   if(!canRetry() && panelLogged(log)) out+="Not now (all 3 batches used)";
   else out+=panelLogged(log)?"Run another batch ("+std::to_string(kMaxAttempts-attempts)+" left)":"Go and run a batch";
   out+="\nLeft stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[2])+"\n";
  out+="The cook nods at the middle of the hall. 'They have set up their cooker out there and want a batch run to spec. Keep the gauge between 55 and 80 with the valve plate, or it blows.' She hands you a tasting spoon, then thinks better of it and hands you five. 'Their model never asked anybody. Their panel is spread around the hall. Geno is out there too.'\n";
  out+=std::string(selection==0?"> ":"  ")+"Run a batch\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};

inline bool validPressurePanel() {
 if(panelStepMask()!=3) return false;
 if((panelStepMask()&(kPanelFormatBit|kPanelEndMask))!=0) return false;
 if((3<<kPanelEndShift)!=kPanelEndMask) return false;
 // Every seat in the hall, clear of the rematch disc by more than the
 // tasting reach, and apart from each other and the table.
 for(const auto& s:kPanelSeats) {
  if(std::abs(s.x)>kWalkBoundX-0.5f || std::abs(s.z)>kWalkBoundZ-0.5f) return false;
  if(std::hypot(s.x+5.f,s.z+2.f)<2.f+kPanelTasteRadius+0.2f) return false;
  if(std::hypot(s.x-kPanelTableX,s.z-kPanelTableZ)<=kPanelSpoonRadius+kPanelTasteRadius) return false;
  if(std::hypot(s.x-kPanelGenoX,s.z-kPanelGenoZ)<=2.f*kPanelTasteRadius+0.2f) return false;
 }
 for(std::size_t a=0;a<kPanelSeats.size();a++) for(std::size_t b=a+1;b<kPanelSeats.size();b++)
  if(std::hypot(kPanelSeats[a].x-kPanelSeats[b].x,kPanelSeats[a].z-kPanelSeats[b].z)<=2.f*kPanelTasteRadius) return false;
 if(std::hypot(kPanelValveX-kPanelTableX,kPanelValveZ-kPanelTableZ)>kPanelSpoonRadius) return false; // the valve is by the cooker
 if(std::hypot(kPanelGenoX-kPanelTableX,kPanelGenoZ-kPanelTableZ)<=kPanelSpoonRadius+kPanelTasteRadius) return false;
 if(!(kPanelBandLo<kPanelBandHi && kPanelBandHi<kPanelWarn && kPanelWarn<kPanelBurst && kPanelStartPressure<kPanelBandLo)) return false;
 if(kPanelVent<=kPanelRiseEnd) return false;
 const QuestRecord* rec=questRecord(kPanelQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 for(int m=0;m<256;m++) {
  QuestLog log; log.marks[static_cast<std::size_t>(kPanelQuest)]=static_cast<std::uint8_t>(m);
  if((m&kPanelFormatBit)==0 && panelChainStep(log)!=0) return false;
 }
 return true;
}
}

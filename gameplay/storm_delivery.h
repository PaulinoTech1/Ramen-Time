#pragma once
// Noodles in the Storm (story quest 17), made playable. The riders at
// the counter are a pair of hands short. The player takes three bowls
// out into the storm and rides them to three doorways before they go
// cold. The bowls cool on one shared clock; a bowl that reaches its
// doorway before the clock runs out arrives hot. The ending follows
// from the ride, never from a menu pick:
//  - every bowl hot, ridden alone: "A successful delivery" (option 0);
//  - one or two bowls hot: "A partial success" (option 1);
//  - every bowl hot after rallying the neighbors: "A community
//    response" (option 2).
// The rally is the player's other way to take the run: a stop at the
// Market loading dock first, holding there while the neighbors gather
// umbrellas, after which the bowls cool at four fifths of the speed.
// The stop costs time on the same clock (the clock is the same either
// way), so the rally pays off on a long route and costs on a short one:
// a choice with a price, not a free bonus. A ride where every bowl goes cold records
// nothing: the riders ask again on the next counter visit.
//
// The doorways are real spots in districts the party has already
// visited and can reach from the Market without crossing a gate a
// living boss guards, farthest first (by hops). A party that has seen
// fewer than three such districts delivers the rest inside the Market,
// so the run is always finishable from wherever the campaign stands.
// The clock is sized from the planned route: its length through the
// gates at scooter speed, times 1.35, plus a fixed margin, so a scooter
// ride makes it with some room and a walk (half the speed) does not.
//
// Chain state lives in QuestLog.marks[17] (the per-quest scratch byte,
// persisted in RTQUEST): the branch stage advanceParam (3) masks the
// step (0 not ridden, 2 ridden), the result stage advanceParam (12)
// masks the earned option index. The ride itself is transient Session
// state, never saved: a game closed mid-ride simply offers the run
// again. The choice and the Rider's Tare reward flow through
// storyChoose, which guards against a second grant.
#include <algorithm>
#include <cmath>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include "arena.h"
#include "quest_records.h"
#include "quests.h"
#include "world.h"
#include "world_map.h"
namespace ramen {
inline constexpr int kStormQuest=17;
inline constexpr int kStormBowls=3;
// Clock sizing, in ticks (60 per second). See planStormRun: the clock
// is the planned route's scooter time times kStormSlackNum/Den, plus a
// fixed margin. A scooter ride makes it with some room; a walk (half
// the speed) does not.
inline constexpr float kStormScooterUnitsPerTick=0.12f; // world.h scooter speed
inline constexpr int kStormGateTicks=30;    // Confirm in the gate disc, the arrival cooldown
inline constexpr int kStormMarginTicks=4*60; // getting out the door and onto the scooter
inline constexpr int kStormSlackNum=27,kStormSlackDen=20; // 1.35x the scooter time
inline constexpr int kStormMinTicks=15*60;
inline constexpr int kStormMaxTicks=150*60;
inline constexpr float kStormDropRadius=1.4f;
inline constexpr float kStormRallyRadius=1.6f;
inline constexpr int kStormRallyHoldTicks=4*60;
// After the rally the bowls lose 4 ticks of heat for every 5 played.
inline constexpr int kStormRallyDrainNum=4,kStormRallyDrainDen=5;
inline constexpr int kStormMaxColdRuns=2;
struct StormSpot { AreaId area; float x,z; const char* who; };
// One doorway per outdoor district, indexed by AreaId. Each spot is
// off the main street line, at least 2.5 from every gate centre,
// boss trigger and district shop, and clear of every prop collider
// and deep-water rect (storm_delivery_tests pins the clearances and
// walks a player to every spot). Market and the Technocopia
// interiors carry area Count here: the Market uses its own spots,
// and the interiors never take a delivery.
inline constexpr std::array<StormSpot,kWorldAreas> kStormDistrictSpots{{
 {AreaId::Count,0.f,0.f,""},
 {AreaId::Canal,0.f,-7.f,"a flooded stairwell on Harding Street"},
 {AreaId::KelleySquare,-5.f,-7.f,"a third-floor walk-up off the square"},
 {AreaId::WorcesterCommon,-5.f,-7.f,"the night clerk behind City Hall"},
 {AreaId::PortlandStreet,1.f,-7.f,"a porch above the high-water line"},
 {AreaId::Count,0.f,0.f,""},
 {AreaId::Count,0.f,0.f,""},
 {AreaId::SouthbridgeStreet,5.f,7.f,"a diner cook stuck on a late shift"},
 {AreaId::NorwichStreet,-5.f,-6.f,"a film crew sheltering in a doorway"},
 {AreaId::QuinsigamondLake,-5.f,-6.f,"the boathouse on the high bank"},
 {AreaId::ShrewsburyStreet,-1.f,7.f,"a family under a red awning"},
 {AreaId::ElmPark,-5.f,-7.f,"the park keeper's shed"},
}};
inline constexpr std::array<StormSpot,kStormBowls> kStormMarketSpots{{
 {AreaId::Market,5.f,-7.f,"the fish stall at the back of the Market"},
 {AreaId::Market,-5.f,7.f,"the noodle porter's door by the south gate"},
 {AreaId::Market,-4.f,-7.f,"the tea seller's corner"},
}};
inline constexpr StormSpot kStormRallySpot{AreaId::Market,2.f,4.f,"the Market loading dock"};
// Chain encoding (QuestLog.marks[17]), read from the record's branch
// and result stage advanceParams. A missing record reads step 0.
inline int stormChainMask(bool result) {
 const QuestRecord* rec=questRecord(kStormQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,result?rec->dialogueHooks.resultStage:rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline int stormMaskShift(int mask) { int shift=0; while(mask!=0 && (mask&1)==0) { mask>>=1; ++shift; } return shift; }
inline int stormChainStep(const QuestLog& log) { return static_cast<int>(log.marks[kStormQuest]) & stormChainMask(false); }
inline bool stormRidden(const QuestLog& log) { return stormChainStep(log)==2; }
inline int stormEarnedOption(const QuestLog& log) {
 const int mask=stormChainMask(true);
 return (static_cast<int>(log.marks[kStormQuest]) & mask)>>stormMaskShift(mask);
}
inline void stormSetRidden(QuestLog& log,int option) {
 const int mask=stormChainMask(true);
 log.marks[kStormQuest]=static_cast<std::uint8_t>((2 & stormChainMask(false)) | ((option<<stormMaskShift(mask)) & mask));
}
inline void stormResetChain(QuestLog& log) { log.marks[kStormQuest]=0; }
// The encoding fits: step 2 and every option index (0..2) round-trip
// through the one scratch byte without overlap.
inline bool validStormQuest() {
 const int step=stormChainMask(false),result=stormChainMask(true);
 if(step!=3 || result!=12 || (step&result)!=0) return false;
 QuestLog log;
 for(int o=0;o<3;o++) { stormSetRidden(log,o); if(!stormRidden(log) || stormEarnedOption(log)!=o) return false; }
 const QuestRecord* rec=questRecord(kStormQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 return branch!=nullptr && branch->optionCount==3;
}
// A district takes a delivery when the party has visited it and the
// walk from the Market crosses no gate a living boss guards, on either
// side of any hop: the ride must never funnel the party into a fight.
inline bool stormAreaReachable(AreaId area,unsigned visited,const BossProgress& bosses) {
 if(!mapAreaValid(area) || area==AreaId::Market) return false;
 if(kStormDistrictSpots[static_cast<std::size_t>(area)].area!=area) return false;
 if((visited&(1u<<static_cast<unsigned>(area)))==0) return false;
 const auto route=objectiveRoute(AreaId::Market,area,bosses);
 if(route.path.size()<2 || route.usesGuardedHop) return false;
 for(std::size_t i=0;i+1<route.path.size();i++) if(hopArrivalGuard(route.path[i],route.path[i+1],bosses)!=BossId::Count) return false;
 return true;
}
inline int stormHops(AreaId from,AreaId to,const BossProgress& bosses) {
 if(from==to) return 0;
 const auto route=objectiveRoute(from,to,bosses);
 return route.path.size()>=2?static_cast<int>(route.path.size())-1:0;
}
struct StormPlan { std::array<StormSpot,kStormBowls> stops{}; int hops{}; int budgetTicks{}; float routeUnits{}; };
// The doorways (the farthest reachable districts first, the Market for the
// rest), ordered as a nearest-next tour from the Market, and the clock
// sized from that tour. The order is a suggestion the guide follows;
// any order delivers.
// Route length from a point in one area to a doorway: straight lines
// gate to gate along objectiveRoute's path, arriving at the opposite
// gate of each district. An estimate (props are walked around), used
// only to size the clock.
inline float stormGateX(const AreaDefinition& def,int side) { return side==-1?def.westGateX:side==1?def.eastGateX:0.f; }
inline float stormGateZ(const AreaDefinition& def,int side) { return side==-2?def.southGateZ:side==2?def.northGateZ:0.f; }
inline float stormLegLength(AreaId from,float fx,float fz,const StormSpot& to,const BossProgress& bosses) {
 const auto route=objectiveRoute(from,to.area,bosses);
 float length=0.f,x=fx,z=fz;
 for(std::size_t i=0;i+1<route.path.size();i++) {
  const int side=mapHopSide(route.path[i],route.path[i+1]);
  const auto& here=kAreas[static_cast<std::size_t>(route.path[i])];
  const auto& there=kAreas[static_cast<std::size_t>(route.path[i+1])];
  const float gx=stormGateX(here,side),gz=stormGateZ(here,side);
  length+=std::hypot(gx-x,gz-z);
  x=stormGateX(there,-side); z=stormGateZ(there,-side);
 }
 return length+std::hypot(to.x-x,to.z-z);
}
inline StormPlan planStormRun(unsigned visited,const BossProgress& bosses) {
 std::array<AreaId,kWorldAreas> candidates{}; int count=0;
 for(int a=0;a<kWorldAreas;a++) { const auto area=static_cast<AreaId>(a); if(stormAreaReachable(area,visited,bosses)) candidates[static_cast<std::size_t>(count++)]=area; }
 std::stable_sort(candidates.begin(),candidates.begin()+count,[&](AreaId l,AreaId r) { return stormHops(AreaId::Market,l,bosses)>stormHops(AreaId::Market,r,bosses); }); // farthest first: the storm reaches the edge of the city the party knows
 std::array<StormSpot,kStormBowls> chosen{}; int taken=0;
 for(int i=0;i<count && taken<kStormBowls;i++) chosen[static_cast<std::size_t>(taken++)]=kStormDistrictSpots[static_cast<std::size_t>(candidates[static_cast<std::size_t>(i)])];
 for(int m=0;taken<kStormBowls;m++) chosen[static_cast<std::size_t>(taken++)]=kStormMarketSpots[static_cast<std::size_t>(m)];
 StormPlan plan;
 std::array<bool,kStormBowls> used{};
 AreaId at=AreaId::Market;
 for(int k=0;k<kStormBowls;k++) {
  int best=-1,bestHops=1<<20;
  for(int i=0;i<kStormBowls;i++) {
   if(used[static_cast<std::size_t>(i)]) continue;
   const int h=stormHops(at,chosen[static_cast<std::size_t>(i)].area,bosses);
   if(h<bestHops) { bestHops=h; best=i; }
  }
  used[static_cast<std::size_t>(best)]=true;
  plan.stops[static_cast<std::size_t>(k)]=chosen[static_cast<std::size_t>(best)];
  plan.hops+=bestHops; at=chosen[static_cast<std::size_t>(best)].area;
 }
 float length=0.f; AreaId from=AreaId::Market; float x=0.f,z=0.f;
 for(const auto& stop:plan.stops) { length+=stormLegLength(from,x,z,stop,bosses); from=stop.area; x=stop.x; z=stop.z; }
 plan.routeUnits=length;
 const int scooter=static_cast<int>(std::ceil(length/kStormScooterUnitsPerTick))+plan.hops*kStormGateTicks;
 const int ticks=scooter*kStormSlackNum/kStormSlackDen+kStormMarginTicks;
 plan.budgetTicks=std::clamp(ticks,kStormMinTicks,kStormMaxTicks);
 return plan;
}
enum class StormEvent { None, Rallied, Delivered, Finished };
// The ride (transient, never saved).
struct StormRun {
 bool active{}; bool rally{}; bool rallied{}; int rallyTicks{};
 std::array<StormSpot,kStormBowls> stops{};
 std::array<bool,kStormBowls> delivered{};
 int budgetTicks{}; int ticksLeft{}; int drainAcc{};
 int lastDelivered{-1};
 void start(const StormPlan& plan,bool withRally) {
  *this=StormRun{}; active=true; rally=withRally; stops=plan.stops; budgetTicks=plan.budgetTicks; ticksLeft=plan.budgetTicks;
 }
 int deliveredCount() const { int n=0; for(bool d:delivered) n+=d?1:0; return n; }
 bool allDelivered() const { return deliveredCount()==kStormBowls; }
 bool rallyPending() const { return active && rally && !rallied; }
 int secondsLeft() const { return (std::max(0,ticksLeft)+59)/60; }
 // The next doorway the guide names: the rally first when chosen and
 // not yet done, then the first undelivered stop in tour order.
 const StormSpot* nextStop() const {
  if(!active) return nullptr;
  if(rallyPending()) return &kStormRallySpot;
  for(int i=0;i<kStormBowls;i++) if(!delivered[static_cast<std::size_t>(i)]) return &stops[static_cast<std::size_t>(i)];
  return nullptr;
 }
 // The earned option: 0 every bowl hot alone, 2 every bowl hot after
 // the rally, 1 some hot, -1 none (nothing recorded; ride again).
 int outcome() const {
  const int n=deliveredCount();
  if(n==kStormBowls) return rallied?2:0;
  return n>0?1:-1;
 }
 // One played tick. humans masks the present, non-companion slots; a
 // companion never makes a delivery for the party. The clock runs
 // first, so a bowl that arrives on the tick the clock empties is
 // cold.
 StormEvent step(AreaId area,const std::array<WorldWalker,12>& walkers,unsigned humans) {
  if(!active) return StormEvent::None;
  if(rallied) { drainAcc+=kStormRallyDrainNum; while(drainAcc>=kStormRallyDrainDen) { drainAcc-=kStormRallyDrainDen; --ticksLeft; } }
  else --ticksLeft;
  if(ticksLeft<=0) { ticksLeft=0; active=false; return StormEvent::Finished; }
  auto near=[&](const StormSpot& s,float radius) {
   if(s.area!=area) return false;
   for(unsigned i=0;i<12;i++) {
    if((humans&(1u<<i))==0) continue;
    const float dx=walkers[i].x-s.x,dz=walkers[i].z-s.z;
    if(dx*dx+dz*dz<=radius*radius) return true;
   }
   return false;
  };
  if(rallyPending()) {
   if(near(kStormRallySpot,kStormRallyRadius)) { if(++rallyTicks>=kStormRallyHoldTicks) { rallied=true; return StormEvent::Rallied; } }
   else rallyTicks=0;
  }
  for(int i=0;i<kStormBowls;i++) {
   if(delivered[static_cast<std::size_t>(i)] || !near(stops[static_cast<std::size_t>(i)],kStormDropRadius)) continue;
   delivered[static_cast<std::size_t>(i)]=true; lastDelivered=i;
   if(allDelivered()) { active=false; return StormEvent::Finished; }
   return StormEvent::Delivered;
  }
  return StormEvent::None;
 }
 // Ends the ride early (the party went back to the counter): the bowls
 // still out go cold, the delivered ones count.
 void abandon() { active=false; ticksLeft=0; }
};
inline std::string stormClock(int seconds) {
 char buf[16]; std::snprintf(buf,sizeof buf,"%d:%02d",std::max(0,seconds)/60,std::max(0,seconds)%60); return buf;
}
inline const char* stormOutcomeLine(int option) {
 if(option==0) return "Every bowl arrived hot.";
 if(option==2) return "The neighbors carried the bowls with you, and every one arrived hot.";
 return "Some bowls arrived hot. The rest went cold in the flood.";
}
enum class StormStage { Closed, Brief, Debrief };
enum class StormOutcome { Open, RunRequested, Resolved, Closed };
// The counter modal: the brief before the ride, the debrief after it.
struct StormModal {
 StormStage stage{StormStage::Closed};
 int selection{};
 int option{-1}; // earned option (for Resolved)
 int deferredAt{-1}; // visit the player deferred on; not re-offered until the next visit
 bool startRun{false}; // the player took the run; the caller closes the counter and starts the ride
 bool rallyChosen{false};
 bool lastRideCold{false}; // the last ride ended with every bowl cold (brief says so)
 int coldRuns{};           // 2 completely cold runs fails the delivery quest
 int plannedSeconds{}; // the clock the ride would start with; the Session refreshes it from the plan
 std::array<bool,12> confirmHeld{}, navHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 bool open() const { return stage!=StormStage::Closed; }
 void begin(StormStage s) { stage=s; selection=0; option=-1; startRun=false; requireRelease(); }
 void close() { stage=StormStage::Closed; startRun=false; requireRelease(); }
 int optionCount() const { return stage==StormStage::Brief?3:2; }
 StormOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,const QuestLog& log,int hostSlot=-1) {
  bool confirm=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; continue; } // joiner rule: a slot that joins holding Confirm must release first
   const bool down=in[i].interact || in[i].fire;
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(stage!=StormStage::Brief && stage!=StormStage::Debrief) { close(); return StormOutcome::Closed; } // Closed or a corrupt stage
  const int count=optionCount();
  selection=((selection%count)+count)%count; // a corrupt selection wraps into the shown lines
  if(nav!=0) { selection=(selection+nav+count)%count; return StormOutcome::Open; } // nav and Confirm on one tick moves only: never decide a line scrolled to unread
  if(!confirm) return StormOutcome::Open;
  if(stage==StormStage::Brief) {
   if(selection==0 || selection==1) { rallyChosen=selection==1; close(); startRun=true; return StormOutcome::RunRequested; }
   close(); deferredAt=clock; return StormOutcome::Closed;
  }
  if(selection==0 && stormRidden(log)) { option=stormEarnedOption(log); return StormOutcome::Resolved; }
  close(); deferredAt=clock; return StormOutcome::Closed;
 }
 // Modal text. beats are the two authored beats. A Closed
 // modal renders the brief, so the text is right from the first frame
 // the branch is pending, before begin().
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[Noodles in the Storm] ";
  if(stage==StormStage::Debrief) {
   out+="You are back from the storm. ";
   out+=stormOutcomeLine(stormEarnedOption(log));
   out+="\n";
   out+=std::string(selection==0?"> ":"  ")+"Tell the riders how the night went\n";
   out+=std::string(selection==1?"> ":"  ")+"Not now\n";
   out+="Left stick up/down: choose | Cross/R1: decide.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  if(lastRideCold) out+="Final chance ("+std::to_string(coldRuns)+"/"+std::to_string(kStormMaxColdRuns)+" cold runs): if every bowl goes cold again, the delivery fails!\n";
  out+="They are a pair of hands short: three bowls, three doorways across the flooded city, and the bowls go cold in "+stormClock(plannedSeconds)+". Every bowl that arrives in time arrives hot. Ride your scooter (Dodge outdoors).\n";
  out+="Rally the neighbors first: hold at the Market loading dock while they gather umbrellas. After that the bowls cool a fifth slower, but the stop runs on the same clock.\n";
  out+=std::string(selection==0?"> ":"  ")+"Ride the bowls out yourself\n";
  out+=std::string(selection==1?"> ":"  ")+"Rally the neighbors first\n";
  out+=std::string(selection==2?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide.";
  return out;
 }
};
}

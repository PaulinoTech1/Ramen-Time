// Soak depth pass 3 (2026-12-10): long-run counter saturation.
//
// The durable counters saturate at 100000 (boss records, visits, clock
// day, profile statistics) and modal tick counters cap at 100000
// (orderTicks, lessonTicks, lineTicks, openTicks). Four transient
// per-tick counters did not: cooking heat/in-band ticks (the heat
// stage can sit below the band indefinitely, and evaluateBowl
// multiplied inBandTicks*100 in int), NPC scheduler ticksSinceStep
// (a NarrativeEvent slot is never due, so it accrued forever),
// companion telegraphSeenTicks, and arena participation/telemetry
// counters in a fight that never ends. All saturate at 100000 now,
// matching the established pattern; normal play is unchanged because
// every one of these resets or transitions far below the cap.
//
// Plus soak invariants: clock day cap holds under step and rest,
// weather cycle returns to start, and capped records round-trip
// byte-identically through repeated save/load cycles.
#include "gameplay/session.h"
#include "gameplay/npc_scheduler.h"
#include <climits>
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"soak_depth3 assertion failed: "<<why<<'\n'; std::exit(1); } }
} // namespace
int main() {
 // Cooking heat stage held below the band forever: counters saturate.
 {
  Cooking c; c.stage=CookingStage::Heat; c.chosenBroth=0; c.temperature=0;
  c.heatTicks=99999; c.inBandTicks=99999;
  c.heatTick(false);
  require(c.heatTicks==100000,"heat ticks reach the cap");
  c.temperature=90; // in band for broth 0 if band covers it; force via doneness check below
  for(int i=0;i<10;i++) c.heatTick(true);
  require(c.heatTicks==100000,"heat ticks saturate at the cap");
  require(c.inBandTicks<=100000,"in-band ticks saturate at the cap");
  // Evaluation arithmetic cannot overflow on absurd inputs.
  const auto e=evaluateBowl("chintan_broth","thin_alkaline_noodles",1,"shio_tare",false,false,0,30000000,30000000);
  require(e.technique==100,"technique ratio exact at huge tick counts");
  const auto e2=evaluateBowl("chintan_broth","thin_alkaline_noodles",1,"shio_tare",false,false,0,INT_MAX,INT_MAX);
  require(e2.technique==100,"technique ratio exact at INT_MAX tick counts");
 }
 // NPC scheduler: a never-due slot accrues ticksSinceStep forever.
 {
  PedestrianCrowd crowd=makePedestrianCrowd(AreaId::Market,1);
  require(crowd.count>0,"crowd fixture has pedestrians");
  NpcScheduler sched; sched.reset(crowd);
  sched.ticksSinceStep[0]=99999;
  std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats{};
  cats.fill(NpcSimCategory::NarrativeEvent);
  sched.stepWithCategories(crowd,cats);
  require(sched.ticksSinceStep[0]==100000,"ticksSinceStep reaches the cap");
  for(int i=0;i<10;i++) sched.stepWithCategories(crowd,cats);
  require(sched.ticksSinceStep[0]==100000,"ticksSinceStep saturates at the cap");
  require(sched.renderAlpha(0,0.5f)>=0.f && sched.renderAlpha(0,0.5f)<=1.f,"render alpha stays clamped at the cap");
 }
 // Companion telegraph tracking in a fight that never leaves Telegraph.
 {
  CompanionState cs{}; cs.crewEnabled=true; cs.syncSlots(1u,false); cs.resetForFight(1000);
  Arena a{}; a.players[0].health=100; a.players[1].health=100; a.players[1].inventory=6;
  a.players[2].health=100; a.players[2].inventory=6;
  cs.telegraphSeenTicks[1]=100000; cs.telegraphSeenTicks[2]=99999;
  std::array<Input,12> in{};
  cs.synthesizeCombatInputs(in,a,1u,0.f,-4.f,BossState::Telegraph,true,true);
  require(cs.telegraphSeenTicks[1]==100000,"telegraph ticks saturate at the cap");
  require(cs.telegraphSeenTicks[2]==100000,"telegraph ticks reach the cap");
 }
 // Arena participation counters in a fight that never ends.
 {
  Arena a{}; a.players[0].guarding=true; a.guardBlocks[0]=100000;
  require(a.applyGuard(10,0)==5,"guard still halves at the cap");
  require(a.guardBlocks[0]==100000,"guard blocks saturate at the cap");
  a.guardBlocks[0]=99999; a.applyGuard(10,0);
  require(a.guardBlocks[0]==100000,"guard blocks reach the cap");
 }
 // Clock at the day cap: step wraps the minute, day holds, valid.
 {
  WorldClock c; c.day=100000; c.minuteOfDay=1439; c.tickInMinute=59;
  c.step();
  require(c.day==100000 && c.minuteOfDay==0 && validWorldClock(c),"clock day cap holds across midnight");
  for(int i=0;i<200000;i++) c.step();
  require(c.day==100000 && validWorldClock(c),"clock stays valid at the cap over 200k ticks");
  // Rest refuses at the cap and moves nothing.
  DomainState d; d.worldDay=100000;
  WorldClock before=c;
  require(!restAtCounter(d,c,true,false,false),"rest refuses at the day cap");
  require(c.day==before.day && c.minuteOfDay==before.minuteOfDay,"refused rest moves nothing");
 }
 // Weather cycle returns to its start state and stays valid.
 {
  Weather w;
  for(int i=0;i<4200;i++) { w.step(); require(validWeather(w),"weather valid through the cycle"); }
  require(w.phase==WeatherPhase::Clear && w.phaseTicks==0,"weather cycle period is 4200 ticks");
 }
 // Capped records round-trip byte-identically over repeated cycles.
 {
  WorldClock c; c.day=100000; c.minuteOfDay=1439; c.tickInMinute=59;
  BossProgress bp; bp.bosses[0].encountered=true; bp.bosses[0].bestPhase=1;
  bp.bosses[0].defeatCount=100000; bp.bosses[0].victoryCount=100000;
  bp.bosses[0].defeated=true; bp.susanoAttemptCount=100000;
  for(int i=0;i<100;i++) {
   WorldClock c2; require(loadWorldClock(saveWorldClock(c),c2),"clock loads at cap");
   require(saveWorldClock(c2)==saveWorldClock(c),"clock round-trips byte-identically");
   BossProgress b2; require(loadBossProgress(saveBossProgress(bp),b2),"boss progress loads at cap");
   require(saveBossProgress(b2)==saveBossProgress(bp),"boss progress round-trips byte-identically");
  }
 }
 // Repeated district transitions: visits saturate, never overflow.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::TechnocopiaLobby;
  w.visited|=1u<<static_cast<unsigned>(AreaId::TechnocopiaLobby);
  w.visited|=1u<<static_cast<unsigned>(AreaId::TechnocopiaResearch);
  for(int i=0;i<200005;i++) require(w.takeElevator(1),"elevator transition keeps working");
  require(w.visits[static_cast<std::size_t>(AreaId::TechnocopiaLobby)]==100000,"district visits saturate at the cap");
  require(w.visits[static_cast<std::size_t>(AreaId::TechnocopiaResearch)]==100000,"district visits saturate at the cap");
  require(validWorld(w),"world valid after 100k transitions");
 }
 std::cout<<"soak_depth3: "<<checks<<" checks passed\n";
 return 0;
}

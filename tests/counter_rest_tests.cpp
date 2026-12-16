// A9 Rest path: Rest until morning is a counter action reachable by
// controller through the existing meal.step path. The player moves the
// counter cursor to the last action and confirms; the rest itself is the
// existing restUntilMorning (one day forward, 08:00, Domain day in
// lockstep) and is unchanged. Rest never closes the counter, never
// touches tickets, fullness, or trays, and a held Confirm rests exactly
// once. Existing action indices are unchanged: Rest is appended after
// Antidote.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void atCounter(Session& s) {
 s.fortune.page=3; s.opening=MarketOpening::afterOrder();
 s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open();
 s.clock.minuteOfDay=600; s.clock.tickInMinute=0;
 for(int t=0;t<25;t++) s.step(idle(),1);
 require(s.meal.counterOpen,"the counter is open");
}
static void navUp(Session& s) { auto in=idle(); in[0].z=-1.f; s.step(in,1); s.step(idle(),1); }
static void navDown(Session& s) { auto in=idle(); in[0].z=1.f; s.step(in,1); s.step(idle(),1); }
static void confirm(Session& s) { auto in=idle(); in[0].fire=true; s.step(in,1); s.step(idle(),1); }
int main() {
 // --- The last counter action rests until morning. ---
 {
  HEAP_SESSION(s); atCounter(s);
  const int day0=s.clock.day,tickets0=s.meal.diners[0].tickets,fullness0=s.meal.diners[0].fullness;
  navUp(s);
  require(s.meal.diners[0].cursor==kCounterActions-1,"one upward nav wraps to the last counter action");
  confirm(s);
  require(s.clock.day==day0+1 && s.clock.minuteOfDay==480,"confirming the last action rests to 08:00 the next day");
  require(s.meal.counterOpen,"rest leaves the counter open");
  require(s.meal.diners[0].tickets==tickets0 && s.meal.diners[0].fullness==fullness0 && s.meal.diners[0].trayCount()==0,"rest touches no tickets, fullness, or tray");
 }
 // --- A held Confirm rests exactly once. ---
 {
  HEAP_SESSION(s); atCounter(s);
  const int day0=s.clock.day;
  navUp(s);
  auto held=idle(); held[0].fire=true;
  for(int t=0;t<5;t++) s.step(held,1);
  require(s.clock.day==day0+1,"a held Confirm rests once, never repeatedly");
 }
 // --- The counter stays usable after a rest. ---
 {
  HEAP_SESSION(s); atCounter(s);
  navUp(s); confirm(s);
  require(s.clock.day>=1 && s.clock.minuteOfDay==480,"the rest landed");
  navDown(s);
  require(s.meal.diners[0].cursor==0,"one downward nav from the last action wraps to the first");
  const int tickets0=s.meal.diners[0].tickets;
  confirm(s);
  require(s.meal.diners[0].tray[0]==0 && s.meal.diners[0].tickets==tickets0-1,"ordering still works after a rest (eaten at once)");
 }
 // --- Existing action indices are unchanged by the append. ---
 {
  require(kActionEatMissBase==kFoodCount && kActionFightAgain==kActionEatMissBase+kMissMenuCount && kActionLeave==kActionFightAgain+1,"Miss actions sit after the Kuru orders (46c833ce removed the separate Eat block); Fight Again and Leave follow");
  require(kActionAntidote==kActionFightAgain+5,"Antidote follows Talk and Festival");
  Restaurant r;
  for(int a=0;a<kCounterActions;a++) require(!actionLabel(r.diners[0],a).empty(),"every counter action has a label");
 }
 // --- The Rest action by symbol: index, label, hint, and Domain charge. ---
 {
  require(kActionRest==kActionFightAgain+6 && kCounterActions==kFoodCount+kMissMenuCount+7 && kActionRest==kCounterActions-1,"Rest is the last action after Antidote");
  Restaurant r;
  require(actionLabel(r.diners[0],kActionRest).find("Rest until morning")!=std::string::npos,"the Rest label names the action");
  CounterAction out=CounterAction::None;
  const int tickets0=r.diners[0].tickets,fullness0=r.diners[0].fullness;
  require(r.act(0,kActionRest,out)==MealResult::None && out==CounterAction::Rest,"act maps the Rest cursor to the Rest action");
  require(r.diners[0].tickets==tickets0 && r.diners[0].fullness==fullness0 && r.diners[0].trayCount()==0,"the Rest action itself moves no Diner state");
  HEAP_SESSION(s); atCounter(s);
  s.meal.diners[0].cursor=kActionRest;
  require(s.counterMenuHint(0).find("Rest until morning")!=std::string::npos,"the counter hint names Rest on the Rest cursor");
 }
 // --- Rest through the counter restores the Domain charge for the new day. ---
 {
  HEAP_SESSION(s); atCounter(s);
  s.clock.day=1; s.domain.worldDay=1; s.domain.domainUnlocked=true;
  s.domain.domainChargeAvailable=false; s.domain.domainLastSpentDay=0;
  navUp(s);
  require(s.meal.diners[0].cursor==kActionRest,"the last action is Rest");
  confirm(s);
  require(s.clock.day==2 && s.clock.minuteOfDay==480,"the rest advances to the next morning");
  require(s.domain.worldDay==2 && s.domain.domainChargeAvailable,"the rest restores the Domain charge in lockstep with the clock");
 }
 std::cout<<"counter-rest checks="<<checks<<" PASS\n"; return 0;
}

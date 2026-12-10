// Weather and time-of-day refinement (autonomous run 2026-12-09):
// the city at different hours. Arrival-banner living events match the
// sky at every hour, the time-of-day tint is continuous across
// midnight, the weather line names ground wetness citywide (not the
// Market courtyard floor), and a roster NPC who is away by schedule
// says so at their spot with the hour they return, instead of the
// talk prompt silently vanishing.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/atmosphere.h"
#include "gameplay/living_events.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
 s.step(idle(),presence);
}
int main() {
 // Living events: 5 areas x 24 hours. Every hour has a banner line,
 // and deep-night hours never describe daytime activity.
 const AreaId eventAreas[]={AreaId::PortlandStreet,AreaId::ShrewsburyStreet,AreaId::ElmPark,AreaId::WorcesterCommon,AreaId::QuinsigamondLake};
 for(const AreaId area:eventAreas) {
  for(int hour=0;hour<24;hour++) {
   const auto ev=evaluateLivingEvent(area,hour*60);
   require(ev.active,"every event area has a living event at every hour");
   require(ev.title[0]!='\0' && ev.description[0]!='\0',"living event title and description are never empty");
   if(hour<5) {
    const std::string title=ev.title, desc=ev.description;
    require(!has(title,"Regatta") && !has(desc,"Rowing shells"),"no regatta sprint in the deep night");
    require(!has(desc,"walk their dogs"),"no dog walkers in the deep night");
    require(!has(title,"Busker") && !has(title,"Commuter"),"no busker or commuter rush in the deep night");
    require(!has(title,"Delivery"),"no noodle delivery in the deep night");
   }
  }
 }
 // Daytime anchors stay: the authored day events still fire by day.
 require(has(evaluateLivingEvent(AreaId::PortlandStreet,8*60).title,"Commuter"),"morning commuter rush stays");
 require(has(evaluateLivingEvent(AreaId::ShrewsburyStreet,19*60).title,"Lantern"),"evening lantern walk stays");
 require(has(evaluateLivingEvent(AreaId::ElmPark,12*60).title,"Bridge"),"midday bridge breeze stays");
 require(has(evaluateLivingEvent(AreaId::WorcesterCommon,12*60).title,"Fountain"),"midday fountain bell stays");
 require(has(evaluateLivingEvent(AreaId::QuinsigamondLake,12*60).title,"Regatta"),"midday regatta stays");
 // Night lines are their own scenes, distinct from the day titles.
 require(std::string(evaluateLivingEvent(AreaId::QuinsigamondLake,3*60).title)!=evaluateLivingEvent(AreaId::QuinsigamondLake,12*60).title,"lake night event differs from the regatta");
 require(std::string(evaluateLivingEvent(AreaId::ElmPark,3*60).title)!=evaluateLivingEvent(AreaId::ElmPark,12*60).title,"Elm Park night event differs from the bridge breeze");
 require(std::string(evaluateLivingEvent(AreaId::WorcesterCommon,3*60).title)!=evaluateLivingEvent(AreaId::WorcesterCommon,12*60).title,"Common night event differs from the fountain bell");
 require(std::string(evaluateLivingEvent(AreaId::PortlandStreet,3*60).title)!=evaluateLivingEvent(AreaId::PortlandStreet,15*60).title,"Portland night event differs from the busker");

 // Time-of-day tint: continuous across the whole day, midnight wrap
 // included. No brightness or channel jump at 00:00.
 for(int minute=0;minute<1440;minute++) {
  const auto a=timeOfDayTint(minute);
  const auto b=timeOfDayTint((minute+1)%1440);
  require(std::fabs(a.tint.r-b.tint.r)<0.02f && std::fabs(a.tint.g-b.tint.g)<0.02f &&
          std::fabs(a.tint.b-b.tint.b)<0.02f && std::fabs(a.brightness-b.brightness)<0.02f,
          "tint and brightness move smoothly minute to minute, across midnight too");
 }

 // Weather line: shown in every outdoor district, so it names ground
 // wetness, not the Market courtyard's exposed floor.
 {
  Weather rain; rain.phase=WeatherPhase::Rain; rain.wetness=500;
  const std::string text=weatherText(rain);
  require(has(text,"Ground wetness 50%"),"weather line names ground wetness");
  require(!has(text,"Exposed floor"),"weather line does not name the Market floor citywide");
 }

 // Roster schedule helpers: presence by hour and the away line.
 for(const auto& def:kNpcDefs) {
  for(int hour=0;hour<24;hour++) {
   require(npcPresentAtHour(def,hour)==(hour>=def.startHour && hour<def.endHour),"roster presence follows the authored window");
  }
  const std::string away=npcAwayLine(def);
  require(has(away,def.name) && has(away,"is away. Back at "),"away line names the NPC and the return hour");
 }
 require(has(npcAwayLine(npcDef(NpcId::KindEmployee)),"Back at 08:00"),"Mara returns at 08:00");
 require(npcPresentAtHour(npcDef(NpcId::Geno),3),"Geno is present at 3 AM");
 for(const auto& def:kSouthbridgeNpcDefs) {
  for(int hour=0;hour<24;hour++) {
   require(southbridgeNpcPresentAtHour(def,hour)==(hour>=def.startHour && hour<def.endHour),"Southbridge presence follows the authored window");
  }
  require(has(southbridgeNpcAwayLine(def),"is away. Back at "),"Southbridge away line names the return hour");
 }
 require(has(southbridgeNpcAwayLine(southbridgeNpcDef(SouthbridgeNpcId::TomasLineCook)),"Back at 11:00"),"Tomas returns at 11:00");

 // Session wiring: standing at Mara's spot at 23:00, the guide says
 // she is away and when she returns; it never offers the talk press.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.clock.minuteOfDay=23*60;
  s.world.walkers[0]={0.f,-0.5f};
  s.step(idle(),1);
  const std::string text=s.explorationGuideText(1);
  require(has(text,"Mara (Kind Employee) is not here now. Back tomorrow at 08:00."),"guide names Mara's absence and return hour at night");
  require(!has(text,"Press Confirm to talk to Mara"),"no talk press offered for an absent NPC");
 }
 // By day the same spot offers the talk press and no away line.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.clock.minuteOfDay=12*60;
  s.world.walkers[0]={0.f,-0.5f};
  s.step(idle(),1);
  const std::string text=s.explorationGuideText(1);
  require(has(text,"Press Confirm to talk to Mara"),"talk press offered while Mara is present");
  require(!has(text,"Mara (Kind Employee) is not here now"),"no away line while Mara is present");
 }
 // Southbridge wiring: Tomas at 20:00 is away until his 11:00 break.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  s.clock.minuteOfDay=20*60;
  s.world.walkers[0]={-4.f,1.f};
  s.step(idle(),1);
  const std::string text=s.explorationGuideText(1);
  require(has(text,"Tomas (Vance's line cook, on break) is not here now. Back tomorrow at 11:00."),"guide names Tomas's absence and return hour");
 }
 std::cout<<"weather_time: "<<checks<<" checks passed\n";
}

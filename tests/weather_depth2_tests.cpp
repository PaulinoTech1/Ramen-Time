// Weather depth pass 2 (2026-12-09): forecast legibility and honest
// effect statements. On main no surface stated the next weather change
// or when it lands: pause showed the phase only, the guide clock line
// carried no weather, and the counter weather line was always blank
// (the JNI gate returned "" whenever the counter was open), so the
// intensity, wetness, and cosmetic/no-traction statement in
// weatherText were displayed nowhere. These checks pin the forecast
// derivation, the guide clock line outdoors, the full weather text,
// and the removal of the caller-less districtAtmosphereNote (its
// late-night line claimed wet brick even when dry).
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/living_chatter.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* sub) { return s.find(sub)!=std::string::npos; }
static Weather at(WeatherPhase phase,int ticks) { Weather w; w.phase=phase; w.phaseTicks=ticks; return w; }
int main() {
 // --- Forecast derivation: every phase names the next change and
 // the game minutes until it (60 ticks = 1 game minute). ---
 require(weatherForecastText(at(WeatherPhase::Clear,0))=="Rain gathers in about 30 min","clear start forecasts gathering in 30");
 require(weatherForecastText(at(WeatherPhase::Clear,1740))=="Rain gathers in about 1 min","clear end forecasts gathering in 1");
 require(weatherForecastText(at(WeatherPhase::Clear,1799))=="Rain gathers in about 1 min","forecast never reads 0 min");
 require(weatherForecastText(at(WeatherPhase::Gathering,0))=="Full rain in about 5 min","gathering forecasts full rain");
 require(weatherForecastText(at(WeatherPhase::Gathering,299))=="Full rain in about 1 min","gathering end forecasts full rain in 1");
 require(weatherForecastText(at(WeatherPhase::Rain,0))=="Rain eases in about 30 min","rain forecasts easing");
 require(weatherForecastText(at(WeatherPhase::Rain,900))=="Rain eases in about 15 min","rain midpoint forecasts easing in 15");
 require(weatherForecastText(at(WeatherPhase::Easing,0))=="Clear in about 5 min","easing forecasts clear");
 require(weatherForecastText(at(WeatherPhase::Easing,240))=="Clear in about 1 min","easing end forecasts clear in 1");
 // Forecast counts down monotonically inside each phase and the
 // phase it names is the phase step() actually enters.
 for(int phase=0;phase<4;phase++) {
  Weather w=at(static_cast<WeatherPhase>(phase),0);
  int last=1000000;
  while(w.phase==static_cast<WeatherPhase>(phase)) {
   const std::string f=weatherForecastText(w);
   const int mins=std::stoi(f.substr(f.rfind("about ")+6));
   require(mins>=1 && mins<=last,"forecast minutes count down, never below 1");
   last=mins;
   w.step();
  }
  require(w.phase==static_cast<WeatherPhase>((phase+1)%4),"forecast phase is the entered phase");
 }
 // --- Short text for the guide clock line. ---
 require(weatherShortText(at(WeatherPhase::Clear,0))=="Clear, rain gathers in about 30 min","short clear");
 require(weatherShortText(at(WeatherPhase::Gathering,0))=="Rain gathering, full rain in about 5 min","short gathering");
 require(weatherShortText(at(WeatherPhase::Rain,0))=="Rain, eases in about 30 min","short rain");
 require(weatherShortText(at(WeatherPhase::Easing,0))=="Rain easing, clear in about 5 min","short easing");
 // --- Full text: phase, forecast, intensity, wetness, and the
 // honest effect statement (fights and scooters included). ---
 {
  Weather w=at(WeatherPhase::Rain,900); w.wetness=500;
  const std::string t=weatherText(w);
  require(has(t,"WORCESTER WEATHER: RAIN"),"full text names the phase");
  require(has(t,"Rain eases in about 15 min"),"full text carries the forecast");
  require(has(t,"Rain 100%"),"full text carries intensity");
  require(has(t,"Ground wetness 50%"),"full text carries ground wetness");
  require(has(t,"cosmetic; no traction, scooter, or combat change"),"full text states weather changes no mechanics");
  require(!has(t,"\xE2\x80\x94"),"full text has no em dash");
 }
 // --- Guide clock line carries weather outdoors, not indoors. ---
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory;
  s.world.enter(1);
  s.world.area=AreaId::Canal;
  s.weather=at(WeatherPhase::Rain,900);
  require(s.outdoors(),"canal exploration is outdoors");
  const std::string guide=s.explorationGuideText(1);
  require(has(guide,"Day 1, 08:00 | Rain, eases in about 15 min"),"guide clock line carries the forecast outdoors");
  s.world.area=AreaId::TechnocopiaLobby;
  require(!s.outdoors(),"technocopia lobby is indoors");
  const std::string indoor=s.explorationGuideText(1);
  require(has(indoor,"Day 1, 08:00"),"indoor guide keeps the clock");
  require(!has(indoor,"eases in about"),"indoor guide claims no weather");
  s.world.area=AreaId::Market;
  require(!has(s.explorationGuideText(1),"eases in about"),"market hall guide claims no weather");
 }
 // --- The dead atmosphere note is gone; the chef greeting (its
 // living sibling) still answers rain. ---
 {
  const std::string wet=chefMilestoneGreeting("Chef line.",false,0,false,true);
  require(has(wet,"Step out of the Worcester rain"),"chef greeting still answers rain");
  const std::string dry=chefMilestoneGreeting("Chef line.",false,0,false,false);
  require(dry=="Chef line.","chef greeting unchanged when dry");
 }
 std::cout<<"weather_depth2 checks="<<checks<<" PASS\n";
}

// Weather depth pass 4: rain claims match the sky. raining() is true
// from the first Gathering tick (0.3% intensity, zero drops), and it
// fed NPC rain codas, living events, chef/festival/Miss/pet rain
// lines, so all of them described a downpour under a dry sky. One
// rainFelt() derivation (half intensity, the depth 3 threshold) now
// feeds every spoken/written rain claim. Residual wetness claimed
// wet ground down to 0.1%; groundWet() waits for a tenth of
// saturation. Weather text derivations clamp corrupt phase/percent
// instead of indexing out of bounds or printing negative percents.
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
static Weather at(WeatherPhase phase,int ticks,int wetness=0) { Weather w; w.phase=phase; w.phaseTicks=ticks; w.wetness=wetness; return w; }
int main() {
 // Threshold: below half intensity no rain claim, at/above honest.
 for (int phase=0;phase<4;phase++) {
  for (int ticks=0;ticks<1800;ticks+=37) {
   const Weather w=at(static_cast<WeatherPhase>(phase),ticks);
   if (ticks>=w.duration()) continue;
   require(w.rainFelt()==(w.intensity()>=500),"rainFelt is the half-intensity derivation");
   if (w.particleCount()==0) require(!w.rainFelt(),"no rain claim with zero drops drawn");
  }
 }
 require(!at(WeatherPhase::Gathering,1).rainFelt(),"first gathering tick not felt");
 require(!at(WeatherPhase::Gathering,149).rainFelt(),"gathering below half not felt");
 require(at(WeatherPhase::Gathering,150).rainFelt(),"gathering at half felt");
 require(at(WeatherPhase::Rain,0).rainFelt(),"full rain felt");
 require(at(WeatherPhase::Easing,150).rainFelt(),"easing at half felt");
 require(!at(WeatherPhase::Easing,299).rainFelt(),"easing tail not felt");
 require(!at(WeatherPhase::Clear,0,1000).rainFelt(),"wet ground alone is not rain");
 // raining() unchanged for wetting/particles/observation.
 require(at(WeatherPhase::Gathering,1).raining(),"raining still true at drizzle");

 // Session surfaces agree at drizzle and at full rain.
 HEAP_SESSION(s);
 s.clock.minuteOfDay=720; // midday, no night coda masking
 s.weather=at(WeatherPhase::Gathering,1,2);
 require(s.npcCondition()==NpcCondition::None,"no NPC rain coda at drizzle");
 require(std::string(evaluateLivingEvent(AreaId::Canal,720,s.weather.rainFelt()).title)!="Canal Rain Rings","no rain living event at drizzle");
 s.weather=at(WeatherPhase::Rain,0,1000);
 require(s.npcCondition()==NpcCondition::Rain,"NPC rain coda in full rain");
 require(std::string(evaluateLivingEvent(AreaId::Canal,720,s.weather.rainFelt()).title)=="Canal Rain Rings","rain living event in full rain");
 s.weather=at(WeatherPhase::Easing,299,1000);
 require(s.npcCondition()==NpcCondition::None,"no NPC rain coda in easing tail");

 // Wet ground: trace wetness is not a claim, a tenth is.
 for (int i=0;i<12;i++) {
  const auto area=static_cast<AreaId>(i);
  const std::string trace=districtAtmosphereNote(area,13,at(WeatherPhase::Clear,0,1));
  require(!has(trace,"Wet ground") && !has(trace,"still wet"),"trace wetness claims no wet ground");
  const std::string damp=districtAtmosphereNote(area,13,at(WeatherPhase::Clear,0,99));
  require(!has(damp,"Wet ground"),"below a tenth claims no wet ground");
  const std::string wet=districtAtmosphereNote(area,13,at(WeatherPhase::Clear,0,100));
  require(has(wet,"| Wet ground") && has(wet,"still wet"),"a tenth saturation names wet ground");
 }
 require(!at(WeatherPhase::Clear,0,99).groundWet() && at(WeatherPhase::Clear,0,100).groundWet(),"groundWet threshold");

 // Corrupt in-memory weather cannot index out of bounds or print
 // negative percents through the text derivations.
 Weather bad; bad.phase=static_cast<WeatherPhase>(99); bad.phaseTicks=-50; bad.wetness=-500;
 require(has(weatherText(bad),"wetness 0%"),"negative wetness percent clamps to 0");
 require(!weatherForecastText(bad).empty(),"forecast survives corrupt phase");
 require(!weatherShortText(bad).empty(),"short text survives corrupt phase");
 Weather bad2; bad2.phase=static_cast<WeatherPhase>(-3); bad2.wetness=5000;
 require(has(weatherText(bad2),"wetness 100%"),"over-saturated wetness percent clamps to 100");
 require(!weatherForecastText(bad2).empty(),"forecast survives negative phase");

 // Forecast still exact at phase boundaries (60 ticks = 1 minute).
 require(weatherForecastText(at(WeatherPhase::Clear,1740))=="Rain gathers in about 1 min","forecast boundary intact");
 require(has(weatherText(at(WeatherPhase::Rain,900,1000)),"cosmetic; no traction, scooter, or combat change"),"cosmetic rule intact");
 std::cout<<"weather_depth4 "<<checks<<" checks pass\n";
 return 0;
}

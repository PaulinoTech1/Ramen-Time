// Weather depth pass 5: corrupt weather/clock state fails closed.
// Depth 4 clamped corrupt phase/percent in text, but the derivations
// behind the text still trusted the fields: easing with negative
// phaseTicks claimed intensity 2000, particleCount 192, and rainBatch
// wrote past its fixed 96-drop vertex array (ASan heap-buffer-overflow
// on base). Gathering at INT_MAX ticks overflowed intensity, step()
// overflowed phaseTicks/particleTick/wetness, drop() overflowed
// particleTick*3, forecast overflowed duration-phaseTicks at INT_MIN,
// weatherText overflowed percent at INT_MAX wetness. WorldClock step()
// overflowed tickInMinute and day, and clockText printed "Day -3,
// 0-2:0-5" for corrupt fields. Every derivation now clamps to the
// valid range first; valid state is byte-identical.
#include <climits>
#include <cmath>
#include <iostream>
#include <string>
#include "gameplay/weather.h"
#include "gameplay/world_clock.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* sub) { return s.find(sub)!=std::string::npos; }
int main() {
 // Full valid cycle: 4200 ticks returns to start, intensity bounded,
 // wetness saturates then dries, forecast minutes exact at boundaries.
 {
  Weather w; int seenRain=0;
  for(int t=0;t<4200;t++) {
   require(w.intensity()>=0 && w.intensity()<=1000,"cycle intensity bounded");
   require(w.particleCount()>=0 && w.particleCount()<=kRainMax,"cycle particles bounded");
   require(w.wetness>=0 && w.wetness<=1000,"cycle wetness bounded");
   if(w.phase==WeatherPhase::Rain) seenRain++;
   w.step();
  }
  require(w.phase==WeatherPhase::Clear && w.phaseTicks==0,"4200-tick cycle returns to start");
  require(seenRain==1800,"rain hold is 1800 ticks");
  Weather wet; wet.phase=WeatherPhase::Rain; wet.wetness=999; wet.step();
  require(wet.wetness==1000,"wetness saturates at 1000");
  Weather dry; dry.wetness=1; dry.step();
  require(dry.wetness==0 && !dry.groundWet(),"wetness dries to zero");
  require(has(weatherForecastText(Weather{}),"Rain gathers in about 30 min"),"clear forecast 30 min");
  Weather g; g.phase=WeatherPhase::Gathering; g.phaseTicks=299;
  require(has(weatherForecastText(g),"Full rain in about 1 min"),"gathering forecast 1 min");
  require(weatherShortText(g)=="Rain gathering, full rain in about 1 min","short text exact");
 }
 // Corrupt intensity/particles: clamped, rainBatch never overruns.
 for(int ticks:{INT_MIN,-300,-1,0,150,300,100000,INT_MAX}) {
  for(int p=0;p<4;p++) {
   Weather w; w.phase=static_cast<WeatherPhase>(p); w.phaseTicks=ticks; w.wetness=INT_MAX;
   require(w.intensity()>=0 && w.intensity()<=1000,"corrupt intensity clamped");
   require(w.particleCount()>=0 && w.particleCount()<=kRainMax,"corrupt particles clamped");
   const auto batch=rainBatch(w,1.f);
   require(batch.count>=0 && batch.count<=kRainMax*2,"rainBatch count within fixed array");
   require(w.surfaceWetness(0.f,0.f)<=1.f,"surface wetness clamped");
   require(has(weatherText(w),"Ground wetness 100%"),"weatherText percent clamped");
   require(!weatherForecastText(w).empty() && !weatherShortText(w).empty(),"forecast survives corrupt ticks");
  }
 }
 {
  Weather w; w.phase=WeatherPhase::Easing; w.phaseTicks=-300;
  require(w.intensity()==1000 && w.particleCount()==kRainMax,"easing before start reads full rain, not double");
  Weather g; g.phase=WeatherPhase::Gathering; g.phaseTicks=-5;
  require(g.intensity()==0 && !g.raining(),"gathering before start reads dry");
 }
 // Corrupt step/drop normalize instead of overflowing.
 {
  Weather w; w.phase=static_cast<WeatherPhase>(99); w.phaseTicks=INT_MAX; w.particleTick=INT_MAX; w.wetness=INT_MAX;
  w.step();
  require(validWeather(w),"corrupt weather step lands valid");
  Weather v; v.phaseTicks=INT_MIN; v.particleTick=INT_MIN; v.wetness=INT_MIN;
  v.step();
  require(validWeather(v),"negative corrupt weather step lands valid");
  Weather d; d.particleTick=INT_MAX;
  const auto drop=d.drop(5);
  require(std::isfinite(drop.x) && std::isfinite(drop.y) && std::isfinite(drop.z),"drop finite at corrupt particleTick");
  require(drop.y>=0.f && drop.y<=6.f,"drop height in range at corrupt particleTick");
 }
 // Clock bands and corrupt clock.
 {
  WorldClock c; c.minuteOfDay=11*60+59; require(!c.isAfternoon(),"11:59 not afternoon");
  c.minuteOfDay=12*60; require(c.isAfternoon(),"12:00 afternoon");
  c.minuteOfDay=16*60+59; require(c.isAfternoon(),"16:59 afternoon");
  c.minuteOfDay=17*60; require(!c.isAfternoon(),"17:00 not afternoon");
  require(clockText(WorldClock{})=="Day 1, 08:00","new game clock text");
  WorldClock bad; bad.day=-3; bad.minuteOfDay=-125; bad.tickInMinute=INT_MAX;
  require(clockText(bad)=="Day 1, 00:00","corrupt clock text clamped");
  bad.step();
  require(validWorldClock(bad),"corrupt clock step lands valid");
  WorldClock cap; cap.day=INT_MAX; cap.minuteOfDay=1439; cap.tickInMinute=59;
  cap.step();
  require(cap.day==100000 && cap.minuteOfDay==0,"day saturates at cap across wrap");
  WorldClock over; over.minuteOfDay=INT_MAX; over.tickInMinute=59; over.step();
  require(validWorldClock(over),"over-range minute step lands valid");
  require(scheduleAwayText("Ada",8,17,7)=="Ada is not here now. Back at 08:00.","away text before window");
  require(scheduleAwayText("Ada",8,17,17)=="Ada is not here now. Back tomorrow at 08:00.","away text after window");
  require(scheduleAwayText("Ada",8,17,12).empty(),"no away text while present");
 }
 // Save/load roundtrip and corrupt payload refusal unchanged.
 {
  Weather w; w.phase=WeatherPhase::Easing; w.phaseTicks=42; w.wetness=500; w.particleTick=123;
  Weather back; require(loadWeather(saveWeather(w),back),"weather roundtrip loads");
  require(back.phase==w.phase && back.phaseTicks==42 && back.wetness==500 && back.particleTick==123,"weather roundtrip exact");
  WorldClock c; c.day=9; c.minuteOfDay=700; c.tickInMinute=30;
  WorldClock cback; require(loadWorldClock(saveWorldClock(c),cback),"clock roundtrip loads");
  require(cback.day==9 && cback.minuteOfDay==700 && cback.tickInMinute==30,"clock roundtrip exact");
 }
 std::cout<<"weather_depth5 "<<checks<<" checks\n";
}

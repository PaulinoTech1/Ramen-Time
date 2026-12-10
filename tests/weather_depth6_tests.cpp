// Weather depth pass 6: canonical record, schedule window, atmosphere NaN.
// Depth 5 clamped corrupt weather/clock fields in every derivation, but
// three surfaces still trusted their inputs: RTWEATHER accepted
// non-canonical payloads with a matching hash (leading zeros, plus
// signs, trailing space) where RTCLOCK already refuses them;
// scheduleAwayText crashed on a null name, fabricated "Back at 99:00"
// for a corrupt window, and read a corrupt negative-start window as
// present; and the atmosphere derivations propagated NaN through
// clampedRgb/lerpRgb/interiorTint/atmosphereLight/wet*/applyFog/
// luminance, so one corrupt tint or sheen poisoned the whole frame
// instead of failing closed. Valid state is byte-identical.
#include <climits>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include "gameplay/atmosphere.h"
#include "gameplay/weather.h"
#include "gameplay/world_clock.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool finiteRgb(const Rgb& c) { return std::isfinite(c.r) && std::isfinite(c.g) && std::isfinite(c.b); }
int main() {
 const float nan=std::numeric_limits<float>::quiet_NaN();
 const float inf=std::numeric_limits<float>::infinity();
 // Denominator: full 4200-tick cycle, forecast at every phase,
 // atmosphere frame at every minute in every area, dry and raining.
 {
  Weather w;
  for(int t=0;t<4200;t++) { require(validWeather(w),"cycle state valid"); w.step(); }
  require(w.phase==WeatherPhase::Clear && w.phaseTicks==0 && w.wetness==999,"cycle returns to clear start saturated, drying follows");
  Weather rain; rain.phase=WeatherPhase::Rain; rain.wetness=1000;
  for(int minute=0;minute<1440;minute+=15) {
   WorldClock c; c.minuteOfDay=minute;
   for(int a=0;a<12;a++) {
    const auto area=static_cast<AreaId>(a);
    require(validAtmosphereFrame(computeAtmosphere(c,Weather{},area)),"dry frame valid all minutes/areas");
    require(validAtmosphereFrame(computeAtmosphere(c,rain,area)),"rain frame valid all minutes/areas");
   }
  }
  // Clock bands: afternoon exactly 12:00-16:59 across the day.
  for(int minute=0;minute<1440;minute++) {
   WorldClock c; c.minuteOfDay=minute;
   require(c.isAfternoon()==(minute>=720 && minute<1020),"afternoon band exact");
   require(c.hour()==minute/60 && c.minute()==minute%60,"hour/minute derivation exact");
  }
 }
 // RTWEATHER canonicality, like RTCLOCK: only the exact re-save loads,
 // refusal mutates nothing.
 {
  Weather w; w.phase=WeatherPhase::Rain; w.phaseTicks=42; w.wetness=500; w.particleTick=123;
  Weather back; require(loadWeather(saveWeather(w),back),"canonical weather loads");
  for(const char* payload:{"02 42 500 123","2 042 500 123","2 42 +500 123","2 42 500 123 ","2  42 500 123","2 42 500 0123"}) {
   const std::string text="RTWEATHER 1 "+std::to_string(mealHash(payload))+"\n"+payload;
   Weather dest; dest.phase=WeatherPhase::Easing; dest.phaseTicks=7;
   require(!loadWeather(text,dest),"non-canonical weather payload refused");
   require(dest.phase==WeatherPhase::Easing && dest.phaseTicks==7,"refused weather load mutates nothing");
  }
  const std::string payload="2 42 500 123";
  Weather dest;
  require(!loadWeather("RTWEATHER 01 "+std::to_string(mealHash(payload))+"\n"+payload,dest),"non-canonical weather header refused");
 }
 // Schedule window: authored windows unchanged, corrupt fails closed.
 {
  require(hourWindowPresent(0,24,0) && hourWindowPresent(0,24,23),"all-day window present");
  require(hourWindowPresent(8,17,8) && !hourWindowPresent(8,17,17),"window start inclusive end exclusive");
  require(!hourWindowPresent(99,17,7),"corrupt start never present");
  require(!hourWindowPresent(-5,17,7),"negative start never present");
  require(!hourWindowPresent(17,8,12),"inverted window never present");
  require(!hourWindowPresent(8,25,12),"corrupt end never present");
  require(!hourWindowPresent(8,17,24) && !hourWindowPresent(8,17,-1),"corrupt hour never present");
  require(scheduleAwayText("Ada",8,17,7)=="Ada is not here now. Back at 08:00.","away before window");
  require(scheduleAwayText("Ada",8,17,17)=="Ada is not here now. Back tomorrow at 08:00.","away after window");
  require(scheduleAwayText("Ada",8,17,12).empty(),"no away text while present");
  require(scheduleAwayText(nullptr,8,17,7).empty(),"null name away text empty, no crash");
  require(scheduleAwayText("",8,17,7).empty(),"empty name away text empty");
  require(scheduleAwayText("Ada",99,17,7).empty(),"corrupt window fabricates no return hour");
  require(scheduleAwayText("Ada",17,8,12).empty(),"inverted window fabricates no return hour");
  require(scheduleAwayText("Ada",8,17,99)=="Ada is not here now. Back tomorrow at 08:00.","corrupt hour clamps to day end");
  require(scheduleAwayText("Ada",8,17,-3)=="Ada is not here now. Back at 08:00.","negative hour clamps to day start");
  for(int day=-5;day<=100000;day+=997) {
   const int v=dayVariation(day,1);
   require(v>=-30 && v<=30,"day variation bounded");
  }
 }
 // Atmosphere NaN/inf fails closed; valid values unchanged.
 {
  require(finiteRgb(clampedRgb(nan,0.5f,2.f)),"clampedRgb NaN finite");
  require(clampedRgb(inf,-inf,0.25f).r==1.f && clampedRgb(inf,-inf,0.25f).g==0.f,"clampedRgb inf bounds");
  require(finiteRgb(lerpRgb({0,0,0},{1,1,1},nan)),"lerpRgb NaN t finite");
  require(finiteRgb(lerpRgb({nan,nan,nan},{1,1,1},0.5f)),"lerpRgb NaN endpoint finite");
  require(finiteRgb(mulRgb({nan,1,1},{1,1,1})),"mulRgb NaN finite");
  require(finiteRgb(scaleRgb({0.5f,0.5f,0.5f},nan)),"scaleRgb NaN finite");
  const TimeTint bad{{nan,nan,nan},nan};
  const auto interior=interiorTint(bad);
  require(finiteRgb(interior.tint) && std::isfinite(interior.brightness),"interiorTint NaN finite");
  require(interior.brightness>=kAtmosphereInteriorBrightnessMin,"interiorTint NaN brightness at floor");
  const auto light=atmosphereLight(bad);
  require(std::isfinite(light.ambient) && std::isfinite(light.diffuse),"atmosphereLight NaN finite");
  require(std::isfinite(wetRoughness(nan,0.5f)) && std::isfinite(wetRoughness(0.8f,nan)),"wetRoughness NaN finite");
  require(wetSpecular(nan)==0.f,"wetSpecular NaN dry");
  require(finiteRgb(applyFog({0.5f,0.5f,0.5f},nan,{0,0,0})),"applyFog NaN finite");
  require(std::isfinite(relativeLuminance({nan,0,0})),"luminance NaN finite");
  require(std::isfinite(grayLuma({nan,0,0})),"grayLuma NaN finite");
  require(finiteRgb(tintedColour({0.5f,0.5f,0.5f},bad)),"tintedColour NaN finite");
  require(finiteRgb(fogColour(bad)),"fogColour NaN finite");
  require(std::isfinite(contrastRatio({nan,0,0},{1,1,1})),"contrast NaN finite");
  // Valid derivations unchanged.
  require(wetRoughness(0.8f,0.f)==0.8f && wetSpecular(0.f)==0.f,"dry wet derivations unchanged");
  require(lerpRgb({0,0,0},{1,1,1},0.5f).r==0.5f,"lerp midpoint unchanged");
  require(clampedRgb(0.25f,0.5f,0.75f).g==0.5f,"clampedRgb valid unchanged");
 }
 std::cout<<"weather_depth6 "<<checks<<" checks\n";
}

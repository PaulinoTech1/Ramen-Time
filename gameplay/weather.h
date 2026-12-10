#pragma once
#include "restaurant.h"
namespace ramen {
// Fictional local weather, not a real Worcester forecast. No gameplay stat/Domain changes.
enum class WeatherPhase { Clear, Gathering, Rain, Easing };
inline constexpr int kWeatherHoldTicks=1800,kWeatherTransitionTicks=300,kRainMax=96;
struct RainDrop { float x{},y{},z{}; };
struct Weather {
 WeatherPhase phase{WeatherPhase::Clear};
 int phaseTicks{},wetness{},particleTick{};
 int duration() const { return phase==WeatherPhase::Clear || phase==WeatherPhase::Rain?kWeatherHoldTicks:kWeatherTransitionTicks; }
 int intensity() const {
  // Depth 5: clamp corrupt phaseTicks before the multiply. Easing at
  // -300 ticks claimed intensity 2000 and rainBatch wrote past its
  // fixed 96-drop array; Gathering at INT_MAX overflowed outright.
  const int ticks=std::clamp(phaseTicks,0,kWeatherTransitionTicks);
  switch(phase) {
   case WeatherPhase::Gathering:return ticks*1000/kWeatherTransitionTicks;
   case WeatherPhase::Rain:return 1000;
   case WeatherPhase::Easing:return 1000-ticks*1000/kWeatherTransitionTicks;
   default:return 0;
  }
 }
 bool raining() const { return intensity()>0; }
 // Weather depth pass 4: raining() is true from the first Gathering
 // tick (0.3% intensity, zero drops drawn), so every text claim fed
 // by it described a downpour under a dry sky: NPC rain codas, living
 // events, chef and festival rain lines. Depth 3 set half intensity
 // as where the district rain line turns honest; rainFelt is that
 // one derivation for every spoken/written rain claim. raining()
 // stays for wetting, particles, and rain observation.
 bool rainFelt() const { return intensity()>=500; }
 // Residual wetness decays 1/tick for ~1000 ticks; at trace levels
 // the sheen is invisible and the percent reads 0, so wet-ground
 // claims wait for a tenth of saturation.
 bool groundWet() const { return wetness>=100; }
 void step() {
  // Depth 5: normalize corrupt fields first; INT_MAX in any of them
  // overflowed the increment. Valid state steps exactly as before.
  if(static_cast<int>(phase)<0 || static_cast<int>(phase)>3) phase=WeatherPhase::Clear;
  particleTick=((particleTick%3600)+3600)%3600;
  particleTick=(particleTick+1)%3600;
  phaseTicks=std::clamp(phaseTicks,0,duration()-1);
  if(++phaseTicks>=duration()) { phaseTicks=0; phase=static_cast<WeatherPhase>((static_cast<int>(phase)+1)%4); }
  // Wetting and drying are gradual, including residual wetness after the rain stops.
  wetness=std::clamp(std::clamp(wetness,0,1000)+(raining()?2:-1),0,1000);
 }
 int particleCount() const { return std::clamp(kRainMax*intensity()/1000,0,kRainMax); }
 // Back counter/stool region is covered; front market courtyard is exposed.
 static bool exposed(float x,float z) { return std::isfinite(x) && std::isfinite(z) && std::abs(x)<=8.f && z>=-1.5f && z<=6.f; }
 float surfaceWetness(float x,float z) const { return exposed(x,z)?static_cast<float>(std::clamp(wetness,0,1000))/1000.f:0.f; }
 RainDrop drop(int index) const {
  if(index<0 || index>=kRainMax) return {};
  // Analytic fixed pool: no spawn allocations, RNG, collisions or saved per-particle data.
  const int tick=((particleTick%3600)+3600)%3600;
  return {static_cast<float>((index*47)%1000)*.015f-7.5f,
   6.f-static_cast<float>((tick*3+index*37)%360)/60.f,
   static_cast<float>((index*83)%1000)*.0065f-.5f};
 }
};
// Exact CPU geometry used by the GLES rain pass, with the existing fixed oblique camera.
// 96 lines x 2 vertices x (xyz + brightness): 3072 bytes maximum, one upload/draw.
struct RainBatch { std::array<float,kRainMax*8> vertices{}; int count{}; };
inline RainBatch rainBatch(const Weather& weather,float aspect) {
 RainBatch batch;
 if(!std::isfinite(aspect) || aspect<.1f || aspect>10.f) aspect=1.f;
 const float halfZ=std::max(6.4f,9.f/aspect);
 batch.count=weather.particleCount()*2;
 for(int i=0;i<weather.particleCount();i++) {
  const auto drop=weather.drop(i);
  for(int end=0;end<2;end++) {
   const float y=std::min(6.f,drop.y+static_cast<float>(end)*.18f);
   const auto offset=static_cast<std::size_t>(i*8+end*4);
   batch.vertices[offset]=drop.x/(halfZ*aspect);
   batch.vertices[offset+1]=(y*.8f-drop.z*.55f-1.6f)/halfZ;
   batch.vertices[offset+2]=(-drop.z*.8f-y*.55f)/20.f;
   batch.vertices[offset+3]=end==0?.55f:.85f;
  }
 }
 return batch;
}
// Wetness rebuild quantization: the wet hall and lake scenes rebuild
// and re-upload their merged models whenever wetness moves, which is
// every tick while raining (+2) and through ~1000 drying ticks (-1).
// Quantizing the rebuild key to 20-milli steps bounds rebuilds to
// 101 per full wet/dry cycle; endpoints stay exact (0 dry, 1000
// saturated) and the rendered value moves by at most 0.01.
inline constexpr int kWetnessQuantumMilli=20;
inline int quantizedWetnessKey(int wetness) {
 const int clamped=std::clamp(wetness,0,1000);
 return (clamped+kWetnessQuantumMilli/2)/kWetnessQuantumMilli;
}
inline float quantizedWetnessValue(int wetness) {
 return static_cast<float>(quantizedWetnessKey(wetness)*kWetnessQuantumMilli)/1000.f;
}
inline bool validWeather(const Weather& w) {
 const int phase=static_cast<int>(w.phase);
 return phase>=0 && phase<=3 && w.phaseTicks>=0 && w.phaseTicks<w.duration() && w.wetness>=0 && w.wetness<=1000 && w.particleTick>=0 && w.particleTick<3600;
}
// Forecast legibility (weather depth pass 2, 2026-12-09): the cycle
// is deterministic, so the next change and the game minutes until it
// are exact derivations (60 ticks = 1 game minute), never a guess.
// Before this, no surface stated either: pause showed the phase only
// and the guide clock line carried no weather at all.
inline int weatherPhaseIndex(const Weather& w) {
 return std::clamp(static_cast<int>(w.phase),0,3);
}
inline std::string weatherForecastText(const Weather& w) {
 constexpr const char* next[]={"Rain gathers","Full rain","Rain eases","Clear"};
 const int remaining=std::max(1,w.duration()-std::clamp(w.phaseTicks,0,w.duration()));
 const int minutes=std::max(1,(remaining+59)/60);
 return std::string(next[weatherPhaseIndex(w)])+" in about "+std::to_string(minutes)+" min";
}
// Appends "Phase, next change in about N min" in place (the guide clock
// line is inside the perf_depth2 allocation ceiling). Same words as the
// forecast with the phase name folded in: Rain reads "Rain, eases ...".
inline void appendWeatherShortText(std::string& out,const Weather& w) {
 constexpr const char* names[]={"Clear","Rain gathering","Rain","Rain easing"};
 constexpr const char* next[]={"rain gathers","full rain","eases","clear"};
 const int phase=weatherPhaseIndex(w);
 const int remaining=std::max(1,w.duration()-std::clamp(w.phaseTicks,0,w.duration()));
 const int minutes=std::max(1,(remaining+59)/60);
 out+=names[phase]; out+=", "; out+=next[phase]; out+=" in about "; out+=std::to_string(minutes); out+=" min";
}
inline std::string weatherShortText(const Weather& w) {
 std::string out;
 appendWeatherShortText(out,w);
 return out;
}
inline std::string weatherText(const Weather& w) {
 constexpr const char* names[]={"CLEAR","RAIN GATHERING","RAIN","RAIN EASING"};
 // Percents round to nearest: truncating read 99% at 99.6% rain and
 // 99% at saturated-but-one wetness, understating both transitions.
 const auto percent=[](int milli){ return std::clamp((std::clamp(milli,0,1000)+5)/10,0,100); };
 return std::string("WORCESTER WEATHER: ")+names[weatherPhaseIndex(w)]+" | "+weatherForecastText(w)+" | Rain "+std::to_string(percent(w.intensity()))+"% | Ground wetness "+std::to_string(percent(w.wetness))+"% (cosmetic; no traction, scooter, or combat change)";
}
inline std::string saveWeather(const Weather& w) {
 const auto payload=std::to_string(static_cast<int>(w.phase))+" "+std::to_string(w.phaseTicks)+" "+std::to_string(w.wetness)+" "+std::to_string(w.particleTick);
 return "RTWEATHER 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadWeather(const std::string& text,Weather& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTWEATHER" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 Weather w; int phase{-1}; if(!(s>>phase>>w.phaseTicks>>w.wetness>>w.particleTick) || phase<0 || phase>3) return false;
 w.phase=static_cast<WeatherPhase>(phase); s>>std::ws; if(!s.eof() || !validWeather(w)) return false;
 if(saveWeather(w)!=text) return false; // canonicality, like RTCLOCK (depth 6)
 destination=w; return true;
}
}
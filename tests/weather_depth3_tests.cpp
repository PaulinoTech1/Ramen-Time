// Weather depth pass 3: transition honesty in presentation.
// Gathering/easing at low intensity must not claim full rain, clear
// skies over wet ground must name it, percents round to nearest, the
// fallback note never claims dry rain, wrapped hours normalize.
#include "gameplay/living_chatter.h"
#include "gameplay/weather.h"
#include <iostream>
#include <string>
namespace {
int checks{};
void require(bool ok, const char* what) {
 checks++;
 if (!ok) { std::cerr << "FAIL: " << what << "\n"; std::exit(1); }
}
bool has(const std::string& s, const char* needle) { return s.find(needle) != std::string::npos; }
ramen::Weather make(ramen::WeatherPhase phase, int ticks, int wetness) {
 ramen::Weather w; w.phase = phase; w.phaseTicks = ticks; w.wetness = wetness; return w;
}
} // namespace
int main() {
 using namespace ramen;
 const int hours[4] = {8, 13, 19, 2};
 for (int i = 0; i < 12; i++) {
  const auto area = static_cast<AreaId>(i);
  const auto& d = kDistrictIdentities[static_cast<std::size_t>(i)];
  for (int h : hours) {
   // First gathering tick: 0.3% intensity, zero drops. Period line
   // stays, transition named, full-rain line and tag absent.
   const std::string gathering = districtAtmosphereNote(area, h, make(WeatherPhase::Gathering, 1, 2));
   require(has(gathering, "| Rain gathering"), "gathering tag");
   require(has(gathering, "Clouds are gathering"), "gathering clause");
   require(!has(gathering, d.rain), "no full-rain line at drizzle");
   // Late gathering at/above half intensity: rain line is honest.
   const std::string heavy = districtAtmosphereNote(area, h, make(WeatherPhase::Gathering, 200, 400));
   require(has(heavy, d.rain), "rain line at heavy gathering");
   // Full rain unchanged.
   const std::string rain = districtAtmosphereNote(area, h, make(WeatherPhase::Rain, 0, 1000));
   require(has(rain, "| Rain]") && has(rain, d.rain), "full rain note");
   // Late easing below half: period line plus easing clause.
   const std::string easing = districtAtmosphereNote(area, h, make(WeatherPhase::Easing, 299, 1000));
   require(has(easing, "| Rain easing") && has(easing, "easing off"), "easing note");
   require(!has(easing, d.rain), "no full-rain line while easing out");
   // Clear over wet ground names it; clear and dry does not.
   const std::string wet = districtAtmosphereNote(area, h, make(WeatherPhase::Clear, 0, 995));
   require(has(wet, "| Wet ground") && has(wet, "still wet"), "wet ground named");
   const std::string dry = districtAtmosphereNote(area, h, make(WeatherPhase::Clear, 0, 0));
   require(!has(dry, "Wet ground") && !has(dry, "Rain"), "dry clear note");
  }
 }
 // Bool overload preserves the old contract.
 require(has(districtAtmosphereNote(AreaId::Canal, 13, true), "| Rain]"), "bool rain overload");
 require(!has(districtAtmosphereNote(AreaId::Canal, 13, false), "Rain"), "bool dry overload");
 // Fallback area never claims rain that is not falling.
 const auto invalid = static_cast<AreaId>(99);
 require(!has(districtAtmosphereNote(invalid, 13, make(WeatherPhase::Clear, 0, 0)), "Rain slides"), "fallback dry");
 require(has(districtAtmosphereNote(invalid, 13, make(WeatherPhase::Rain, 0, 1000)), "Rain slides"), "fallback rain");
 require(has(districtAtmosphereNote(invalid, 13, make(WeatherPhase::Gathering, 1, 0)), "Clouds gather"), "fallback gathering");
 // Wrapped hours normalize instead of reading Late Night.
 require(dayPeriodForHour(25) == DayPeriod::LateNight, "25:00 is 01:00 late night");
 require(dayPeriodForHour(32) == DayPeriod::Morning, "32:00 is 08:00 morning");
 require(dayPeriodForHour(-16) == DayPeriod::Morning, "-16:00 is 08:00 morning");
 require(dayPeriodForHour(37) == DayPeriod::Midday, "37:00 is 13:00 midday");
 // Percents round to nearest, capped at 100.
 require(has(weatherText(make(WeatherPhase::Gathering, 299, 995)), "Rain 100%"), "rain percent rounds");
 require(has(weatherText(make(WeatherPhase::Gathering, 299, 995)), "wetness 100%"), "wetness percent rounds");
 require(has(weatherText(make(WeatherPhase::Gathering, 150, 504)), "Rain 50%"), "half rain percent");
 require(has(weatherText(make(WeatherPhase::Clear, 0, 4)), "wetness 0%"), "trace wetness percent");
 require(has(weatherText(make(WeatherPhase::Clear, 0, 5)), "wetness 1%"), "wetness rounds up at half");
 // Cosmetic rule stated wherever the full weather line appears.
 for (int phase = 0; phase < 4; phase++) {
  Weather w = make(static_cast<WeatherPhase>(phase), 0, 500);
  require(has(weatherText(w), "cosmetic; no traction, scooter, or combat change"), "cosmetic rule stated");
 }
 std::cout << "weather_depth3 " << checks << " checks pass\n";
 return 0;
}

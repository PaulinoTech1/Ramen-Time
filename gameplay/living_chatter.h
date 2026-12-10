#pragma once
#include <string>
#include "district_identity.h"
#include "world.h"
#include "weather.h"
#include "world_clock.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 5: Display-time time-of-day, weather, and milestone
// reactivity layer. Pure functions over live state (zero save impact, zero
// HOST_BENCH_CHECKSUM change). District lines come from the district
// identity table (gameplay/district_identity.h), one home per district,
// so the arrival banner, guide, and tests read the same words.
enum class DayPeriod { Morning, Midday, Evening, LateNight };

inline DayPeriod dayPeriodForHour(int hour) {
 hour = ((hour % 24) + 24) % 24; // a wrapped clock never reads Late Night at 25:00
 if (hour >= 6 && hour < 11) return DayPeriod::Morning;
 if (hour >= 11 && hour < 17) return DayPeriod::Midday;
 if (hour >= 17 && hour < 23) return DayPeriod::Evening;
 return DayPeriod::LateNight;
}

inline const char* dayPeriodLabel(DayPeriod p) {
 switch (p) {
  case DayPeriod::Morning: return "Morning Rush";
  case DayPeriod::Midday: return "Midday";
  case DayPeriod::Evening: return "Neon Shift";
  default: return "Late Night";
 }
}

inline const char* districtPeriodLine(const DistrictIdentity& d, DayPeriod p) {
 switch (p) {
  case DayPeriod::Morning: return d.morning;
  case DayPeriod::Midday: return d.midday;
  case DayPeriod::Evening: return d.evening;
  default: return d.lateNight;
 }
}


// District depth pass 3: the identity table sign, landmark, and
// routine fields had no production consumer. First arrival reads
// the street sign and names the landmark; after Susano falls the
// arrival names the district routine carrying on. Repeat visits
// before completion add nothing, so the banner stays short.
inline std::string districtArrivalDetail(AreaId area, bool firstVisit, bool complete) {
 const DistrictIdentity* d = districtIdentity(area);
 if (!d) return "";
 std::string out;
 if (firstVisit) out += std::string("\nSign: ") + d->signText + "\nLandmark: " + d->landmark + ".";
 if (complete) out += std::string("\nSettled city: ") + d->routine + ", as before.";
 return out;
}

// Phase-aware note (weather depth 3): the bool form claimed full rain
// from the first Gathering tick (0.3% intensity, no drops drawn) and
// said nothing about wet ground after the rain stopped, while puddles
// and sheen were still on screen. Gathering/easing below half
// intensity keep the district period line and name the transition;
// at or above half, the district rain line is honest. Clear with
// residual wetness names the wet ground. Cosmetic only, as weather.h
// states: no traction, scooter, or combat change follows from it.
// District depth pass 4: interior districts (Market hall, Technocopia
// lobby and Floor 6) author rain lines meant to be read from inside
// (roof drums, wet footprints, rain on windows), but the banner fed
// localWeather(), which is clear indoors, so all three lines were
// dead. The interior form takes the outdoor weather and claims only
// felt rain: no wet-ground clause, no gathering/easing transition
// chatter through the walls.
inline std::string districtAtmosphereNote(AreaId area, int hour, const Weather& weather, bool interior) {
 const DayPeriod p = dayPeriodForHour(hour);
 const DistrictIdentity* d = districtIdentity(area);
 if (interior) {
  if (d && weather.intensity() >= 500)
   return std::string("[") + dayPeriodLabel(p) + " | Rain] " + d->rain;
  if (d) return std::string("[") + dayPeriodLabel(p) + "] " + districtPeriodLine(*d, p);
 }
 const char* tag = "";
 switch (weather.phase) {
  case WeatherPhase::Gathering: tag = " | Rain gathering"; break;
  case WeatherPhase::Rain: tag = " | Rain"; break;
  case WeatherPhase::Easing: tag = " | Rain easing"; break;
  case WeatherPhase::Clear: tag = weather.groundWet() ? " | Wet ground" : ""; break;
 }
 std::string out = std::string("[") + dayPeriodLabel(p) + tag + "] ";
 if (!d) {
  // Fallback never claims rain that is not falling.
  if (weather.intensity() >= 500) return out + "Rain slides off Worcester's three-decker porches, prime hot-broth weather.";
  if (weather.phase == WeatherPhase::Gathering) return out + "Clouds gather over Worcester's three-decker porches; broth weather is on its way.";
  if (weather.phase == WeatherPhase::Easing) return out + "The rain eases over Worcester's three-decker porches.";
  if (weather.groundWet()) return out + "Worcester's three-decker porches drip over wet pavement.";
  return out + "Worcester's three-decker porches stand over dry pavement.";
 }
 if (weather.intensity() >= 500) return out + d->rain;
 out += districtPeriodLine(*d, p);
 if (weather.phase == WeatherPhase::Gathering) out += " Clouds are gathering; rain is on its way.";
 else if (weather.phase == WeatherPhase::Easing) out += " The rain is easing off.";
 else if (weather.phase == WeatherPhase::Clear && weather.groundWet()) out += " The ground is still wet from the rain.";
 return out;
}

inline std::string districtAtmosphereNote(AreaId area, int hour, const Weather& weather) {
 return districtAtmosphereNote(area, hour, weather, false);
}

inline std::string districtAtmosphereNote(AreaId area, int hour, bool raining) {
 Weather weather;
 if (raining) { weather.phase = WeatherPhase::Rain; weather.wetness = 1000; }
 return districtAtmosphereNote(area, hour, weather);
}

inline std::string chefMilestoneGreeting(const char* baseChefLine, bool fifthBowlUnlocked, int kaedamaTier, bool curatorUnlocked, bool raining) {
 std::string out = baseChefLine ? baseChefLine : "";
 if (fifthBowlUnlocked) {
  out += " [Legend of the Fifth Bowl! On the house, hero of the 508.]";
 } else if (kaedamaTier > 0) {
  out += " [Back for a Second Helping across Woostah? Pot's hotter this cycle.]";
 } else if (curatorUnlocked) {
  out += " [Word is you spotted every WooBox in Worcester, 508 Street Curator!]";
 } else if (raining) {
  out += " [Step out of the Worcester rain and warm up!]";
 }
 return out;
}
} // namespace ramen

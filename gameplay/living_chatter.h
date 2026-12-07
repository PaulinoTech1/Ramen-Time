#pragma once
#include <string>
#include "world.h"
#include "world_clock.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 5: Display-time time-of-day, weather, and milestone
// reactivity layer. Pure functions over live state (zero save impact, zero
// HOST_BENCH_CHECKSUM change).
enum class DayPeriod { Morning, Midday, Evening, LateNight };

inline DayPeriod dayPeriodForHour(int hour) {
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

inline std::string districtAtmosphereNote(AreaId area, int hour, bool raining) {
 const DayPeriod p = dayPeriodForHour(hour);
 std::string out = std::string("[") + dayPeriodLabel(p) + (raining ? " | Rain" : "") + "] ";
 if (raining) {
  if (area == AreaId::ElmPark) return out + "Raindrops dimple the Elm Park ponds beneath the red footbridges.";
  if (area == AreaId::ShrewsburyStreet) return out + "Red restaurant awnings hiss softly in the Worcester rain.";
  return out + "Rain slides off Worcester's three-decker porches — prime hot-broth weather.";
 }
 switch (p) {
  case DayPeriod::Morning:
   return out + "Steam rises from morning prep kettles across the 508.";
  case DayPeriod::Midday:
   return out + "Lunch lines form down every block — watch for the Stuggle Brother in Kelley Square.";
  case DayPeriod::Evening:
   return out + "Neon signs hum over Southbridge and Shrewsbury Street as evening regulars roll in.";
  default:
   return out + "Quiet wet brick and 18-hour tonkotsu pots simmering — rumors whisper of a 2:13 AM pop-up.";
 }
}

inline std::string chefMilestoneGreeting(const char* baseChefLine, bool fifthBowlUnlocked, int kaedamaTier, bool curatorUnlocked, bool raining) {
 std::string out = baseChefLine ? baseChefLine : "";
 if (fifthBowlUnlocked) {
  out += " [Legend of the Fifth Bowl! On the house, hero of the 508.]";
 } else if (kaedamaTier > 0) {
  out += " [Back for a Second Helping across Woostah? Pot's hotter this cycle.]";
 } else if (curatorUnlocked) {
  out += " [Word is you spotted every WooBox in Worcester — 508 Street Curator!]";
 } else if (raining) {
  out += " [Step out of the Worcester rain and warm up!]";
 }
 return out;
}
} // namespace ramen

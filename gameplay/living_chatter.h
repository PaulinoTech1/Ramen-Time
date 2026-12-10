#pragma once
#include <string>
#include "district_identity.h"
#include "world.h"
#include "world_clock.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 5: Display-time time-of-day, weather, and milestone
// reactivity layer. Pure functions over live state (zero save impact, zero
// HOST_BENCH_CHECKSUM change). District lines come from the district
// identity table (gameplay/district_identity.h), one home per district,
// so the arrival banner, guide, and tests read the same words.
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
 const DistrictIdentity* d = districtIdentity(area);
 if (!d) return out + "Rain slides off Worcester's three-decker porches, prime hot-broth weather.";
 if (raining) return out + d->rain;
 switch (p) {
  case DayPeriod::Morning: return out + d->morning;
  case DayPeriod::Midday: return out + d->midday;
  case DayPeriod::Evening: return out + d->evening;
  default: return out + d->lateNight;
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

#pragma once
#include <string>
#include "world.h"
#include "world_clock.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 5: Display-time time-of-day, weather, and milestone
// reactivity layer. Pure functions over live state (zero save impact, zero
// HOST_BENCH_CHECKSUM change).
// Weather depth pass 2 (2026-12-09): districtAtmosphereNote and its
// DayPeriod helpers were removed. The note had no production caller,
// and its late-night line claimed wet brick even on a dry night, so
// wiring it as-is would have contradicted the sky. Arrival weather
// lines live in living_events.h; the forecast lives in weather.h.
inline std::string chefMilestoneGreeting(const char* baseChefLine, bool fifthBowlUnlocked, int kaedamaTier, bool curatorUnlocked, bool raining) {
 std::string out = baseChefLine ? baseChefLine : "";
 if (fifthBowlUnlocked) {
  out += " [Legend of the Fifth Bowl! On the house, hero of the 508.]";
 } else if (kaedamaTier > 0) {
  out += " [Back for a Second Helping across Woostah? Pot's hotter this cycle.]";
 } else if (curatorUnlocked) {
  out += " [Word is you spotted every WooBox in Worcester: 508 Street Curator!]";
 } else if (raining) {
  out += " [Step out of the Worcester rain and warm up!]";
 }
 return out;
}
} // namespace ramen

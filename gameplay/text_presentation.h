#pragma once
#include <algorithm>
#include <string_view>
namespace ramen {
// Text presentation policy (autonomous refinement 2026-12-09): a banner
// stays up long enough to read at human speed while playing. Measured
// before: literal banners ran at a median 20 chars/sec and a worst
// 30 chars/sec (about 360 wpm) under fixed 240-tick dwells, so the
// longest boss-intro lines expired before a player could finish them.
// Comfortable reading is about 15-17 chars/sec; the formula budgets a
// 1.5 s reaction/glance allowance plus 3 ticks per visible character
// (20 chars/sec marginal), never below the site's authored floor and
// capped at 10 s so no banner can pin the surface. Sites with exact
// dwell pins (arrival 240, victory 320, ending 240, Geno lesson 1200)
// keep their authored ticks and do not call this.
inline int bannerDwellTicks(std::string_view text,int floorTicks) {
 std::size_t visible=0;
 for(char c:text) if(c!='\n') ++visible;
 const int reading=90+3*static_cast<int>(visible);
 return std::max(floorTicks,std::min(600,reading));
}
// Longer prompts (accessibility depth 5): the setting extended only
// the arrival repeat banner and the QTE window, while every
// reading-budget banner ignored it. Longer stretches the glance
// allowance and the per-character budget by half again and raises
// the floor and cap the same way; off is byte-identical above.
inline int bannerDwellTicks(std::string_view text,int floorTicks,bool longerPrompts) {
 if(!longerPrompts) return bannerDwellTicks(text,floorTicks);
 std::size_t visible=0;
 for(char c:text) if(c!='\n') ++visible;
 const int reading=135+5*static_cast<int>(visible);
 return std::max(floorTicks*3/2,std::min(900,reading));
}
}

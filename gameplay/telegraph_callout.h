#pragma once
#include <algorithm>
#include <string>
#include <utility>
#include "boss_registry.h"
#include "text_presentation.h"
namespace ramen {
// Fight-feel (2026-12-09): every regional/pig telegraph names the
// attack and its counter in text at windup start, the same channel
// the Golden Chicken's pressure callouts use. Text plus the [!]
// symbol, never hue: the floor zones already differ by shape, and
// the callout says which shape to respect. Hints describe the drawn
// zone geometry (ring/bar/square/wedge), so they stay true under
// red-green color-vision limits. Golden and Susano keep their own
// callout paths and return "" here.
struct TelegraphCallout { const char* attackId; const char* name; const char* hint; };
inline constexpr TelegraphCallout kTelegraphCallouts[]={
 {"pressure_debt","PRESSURE DEBT","Step off the marked panels before they burst."},
 {"vacuum_snap","VACUUM SNAP","The snap fires in a cone. Move to the boss's side."},
 {"boiler_fatigue","BOILER FATIGUE","Leave the ring around the vessel."},
 {"temporary_audit","TEMPORARY AUDIT","Leave the marked ring."},
 {"unpaid_balance","UNPAID BALANCE","Leave the marked ring."},
 {"red_tape","RED TAPE","Cross out of the taped bars."},
 {"fractured_horizon","FRACTURED HORIZON","Leave the marked ring."},
 {"prism_walk","PRISM WALK","Leave the marked ring."},
 {"shattered_path","SHATTERED PATH","Step off every marked circle."},
 {"departure_window","DEPARTURE WINDOW","Stand in a dashed corridor bar."},
 {"platform_transfer","PLATFORM TRANSFER","Leave the marked bars."},
 {"missed_connection","MISSED CONNECTION","Leave the marked ring."},
 {"salinity_front","SALINITY FRONT","Leave the marked ring."},
 {"undertow_spoon","UNDERTOW SPOON","Leave the marked ring."},
 {"floating_islands","FLOATING ISLANDS","Step off the marked circles."},
 {"triangle_inequality","TRIANGLE INEQUALITY","Leave the marked ring."},
 {"non_euclidean_detour","NON-EUCLIDEAN DETOUR","Leave the marked ring."},
 {"proof_by_contradiction","PROOF BY CONTRADICTION","Step off every marked circle."},
 {"load_bearing_error","LOAD-BEARING ERROR","Leave the marked ring."},
 {"kinematic_chain","KINEMATIC CHAIN","Step off every marked circle."},
 {"tolerance_stack","TOLERANCE STACK","Step off every marked circle."},
 {"snowpack","SNOWPACK","Leave the marked ring."},
 {"whiteout_pursuit","WHITEOUT PURSUIT","Leave the marked ring."},
 {"ice_shear","ICE SHEAR","Leave the marked ring."},
 {"root_claim","ROOT CLAIM","Step off every marked circle."},
 {"harvest_cycle","HARVEST CYCLE","Leave the marked ring."},
 {"seed_exchange","SEED EXCHANGE","Step off every marked circle."},
 {"soot_curtain","SOOT CURTAIN","Leave the marked ring."},
 {"chimney_draft","CHIMNEY DRAFT","Leave the marked ring."},
 {"flue_reversal","FLUE REVERSAL","Stand inside the square outline."},
 {"bell_interference","BELL INTERFERENCE","A ring wave expands from the boss. Dodge through it or outrun its edge."},
 {"tolling_silence","TOLLING SILENCE","Leave the ring with the cross."},
 {"resonant_floor","RESONANT FLOOR","Leave the double ring."},
 {"recorded_footsteps","RECORDED FOOTSTEPS","Leave the marked ring."},
 {"margin_note","MARGIN NOTE","Leave the marked ring."},
 {"revised_edition","REVISED EDITION","Leave the marked ring."},
 {"margin_call","MARGIN CALL","Leave the marked ring."},
 {"volatility_halt","VOLATILITY HALT","Leave the marked ring."},
 {"liquidity_crisis","LIQUIDITY CRISIS","Leave the marked ring."},
 {"lantern_judgment","LANTERN JUDGMENT","Leave the marked ring."},
 {"extinguished_path","EXTINGUISHED PATH","Leave the marked ring."},
 {"final_illumination","FINAL ILLUMINATION","Leave the marked ring."},
 {"braised_impact","BRAISED IMPACT","Leave the marked ring."},
 {"fat_render","FAT RENDER","Leave the marked ring."},
 {"rolling_roast","ROLLING ROAST","Move out of the rolling lane."},
 {"collagen_cage","COLLAGEN CAGE","Stand inside the dashed wedge fan."},
 {"broth_tension","BROTH TENSION","Leave the marked ring."},
 {"emulsion_failure","EMULSION FAILURE","Step off every marked circle."},
 {"aromatic_overload","AROMATIC OVERLOAD","Leave the ring around the Tyrant before the cloud poisons."},
 {"perfect_plate","PERFECT PLATE","Hit the steaming plate; step off the marked circle before it is served."},
 {"critics_rejection","CRITIC'S REJECTION","Leave the ring around the Tyrant or be shoved."},
};
// Callout for a boss's attack ordinal (enum order == registry order
// for the 14 regionals and 3 pigs; pinned by fight_feel_tests).
// Empty for Golden/Susano and out-of-range ordinals.
inline std::string telegraphCallout(BossId id,int attackOrdinal) {
 const auto* def=bossDef(id);
 if(def==nullptr || attackOrdinal<0 || attackOrdinal>=def->attackCount) return "";
 const char* attackId=def->attacks[static_cast<std::size_t>(attackOrdinal)];
 if(attackId==nullptr) return "";
 for(const auto& c:kTelegraphCallouts)
  if(std::string(c.attackId)==attackId)
   return std::string("[!] ")+c.name+"! "+c.hint;
 return "";
}
// Fight readability depth 2 (2026-12-10): a callout is never dropped
// because a longer banner is showing. The intro/phase/enrage banners
// dwell 240+ ticks and the old gate (ambientTextTicks<=90) suppressed
// every callout behind them; ambient ticks also never decremented
// inside a regional fight, so the intro pinned and no attack was
// ever named. Merge instead: a short or empty banner yields whole, a
// long banner keeps its line and gains the callout as its own line,
// and a newer callout replaces the previous callout line so the
// banner never stacks stale warnings. Dwell is the longer of the two.
// Fight readability depth 4: a corrupt ambient dwell (INT_MAX)
// pinned the merged banner forever through std::max, past the
// text-depth-4 dwell cap. Ambient ticks clamp into the authored
// range (900 is the Longer-prompts cap) at every merge entry.
inline int clampAmbientTicks(int ticks) { return std::clamp(ticks,0,900); }
inline std::pair<std::string,int> mergeTelegraphCallout(const std::string& ambient,int ambientTicks,const std::string& callout,bool longerPrompts=false) {
 ambientTicks=clampAmbientTicks(ambientTicks);
 if(callout.empty()) return {ambient,ambientTicks};
 // Text depth 4: the fixed 150 ticks ran a 64-char callout at
 // 26 chars/sec and ignored Longer prompts; dwell follows the
 // reading budget with the authored 150 as floor.
 const int calloutTicks=bannerDwellTicks(callout,150,longerPrompts);
 if(ambient.empty() || ambientTicks<=90) return {callout,calloutTicks};
 std::string base=ambient;
 const std::size_t at=base.find("\n[!] ");
 if(at!=std::string::npos) base.erase(at);
 else if(base.rfind("[!] ",0)==0) return {callout,std::max(ambientTicks,calloutTicks)};
 return {base+"\n"+callout,std::max(ambientTicks,calloutTicks)};
}
// Fight readability depth 3: the reverse merge. A phase/enrage
// announcement overwrote the whole banner, so Golden crossing a phase
// threshold and the enrage line on the same hit showed only ENRAGED
// (the phase line was assigned, then replaced in the same tick), and
// any live [!] callout line died with the banner it rode under. The
// announcement takes the banner; a live callout line rides under it.
inline std::pair<std::string,int> mergeFightAnnouncement(const std::string& ambient,int ambientTicks,const std::string& announcement,bool longerPrompts=false) {
 if(announcement.empty()) return {ambient,ambientTicks};
 // Text depth 4: the fixed 240 ticks ran phase+enrage (157 chars)
 // at 39 chars/sec and ignored Longer prompts; the merged text
 // dwells on the reading budget with 240 as floor.
 std::string merged=announcement;
 const std::size_t at=ambient.find("\n[!] ");
 if(at!=std::string::npos) merged=announcement+ambient.substr(at);
 else if(ambient.rfind("[!] ",0)==0) merged=announcement+"\n"+ambient;
 return {merged,bannerDwellTicks(merged,240,longerPrompts)};
}
// The Golden pressure callouts (opening arena) also overwrote the
// whole banner at 150 ticks, cutting a longer intro/announcement
// short. Same merge discipline as the regional callouts: a short or
// empty banner yields, a long banner keeps its line, and a newer
// pressure callout replaces the previous pressure block whole.
inline bool isPressureCallout(const std::string& text) {
 return text.rfind("WING SWEEP!",0)==0 || text.rfind("BLACK HOLE!",0)==0 || text.rfind("LOUD CLUCK!",0)==0;
}
inline std::pair<std::string,int> mergePressureCallout(const std::string& ambient,int ambientTicks,const std::string& callout,bool longerPrompts=false) {
 ambientTicks=clampAmbientTicks(ambientTicks);
 if(callout.empty()) return {ambient,ambientTicks};
 // Text depth 4: same reading budget as the telegraph merge; the
 // wing-sweep block is 113 chars, which 150 ticks ran at 45/sec.
 const int calloutTicks=bannerDwellTicks(callout,150,longerPrompts);
 if(ambient.empty() || ambientTicks<=90 || isPressureCallout(ambient)) return {callout,calloutTicks};
 std::string base=ambient;
 for(const char* head:{"\nWING SWEEP!","\nBLACK HOLE!","\nLOUD CLUCK!"}) {
  const std::size_t at=base.find(head);
  if(at!=std::string::npos) { base.erase(at); break; }
 }
 return {base+"\n"+callout,std::max(ambientTicks,calloutTicks)};
}
}

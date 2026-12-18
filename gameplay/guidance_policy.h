// Guidance on demand (Living Worcester Phase E1, human review option 1,
// Boss sprint approval 2026-12-14). The game is open in code (seal
// order is guidance, not gating) but narrated the checklist forever:
// ground arrow and Quest line through all 14 seals, a 1,300-1,700 char
// standing card, and verbatim repetition however long the player
// wandered. This header is the single home for the fade/collapse
// policy numbers; Session owns the transient state and derives every
// surface (Quest line, arrow, standing guide) from these predicates,
// so the surfaces cannot disagree.
//
// Teaching phase choice (documented per the Phase E brief): guidance
// stays always-on until the first seal falls. Arrival was rejected:
// the opening, the Recovery errand, and the first seal hunt are the
// teaching route, and fading there would tax exactly the new player
// the first-hours bar protects. After seal 1 the player has completed
// one full travel/enter/counter/order/fight loop and knows the shape
// of the campaign; guidance becomes on demand.
//
// On-demand shape after seal 1:
// - The Quest line and ground arrow show for a window after entering
//   an area, after the objective changes, and after a recall press
//   (Explore, the L2 binding; EXPLORE DISTRICT on touch), then fade.
// - The standing guide collapses to current step + nearest prompt +
//   clock chip (budget below); recall expands the full guide for the
//   same window. Map and journal always carry the full objective.
// - Ignored guidance is acknowledged, never repeated verbatim
//   forever: after about 3 minutes away from the objective area with
//   the same objective, one short acknowledgement line shows; after
//   about 6 minutes a second, different line naming the street/gate
//   direction shows; then guidance stays quiet until recall, area
//   change, or objective change. Deviation is never punished.
// All state is transient Session state: nothing here is saved, no
// save/index/JNI/snapshot field moves, and the bench checksum path
// (no exploration guidance derivation) is untouched.
#pragma once
#include <cstddef>
#include <string>
#include <string_view>
namespace ramen {
// Seals that must fall before guidance fades (the teaching phase).
inline constexpr int kGuidanceFadeSeals=1;
// Window the Quest line, arrow, and expanded guide stay up after an
// area entry, an objective change, or a recall press: 20 seconds.
inline constexpr int kGuidanceShowTicks=1200;
// Ignored-objective acknowledgement thresholds (exploring ticks with
// the same objective while outside its area): about 3 and 6 minutes.
inline constexpr int kGuidanceAck1Ticks=3*60*60;
inline constexpr int kGuidanceAck2Ticks=6*60*60;
// How long each acknowledgement line itself stays up: 20 seconds.
inline constexpr int kGuidanceAckShowTicks=1200;
// Standing-guide text budget (human review text budget): collapsed
// guide at most about 300 chars total, current-step objective at
// most about 140, nearest prompt at most about 80, plus clock chip.
inline constexpr std::size_t kCollapsedGuideBudget=300;
inline constexpr std::size_t kCurrentStepBudget=140;
inline constexpr std::size_t kPromptBudget=80;
// True while the teaching phase runs: guidance never fades.
inline bool guidanceTeachingPhase(int seals) { return seals<kGuidanceFadeSeals; }
// Acknowledgement stage for an ignored objective: 0 none, 1 first
// acknowledgement window, 2 second window, 3 quiet until recall.
inline int guidanceAckStage(int ignoredTicks) {
 if(ignoredTicks<kGuidanceAck1Ticks) return 0;
 if(ignoredTicks<kGuidanceAck1Ticks+kGuidanceAckShowTicks) return 1;
 if(ignoredTicks<kGuidanceAck2Ticks) return 3; // quiet between windows
 if(ignoredTicks<kGuidanceAck2Ticks+kGuidanceAckShowTicks) return 2;
 return 3;
}
// Whether the Quest line and arrow show right now. Teaching phase:
// always. After: inside a show window or an acknowledgement window.
inline bool guidanceVisible(int seals,int showTicksLeft,int ignoredTicks) {
 if(guidanceTeachingPhase(seals)) return true;
 if(showTicksLeft>0) return true;
 const int stage=guidanceAckStage(ignoredTicks);
 return stage==1||stage==2;
}
// Truncate to a character budget at a word boundary, marking the cut
// with an ellipsis. Short text returns unchanged. Used only for the
// collapsed standing guide; the full text lives in journal/map and
// the recalled expanded guide, so nothing is lost, only deferred.
inline std::string guidanceBudgetTrim(std::string_view text,std::size_t budget) {
 if(text.size()<=budget) return std::string(text);
 if(budget<4) return std::string(text.substr(0,budget));
 std::size_t cut=budget-3; // room for "..."
 while(cut>0 && text[cut]!=' ' && text[cut]!='\n') --cut;
 if(cut==0) cut=budget-3;
 while(cut>0 && (text[cut-1]==' '||text[cut-1]=='\n')) --cut;
 return std::string(text.substr(0,cut))+"...";
}
// First line of a multi-line prompt block, budget-trimmed. The
// collapsed guide carries the nearest prompt only; the expanded
// guide keeps every prompt line.
// A prompt cut mid-clause read "Press Confirm to enter, walk to the..."
// at every boss door once the guide collapsed. A prompt over budget now
// ends at its last sentence or clause break that fits ("Press Confirm
// to enter."), as long as that keeps at least half the budget; only a
// prompt with no such break falls back to the word cut and ellipsis.
inline std::string guidancePromptTrim(std::string_view text,std::size_t budget) {
 if(text.size()<=budget) return std::string(text);
 std::size_t best=std::string_view::npos;
 for(std::size_t p=0;p+1<text.size() && p+1<=budget;p++) {
  const char c=text[p];
  if((c=='.' || c==',' || c==';') && text[p+1]==' ' && p+1>=budget/2) best=p;
 }
 if(best==std::string_view::npos) return guidanceBudgetTrim(text,budget);
 return std::string(text.substr(0,best))+".";
}
inline std::string guidanceFirstPromptLine(std::string_view block) {
 const std::size_t nl=block.find('\n');
 return guidancePromptTrim(block.substr(0,nl),kPromptBudget);
}
} // namespace ramen

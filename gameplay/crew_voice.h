#pragma once
#include <array>
#include <string>
#include "players.h"

namespace ramen {

// Crew voice (companion depth pass 3): the companions are named people,
// but on main they never spoke: no victory or wipe reaction, no word on
// arriving somewhere new, nothing at the counter. These lines are pure
// functions of (companion mask, seed), deterministic, transient, and
// honest about state: a wipe line says no progress was lost (true), a
// counter line says the crew waits (companions never order), an arrival
// line names the district actually entered. The speaker rotates by seed
// so both crew members speak over a campaign; the line is the actual
// slot identity's, never a hardcoded Theo/Wren, because the crew fills
// whichever slots the humans left free.
enum class CrewMoment { Victory, Wipe, Arrival, Counter };

inline int crewSpeakerSlot(unsigned companionMask, int seed) {
 int slots[12]; int n = 0;
 for (int i = 0; i < 12; ++i) if ((companionMask & (1u << static_cast<unsigned>(i))) != 0) slots[n++] = i;
 if (n == 0) return -1;
 const int pick = ((seed % n) + n) % n;
 return slots[pick];
}

inline const char* crewMomentLine(CrewMoment moment, int slot) {
 // One line per identity per moment; distinctness is test-pinned.
 static constexpr std::array<const char*, 12> kVictory{{
  "First bowl of the day tastes like that. Again tomorrow.",
  "That is how you close a kitchen. Clean plates, everyone standing.",
  "Debate settled. The bowl wins, the chicken yields.",
  "Still awake for this. Worth staying up for.",
  "Delivered. One hot victory, no spills on the route.",
  "Measured twice, thrown once. The numbers held.",
  "That fight belongs in a gallery. Preferably with noodles.",
  "Grading that performance: acceptable. High praise, from me.",
  "Noted in the notebook. Underlined twice.",
  "Five stars. Pending only because the bowl is not here yet.",
  "Same stool, same crew, better ending than yesterday.",
  "Hypothesis confirmed. Broth remains undefeated.",
 }};
 static constexpr std::array<const char*, 12> kWipe{{
  "Down, not done. The counter will still be there.",
  "Kitchen rule: a dropped pan is not a closed kitchen.",
  "The argument stands. We just need a better rebuttal.",
  "Night is long. So is the walk back. Both fine.",
  "Route retraced. Nothing lost but the trip.",
  "Data gathered. The next attempt adjusts the variables.",
  "A rough sketch. The finished piece comes later.",
  "Failing grade for that attempt only. Retake allowed.",
  "Written down: what hit us, and in what order.",
  "One star for that round. The review is not finished.",
  "Same stool tomorrow. We try the bowl again.",
  "Experiment failed cleanly. That is useful broth science.",
 }};
 static constexpr std::array<const char*, 12> kArrival{{
  "New street, same morning appetite. Lead on.",
  "Smells like somebody's closing shift. Good sign.",
  "First impressions, then we argue about them over bowls.",
  "Quiet here. The good kind, mostly.",
  "I know a shortcut through here. Probably. Follow anyway.",
  "Noting the steam, the signage, the likely broth quality.",
  "This corner has composition. And probably ramen.",
  "Inspecting. The standards travel with me.",
  "New page. I will sketch the landmarks as we go.",
  "Reviewing the neighborhood first, the menu second.",
  "Unfamiliar stool territory. Proceeding with respect.",
  "Fresh variables. Excellent. Let us observe the broth.",
 }};
 static constexpr std::array<const char*, 12> kCounter{{
  "Your order. I will guard the stools.",
  "Take your time. A rushed bowl helps nobody.",
  "I have opinions, but the choice is yours. This once.",
  "Wake me when the steam arrives.",
  "No delivery today. We eat where it is made.",
  "Choose by evidence. I brought measurements.",
  "Order something photogenic. For morale.",
  "I will grade whatever you pick. Choose bravely.",
  "Notebook ready. The counter always teaches something.",
  "Order boldly. The review writes itself either way.",
  "Same counter, same patience. No hurry from me.",
  "Any bowl is a hypothesis. Pick a tasty one.",
 }};
 if (slot < 0 || slot >= 12) return "";
 switch (moment) {
  case CrewMoment::Victory: return kVictory[static_cast<std::size_t>(slot)];
  case CrewMoment::Wipe: return kWipe[static_cast<std::size_t>(slot)];
  case CrewMoment::Arrival: return kArrival[static_cast<std::size_t>(slot)];
  case CrewMoment::Counter: return kCounter[static_cast<std::size_t>(slot)];
 }
 return "";
}

// "Theo: ..." for the rotating speaker, or "" with no crew present.
// Arrival lines name the district entered; wipe lines state the honest
// no-progress-lost rule the retry offer relies on.
inline std::string crewMomentText(CrewMoment moment, unsigned companionMask, int seed,
                                  const std::string& areaName = "") {
 const int slot = crewSpeakerSlot(companionMask, seed);
 if (slot < 0) return "";
 std::string out = std::string(playerName(static_cast<unsigned>(slot))) + ": " +
                   crewMomentLine(moment, slot);
 if (moment == CrewMoment::Arrival && !areaName.empty())
  out += " (" + areaName + ", first visit.)";
 if (moment == CrewMoment::Wipe)
  out += " No progress was lost.";
 return out;
}

} // namespace ramen

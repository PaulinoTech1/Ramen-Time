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

// Crew line variety (2026-12-18): with the usual two crew members each
// spoke one victory line and one wipe line for the whole campaign, so
// the same sentence came back on every other seal. Each identity now
// has two more victory and wipe lines; variant 0 is the original line
// above. Arrival (first visits only) and Counter keep one line.
inline const char* crewMomentLine(CrewMoment moment, int slot, int variant) {
 if (slot < 0 || slot >= 12) return "";
 variant = ((variant % 3) + 3) % 3;
 if (variant == 0 || (moment != CrewMoment::Victory && moment != CrewMoment::Wipe))
  return crewMomentLine(moment, slot);
 static constexpr std::array<std::array<const char*, 2>, 12> kVictoryMore{{
  {{"Earlier than the breakfast rush, even. Good start.", "I will tell the morning crowd. They will pretend they knew."}},
  {{"Wipe the counter, stack the stools. We earned the quiet.", "My parent closes like that. Fast, clean, nobody hurt."}},
  {{"Motion carried. Unanimous, if the chicken abstains.", "I will cite that fight in class. Footnoted."}},
  {{"Later than I planned, better than I hoped.", "That one goes on the list of reasons to stay out late."}},
  {{"Signed for and delivered. The lantern stays lit.", "Fastest route I have seen all week, and it went through a boss."}},
  {{"Within tolerance. Better than within tolerance.", "Logged it. Ratio of eggs to bruises: favorable."}},
  {{"Somebody paint that. I call the corner by the window.", "Bold strokes, clean finish. The pop-up crowd would cheer."}},
  {{"Fine. That was good. Do not make me say it twice.", "Rubric met. Every line of it, somehow."}},
  {{"New page for that one. It needs room.", "I drew the arena from memory already. You are in it."}},
  {{"Four and a half stars, rounding up out of affection.", "Writing the headline now: Worcester eats again."}},
  {{"Same stool tomorrow, and I will sit a little taller.", "Quiet win. Those are the ones I remember."}},
  {{"Result reproduced. Science loves a second trial.", "Adding that to the recipe notes: more courage, same broth."}},
 }};
 static constexpr std::array<std::array<const char*, 2>, 12> kWipeMore{{
  {{"Tomorrow comes early. We will be first again.", "Even regulars burn a bowl now and then."}},
  {{"Back of house rule: you clean up and go again.", "Seen worse closing shifts. We walk it off."}},
  {{"Point conceded. Not the argument, just the point.", "Rebuttal pending. I am taking notes."}},
  {{"Plenty of night left. We come back after a bowl.", "Late shifts teach patience. This is one."}},
  {{"Package dropped, not lost. We pick it up and go.", "Wrong turn. I know the right one now."}},
  {{"Off by a little. A little is fixable.", "Recalibrating. Same kitchen, better numbers."}},
  {{"Every gallery piece has a ruined draft under it.", "Wrong colors this time. The canvas is still ours."}},
  {{"Partial credit. Show your work next round.", "I have graded worse. Not by much, but worse."}},
  {{"Sketched where we fell. We will not fall there twice.", "Margin note: try the other side next time."}},
  {{"Review on hold. The comeback chapter is coming.", "Two stars, with a strong chance of revision."}},
  {{"My stool waits. So does the rematch.", "Slow and steady. We sit down, we stand back up."}},
  {{"Negative result. Still a result. Adjust and repeat.", "Too much heat, not enough timing. Noted."}},
 }};
 const auto& table = moment == CrewMoment::Victory ? kVictoryMore : kWipeMore;
 return table[static_cast<std::size_t>(slot)][static_cast<std::size_t>(variant - 1)];
}

// "Theo: ..." for the rotating speaker, or "" with no crew present.
// Arrival lines name the district entered; wipe lines state the honest
// no-progress-lost rule the retry offer relies on.
inline std::string crewMomentText(CrewMoment moment, unsigned companionMask, int seed,
                                  const std::string& areaName = "") {
 const int slot = crewSpeakerSlot(companionMask, seed);
 if (slot < 0) return "";
 // The speaker rotates by seed; the variant moves on once every crew
 // member has spoken, so each line comes back every third turn.
 int crew = 0;
 for (int i = 0; i < 12; ++i) if ((companionMask & (1u << static_cast<unsigned>(i))) != 0) ++crew;
 const int turn = seed < 0 ? 0 : seed / crew;
 std::string out = std::string(playerName(static_cast<unsigned>(slot))) + ": " +
                   crewMomentLine(moment, slot, turn);
 if (moment == CrewMoment::Arrival && !areaName.empty())
  out += " (" + areaName + ", first visit.)";
 if (moment == CrewMoment::Wipe)
  out += " No progress was lost.";
 return out;
}

} // namespace ramen

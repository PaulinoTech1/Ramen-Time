#pragma once
#include <array>
#include <string>
#include "cooking.h"
#include "ingredients.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 3: Rotating Worcester counter regulars after Mabel's
// first satisfied morning bowl. Deterministic from clock.day % kCounterRegularCount
// (zero wall clock, zero RNG). Serving today's regular awards repeatable XP + tickets.
struct CounterRegularDef {
 const char* id;
 const char* name;
 const char* role;
 const char* brothId; // "" means any harmonious broth+tare with overall >= minOverall
 const char* tareId;  // "" means any harmonious tare
 int minOverall;
 int xpReward;
 int ticketReward;
 const char* orderLine;
 const char* praiseLine;
 const char* missLine;
};

inline constexpr int kCounterRegularCount = 8;
inline constexpr std::array<CounterRegularDef, kCounterRegularCount> kCounterRegulars{{
 {"mabel_encore", "Mabel", "Morning regular on stool three", "chintan_broth", "shio_tare", 75, 90, 2,
  "MABEL: Back for another morning bowl. Clear Chintan and Shio, the old way. Show me you still have the touch.",
  "MABEL: Still got it. Clear, salty, honest. Best stool in Worcester.",
  "MABEL: Close, dear, but I'm still waiting on a clean Chintan and Shio bowl."},
 {"louisa_er", "Louisa", "3rd-shift Belmont Hill nurse", "tonkotsu_broth", "miso_tare", 65, 110, 3,
  "LOUISA: Just got off a twelve-hour shift on Belmont Hill. Give me rich Tonkotsu and Miso that warms straight through.",
  "LOUISA: Oh, that hits the spot. I might actually sleep till noon today. Thank you!",
  "LOUISA: I appreciate it, really, but I was dreaming of Tonkotsu and Miso all walk down the hill."},
 {"conductor_ray", "Conductor Ray", "Union Station commuter rail", "chicken_broth", "shoyu_tare", 65, 100, 2,
  "RAY: Ten minutes before the 8:14 out of Union Station! Hit me with hot Chicken broth and Shoyu, clean and fast.",
  "RAY: Right on schedule! Tell the twin towers I'm fueled up.",
  "RAY: Good try, chef, but I needed Chicken broth and Shoyu before my boarding call."},
 {"talia_wpi", "Talia", "WPI robotics grad student", "pressure_broth", "shio_tare", 70, 120, 3,
  "TALIA: My rover's tolerance stack just blew up. I need calibrated Pressure Broth and Shio, pure consistency.",
  "TALIA: Zero variance, maximum comfort. Better than anything we simulated at Technocopia.",
  "TALIA: Hmm, my sensor says that wasn't Pressure Broth with Shio. Let's iterate!"},
 {"coach_dom", "Coach Dom", "Regatta Point rowing coxswain", "paitan_broth", "shoyu_tare", 65, 110, 3,
  "DOM: Two thousand meters on Lake Quinsigamond before sunrise! Pour me creamy Paitan and Shoyu for the crew.",
  "DOM: That's regatta-grade fuel! See you on the buoy lane.",
  "DOM: Not bad, but Lake Quinsig rowers run on Paitan and Shoyu."},
 {"sully_kelley", "Sully", "Kelley Square crossing veteran", "vegetable_broth", "miso_tare", 65, 100, 2,
  "SULLY: Survived seven streets merging in the peanut without blinking. Calm my nerves with Vegetable broth and Miso.",
  "SULLY: Smooth as a clean merge off Green Street. You're alright, kid.",
  "SULLY: Tasty, sure, but I asked for Vegetable broth and Miso to settle my Kelley Square pulse."},
 {"prof_klein", "Prof. Klein", "Clark psychology lecturer", "", "", 80, 130, 3,
  "PROF. KLEIN: Freud visited Clark in 1909, yet nobody has explained why Worcester craves balance. Cook me any harmonious bowl, 80 or better.",
  "PROF. KLEIN: Remarkable harmony. No analysis required, just a genuinely great bowl.",
  "PROF. KLEIN: Interesting attempt, though a truly harmonious pairing scoring 80+ would prove the thesis."},
 {"rico_neon", "Rico", "Southbridge Street neon crew", "tonkotsu_broth", "shoyu_tare", 70, 115, 3,
  "RICO: Been fixing neon bulbs down by George's Coney Counter all night. Gimme hot Tonkotsu and Shoyu, no scorch!",
  "RICO: Bright as the Southbridge tower at midnight! Appreciate you.",
  "RICO: Almost! Bring me Tonkotsu and Shoyu cooked clean next time."},
}};

inline const CounterRegularDef& dailyCounterRegular(int worldDay) {
 const int d = worldDay > 0 ? (worldDay - 1) : 0;
 return kCounterRegulars[static_cast<std::size_t>(d % kCounterRegularCount)];
}
inline std::string counterRegularIngredientName(const char* id) {
 for (const auto& ing : kIngredients) if (std::string(ing.id) == id) return ing.name;
 return id;
}
// What today's regular wants, short enough for the cooking modal's ORDER line.
inline std::string counterRegularOrderHint(int worldDay) {
 const auto& reg = dailyCounterRegular(worldDay);
 const std::string what = reg.brothId[0] == '\0' ? std::string("any harmonious broth and tare")
  : counterRegularIngredientName(reg.brothId) + " + " + counterRegularIngredientName(reg.tareId);
 return std::string(reg.name) + " wants " + what + ", " + std::to_string(reg.minOverall) + " overall or better";
}

struct RegularServeResult {
 bool matched{};
 bool satisfied{};
 int xpAwarded{};
 int ticketsAwarded{};
 std::string line;
};

inline RegularServeResult evaluateDailyRegularServe(int worldDay, int brothIdx, int tareIdx, int overall) {
 const auto& reg = dailyCounterRegular(worldDay);
 RegularServeResult res{};
 const std::string bId = (brothIdx >= 0 && brothIdx < static_cast<int>(kIngredients.size())) ? kIngredients[static_cast<std::size_t>(brothIdx)].id : "";
 const std::string tId = (tareIdx >= 0 && tareIdx < static_cast<int>(kIngredients.size())) ? kIngredients[static_cast<std::size_t>(tareIdx)].id : "";
 if (reg.brothId[0] == '\0') {
  res.matched = cookingHarmonious(bId, tId);
 } else {
  res.matched = (bId == reg.brothId && tId == reg.tareId);
 }
 res.satisfied = res.matched && overall >= reg.minOverall;
 if (res.satisfied) {
  const bool exceptional = overall >= 90;
  res.xpAwarded = reg.xpReward + (exceptional ? 35 : 0);
  res.ticketsAwarded = reg.ticketReward + (exceptional ? 1 : 0);
  res.line = reg.praiseLine;
 } else if (res.matched) {
  // The right bowl, cooked short: say so, with the score and the bar,
  // instead of the miss line that tells the cook they served the wrong thing.
  const std::string miss = reg.missLine;
  const std::size_t colon = miss.find(':');
  const std::string speaker = colon == std::string::npos ? std::string(reg.name) : miss.substr(0, colon);
  res.line = speaker + ": That's the bowl I asked for, but it needs more work. (This bowl scored " + std::to_string(overall) + " overall; " + reg.name + " needs " + std::to_string(reg.minOverall) + " or better.)";
 } else {
  res.line = reg.missLine;
 }
 return res;
}
} // namespace ramen

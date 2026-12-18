#pragma once
#include <algorithm>
#include <array>
#include <string>
#include "loadouts.h"
#include "npc_models.h"
#include "world.h"
namespace ramen {
// Teddy's Pickup (lived-in Worcester, 2026-12-14). In the evening a
// retired point guard runs a pickup drill on the painted court by the
// canal, in the park the city named a court for. Teddy Marchand is a
// made-up character inspired by Worcester's real Holy Cross point guard
// (a living person, so his name and face stay out of the game).
//
// It is a footwork drill, not a conversation. Teddy calls one of five
// painted spots ("Left block!") and the party has a shrinking window to
// get there and press Confirm to take the pass. Eight calls; six caught
// wins. A wrong spot or a run-out window is a miss and the next call
// comes. Feet only: Teddy won't start with anyone on a scooter, and a
// pass taken on wheels doesn't count. The first win hands every present
// player who lacks it the Chicken Fat Oil (-10% dodge cooldown, normally
// a counter tasting): Teddy's footwork. Nothing is locked behind the
// court; the counter tasting still grants it.
//
// Teddy is out from 5 PM to 10 PM. Any other time his ball rack is
// chained to the fence with a card saying when. The drill is transient
// Session state, never saved; leaving the district or the counter ends
// it. The pay lands in the owned-ingredient bits profiles already save.
inline constexpr int kPickupOpenHour = 17, kPickupCloseHour = 22;
inline constexpr float kPickupTeddyX = -3.2f, kPickupTeddyZ = -6.0f; // the top of the key, clear of the stamped ladle under the footbridge (-6,-6)
inline constexpr float kPickupTeddyReach2 = 0.81f; // 0.9 units
inline constexpr float kPickupSpotReach2 = 0.36f;  // 0.6 units: stand in the painted ring
inline constexpr int kPickupSpotCount = 5, kPickupCalls = 8, kPickupToWin = 6;
inline constexpr const char* kPickupRewardIngredient = "chicken_fat_oil";

struct PickupSpot { float x, z; const char* name; };
inline constexpr std::array<PickupSpot, kPickupSpotCount> kPickupSpots{{
 {-4.8f, -7.2f, "Left corner"},
 {-4.0f, -8.2f, "Left block"},
 {-3.2f, -7.2f, "Top of the key"},
 {-2.4f, -8.2f, "Right block"},
 {-1.6f, -7.2f, "Right corner"},
}};
// Teddy: Holy Cross purple warm-up, a whistle, grey at the temples.
inline constexpr NpcLook kPickupTeddyLook{0.36f,0.20f,0.46f, 0.92f,0.92f,0.94f, 0.62f,0.60f,0.58f, 1.06f,0.f, NpcHeadwear::Hair,NpcFront::None,NpcBack::None};

inline bool pickupOpen(int hour) { return hour >= kPickupOpenHour && hour < kPickupCloseHour; }
// The drill prompt names Teddy's pay while someone present can still
// earn it, so the court reads as a footwork reward and not a chat.
// Appended in place (the guide's allocation ceiling: no temporaries).
static_assert(kPickupToWin == 6 && kPickupCalls == 8, "the note below spells the win rule");
inline void appendPickupRewardNote(std::string& out) {
 const int idx = ingredientIndex(kPickupRewardIngredient);
 if (idx < 0) return;
 const auto& ing = kIngredients[static_cast<std::size_t>(idx)];
 out += " Catch 6 of 8 passes for "; out += ing.name; out += " ("; out += ing.effect; out += ") in the Bowl Builder.";
}
// The window for call c, in ticks: 2.5 seconds down to about 1.6. The
// farthest pair of rings is about one second of walking apart.
inline int pickupWindowTicks(int call) { return 150 - 8 * std::clamp(call, 0, kPickupCalls - 1); }
// The call sequence: deterministic from a seed, never the same spot
// twice in a row, so a player can't stand still and win.
inline int pickupCallSpot(unsigned seed, int call) {
 int prev = -1, spot = 0;
 unsigned v = seed * 2654435761u + 97u;
 for (int c = 0; c <= call; ++c) {
  v = v * 1103515245u + 12345u;
  spot = static_cast<int>((v >> 16) % static_cast<unsigned>(kPickupSpotCount - (prev < 0 ? 0 : 1)));
  if (prev >= 0 && spot >= prev) ++spot;
  prev = spot;
 }
 return spot;
}

// -1 nothing, 0..4 a painted spot (only while the drill runs), 5 Teddy.
inline constexpr int kPickupTeddySpot = kPickupSpotCount;
inline int nearestPickupSpot(AreaId area, float x, float z, bool drilling) {
 if (area != AreaId::Canal) return -1;
 if (drilling) {
  for (int i = 0; i < kPickupSpotCount; ++i) {
   const auto& s = kPickupSpots[static_cast<std::size_t>(i)];
   const float dx = x - s.x, dz = z - s.z;
   if (dx * dx + dz * dz <= kPickupSpotReach2) return i;
  }
  return -1; // Teddy is calling, not talking
 }
 const float dx = x - kPickupTeddyX, dz = z - kPickupTeddyZ;
 return dx * dx + dz * dz <= kPickupTeddyReach2 ? kPickupTeddySpot : -1;
}

enum class PickupEvent { None, Caught, Missed, Finished };
struct PickupDrill {
 bool active{false};
 unsigned seed{0};
 int call{0}, caught{0}, ticksLeft{0};
 int wins{0}; // drills won this session (lines only)
 void start(unsigned s) { active = true; seed = s; call = 0; caught = 0; ticksLeft = pickupWindowTicks(0); }
 void abandon() { active = false; }
 int target() const { return active ? pickupCallSpot(seed, call) : -1; }
 bool won() const { return caught >= kPickupToWin; }
 PickupEvent advance(bool hit) {
  if (!active) return PickupEvent::None;
  if (hit) ++caught;
  ++call;
  if (call >= kPickupCalls) { active = false; if (won()) ++wins; return PickupEvent::Finished; }
  ticksLeft = pickupWindowTicks(call);
  return hit ? PickupEvent::Caught : PickupEvent::Missed;
 }
 PickupEvent tick() {
  if (!active) return PickupEvent::None;
  if (--ticksLeft > 0) return PickupEvent::None;
  return advance(false);
 }
 PickupEvent take(int spot) { if (!active || spot < 0 || spot >= kPickupSpotCount) return PickupEvent::None; return advance(spot == target()); }
};

inline std::string pickupCallText(const PickupDrill& d) {
 if (!d.active) return "";
 return std::string("TEDDY: ") + kPickupSpots[static_cast<std::size_t>(d.target())].name + "!";
}
inline std::string pickupGoalText(const PickupDrill& d) {
 if (!d.active) return "";
 const int tenths = (std::max(0, d.ticksLeft) * 10 + 59) / 60;
 return "Next: Teddy calls " + std::string(kPickupSpots[static_cast<std::size_t>(d.target())].name) + ". Get to that ring and press Confirm (" +
        std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + "s). Caught " + std::to_string(d.caught) + " of " + std::to_string(d.call) +
        ", need " + std::to_string(kPickupToWin) + " of " + std::to_string(kPickupCalls) + ".";
}
inline constexpr const char* kPickupClosedText =
 "A ball rack chained to the fence by the court. A taped card: \"Pickup 5 to 10 PM. Bring your feet. - T.M.\"";
inline constexpr const char* kPickupStartText =
 "TEDDY: You want in? Five rings. I call one, you get there, hands up, Confirm. Eight passes, catch six and you're on my team. Ready. Here it comes.";
inline constexpr std::array<const char*, 3> kPickupTeddyLines{{
 "TEDDY: Holy Cross, then the pros, then forty years back here running kids up and down this court. Best job I ever had was this one.",
 "TEDDY: Nobody watches your feet. Everybody should. A pass goes where you're going to be, not where you are.",
 "TEDDY: They put my name on a sign over there. I told them put the kids' names up instead. They said the sign was cheaper.",
}};
inline std::string pickupResultText(const PickupDrill& d) {
 const std::string score = std::to_string(d.caught) + " of " + std::to_string(kPickupCalls);
 if (d.won()) return "TEDDY: " + score + ". That's footwork. You're on my team any night.";
 return "TEDDY: " + score + ". Hands were there, feet weren't. Come back, run it again.";
}

inline bool validPickupCourt() {
 for (unsigned seed = 0; seed < 64; ++seed) {
  for (int c = 0; c < kPickupCalls; ++c) {
   const int s = pickupCallSpot(seed, c);
   if (s < 0 || s >= kPickupSpotCount) return false;
   if (c > 0 && s == pickupCallSpot(seed, c - 1)) return false;
  }
 }
 for (int c = 0; c < kPickupCalls; ++c) if (pickupWindowTicks(c) < 90 || pickupWindowTicks(c) > 150) return false;
 return ingredientIndex(kPickupRewardIngredient) >= 0;
}
}

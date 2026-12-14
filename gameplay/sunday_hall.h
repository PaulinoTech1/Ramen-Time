#pragma once
#include <array>
#include <string>
#include "city_pantry.h"
#include "ingredients.h"
#include "loadouts.h"
#include "npc_models.h"
#include "world.h"
namespace ramen {
// The Sunday Hall (lived-in Worcester, 2026-12-14). Down Quinsigamond
// Ave from Miss Ramen there is a hall that sells junk indoors on
// Sundays. The doors stay open and the tables spill onto the sidewalk:
// five boxes of the city's leftovers, and Mo at a folding table taking
// orders from buyers who want one particular piece of old Worcester.
//
// It is an event, not a menu. Mo describes what a buyer wants by its
// history, never by name ("a seat from a diner that was built in a
// factory"). The player works out which box it would be in, digs (each
// Confirm turns up the next thing in that box) and carries it back. The
// clues are the same history the city's talk and plaques tell, so a
// player who has listened walks straight to the right box. Three finds
// a Sunday, and Mo pays in kind: a noodle or broth from the City Pantry
// list for each present player who lacks one (the earliest missing one
// in pantry order), once per Sunday. Nothing is locked behind the hall:
// the same ingredients come from the pantry vendors and from levels.
//
// Sundays are world days 7, 14, 21 and so on, 9 AM to 4 PM. Any other
// time Mo's sandwich board says which day the next Sunday is, and that
// resting at the counter moves the clock a day, so the hall is always
// reachable on purpose. The hunt is transient Session state, never
// saved; the pay lands in the owned-ingredient bits profiles already
// save. A new Sunday starts a new hunt.
inline constexpr int kSundayHallOpenHour = 9, kSundayHallCloseHour = 16;
inline constexpr float kSundayHallMoX = -3.4f, kSundayHallMoZ = -6.4f;
inline constexpr float kSundayHallReach2 = 1.0f; // 1.0 units: the boxes sit close together
inline constexpr int kSundayHallBoxCount = 5, kSundayHallItemsPerBox = 3;
inline constexpr int kSundayHallItemCount = kSundayHallBoxCount * kSundayHallItemsPerBox;
inline constexpr int kSundayHallFinds = 3;

// Mo: cardigan, flat cap, a satchel of price tags.
inline constexpr NpcLook kSundayHallMoLook{0.48f,0.34f,0.22f, 0.86f,0.78f,0.66f, 0.40f,0.38f,0.36f, 0.98f,0.f, NpcHeadwear::FlatCap,NpcFront::Scarf,NpcBack::Satchel};
struct SundayHallBox { float x, z; const char* name; float r, g, b; };
inline constexpr std::array<SundayHallBox, kSundayHallBoxCount> kSundayHallBoxes{{
 {-6.0f, -6.6f, "the diner box", 0.70f, 0.72f, 0.76f},
 {-5.0f, -4.9f, "the shop-parts crate", 0.46f, 0.36f, 0.24f},
 {-1.8f, -5.0f, "the book box", 0.62f, 0.50f, 0.34f},
 {-1.8f, -7.0f, "the surplus bin", 0.36f, 0.42f, 0.30f},
 {-3.4f, -4.6f, "the kitchen box", 0.80f, 0.70f, 0.52f},
}};

// Item i lives in box i / 3. ask is Mo's buyer, describing the piece by
// its history; dug is what the player sees on turning it up; story is
// Mo's line on taking it, the fact behind the clue.
struct SundayHallItem { const char* id; const char* dug; const char* ask; const char* story; };
inline constexpr std::array<SundayHallItem, kSundayHallItemCount> kSundayHallItems{{
 // The diner box.
 {"lunch_car_stool", "a chrome stool ring off a lunch car, still bolted to its post",
  "a seat from a diner that was built in a factory, then driven across the street to serve",
  "The lunch car works here built 651 diners before it closed in '57. Before that, 'diner' was barely a word."},
 {"shrewsbury_mug", "a heavy diner mug with SHREWSBURY ST stenciled on the bottom",
  "a mug from the 1936 lunch car on Shrewsbury Street, the one a single family has run since '69",
  "Same family behind that counter since '69. The mug's chipped where every Tuesday regular set it down."},
 {"diner_menu", "a laminated menu card from a lunch car on Southbridge Street, 1948 on the back",
  "a menu from the diner that was built in '48 and set down right across from the factory that made it",
  "Built in '48 by the lunch car works and parked across from it. You can see that diner from my door."},
 // The shop-parts crate.
 {"north_adams_capacitor", "a tin capacitor can stamped NORTH ADAMS",
  "a capacitor from the maker that started in Quincy in '26 and moved out to North Adams",
  "That maker had a plant here too, people tell me. The can still holds a charge of something. Mostly opinions."},
 {"loom_shuttle", "a wooden loom shuttle with brass tips, worn smooth",
  "a part from the looms they built on Green Street, under the old tower",
  "Green Street loom works, the one with the tower. A pie bakery moved into it. The looms went everywhere."},
 {"neon_finger", "a bent tube of red neon shaped like one finger",
  "a piece of the sign where a hand grips a hot dog, the one designed in 1940",
  "An immigrant sign man drew that hand in 1940. The family still runs the place under it. This finger fell off in a storm."},
 // The book box.
 {"vernon_hill_chapbook", "a thin poetry chapbook with a Vernon Hill address penciled inside",
  "poems by the Worcester boy who became the national Poet Laureate at 95",
  "Grew up on Vernon Hill, Poet Laureate in 2000 at 95. There's a walking tour of his streets now."},
 {"february_flyer", "a February flyer for a poetry reading on Webster Hill",
  "something from the reading they hold every February at a poet's grave on Webster Hill",
  "Hope Cemetery, every February, on her birthday. People read her poems out loud to the stones."},
 {"palace_stub", "a ticket stub from the picture palace at the top of Southbridge",
  "a stub from the 3,500-seat picture palace that went dark in '98",
  "Thirty-five hundred seats. Dark in '98, restored in 2008. I saw a whole double feature there for a quarter, I swear."},
 // The surplus bin.
 {"knit_suit_glove", "a pressure-suit test glove with a knitted cuff",
  "a test piece from the knitting mill that went from girdles to dressing pilots for high altitude",
  "A knitting mill here started dressing pilots. Their suits went to space. That glove was somebody's prototype."},
 {"armored_dog_keychain", "a tin keychain of a little dog in a suit of armor",
  "a souvenir of the armored dog, mascot of the steel museum that closed in 2013",
  "The steel museum's dog wore a full suit of armor. When the museum closed, the collection moved across town."},
 {"forge_token", "a brass token stamped with an 1883 forge mark",
  "something from the forge that started on loom crankshafts in 1883 and ended up in every warplane",
  "Loom crankshafts first, then parts in every American combat plane. Same forge, same 1883 on the door."},
 // The kitchen box.
 {"crimped_pie_tin", "a small crimped pie tin, the size of your palm",
  "a tin from the little-pie bakery that moved into the old loom works",
  "The little-pie bakery took over the old loom works in 2020. Everything in this city gets a second job."},
 {"bear_bottle_cap", "a seltzer bottle cap with a bear on it",
  "a cap from the Worcester seltzer maker the new ballpark is named after",
  "Worcester seltzer, Worcester ballpark. They say the fizz is why nobody here sits still."},
 {"smiley_button", "a yellow smiley button, a little faded",
  "the face somebody here drew in about ten minutes, for forty-five dollars, and never trademarked",
  "Ten minutes, forty-five dollars, never trademarked. Now it's on everything. Including this button."},
}};

inline bool sundayHallIsSunday(int day) { return day >= 7 && day % 7 == 0; }
inline bool sundayHallOpen(int day, int hour) {
 return sundayHallIsSunday(day) && hour >= kSundayHallOpenHour && hour < kSundayHallCloseHour;
}
// The next day the hall opens: today if it is Sunday and not yet past
// closing, otherwise the next multiple of seven.
inline int sundayHallNextSunday(int day, int hour) {
 if (day < 1) day = 1;
 if (sundayHallIsSunday(day) && hour < kSundayHallCloseHour) return day;
 return (day / 7 + 1) * 7;
}
// The three requests of a Sunday: three different boxes, a rotating
// slot in each, so every Sunday reads differently and every item comes
// round.
inline int sundayHallRequest(int day, int find) {
 if (find < 0 || find >= kSundayHallFinds) return -1;
 const int k = day / 7;
 const int box = (k + 2 * find) % kSundayHallBoxCount;
 const int slot = (k + find) % kSundayHallItemsPerBox;
 return box * kSundayHallItemsPerBox + slot;
}

// 0..4 for a box in reach, 5 for Mo's table, -1 for nothing. The boxes
// only stand while the hall is open; Mo's board is always there.
inline constexpr int kSundayHallMoSpot = kSundayHallBoxCount;
inline int nearestSundayHallSpot(AreaId area, float x, float z, bool open) {
 if (area != AreaId::SouthbridgeStreet) return -1;
 int best = -1;
 float bestD2 = kSundayHallReach2;
 if (open) {
  for (int b = 0; b < kSundayHallBoxCount; ++b) {
   const auto& s = kSundayHallBoxes[static_cast<std::size_t>(b)];
   const float dx = x - s.x, dz = z - s.z, d2 = dx * dx + dz * dz;
   if (d2 <= bestD2) { bestD2 = d2; best = b; }
  }
 }
 const float dx = x - kSundayHallMoX, dz = z - kSundayHallMoZ, d2 = dx * dx + dz * dz;
 if (d2 <= bestD2) best = kSundayHallMoSpot;
 return best;
}

inline void appendSundayHallPrompt(std::string& out, int spot, bool open) {
 if (spot == kSundayHallMoSpot) { out += open ? "Press Confirm to talk to Mo (Sunday hall)." : "Press Confirm to read Mo's sandwich board."; return; }
 if (spot < 0 || spot >= kSundayHallBoxCount) return;
 out += "Press Confirm to dig through "; out += kSundayHallBoxes[static_cast<std::size_t>(spot)].name; out += '.';
}
inline std::string sundayHallPrompt(int spot, bool open) { std::string s; appendSundayHallPrompt(s, spot, open); return s; }

inline std::string sundayHallClosedText(int day, int hour) {
 return "MO'S SANDWICH BOARD: \"Sunday hall. Junk, indoors, doors open. Sundays 9 to 4.\" Chalked under it: next Sunday is Day " +
        std::to_string(sundayHallNextSunday(day, hour)) + ". (Resting at the counter moves the clock a day.)";
}

struct SundayHallState {
 int day{0};             // the Sunday this hunt belongs to (0: none yet)
 int finds{0};           // requests delivered this Sunday, 0..3
 int holding{-1};        // the requested item in hand, or -1
 bool asked{false};      // Mo has told the current request
 bool paid{false};       // this Sunday's pay is given
 std::array<int, kSundayHallBoxCount> dig{}; // next item index in each box

 void syncDay(int today) {
  if (day == today) return;
  day = today; finds = 0; holding = -1; asked = false; paid = false; dig.fill(0);
 }
 int request() const { return finds < kSundayHallFinds ? sundayHallRequest(day, finds) : -1; }

 // A press at a box: turns up the next thing in it. The requested item
 // (once Mo has asked) goes into the player's hands.
 std::string digBox(int box) {
  if (box < 0 || box >= kSundayHallBoxCount) return "";
  auto& next = dig[static_cast<std::size_t>(box)];
  next = ((next % kSundayHallItemsPerBox) + kSundayHallItemsPerBox) % kSundayHallItemsPerBox;
  const int item = box * kSundayHallItemsPerBox + next;
  next = (next + 1) % kSundayHallItemsPerBox;
  const auto& it = kSundayHallItems[static_cast<std::size_t>(item)];
  std::string text = std::string("You dig through ") + kSundayHallBoxes[static_cast<std::size_t>(box)].name + " and turn up " + it.dug + ".";
  if (holding == item) { text += " You already have it. Take it to Mo."; return text; }
  if (asked && holding < 0 && item == request()) {
   holding = item;
   text += " That's the one Mo's buyer described. Take it to Mo.";
  } else if (asked && finds < kSundayHallFinds) {
   text += " Not what the buyer wants. You put it back.";
  } else {
   text += " Mo doesn't have a buyer for it. You put it back.";
  }
  return text;
 }

 // A press at Mo's table while open: the next request, the hand-over,
 // or, after three finds, the pay. needLabels names who gets paid; the
 // caller grants (see sundayHallPayIngredient) and passes the result.
 enum class MoResult { Ask, Repeat, Delivered, Done };
 MoResult talkMo() {
  if (finds >= kSundayHallFinds) return MoResult::Done;
  if (holding >= 0 && holding == request()) { holding = -1; asked = false; ++finds; return MoResult::Delivered; }
  if (!asked) { asked = true; return MoResult::Ask; }
  return MoResult::Repeat;
 }
};

inline std::string sundayHallAskText(int item, int find) {
 if (item < 0 || item >= kSundayHallItemCount) return "";
 const char* which[kSundayHallFinds] = {"First buyer", "Second buyer", "Last buyer"};
 return std::string("MO: ") + which[std::clamp(find, 0, kSundayHallFinds - 1)] + " of the day wants " + kSundayHallItems[static_cast<std::size_t>(item)].ask +
        ". It's in one of these boxes. Dig.";
}
inline std::string sundayHallDeliveredText(int item) {
 if (item < 0 || item >= kSundayHallItemCount) return "";
 return std::string("MO: That's it. ") + kSundayHallItems[static_cast<std::size_t>(item)].story;
}

// Pay in kind: the first City Pantry noodle or broth (pantry order) a
// player lacks, or -1 when they own them all.
inline int sundayHallPayIngredient(const PlayerLoadout& l) {
 for (int v = 0; v < kPantryVendorCount; ++v) {
  const int idx = pantryIngredientIndex(v);
  if (idx >= 0 && (l.ownedIngredients & (1u << static_cast<unsigned>(idx))) == 0) return idx;
 }
 return -1;
}

inline bool validSundayHall() {
 for (int i = 0; i < kSundayHallItemCount; ++i) {
  const auto& a = kSundayHallItems[static_cast<std::size_t>(i)];
  if (a.id == nullptr || a.dug == nullptr || a.ask == nullptr || a.story == nullptr) return false;
  for (int j = i + 1; j < kSundayHallItemCount; ++j) if (std::string(a.id) == kSundayHallItems[static_cast<std::size_t>(j)].id) return false;
 }
 for (int k = 0; k < 40; ++k) {
  const int day = 7 * (k + 1);
  for (int f = 0; f < kSundayHallFinds; ++f) {
   const int r = sundayHallRequest(day, f);
   if (r < 0 || r >= kSundayHallItemCount) return false;
   for (int g = 0; g < f; ++g) if (sundayHallRequest(day, g) / kSundayHallItemsPerBox == r / kSundayHallItemsPerBox) return false;
  }
 }
 return true;
}
}

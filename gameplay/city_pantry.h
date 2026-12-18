#pragma once
#include <array>
#include <string>
#include "ingredients.h"
#include "loadouts.h"
#include "npc_models.h"
#include "world.h"
namespace ramen {
// City Pantry (exploration, 2026-12-13): eight district vendors who
// keep their own hours, each holding one noodle or broth that is
// otherwise learned by leveling (and, for six of them, by liberating a
// district shop). Finding a vendor while they are open hands that
// ingredient to every present player who lacks it, so a party that
// walks the city at the right hour builds its bowl early. Nothing is
// locked behind them: the level grants and the district shop first
// tastes still grant the same ingredients later.
//
// A vendor's stall is always there. Outside their hours (or, for
// Hollis, outside the rain) the stall sign says when to come back,
// so a closed stall is a reason to return, not a dead end. Every
// vendor's third line is a rumor about the next vendor in the ring,
// so the eight form one chain the city tells you about.
//
// Transient state only (line rotation); the gift itself lands in the
// owned-ingredient bitmask that character profiles already save. No
// new save record.
enum class PantryHours { Window, RainOnly };
struct PantryVendorDef {
 AreaId area;
 float x, z;
 const char* name;
 const char* trade;        // what their stall is, for the prompt
 const char* ingredientId;
 PantryHours hours;
 int openHour, closeHour;  // [open, close) in 24h; may wrap past midnight
 const char* giveLine;
 const char* lines[3];     // lines[2] is the rumor about the next vendor
 const char* closedLine;
 NpcLook look;
 float stallR, stallG, stallB; // awning colour of the stall
};
inline constexpr int kPantryVendorCount = 8;
// Spots are clear of every boss, landmark, door, gate, shop, plaque,
// WooBox, booth, talk candidate and resident lens in their area, with
// the district shops both closed and open (pinned in
// tests/city_pantry_tests.cpp against the live routing).
inline constexpr std::array<PantryVendorDef, kPantryVendorCount> kPantryVendors{{
 {AreaId::Market, 4.5f, -6.0f, "Auntie Lan", "noodle press cart", "thin_alkaline_noodles", PantryHours::Window, 6, 11,
  "AUNTIE LAN: You came early. Good. Kansui water, hard wheat, the press does the rest. Take a bundle, it snaps back like it means it.",
  {"AUNTIE LAN: Forty years of mornings on this corner. The noodles never once came out late.",
   "AUNTIE LAN: Thin noodles are for people in a hurry. I respect people in a hurry.",
   "AUNTIE LAN: My flour comes from a baker in Kelley Square named Wojtek. He works before the sun is up, if you can stand that."},
  "Auntie Lan's noodle press cart is chained up. A tin sign: \"Fresh pressed 6 to 11 in the morning.\"",
  {0.30f,0.44f,0.40f, 0.92f,0.90f,0.86f, 0.70f,0.70f,0.72f, 0.94f,0.f, NpcHeadwear::Hair,NpcFront::Apron,NpcBack::None},
  0.20f,0.55f,0.48f},
 {AreaId::KelleySquare, 1.0f, -6.0f, "Wojtek", "bakery back door", "high_hydration_noodles", PantryHours::Window, 3, 8,
  "WOJTEK: Bread people understand water better than anyone. This dough is wetter than you think it should be. Trust it.",
  {"WOJTEK: Four in the morning is the only honest hour. Nobody is pretending yet.",
   "WOJTEK: The roundabout is quiet now. In two hours it will be a war. I like it now.",
   "WOJTEK: I trade loaves with Sister Jo on the Common. She feeds whoever walks in around lunch, and her broth is thick enough to stand a spoon in."},
  "Wojtek's bakery door is shut and the ovens are cold. Chalk on the brick: \"Dough at 3 AM, gone by 8.\"",
  {0.86f,0.84f,0.80f, 0.96f,0.96f,0.94f, 0.52f,0.40f,0.24f, 1.03f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Towel},
  0.78f,0.62f,0.34f},
 {AreaId::WorcesterCommon, -3.0f, -7.0f, "Sister Jo", "lunch table", "paitan_broth", PantryHours::Window, 11, 14,
  "SISTER JO: Sit, eat, then take some home. Paitan is just patience with the lid on. Bones boiled hard until the broth turns to milk.",
  {"SISTER JO: Nobody here asks who you are. They ask if you've eaten.",
   "SISTER JO: I have fed three mayors and one very rude seagull. The seagull came back more often.",
   "SISTER JO: My chicken bones come from Tilly out by Lake Quinsigamond. She's up with her hens in the morning and gone by noon."},
  "Sister Jo's lunch table is folded against the fence. A taped card: \"Lunch 11 to 2. Everyone eats.\"",
  {0.18f,0.20f,0.30f, 0.90f,0.90f,0.92f, 0.62f,0.62f,0.64f, 0.97f,0.f, NpcHeadwear::Hood,NpcFront::Scarf,NpcBack::Ladle},
  0.62f,0.24f,0.26f},
 {AreaId::QuinsigamondLake, -3.0f, -6.0f, "Tilly", "egg stand", "chicken_broth", PantryHours::Window, 7, 12,
  "TILLY: The hens are honest, so the broth is honest. Clear, gold, nothing hiding in it. Take a jar.",
  {"TILLY: Every one of my hens has a name. Every one of them ignores it.",
   "TILLY: After what the big birds did to this city, people look at my hens funny. My hens look right back.",
   "TILLY: When it rains, Hollis drags his bone cart under the canal footbridge. Only when it rains. Smell it before you see it."},
  "Tilly's egg stand has an empty crate and an honor box. A painted board: \"Eggs and broth, 7 to noon.\"",
  {0.56f,0.42f,0.26f, 0.84f,0.80f,0.62f, 0.86f,0.54f,0.24f, 0.95f,0.f, NpcHeadwear::WideBrim,NpcFront::Apron,NpcBack::Satchel},
  0.86f,0.74f,0.30f},
 {AreaId::Canal, 5.5f, -5.5f, "Hollis", "bone broth cart", "tonkotsu_broth", PantryHours::RainOnly, 0, 24,
  "HOLLIS: Rain brings them in and the pot keeps them here. Eighteen hours of pork bone. Take a quart before the sky clears.",
  {"HOLLIS: Dry days I sleep. Wet days I cook. It's a simple arrangement.",
   "HOLLIS: The canal used to carry boats. Now it carries the smell of my broth. I call that progress.",
   "HOLLIS: Pia rolls thick noodles behind her uncle's place on Shrewsbury Street, evenings. Tell her the bone man sent you."},
  "Hollis's bone broth cart sits under a tarp by the footbridge. A soggy note: \"Open when it rains.\"",
  {0.24f,0.30f,0.36f, 0.62f,0.56f,0.44f, 0.30f,0.24f,0.20f, 1.05f,0.f, NpcHeadwear::FlatCap,NpcFront::Apron,NpcBack::Ladle},
  0.30f,0.38f,0.46f},
 {AreaId::ShrewsburyStreet, -2.5f, 0.0f, "Pia", "pasta window", "thick_wavy_noodles", PantryHours::Window, 16, 21,
  "PIA: Nonno says ramen is just pasta that went to sea. I say these waves hold sauce better than anything he ever made. Take some, don't tell him.",
  {"PIA: I roll in the window so the street can watch. Half the tips are for the show.",
   "PIA: Dinner rush starts at six. Before that it's just me, the flour, and the radio.",
   "PIA: My greens come from Ren in Elm Park. Ren forages in the afternoon and talks to the trees. The trees seem fine with it."},
  "Pia's pasta window is shuttered. Flour handprints on the glass and a sign: \"Rolling 4 to 9.\"",
  {0.70f,0.18f,0.22f, 0.96f,0.94f,0.90f, 0.20f,0.12f,0.08f, 0.96f,0.f, NpcHeadwear::Headband,NpcFront::Apron,NpcBack::None,0.96f,0.94f,0.90f},
  0.74f,0.18f,0.20f},
 {AreaId::ElmPark, -0.5f, 1.0f, "Ren", "forager's basket", "vegetable_broth", PantryHours::Window, 14, 19,
  "REN: Kombu, burdock, shiitake stems, the onion ends nobody wants. Simmer it gently and the park gives you a broth. Here.",
  {"REN: The pond ducks and I have an understanding. I do not take their cress.",
   "REN: Olmsted's paths bend so you slow down. Most people still walk them like a hallway.",
   "REN: The only one who out-works me is Abe on Norwich Street. Night shift at the machine shop. He built a noodle extruder out of a lathe."},
  "Ren's basket hangs from a branch, empty. A pressed leaf is pinned to it with a note: \"Back in the afternoon, 2 to 7.\"",
  {0.30f,0.46f,0.24f, 0.70f,0.62f,0.44f, 0.24f,0.18f,0.14f, 0.98f,0.f, NpcHeadwear::Hood,NpcFront::Scarf,NpcBack::Satchel},
  0.34f,0.56f,0.28f},
 {AreaId::NorwichStreet, -2.5f, -4.5f, "Abe", "shop-door extruder", "firm_low_hydration_noodles", PantryHours::Window, 21, 3,
  "ABE: Low water, high pressure, tolerances to the hundredth. These noodles do not flinch. Neither should you.",
  {"ABE: Day shift makes parts. Night shift makes parts and noodles. Guess which shift is happier.",
   "ABE: The lathe hums. The extruder hums back. We get along.",
   "ABE: Want noodles that don't wait for anybody? Auntie Lan at the Market, early mornings. She taught me what a good snap sounds like."},
  "Abe's machine shop door is padlocked. Stenciled on the steel: \"Night shift 9 PM to 3 AM. Knock loud.\"",
  {0.28f,0.32f,0.40f, 0.50f,0.48f,0.44f, 0.46f,0.44f,0.42f, 1.04f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Towel},
  0.42f,0.42f,0.46f},
}};

inline constexpr float kPantryTalkRadius2 = 2.25f; // 1.5 units, the resident lens

// Open right now: hour window (wrapping past midnight) or felt rain.
inline bool pantryVendorOpen(const PantryVendorDef& v, int hour, bool rainFelt) {
 if (v.hours == PantryHours::RainOnly) return rainFelt;
 if (hour < 0 || hour > 23) return false;
 if (v.openHour <= v.closeHour) return hour >= v.openHour && hour < v.closeHour;
 return hour >= v.openHour || hour < v.closeHour;
}
inline int nearestPantryVendor(AreaId area, float x, float z) {
 int best = -1;
 float bestD2 = kPantryTalkRadius2;
 for (int i = 0; i < kPantryVendorCount; ++i) {
  const auto& v = kPantryVendors[static_cast<std::size_t>(i)];
  if (v.area != area) continue;
  const float dx = x - v.x, dz = z - v.z, d2 = dx * dx + dz * dz;
  if (d2 <= bestD2) { bestD2 = d2; best = i; }
 }
 return best;
}
inline int pantryIngredientIndex(int vendor) {
 if (vendor < 0 || vendor >= kPantryVendorCount) return -1;
 return ingredientIndex(kPantryVendors[static_cast<std::size_t>(vendor)].ingredientId);
}
// Present players (presence bits) who do not own the vendor's ingredient.
inline unsigned pantryNeedMask(int vendor, unsigned presence, const std::array<PlayerLoadout, 12>& loadouts) {
 const int idx = pantryIngredientIndex(vendor);
 if (idx < 0) return 0u;
 unsigned need = 0u;
 for (unsigned p = 0; p < 12; ++p) {
  if ((presence & (1u << p)) == 0) continue;
  if ((loadouts[p].ownedIngredients & (1u << static_cast<unsigned>(idx))) == 0) need |= 1u << p;
 }
 return need;
}
// The guide line, appended in place: the guide is rebuilt every frame
// and holds an allocation ceiling (perf_depth4), so no temporaries.
inline void appendPantryPrompt(std::string& out, int vendor, bool open) {
 if (vendor < 0 || vendor >= kPantryVendorCount) return;
 const auto& v = kPantryVendors[static_cast<std::size_t>(vendor)];
 if (open) { out += "Press Confirm to talk to "; out += v.name; out += " ("; out += v.trade; out += ")."; return; }
 out += "Press Confirm to read the sign on "; out += v.name; out += "'s "; out += v.trade; out += '.';
}
// An open stall that still holds a gift for someone present says so
// on the prompt, before the press: the stall is otherwise one more
// person to talk to, and nothing hinted that walking up at the right
// hour builds the bowl early. Appended in place (no temporaries).
inline void appendPantryGiftNote(std::string& out, int vendor) {
 const int idx = pantryIngredientIndex(vendor);
 if (idx < 0) return;
 out += " Gift here: "; out += kIngredients[static_cast<std::size_t>(idx)].name; out += " for the Bowl Builder.";
}
inline std::string pantryPrompt(int vendor, bool open) {
 if (vendor < 0 || vendor >= kPantryVendorCount) return "";
 const auto& v = kPantryVendors[static_cast<std::size_t>(vendor)];
 if (open) return std::string("Press Confirm to talk to ") + v.name + " (" + v.trade + ").";
 return std::string("Press Confirm to read the sign on ") + v.name + "'s " + v.trade + ".";
}
// "When" phrase for the closed sign and the guide's pantry list.
inline std::string pantryHoursPhrase(const PantryVendorDef& v) {
 if (v.hours == PantryHours::RainOnly) return "in the rain";
 const auto h12 = [](int h) { const int hh = h % 12 == 0 ? 12 : h % 12; return std::to_string(hh) + (h < 12 || h == 24 ? " AM" : " PM"); };
 return h12(v.openHour) + " to " + h12(v.closeHour);
}

struct CityPantryState {
 std::array<int, kPantryVendorCount> lineIndex{};
 // One press at an open stall: the gift (when a present player lacks
 // the ingredient) or the next rotating line. Grants only to the
 // players in needMask; the caller computes it from presence.
 std::string talk(int vendor, unsigned needMask, std::array<PlayerLoadout, 12>& loadouts,
                  const std::string& recipients) {
  if (vendor < 0 || vendor >= kPantryVendorCount) return "";
  const auto& v = kPantryVendors[static_cast<std::size_t>(vendor)];
  if (needMask != 0u) {
   for (unsigned p = 0; p < 12; ++p) if ((needMask & (1u << p)) != 0) grantIngredient(loadouts[p], v.ingredientId);
   const int idx = pantryIngredientIndex(vendor);
   std::string out = v.giveLine;
   if (idx >= 0) {
    const auto& ing = kIngredients[static_cast<std::size_t>(idx)];
    out += "\nNew in the Bowl Builder for " + recipients + ": " + ing.name + " (" + ing.effect + ").";
   }
   out += "\n";
   out += v.lines[2]; // the rumor rides every gift, so the chain is never missed
   return out;
  }
  int& slot = lineIndex[static_cast<std::size_t>(vendor)];
  if (slot < 0 || slot > 2) slot = 0; // corrupt rotation normalizes
  const int li = slot;
  slot = (li + 1) % 3;
  return v.lines[li];
 }
};
} // namespace ramen

#pragma once
#include <array>
#include <cmath>
#include <string>
#include "npc_models.h"
#include "world.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 5: 8 authored walk-up residents populating Wave 2's
// Shrewsbury Street (East Side / Restaurant Row) and Elm Park (Highland Street).
// Transient rotation only (zero save impact), keeping kWalkupSpeakerCount == 38
// in walkup_speakers.h untouched so all legacy Feel Alive A11 pins stay green.
struct Wave2ResidentDef {
 AreaId area;
 float x, z;
 const char* name;
 const char* lines[3];
 const char* liberatedLine;
 const char* settledLine; // campaign complete, once per session (depth pass 3)
 NpcLook look;
};

inline constexpr int kWave2ResidentCount = 8;
inline constexpr std::array<Wave2ResidentDef, kWave2ResidentCount> kWave2Residents{{
 // Shrewsbury Street (4 residents, clear of BrothBroker (5,3), Chef Nino (0,-2.5), Griffins (-4.2,4.2), WooBox (4.2,-4.8))
 {AreaId::ShrewsburyStreet, -5.0f, -3.2f, "Nonno Gianni",
  {"NONNO GIANNI: Semolina, alkaline wheat: call it pasta or ramen, if the broth is weak, the East Side will tell you.",
   "NONNO GIANNI: Shrewsbury Street smells like garlic oil and red sauce by five o'clock. Best block in 01604.",
   "NONNO GIANNI: Back in the eighties they called Worcester the Paris of the Eighties. We just kept cooking."},
  "NONNO GIANNI: Restaurant Row is humming again! Pull up a chair, the red awnings are open late.",
  "NONNO GIANNI: The street is ours again. Sit. Nobody saves a city on an empty stomach.",
  {0.34f,0.28f,0.24f, 0.90f,0.88f,0.84f, 0.88f,0.88f,0.90f, 1.00f,0.f, NpcHeadwear::FlatCap,NpcFront::Apron,NpcBack::Cane}},
 {AreaId::ShrewsburyStreet, -2.5f, 3.2f, "Valerie",
  {"VALERIE: Go look at the two stone griffins by East Park. One tail points at Shrewsbury Street, one points into the park. Nobody fixed it since 1916.",
   "VALERIE: Wiping down patio tables under the red awnings before the dinner crowd walks up from Kelley Square.",
   "VALERIE: If someone tells you there's a better broth flight in Central Mass, ask if they've walked Restaurant Row."},
  "VALERIE: No more trading-floor shouting down the street, just clinking spoons and happy regulars.",
  "VALERIE: Regulars, spoons, no shouting. This is the Restaurant Row I signed up for.",
  {0.76f,0.22f,0.24f, 0.95f,0.92f,0.88f, 0.20f,0.14f,0.12f, 0.98f,0.f, NpcHeadwear::Hair,NpcFront::Apron,NpcBack::Towel}},
 {AreaId::ShrewsburyStreet, 2.8f, -3.5f, "Dante",
  {"DANTE: On break from the line. Eighteen-hour pork bones simmering out back and the whole street knows it.",
   "DANTE: Somebody left a folding lawn chair in a shoveled scooter spot outside. Nobody's brave enough to touch it.",
   "DANTE: Watch the neon come up over Shrewsbury Street after dusk, beats any highway view."},
  "DANTE: Shifts feel lighter now that the shouting down the street stopped. Come grab a hot bowl whenever you pass through.",
  "DANTE: Line is calm, street is calm. First shift in months that feels like cooking.",
  {0.22f,0.24f,0.28f, 0.92f,0.92f,0.94f, 0.16f,0.12f,0.10f, 1.02f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Towel}},
 {AreaId::ShrewsburyStreet, 2.2f, 3.6f, "Carmela",
  {"CARMELA: Just ran the East Side Trail from Cristoforo Colombo Park down toward Lake Quinsigamond and back.",
   "CARMELA: Seven hills in Worcester means every jog is uphill both ways, somehow.",
   "CARMELA: The lake breeze hits Shrewsbury Street right around sundown. Perfect cooldown."},
  "CARMELA: Ran the whole East Side loop without a single broth-market detour. Feels like home again.",
  "CARMELA: Whole East Side, no detours, no wings. I forgot home could feel this easy.",
  {0.20f,0.54f,0.44f, 0.88f,0.84f,0.72f, 0.26f,0.16f,0.12f, 0.96f,0.f, NpcHeadwear::Headband,NpcFront::Scarf,NpcBack::None}},
 // Elm Park (4 residents, clear of BlizzardBroody (0,0)/snowfield, Chef Mei (0,-2.5), Bridges (-4.2,4.2), WooBox (4.2,4.8))
 {AreaId::ElmPark, -4.8f, -3.2f, "Maeve",
  {"MAEVE: Sketching the 1909 Olmsted Brothers pond paths for studio. The red footbridge arch frames Highland Street perfectly.",
   "MAEVE: Elm Park was bought by Worcester in 1854, one of the oldest public park purchases in the country.",
   "MAEVE: Every WPI student walks through here at least once trying to solve a problem set in the cold air."},
  "MAEVE: The frost cleared right off the footbridge! Best sketching light in 01609.",
  "MAEVE: I drew the footbridge without shadows today. First page like that in a year.",
  {0.28f,0.36f,0.62f, 0.82f,0.30f,0.28f, 0.58f,0.28f,0.16f, 0.97f,0.f, NpcHeadwear::Hood,NpcFront::Scarf,NpcBack::Notebook}},
 {AreaId::ElmPark, 4.6f, -3.0f, "Arthur",
  {"ARTHUR: Please don't toss noodles to the pond ducks. Broth sodium is terrible for waterfowl. Eat the whole bowl yourself.",
   "ARTHUR: Taught thirty years up on Highland Street. These benches haven't moved an inch, and neither have I.",
   "ARTHUR: You can see Newton Hill rising right behind the trees when the leaves drop."},
  "ARTHUR: Quiet pond, warm kiosk, and no whiteout squalls. That's the Elm Park I remember.",
  "ARTHUR: Quiet pond, settled city. Thirty years teaching and this is my favorite lesson.",
  {0.44f,0.38f,0.30f, 0.68f,0.24f,0.22f, 0.82f,0.82f,0.84f, 1.00f,0.f, NpcHeadwear::WideBrim,NpcFront::Tie,NpcBack::Satchel}},
 {AreaId::ElmPark, -2.6f, 3.6f, "Jules",
  {"JULES: Checking the pond ice every morning. When it's too soft here, everyone heads downtown to the Worcester Common Oval.",
   "JULES: Yuzu-shio from Chef Mei's kiosk after a cold loop around the park is unbeatable.",
   "JULES: Worcester winters build character, and very strong opinions about broth temperature."},
  "JULES: The squalls settled and the breeze off the pond keeps you moving. Love this park.",
  "JULES: Pond is calm, kiosk is warm, nobody is watching the sky. Good winter.",
  {0.72f,0.30f,0.22f, 0.92f,0.88f,0.82f, 0.18f,0.16f,0.14f, 0.99f,0.f, NpcHeadwear::Cap,NpcFront::Scarf,NpcBack::None}},
 {AreaId::ElmPark, 2.6f, 3.4f, "Tessa",
  {"TESSA: Walking the dogs past the Highland three-deckers. Half the porches have a view straight into the park.",
   "TESSA: My beagle tries to follow every ramen steam cloud from the kiosk to the red bridge.",
   "TESSA: You can tell a real Woostah local by how fast they give directions using places that closed twenty years ago."},
  "TESSA: Both pups are thrilled the snow squalls settled down. Elm Park is back to normal!",
  "TESSA: Both pups asleep on the porch, steam from the kiosk, nowhere to rush. We made it.",
  {0.36f,0.52f,0.32f, 0.86f,0.66f,0.28f, 0.32f,0.22f,0.14f, 0.96f,0.f, NpcHeadwear::Hair,NpcFront::Scarf,NpcBack::Satchel}},
}};

// Recognition lines (named NPC depth, 2026-12-09), resident-table
// order, same transient contract as the walk-up speakers: once a
// player has heard a resident's whole rotation and comes back, that
// talk gains this coda, once per session, never saved.
inline constexpr std::array<const char*,8> kWave2RecognitionLines{{
 "NONNO GIANNI: You are family now. Sit, I will decide what you are eating.",
 "VALERIE: Patio regular. Your table is the one the griffins watch.",
 "DANTE: Break buddy. If the line asks, you never saw me sitting down.",
 "CARMELA: Trail regular. Next loop, you are setting the pace up the hill.",
 "MAEVE: Studio regular. You are in the margin of every sketch now.",
 "ARTHUR: Bench regular. The ducks know you, and so do I. That is enough.",
 "JULES: Pond regular. Ice report first, kiosk bowl second. Our ritual.",
 "TESSA: The dogs pull toward you now. That is the highest local honor there is.",
}};

struct Wave2ResidentsState {
 std::array<int, kWave2ResidentCount> lineIndex{};
 std::array<bool, kWave2ResidentCount> liberatedTold{};
 std::array<bool, kWave2ResidentCount> settledTold{};
 std::array<int, kWave2ResidentCount> talkCount{};
 int nearest(AreaId area, float x, float z) const {
  int best = -1;
  float bestD2 = 2.25f;
  for (int i = 0; i < kWave2ResidentCount; ++i) {
   const auto& r = kWave2Residents[static_cast<std::size_t>(i)];
   if (r.area != area) continue;
   const float dx = x - r.x, dz = z - r.z, d2 = dx * dx + dz * dz;
   if (d2 <= bestD2) { bestD2 = d2; best = i; }
  }
  return best;
 }
 std::string talk(int idx, bool districtLiberated, bool campaignComplete=false) {
  if (idx < 0 || idx >= kWave2ResidentCount) return "";
  const auto& r = kWave2Residents[static_cast<std::size_t>(idx)];
  if (campaignComplete && !settledTold[static_cast<std::size_t>(idx)]) {
   settledTold[static_cast<std::size_t>(idx)] = true;
   // Settled supersedes liberated (depth pass 4): a resident first
   // met after Susano falls does not follow the settled line with
   // the older district-relief line on the next talk.
   liberatedTold[static_cast<std::size_t>(idx)] = true;
   return r.settledLine;
  }
  if (districtLiberated && !liberatedTold[static_cast<std::size_t>(idx)]) {
   liberatedTold[static_cast<std::size_t>(idx)] = true;
   return r.liberatedLine;
  }
  int& slot = lineIndex[static_cast<std::size_t>(idx)];
  if (slot < 0 || slot > 2) slot = 0; // corrupt rotation normalizes (depth 5)
  const int li = slot;
  lineIndex[static_cast<std::size_t>(idx)] = (li + 1) % 3;
  std::string out = r.lines[li];
  auto& heard = talkCount[static_cast<std::size_t>(idx)];
  if (heard < 0 || heard > 4) heard = heard < 0 ? 0 : 4; // corrupt count normalizes
  const bool recognition = heard == 3;
  if (heard < 4) heard++;
  if (recognition) { out += " "; out += kWave2RecognitionLines[static_cast<std::size_t>(idx)]; }
  return out;
 }
};
} // namespace ramen

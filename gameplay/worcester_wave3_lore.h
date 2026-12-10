#pragma once
#include <array>
#include <cstring>
#include <locale>
#include <sstream>
#include <string>
#include "historical_landmarks.h"
#include "party_address.h"
#include "restaurant.h" // mealHash
#include "world.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 4 (D-LW6): 8 additional SourceVerified Worcester, MA
// landmarks & quirky historical plaques (especially populating Wave 2's Elm Park
// and Shrewsbury Street), plus authentic Worcester ZIP codes & street culture.
// Follows historical_landmarks.h rules strictly:
//  - Every historical fact is SourceVerified with real citations (verified 2026-12-07).
//  - Zero fabricated dates, zero contemporary operating-status claims.
//  - Fictional ramen jokes are explicitly separated from real history.
inline constexpr int kWave3LandmarkCount = 8;
inline constexpr std::array<HistoricalLandmark, kWave3LandmarkCount> kWave3Landmarks{{
 {"east_park_griffins", "Cristoforo Colombo Park (East Park) Stone Griffins", "East Park Griffins",
  "Shrewsbury Street, Worcester, Massachusetts", "early_20th_century",
  "Two carved stone griffins salvaged from Worcester's 1875 Union Railroad Station train shed were hauled by horse and sled to Cristoforo Colombo Park (East Park) on Shrewsbury Street in 1916 to flank the park gate; they were installed mismatched so one griffin's tail faces Shrewsbury Street while the other's tail faces into the park.",
  {"condensed placement on Shrewsbury Street", "in-game plaque paraphrases the verified fact"}, 2,
  HistoricalVerification::SourceVerified,
  "City of Worcester Parks; Great American Stations; Discover Central MA. Verified 2026-12-07."},
 {"elm_park_bridges", "Elm Park Arched Footbridges & 1909 Olmsted Redesign", "Elm Park Red Bridge Plaque",
  "Highland Street, Elm Park, Worcester, Massachusetts", "early_20th_century",
  "Deeded to Worcester in March 1854 for $11,257 as one of the earliest municipal park purchases in the United States, Elm Park was redesigned beginning in 1909 by the Olmsted Brothers, adding winding pond paths, curbing, and picturesque arched footbridges.",
  {"placed directly beside the Elm Park footbridge", "in-game plaque paraphrases the verified fact"}, 2,
  HistoricalVerification::SourceVerified,
  "City of Worcester; National Park Service NRHP; Park Spirit Worcester. Verified 2026-12-07."},
 {"robert_goddard", "Dr. Robert H. Goddard", "Goddard Rocketry Plaque",
  "Worcester Polytechnic Institute & Clark University, Worcester, Massachusetts", "early_20th_century",
  "Born in Worcester, Dr. Robert H. Goddard earned his B.S. in physics from WPI in 1908 and his M.A. (1910) and Ph.D. (1911) from Clark University, where he taught physics and developed the rocketry calculations behind the world's first liquid-fueled rocket launch on March 16, 1926 in neighboring Auburn.",
  {"condensed placement on Norwich Street near the WPI link", "in-game plaque paraphrases the verified fact"}, 2,
  HistoricalVerification::SourceVerified,
  "NASA; WPI Archives; Clark University. Verified 2026-12-07."},
 {"freud_clark_1909", "Sigmund Freud's 1909 Clark University Lectures", "1909 Clark Lecture Marker",
  "Clark University, Worcester, Massachusetts", "early_20th_century",
  "In September 1909, Clark University president G. Stanley Hall hosted Sigmund Freud (joined by Carl Jung) for Clark's 20th anniversary conference in Worcester; Freud delivered five lectures introducing psychoanalysis to the United States on his only visit to America.",
  {"condensed placement on Worcester Common near the Clark geometry hall", "in-game quip separates ramen humor from verified history"}, 2,
  HistoricalVerification::SourceVerified,
  "Clark University Archives; MassMoments. Verified 2026-12-07."},
 {"major_taylor", "Marshall \"Major\" Taylor Memorial", "Major Taylor Monument Plaque",
  "Salem Square, Worcester Public Library, Worcester, Massachusetts", "contemporary",
  "Dedicated May 21, 2008 outside the Worcester Public Library at Salem Square, Antonio Tobias Mendez's bronze monument honors 1899 world sprint cycling champion Marshall \"Major\" Taylor, who lived and raced in Worcester; it was Worcester's first monument dedicated to an individual African American.",
  {"condensed placement near the Kelley Square library stacks", "celebrates Worcester's car-free bicycle and scooter streets"}, 2,
  HistoricalVerification::SourceVerified,
  "Major Taylor Association; Discover Central MA. Verified 2026-12-07."},
 {"coes_monkey_wrench", "Loring Coes Screw-Adjustable Wrench", "Coes Wrench Plaque",
  "Coes Square, Worcester, Massachusetts", "mid_19th_century",
  "Worcester inventor Loring Coes, working with his brother Aury, received U.S. patent #2,054 on April 16, 1841 for the one-handed screw-adjustable wrench, widely known as the monkey wrench, launching decades of toolmaking in Worcester.",
  {"condensed placement in the Canal District", "in-game plaque paraphrases the verified fact"}, 2,
  HistoricalVerification::SourceVerified,
  "Worcester Historical Museum; Alloy Artifacts; Wikipedia (Loring Coes). Verified 2026-12-07."},
 {"oread_shredded_wheat", "Henry Perky's Shredded Wheat & Oread Institute", "Oread Culinary Plaque",
  "Oread Hill, Worcester, Massachusetts", "late_19th_century",
  "Shredded Wheat inventor Henry D. Perky moved his cereal machinery company to Worcester in 1895 and founded the Oread Institute domestic-science culinary school in Worcester in 1898 before later relocating manufacturing to Niagara Falls.",
  {"condensed placement on Portland Street", "playful ramen-city contrast kept separate from the historical fact"}, 2,
  HistoricalVerification::SourceVerified,
  "Worcester Historical Museum; Wikipedia (Henry Perky). Verified 2026-12-07."},
 {"polar_seltzer_1882", "Worcester 1882 Seltzer & Rooftop Polar Bear Tradition", "508 Skyline Bear Plaque",
  "Interstate 290 corridor, Worcester, Massachusetts", "late_19th_century",
  "Carbonated beverage bottling took root in Worcester in 1882; generations of travelers passing along Interstate 290 have looked up for Worcester's giant inflatable rooftop polar bear mascot waving over the highway.",
  {"condensed placement in the Canal District near Polar Ramen Park", "in-game skyline parody bear waves a ramen ladle"}, 2,
  HistoricalVerification::SourceVerified,
  "Worcester Historical Museum; Wikipedia (Polar Beverages). Verified 2026-12-07."},
}};

struct Wave3PlaqueDef {
 int index;
 const char* id;
 AreaId area;
 float x, z;
 const char* title;
 const char* body;
 const char* quip;
};

inline constexpr std::array<Wave3PlaqueDef, kWave3LandmarkCount> kWave3Plaques{{
 {0, "east_park_griffins", AreaId::ShrewsburyStreet, -4.2f, 4.2f, "East Park Griffins (1916)",
  "Two carved stone griffins from Worcester's 1875 Union Station train shed were hauled to Shrewsbury Street by horse and sled in 1916. Look closely: one griffin's tail faces Shrewsbury Street while the other's tail faces into the park.",
  "Even the statues on Shrewsbury Street refuse to agree on directions."},
 {1, "elm_park_bridges", AreaId::ElmPark, -4.2f, 4.2f, "Elm Park Red Bridges (1854 / 1909)",
  "Deeded to Worcester in March 1854 for $11,257, Elm Park was redesigned starting in 1909 by the Olmsted Brothers with winding pond paths and iconic arched footbridges.",
  "Best place in 01609 to walk off a three-ajitama lunch."},
 {2, "robert_goddard", AreaId::NorwichStreet, -4.2f, 4.8f, "Dr. Robert H. Goddard (WPI '08 / Clark '11)",
  "Born in Worcester, Robert H. Goddard earned his physics degrees at WPI (1908) and Clark University (1911), developing the math behind the world's first liquid-fueled rocket launch on March 16, 1926 in neighboring Auburn.",
  "Technocopia still tries to use his equations to boil broth faster."},
 {3, "freud_clark_1909", AreaId::WorcesterCommon, -4.5f, 5.2f, "Freud at Clark University (Sept 1909)",
  "In September 1909, Sigmund Freud made his only trip to America to deliver five lectures at Clark University in Worcester, invited by president G. Stanley Hall.",
  "Even Freud could not explain why everyone in Woostah orders ramen for every meal."},
 {4, "major_taylor", AreaId::KelleySquare, 4.5f, 4.8f, "Major Taylor Monument (Dedicated 2008)",
  "Dedicated May 21, 2008 outside the Worcester Public Library at Salem Square, the bronze monument honors 1899 world sprint cycling champion Marshall \"Major\" Taylor, Worcester's first monument to an individual African American.",
  "No cars anywhere in Woostah, Major Taylor would approve of the two-wheel speed."},
 {5, "coes_monkey_wrench", AreaId::Canal, -4.5f, 5.2f, "Loring Coes Screw-Wrench (1841)",
  "Worcester inventor Loring Coes patented the one-handed screw-adjustable monkey wrench on April 16, 1841, powering generations of Worcester machine shops.",
  "Handy for tightening pressure kettles along Harding Street."},
 {6, "oread_shredded_wheat", AreaId::PortlandStreet, -4.2f, 5.2f, "Shredded Wheat & Oread Institute (1895)",
  "Henry D. Perky moved Shredded Wheat production to Worcester in 1895 and opened the Oread Institute culinary school in 1898 before relocating to Niagara Falls.",
  "Worcester briefly considered becoming a shredded-wheat city before ramen won unanimously."},
 {7, "polar_seltzer_1882", AreaId::Canal, 4.5f, 5.2f, "508 Skyline Polar Bear Tradition (1882)",
  "Worcester's local seltzer bottling tradition began in 1882, and highway travelers know the skyline by its giant inflatable polar bear waving above the viaduct.",
  "In this Woostah, the rooftop bear waves a giant soup ladle at the Canal District."},
}};

inline const char* districtZipCode(AreaId area) {
 switch (area) {
  case AreaId::Market:
  case AreaId::KelleySquare: return "01610";
  case AreaId::Canal:
  case AreaId::QuinsigamondLake:
  case AreaId::ShrewsburyStreet: return "01604";
  case AreaId::ElmPark: return "01609";
  case AreaId::WorcesterCommon:
  case AreaId::PortlandStreet:
  case AreaId::TechnocopiaLobby:
  case AreaId::TechnocopiaResearch:
  case AreaId::SouthbridgeStreet:
  case AreaId::NorwichStreet: return "01608";
  default: return ""; // corrupt area fabricates no ZIP
 }
}

inline constexpr const char* kParisOfTheEightiesSign = "WOOSTAH: PARIS OF THE EIGHTIES (AND THE BROTH OF TODAY), HEART OF THE COMMONWEALTH";
inline constexpr const char* kSpaceSaverChairLine = "A folding lawn chair guards an empty shoveled scooter spot. Nobody drives cars in Woostah, and nobody dares move the chair.";

struct Wave3LoreState {
 std::uint8_t foundMask{0};
 int totalExamined{0};
 int foundCount() const {
  int n = 0;
  for (int i = 0; i < kWave3LandmarkCount; ++i) if ((foundMask & (1u << static_cast<unsigned>(i))) != 0) ++n;
  return n;
 }
 bool allFound() const { return foundCount() == kWave3LandmarkCount; }
 int nearestPlaque(AreaId area, float x, float z) const {
  int best = -1;
  float bestD2 = 2.25f;
  for (const auto& p : kWave3Plaques) {
   if (p.area != area) continue;
   const float dx = x - p.x, dz = z - p.z, d2 = dx * dx + dz * dz;
   if (d2 <= bestD2) { bestD2 = d2; best = p.index; }
  }
  return best;
 }
 std::string examine(int idx, const PartyView& party) {
  if (idx < 0 || idx >= kWave3LandmarkCount) return "";
  const auto& p = kWave3Plaques[static_cast<std::size_t>(idx)];
  const bool reread = (foundMask & (1u << static_cast<unsigned>(idx))) != 0;
  foundMask = static_cast<std::uint8_t>(foundMask | (1u << static_cast<unsigned>(idx)));
  totalExamined = std::min(100000, std::max(0, totalExamined) + 1);
  std::string out = std::string(p.title) + (reread ? " (in Field Guide): " : " [NEW 508 LORE]: ");
  out += p.body;
  out += ", ";
  out += p.quip;
  if (!party.solo()) out += " (" + namesOf(party) + " nod in appreciation.)";
  return out;
 }
};

inline bool validWave3Landmarks() {
 for (int i = 0; i < kWave3LandmarkCount; ++i) {
  const auto& l = kWave3Landmarks[static_cast<std::size_t>(i)];
  if (!l.id || !*l.id || !l.realName || !*l.realName || !l.fact || !*l.fact || !l.source || !*l.source) return false;
  if (l.verification != HistoricalVerification::SourceVerified) return false;
  if (std::strstr(l.fact, "currently operating") != nullptr || std::strstr(l.fact, "open now") != nullptr) return false;
  const auto& p = kWave3Plaques[static_cast<std::size_t>(i)];
  if (p.index != i || !p.id || std::strcmp(p.id, l.id) != 0) return false;
  if (static_cast<int>(p.area) < 0 || static_cast<int>(p.area) >= 12) return false;
  if (!p.title || !*p.title || !p.body || !*p.body || !p.quip || !*p.quip) return false;
  if (!(p.x == p.x) || !(p.z == p.z)) return false;
 }
 return true;
}

inline std::string saveWave3Lore(const Wave3LoreState& st) {
 const std::string payload = std::to_string(static_cast<int>(st.foundMask)) + " " + std::to_string(st.totalExamined);
 return "RTWORCESTER 1 " + std::to_string(mealHash(payload)) + "\n" + payload;
}

inline bool loadWave3Lore(const std::string& text, Wave3LoreState& destination) {
 if (text.size() > 512) return false;
 const auto nl = text.find('\n');
 if (nl == std::string::npos) return false;
 std::istringstream h(text.substr(0, nl));
 h.imbue(std::locale::classic());
 std::string magic;
 int version{};
 std::uint32_t hash{};
 if (!(h >> magic >> version >> hash) || magic != "RTWORCESTER" || version != 1) return false;
 h >> std::ws;
 if (!h.eof()) return false;
 const std::string payload = text.substr(nl + 1);
 if (mealHash(payload) != hash) return false;
 std::istringstream s(payload);
 s.imbue(std::locale::classic());
 int mask{-1}, total{-1};
 if (!(s >> mask >> total) || mask < 0 || mask > 255 || total < 0 || total > 100000) return false;
 s >> std::ws;
 if (!s.eof()) return false;
 // Canonical payload only, and a pair play can produce: every found
 // plaque was examined at least once.
 if (payload != std::to_string(mask) + " " + std::to_string(total)) return false;
 int found = 0;
 for (int i = 0; i < kWave3LandmarkCount; ++i) if ((mask & (1 << i)) != 0) ++found;
 if (total < found) return false;
 if (text.substr(0, nl) != "RTWORCESTER 1 " + std::to_string(hash)) return false;
 destination.foundMask = static_cast<std::uint8_t>(mask);
 destination.totalExamined = total;
 return true;
}
} // namespace ramen

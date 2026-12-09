#pragma once
#include <array>
#include <cstdint>
#include <locale>
#include <sstream>
#include <string>
#include "public_art.h"
#include "restaurant.h" // mealHash
#include "world.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 4: 10 OriginalInspiredAsset painted utility signal
// boxes ("WooBoxes", ArtCategory::WooBox in public_art.h) — one per outdoor
// Worcester district. Inspecting all 10 awards the "508 Street Curator" title!
struct WooBoxDef {
 int index;
 const char* id;
 AreaId area;
 float x, z;
 const char* title;
 const char* artist;
 const char* description;
 float colorR, colorG, colorB;
};

inline constexpr int kWooBoxCount = 10;
inline constexpr std::array<WooBoxDef, kWooBoxCount> kWooBoxes{{
 {0, "woobox_market", AreaId::Market, 5.2f, 5.2f, "45 Dollars & Uneven Eyes", "M. Rivera (fictional)",
  "A bright yellow signal box painted with rising ramen steam forming a crooked 1963-inspired grin (ZIP 01610).", 0.95f, 0.80f, 0.16f},
 {1, "woobox_canal", AreaId::Canal, 0.0f, 5.8f, "Lock #49 Broth Gauge", "D. O'Malley (fictional)",
  "Granite-blue utility box stenciled with Blackstone Canal lock numbers and a rising steam thermometer (ZIP 01604).", 0.24f, 0.50f, 0.78f},
 {2, "woobox_kelley", AreaId::KelleySquare, -4.5f, 5.2f, "Seven Streets, Zero Blinkers", "S. Patenaude (fictional)",
  "Seven tangled yellow noodle lanes looping around a tiny painted peanut with the caption 'NEVER MAKE EYE CONTACT' (ZIP 01610).", 0.88f, 0.44f, 0.18f},
 {3, "woobox_common", AreaId::WorcesterCommon, 4.5f, 5.2f, "Boy, Turtle & Soup", "K. Chen (fictional)",
  "Verdigris bronze-green signal box showing a dignified turtle balancing a steaming ramen bowl on its shell (ZIP 01608).", 0.28f, 0.66f, 0.54f},
 {4, "woobox_portland", AreaId::PortlandStreet, 4.2f, 5.2f, "Twin Fiberglass Steam Towers", "A. Kowalski (fictional)",
  "Pale limestone twin towers venting comic-book noodle clouds above the Printers Building brick (ZIP 01608).", 0.78f, 0.74f, 0.66f},
 {5, "woobox_southbridge", AreaId::SouthbridgeStreet, -4.2f, 5.2f, "Diner Car #812 Chrome", "R. Delgado (fictional)",
  "Cream enamel and striped blue awning motifs celebrating Worcester's lunch-car craftsmanship (ZIP 01608).", 0.25f, 0.56f, 0.84f},
 {6, "woobox_norwich", AreaId::NorwichStreet, 4.2f, -5.2f, "Liquid-Fuel Ladle 1926", "T. Nguyen (fictional)",
  "Midnight-navy box painted with a brass rocket nozzle launching an ajitama egg toward the stars (ZIP 01608).", 0.20f, 0.26f, 0.58f},
 {7, "woobox_lake", AreaId::QuinsigamondLake, -4.2f, 5.2f, "2,000-Meter Oar & Chopstick", "L. Haddad (fictional)",
  "Sunrise orange and teal regatta buoy lanes doubling as twin wooden chopsticks over Lake Quinsig (ZIP 01604).", 0.18f, 0.68f, 0.72f},
 {8, "woobox_shrewsbury", AreaId::ShrewsburyStreet, 4.2f, -4.8f, "Backwards Griffin Tail", "G. Conti (fictional)",
  "Crimson-awning red utility box with two stone griffins arguing over which way their tails point (ZIP 01604).", 0.82f, 0.22f, 0.24f},
 {9, "woobox_elmpark", AreaId::ElmPark, 4.2f, 4.8f, "Red Bridge in January", "H. Lindholm (fictional)",
  "Crisp winter white box crossed by a bold crimson Elm Park footbridge arch and paw prints in snow (ZIP 01609).", 0.86f, 0.24f, 0.28f},
}};

struct WooBoxState {
 std::uint16_t foundMask{0};
 int foundCount() const {
  int n = 0;
  for (int i = 0; i < kWooBoxCount; ++i) if ((foundMask & (1u << static_cast<unsigned>(i))) != 0) ++n;
  return n;
 }
 bool allFound() const { return foundCount() == kWooBoxCount; }
 const char* curatorTitle() const { return allFound() ? "508 Street Curator" : ""; }
 int nearestWooBox(AreaId area, float x, float z) const {
  int best = -1;
  float bestD2 = 2.25f;
  for (const auto& b : kWooBoxes) {
   if (b.area != area) continue;
   const float dx = x - b.x, dz = z - b.z, d2 = dx * dx + dz * dz;
   if (d2 <= bestD2) { bestD2 = d2; best = b.index; }
  }
  return best;
 }
 std::string inspect(int idx, bool& newlyFound) {
  newlyFound = false;
  if (idx < 0 || idx >= kWooBoxCount) return "";
  const auto& b = kWooBoxes[static_cast<std::size_t>(idx)];
  const std::uint16_t bit = static_cast<std::uint16_t>(1u << static_cast<unsigned>(idx));
  newlyFound = (foundMask & bit) == 0;
  foundMask = static_cast<std::uint16_t>(foundMask | bit);
  std::string out = "WOOBOX (" + std::to_string(foundCount()) + "/" + std::to_string(kWooBoxCount) + "): \"" +
                    b.title + "\" by " + b.artist + ", " + b.description;
  if (newlyFound && allFound()) out += " [TITLE UNLOCKED: 508 Street Curator!]";
  else if (newlyFound) {
   const int found = foundCount();
   const int next = found < 3 ? 3 : found < 6 ? 6 : 10;
   out += " Next milestone at " + std::to_string(next) + "/" + std::to_string(kWooBoxCount) + ".";
  }
  return out;
 }
};

inline std::string saveWooBoxes(const WooBoxState& st) {
 const std::string payload = std::to_string(static_cast<unsigned>(st.foundMask));
 return "RTWOOBOX 1 " + std::to_string(mealHash(payload)) + "\n" + payload;
}

inline bool loadWooBoxes(const std::string& text, WooBoxState& destination) {
 if (text.size() > 256) return false;
 const auto nl = text.find('\n');
 if (nl == std::string::npos) return false;
 std::istringstream h(text.substr(0, nl));
 h.imbue(std::locale::classic());
 std::string magic;
 int version{};
 std::uint32_t hash{};
 if (!(h >> magic >> version >> hash) || magic != "RTWOOBOX" || version != 1) return false;
 h >> std::ws;
 if (!h.eof()) return false;
 const std::string payload = text.substr(nl + 1);
 if (mealHash(payload) != hash) return false;
 std::istringstream s(payload);
 s.imbue(std::locale::classic());
 unsigned mask{0xFFFFu};
 if (!(s >> mask) || mask >= (1u << kWooBoxCount)) return false;
 s >> std::ws;
 if (!s.eof()) return false;
 destination.foundMask = static_cast<std::uint16_t>(mask);
 return true;
}
} // namespace ramen

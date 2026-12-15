#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <locale>
#include <sstream>
#include <string>
#include "gear_effect.h"
#include "npc_models.h"
#include "restaurant.h"
#include "world.h"
namespace ramen {
// The Pressure Suit (player gear, 2026-12-14). Ramen Time's first
// wearable gear slot, and its first piece: a pressure suit sewn the way
// a Worcester knitting mill sewed the first one in 1940, a football
// bladder stitched into a girdle so a pilot would not black out in a
// hard turn. In the arena "blacking out" is the stun: a worn suit keeps
// the player standing. It builds the player up and leaves every boss as
// hard as it was.
//
// How it is earned (play, not a grind):
//  - Three scraps lie around the city as odd junk, findable at any time,
//    with or without a reason: a split football bladder in Elm Park, an
//    old rubber girdle in a donation bin on Shrewsbury Street, and a
//    brass and cotton zipper in a tailor's scrap box on Norwich Street.
//    A press picks one up and the city's line says what it is.
//  - Marguerite, a retired seamstress (a made-up character), keeps a
//    sewing bench in the back corner of the makerspace's sixth floor in
//    the evening, 6 PM to 11 PM. She sewed suits at the mill for thirty
//    years. Talk to her and she tells the 1940 story and what she would
//    need; her hints describe where the scraps are by the city, not by
//    a marker. Any other hour her bench card says when she is in.
//  - With all three scraps she sews the suit, then the party runs the
//    pressure test at her bench: a gauge needle sweeps and three presses
//    must land in the green band (each band is a different stretch of
//    the dial). A miss costs nothing but time. Walking away ends the
//    test with nothing lost; the scraps stay sewn.
//  - A passed test hands a suit to every present player who lacks one,
//    worn at once. Later presses at Marguerite's bench take the
//    pressing player's suit off or put it back on.
//
// The worn suit: stun taken -20% (multiplied after the Endurance floor,
// never below 40% of the base), and +15 max health (cap 400). Both are
// applied in Session::applyBuilds and shown in the Bowl Builder.
//
// Saved as its own campaign record, RTGEAR 1 (scraps, met, sewn, owned
// and worn per party slot). No existing record changes format: a save
// from before the suit has no RTGEAR and loads with nothing found and
// nothing owned. The test itself is transient, never saved.
inline constexpr int kGearOpenHour = 18, kGearCloseHour = 23;
inline constexpr float kGearMargueriteX = -4.6f, kGearMargueriteZ = 6.4f; // floor 6, the back-left corner, clear of the desks and pillars
inline constexpr float kGearBenchX = kGearMargueriteX + 0.70f, kGearBenchZ = kGearMargueriteZ + 0.35f;
inline constexpr float kGearMargueriteReach2 = 0.81f; // 0.9 units
inline constexpr float kGearScrapReach2 = 0.36f;      // 0.6 units: stand over it
inline constexpr int kGearScrapCount = 3, kGearTestHits = 3;

struct GearScrap { AreaId area; float x, z; const char* id; const char* name; const char* found; const char* hint; };
inline constexpr std::array<GearScrap, kGearScrapCount> kGearScraps{{
 {AreaId::ElmPark, -5.5f, 6.5f, "bladder", "the football bladder",
  "A football bladder, split along one seam, half sunk in the grass where somebody gave up on it. Rubber, still good. Somebody who sews might want this.",
  "A bladder out of an old football. Kids kick them flat in the big park west of downtown, the one the city bought before most cities had parks at all."},
 {AreaId::ShrewsburyStreet, 4.0f, 0.0f, "girdle", "the rubber girdle",
  "An old rubberized girdle folded over the lip of a donation bin. The elastic still pulls. It is the most mid-century thing on the street.",
  "A girdle. The rubber kind, not the stretch kind. Somebody always leaves one in the donation bin out where the restaurants line up east of downtown."},
 {AreaId::NorwichStreet, 1.0f, 0.0f, "zipper", "the brass zipper",
  "A tailor's scrap box. Under the lining offcuts, a long brass zipper on cotton tape, the old heavy kind. Somebody who sews might want this.",
  "A brass zipper on cotton tape, like the ones on the spacewalk suits. The tailor's scrap box downtown, on the street the zombie show filmed on, always has one."},
}};
// Marguerite: a cardigan over a work smock, reading glasses on a chain,
// grey hair pinned up, a measuring tape around her neck (the scarf).
inline constexpr NpcLook kGearMargueriteLook{0.30f,0.42f,0.52f, 0.86f,0.84f,0.80f, 0.78f,0.76f,0.74f, 0.96f,0.f, NpcHeadwear::Hair,NpcFront::Scarf,NpcBack::None};

inline bool gearOpen(int hour) { return hour >= kGearOpenHour && hour < kGearCloseHour; }
inline int gearScrapAt(AreaId area, float x, float z) {
 for (int i = 0; i < kGearScrapCount; ++i) {
  const auto& s = kGearScraps[static_cast<std::size_t>(i)];
  if (s.area != area) continue;
  const float dx = x - s.x, dz = z - s.z;
  if (dx * dx + dz * dz <= kGearScrapReach2) return i;
 }
 return -1;
}
inline bool nearMarguerite(AreaId area, float x, float z) {
 if (area != AreaId::TechnocopiaResearch) return false;
 const float dx = x - kGearMargueriteX, dz = z - kGearMargueriteZ;
 return dx * dx + dz * dz <= kGearMargueriteReach2;
}

// The pressure gauge: the needle sweeps 0..100 and back over 160 ticks
// (about 2.7 seconds a round trip at 60 Hz), so each band is crossed
// twice a sweep. Each of the three presses wants its own band.
inline constexpr int kGearGaugePeriod = 160;
struct GearBand { int lo, hi; };
inline constexpr std::array<GearBand, kGearTestHits> kGearBands{{{58, 76}, {28, 44}, {66, 82}}};
inline int gearNeedle(int ticks) {
 const int half = kGearGaugePeriod / 2;
 const int t = ((ticks % kGearGaugePeriod) + kGearGaugePeriod) % kGearGaugePeriod;
 return t < half ? t * 100 / half : (kGearGaugePeriod - t) * 100 / half;
}

enum class GearTestEvent { None, Hit, Miss, Passed };
struct GearTest {
 bool active{false};
 int ticks{0}, hits{0}, misses{0};
 void start() { active = true; ticks = 0; hits = 0; misses = 0; }
 void abandon() { active = false; }
 void tick() { if (active) ++ticks; }
 int needle() const { return gearNeedle(ticks); }
 GearBand band() const { return kGearBands[static_cast<std::size_t>(std::clamp(hits, 0, kGearTestHits - 1))]; }
 bool inBand() const { const auto b = band(); const int n = needle(); return n >= b.lo && n <= b.hi; }
 GearTestEvent press() {
  if (!active) return GearTestEvent::None;
  if (!inBand()) { ++misses; return GearTestEvent::Miss; }
  if (++hits >= kGearTestHits) { active = false; return GearTestEvent::Passed; }
  return GearTestEvent::Hit;
 }
};
// The gauge as text for the guide line: 21 cells, '=' the green band,
// '|' the needle.
inline std::string gearGaugeText(const GearTest& t) {
 std::string g = "[";
 const auto b = t.band();
 const int n = t.needle();
 for (int c = 0; c <= 20; ++c) {
  const int v = c * 5;
  const bool needle = n >= v - 2 && n <= v + 2;
  g += needle ? '|' : (v >= b.lo && v <= b.hi ? '=' : '-');
 }
 return g + "]";
}
inline std::string gearTestGoalText(const GearTest& t) {
 if (!t.active) return "";
 return "Next: Press Confirm when the needle is in the green. " + gearGaugeText(t) + " Held " + std::to_string(t.hits) + " of " + std::to_string(kGearTestHits) + ".";
}

struct GearState {
 std::uint8_t scrapMask{};   // scraps found (party-wide)
 bool met{false};            // Marguerite has told the story
 bool sewn{false};           // the suit is sewn (all scraps handed over)
 std::uint16_t ownedMask{};  // per party slot
 std::uint16_t wornMask{};   // per party slot, always a subset of owned
 bool scrapFound(int i) const { return i >= 0 && i < kGearScrapCount && (scrapMask & (1u << static_cast<unsigned>(i))) != 0; }
 int scrapCount() const { int n = 0; for (int i = 0; i < kGearScrapCount; ++i) if (scrapFound(i)) ++n; return n; }
 bool allScraps() const { return scrapCount() == kGearScrapCount; }
 bool owns(unsigned p) const { return p < 12 && (ownedMask & (1u << p)) != 0; }
 bool wears(unsigned p) const { return p < 12 && (wornMask & (1u << p)) != 0; }
 bool findScrap(int i) {
  if (i < 0 || i >= kGearScrapCount || scrapFound(i)) return false;
  scrapMask = static_cast<std::uint8_t>(scrapMask | (1u << static_cast<unsigned>(i)));
  return true;
 }
 // Hands a worn suit to each present player who lacks one; returns the
 // newly suited players.
 unsigned grant(unsigned presence) {
  unsigned added = 0;
  for (unsigned p = 0; p < 12; ++p) if ((presence & (1u << p)) != 0 && !owns(p)) added |= 1u << p;
  ownedMask = static_cast<std::uint16_t>(ownedMask | added);
  wornMask = static_cast<std::uint16_t>(wornMask | added);
  return added;
 }
 bool toggleWorn(unsigned p) {
  if (!owns(p)) return false;
  wornMask = static_cast<std::uint16_t>(wornMask ^ (1u << p));
  return true;
 }
};
inline bool validGear(const GearState& g) {
 if ((g.scrapMask & ~((1u << kGearScrapCount) - 1u)) != 0) return false;
 if ((g.ownedMask & ~0xFFFu) != 0) return false;
 if ((g.wornMask & ~g.ownedMask) != 0) return false;
 if (g.sewn && (!g.met || !g.allScraps())) return false;
 if (g.ownedMask != 0 && !g.sewn) return false;
 return true;
}
// RTGEAR 1: versioned, bounded, transactional, canonical. Five numbers:
// scrap mask, met, sewn, owned mask, worn mask. An absent record means
// nothing found and nothing owned (every save from before the suit).
inline std::string saveGear(const GearState& g) {
 const auto payload = std::to_string(static_cast<int>(g.scrapMask)) + " " + (g.met ? "1" : "0") + " " + (g.sewn ? "1" : "0") + " " +
                      std::to_string(static_cast<int>(g.ownedMask)) + " " + std::to_string(static_cast<int>(g.wornMask));
 return "RTGEAR 1 " + std::to_string(mealHash(payload)) + "\n" + payload;
}
inline bool loadGear(const std::string& text, GearState& destination) {
 if (text.size() > 1024) return false;
 const auto newline = text.find('\n'); if (newline == std::string::npos) return false;
 std::istringstream h(text.substr(0, newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if (!(h >> magic >> version >> hash) || magic != "RTGEAR" || version != 1) return false;
 h >> std::ws; if (!h.eof()) return false;
 const auto payload = text.substr(newline + 1); if (mealHash(payload) != hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 long scraps{-1}, met{-1}, sewn{-1}, owned{-1}, worn{-1};
 if (!(s >> scraps >> met >> sewn >> owned >> worn)) return false;
 if (scraps < 0 || scraps > 7 || met < 0 || met > 1 || sewn < 0 || sewn > 1 || owned < 0 || owned > 0xFFF || worn < 0 || worn > 0xFFF) return false;
 s >> std::ws; if (!s.eof()) return false;
 GearState r;
 r.scrapMask = static_cast<std::uint8_t>(scraps); r.met = met == 1; r.sewn = sewn == 1;
 r.ownedMask = static_cast<std::uint16_t>(owned); r.wornMask = static_cast<std::uint16_t>(worn);
 if (!validGear(r)) return false;
 if (text != saveGear(r)) return false; // canonical only
 destination = r; return true;
}

// Lines.
inline constexpr const char* kGearClosedText =
 "A sewing bench with a treadle machine under a dust cover. A card pinned to the cover: \"Sewing bench, evenings 6 to 11. Bring me something to mend. - M.\"";
inline constexpr const char* kGearMeetText =
 "MARGUERITE: Thirty years I sewed at the mill across town. You know how the first one started? 1940. A man took a football bladder and sewed it into a girdle, so a pilot pulling a hard turn wouldn't black out. Squeeze the legs, keep the blood up top. By the end of the war the fighter groups wore them.\n"
 "MARGUERITE: Your lot black out in a fight, don't you. Stunned flat. Bring me a bladder, a rubber girdle and a good brass zipper and I'll sew you one. I can't make the fight easier. I can make you harder to knock down.";
inline constexpr const char* kGearSewText =
 "MARGUERITE: That's all three. Give me a minute. [The treadle runs. She seams the bladder into the girdle, sets the zipper, and holds it up to the light.] Now we test it. I pump, you watch the gauge. When the needle sits in the green, press. Three good holds and it's yours.";
inline constexpr const char* kGearPassedText =
 "MARGUERITE: Held three times. That'll do. In 2013 they still sewed every suit by hand over there, about four a month, out of 2,800 pieces. Yours had three. Wear it.";
inline constexpr std::array<const char*, 3> kGearAfterLines{{
 "MARGUERITE: The spacewalk suits had a zipper just like yours. Brass on cotton. Somebody in Worcester sewed every tooth of it.",
 "MARGUERITE: Nobody thanks the seam. Everybody should. A seam is the only thing between you and the outside.",
 "MARGUERITE: My mother sewed girdles for a living. I sewed suits for astronauts. Same machine, more or less.",
}};
inline std::string gearHintText(const GearState& g) {
 std::string out;
 for (int i = 0; i < kGearScrapCount; ++i) {
  if (g.scrapFound(i)) continue;
  if (!out.empty()) out += "\n";
  out += "MARGUERITE: ";
  out += kGearScraps[static_cast<std::size_t>(i)].hint;
 }
 return out;
}
inline std::string gearScrapFoundText(const GearState& g, int i) {
 const auto& s = kGearScraps[static_cast<std::size_t>(i)];
 std::string out = s.found;
 out += " (Found " + std::to_string(g.scrapCount()) + " of " + std::to_string(kGearScrapCount) + ": ";
 bool first = true;
 for (int k = 0; k < kGearScrapCount; ++k) if (g.scrapFound(k)) { if (!first) out += ", "; first = false; out += kGearScraps[static_cast<std::size_t>(k)].name; }
 out += ".)";
 if (g.met && g.allScraps() && !g.sewn) out += " Marguerite's bench on the sixth floor of the makerspace, evenings.";
 return out;
}
inline std::string gearTestMissText(const GearTest& t) {
 return "MARGUERITE: Not yet. Wait for the green. " + gearGaugeText(t);
}
inline std::string gearTestHitText(const GearTest& t) {
 return "MARGUERITE: Held. Again, the green moved. " + gearGaugeText(t);
}
// The guide prompt at the bench.
inline void appendGearPrompt(std::string& out, const GearState& g, bool open, bool testing, bool pressingPlayerOwns, bool pressingPlayerWears) {
 if (testing) { out += "Press Confirm when the needle is in the green."; return; }
 if (!open) { out += "Press Confirm to read the card on the sewing bench."; return; }
 if (!g.met) { out += "Press Confirm to talk to Marguerite at her sewing bench."; return; }
 if (!g.sewn) { out += g.allScraps() ? "Press Confirm to give Marguerite the scraps." : "Press Confirm to ask Marguerite what she still needs."; return; }
 if (pressingPlayerOwns) { out += pressingPlayerWears ? "Press Confirm to take off your pressure suit." : "Press Confirm to put your pressure suit back on."; return; }
 out += "Press Confirm to run the pressure test for your suit.";
}
inline bool validPressureSuit() {
 for (const auto& b : kGearBands) if (b.lo < 0 || b.hi > 100 || b.hi - b.lo < 14) return false;
 for (int t = 0; t < kGearGaugePeriod * 2; ++t) { const int n = gearNeedle(t); if (n < 0 || n > 100) return false; }
 for (int i = 0; i < kGearScrapCount; ++i) for (int j = i + 1; j < kGearScrapCount; ++j)
  if (kGearScraps[static_cast<std::size_t>(i)].area == kGearScraps[static_cast<std::size_t>(j)].area) return false; // one scrap per district
 return kGearOpenHour < kGearCloseHour;
}
}

#pragma once
#include "boss_modifiers.h"
#include "boss_progress.h"
#include "bowls.h"
#include "ingredients.h"
#include "loadouts.h"
#include "ramen_shops.h"
#include "restaurant.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace ramen {

// ============================================================================
// Complete-Game Cohesion Layer (Phases 1.2 - 5):
// Connects Worcester exploration, Kuru Kuru kitchen/counter, Bowl Builder
// loadouts, diegetic Market/Shrewsbury stalls, and 4-Act campaign pacing into
// one interlocking game loop without altering legacy save record formats or
// HOST_BENCH_CHECKSUM=3329.
// ============================================================================

// --- Phase 1.2: One-time Just-In-Time Contextual Micro-Tips ---
struct ContextualTipsState {
 bool counterTipShown{false};
 bool builderTipShown{false};
 bool poisonTipShown{false};

 std::string takeCounterTip() {
  if (counterTipShown) return "";
  counterTipShown = true;
  return "COUNTER TIP: Spend Noodle Tickets to order & eat (higher Fullness = up to 16 starting Eggs!). Press Left/Right to jump between Counter Tabs.";
 }
 std::string takeBuilderTip() {
  if (builderTipShown) return "";
  builderTipShown = true;
  return "BOWL BUILDER TIP: Slot regional Broths, Tares, Oils & Noodles tasted across Worcester to activate combat synergies!";
 }
 std::string takePoisonTip() {
  if (poisonTipShown) return "";
  poisonTipShown = true;
  return "POISON TIP: Hold Guard (L1) + Confirm (X) to drink a carried Antidote, or stand near a teammate so they can cure you!";
 }
};

// --- Phase 2: Unified Economy & Regional Culinary Unlocks ---
struct RegionalShopUnlock {
 const char* ingredientId;
 const char* displayName;
 int bonusTickets;
};

inline constexpr std::array<RegionalShopUnlock, kDistrictShopCount> kRegionalShopUnlocks{{
 {"thin_alkaline_noodles", "Thin Alkaline Noodles", 2},   // 0: Shrewsbury Exchange
 {"tonkotsu_broth",        "Tonkotsu Broth",        2},   // 1: Canal Pressure Kettle
 {"menma",                 "Menma",                 2},   // 2: Ledger & Ladle (Portland)
 {"shio_tare",             "Shio Tare",             2},   // 3: The Conservatory (Common)
 {"black_garlic_mayu",     "Black Garlic Mayu",     2},   // 4: Peanut Roundabout (Kelley Sq)
 {"chili_oil",             "Chili Oil",             2},   // 5: Vernon Hill Wok-Hei (Southbridge)
 {"sesame_oil",            "Sesame Oil",            2},   // 6: Dead City Midnight (Norwich)
 {"high_hydration_noodles","High-Hydration Noodles",2},   // 7: Regatta Point Brine (Quinsigamond)
 {"thick_wavy_noodles",    "Thick Wavy Noodles",    2},   // 8: Restaurant Row Tasting Hall
 {"vegetable_broth",       "Vegetable Broth",       2},   // 9: Elm Park Bridge Noodle Cart
 {"paitan_broth",          "Paitan Broth",          2},   // 10: Underground Broth Laboratory (Tonkotsu Titan)
 {"wood_ear",              "Wood Ear Mushrooms",    2},   // 11: The Gilded Ladle (Truffle Tyrant)
 // Liberated service append (Boss decision 2026-12-15): first-taste
 // unlocks for indices 12-17, standard 2 bonus tickets. Ingredient
 // ids are existing catalog entries not used by any earlier shop
 // unlock, chosen to match the bowl: firm noodles that hold a
 // departure schedule, the narutomaki spiral for the geometry
 // kitchen, scallion oil for the harvest bowl, kombu for the clear
 // resonance broth, miso tare for Margin-Note Miso, and golden
 // chicken fat oil for the lantern house.
 {"firm_low_hydration_noodles","Firm Low-Hydration Noodles",2}, // 12: Track Two
 {"narutomaki",            "Narutomaki",            2},   // 13: The Proof Kitchen
 {"scallion_oil",          "Scallion Oil",          2},   // 14: The Orchard Shed
 {"kombu",                 "Kombu",                 2},   // 15: The Bell Chamber
 {"miso_tare",             "Miso Tare",             2},   // 16: The Reading Room
 {"chicken_fat_oil",       "Chicken Fat Oil",       2},   // 17: The Lantern House
}};

// Returns the smallest amount any present player actually received, so
// announcements never claim tickets the 99 cap silently ate.
inline int awardPartyTickets(Restaurant& meal, unsigned presence, int tickets) {
 if (tickets <= 0) return 0;
 int granted = tickets; bool any = false;
 for (unsigned i = 0; i < 12; ++i) {
  if ((presence & (1u << i)) == 0) continue;
  any = true;
  // Economy depth 6: corrupt negative tickets repair to 0 before
  // the grant (a +6 claim must not leave the pouch negative), the
  // room computation never overflows on a huge grant, and an
  // over-cap pouch is preserved exactly (depth 5).
  const int before = std::max(0, meal.diners[i].tickets);
  meal.diners[i].tickets = before;
  const int room = before < kMaxTickets ? kMaxTickets - before : 0;
  const int paid = std::min(tickets, room);
  meal.diners[i].tickets = before + paid;
  granted = std::min(granted, paid);
 }
 return any ? granted : 0; // nobody present: nothing granted
}
inline std::string ticketCapNote(int promised, int granted, unsigned presence = 4095u) {
 if (granted >= promised) return "";
 // Nobody present is not the cap: the grant had no recipient.
 if ((presence & 4095u) == 0u) return " (nobody present)";
 return " (ticket cap " + std::to_string(kMaxTickets) + " reached)";
}
inline std::string ticketGrantPhrase(int actual) {
 return actual > 0 ? "+" + std::to_string(actual) + " Noodle Tickets"
                   : std::string("ticket pouch full, no tickets added");
}

// The shop prompt promised only the heal and the buff, so nothing said
// a first taste also pays: an ingredient for every loadout and bonus
// tickets (applyRegionalShopFirstTaste below). This line states that
// before the press, only while the shop is untasted. The ingredient is
// named only if a present player's loadout lacks it (a festival tasting
// can grant one first); the tickets are always paid.
inline std::string regionalShopFirstTasteNote(int shopIdx, unsigned tastedMask, unsigned presence,
                                              const std::array<PlayerLoadout, 12>& loadouts) {
 if (shopIdx < 0 || shopIdx >= kDistrictShopCount) return "";
 if ((tastedMask & (1u << static_cast<unsigned>(shopIdx))) != 0u) return "";
 const auto& u = kRegionalShopUnlocks[static_cast<std::size_t>(shopIdx)];
 const int ing = ingredientIndex(u.ingredientId);
 bool someoneLacks = false;
 for (unsigned i = 0; i < 12; ++i) {
  if ((presence & (1u << i)) == 0) continue;
  if (ing >= 0 && (loadouts[i].ownedIngredients & (1u << static_cast<unsigned>(ing))) == 0u) someoneLacks = true;
 }
 std::string out = "First taste here: ";
 if (someoneLacks) out += std::string(u.displayName) + " for the Bowl Builder and ";
 out += "+" + std::to_string(u.bonusTickets) + " Noodle Tickets each.";
 return out;
}

// Grants a regional ingredient + bonus tickets across all loadouts on first taste;
// completing all Worcester shops awards Master Chef Bowl + Double Soup!
// Tasting every district shop pays the Master Chef Bowl, Double Soup
// and +5 tickets, but nothing said so until the eighteenth stamp. A
// first taste short of that names the goal and how many shops remain.
// "" once all are tasted (the MASTER TASTER line speaks then).
inline std::string masterTasterGoalLine(unsigned tastedMask) {
 int count = 0;
 for (int i = 0; i < kDistrictShopCount; ++i) if ((tastedMask & (1u << static_cast<unsigned>(i))) != 0) ++count;
 if (count >= kDistrictShopCount) return "";
 const int left = kDistrictShopCount - count;
 return "Taste all " + std::to_string(kDistrictShopCount) + " district shops for the Master Chef Bowl, Double Soup and +5 Noodle Tickets: " + std::to_string(left) + (left == 1 ? " shop" : " shops") + " to go.";
}

inline std::string applyRegionalShopFirstTaste(
 int shopIdx,
 unsigned tastedMaskAfter,
 unsigned presence,
 std::array<PlayerLoadout, 12>& loadouts,
 Restaurant& meal
) {
 if (shopIdx < 0 || shopIdx >= kDistrictShopCount) return "";
 const auto& u = kRegionalShopUnlocks[static_cast<std::size_t>(shopIdx)];
 for (auto& l : loadouts) grantIngredient(l, u.ingredientId);
 const int granted = awardPartyTickets(meal, presence, u.bonusTickets);
 std::string msg = std::string("Unlocked ") + u.displayName + " for Bowl Builder, +" + std::to_string(granted) + " Noodle Tickets" + ticketCapNote(u.bonusTickets, granted, presence) + "!";
 if ((tastedMaskAfter & ((1u << kDistrictShopCount) - 1u)) == ((1u << kDistrictShopCount) - 1u)) {
  for (auto& l : loadouts) {
   grantBowl(l, "master_chef");
   grantIngredient(l, "double_soup");
  }
  const int masterGranted = awardPartyTickets(meal, presence, 5);
  msg += " MASTER TASTER OF THE 508: Master Chef Bowl + Double Soup unlocked, +" + std::to_string(masterGranted) + " Noodle Tickets" + ticketCapNote(5, masterGranted, presence) + "!";
 }
 return msg;
}

// WooBox milestone rewards (3 -> Ajitama + 3t, 6 -> Artisan Bowl + 4t, 10 -> Imperial Bowl + 6t).
inline std::string applyWooBoxMilestoneReward(
 int foundCount,
 unsigned presence,
 std::array<PlayerLoadout, 12>& loadouts,
 Restaurant& meal
) {
 if (foundCount == 3) {
  for (auto& l : loadouts) grantIngredient(l, "ajitama");
  const int granted = awardPartyTickets(meal, presence, 3);
  return "WOOBOX MILESTONE (3/10): Unlocked Ajitama Topping + " + std::to_string(granted) + " Noodle Tickets" + ticketCapNote(3, granted, presence) + "!";
 }
 if (foundCount == 6) {
  for (auto& l : loadouts) grantBowl(l, "artisan");
  const int granted = awardPartyTickets(meal, presence, 4);
  return "WOOBOX MILESTONE (6/10): Unlocked Artisan Ramen Bowl + " + std::to_string(granted) + " Noodle Tickets" + ticketCapNote(4, granted, presence) + "!";
 }
 if (foundCount == 10) {
  for (auto& l : loadouts) grantBowl(l, "imperial");
  const int granted = awardPartyTickets(meal, presence, 6);
  return "ALL 10 WOOBOXES FOUND: Unlocked Imperial Ramen Bowl + " + std::to_string(granted) + " Noodle Tickets" + ticketCapNote(6, granted, presence) + "!";
 }
 return "";
}

// A find between milestones said nothing about the next reward, so
// the bowls and tickets at 3, 6 and 10 were a surprise rather than a
// reason to keep looking. After a non-milestone find this names the
// next milestone, how many more it takes, and what it pays (the same
// grants applyWooBoxMilestoneReward makes). "" at a milestone (its own
// line already speaks) and once all ten are found.
inline std::string wooBoxNextRewardLine(int foundCount) {
 if (foundCount < 0 || foundCount >= 10 || foundCount == 3 || foundCount == 6) return "";
 const int next = foundCount < 3 ? 3 : foundCount < 6 ? 6 : 10;
 const char* reward = next == 3 ? "Ajitama Topping and +3 Noodle Tickets"
                    : next == 6 ? "Artisan Ramen Bowl and +4 Noodle Tickets"
                                : "Imperial Ramen Bowl and +6 Noodle Tickets";
 const int more = next - foundCount;
 return "Next WooBox reward at " + std::to_string(next) + "/10 (" + std::to_string(more) + " more): " + reward + ".";
}

// Cooking broth mastery rewards (first cook of any broth -> +2 tickets; 2 broths -> Paitan; 4 broths -> Chicken Broth).
// The first-bowl XP is granted and stated once, at its actual amount,
// by Session::grantCookingRewards; this text claims only tickets and
// unlocks so the Done note never states the same XP twice.
inline std::string applyCookingBrothMilestone(
 int firstCookedMask,
 unsigned presence,
 std::array<PlayerLoadout, 12>& loadouts,
 Restaurant& meal,
 int xpGranted = 25
) {
 (void)xpGranted; // stated by the caller, never re-claimed here
 const int granted = awardPartyTickets(meal, presence, 2);
 const std::string grantText = "+" + std::to_string(granted) + " Tickets" + ticketCapNote(2, granted, presence);
 int count = 0;
 for (int b = 0; b < 8; ++b) if ((firstCookedMask & (1 << b)) != 0) ++count;
 if (count == 2) {
  for (auto& l : loadouts) grantIngredient(l, "paitan_broth");
  return "KITCHEN MILESTONE: Unlocked Paitan Broth for Bowl Builder (" + grantText + ")!";
 }
 if (count == 4) {
  for (auto& l : loadouts) grantIngredient(l, "chicken_broth");
  return "KITCHEN MILESTONE: Unlocked Chicken Broth for Bowl Builder (" + grantText + ")!";
 }
 return "First bowl with this broth: +" + std::to_string(granted) + " Noodle Tickets" + ticketCapNote(2, granted, presence) + " from fresh house broth!";
}

// --- Phase 3: 4-Category Counter Hub Tabs ---
enum class CounterTab : int {
 Order = 0,
 EatAndTray = 1,
 KitchenAndRegulars = 2,
 HeadOutAndAction = 3,
};

inline CounterTab counterTabForCursor(int cursor) {
 if (cursor < kFoodCount || cursor == kActionAntidote) return CounterTab::Order;
 if (cursor >= kFoodCount && cursor < kActionFightAgain) return CounterTab::EatAndTray;
 if (cursor == kActionCook || cursor == kActionTalk) return CounterTab::KitchenAndRegulars;
 return CounterTab::HeadOutAndAction;
}

inline int firstCursorForTab(CounterTab tab) {
 switch (tab) {
  case CounterTab::Order:              return 0;
  case CounterTab::EatAndTray:         return kFoodCount;
  case CounterTab::KitchenAndRegulars: return kActionCook;
  case CounterTab::HeadOutAndAction:   return kActionLeave;
 }
 return 0;
}

inline int stepCounterTabCursor(int currentCursor, int tabDelta) {
 if (tabDelta == 0) return currentCursor;
 const int cur = static_cast<int>(counterTabForCursor(currentCursor));
 const int next = (cur + (tabDelta > 0 ? 1 : -1) + 4) % 4;
 return firstCursorForTab(static_cast<CounterTab>(next));
}

inline std::string counterTabHeaderLine(int leadCursor) {
 const auto active = counterTabForCursor(leadCursor);
 static constexpr std::array<const char*, 4> kNames{{
  "ORDER", "EAT & TRAY", "KITCHEN & REGULARS", "HEAD OUT & ACTION"
 }};
 std::string out = "TABS (Left/Right):";
 for (int i = 0; i < 4; ++i) {
  if (static_cast<int>(active) == i) out += std::string(" [") + kNames[static_cast<std::size_t>(i)] + "]";
  else out += std::string("  ") + kNames[static_cast<std::size_t>(i)];
 }
 return out;
}

// --- Phase 4: Diegetic Market / Shrewsbury Stalls ---
inline constexpr float kAjitamaBoothX = 4.6f;
inline constexpr float kAjitamaBoothZ = -3.6f;
inline constexpr float kSparringMatX  = -4.6f;
inline constexpr float kSparringMatZ  = -3.6f;
inline constexpr float kStallInteractRadiusSq = 2.25f; // 1.5 units

inline bool areaHasAjitamaBooth(AreaId area) {
 return area == AreaId::Market || area == AreaId::ShrewsburyStreet;
}
inline bool areaHasSparringMat(AreaId area) {
 return area == AreaId::Market;
}
inline bool nearAjitamaBooth(AreaId area, float x, float z) {
 if (!areaHasAjitamaBooth(area)) return false;
 const float dx = x - kAjitamaBoothX, dz = z - kAjitamaBoothZ;
 return dx * dx + dz * dz <= kStallInteractRadiusSq;
}
inline bool nearSparringMat(AreaId area, float x, float z) {
 if (!areaHasSparringMat(area)) return false;
 const float dx = x - kSparringMatX, dz = z - kSparringMatZ;
 return dx * dx + dz * dz <= kStallInteractRadiusSq;
}

// --- Phase 5: Four-Act Campaign Pacing & Victory Summary Cards ---
enum class CampaignAct : int {
 Act1_GreenStreet = 1,
 Act2_BridgesAndLakes = 2,
 Act3_SevenHills = 3,
 Finale_FifthBowl = 4,
};

inline int countDefeatedSeals(const BossProgress& bp) {
 // Seals are the fourteen regional chickens, BossIds 0..13
 // (KettleWarden..LanternFowl); GoldenChicken is 14, not a seal.
 return sealCount(bp);
}

inline CampaignAct campaignActFor(const BossProgress& bp) {
 const int seals = countDefeatedSeals(bp);
 if (seals >= 14) return CampaignAct::Finale_FifthBowl;
 if (seals >= 9)  return CampaignAct::Act3_SevenHills;
 if (seals >= 4)  return CampaignAct::Act2_BridgesAndLakes;
 return CampaignAct::Act1_GreenStreet;
}

inline const char* campaignActTitle(CampaignAct act) {
 switch (act) {
  case CampaignAct::Act1_GreenStreet:     return "ACT I: LUNCH RUSH ON GREEN STREET";
  case CampaignAct::Act2_BridgesAndLakes: return "ACT II: BRIDGES, RAILS & LAKEFRONTS";
  case CampaignAct::Act3_SevenHills:      return "ACT III: THE SEVEN HILLS BOIL OVER";
  case CampaignAct::Finale_FifthBowl:     return "FINALE: THE FIFTH BOWL";
 }
 return "ACT I: LUNCH RUSH ON GREEN STREET";
}

// grantedTickets is what awardPartyTickets actually paid (the 99 cap
// can eat some or all of it); -1 keeps the nominal claim for callers
// that do not grant. The summary never claims tickets not paid.
inline std::string formatBossVictorySummary(
 BossId wonId,
 bool firstDefeat,
 const BossProgress& bpAfter,
 BossModifier modifier,
 int ticketsGranted = -1 // actual cap-honest grant; -1 keeps nominal
) {
 if (bossDef(wonId) == nullptr) return ""; // corrupt id claims no victory
 const int nominalTickets = firstDefeat ? 6 : (modifier != BossModifier::Standard ? 4 : 2);
 const int shownTickets = ticketsGranted >= 0 ? std::min(ticketsGranted, nominalTickets) : nominalTickets;
 const std::string ticketNote = shownTickets > 0
  ? "+" + std::to_string(shownTickets) + " Tickets"
  : std::string("ticket pouch full, no tickets added");
 const int seals = countDefeatedSeals(bpAfter);
 const bool isSeal = (static_cast<int>(wonId) >= 0 && static_cast<int>(wonId) < kSealCount);
 std::string out;
 if (firstDefeat && isSeal) {
  out = "SEAL " + std::to_string(seals) + "/14 CLAIMED, " + bossShortName(wonId) + " Defeated! District counter & gate liberated (" + ticketNote + ")!";
  if (seals == 4)      out += "\nCHAPTER UNLOCKED, " + std::string(campaignActTitle(CampaignAct::Act2_BridgesAndLakes)) + "! Kuru Kuru Market hangs your first district banners!";
  else if (seals == 9) out += "\nCHAPTER UNLOCKED, " + std::string(campaignActTitle(CampaignAct::Act3_SevenHills)) + "! Lanterns light up Kuru Kuru Market!";
  else if (seals == 14) out += "\nCHAPTER UNLOCKED, " + std::string(campaignActTitle(CampaignAct::Finale_FifthBowl)) + "! All 14 Seals gathered, return to the Market!";
 } else if (firstDefeat) {
  out = bossShortName(wonId) + " Defeated! (" + ticketNote + ")";
 } else {
  out = bossShortName(wonId) + " Defeated!";
  if (modifier != BossModifier::Standard) {
   out += " [" + std::string(bossModifierLabel(modifier)) + " BONUS: +25% XP & " + ticketNote + " total!]";
  } else {
   out += " (" + ticketNote + ")";
  }
 }
 return out;
}

} // namespace ramen

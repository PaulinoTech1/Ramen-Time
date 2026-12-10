#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <string>
#include "boss_progress.h"
#include "cooking.h"
#include "historical_easter_eggs.h"
#include "kaedama_cycle.h"
#include "progression.h"
#include "quests.h"
#include "ramen_shops.h"
#include "wooboxes.h"
#include "worcester_wave3_lore.h"
#include "world.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 6: Pure derived 0-100% Worcester Field Ledger.
// Adds ZERO save fields; reads only durable campaign state.
struct WorcesterLedger {
 int seals{}, sealsTotal{kSealCount};
 int pigs{}, pigsTotal{3};
 int endgameBosses{}, endgameTotal{2}; // Final Golden Rematch + Susano
 int districts{}, districtsTotal{kWorldAreas};
 int questsDone{}, questsTotal{kQuestCount};
 int soysOwned{}, soysTotal{17}; // 17 real sauces; kSoy[0] "No sauce" is always owned and never a collection
 int brothsCooked{}, brothsTotal{kCookingBrothCount};
 int shopsTasted{}, shopsTotal{kDistrictShopCount};
 int plaquesFound{}, plaquesTotal{kHistoricalEasterEggCount + kWave3LandmarkCount};
 int wooBoxesFound{}, wooBoxesTotal{kWooBoxCount};

 // Corrupt fields clamp per category (0..total) before summing, so
 // no sum or product can overflow; valid ledgers are unchanged.
 int earnedPoints() const {
  const auto part = [](int v, int total) { return std::clamp(v, 0, std::max(0, total)); };
  return part(seals, sealsTotal) + part(pigs, pigsTotal) + part(endgameBosses, endgameTotal) +
         part(districts, districtsTotal) + part(questsDone, questsTotal) + part(soysOwned, soysTotal) +
         part(brothsCooked, brothsTotal) + part(shopsTasted, shopsTotal) +
         part(plaquesFound, plaquesTotal) + part(wooBoxesFound, wooBoxesTotal);
 }
 int totalPoints() const {
  const auto total = [](int v) { return std::max(0, v); };
  return total(sealsTotal) + total(pigsTotal) + total(endgameTotal) + total(districtsTotal) +
         total(questsTotal) + total(soysTotal) + total(brothsTotal) + total(shopsTotal) +
         total(plaquesTotal) + total(wooBoxesTotal);
 }
 int completionPercent() const {
  const int tot = totalPoints();
  if (tot <= 0) return 0;
  return std::clamp((earnedPoints() * 100) / tot, 0, 100);
 }
};

inline WorcesterLedger computeWorcesterLedger(const BossProgress& bp,
                                              const DistrictWorld& world,
                                              const QuestLog& quests,
                                              const CampaignProgress& progress,
                                              unsigned cookedBrothMask,
                                              unsigned shopsTastedMask,
                                              const HistoricalEasterEggs& eggs,
                                              const Wave3LoreState& wave3,
                                              const WooBoxState& wooBoxes) {
 WorcesterLedger l{};
 l.seals = sealCount(bp);
 const BossId pigIds[3] = {BossId::ChashuEmperor, BossId::TonkotsuTitan, BossId::TruffleTyrant};
 for (BossId pid : pigIds) if (bp.bosses[static_cast<std::size_t>(pid)].defeated) ++l.pigs;
 if (bp.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated) ++l.endgameBosses;
 if (bp.susanoDefeated) ++l.endgameBosses;
 for (int a = 0; a < kWorldAreas; ++a) if ((world.visited & (1u << static_cast<unsigned>(a))) != 0) ++l.districts;
 for (int q = 0; q < kQuestCount; ++q) if (quests.stages[static_cast<std::size_t>(q)] == 3) ++l.questsDone;
 unsigned soyUnion = 0u;
 for (unsigned m : progress.owned) soyUnion |= m;
 for (int s = 1; s < static_cast<int>(kSoy.size()); ++s) if ((soyUnion & (1u << static_cast<unsigned>(s))) != 0) ++l.soysOwned;
 for (int b = 0; b < kCookingBrothCount; ++b) if ((cookedBrothMask & (1u << static_cast<unsigned>(b))) != 0) ++l.brothsCooked;
 for (int sh = 0; sh < kDistrictShopCount; ++sh) if ((shopsTastedMask & (1u << static_cast<unsigned>(sh))) != 0) ++l.shopsTasted;
 l.plaquesFound = eggs.foundCount() + wave3.foundCount();
 l.wooBoxesFound = wooBoxes.foundCount();
 return l;
}

inline std::string formatWorcesterLedger(const WorcesterLedger& l, const KaedamaState& kaedama) {
 // Append in place behind one reserve (perf depth 5): concat chains
 // cost 11 allocations per derivation; output byte-identical.
 std::string out;
 out.reserve(352);
 char num[16];
 auto appendInt = [&out, &num](int v) {
  const auto r = std::to_chars(num, num + sizeof(num), v);
  out.append(num, r.ptr);
 };
 auto appendPair = [&out, &appendInt](const char* label, int done, int total) {
  out += label;
  appendInt(done);
  out += "/";
  appendInt(total);
 };
 out += "WORCESTER 100% FIELD LEDGER: ";
 appendInt(l.completionPercent());
 out += "% COMPLETE";
 if (kaedama.tier > 0) {
  out += " (";
  out += kaedamaHeatTitle(kaedama.tier);
  out += " | Cycles: ";
  appendInt(kaedama.completedCycles);
  out += ")";
 }
 out += "\n";
 appendPair("Seals: ", l.seals, l.sealsTotal);
 appendPair(" | Pigs: ", l.pigs, l.pigsTotal);
 appendPair(" | Endgame: ", l.endgameBosses, l.endgameTotal);
 appendPair(" | Districts: ", l.districts, l.districtsTotal);
 out += "\n";
 appendPair("Quests: ", l.questsDone, l.questsTotal);
 appendPair(" | Soy Sauces: ", l.soysOwned, l.soysTotal);
 appendPair(" | Broths Cooked: ", l.brothsCooked, l.brothsTotal);
 out += "\n";
 appendPair("Ramen Counters: ", l.shopsTasted, l.shopsTotal);
 appendPair(" | 508 Plaques: ", l.plaquesFound, l.plaquesTotal);
 appendPair(" | WooBoxes: ", l.wooBoxesFound, l.wooBoxesTotal);
 return out;
}
} // namespace ramen

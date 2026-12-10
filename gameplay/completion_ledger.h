#pragma once
#include <algorithm>
#include <array>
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
 std::string out = "WORCESTER 100% FIELD LEDGER: " + std::to_string(l.completionPercent()) + "% COMPLETE";
 if (kaedama.tier > 0) out += " (" + std::string(kaedamaHeatTitle(kaedama.tier)) + " | Cycles: " + std::to_string(kaedama.completedCycles) + ")";
 out += "\n";
 out += "Seals: " + std::to_string(l.seals) + "/" + std::to_string(l.sealsTotal) +
        " | Pigs: " + std::to_string(l.pigs) + "/" + std::to_string(l.pigsTotal) +
        " | Endgame: " + std::to_string(l.endgameBosses) + "/" + std::to_string(l.endgameTotal) +
        " | Districts: " + std::to_string(l.districts) + "/" + std::to_string(l.districtsTotal) + "\n";
 out += "Quests: " + std::to_string(l.questsDone) + "/" + std::to_string(l.questsTotal) +
        " | Soy Sauces: " + std::to_string(l.soysOwned) + "/" + std::to_string(l.soysTotal) +
        " | Broths Cooked: " + std::to_string(l.brothsCooked) + "/" + std::to_string(l.brothsTotal) + "\n";
 out += "Ramen Counters: " + std::to_string(l.shopsTasted) + "/" + std::to_string(l.shopsTotal) +
        " | 508 Plaques: " + std::to_string(l.plaquesFound) + "/" + std::to_string(l.plaquesTotal) +
        " | WooBoxes: " + std::to_string(l.wooBoxesFound) + "/" + std::to_string(l.wooBoxesTotal);
 return out;
}
} // namespace ramen

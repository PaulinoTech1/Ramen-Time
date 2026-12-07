#pragma once
#include <algorithm>
#include <locale>
#include <sstream>
#include <string>
#include "boss_progress.h"
#include "quests.h"
#include "restaurant.h" // mealHash
namespace ramen {
// LIVING-WORCESTER-2 Phase 3 (D-LW4, D-LW5): "Second Helping" (Kaedama Cycle / NG+)
// Unlocked at the Kuru Kuru counter once Susano has been defeated.
// Preserves Levels, Attributes, Technique Mastery, Bowls, Ingredients, Soy Sauces,
// Achievements, and Historical Field Guide discoveries; resets seals, pig guards,
// and story quest branches so players can explore alternate endings at higher Heat.
inline constexpr int kMaxKaedamaTier = 10;

struct KaedamaState {
 int tier{0};
 int completedCycles{0};
 int lastBountyClaimedDay{0};
 int lastDailyBrothDay{0};
};

inline const char* kaedamaHeatTitle(int tier) {
 if (tier <= 0) return "First Bowl";
 if (tier == 1) return "Second Helping";
 if (tier == 2) return "Extra Firm";
 return "Woostah Heat";
}

inline int kaedamaHpScalePercent(int tier) {
 if (tier <= 0) return 100;
 if (tier == 1) return 125;
 if (tier == 2) return 150;
 return 175;
}

inline int kaedamaDamageScalePercent(int tier) {
 if (tier <= 0) return 100;
 if (tier == 1) return 115;
 if (tier == 2) return 130;
 return 145;
}

inline bool canStartKaedamaCycle(const BossProgress& bp) {
 return bp.susanoDefeated;
}

inline bool beginKaedamaCycle(KaedamaState& k, BossProgress& bp, QuestLog& quests, DomainState& domain) {
 if (!canStartKaedamaCycle(bp)) return false;
 k.tier = std::min(kMaxKaedamaTier, k.tier + 1);
 k.completedCycles = std::min(100000, k.completedCycles + 1);
 for (auto& rec : bp.bosses) {
  rec.defeated = false;
  rec.restaurantLiberated = false;
  rec.rewardClaimed = false;
  // Keep rec.discovered, rec.encountered, rec.bestPhase, rec.victoryCount, rec.defeatCount!
 }
 bp.susanoDefeated = false;
 bp.susanoRewardClaimed = false;
 bp.susanoDomainUsedThisAttempt = false;
 // Keep domainUnlocked so players keep their earned Domain, but require spending it on the new cycle's Golden Rematch.
 domain.domainActivatedOnFinalGolden = false;
 // Reset story quest stages/choices for alternate endings while preserving all Achievements!
 quests.stages.fill(0);
 quests.endings.fill(0);
 quests.choices.fill(0);
 quests.marks.fill(0);
 quests.chosenAt.fill(0);
 return true;
}

inline bool validKaedamaState(const KaedamaState& k) {
 return k.tier >= 0 && k.tier <= kMaxKaedamaTier &&
        k.completedCycles >= 0 && k.completedCycles <= 100000 &&
        k.lastBountyClaimedDay >= 0 && k.lastBountyClaimedDay <= 100000 &&
        k.lastDailyBrothDay >= 0 && k.lastDailyBrothDay <= 100000;
}

inline std::string saveKaedamaState(const KaedamaState& k) {
 std::ostringstream s;
 s.imbue(std::locale::classic());
 s << k.tier << ' ' << k.completedCycles << ' ' << k.lastBountyClaimedDay << ' ' << k.lastDailyBrothDay;
 const std::string payload = s.str();
 return "RTKAEDAMA 1 " + std::to_string(mealHash(payload)) + "\n" + payload;
}

inline bool loadKaedamaState(const std::string& text, KaedamaState& destination) {
 if (text.size() > 512) return false;
 const auto nl = text.find('\n');
 if (nl == std::string::npos) return false;
 std::istringstream h(text.substr(0, nl));
 h.imbue(std::locale::classic());
 std::string magic;
 int version{};
 std::uint32_t hash{};
 if (!(h >> magic >> version >> hash) || magic != "RTKAEDAMA" || version != 1) return false;
 h >> std::ws;
 if (!h.eof()) return false;
 const std::string payload = text.substr(nl + 1);
 if (mealHash(payload) != hash) return false;
 std::istringstream s(payload);
 s.imbue(std::locale::classic());
 KaedamaState parsed{};
 if (!(s >> parsed.tier >> parsed.completedCycles >> parsed.lastBountyClaimedDay >> parsed.lastDailyBrothDay)) return false;
 s >> std::ws;
 if (!s.eof() || !validKaedamaState(parsed)) return false;
 destination = parsed;
 return true;
}
} // namespace ramen

#pragma once
#include <array>
#include <cstdint>
#include <string>
#include "boss_progress.h"
#include "boss_registry.h"
#include "cooking.h"
#include "kaedama_cycle.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 3: Deterministic 508-555-RAMN Daily Special &
// District Sparring Bounty driven strictly by WorldClock::day (never wall clock).
// Paid once per day for cooking today's broth special (Session::
// grantCookingRewards). Half the 25 XP first-broth grant, rounded up;
// the chalkboard states this exact number so the promise matches the pay.
inline constexpr int kDailyBrothBonusXp = 13;
struct DailySpecialInfo {
 int brothIndex{0};
 const char* brothId{"chintan_broth"};
 const char* brothName{"Chintan Broth"};
 BossId bountyBoss{BossId::Count};
};

inline const char* cookingBrothDisplayName(int idx) {
 static constexpr std::array<const char*, kCookingBrothCount> kNames{{
  "Chintan Broth", "Paitan Broth", "Tonkotsu Broth", "Chicken Broth", "Vegetable Broth", "Pressure Broth"
 }};
 if (idx < 0 || idx >= kCookingBrothCount) return kNames[0];
 return kNames[static_cast<std::size_t>(idx)];
}

inline DailySpecialInfo computeDailySpecial(int worldDay, const BossProgress& bp) {
 DailySpecialInfo info{};
 const unsigned d = static_cast<unsigned>(worldDay > 0 ? worldDay : 1);
 const unsigned roll = (d * 1103515245u + 12345u) >> 16;
 info.brothIndex = static_cast<int>(roll % static_cast<unsigned>(kCookingBrothCount));
 info.brothId = kCookingBrothIds[static_cast<std::size_t>(info.brothIndex)];
 info.brothName = cookingBrothDisplayName(info.brothIndex);

 std::array<BossId, kBossCount> defeated{};
 int count = 0;
 for (int i = 0; i < kBossCount; ++i) {
  // District sparring only: Golden is ordered at Kuru Kuru and Susano
  // waits at the convergence circle, so neither is a Guard+Confirm
  // district sparring target and the chalkboard must not name them.
  if (i == static_cast<int>(BossId::GoldenChicken) ||
      i == static_cast<int>(BossId::SusanoChicken)) continue;
  if (bp.bosses[static_cast<std::size_t>(i)].defeated) {
   defeated[static_cast<std::size_t>(count++)] = static_cast<BossId>(i);
  }
 }
 if (count > 0) {
  const unsigned bRoll = (d * 2654435761u + 97u) >> 16;
  info.bountyBoss = defeated[static_cast<std::size_t>(bRoll % static_cast<unsigned>(count))];
 }
 return info;
}

inline std::string formatDailyChalkboard(int worldDay, const BossProgress& bp, const KaedamaState& k) {
 const auto spec = computeDailySpecial(worldDay, bp);
 std::string out = "508-555-RAMN CHALKBOARD (Day " + std::to_string(worldDay > 0 ? worldDay : 1) +
                   " | " + std::string(kaedamaHeatTitle(k.tier)) + ")\n";
 out += "Today's Broth Special: " + std::string(spec.brothName) +
        (k.lastDailyBrothDay == worldDay ? " [SERVED]"
         : " (cook it today: +" + std::to_string(kDailyBrothBonusXp) + " XP once)") + "\n";
 if (spec.bountyBoss != BossId::Count) {
  const auto* def = bossDef(spec.bountyBoss);
  out += "Today's 508 Sparring Bounty: " + std::string(def ? def->displayName : "Boss") +
         " (" + std::string(def ? def->district : "Worcester") + ")" +
         (k.lastBountyClaimedDay == worldDay ? " [CLEARED]" : ": 2x XP + 3 Tickets via Guard+Confirm sparring");
 } else {
  out += "Today's 508 Sparring Bounty: Defeat your first regional chicken to open daily sparring bounties.";
 }
 return out;
}
} // namespace ramen

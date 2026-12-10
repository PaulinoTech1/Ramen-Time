#pragma once
#include <array>
#include <cstdint>
#include <charconv>
#include <string>
#include "boss_progress.h"
#include "boss_registry.h"
#include "boss_xp.h"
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

 // Bounty selection is rendezvous hashing: each defeated boss draws a
 // deterministic score for the day and the lowest score wins. Defeating
 // one more boss mid-day can therefore move today's bounty only onto
 // that newly defeated boss (probability 1/(pool+1)), never sideways
 // onto a third boss the chalkboard never named. The old roll % count
 // index rerolled on 83% of mid-day defeats, 64% of them sideways.
 std::uint64_t bestScore = ~std::uint64_t{0};
 for (int i = 0; i < kBossCount; ++i) {
  // District sparring only: Golden is ordered at Kuru Kuru and Susano
  // waits at the convergence circle, so neither is a Guard+Confirm
  // district sparring target and the chalkboard must not name them.
  if (i == static_cast<int>(BossId::GoldenChicken) ||
      i == static_cast<int>(BossId::SusanoChicken)) continue;
  if (!bp.bosses[static_cast<std::size_t>(i)].defeated) continue;
  std::uint64_t z = (static_cast<std::uint64_t>(d) * 0x9E3779B97F4A7C15ull) +
                    (static_cast<std::uint64_t>(i + 1) * 0xBF58476D1CE4E5B9ull);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  z = z ^ (z >> 31);
  if (z < bestScore) {
   bestScore = z;
   info.bountyBoss = static_cast<BossId>(i);
  }
 }
 return info;
}

// brothCookable: cooking offers only owned broths plus the house
// Chintan lesson, so a special nobody owns yet must not promise
// "cook it today". Session derives it from the loadouts.
// brothXp/bountyXp are the effective per-player grants (Bonus XP buff
// applied by the Session); defaults are the nominal amounts so bare
// callers state the unbuffed promise.
inline std::string formatDailyChalkboard(int worldDay, const BossProgress& bp, const KaedamaState& k,
                                        bool brothCookable = true,
                                        int brothXp = kDailyBrothBonusXp,
                                        int bountyXp = -1) {
 const int day = worldDay > 0 ? worldDay : 1;
 const auto spec = computeDailySpecial(day, bp);
 // Append in place behind one reserve (perf depth 5): the concat
 // chains cost 19 allocations per derivation; output byte-identical.
 std::string out;
 out.reserve(320);
 char num[16];
 auto appendInt = [&out, &num](int v) {
  const auto r = std::to_chars(num, num + sizeof(num), v);
  out.append(num, r.ptr);
 };
 out += "508-555-RAMN CHALKBOARD (Day ";
 appendInt(day);
 out += " | ";
 out += kaedamaHeatTitle(k.tier);
 out += ")\nToday's Broth Special: ";
 out += spec.brothName;
 if (k.lastDailyBrothDay == day) {
  out += " [SERVED]";
 } else if (brothCookable) {
  out += " (cook it today: +";
  appendInt(brothXp < 0 ? 0 : brothXp);
  out += " XP each, once today)";
 } else {
  out += " (not in your kitchen yet: unlock this broth to serve the special)";
 }
 out += "\n";
 if (spec.bountyBoss != BossId::Count) {
  const auto* def = bossDef(spec.bountyBoss);
  out += "Today's 508 Sparring Bounty: ";
  out += def ? def->displayName : "Boss";
  out += " (";
  out += def ? def->district : "Worcester";
  out += ")";
  if (k.lastBountyClaimedDay == day) {
   out += " [CLEARED]";
  } else {
   out += ": bounty +";
   appendInt(bountyXp >= 0 ? bountyXp : bossVictoryXp(spec.bountyBoss, k.tier, false));
   out += " XP each and up to 3 Tickets via Guard+Confirm sparring";
  }
 } else {
  out += (k.tier > 0 || k.completedCycles > 0)
             ? "Today's 508 Sparring Bounty: Defeat a regional chicken this cycle to reopen daily sparring bounties."
             : "Today's 508 Sparring Bounty: Defeat your first regional chicken to open daily sparring bounties.";
 }
 return out;
}
} // namespace ramen

#pragma once
#include <string>
#include "boss_progress.h"
#include "campaign.h"
#include "levels.h"
#include "party_address.h"
#include "world.h"
#include "world_clock.h"

namespace ramen {

// FULL-RUN-1 (Batch D): Pure derived Campaign Complete / Fifth Bowl run summary.
// Reads only durable campaign records + live PartyView; adds ZERO save fields.
struct CampaignRunStats {
 int seals{};
 int pigsDefeated{};
 int districtsVisited{};
 int totalBossVictories{};
 int daysElapsed{1};
 int leadLevel{1};
 bool fifthBowlUnlocked{};
};

inline CampaignRunStats computeCampaignRunStats(const BossProgress& bp,
                                                const DistrictWorld& world,
                                                const WorldClock& clock,
                                                const std::array<CharacterLevel, 12>& levels,
                                                const QuestLog& quests,
                                                unsigned presence) {
 CampaignRunStats st{};
 st.seals = sealCount(bp);
 const BossId pigs[3] = {BossId::ChashuEmperor, BossId::TonkotsuTitan, BossId::TruffleTyrant};
 for (BossId pid : pigs) {
  if (bp.bosses[static_cast<std::size_t>(pid)].defeated) ++st.pigsDefeated;
 }
 for (int a = 0; a < kWorldAreas; ++a) {
  if ((world.visited & (1u << static_cast<unsigned>(a))) != 0) ++st.districtsVisited;
 }
 for (const auto& rec : bp.bosses) st.totalBossVictories += rec.victoryCount;
 st.daysElapsed = std::max(1, clock.day);
 int lead = 0;
 for (unsigned i = 0; i < 12; ++i) {
  if ((presence & (1u << i)) != 0) { lead = static_cast<int>(i); break; }
 }
 st.leadLevel = levels[static_cast<std::size_t>(lead)].level;
 st.fifthBowlUnlocked = quests.hasAchievement(kAchievementFifthBowl);
 return st;
}

inline std::string formatCampaignCompleteSummary(const CampaignRunStats& st, const PartyView& party) {
 std::string out = "THE FIFTH BOWL - CAMPAIGN COMPLETE\n";
 if (party.solo()) {
  out += "Completed solo by " + namesOf(party) + ".\n";
 } else if (party.hasCompanions()) {
  out += "Completed by " + namesOf(party) + " (solo + crew).\n";
 } else {
  out += "Completed by " + namesOf(party) + ".\n";
 }
 out += "Seals: " + std::to_string(st.seals) + "/" + std::to_string(kSealCount) +
        " | Optional Pigs: " + std::to_string(st.pigsDefeated) + "/3" +
        " | Districts: " + std::to_string(st.districtsVisited) + "/" + std::to_string(kWorldAreas) + "\n";
 out += "Days in Worcester: " + std::to_string(st.daysElapsed) +
        " | Lead Level: " + std::to_string(st.leadLevel) +
        " | Boss Victories: " + std::to_string(st.totalBossVictories) + "\n";
 out += "Reward: The Crownless Bowl (every bowl, ingredient, technique, and soy sauce unlocked).\n";
 if (st.pigsDefeated < 3) {
  out += "Post-game: Worcester is open. Explore freely, challenge optional pigs, sparring-rematch any liberated venue, rematch the Golden Chicken at the Market, or order Kaedama at the Kuru Kuru counter for a second helping.";
 } else {
  out += "Post-game: Worcester is open. Explore freely, sparring-rematch any liberated venue, rematch the Golden Chicken at the Market, or order Kaedama at the Kuru Kuru counter for a second helping.";
 }
 return out;
}

} // namespace ramen

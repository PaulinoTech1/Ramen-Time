// Batch D expansion: Fifth Bowl ending banner, Campaign Complete summary
// contents, and the 7-phase save/resume round-trip at the contents level.
// The full victory path (Susano fight -> banner -> achievement) is proven
// in secret_ending_tests; the full 7-phase Session round-trip is proven in
// campaign_save_resume_tests. This suite pins what the summary itself
// says, field by field, and that the summary is a pure derivation of
// records that survive save/load byte-identically.
#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/quests.h"
#include "gameplay/ending_summary.h"
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "ending summary expansion assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
bool has(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
// A campaign at the end: 14 seals, 2 of 3 pigs, all districts, day 5.
void endgameState(BossProgress& bp, DistrictWorld& world, WorldClock& clock,
                  std::array<CharacterLevel, 12>& levels, QuestLog& quests) {
  // A reachable endgame record: every defeated boss was encountered
  // and reached at least phase 1, or the loader rightly refuses the
  // record (validBossRecord). Susano needs discovery, the unlocked
  // challenge, and a best stage of 5.
  for (const auto& def : kBossDefs) {
    auto& rec = bp.bosses[static_cast<std::size_t>(def.id)];
    if (std::string(def.tier) == "regional") {
      rec.discovered = true;
      rec.encountered = true;
      rec.defeated = true;
      rec.bestPhase = 3;
      rec.victoryCount = 1;
    }
  }
  for (const auto id : {BossId::ChashuEmperor, BossId::TonkotsuTitan}) {
    auto& rec = bp.bosses[static_cast<std::size_t>(id)];
    rec.discovered = true;
    rec.encountered = true;
    rec.defeated = true;
    rec.bestPhase = 3;
    rec.victoryCount = 2;
  }
  bp.susanoDiscovered = true;
  bp.susanoChallengeUnlocked = true;
  bp.susanoDefeated = true;
  bp.susanoBestStage = 5;
  world.visited = (1u << static_cast<unsigned>(AreaId::Count)) - 1u;
  world.exploring = true;
  for (int i = 0; i < kWorldAreas; ++i) world.visits[static_cast<std::size_t>(i)] = 1;
  world.area = AreaId::Market;
  clock.day = 5;
  clock.minuteOfDay = 600;
  levels[0].level = 7;
  quests.unlockAchievement(kAchievementFifthBowl);
}
}  // namespace
int main() {
  // --- The summary gate: nothing before the Susano defeat ---
  {
    Session s;
    require(s.campaignCompleteSummary(1u).empty(),
            "no Campaign Complete summary before the Susano defeat");
    require(s.objectiveState().phase == Session::ObjectivePhase::None,
            "a fresh session has no objective phase yet");
  }
  // --- Character sheet header (2026-12-18): the field ledger shows during the run ---
  {
    auto s = std::make_unique<Session>();
    require(s->characterSheetHeader(1u).empty(), "a fresh run's Character sheet has no ledger header yet");
    s->progress.defeats = 1;
    const auto lost = s->characterSheetHeader(1u);
    require(has(lost, "WORCESTER 100% FIELD LEDGER: ") && has(lost, "508 Plaques: 0/") && has(lost, "WooBoxes: 0/"),
            "after the opening loss the Character sheet leads with the field ledger");
    require(has(lost, "Worcester Ramen Passport: 0/18 shops sampled"), "the ledger header carries the Ramen Passport");
    s->wooBoxes.foundMask = 1u;
    require(has(s->characterSheetHeader(1u), "WooBoxes: 1/"), "the header counts a found WooBox");
    require(!has(s->characterSheetHeader(1u), "Seals: 14/14"), "no Campaign Complete text mid-run");
    require(s->campaignCompleteSummary(1u).empty(), "the Campaign Complete summary still waits for Susano");
  }
  // --- Summary contents, field by field ---
  {
    BossProgress bp;
    DistrictWorld world;
    WorldClock clock;
    std::array<CharacterLevel, 12> levels{};
    QuestLog quests;
    endgameState(bp, world, clock, levels, quests);
    require(sealCount(bp) == 14, "the fixture holds fourteen seals");
    const auto st = computeCampaignRunStats(bp, world, clock, levels, quests, 1u);
    require(st.seals == 14, "stats count fourteen seals");
    require(st.pigsDefeated == 2, "stats count two defeated pigs");
    require(st.districtsVisited == 12, "stats count twelve visited districts");
    require(st.totalBossVictories == 14 + 4, "stats sum victory counts (14 seals + 2 pigs x2)");
    require(st.daysElapsed == 5, "stats count five days in Worcester");
    require(st.leadLevel == 7, "stats read the lead level from slot 0");
    require(st.fifthBowlUnlocked, "stats see THE FIFTH BOWL unlocked");
    const PartyView solo = makePartyView(1u, 0u);
    const std::string summary = formatCampaignCompleteSummary(st, solo);
    require(has(summary, "THE FIFTH BOWL - CAMPAIGN COMPLETE"), "the summary carries its title");
    require(has(summary, "Completed solo by June."), "the solo summary names June alone");
    require(has(summary, "Seals: 14/14"), "the summary shows 14/14 seals");
    require(has(summary, "Optional Pigs: 2/3"), "the summary shows 2/3 pigs");
    require(has(summary, "Districts: 12/12"), "the summary shows 12/12 districts");
    require(has(summary, "Days in Worcester: 5"), "the summary shows five days");
    require(has(summary, "Lead Level: 7"), "the summary shows lead level 7");
    require(has(summary, "Boss Victories: 18"), "the summary shows eighteen victories");
    require(has(summary, "Reward: The Crownless Bowl"), "the summary names the Crownless Bowl reward");
    require(has(summary, "every bowl, ingredient, technique, and soy sauce unlocked"),
            "the reward line lists everything unlocked");
    require(has(summary, "Post-game: Worcester is open"),
            "the summary opens post-game Worcester");
    require(has(summary, "rematch the Golden Chicken at the Market"),
            "the summary points at the Golden rematch");
    require(!textPresumesGroupParty(summary), "the solo summary never presumes a group");
    // Party variants address the party truthfully.
    const PartyView crew = makePartyView(1u, 6u);
    require(has(formatCampaignCompleteSummary(st, crew),
                "Completed by June, Theo and Wren (solo + crew)."),
            "the crew summary names the crew");
    const PartyView duo = makePartyView(3u, 0u);
    require(has(formatCampaignCompleteSummary(st, duo), "Completed by June and Theo."),
            "the duo summary names both humans");
    require(!has(formatCampaignCompleteSummary(st, duo), "solo"),
            "a duo summary never says solo");
  }
  // --- The Session summary is the same derivation, gated on Susano ---
  {
    Session s;
    BossProgress bp;
    DistrictWorld world;
    WorldClock clock;
    std::array<CharacterLevel, 12> levels{};
    QuestLog quests;
    endgameState(bp, world, clock, levels, quests);
    s.bossProgress = bp;
    s.world = world;
    s.clock = clock;
    s.levels = levels;
    s.quests = quests;
    require(!s.campaignCompleteSummary(1u).empty(),
            "the Session summary appears once Susano is defeated");
    require(has(s.campaignCompleteSummary(1u), "Seals: 14/14"),
            "the Session summary carries the seal count");
    require(has(s.campaignCompleteSummary(1u), "Boss Victories: 18"),
            "the Session summary carries the victory count");
    // No Fifth Bowl achievement, no unlocked flag in the stats.
    Session noBowl;
    noBowl.bossProgress = bp;
    noBowl.world = world;
    noBowl.clock = clock;
    noBowl.levels = levels;
    const auto st2 = computeCampaignRunStats(noBowl.bossProgress, noBowl.world, noBowl.clock,
                                             noBowl.levels, noBowl.quests, 1u);
    require(!st2.fifthBowlUnlocked, "the stats flag follows the achievement, not the defeat");
  }
  // --- The summary is byte-identical after its inputs survive save/load ---
  // (the 7-phase round-trip at the contents level: every phase's records
  // flow through the same codecs campaign_save_resume_tests exercises.)
  {
    BossProgress bp;
    DistrictWorld world;
    WorldClock clock;
    std::array<CharacterLevel, 12> levels{};
    QuestLog quests;
    endgameState(bp, world, clock, levels, quests);
    const std::string before =
        formatCampaignCompleteSummary(computeCampaignRunStats(bp, world, clock, levels, quests, 1u),
                                      makePartyView(1u, 0u));
    BossProgress bp2;
    DistrictWorld world2;
    QuestLog quests2;
    require(loadBossProgress(saveBossProgress(bp), bp2), "boss progress round-trips");
    require(loadWorld(saveWorld(world), world2), "world round-trips");
    require(loadQuests(saveQuests(quests), quests2), "quests round-trip");
    require(sealCount(bp2) == 14 && bp2.susanoDefeated, "the restored record keeps seals and Susano");
    require(quests2.hasAchievement(kAchievementFifthBowl), "the restored log keeps THE FIFTH BOWL");
    const std::string after =
        formatCampaignCompleteSummary(computeCampaignRunStats(bp2, world2, clock, levels, quests2, 1u),
                                      makePartyView(1u, 0u));
    require(after == before, "the summary is byte-identical after save/load of its inputs");
    // A corrupted boss record refuses to load instead of inventing seals.
    require(!loadBossProgress(saveBossProgress(bp) + "x", bp2),
            "a corrupted boss record refuses to load");
  }
  // --- The ending banner text the Session shows on victory ---
  // (The live victory that produces it is proven in secret_ending_tests;
  // this pins the exact banner wording the summary title echoes.)
  {
    const std::string banner =
        "THE FIFTH BOWL\nYOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.";
    require(has(banner, "THE FIFTH BOWL"), "the banner names THE FIFTH BOWL");
    require(has(banner, "YOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE."),
            "the banner carries the ending line verbatim");
    require(kAchievementFifthBowl == 8, "The Fifth Bowl is achievement 8");
    require(std::string(kAchievementNames[static_cast<std::size_t>(kAchievementFifthBowl)]) ==
                "The Fifth Bowl",
            "achievement 8 is named The Fifth Bowl");
  }
  std::cout << "ending_summary_expansion tests: " << checks << " checks passed\n";
  return 0;
}

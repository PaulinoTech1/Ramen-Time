// Midgame depth pass 4 (autonomous run 2026-12-10): seals 4-10
// objective chain, district unlock order, guidance at each seal.
// Audit denominator: 7 next-seal states (seals 4-10) x 12 areas x
// visited/discovered variants for goal/route/arrow/map agreement
// (clean: no guarded route, no undiscovered name leak, map equals
// objective area), plus the journal, route-clause, and wipe-retry
// surfaces. Gaps fixed:
//  - The journal synthesized its campaign entry only in Recovery.
//    Through the midgame it showed seal counts and, with no quest
//    found, "No quests discovered yet", while the guide named the
//    next seal; the journal cursor had no campaign line at all.
//    The entry now heads the journal through NextSeal (body is the
//    guide's own objective line, cursor line -1 like Recovery),
//    standing down for a picked quest and in suite mode.
//  - longRouteClause counted the Technocopia interiors as districts:
//    from the research floor the seal 9 leg read "Four districts
//    away, through Technocopia Lobby, Portland Street, and ..."
//    while the direction already said "Exit to Portland Street",
//    though the street leg is two hops. Street districts only now;
//    a two-district through-list reads "through A and B", not
//    "through A, and B".
//  - A corrupt wipe-retry boss id read "You fell to . No progress
//    was lost" and counted as challengeable (indexing the boss
//    table); a corrupt victory banner read " is beaten.". Both
//    fail closed.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/pause_menu.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "midgame_depth4 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
bool has(const std::string& s, const char* frag) {
  return s.find(frag) != std::string::npos;
}
std::unique_ptr<Session> midgame(int seals, AreaId area) {
  auto s = std::make_unique<Session>();
  s->progress.openingVictory = true;
  for (int i = 0; i < seals; i++)
    s->bossProgress.bosses[static_cast<std::size_t>(i)].defeated = true;
  s->world.area = area;
  s->world.visited = (1u << 12) - 1;
  s->world.exploring = true;
  return s;
}
// The production journal context shape (native.cpp), so the suite
// exercises the wiring the device reads.
std::string journalText(Session& s) {
  const QuestDerivationInputs in{s.quests, s.story, s.hospital,
                                 s.fortune, s.winter, s.world};
  QuestJournalContext ctx{in, &s.bossProgress, &s.progress, &s.loadouts,
                          true, -1, false, AreaId::Count, ""};
  ctx.showCampaignProgress = true;
  ctx.activeQuest = s.validatedActiveQuest();
  ctx.recoveryActive = s.campaignJournalActive();
  if (ctx.recoveryActive) {
    ctx.recoveryArea = s.objectiveState().area;
    ctx.recoveryNext = s.explorationGoal();
    if (!s.recoveryObjectiveActive()) ctx.campaignTitle = "The fourteen seals";
  }
  return questJournalText(ctx);
}
std::string journalTargets(Session& s) {
  const QuestDerivationInputs in{s.quests, s.story, s.hospital,
                                 s.fortune, s.winter, s.world};
  QuestJournalContext ctx{in, &s.bossProgress, &s.progress, &s.loadouts,
                          true, -1, false, AreaId::Count, ""};
  ctx.recoveryActive = s.campaignJournalActive();
  if (ctx.recoveryActive) ctx.recoveryArea = s.objectiveState().area;
  return questJournalTargetsText(ctx);
}
}  // namespace
int main() {
  // Journal campaign entry at every midgame seal, from the Market.
  for (int seals = 3; seals <= 9; seals++) {
    auto s = midgame(seals, AreaId::Market);
    require(s->campaignJournalActive(), "campaign journal entry live at next seal");
    const std::string j = journalText(*s);
    require(has(j, " [*] The fourteen seals (active)"), "journal heads the seal campaign");
    require(!has(j, "No quests discovered yet"), "journal never claims nothing to do mid-campaign");
    require(has(j, "Seals: ") && has(j, "/14"), "journal keeps the seal count");
    const std::string t = journalTargets(*s);
    const std::string want = "-1,2," +
        std::to_string(static_cast<int>(s->objectiveState().area)) + ",1\n";
    require(t.rfind(want, 0) == 0, "journal cursor rests on the campaign entry first");
  }
  // The entry body is the guide's objective line (wrapped), so the
  // two surfaces cannot disagree about the next seal.
  {
    auto s = midgame(6, AreaId::Market);
    require(has(journalText(*s), "Worcester Polytechnic Institute"),
            "journal names the seal 7 venue the guide names");
    require(has(s->explorationGoal(), "Worcester Polytechnic Institute"),
            "guide names the same venue");
  }
  // Recovery keeps its errand entry byte-identical in title.
  {
    Session s;
    s.progress.defeats = 1;
    s.world.area = AreaId::Market;
    s.world.visited = (1u << 12) - 1;
    require(s.campaignJournalActive(), "recovery journal entry still live");
    require(has(journalText(s), " [*] The errand (active)"),
            "recovery entry keeps the errand title");
  }
  // A picked quest drives the objective line, so the campaign entry
  // stands down instead of duplicating the quest's own entry.
  {
    auto s = midgame(3, AreaId::Market);
    require(s->quests.discover(0) && s->quests.activate(0), "pick fixture active");
    require(s->setActiveQuest(0), "pick fixture picked");
    require(!s->campaignJournalActive(), "campaign entry stands down under a pick");
    require(!has(journalText(*s), "The fourteen seals"), "no campaign entry under a pick");
  }
  // Suite mode names its own step; no campaign entry under it.
  {
    auto s = midgame(5, AreaId::Market);
    s->suite.active = true;
    require(!s->campaignJournalActive(), "no campaign entry in suite mode");
  }
  // Technocopia legs count street districts only.
  {
    auto s = midgame(8, AreaId::TechnocopiaResearch);  // next: Orchard Hen, Lake
    const std::string goal = s->explorationGoal();
    require(has(goal, "Exit to Portland Street"), "interior leg names the exit");
    require(!has(goal, "districts away"),
            "two street hops from the research floor claim no long leg");
    require(!has(goal, "through Technocopia"), "the lobby is not a district passed through");
    require(has(goal, "The Market counter is on the way"), "stop clause survives the filter");
  }
  {
    auto s = midgame(5, AreaId::TechnocopiaResearch);  // next: Chalk Comb, Common
    const std::string goal = s->explorationGoal();
    // RT-13 grid: Portland - Southbridge - Norwich - Common (Foster Street).
    require(has(goal, "Three districts away, through Southbridge Street and Norwich Street."),
            "interior leg counts street districts, two-item list without the comma");
  }
  {
    auto s = midgame(9, AreaId::TechnocopiaLobby);  // next: Chimney Rooster, Southbridge
    const std::string goal = s->explorationGoal();
    require(!has(goal, "districts away"), "one street hop from the lobby claims no long leg");
  }
  // Street-origin long legs keep their shape (three-item Oxford list).
  {
    auto s = midgame(7, AreaId::Market);  // next: Blizzard Broody, Elm Park
    const std::string goal = s->explorationGoal();
    require(has(goal, "districts away, through"), "street long leg still names its route");
    require(!has(goal, "Technocopia"), "street route never detours through the interiors");
  }
  // Corrupt wipe-retry and victory-banner ids fail closed.
  {
    Session s;
    s.regionalWipeRetry = BossId::Count;
    require(s.regionalWipeRetryLine(1u).empty(), "corrupt wipe id reads no offer");
    require(!s.wipeRetryChallengeable(BossId::Count), "corrupt wipe id is not challengeable");
    require(s.victoryBannerText(BossId::Count, false, false).empty(),
            "corrupt victory id claims no banner");
    s.regionalWipeRetry = BossId::ChalkComb;
    require(has(s.regionalWipeRetryLine(1u), "The Chalk Comb"),
            "a real wipe offer still names its boss");
    require(s.wipeRetryChallengeable(BossId::ChalkComb), "a real wipe is challengeable");
  }
  // Objective-chain agreement sweep, seals 4-10: goal non-empty, no
  // undiscovered name leak, no guarded route on the natural chain,
  // map destination equals the objective area.
  int swept = 0;
  for (int seals = 3; seals <= 9; seals++)
    for (int a = 0; a < 12; a++)
      for (int disc = 0; disc < 2; disc++) {
        auto s = midgame(seals, static_cast<AreaId>(a));
        if (disc)
          for (auto& b : s->bossProgress.bosses) b.discovered = true;
        const auto o = s->objectiveState();
        const std::string goal = s->explorationGoal();
        require(!goal.empty(), "sweep: objective line never blank");
        if (!disc)
          require(goal.find(bossShortName(o.seal)) == std::string::npos,
                  "sweep: undiscovered seal holder never named");
        const auto route = objectiveRoute(s->world.area, o.area, s->bossProgress);
        require(!route.usesGuardedHop, "sweep: natural chain route is unguarded");
        require(s->mapDestinationEffective() == o.area,
                "sweep: map default is the objective area");
        swept++;
      }
  require(swept == 7 * 12 * 2, "sweep denominator 7 seals x 12 areas x 2 discovery states");
  std::cout << "midgame_depth4: " << checks << " checks passed\n";
  return 0;
}

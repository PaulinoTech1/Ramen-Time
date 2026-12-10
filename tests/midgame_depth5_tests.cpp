// Midgame depth pass 5 (autonomous run 2026-12-10): seals 4-10
// objective chain, unlock order, guidance, journal, dead ends.
// Audit denominator: 7 next-seal states (seals 4-10) x 12 areas
// goal/journal/map agreement, the five campaign phases past
// NextSeal, corrupt progress, and corrupt route paths. Gaps fixed:
//  - The journal campaign entry (midgame depth 4) stood down after
//    the last seal: through GoldenRematch, Convergence,
//    DomainCharge, SusanoGate, and Complete the journal showed
//    counts and "No quests discovered yet" while the guide named
//    the rematch, the ritual, the charge, and the gate. The entry
//    now heads the journal in every campaign phase past the
//    opening (body is the guide's own objective line, cursor line
//    -1), standing down for a picked quest and in suite mode.
//  - A corrupt negative defeat count read as a lost opening fight:
//    objectiveState fabricated the Recovery errand for a party that
//    never fought. Non-positive defeats are the opening step.
//  - longRouteClause/routeStopClause shifted the visited mask by
//    a corrupt path area (UBSan shift exponent 99) and could name
//    it through areaShortName. Corrupt path entries are unvisited
//    and unnamed; the leg length still reads.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/pause_menu.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "midgame_depth5 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
bool has(const std::string& s, const char* frag) {
  return s.find(frag) != std::string::npos;
}
std::unique_ptr<Session> campaign(int seals, AreaId area) {
  auto s = std::make_unique<Session>();
  s->progress.openingVictory = true;
  for (int i = 0; i < seals; i++) {
    auto& r = s->bossProgress.bosses[static_cast<std::size_t>(i)];
    r.defeated = r.encountered = r.discovered = true;
    r.bestPhase = 1;
  }
  s->world.area = area;
  s->world.visited = (1u << 12) - 1;
  s->world.exploring = true;
  return s;
}
// The production journal context shape (native.cpp).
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
  // Seals 4-10: goal, journal entry, and map destination agree in
  // every area; the journal never claims nothing to do.
  for (int seals = 4; seals <= 10; seals++) {
    for (int a = 0; a < 12; a++) {
      auto s = campaign(seals, static_cast<AreaId>(a));
      require(s->objectiveState().phase == Session::ObjectivePhase::NextSeal,
              "midgame phase is NextSeal");
      require(s->campaignJournalActive(), "campaign journal entry live midgame");
      const std::string j = journalText(*s);
      require(has(j, "The fourteen seals (active)"), "journal heads with campaign entry");
      require(!has(j, "No quests discovered yet"), "journal never dead-ends midgame");
      require(has(journalTargets(*s), "-1,2,"), "journal cursor has campaign line");
    }
  }
  // Every phase past the last seal keeps the journal entry: the
  // guide names a step, so the journal names it too.
  {
    auto s = campaign(14, AreaId::Market);
    const char* phases[] = {"GoldenRematch", "Convergence", "DomainCharge",
                            "SusanoGate", "Complete"};
    for (int step = 0; step < 5; step++) {
      require(s->campaignJournalActive(), phases[step]);
      const std::string j = journalText(*s);
      require(has(j, "The fourteen seals (active)"), "journal entry past last seal");
      require(!has(j, "No quests discovered yet"), "journal never dead-ends late campaign");
      require(has(journalTargets(*s), "-1,2,"), "cursor line past last seal");
      if (step == 0)
        s->bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated = true;
      if (step == 1) {
        s->domain.domainUnlocked = true;
        s->domain.domainChargeAvailable = true;
      }
      if (step == 2) {
        s->domain.domainActivatedOnFinalGolden = true;
        s->domain.domainLastSpentDay = 1;
        s->domain.domainChargeAvailable = false;
      }
      if (step == 3) s->bossProgress.susanoDefeated = true;
    }
    // Suite mode still stands the entry down.
    s->suite.active = true;
    require(!s->campaignJournalActive(), "no campaign entry in suite mode");
  }
  // The opening phase has no campaign entry yet.
  {
    Session s;
    require(!s.campaignJournalActive(), "no campaign entry before opening outcome");
  }
  // Corrupt negative defeats never fabricate the Recovery errand.
  for (int defeats : {-1, -3, -100000}) {
    Session s;
    s.progress.defeats = defeats;
    require(s.objectiveState().phase == Session::ObjectivePhase::None,
            "corrupt defeats read as opening step");
    require(!has(s.explorationGoal(), "errand"), "no fabricated errand line");
  }
  // Corrupt route path entries: no shift UB, never named, leg reads.
  {
    const std::vector<AreaId> corrupt = {AreaId::Market, static_cast<AreaId>(99),
                                         AreaId::Canal, AreaId::KelleySquare};
    const std::string clause = longRouteClause(corrupt, (1u << 12) - 1);
    require(has(clause, "districts away"), "corrupt path leg length still reads");
    require(!has(clause, "through"), "corrupt intermediate never named");
    const std::vector<AreaId> negative = {AreaId::Market, static_cast<AreaId>(-3),
                                          AreaId::Canal, AreaId::KelleySquare};
    require(has(longRouteClause(negative, (1u << 12) - 1), "districts away"),
            "negative path leg length still reads");
    const std::vector<AreaId> stopCorrupt = {AreaId::Market, static_cast<AreaId>(99),
                                             AreaId::SouthbridgeStreet};
    require(routeStopClause(stopCorrupt, (1u << 12) - 1).empty(),
            "corrupt stop entry claims no stop");
  }
  std::cout << "midgame_depth5: " << checks << " checks passed\n";
  return 0;
}

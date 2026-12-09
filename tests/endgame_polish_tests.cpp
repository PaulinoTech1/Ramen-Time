// Endgame polish (autonomous run 2026-12-09): the last third lands
// like an ending. Pins post-completion NPC reactions, the Complete
// objective's post-game next steps, summary post-game accuracy, and
// em-dash-free epilogue/ledger text (Boss rule: never em dashes).
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) { std::cerr << "FAIL: " << what << "\n"; std::exit(1); }
}
using namespace ramen;
bool has(const std::string& h, const char* n) { return h.find(n) != std::string::npos; }
bool noEmDash(const std::string& s) { return s.find("\xe2\x80\x94") == std::string::npos; }
void grantSeals(Session& s) {
  for (const auto& def : kBossDefs) {
    if (std::string(def.tier) != "regional") continue;
    auto& r = s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
    r.discovered = r.encountered = r.defeated = r.restaurantLiberated = r.rewardClaimed = true;
    r.bestPhase = 1; r.victoryCount = 1;
  }
}
void completeCampaign(Session& s, bool allPigs) {
  grantSeals(s);
  auto& g = s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  g.discovered = g.encountered = g.defeated = g.restaurantLiberated = g.rewardClaimed = true;
  g.bestPhase = 3; g.victoryCount = 1;
  if (allPigs) for (const auto id : {BossId::ChashuEmperor, BossId::TonkotsuTitan, BossId::TruffleTyrant}) {
    auto& r = s.bossProgress.bosses[static_cast<std::size_t>(id)];
    r.discovered = r.encountered = r.defeated = r.rewardClaimed = true;
    r.bestPhase = 3; r.victoryCount = 1;
  }
  s.domain.domainUnlocked = true;
  s.domain.domainActivatedOnFinalGolden = true;
  s.domain.domainLastSpentDay = 1;
  s.bossProgress.susanoDiscovered = true;
  s.bossProgress.susanoChallengeUnlocked = true;
  s.bossProgress.susanoDefeated = true;
  s.bossProgress.susanoBestStage = 5;
  s.progress.defeats = 1;
  s.progress.openingVictory = true;
}
}  // namespace
int main() {
  // Post-completion lore: every covered NPC reacts to the ending,
  // distinct from the late-war coda, across all four opinions.
  for (const auto& e : kAjitamaLore) {
    const auto late = ajitamaLoreLine(e.kind, e.key, true, 14, false);
    const auto done = ajitamaLoreLine(e.kind, e.key, true, 14, true);
    require(!done.empty(), "completion lore present for every covered NPC");
    require(done != late, "completion lore differs from late-war coda");
    require(noEmDash(done), "completion lore has no em dash");
  }
  // Pre-completion tiers unchanged.
  require(ajitamaLoreLine(AjitamaSpeakerKind::Walkup, 0, true, 0, false) ==
          ajitamaLoreLine(AjitamaSpeakerKind::Walkup, 0, true, 0),
          "default lore call unchanged");
  // Complete objective names post-game next steps; pigs variant.
  {
    auto s = std::make_unique<Session>();
    completeCampaign(*s, false);
    require(s->objectiveState().phase == Session::ObjectivePhase::Complete, "complete phase");
    const auto goal = s->explorationGoal();
    require(has(goal, "crownless bowl is claimed"), "complete line keeps its crown");
    require(has(goal, "sparring"), "complete line names sparring rematches");
    require(has(goal, "optional pigs"), "complete line names remaining pigs");
    require(has(goal, "Kaedama"), "complete line names Kaedama second helping");
    require(noEmDash(goal), "complete line has no em dash");
  }
  {
    auto s = std::make_unique<Session>();
    completeCampaign(*s, true);
    const auto goal = s->explorationGoal();
    require(!has(goal, "optional pigs"), "no pig errand once all pigs fall");
    require(has(goal, "Kaedama"), "Kaedama still offered with pigs done");
  }
  // Summary post-game accuracy by pig count.
  {
    CampaignRunStats st{}; st.seals = 14; st.pigsDefeated = 3; st.districtsVisited = 12;
    const auto sum = formatCampaignCompleteSummary(st, makePartyView(1u, 0u));
    require(!has(sum, "challenge optional pigs"), "summary drops pig errand at 3/3");
    require(has(sum, "Kaedama"), "summary names Kaedama at 3/3 pigs");
    st.pigsDefeated = 1;
    const auto sum2 = formatCampaignCompleteSummary(st, makePartyView(1u, 0u));
    require(has(sum2, "challenge optional pigs"), "summary keeps pig errand below 3/3");
  }
  // Epilogue cards and ledger: no em dashes, post-game options named.
  {
    FifthBowlEpilogue ep; ep.open();
    WorcesterLedger ledger{}; ledger.seals = 14; ledger.pigs = 3; ledger.districts = 12;
    KaedamaState kaedama{};
    for (int c = 0; c < FifthBowlEpilogue::kCardCount; ++c) {
      const auto text = ep.cardText(c, makePartyView(1u, 0u), ledger, kaedama, 0);
      require(noEmDash(text), "epilogue card has no em dash");
      require(has(text, "Confirm") || has(text, "Dodge"), "epilogue card names its inputs");
    }
    require(noEmDash(formatWorcesterLedger(ledger, kaedama)), "ledger has no em dash");
  }
  std::cout << "endgame_polish: " << checks << " checks passed\n";
  return 0;
}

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
  // Post-game HUD step (2026-12-18): the full completion line runs past
  // compactQuestStep's cut, so the HUD read only "The crownless bowl is
  // claimed. Fourteen seals, every gate open." and named nothing to do.
  // The HUD now names one open door; the journal keeps the full line.
  {
    auto s = std::make_unique<Session>();
    completeCampaign(*s, false);
    s->world.exploring = true;
    const auto full = s->explorationGoal();
    require(has(full, "crownless bowl is claimed") && has(full, "Kaedama"), "journal body keeps the full completion line");
    const auto q = s->questGuidance();
    require(q.rfind("Quest: Worcester is yours. ", 0) == 0, "post-game HUD step leads with the completion beat");
    require(has(q, "still holds the pork house in Kelley Square"), "first standing pig is named with its venue and district");
    require(has(q, "More: Pause > Quest Journal."), "post-game HUD step points to the journal");
    require(q.size() <= 7 + kCurrentStepBudget, "post-game HUD step fits the current-step budget");
    require(noEmDash(q), "post-game HUD step has no em dash");
    require(s->placeObjectiveText() == "Next: " + q.substr(7), "pause place line shows the same post-game step");
    // C2: an undiscovered pig stays generic.
    s->bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)].discovered = false;
    require(has(s->questGuidance(), "An optional pig still holds the pork house"), "an undiscovered pig is not named");
    s->bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)].discovered = true;
    require(has(s->questGuidance(), "The Chashu Emperor still holds the pork house"), "a discovered pig is named");
    // A waiting counter regular leads: it is today's event.
    s->customer.orderState = 3; s->customer.lastRegularDay = s->clock.day - 1;
    require(s->dailyRegularWaiting(), "regular waits");
    const auto reg = s->questGuidance();
    require(has(reg, "Today's counter regular, ") && has(reg, dailyCounterRegular(s->clock.day).name) && has(reg, "waits at the Market ramen counter."), "a waiting regular leads the post-game step");
    s->customer.lastRegularDay = s->clock.day;
    require(!has(s->questGuidance(), "counter regular"), "a served regular drops out of the step");
  }
  {
    auto s = std::make_unique<Session>();
    completeCampaign(*s, true);
    s->world.exploring = true;
    require(has(s->questGuidance(), "18 district ramen shops are still untasted. Your Ramen Passport tracks them."), "with the pigs down, untasted shops are next");
    s->districtShopsTastedMask = kRamenPassportAllMask & ~1u;
    require(has(s->questGuidance(), "1 district ramen shop is still untasted."), "singular shop wording");
    s->districtShopsTastedMask = kRamenPassportAllMask;
    const int plaques = kHistoricalEasterEggCount + kWave3LandmarkCount;
    require(has(s->questGuidance(), (std::to_string(plaques) + " Worcester plaques are still unfound").c_str()), "then unfound plaques");
    for (auto& f : s->easterEggs.found) f = true;
    s->wave3Lore.foundMask = static_cast<std::uint8_t>((1u << kWave3LandmarkCount) - 1u);
    require(has(s->questGuidance(), (std::to_string(kWooBoxCount) + " WooBoxes are still hidden").c_str()), "then hidden WooBoxes");
    s->wooBoxes.foundMask = static_cast<std::uint16_t>((1u << kWooBoxCount) - 1u);
    const auto last = s->questGuidance();
    require(has(last, "Order Kaedama at the Kuru Kuru counter for a second helping."), "with everything found, Kaedama is the door");
    require(last.size() <= 7 + kCurrentStepBudget, "Kaedama step fits the budget");
  }
  // Before the end the HUD step is unchanged (still compactQuestStep).
  {
    auto s = std::make_unique<Session>();
    completeCampaign(*s, false);
    s->bossProgress.susanoDefeated = false;
    s->world.exploring = true;
    require(!has(s->questGuidance(), "Worcester is yours."), "the post-game step waits for Susano");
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

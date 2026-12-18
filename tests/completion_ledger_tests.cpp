#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
 ++gChecks;
 if (!ok) {
  std::fprintf(stderr, "FAIL: %s\n", msg);
  std::exit(1);
 }
}

int main() {
 // 1. Fresh session starts near 0% Worcester completion
 auto s = std::make_unique<Session>();
 const auto startLedger = s->worcesterLedger();
 require(startLedger.completionPercent() <= 5, "fresh session starts near 0%");

 // 2. Drive synthetic 100% Worcester completion across all 10 pillars
 for (int i = 0; i < kBossCount; ++i) {
  s->bossProgress.bosses[static_cast<std::size_t>(i)].discovered = true;
  s->bossProgress.bosses[static_cast<std::size_t>(i)].encountered = true;
  s->bossProgress.bosses[static_cast<std::size_t>(i)].defeated = true;
  s->bossProgress.bosses[static_cast<std::size_t>(i)].bestPhase = 1;
 }
 s->bossProgress.susanoDefeated = true;
 s->bossProgress.susanoBestStage = 5;
 s->world.visited = (1u << static_cast<unsigned>(kWorldAreas)) - 1u;
 for (int q = 0; q < kQuestCount; ++q) {
  s->quests.stages[static_cast<std::size_t>(q)] = 3;
  s->quests.endings[static_cast<std::size_t>(q)] = 1;
 }
 s->progress.grantAllSoy(1u);
 s->cooking.firstCookedMask = (1 << kCookingBrothCount) - 1;
 s->districtShopsTastedMask = (1u << static_cast<unsigned>(kDistrictShopCount)) - 1u;
 s->easterEggs.found.fill(true);
 s->wave3Lore.foundMask = static_cast<std::uint8_t>((1u << kWave3LandmarkCount) - 1u);
 s->wooBoxes.foundMask = static_cast<std::uint16_t>((1u << kWooBoxCount) - 1u);

 const auto fullLedger = s->worcesterLedger();
 require(fullLedger.completionPercent() == 100, "full Worcester state reaches exactly 100%");
 const std::string ledgerText = s->worcesterLedgerText();
 require(ledgerText.find("100% COMPLETE") != std::string::npos &&
         ledgerText.find("Districts: 12/12") != std::string::npos &&
         ledgerText.find("WooBoxes: 10/10") != std::string::npos &&
         ledgerText.find("508 Plaques: 16/16") != std::string::npos,
         "Worcester ledger text renders all 100% counters");

 // 3. Fifth Bowl Epilogue 4-card paging, party-true solo/multi wording, and Dodge skip
 s->epilogue.open();
 require(s->epilogue.active && s->epilogue.card == 0, "epilogue opens on card 0");
 {
  const std::string soloCard = s->epilogue.cardText(0, makePartyView(1u, 0u), fullLedger, s->kaedama, 3);
  require(soloCard.find("stood alone") != std::string::npos && soloCard.find("June") != std::string::npos, "solo epilogue card is party-true");
  const std::string crewCard = s->epilogue.cardText(0, makePartyView(1u, 6u), fullLedger, s->kaedama, 3);
  require(crewCard.find("stood together") != std::string::npos && crewCard.find("Theo") != std::string::npos && crewCard.find("Wren") != std::string::npos,
          "solo+crew epilogue card names crew members");
  const std::string card3 = s->epilogue.cardText(2, makePartyView(1u, 0u), fullLedger, s->kaedama, 3);
  require(card3.find("Kuru Kuru Ramen") != std::string::npos && card3.find("1916 griffins") != std::string::npos, "card 3 honors Kuru Kuru and Worcester");
  const std::string card4 = s->epilogue.cardText(3, makePartyView(1u, 0u), fullLedger, s->kaedama, 3);
  require(card4.find("Kaedama") != std::string::npos && card4.find("Guard (L1) + Confirm") != std::string::npos, "card 4 introduces post-game & Kaedama NG+");
 }
 std::array<Input, 12> idle{};
 idle[0].connected = true;
 s->ambientText.clear(); s->ambientTextTicks = 0;
 require(s->epilogueHudText(1u) == s->epilogueText(1u) && s->epilogueHudText(1u).find("EPILOGUE (1/4)") != std::string::npos,
         "the world HUD shows the open epilogue card");
 s->step(idle, 1u); // release confirmHeld
 for (int c = 0; c < 4; ++c) {
  require(s->epilogueHudText(1u).find("(" + std::to_string(c + 1) + "/4)") != std::string::npos, "the world HUD follows the epilogue to each card");
  std::array<Input, 12> press = idle;
  press[0].interact = true;
  s->step(press, 1u);
  s->step(idle, 1u);
 }
 require(!s->epilogue.active, "4 Confirm presses complete and close the epilogue");
 require(s->epilogueHudText(1u).empty(), "a closed epilogue leaves the world HUD alone");

 s->epilogue.open();
 s->step(idle, 1u);
 {
  std::array<Input, 12> skip = idle;
  skip[0].dodge = true;
  s->step(skip, 1u);
 }
 require(!s->epilogue.active, "Dodge skips the epilogue cleanly");

 // 4. The Susano victory opens the epilogue with its banner on top and the
 // card below; once the banner fades the card stands alone.
 {
  auto v = std::make_unique<Session>();
  v->recordSusanoVictory(1u);
  require(v->epilogue.active, "the first Susano victory opens the epilogue");
  const std::string hud = v->epilogueHudText(1u);
  const auto banner = hud.find("THE FIFTH BOWL\nYOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.");
  const auto card = hud.find("THE FIFTH BOWL: EPILOGUE (1/4)");
  require(banner != std::string::npos && card != std::string::npos && banner < card, "the victory banner stays above the first epilogue card");
  require(hud.size() >= 14 && hud.rfind("Press Confirm: next | Dodge: return to Worcester") + std::string("Press Confirm: next | Dodge: return to Worcester").size() == hud.size(),
          "the card's controls line is the last line the player reads");
  v->ambientTextTicks = 0;
  require(v->epilogueHudText(1u) == v->epilogueText(1u), "once the banner fades the card stands alone");
 }
 std::cout << "completion_ledger_tests: " << gChecks << " checks PASS\n";
 return 0;
}

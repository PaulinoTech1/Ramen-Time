// Journal depth pass 4: journal and manual honesty.
// Gaps on main: the Hunger lesson stated fight-start health as
// absolute numbers (90/100) although the code scales the tier
// percent by build maxHealth, so a Vitality build starts above
// the stated number; the Field Manual Done card stated the
// campaign as seals then the Golden Chicken rematch, implying
// the rematch ends it although the campaign continues past it
// (depth 3 dropped "final" but left the implication); the
// character sheet attribute legend omitted Agility's dodge
// cooldown effect that the Bowl Builder states; the sheet listed
// a duplicated equipped ingredient/technique once per slot
// although computeBuild dedupes it to one effect.
#include "gameplay/completion_ledger.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/pause_menu.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
 ++gChecks;
 if (!ok) {
  std::fprintf(stderr, "FAIL: %s\n", msg);
  std::exit(1);
 }
}
static bool has(const std::string& text, const std::string& needle) {
 return text.find(needle) != std::string::npos;
}
static int countOf(const std::string& text, const std::string& needle) {
 int n = 0;
 for (std::size_t p = text.find(needle); p != std::string::npos;
      p = text.find(needle, p + needle.size())) ++n;
 return n;
}

int main() {
 // Hunger lesson: tier health is a percent of build maxHealth
 // (restaurant.h fightStartFor + applyFightStart scaling).
 {
  MovesTutorial t;
  t.lesson = TutorialLesson::Hunger;
  const std::string text = tutorialText(t);
  require(has(text, "Starving (under 20 fullness): 90% health, 9 eggs"),
          "hunger lesson states Starving health as a percent");
  require(has(text, "Peckish (20 to 59): full health, 12 eggs"),
          "hunger lesson states Peckish full health");
  require(has(text, "Satisfied (60 to 89): full health, 14 eggs"),
          "hunger lesson states Satisfied full health");
  require(has(text, "Full (90 and up): full health, 16 eggs"),
          "hunger lesson states Full full health");
  require(!has(text, "90 health") && !has(text, "100 health"),
          "hunger lesson states no absolute health number");
 }
 // Done card: seals, rematch, and the campaign continues past
 // the rematch; the secret beyond is never named.
 {
  MovesTutorial t;
  t.lesson = TutorialLesson::Done;
  const std::string text = tutorialText(t);
  require(has(text, "fourteen seal holders"), "Done card states the seal goal");
  require(has(text, "Golden Chicken rematch"), "Done card names the rematch");
  require(has(text, "what lies past it"),
          "Done card states the campaign continues past the rematch");
  require(!has(text, "Susano"), "Done card never names the secret beyond");
 }
 // Character sheet legend matches the Builder attribute effects,
 // including Agility's dodge cooldown.
 {
  std::array<CharacterLevel, 12> levels{};
  std::array<PlayerLoadout, 12> loadouts{};
  std::array<TechniqueMastery, 12> mastery{};
  const std::string text = characterText(levels, loadouts, mastery);
  require(has(text, "Agility +2% walk, -2% dodge cooldown"),
          "sheet legend states Agility walk and dodge cooldown");
 }
 // Sheet equipped lists dedupe like computeBuild: one line entry
 // per distinct ingredient/technique, however many slots hold it.
 {
  std::array<CharacterLevel, 12> levels{};
  std::array<PlayerLoadout, 12> loadouts{};
  std::array<TechniqueMastery, 12> mastery{};
  loadouts[0] = startingLoadout();
  loadouts[0].ingredients[2] = loadouts[0].ingredients[0];
  loadouts[0].techniques[1] = loadouts[0].techniques[0];
  const std::string text = characterText(levels, loadouts, mastery);
  const std::string p1 = text.substr(text.find("P1 "), text.find("P2 ") - text.find("P1 "));
  require(countOf(p1, "Shoyu Tare") == 1,
          "sheet lists a duplicated ingredient once");
  require(countOf(p1, "Mise en Place") == 1,
          "sheet lists a duplicated technique once");
 }
 // Ledger audit pins: fresh state and totals stay honest.
 {
  BossProgress bp;
  DistrictWorld world;
  QuestLog quests;
  CampaignProgress progress;
  HistoricalEasterEggs eggs;
  Wave3LoreState wave3;
  WooBoxState wooBoxes;
  const WorcesterLedger led =
      computeWorcesterLedger(bp, world, quests, progress, 0, 0, eggs, wave3, wooBoxes);
  require(led.totalPoints() == 122, "ledger total is 122 points"); // shops denominator 18 (liberated venues); see journal_depth2 breakdown
  require(led.soysOwned == 0 && led.soysTotal == 17,
          "ledger soy excludes the always-owned No sauce");
  require(led.completionPercent() == 0, "fresh ledger reads 0 percent");
  const std::string text = formatWorcesterLedger(led, KaedamaState{});
  require(has(text, "Seals: 0/14") && has(text, "Quests: 0/24"),
          "ledger states seal and quest denominators");
 }
 // Journal audit pins: undiscovered quests leak nothing, earned
 // achievements named with count, unearned never named.
 {
  QuestLog log;
  const std::string fresh = questJournalText(log);
  require(has(fresh, "No quests discovered yet."),
          "fresh journal states no quests discovered");
  require(!has(fresh, "Achievements:"), "fresh journal has no achievements line");
  log.unlockAchievement(0);
  const std::string earned = questJournalText(log);
  require(has(earned, "Achievements: 1/9 earned: Solo Bowl."),
          "journal names the earned achievement with its count");
  require(!has(earned, "The Fifth Bowl"),
          "journal never names an unearned achievement");
 }
 std::printf("journal_depth4: %d checks passed\n", gChecks);
 return 0;
}

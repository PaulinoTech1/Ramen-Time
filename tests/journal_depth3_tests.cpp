// Journal depth pass 3: journal and manual honesty.
// Gaps on main: quests 2 and 3 grant their achievements in
// production (mirrorSoftSoulQuest / mirrorWinterQuest, called from
// Session) yet the journal suppressed their reward lines on a stale
// no-grant-path premise; the Worcester ledger counted the always-
// owned "No sauce" bit as a collected soy sauce (fresh ledger read
// 1/18); the character sheet counted owned-ingredient bits outside
// the catalog and stated no denominator; the Field Manual Done card
// called the Golden Chicken rematch "final" although the campaign
// continues past it.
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

int main() {
 // Completed quest 2: reward line names the granted achievement,
 // matching the production mirror grant.
 {
  QuestLog log;
  log.discover(2); log.activate(2);
  log.unlockAchievement(6);
  log.complete(2, 3);
  const std::string text = questJournalText(log);
  require(has(text, "Reward: Quiet Kindness achievement (granted)"),
          "quest 2 reward line shows granted Quiet Kindness");
 }
 // Completed quest 3: same for Warmth for Two.
 {
  QuestLog log;
  log.discover(3); log.activate(3);
  log.unlockAchievement(1);
  log.complete(3, 5);
  const std::string text = questJournalText(log);
  require(has(text, "Reward: Warmth for Two achievement (granted)"),
          "quest 3 reward line shows granted Warmth for Two");
 }
 // Discovered quest 2 before completion: determined reward reads
 // pending, like quest 0 Solo Bowl. Undiscovered: no reward line,
 // no achievement name leak.
 {
  QuestLog log;
  log.discover(2);
  const std::string text = questJournalText(log);
  require(has(text, "Reward: Quiet Kindness achievement (pending)"),
          "discovered quest 2 reward reads pending");
  const std::string fresh = questJournalText(QuestLog{});
  require(!has(fresh, "Quiet Kindness"), "undiscovered quest 2 leaks no reward");
  require(!has(fresh, "Warmth for Two"), "undiscovered quest 3 leaks no reward");
 }
 // Ledger soy count: "No sauce" is not a collected sauce. Fresh
 // progress owns only bit 0, so the count is 0 of 17 real sauces.
 {
  BossProgress bp; DistrictWorld world; QuestLog quests;
  CampaignProgress progress; HistoricalEasterEggs eggs;
  Wave3LoreState wave3; WooBoxState woo;
  const WorcesterLedger fresh =
      computeWorcesterLedger(bp, world, quests, progress, 0, 0, eggs, wave3, woo);
  require(fresh.soysOwned == 0, "fresh ledger counts no collected soy sauce");
  require(fresh.soysTotal == 17, "ledger soy denominator is the 17 real sauces");
  progress.owned[0] |= (1u << 1) | (1u << 17);
  const WorcesterLedger two =
      computeWorcesterLedger(bp, world, quests, progress, 0, 0, eggs, wave3, woo);
  require(two.soysOwned == 2, "ledger counts owned real sauces only");
  require(fresh.totalPoints() == 122, "ledger total derives to 122 points"); // shops denominator 18 (liberated venues); see journal_depth2 breakdown
 }
 // Character sheet owned count: catalog bits only, with denominator.
 // Bits 29..31 are outside the 29-ingredient catalog and never count.
 {
  std::array<CharacterLevel, 12> levels{};
  std::array<PlayerLoadout, 12> loadouts{};
  std::array<TechniqueMastery, 12> mastery{};
  loadouts[0] = startingLoadout();
  loadouts[0].ownedIngredients |= (1u << 29) | (1u << 30) | (1u << 31);
  const std::string text = characterText(levels, loadouts, mastery);
  require(has(text, "2 owned of 29"), "sheet owned count is catalog-only with denominator");
  require(!has(text, "5 owned"), "sheet never counts non-catalog ingredient bits");
 }
 // Field Manual Done card: the Golden rematch is not called final
 // (the campaign continues past it; nothing beyond it is named).
 {
  MovesTutorial t;
  t.lesson = TutorialLesson::Done;
  const std::string text = tutorialText(t);
  require(has(text, "fourteen seal holders"), "Done card states the seal goal");
  require(!has(text, "final Golden Chicken"), "Done card never calls the rematch final");
  require(!has(text, "Susano"), "Done card leaks no endgame boss");
 }
 std::printf("journal_depth3: %d checks passed\n", gChecks);
 return 0;
}

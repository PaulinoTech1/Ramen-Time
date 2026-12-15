// Journal depth pass 2: the journal as memory. Earned achievements
// were invisible outside quest reward lines (the Fifth Bowl
// achievement was never named as an achievement anywhere), and the
// Worcester ledger header carried a player-facing em dash. The
// journal now names earned achievements only: unearned names never
// appear, so the secret ending stays secret until earned.
#include "gameplay/completion_ledger.h"
#include "gameplay/pause_menu.h"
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
 // No achievements earned: no achievements line, footer unchanged.
 {
  QuestLog log;
  log.stages[0] = 1;
  const std::string text = questJournalText(log);
  require(!has(text, "Achievements:"), "no achievements line before any are earned");
  require(has(text, "Complete: 0/1 known, of 24 quests.\n"), "quest footer unchanged");
 }
 // Earned subset: count and earned names only; unearned stay hidden,
 // including the secret Fifth Bowl.
 {
  QuestLog log;
  log.stages[0] = 3;
  log.unlockAchievement(0); // Solo Bowl
  log.unlockAchievement(2); // Base Rate
  const std::string text = questJournalText(log);
  require(has(text, "Achievements: 2/9 earned: Solo Bowl, Base Rate."),
          "earned achievements named with honest count");
  require(!has(text, "The Fifth Bowl"), "unearned secret achievement never named");
  require(!has(text, "Quiet Kindness"), "unearned achievement never named");
  require(!has(text, "Warmth for Two"), "unearned achievement never named");
 }
 // All nine earned: full count, every name, wrapped inside the
 // journal line bound.
 {
  QuestLog log;
  for (int a = 0; a < kAchievementCount; ++a) log.unlockAchievement(a);
  const std::string text = questJournalText(log);
  require(has(text, "Achievements: 9/9 earned:"), "full achievement count stated");
  for (int a = 0; a < kAchievementCount; ++a)
   require(has(text, kAchievementNames[static_cast<std::size_t>(a)]),
           "every earned achievement named");
  std::size_t start = 0;
  while (start < text.size()) {
   const std::size_t nl = text.find('\n', start);
   const std::size_t end = nl == std::string::npos ? text.size() : nl;
   require(end - start <= 140, "journal line inside the 140-column wrap bound");
   if (nl == std::string::npos) break;
   start = nl + 1;
  }
 }
 // Achievements show even with no quests discovered (a torn or
 // migrated log can carry achievements alone).
 {
  QuestLog log;
  log.unlockAchievement(8); // The Fifth Bowl
  const std::string text = questJournalText(log);
  require(has(text, "No quests discovered yet."), "empty quest state still stated");
  require(has(text, "Achievements: 1/9 earned: The Fifth Bowl."),
          "earned achievement shown without quests");
 }
 // Ledger header: percent stated, no em dash in player-facing text.
 {
  WorcesterLedger ledger;
  KaedamaState kaedama;
  const std::string text = formatWorcesterLedger(ledger, kaedama);
  require(has(text, "WORCESTER 100% FIELD LEDGER"), "ledger header present");
  require(has(text, "% COMPLETE"), "ledger percent stated");
  require(!has(text, "\xE2\x80\x94"), "no em dash in the ledger");
  require(ledger.totalPoints() == 122, "ledger total derives to 122 points"); // 14 seals+3 pigs+2 endgame+12 districts+24 quests+17 soys+6 broths+18 shops+16 plaques+10 WooBoxes
 }
 std::printf("journal_depth2: %d checks passed\n", gChecks);
 return 0;
}

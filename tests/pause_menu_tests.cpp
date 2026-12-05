// Pause menu (Cinematic Combat and Visual Overhaul, M11): the entry
// list, the Character sheet, and the Quest Journal.
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"pause menu assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
} // namespace
int main() {
 {
  Session fresh;
  require((fresh.knownPauseFeatures()&(1u<<2))==0,"fresh campaign hides Bowl Builder");
  require((fresh.knownPauseFeatures()&((1u<<3)|(1u<<4)))==0,"fresh campaign hides undiscovered journal and map");
  const auto basic=characterText(fresh.levels,fresh.loadouts,fresh.mastery,fresh.bowlBuilderKnown());
  require(basic.find("Bowl:")==std::string::npos && basic.find("Techniques:")==std::string::npos,"character panel cannot leak hidden build systems");
  fresh.opening=MarketOpening::afterOrder(); fresh.progress.result=RunResult::Defeat; fresh.fortune.page=3;
  require(!fresh.bowlBuilderKnown(),"finishing a fight alone does not reveal the counter's builder");
  require(fresh.openCounter(),"first counter visit is reachable after the fight");
  require(fresh.bowlBuilderKnown() && (fresh.knownPauseFeatures()&(1u<<2)),"first counter visit reveals Bowl Builder");
  fresh.meal.counterOpen=false;
  require(fresh.bowlBuilderKnown(),"leaving the counter does not forget discovery");
  Session restored;
  require(loadNarrative(saveNarrative(fresh.story),restored.story),"counter discovery survives an existing save record roundtrip");
  require(restored.bowlBuilderKnown(),"restored counter visit reveals the known feature");
  require(!Session{}.bowlBuilderKnown(),"a fresh campaign does not inherit the other campaign's discovery");
 }
 // --- The entry list: eight functional entries, including the World Map (M12) ---
 {
  require(kPauseMenuEntryCount==8,"the pause menu has eight entries");
  require(std::string(kPauseMenuEntries[0])=="Resume","the first entry is Resume");
  require(std::string(kPauseMenuEntries[4])=="World Map","the World Map entry sits after the Quest Journal");
  require(std::string(kPauseMenuEntries[7])=="Return to Main Menu","the last entry is Return to Main Menu");
 }
 // --- The Character sheet: four players, levels, attributes, bowl, techniques ---
 {
  std::array<CharacterLevel,12> levels{}; std::array<PlayerLoadout,12> loadouts{}; std::array<TechniqueMastery,12> mastery{};
  levels[0].level=5; levels[0].xp=450; levels[0].attributes[1]=3; // Strength 3 (3 of 4 points spent, 1 unspent)
  loadouts[0].bowl=3; // Forged Iron (index 3)
  loadouts[0].techniques[0]=0; // Mise en Place
  mastery[0].xp[0]=30; // Skilled tier
  const auto text=characterText(levels,loadouts,mastery);
  require(text.find("CHARACTER")!=std::string::npos,"the character sheet has a title");
  require(text.find("P1 June | Lv 5 | XP 450")!=std::string::npos,"the sheet shows player 1's level and XP");
  require(text.find("Strength 3")!=std::string::npos,"the sheet shows the attributes");
  require(text.find("Points 1")!=std::string::npos,"the sheet shows the unspent points (level 5 = 4 points, 3 spent)");
  require(text.find("Forged Iron")!=std::string::npos,"the sheet shows the equipped bowl");
  require(text.find("Mise en Place (Skilled)")!=std::string::npos,"the sheet shows the equipped technique with its mastery tier");
  require(text.find("P4 Sol | Lv 1")!=std::string::npos,"the sheet shows the other players at level 1");
 }
 // --- The Quest Journal: 24 quests with status ---
 {
  QuestLog log;
  const auto empty=questJournalText(log);
  require(empty.find("QUEST JOURNAL")!=std::string::npos,"the journal has a title");
  require(empty.find("Solo Bowl")==std::string::npos,"an undiscovered quest title is hidden");
  require(empty.find("/24")==std::string::npos,"the hidden quest catalog size is not revealed");
  log.discover(0); log.activate(0); log.complete(0,3);
  const auto one=questJournalText(log);
  require(one.find("Solo Bowl (complete)")!=std::string::npos,"a known completed quest is shown without internal ending IDs");
  require(one.find("Complete: 1/1")!=std::string::npos,"completion counts only discovered quests");
  log.discover(7); log.activate(7);
  const auto two=questJournalText(log);
  require(two.find("[*]")!=std::string::npos,"an active quest is marked");
  // --- Day 3 G3: every known quest names where to go next (R1 M3:
  // the where line comes from the target resolver, not the registry
  // hint prose; the registry still carries hints until M5 deletes the
  // parallel copies, so the validity assertion below still holds).
  // Completed entries list below the divider with ending and result
  // text instead of a where line (Change 2); active entries keep the
  // where line. ---
  require(ramen::validQuestDefs(),"every quest definition carries a hint (the registry is invalid without one)");
  require(one.find("Ending: Ambiguous")!=std::string::npos,"a completed quest shows its ending below the divider");
  require(one.find("The young man sits alone, eating one bowl quietly.")!=std::string::npos,"a completed quest shows its result text below the divider");
  require(one.find("--- Completed ---")!=std::string::npos,"the completed divider separates finished quests");
  require(two.find("-> The engineers, in the Market")!=std::string::npos,"an active quest shows its where line too");
  QuestLog hidden; hidden.discover(0);
  const auto hiddenText=questJournalText(hidden);
  require(hiddenText.find("Perfect Pressure")==std::string::npos && hiddenText.find("engineers")==std::string::npos,"an undiscovered quest stays hidden entirely, where line included");
  // The where lines are resolver data from the static records, never
  // saved state: a save/reload of the log reproduces the identical
  // journal text.
  QuestLog reloaded{};
  require(ramen::loadQuests(ramen::saveQuests(log),reloaded),"the journal log round-trips");
  require(questJournalText(reloaded)==two,"the reloaded journal shows the identical where lines");
 }
 // --- Batch S0, A7: the native predicates behind Restart fight
 // visibility during a regional fight. The RESTART bit itself is
 // Java-side (PauseMenu.RESTART_BIT, pinned by the
 // PauseNavigationChecks Java checks with the restartable()
 // truth table); here the native side pins that a regional fight
 // is active, that the feature mask stays well formed while it
 // runs, and that a regional restart changes neither the mask nor
 // the fight's active state. ---
 {
  Session s;
  require(!s.regionalActive(),"no regional fight is active in a fresh session");
  const unsigned freshFeatures=s.knownPauseFeatures();
  require((freshFeatures&((1u<<0)|(1u<<1)|(1u<<5)|(1u<<6)|(1u<<7)))==((1u<<0)|(1u<<1)|(1u<<5)|(1u<<6)|(1u<<7)),"the baseline pause entries are known in a fresh session");
  require(s.startRegionalFight(BossId::CensusHen,1),"the regional fight starts");
  require(s.regionalActive(),"the regional fight is active for the pause menu");
  const unsigned fightFeatures=s.knownPauseFeatures();
  require((fightFeatures&((1u<<0)|(1u<<1)|(1u<<5)|(1u<<6)|(1u<<7)))==((1u<<0)|(1u<<1)|(1u<<5)|(1u<<6)|(1u<<7)),"the baseline pause entries stay known during a regional fight");
  require(s.restartRegionalFight(1),"the regional restart rebuilds");
  require(s.regionalActive(),"the rebuilt regional fight is still active for the pause menu");
  require(s.knownPauseFeatures()==fightFeatures,"a regional restart changes no pause feature");
  s.regional.reset();
  require(!s.regionalActive(),"no regional fight is active after the fight ends");
 }
 // --- F1: the Recovery campaign journal entry and its cursor line.
 // Derived by Session (objectiveState/explorationGoal), passed via
 // the context; no quest record, no persisted state.
 {
  Session s; s.progress.defeats=1;
  const QuestDerivationInputs in{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
  QuestJournalContext ctx{in,&s.bossProgress,&s.progress,&s.loadouts};
  require(questJournalText(ctx).find("The errand")==std::string::npos,"f1: no Recovery entry without the derived flag");
  ctx.recoveryActive=s.recoveryObjectiveActive();
  ctx.recoveryArea=s.objectiveState().area;
  ctx.recoveryNext=s.explorationGoal();
  const std::string text=questJournalText(ctx);
  require(text.find(" [*] The errand (active)")!=std::string::npos,"f1: Recovery entry lists in the journal");
  require(text.find(ctx.recoveryNext)!=std::string::npos,"f1: journal body is the guide head line");
  require(text.find("No quests discovered yet")==std::string::npos,"f1: Recovery entry replaces the empty-journal line");
  const std::string targets=questJournalTargetsText(ctx);
  const std::string expect="-1,2,"+std::to_string(static_cast<int>(AreaId::SouthbridgeStreet))+",0\n";
  require(targets.rfind(expect,0)==0,"f1: targets query heads with the campaign cursor line");
 }
 std::cout<<"pause menu tests: "<<checks<<" checks passed\n";
}

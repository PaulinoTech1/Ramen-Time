// Pause menu (Cinematic Combat and Visual Overhaul, M11): the entry
// list, the Character sheet, and the Quest Journal.
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/pause_menu.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"pause menu assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
} // namespace
int main() {
 // --- The entry list: seven functional entries, no World Map (M12) ---
 {
  require(kPauseMenuEntryCount==7,"the pause menu has seven entries");
  require(std::string(kPauseMenuEntries[0])=="Resume","the first entry is Resume");
  require(std::string(kPauseMenuEntries[6])=="Return to Main Menu","the last entry is Return to Main Menu");
  bool hasMap=false; for(const auto* e:kPauseMenuEntries) if(std::string(e)=="World Map") hasMap=true;
  require(!hasMap,"the World Map entry is omitted until the map exists (M12)");
 }
 // --- The Character sheet: four players, levels, attributes, bowl, techniques ---
 {
  std::array<CharacterLevel,4> levels{}; std::array<PlayerLoadout,4> loadouts{}; std::array<TechniqueMastery,4> mastery{};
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
  require(empty.find("Complete: 0/24")!=std::string::npos,"an empty journal shows 0/24");
  require(empty.find("Solo Bowl")!=std::string::npos,"the journal lists the hand-built quests");
  log.discover(0); log.activate(0); log.complete(0,3);
  const auto one=questJournalText(log);
  require(one.find("[X] Solo Bowl (ending 3)")!=std::string::npos,"a completed quest shows its ending");
  require(one.find("Complete: 1/24")!=std::string::npos,"the journal counts the completed quest");
  log.discover(7); log.activate(7);
  const auto two=questJournalText(log);
  require(two.find("[*]")!=std::string::npos,"an active quest is marked");
 }
 std::cout<<"pause menu tests: "<<checks<<" checks passed\n";
}

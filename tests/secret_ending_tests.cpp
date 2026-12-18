// The Susano secret ending (Susano M12): defeating the Susano Chicken,
// the chicken that was not supposed to lose, unlocks THE FIFTH BOWL
// achievement and shows the ending line. The achievement is the ninth
// entry in the registry (index 8, appended so the eight existing ids never
// move); it is not a quest reward, so no QuestDef or story option names
// it. It persists in RTQUEST (bit 8); the line is a 240-tick ambient
// banner, the same channel as the Limitless Ajitama announcement. A wipe
// awards nothing. Host-tested via constructed campaign state (all fourteen
// seals, the final Golden Chicken beaten, the Domain unlocked and used on
// the final Golden), because eleven of the fourteen regional chickens are
// still registry-only and the gate is not reachable in live play yet.
#include <iostream>
#include <string>
#include <variant>
#include "../gameplay/session.h"
#include "../gameplay/bosses/susano_chicken.h"
#include "../gameplay/susano_choice.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static Inputs press(unsigned player=0) { auto in=idle(); in[player].interact=true; return in; }
// Drive a session into exploration in the given area.
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight; // reach fightReady without playing the opening
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory; // encounter ended, counter allowed
 s.world.enter(presence);
 s.world.area=area;
}
// Defeat every regional chicken (all fourteen seals). A defeated record
// needs encountered + bestPhase>=1 to stay valid.
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  ++n;
 }
}
static void grantGolden(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
// Open the secret gate: fourteen seals, the final Golden Chicken beaten,
// the Domain unlocked and used on the final Golden, the charge spent.
static void openGate(Session& s) {
 grantSeals(s); grantGolden(s);
 s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
}
// Stand player 1 at the convergence circle (5,-2) on Worcester Common.
static void atCircle(Session& s) {
 s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
}
// Accept the choice and start the fight; the caller drives the outcome.
static void startFight(Session& s) {
 exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s);
 s.step(idle(),15); // clear the post-enter hold
 s.step(press(0),15);
 s.step(idle(),15); // release the press
 // Confirm on "more" reads the offer through to its accept line.
 for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(0),15); s.step(idle(),15); }
 s.step(press(0),15);
 require(s.regional.has_value() && s.regional->id()==BossId::SusanoChicken,"the choice starts the Susano Chicken fight");
}
int main() {
 // --- The registry: nine achievements, The Fifth Bowl last ---
 {
  require(kAchievementCount==9,"nine achievements are registered");
  require(kAchievementFifthBowl==8,"The Fifth Bowl is achievement 8");
  require(std::string(kAchievementNames[static_cast<std::size_t>(kAchievementFifthBowl)])=="The Fifth Bowl","achievement 8 is named The Fifth Bowl");
  require(std::string(kAchievementNames[0])=="Solo Bowl" && std::string(kAchievementNames[7])=="The Fourth Chair","the eight existing achievements keep their ids");
  require(validQuestDefs(),"the quest registry still validates with nine achievements");
 }
 // --- QuestLog: the ninth bit unlocks, persists, and bounds the set ---
 {
  QuestLog q;
  require(!q.hasAchievement(kAchievementFifthBowl),"a fresh log holds no Fifth Bowl");
  require(q.unlockAchievement(kAchievementFifthBowl) && q.hasAchievement(kAchievementFifthBowl),"The Fifth Bowl unlocks once");
  require(!q.unlockAchievement(kAchievementFifthBowl),"The Fifth Bowl cannot unlock twice");
  require(!q.unlockAchievement(-1) && !q.unlockAchievement(9),"achievement ids are bounded at nine");
  require(q.achievements==256u,"only the ninth bit is set");
  QuestLog all;
  for(int i=0;i<kAchievementCount;i++) require(all.unlockAchievement(i),"every achievement unlocks");
  require(all.achievements==511u && validQuestLog(all),"all nine achievements set is valid");
  QuestLog over=all; over.achievements=512u;
  require(!validQuestLog(over),"bit 9 is outside the achievement set");
  QuestLog old; old.achievements=255u;
  require(validQuestLog(old),"an old save with all eight bits still validates");
  // Save/load round-trip with the ninth bit set (same RTQUEST 2 record).
  QuestLog saved;
  saved.unlockAchievement(0); saved.unlockAchievement(kAchievementFifthBowl);
  saved.discover(0); saved.activate(0); saved.complete(0,3);
  const auto text=saveQuests(saved); QuestLog restored;
  require(loadQuests(text,restored) && saveQuests(restored)==text,"the record with The Fifth Bowl restores exactly");
  require(restored.hasAchievement(0) && restored.hasAchievement(kAchievementFifthBowl) && restored.stages[0]==3,"The Fifth Bowl survives the save round-trip");
  require(validQuestLog(restored),"the restored log validates");
 }
 // --- Session: victory unlocks THE FIFTH BOWL and shows the ending line ---
 {
  Session s; startFight(s);
  require(!s.quests.hasAchievement(kAchievementFifthBowl),"the achievement is not held before the fight");
  require(s.ambientText.find("THE FIFTH BOWL")==std::string::npos,"no ending line before the victory");
  s.regional->setBossHealth(0);
  s.step(idle(),15);
  require(!s.regional.has_value(),"the fight ends on victory");
  require(s.bossProgress.susanoDefeated,"victory records the defeat");
  require(s.quests.hasAchievement(kAchievementFifthBowl),"victory unlocks THE FIFTH BOWL");
  require(s.ambientText.find("THE FIFTH BOWL")!=std::string::npos,"the banner names THE FIFTH BOWL");
  require(s.ambientText.find("YOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.")!=std::string::npos,"the banner carries the ending line verbatim");
  require(s.ambientTextTicks==240,"the ending line shows for 240 ticks");
  require(validQuestLog(s.quests),"the victory quest log validates");
  // The achievement persists in RTQUEST after the victory.
  QuestLog restored;
  require(loadQuests(saveQuests(s.quests),restored) && restored.hasAchievement(kAchievementFifthBowl),"THE FIFTH BOWL persists in the save after victory");
  // The banner fades after 240 exploration ticks; the achievement stays.
  for(int t=0;t<240;t++) s.step(idle(),15);
  require(s.ambientText.empty() && s.quests.hasAchievement(kAchievementFifthBowl),"the banner fades but the achievement stays");
 }
 // --- Session: a wipe awards no achievement and shows no ending line ---
 {
  Session s; startFight(s);
  std::get<SusanoChickenEncounter>(s.regional->enc).boss.stage=3; // the party reached the Examiner
  for(unsigned i=0;i<4;i++) s.regional->arena().players[i].health=0;
  s.step(idle(),15);
  require(!s.regional.has_value(),"the fight ends on a party wipe");
  require(!s.bossProgress.susanoDefeated && !s.quests.hasAchievement(kAchievementFifthBowl),"a wipe records no defeat and no achievement");
  require(s.ambientText.find("THE FIFTH BOWL")==std::string::npos && s.ambientText.find("NOT SUPPOSED TO LOSE")==std::string::npos,"a wipe shows no ending line");
  // A later victory on the retry still unlocks it.
  s.step(idle(),15); // clear the post-fight hold
  s.step(press(0),15);
  s.step(idle(),15);
  s.step(press(0),15);
  require(s.regional.has_value(),"the choice is offered again after a wipe");
  s.regional->setBossHealth(0);
  s.step(idle(),15);
  require(s.bossProgress.susanoDefeated && s.quests.hasAchievement(kAchievementFifthBowl),"the retry victory unlocks THE FIFTH BOWL");
  require(s.ambientText.find("YOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.")!=std::string::npos,"the retry victory shows the ending line");
 }
 std::cout<<"secret_ending: "<<checks<<" checks passed\n";
 return 0;
}

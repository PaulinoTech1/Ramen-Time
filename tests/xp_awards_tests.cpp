// Operation Refinement Phase 1: repeat boss XP + centralize XP awards.
// Two changes, both in gameplay/session.h:
// (1) Repeat is per boss, from the boss record: a repeat win against the
// SAME boss grants half XP (integer-halved, minimum 1); a first win
// against a new boss always grants the full 100, even after other bosses
// were beaten. Before this change the rule was per player (any prior
// boss win halved every later first win), which contradicted levels.h's
// own rule ("the same boss defeated again") and taxed a first win
// against a brand-new boss at 50. bossWins now counts distinct
// first-time boss wins and repeatWins counts repeat wins.
// (2) All XP grants flow through Session::awardXp, the single entry
// point: boss wins and the two Technocopia quest grants. Quest XP used
// to call addXp directly and skipped grantLevelRewards, so a quest
// grant that leveled a player up gave no level-up rewards; it now does.
// The opening / hungry-rematch victories record the Golden Chicken win
// count (victoryCount) for the repeat rule, but deliberately do NOT mark
// the boss defeated or liberate the Market: the final Golden Chicken
// rematch owns those, and convergenceAvailable keys on defeated.
#include <iostream>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool ownsIngredient(const Session& s,int p,const char* id) { const int i=ingredientIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedIngredients&(1u<<static_cast<unsigned>(i)))!=0; }
static bool ownsTechnique(const Session& s,int p,const char* id) { const int i=techniqueIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedTechniques&(1u<<static_cast<unsigned>(i)))!=0; }
static const BossRecord& record(const Session& s,BossId id) { return s.bossProgress.bosses[static_cast<std::size_t>(id)]; }
// Drive an opening / hungry-rematch victory, step-driven (the
// progression_integration_tests pattern).
static void winOpening(Session& s,unsigned presence) {
 s.startHungryFight(presence);
 s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true;
 s.step(idle(),presence);
 require(s.progress.result==RunResult::Victory,"the driven opening fight ends in victory");
 // The first win plays the domain show; dismiss it so a later driven
 // fight can start (fight restarts wait for the dismiss).
 if(s.domainShowScene.active) {
  for(int t=0;t<600;t++) s.step(idle(),presence);
  auto c=idle(); c[0].interact=true; s.step(c,presence); s.step(idle(),presence);
 }
}
int main() {
 // --- awardXp: the single entry point ---
 {
  Session s;
  s.awardXp(2,100,false);
  require(s.levels[0].level==1 && s.levels[0].xp==0,"presence 2 reaches only player 1");
  require(s.levels[1].level==2 && s.levels[1].xp==0,"a present player banks the full 100 XP and levels to 2");
  s.awardXp(15,0,false);
  require(s.levels[1].xp==0 && s.levels[0].xp==0,"a zero XP grant is a no-op");
  s.awardXp(15,-5,false);
  require(s.levels[1].xp==0,"a negative XP grant is a no-op");
  Session half;
  half.awardXp(1,1,true);
  require(half.levels[0].xp==1,"a 1 XP repeat grant pays the minimum 1 XP, not 0");
  half.awardXp(1,100,true);
  require(half.levels[0].xp==51 && half.levels[0].level==1,"a repeat grant halves 100 to 50, no level-up");
  // A level-up through awardXp grants the level-up rewards (the
  // centralization fix: quest XP used to skip grantLevelRewards).
  Session up;
  up.levels[0].level=9; up.levels[0].xp=xpForLevel(9)-10;
  require(!ownsIngredient(up,0,"thin_alkaline_noodles"),"no Thin Alkaline Noodles before level 10");
  require(!ownsTechnique(up,0,"wok_hei"),"no Wok Hei before level 10");
  up.awardXp(1,50,false);
  require(up.levels[0].level==10 && up.levels[0].xp==40,"50 XP carries level 9 (890/900) to level 10 with 40 left over");
  require(ownsIngredient(up,0,"thin_alkaline_noodles"),"level 10 grants Thin Alkaline Noodles through awardXp");
  require(ownsTechnique(up,0,"wok_hei"),"level 10 learns Wok Hei through awardXp");
 }
 // --- Per-boss repeat: a first win against a new boss pays full XP ---
 {
  Session s;
  s.recordRegionalVictory(BossId::KettleWarden,1);
  require(s.levels[0].level==2 && s.levels[0].xp==0 && s.levels[0].bossWins==1 && s.levels[0].repeatWins==0,"the first Kettle Warden win grants 100 XP and levels to 2");
  require(record(s,BossId::KettleWarden).defeated && record(s,BossId::KettleWarden).victoryCount==1 && sealCount(s.bossProgress)==1,"the Kettle Warden record holds the defeat and the first seal");
  // The core fix: the Census Hen is a NEW boss, so its first win pays
  // the full 100 even though the player already beat the Warden.
  s.recordRegionalVictory(BossId::CensusHen,1);
  require(s.levels[0].level==2 && s.levels[0].xp==100 && s.levels[0].bossWins==2,"a first win against a new boss grants the full 100 XP (not the old halved 50)");
  require(sealCount(s.bossProgress)==2,"the second regional win is the second seal");
  s.recordRegionalVictory(BossId::KettleWarden,1);
  require(s.levels[0].level==2 && s.levels[0].xp==150 && s.levels[0].bossWins==2 && s.levels[0].repeatWins==1,"a repeat win against the same boss grants half XP (50)");
  require(record(s,BossId::KettleWarden).victoryCount==2 && sealCount(s.bossProgress)==2,"a repeat win does not add a seal");
  // Presence: a repeat fight pays half to every present player, and
  // nothing to an absent one.
  Session four;
  four.recordRegionalVictory(BossId::Glassbeak,15);
  require(four.levels[0].level==2 && four.levels[1].level==2 && four.levels[2].level==2 && four.levels[3].level==2,"a four-player first win levels every present player");
  four.recordRegionalVictory(BossId::Glassbeak,5);
  require(four.levels[0].xp==50 && four.levels[1].xp==0 && four.levels[2].xp==50 && four.levels[3].xp==0,"a repeat win pays half XP to the present players and nothing to the absent ones");
  require(four.levels[0].repeatWins==1 && four.levels[2].repeatWins==1 && four.levels[1].repeatWins==0,"only the present players bank the repeat win");
 }
 // --- Susano victory XP ---
 {
  Session s;
  s.recordSusanoVictory(1);
  require(s.levels[0].level==2 && s.levels[0].xp==0 && s.levels[0].bossWins==1,"a Susano victory grants 100 XP and levels to 2");
  require(record(s,BossId::SusanoChicken).victoryCount==1 && s.bossProgress.susanoDefeated,"the Susano record holds the victory");
 }
 // --- Opening / hungry-rematch victories: repeat rule + gate preserved ---
 {
  Session s; s.opening=MarketOpening::afterOrder();
  winOpening(s,1);
  require(s.levels[0].level==2 && s.levels[0].xp==0 && s.levels[0].bossWins==1,"the first opening win grants 100 XP and levels to 2");
  require(record(s,BossId::GoldenChicken).encountered && record(s,BossId::GoldenChicken).victoryCount==1,"the opening win counts toward the Golden Chicken win count");
  require(!record(s,BossId::GoldenChicken).defeated && !record(s,BossId::GoldenChicken).restaurantLiberated,"the opening win does NOT mark the Golden Chicken defeated or liberate the Market (the final rematch owns those)");
  winOpening(s,1);
  require(s.levels[0].level==2 && s.levels[0].xp==50 && s.levels[0].repeatWins==1,"the rematch is a repeat of the same boss: half XP (50)");
  require(record(s,BossId::GoldenChicken).victoryCount==2 && !record(s,BossId::GoldenChicken).defeated,"the second opening win still leaves the Golden Chicken undefeated for the rematch gate");
  s.step(idle(),1);
  require(s.levels[0].xp==50 && s.levels[0].bossWins==1 && s.levels[0].repeatWins==1,"XP is awarded exactly once per victory");
 }
 // --- Technocopia quest XP now grants level-up rewards ---
 {
  Session s;
  s.levels[0].level=9; s.levels[0].xp=xpForLevel(9)-10;
  s.technocopia.overfittedStage=3;
  s.grantTechnocopiaRewards(1);
  require(s.levels[0].level==10 && s.levels[0].xp==40,"the Overfitted Broth 50 XP carries level 9 to level 10");
  require(ownsIngredient(s,0,"thin_alkaline_noodles") && ownsTechnique(s,0,"wok_hei"),"the quest XP level-up grants the level-10 rewards");
  require(!s.technocopia.overfittedXpDue(),"the Overfitted Broth XP is not due twice");
  const int xpAfter=s.levels[0].xp;
  s.grantTechnocopiaRewards(1);
  require(s.levels[0].xp==xpAfter,"a second grant call adds no XP");
  Session r;
  r.technocopia.ramenExeStage=3;
  r.grantTechnocopiaRewards(1);
  require(r.levels[0].xp==50 && !r.technocopia.ramenExeXpDue(),"the Ramen.exe 50 XP lands once through the central grant");
 }
 // --- Post-boss XP and level-up feedback (Boss 2026-12-08). ---
 {
  Session s;
  s.recordRegionalVictory(BossId::KettleWarden,1);
  const auto& t=s.lastVictoryXpText;
  require(t.find("+100 XP")!=std::string::npos,"the victory text expresses the XP gained");
  require(t.find("P1 (June) reached level 2")!=std::string::npos,"the victory text names the level-up");
  require(t.find("+1 attribute point")!=std::string::npos,"the victory text names the attribute point utility");
  require(t.find("Reinforced Street Bowl")!=std::string::npos,"the victory text names the bowl unlock");
  require(t.find("Tare Reduction")!=std::string::npos,"the victory text names newly learned techniques");
  require(s.ambientText.find("+100 XP")!=std::string::npos,"the XP text reaches the ambient banner");
  s.recordRegionalVictory(BossId::KettleWarden,1);
  require(s.lastVictoryXpText.find("+50 XP")!=std::string::npos,"a repeat win expresses the halved XP");
  require(s.lastVictoryXpText.find("repeat")!=std::string::npos,"a repeat win says why the XP is halved");
  require(s.lastVictoryXpText.find("reached level")==std::string::npos,"no level-up line when nobody levels");
  require(s.lastVictoryXpText.find("50/200 XP to level 3")!=std::string::npos,"the victory text shows progress to the next level");
 }
 {
  Session s;
  s.levels[0].level=9; s.levels[0].xp=xpForLevel(9)-10;
  s.recordRegionalVictory(BossId::KettleWarden,1);
  require(s.lastVictoryXpText.find("reached level 10")!=std::string::npos,"the level-10 crossing is named");
  require(s.lastVictoryXpText.find("Thin Alkaline Noodles")!=std::string::npos,"the level-10 ingredient unlock is named");
  require(s.lastVictoryXpText.find("Wok Hei")!=std::string::npos,"the level-10 technique unlock is named");
 }
 {
  Session s;
  s.recordSusanoVictory(1);
  require(s.ambientText.find("THE FIFTH BOWL")!=std::string::npos,"the Susano banner keeps THE FIFTH BOWL");
  require(s.ambientText.find("+100 XP")!=std::string::npos,"the Susano banner also expresses the XP");
  require(s.ambientTextTicks==240,"the Susano banner keeps its 240 ticks");
 }
 std::cout<<"xp_awards: "<<checks<<" checks passed\n";
 return 0;
}

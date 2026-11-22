// R7.10a torn-commit restore-mixing test (Batch H, fork H-D9-6).
//
// The question: can a save end up with a NEW RTQUEST (a story quest
// complete, choice recorded) beside OLD RTLOADOUTS (the choice's loadout
// grant missing), and does the Session self-heal it on restore?
//
// The grant lives in grantStoryLoadoutRewards (session.h), called only
// from the choice frame (storyChoiceFight) and the index-7 success path.
// Only index 7 has a re-derivation (derivePressureChallengePending,
// the H4 pattern, re-armed at quest restore). Indices 8, 9, 11, 15, 17,
// 23 and the legendary bowl had no restore-time or visit-time
// re-derivation in H (POSITIVE, 23 checks).
//
// Production reachability (lifecycle reasoning, not just the host
// test): GameActivity restores each record separately, and a rejected
// RTLOADOUT falls back to defaults ("Loadouts record rejected; using
// defaults", GameActivity.java) while the newer RTQUEST stands. That is
// a concrete torn-bundle path that needs no crash timing: one rejected
// record is enough. onSaveInstanceState likewise puts the records into
// the Bundle one by one, so a kill mid-write can tear the pair the
// other way.
//
// D9-6 (teach batch, Boss ruled 2026-11-22): deriveStoryLoadoutRewards
// (the H4 pattern, quest 7 excluded) now re-derives the grants at
// quest restore and at each counter visit. These pins record the NEW
// behavior: quest 8 / 9 / 11 / 15 / 17 / 23 / legendary grants are
// present after a mixed restore; quest 7 still re-arms its challenge
// instead of granting outright.
#include "gameplay/session.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"h_torn_commit assertion failed: "<<what<<'\n'; std::exit(1); } }
using namespace ramen;
bool ownsBowl(const Session& s,int p,const char* id) { const int i=bowlIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedBowls&(1u<<static_cast<unsigned>(i)))!=0; }
bool ownsIngredient(const Session& s,int p,const char* id) { const int i=ingredientIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedIngredients&(1u<<static_cast<unsigned>(i)))!=0; }
bool ownsTechnique(const Session& s,int p,const char* id) { const int i=techniqueIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedTechniques&(1u<<static_cast<unsigned>(i)))!=0; }
// Restore a (possibly torn) quests+loadouts pair in production order:
// loadouts first, then quests with the native restoreQuests hook
// (derivePressureChallengePending + deriveStoryLoadoutRewards +
// syncHandBuiltQuestMirrors).
void restorePair(Session& s,const std::string& loadoutsText,const std::string& questsText) {
 s.beginLoadoutRestore();
 require(s.restoreLoadouts(loadoutsText),"torn-commit: the loadouts record restores");
 s.beginQuestRestore();
 require(loadQuests(questsText,s.quests),"torn-commit: the quests record restores");
 s.derivePressureChallengePending();
 s.deriveStoryLoadoutRewards();
 s.syncHandBuiltQuestMirrors();
}
}
int main() {
 // Donor A: quest 8 complete (choice 1, ending Happy) with its grant.
 std::string newQuests8,newLoadouts8,oldLoadouts;
 {
  Session donor;
  donor.quests.stages[8]=3; donor.quests.endings[8]=1; donor.quests.choices[8]=1;
  donor.grantStoryLoadoutRewards(8);
  require(ownsBowl(donor,0,"artisan") && ownsIngredient(donor,0,"black_garlic_mayu"),"donor: quest 8 grants land before the save");
  newQuests8=saveQuests(donor.quests);
  newLoadouts8=donor.saveLoadoutsText();
 }
 {
  Session fresh;
  oldLoadouts=fresh.saveLoadoutsText();
  require(!ownsBowl(fresh,0,"artisan") && !ownsIngredient(fresh,0,"black_garlic_mayu"),"donor: a fresh save owns no quest 8 grant");
 }
 // Untorn control: new loadouts + new quests round-trip the grant.
 {
  Session s;
  restorePair(s,newLoadouts8,newQuests8);
  require(ownsBowl(s,0,"artisan") && ownsIngredient(s,0,"black_garlic_mayu"),"control: an untorn restore keeps the quest 8 grant");
  require(s.quests.stages[8]==3 && s.quests.choices[8]==1,"control: the untorn restore keeps the quest 8 completion");
  require(s.saveLoadoutsText()==newLoadouts8,"control: an untorn restore leaves the loadouts byte-identical (no grants added or removed, no equipped-slot change)");
 }
 // R7.10a, quest 8: NEW RTQUEST beside OLD RTLOADOUTS. D9-6 derives
 // the grant on restore, so the torn state heals.
 {
  Session s;
  restorePair(s,oldLoadouts,newQuests8);
  require(s.quests.stages[8]==3 && s.quests.choices[8]==1,"torn q8: the new quest record lands");
  require(ownsBowl(s,0,"artisan"),"torn q8: the Artisan Bowl grant is RE-DERIVED after the mixed restore (D9-6)");
  require(ownsIngredient(s,0,"black_garlic_mayu"),"torn q8: the Black Garlic Mayu grant is RE-DERIVED after the mixed restore (D9-6)");
  require(!s.pressureChallengePending,"torn q8: no challenge re-arms for a non-7 quest");
  // The derivation grants to ALL loadouts, not just player 0.
  require(ownsBowl(s,3,"artisan") && ownsIngredient(s,3,"black_garlic_mayu"),"torn q8: the re-derived grant lands on every loadout");
  // Already-owned: a second derivation changes nothing.
  const auto once=s.saveLoadoutsText();
  s.deriveStoryLoadoutRewards();
  require(s.saveLoadoutsText()==once,"torn q8: a second derivation is a no-op");
 }
 // Control, quest 7 (H4): the same mixed restore re-arms the Perfect
 // Pressure challenge, so the player can still earn the rewards.
 {
  Session donor;
  donor.quests.stages[7]=3; donor.quests.endings[7]=1; donor.quests.choices[7]=1;
  const std::string newQuests7=saveQuests(donor.quests);
  Session s;
  restorePair(s,oldLoadouts,newQuests7);
  require(s.quests.stages[7]==3 && s.quests.choices[7]==1,"torn q7: the new quest record lands");
  require(s.pressureChallengePending,"torn q7 (H4 control): the challenge re-arms on the mixed restore");
  require(!ownsTechnique(s,0,"pressure_extraction") && !ownsBowl(s,0,"forged_iron"),"torn q7: the challenge rewards are not granted outright, only re-armed");
 }
 // R7.10a, quest 23 + legendary: the same torn shape now re-derives
 // the Imperial Bowl and the Legendary Worcester Bowl (D9-6).
 {
  Session donor;
  for(int quest:kStoryQuestOrder) { donor.quests.stages[static_cast<std::size_t>(quest)]=3; donor.quests.endings[static_cast<std::size_t>(quest)]=1; }
  donor.quests.choices[23]=1;
  donor.grantStoryLoadoutRewards(23);
  require(ownsBowl(donor,0,"imperial") && ownsBowl(donor,0,"legendary_worcester"),"donor: quest 23 + full line grant the Imperial and Legendary bowls");
  const std::string newQuests23=saveQuests(donor.quests);
  Session s;
  restorePair(s,oldLoadouts,newQuests23);
  require(s.quests.stages[23]==3,"torn q23: the new quest record lands");
  require(ownsBowl(s,0,"imperial"),"torn q23: the Imperial Bowl grant is RE-DERIVED after the mixed restore (D9-6)");
  require(ownsBowl(s,0,"legendary_worcester"),"torn q23: the Legendary Worcester Bowl grant is RE-DERIVED after the mixed restore (D9-6)");
 }
 // D9-6, quests 9 / 11 / 15 / 17: each torn completion re-derives its
 // ingredient grant (Kombu / Chili Oil / Chashu / Miso Tare).
 {
  struct Case { int quest; const char* ingredient; };
  const Case cases[4]={{9,"kombu"},{11,"chili_oil"},{15,"chashu"},{17,"miso_tare"}};
  for(const auto& c:cases) {
   Session donor;
   donor.quests.stages[static_cast<std::size_t>(c.quest)]=3; donor.quests.endings[static_cast<std::size_t>(c.quest)]=1; donor.quests.choices[static_cast<std::size_t>(c.quest)]=1;
   donor.grantStoryLoadoutRewards(c.quest);
   require(ownsIngredient(donor,0,c.ingredient),"donor: the quest grant lands before the save");
   const std::string newQuests=saveQuests(donor.quests);
   Session s;
   restorePair(s,oldLoadouts,newQuests);
   require(s.quests.stages[static_cast<std::size_t>(c.quest)]==3,"torn: the new quest record lands");
   require(ownsIngredient(s,0,c.ingredient),"torn: the ingredient grant is RE-DERIVED after the mixed restore (D9-6)");
  }
 }
 // D9-6, RTQUEST rejected: the derivation does not run (the native
 // restoreQuests gate is if(ok)), so the loadouts stay as restored.
 {
  Session s;
  s.beginLoadoutRestore();
  require(s.restoreLoadouts(oldLoadouts),"rejected: the old loadouts restore");
  s.beginQuestRestore();
  require(!loadQuests("not a quests record",s.quests),"rejected: a bad RTQUEST fails to load");
  // Production skips the derivation when ok==false; nothing is called here.
  require(!ownsBowl(s,0,"artisan") && !ownsIngredient(s,0,"black_garlic_mayu"),"rejected: no derivation runs, loadouts unchanged");
 }
 std::cout<<"h_torn_commit checks="<<checks<<" PASS\n";
 return 0;
}

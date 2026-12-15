#pragma once
#include <array>
#include <string>
#include "restaurant.h" // mealHash
namespace ramen {
// Phase A quest infrastructure (Living Worcester). Data-driven registry first;
// mechanics arrive with their quests. The 24 quests are data here; only Solo
// Bowl has a state machine so far (gameplay/hospital.h). The existing Narrative
// (Right Ramen), WinterRomance (Two Bowls in Winter) and FortuneEncounter
// (Soft Soul) are NOT replaced: their stages live in their own records and
// this log only mirrors their quest stage, never drives them.
// Categories are bit flags; a quest may carry several.
inline constexpr unsigned kQuestHappy=1u,kQuestSad=2u,kQuestAmbiguous=4u,kQuestCrazy=8u,kQuestRomantic=16u;
enum class QuestLength { Micro, Short, Medium, Long };
// R1 M5 step 5 deleted QuestDef.hint (Day 3 G3's display-only where
// line): the journal stopped reading it in M3 and no production code
// read it. QuestDef is a static constexpr registry; it is never
// serialized (saveQuests writes only the QuestLog's
// stages/endings/achievements/choices/marks/chosenAt), so removing
// the field changes no save record and no save version.
struct QuestDef { const char* id; const char* title; unsigned categories; QuestLength length; const char* soyReward; const char* achievement; };
inline constexpr int kQuestCount=24;
// FROZEN TEST ORACLE, not a home: kQuestRegistry is retained solely
// so cross-check tests can verify the quest record table
// (kQuestRecords) against independent data. It is not to be read by
// production code outside its validator; the journal, derivation,
// guidance, and story engine read the records, never this registry.
// Retirement is a later-milestone decision. Do not extend it with
// new fields or new readers.
inline constexpr std::array<QuestDef,kQuestCount> kQuestRegistry{{
 {"solo_bowl","Solo Bowl",kQuestSad|kQuestAmbiguous,QuestLength::Long,"","Solo Bowl"},
 {"right_ramen","The Right Ramen",kQuestHappy|kQuestAmbiguous,QuestLength::Long,"",""},
 {"soft_soul","The Soft Soul",kQuestAmbiguous|kQuestHappy,QuestLength::Medium,"","Quiet Kindness"},
 {"two_bowls_winter","Two Bowls in Winter",kQuestRomantic|kQuestHappy,QuestLength::Long,"","Warmth for Two"},
 {"topology_rain","The Topology of Rain",kQuestCrazy|kQuestAmbiguous,QuestLength::Medium,"","Base Rate"},
 {"last_noodle","The Last Noodle",kQuestSad|kQuestAmbiguous,QuestLength::Long,"","The Last Noodle"},
 {"great_debate","The Great Ramen Debate",kQuestCrazy|kQuestHappy,QuestLength::Medium,"Clear Table Shoyu",""},
 {"perfect_pressure","The Perfect Pressure",kQuestCrazy|kQuestHappy,QuestLength::Medium,"Boiler Tare",""},
 {"stolen_broth","The Stolen Broth",kQuestAmbiguous|kQuestHappy,QuestLength::Medium,"Supplier's Shoyu",""},
 {"medicinal_bowl","The Medicinal Bowl",kQuestSad|kQuestHappy,QuestLength::Long,"Vinegar Tare",""},
 {"listening_bowl","The Listening Bowl",kQuestAmbiguous|kQuestHappy,QuestLength::Short,"",""},
 {"fourth_egg","Fourth Egg Syndrome",kQuestCrazy,QuestLength::Medium,"Four-Egg Tare",""},
 {"alleyway_chairman","The Alleyway Chairman",kQuestCrazy|kQuestHappy,QuestLength::Medium,"","Chairman of the Alley"},
 {"restaurant_213","The Restaurant at 2:13 AM",kQuestCrazy|kQuestAmbiguous,QuestLength::Medium,"After-Close Shoyu",""},
 {"unfinished_table","The Unfinished Table",kQuestSad|kQuestRomantic,QuestLength::Long,"",""},
 {"saved_restaurant","The Ramen That Saved the Restaurant",kQuestHappy|kQuestSad,QuestLength::Long,"The Regular's Shoyu",""},
 {"impossible_order","The Impossible Ramen Order",kQuestCrazy,QuestLength::Short,"","Technically Ramen"},
 {"noodles_storm","Noodles in the Storm",kQuestHappy,QuestLength::Medium,"Rider's Tare",""},
 {"broth_orchestra","The Broth Orchestra",kQuestCrazy|kQuestHappy,QuestLength::Medium,"Pot-Room Shoyu",""},
 {"fourth_chair","The Fourth Chair",kQuestRomantic|kQuestSad|kQuestAmbiguous,QuestLength::Long,"","The Fourth Chair"},
 {"recipe_gone","The Recipe of Someone Who Is Gone",kQuestSad|kQuestHappy,QuestLength::Medium,"",""},
 {"chicken_sitin","The Great Chicken Sit-In",kQuestCrazy,QuestLength::Medium,"Counter-Lip Shoyu",""},
 {"ramen_never_arrived","The Ramen That Never Arrived",kQuestAmbiguous|kQuestSad,QuestLength::Medium,"",""},
 {"last_bowl","The Last Bowl of Worcester",kQuestHappy|kQuestCrazy,QuestLength::Long,"The Old Chef's Shoyu",""},
}};
// The 11 quest soy sauces are data only until their quests arrive. They must
// stay mechanically distinct from the 7 shop sauces (soy.h): Antivenom is
// poison resistance by equipment rules, not Garlic's halved tick rate;
// Static/Hearth are bounded resistances, not Tamari/Dark duplicates.
inline constexpr std::array<const char*,11> kQuestSoyNames{{
 "Clear Table Shoyu","Boiler Tare","Supplier's Shoyu","Vinegar Tare","Four-Egg Tare",
 "After-Close Shoyu","The Regular's Shoyu","Rider's Tare","Pot-Room Shoyu","Counter-Lip Shoyu","The Old Chef's Shoyu"
}};
inline constexpr int kAchievementCount=9;
// The ninth achievement is the secret ending: defeating the Susano
// Chicken, the chicken that was not supposed to lose. It is not a quest
// reward (no QuestDef or story option names it); Session::recordSusanoVictory
// unlocks it, and the narrative validation suite counts that victory as
// its grant source. It is appended so the eight existing ids never move.
inline constexpr int kAchievementFifthBowl=8;
inline constexpr std::array<const char*,kAchievementCount> kAchievementNames{{
 "Solo Bowl","Warmth for Two","Base Rate","The Last Noodle","Chairman of the Alley","Technically Ramen","Quiet Kindness","The Fourth Chair","The Fifth Bowl"
}};
// Ending codes: 0 none, 1 Happy, 2 Sad, 3 Ambiguous, 4 Crazy, 5 Romantic.
enum class QuestStage : std::uint8_t { Undiscovered=0, Discovered=1, Active=2, Completed=3 };
struct QuestLog {
 std::array<std::uint8_t,kQuestCount> stages{};
 std::array<std::uint8_t,kQuestCount> endings{};
 unsigned achievements{};
 // Data-driven story quests (story_quests.h) keep their per-quest state
 // here, so one RTQUEST record persists every quest. choices[q] is the
 // branch option picked (0 = none, 1..5). marks[q] is a quest-specific
 // counter (e.g. the Topology of Rain's correct predictions). chosenAt[q]
 // is the story clock value when the branch choice was made; the result
 // text shows on the next visit after it.
 std::array<std::uint8_t,kQuestCount> choices{};
 std::array<std::uint8_t,kQuestCount> marks{};
 std::array<std::uint8_t,kQuestCount> chosenAt{};
 bool hasAchievement(int id) const { return id>=0 && id<kAchievementCount && (achievements&(1u<<static_cast<unsigned>(id)))!=0; }
 bool unlockAchievement(int id) { // idempotent: true only on the first unlock
  if(id<0 || id>=kAchievementCount || hasAchievement(id)) return false;
  achievements|=1u<<static_cast<unsigned>(id); return true;
 }
 bool discover(int quest) { // forward-only stage moves; false on invalid input or regression
  if(quest<0 || quest>=kQuestCount || stages[static_cast<std::size_t>(quest)]!=0) return false;
  stages[static_cast<std::size_t>(quest)]=1; return true;
 }
 bool activate(int quest) {
  if(quest<0 || quest>=kQuestCount || stages[static_cast<std::size_t>(quest)]!=1) return false;
  stages[static_cast<std::size_t>(quest)]=2; return true;
 }
 bool complete(int quest,int ending) { // a completed quest records which ending was witnessed
  if(quest<0 || quest>=kQuestCount || ending<1 || ending>5) return false;
  const auto i=static_cast<std::size_t>(quest);
  if(stages[i]!=2) return false;
  stages[i]=3; endings[i]=static_cast<std::uint8_t>(ending); return true;
 }
};
inline bool validQuestDefs() {
 for(int i=0;i<kQuestCount;i++) {
  const auto& q=kQuestRegistry[static_cast<std::size_t>(i)];
  if(!q.id || !*q.id || !q.title || !*q.title || q.categories==0 || q.categories>31u) return false;
  for(int j=i+1;j<kQuestCount;j++) if(std::string(q.id)==kQuestRegistry[static_cast<std::size_t>(j)].id) return false;
  if(q.achievement && *q.achievement) {
   bool known=false; for(const auto* a:kAchievementNames) if(std::string(q.achievement)==a) known=true;
   if(!known) return false;
  }
  if(q.soyReward && *q.soyReward) {
   bool known=false; for(const auto* s:kQuestSoyNames) if(std::string(q.soyReward)==s) known=true;
   if(!known) return false;
  }
 }
 return true;
}
inline bool validQuestLog(const QuestLog& q) {
 if(!validQuestDefs() || q.achievements>=512u) return false; // nine achievements: bits 0..8
 for(int i=0;i<kQuestCount;i++) {
  const auto s=q.stages[static_cast<std::size_t>(i)],e=q.endings[static_cast<std::size_t>(i)];
  if(s>3 || e>5) return false;
  if(s==3 && e==0) return false; // a completed quest records its ending
  if(s<3 && e!=0) return false;
  if(s==0 && e!=0) return false;
  if(q.choices[static_cast<std::size_t>(i)]>5) return false;
  // A branch choice exists only once a quest is active: a choice
  // recorded before activation is unreachable legitimately, and it
  // wedges the quest forever (storySync activates it, but the
  // branch never opens because a choice is already recorded, so it
  // can never complete). Marks/chosenAt stay representable at any
  // stage (the story roundtrip fixture carries chain marks on
  // undiscovered quests); only the choice wedges.
  if(s<2 && q.choices[static_cast<std::size_t>(i)]!=0) return false;
 }
 return true;
}
inline std::string saveQuests(const QuestLog& q) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(int i=0;i<kQuestCount;i++) s<<static_cast<int>(q.stages[static_cast<std::size_t>(i)])<<' ';
 for(int i=0;i<kQuestCount;i++) s<<static_cast<int>(q.endings[static_cast<std::size_t>(i)])<<' ';
 s<<q.achievements<<' ';
 for(int i=0;i<kQuestCount;i++) s<<static_cast<int>(q.choices[static_cast<std::size_t>(i)])<<' ';
 for(int i=0;i<kQuestCount;i++) s<<static_cast<int>(q.marks[static_cast<std::size_t>(i)])<<' ';
 for(int i=0;i<kQuestCount;i++) s<<static_cast<int>(q.chosenAt[static_cast<std::size_t>(i)])<<' ';
 const auto payload=s.str(); return "RTQUEST 2 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadQuests(const std::string& text,QuestLog& destination) {
 if(text.size()>2048) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTQUEST" || version<1 || version>2) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic()); QuestLog q;
 // Range-check before narrowing: casting first let 259/257/261 wrap
 // to a valid-looking 3/1/5, so a crafted record with a recomputed
 // hash loaded as a completed quest with a branch choice.
 auto readByte=[&](int hi,std::uint8_t& out) { int v{}; if(!(s>>v) || v<0 || v>hi) return false; out=static_cast<std::uint8_t>(v); return true; };
 for(int i=0;i<kQuestCount;i++) if(!readByte(3,q.stages[static_cast<std::size_t>(i)])) return false;
 for(int i=0;i<kQuestCount;i++) if(!readByte(5,q.endings[static_cast<std::size_t>(i)])) return false;
 { long long ach{}; if(!(s>>ach) || ach<0 || ach>=512) return false; q.achievements=static_cast<unsigned>(ach); }
 if(version==2) {
  for(int i=0;i<kQuestCount;i++) if(!readByte(5,q.choices[static_cast<std::size_t>(i)])) return false;
  for(int i=0;i<kQuestCount;i++) if(!readByte(255,q.marks[static_cast<std::size_t>(i)])) return false;
  for(int i=0;i<kQuestCount;i++) if(!readByte(255,q.chosenAt[static_cast<std::size_t>(i)])) return false;
 }
 s>>std::ws; if(!s.eof() || !validQuestLog(q)) return false;
 destination=q; return true;
}
}

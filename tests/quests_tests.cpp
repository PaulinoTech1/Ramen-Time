#include "gameplay/session.h"
#include <iostream>
#include <cstdlib>
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"quests assertion failed: "<<why<<'\n'; std::exit(1); } }
ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
void leaveCounter(ramen::Session& s) { s.meal.counterOpen=false; }
}
int main() {
 using namespace ramen;
 // Registry: 24 authored quests, unique ids, real categories, rewards that
 // exist in the soy/achievement catalogs.
 require(kQuestCount==24 && validQuestDefs(),"24-quest registry is valid");
 require(std::string(kQuestRegistry[0].id)=="solo_bowl" && std::string(kQuestRegistry[23].id)=="last_bowl","registry runs Solo Bowl to Last Bowl of Worcester");
 require(kQuestRegistry[6].soyReward==std::string("Clear Table Shoyu") && kQuestRegistry[23].soyReward==std::string("The Old Chef's Shoyu"),"debate and final competition carry their proposed sauces");
 // Quest log: forward-only stages, endings recorded on completion, no
 // regressions, no invalid endings.
 QuestLog q;
 require(!q.discover(-1) && !q.discover(24) && !q.activate(0) && !q.complete(0,3),"stage moves reject invalid input and wrong order");
 require(q.discover(0) && !q.discover(0),"discover is once and forward-only");
 require(q.activate(0) && !q.activate(0),"activate follows discover");
 require(!q.complete(0,0) && !q.complete(0,6),"completion requires a real ending code");
 require(q.complete(0,3) && q.stages[0]==3 && q.endings[0]==3,"completion records the witnessed ending");
 require(!q.discover(0) && !q.activate(0) && !q.complete(0,1),"a completed quest never regresses");
 // Achievements: idempotent, exactly nine, no bit beyond the set.
 require(!q.hasAchievement(0) && q.unlockAchievement(0) && q.hasAchievement(0),"achievement unlocks once");
 require(!q.unlockAchievement(0),"re-unlocking the same achievement is a no-op");
 require(!q.unlockAchievement(-1) && !q.unlockAchievement(9),"achievement ids are bounded");
 require(kAchievementCount==9 && std::string(kAchievementNames[0])=="Solo Bowl" && std::string(kAchievementNames[8])=="The Fifth Bowl","nine named achievements, Solo Bowl first, The Fifth Bowl last");
 // Quest log persistence: roundtrip, and corruption rejected transactionally.
 const auto saved=saveQuests(q); QuestLog restored;
 require(loadQuests(saved,restored) && saveQuests(restored)==saved && restored.hasAchievement(0) && restored.stages[0]==3,"quest log restores exactly");
 for(std::size_t i=0;i<saved.size();i++) { auto bad=saved; bad[i]=bad[i]=='8'?'7':'8'; QuestLog keep; require(!loadQuests(bad,keep) && saveQuests(keep)==saveQuests(QuestLog{}),"corrupt quest record rejected without mutation"); }
 require(!loadQuests("",restored) && !loadQuests("RTQUEST 3 0\n0",restored),"empty and wrong-version quest records rejected");
 // Solo Bowl (Quest 01): the two-bowl routine, then "Just one today."
 HospitalVisitor h;
 require(h.stage==HospitalStage::Unseen && h.observations==0,"visitor starts unseen");
 require(!h.observeCounterVisit() && h.observations==1,"first visit: two bowls to go");
 require(!h.observeCounterVisit() && h.observations==2,"second visit: two bowls to go");
 require(!h.observeCounterVisit() && h.stage==HospitalStage::Routine && h.observations==3,"third visit: the routine is known");
 require(hospitalText(h).find("like always")!=std::string::npos,"the routine is named as a routine");
 require(h.observeCounterVisit() && h.stage==HospitalStage::Changed && h.visitsSinceChange==0,"fourth visit: the order changes, exactly once");
 require(hospitalText(h).find("SOLO BOWL")!=std::string::npos && hospitalText(h).find("Just one today")!=std::string::npos,"the change shows the restrained SOLO BOWL banner");
 require(!h.observeCounterVisit() && h.visitsSinceChange==1,"fifth visit: one bowl, no repeated banner");
 require(hospitalText(h).find("SOLO BOWL")==std::string::npos && hospitalText(h).find("one bowl")!=std::string::npos,"the banner shows once only");
 require(!h.observeCounterVisit() && h.stage==HospitalStage::Epilogue,"sixth visit: the epilogue begins");
 require(hospitalText(h).find("sits alone")!=std::string::npos,"the epilogue is quiet, and his life continues");
 require(!h.observeCounterVisit() && h.stage==HospitalStage::Epilogue,"the epilogue is stable; the story does not restart");
 const auto soloSaved=saveHospital(h); HospitalVisitor soloRestored;
 require(loadHospital(soloSaved,soloRestored) && saveHospital(soloRestored)==soloSaved && soloRestored.stage==HospitalStage::Epilogue,"hospital visitor restores exactly");
 for(std::size_t i=0;i<soloSaved.size();i++) { auto bad=soloSaved; bad[i]=bad[i]=='8'?'7':'8'; HospitalVisitor keep; require(!loadHospital(bad,keep) && saveHospital(keep)==saveHospital(HospitalVisitor{}),"corrupt hospital record rejected without mutation"); }
 require(!loadHospital("",soloRestored) && !loadHospital("RTSOLO 2 0\n0",soloRestored),"empty and wrong-version hospital records rejected");
 { HospitalVisitor bad; bad.observations=3; bad.stage=HospitalStage::Unseen; require(!validHospital(bad),"three observations cannot be unseen");
  bad=HospitalVisitor{}; bad.observations=2; bad.stage=HospitalStage::Routine; require(!validHospital(bad),"a routine needs three observations"); }
 // Session integration: opening the counter does not play his scene.
 // Watching the beats does, and the achievement still unlocks once.
 Session s=ready();
 const auto progressBefore=saveProgress(s.progress);
 require(s.openCounter() && s.hospital.observations==0,"opening the counter does not play his scene");
 require(!s.watchSoloBowl() && s.hospital.observations==1,"first beat: two bowls to go");
 require(!s.watchSoloBowl() && s.hospital.observations==2,"second beat: two bowls to go");
 require(!s.watchSoloBowl() && s.hospital.stage==HospitalStage::Routine && s.quests.stages[0]==2,"third beat: the routine, quest active");
 require(s.watchSoloBowl() && s.hospital.stage==HospitalStage::Changed,"fourth beat: the order changes");
 require(s.quests.hasAchievement(0) && s.quests.stages[0]==3 && s.quests.endings[0]==3,"SOLO BOWL achievement unlocks, quest completes with the ambiguous ending");
 require(!s.quests.unlockAchievement(0),"the achievement cannot unlock twice");
 require(saveProgress(s.progress)==progressBefore,"witnessing grief grants no soy, no tickets, no combat power");
 require(!s.watchSoloBowl() && s.hospital.visitsSinceChange==1,"fifth beat: one bowl");
 require(!s.watchSoloBowl() && s.hospital.stage==HospitalStage::Epilogue,"sixth beat: the epilogue");
 const auto qSaved=saveQuests(s.quests),hSaved=saveHospital(s.hospital);
 QuestLog q2; HospitalVisitor h2;
 require(loadQuests(qSaved,q2) && loadHospital(hSaved,h2) && q2.hasAchievement(0) && h2.stage==HospitalStage::Epilogue,"session quest and hospital records persist across saves");
 std::cout<<"quests checks="<<checks<<" PASS\n";
 return 0;
}

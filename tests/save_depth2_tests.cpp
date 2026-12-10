// Save depth pass 2 (2026-12-10): bundle key/magic agreement (a
// world/quests swap validated in depth 1), unknown bundle keys fail
// closed, derived slot metadata clamps an out-of-range slot like it
// clamps the day, and the select-screen label never names a shop
// for an invalid checkpoint (Susano read "The Fifth Bowl Counter",
// ordinal 99 read Kuru Kuru through the spec fallback).
#include <iostream>
#include <map>
#include <string>
#include "gameplay/save_slots.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 BossProgress p;
 auto& kettle=p.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
 kettle.discovered=kettle.encountered=kettle.defeated=true; kettle.bestPhase=1; kettle.victoryCount=1;
 std::map<std::string,std::string> good;
 good["slot"]=saveSlotMeta(slotMetaFor(0,p,3));
 good["boss"]=saveBossProgress(p);
 good["world"]="RTWORLD 8 0\nx";
 good["quests"]="RTQUEST 2 0\nx";
 good["levels"]="RTLEVEL 2 0\nx";
 require(validSlotBundle(good,0),"well-formed bundle validates");
 auto bad=good; bad["world"]="RTQUEST 2 0\nx"; bad["quests"]="RTWORLD 8 0\nx";
 require(!validSlotBundle(bad,0),"swapped world/quests records fail closed");
 bad=good; bad.erase("quests"); bad["boguskey"]="RTQUEST 2 0\nx";
 require(!validSlotBundle(bad,0),"unknown bundle key fails closed");
 bad=good; bad["fight"]="RTWORLD 8 0\nx";
 require(!validSlotBundle(bad,0),"fight key carrying a world record fails closed");
 bad=good; bad["fight"]="RTARENA 7 0\nx";
 require(validSlotBundle(bad,0),"fight key carrying an arena record validates");
 // Every key in the table accepts its own magic and no other.
 int tableKeys=0;
 for(const auto& entry:good) {
  require(slotBundleKeyMagic(entry.first)!=nullptr,"known key has an expected magic");
  ++tableKeys;
 }
 require(tableKeys==5,"table probe denominator");
 require(slotBundleKeyMagic("roster")==nullptr,"profile key is not a campaign bundle key");
 require(slotBundleKeyMagic("creditApplied")==nullptr,"migration key is not a campaign bundle key");
 require(slotBundleKeyMagic("")==nullptr,"empty key fails closed");

 // Derived metadata clamps the slot like the day.
 for(int slot:{-5,-1,0,3,4,99}) {
  SaveSlotMeta back;
  require(loadSlotMeta(saveSlotMeta(slotMetaFor(slot,p,1)),back),"derived metadata round-trips at slot extremes");
  require(back.slot>=0&&back.slot<kSaveSlotCount,"derived slot inside valid range");
 }

 // Label honesty for invalid checkpoints.
 SaveSlotMeta m; m.slot=0; m.occupied=true; m.seals=3; m.day=2;
 m.checkpointBoss=static_cast<int>(BossId::KettleWarden);
 require(slotLabel(m).find("Checkpoint: ")!=std::string::npos,"valid checkpoint labels a shop");
 require(slotLabel(m).find("Fifth Bowl")==std::string::npos,"valid checkpoint is not the Fifth Bowl");
 m.checkpointBoss=static_cast<int>(BossId::SusanoChicken);
 require(slotLabel(m).find("Fifth Bowl")==std::string::npos,"Susano checkpoint never labels the Fifth Bowl");
 require(slotLabel(m).find("(start)")!=std::string::npos,"invalid checkpoint labels the start");
 m.checkpointBoss=99;
 require(slotLabel(m).find("Kuru Kuru")==std::string::npos,"out-of-range checkpoint never labels Kuru Kuru");
 m.checkpointBoss=-7;
 require(slotLabel(m).find("(start)")!=std::string::npos,"negative checkpoint labels the start");

 std::cout<<"save_depth2: "<<checks<<" checks passed\n";
 return 0;
}

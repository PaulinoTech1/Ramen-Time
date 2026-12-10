// Save depth pass 3 (2026-12-10): checkpointShopValid bounds corrupt
// boss ids (ASan stack-buffer-overflow on base), slot metadata with
// seals but no checkpoint is invalid (SaveSlotPolicy parity), the
// slot label clamps corrupt slot/seals/day, bundle metadata day must
// agree with the bundle RTCLOCK (migration derives the day from the
// legacy clock instead of understating day 1), RTCLOCK load is
// canonical, and confirmMigration refuses a corrupt slotCount.
#include <iostream>
#include <map>
#include <string>
#include "gameplay/save_migration.h"
#include "gameplay/save_slots.h"
#include "gameplay/world_clock.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 BossProgress p;
 auto& kettle=p.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
 kettle.discovered=kettle.encountered=kettle.defeated=true; kettle.bestPhase=1; kettle.victoryCount=1;

 // 1. Corrupt boss ids never index the boss table.
 require(!checkpointShopValid(p,static_cast<BossId>(-1)),"negative boss id invalid");
 require(!checkpointShopValid(p,static_cast<BossId>(99)),"out-of-range boss id invalid");
 require(!checkpointShopValid(p,BossId::Count),"Count boss id invalid");
 require(checkpointShopValid(p,BossId::KettleWarden),"defeated shop valid");

 // 2. Seals without a checkpoint shop is corrupt metadata.
 {
  SaveSlotMeta m; m.slot=0; m.occupied=true; m.seals=3; m.checkpointBoss=-1; m.day=2;
  require(!validSaveSlotMeta(m),"seals without checkpoint invalid");
  SaveSlotMeta back; back.slot=9;
  require(!loadSlotMeta(saveSlotMeta(m),back),"seals-without-checkpoint record refused");
  require(back.slot==9,"refused load mutates nothing");
  m.checkpointBoss=static_cast<int>(BossId::KettleWarden);
  require(validSaveSlotMeta(m),"seals with checkpoint valid");
 }

 // 3. Label clamps corrupt fields.
 {
  SaveSlotMeta m; m.slot=99; m.occupied=true; m.seals=99; m.day=-5;
  const std::string label=slotLabel(m);
  require(label.find("Slot 100")==std::string::npos,"label never states Slot 100");
  require(label.find("99/14")==std::string::npos,"label never states Seals 99/14");
  require(label.find("Day -5")==std::string::npos,"label never states Day -5");
  require(label.find("Slot 4")!=std::string::npos,"label clamps slot");
  require(label.find("Seals 14/14")!=std::string::npos,"label clamps seals");
  require(label.find("Day 1")!=std::string::npos,"label clamps day");
 }

 // 4. Bundle day agrees with RTCLOCK; migration derives the day.
 {
  WorldClock clock; clock.day=42;
  std::map<std::string,std::string> bundle;
  bundle["slot"]=saveSlotMeta(slotMetaFor(0,p,42));
  bundle["boss"]=saveBossProgress(p);
  bundle["clock"]=saveWorldClock(clock);
  require(validSlotBundle(bundle,0),"bundle day agreeing with clock validates");
  bundle["slot"]=saveSlotMeta(slotMetaFor(0,p,1));
  require(!validSlotBundle(bundle,0),"bundle day disagreeing with clock fails closed");
  bundle["slot"]=saveSlotMeta(slotMetaFor(0,p,42));
  bundle["clock"]="RTCLOCK 1 0\n42 480 0";
  require(!validSlotBundle(bundle,0),"corrupt clock record fails closed");

  std::map<std::string,std::string> legacy;
  legacy["boss"]=saveBossProgress(p);
  legacy["clock"]=saveWorldClock(clock);
  std::map<std::string,std::string> migrated;
  require(migrateLegacyBundle(legacy,1,migrated),"legacy bundle migrates");
  SaveSlotMeta meta;
  require(loadSlotMeta(migrated["slot"],meta),"migrated metadata loads");
  require(meta.day==42,"migration derives day from legacy clock");
  require(migrated["clock"]==legacy["clock"],"legacy clock copied byte-identically");
  require(validSlotBundle(migrated,1),"migrated bundle validates");
  legacy["clock"]="RTCLOCK 1 0\n42 480 0";
  std::map<std::string,std::string> refused;
  refused["sentinel"]="keep";
  require(!migrateLegacyBundle(legacy,1,refused),"corrupt legacy clock refuses migration");
  require(refused.size()==1&&refused["sentinel"]=="keep","refused migration mutates nothing");
  legacy.erase("clock");
  require(migrateLegacyBundle(legacy,1,migrated),"clockless legacy bundle migrates");
  require(loadSlotMeta(migrated["slot"],meta)&&meta.day==1,"clockless migration defaults day 1");
 }

 // 5. RTCLOCK canonicality: plus-signed / leading-zero payloads with
 //    a matching hash are refused, destination untouched.
 {
  WorldClock clock; clock.day=7; clock.minuteOfDay=480;
  const std::string good=saveWorldClock(clock);
  WorldClock back;
  require(loadWorldClock(good,back)&&back.day==7,"canonical clock loads");
  for(const std::string payload:{"+7 480 0","07 480 0","7 480 0\n"}) {
   const std::string text="RTCLOCK 1 "+std::to_string(mealHash(payload))+"\n"+payload;
   WorldClock untouched; untouched.day=99;
   require(!loadWorldClock(text,untouched),"non-canonical clock refused");
   require(untouched.day==99,"refused clock load mutates nothing");
  }
 }

 // 6. confirmMigration refuses corrupt slotCount, out untouched.
 {
  MigrationProposal proposal;
  std::array<SlotConfirmation,12> confirmations{};
  confirmations[0].confirmed=true;
  CharacterRoster roster;
  for(int slotCount:{-1,0,3,5,13,99}) {
   proposal.legacy.slotCount=slotCount;
   MigrationCommit out; out.eventId=12345;
   require(confirmMigration(proposal,confirmations,roster,out)==ConfirmResult::Invalid,
           "corrupt slotCount invalid");
   require(out.eventId==12345,"refused confirm mutates nothing");
  }
 }

 std::cout<<"save_depth3: "<<checks<<" checks passed\n";
 return 0;
}

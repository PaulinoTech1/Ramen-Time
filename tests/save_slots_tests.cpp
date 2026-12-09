// Save slots + shop checkpoints (Boss design 2026-12-09 08:35 EST,
// format extension approved 08:43 EST): multiple saves per player,
// saving never mid-fight, Continue resumes at a ramen-shop
// checkpoint, and a shop checkpoint is valid only after that shop's
// boss is defeated. Legacy 43-record bundles migrate losslessly
// into slot form (44 records with RTSLOT); a corrupted slot fails
// closed and leaves the other slots untouched.
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include "gameplay/save_slots.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
int main() {
 // 1. Slot metadata record round-trips canonically and fails closed.
 {
  SaveSlotMeta meta; meta.slot=2; meta.occupied=true; meta.seals=5;
  meta.checkpointBoss=static_cast<int>(BossId::ChalkComb); meta.day=4;
  const std::string text=saveSlotMeta(meta);
  require(has(text,"RTSLOT 1 "),"slot record magic and version");
  SaveSlotMeta back;
  require(loadSlotMeta(text,back),"slot record loads");
  require(back.slot==2&&back.occupied&&back.seals==5&&back.day==4,"slot fields round-trip");
  require(back.checkpointBoss==static_cast<int>(BossId::ChalkComb),"checkpoint boss round-trips");
  require(saveSlotMeta(back)==text,"slot record canonical");
  SaveSlotMeta untouched; untouched.slot=9;
  std::string corrupt=text; corrupt[corrupt.size()-2]='9';
  require(!loadSlotMeta(corrupt,untouched),"corrupt slot record rejected");
  require(untouched.slot==9,"rejected load leaves destination untouched");
  require(!loadSlotMeta("RTSLOT 99 0\n0 0 0 -1 1\n",untouched),"future slot version rejected");
  require(!loadSlotMeta("",untouched),"empty slot record rejected");
  SaveSlotMeta bad; bad.slot=kSaveSlotCount;
  require(!validSaveSlotMeta(bad),"slot index bounded");
  bad.slot=0; bad.seals=kSealCount+1;
  require(!validSaveSlotMeta(bad),"seals bounded");
 }
 // 2. Checkpoint validity: a shop is a checkpoint only after its
 //    boss falls; the furthest defeated shop wins; Susano never
 //    anchors a checkpoint; the Golden Chicken counts only on a
 //    real defeat (rematch), never the scripted opening loss.
 {
  BossProgress p;
  require(checkpointBossFor(p)==-1,"no defeats, no shop checkpoint");
  require(!checkpointShopValid(p,BossId::KettleWarden),"shop invalid before boss falls");
  p.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  require(checkpointShopValid(p,BossId::KettleWarden),"shop valid after boss falls");
  require(checkpointBossFor(p)==static_cast<int>(BossId::KettleWarden),"first checkpoint is the fallen boss shop");
  p.bosses[static_cast<std::size_t>(BossId::Glassbeak)].defeated=true;
  require(checkpointBossFor(p)==static_cast<int>(BossId::Glassbeak),"furthest defeated shop wins");
  p.bosses[static_cast<std::size_t>(BossId::SusanoChicken)].defeated=true;
  p.susanoDefeated=true;
  require(checkpointBossFor(p)==static_cast<int>(BossId::Glassbeak),"Susano never anchors a checkpoint");
  BossProgress opening;
  opening.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount=1;
  require(checkpointBossFor(opening)==-1,"opening victory record is not a checkpoint");
  opening.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated=true;
  require(checkpointBossFor(opening)==static_cast<int>(BossId::GoldenChicken),"Golden rematch defeat anchors Kuru Kuru");
 }
 // 3. Continue placement: at the checkpoint shop, outside its
 //    radius-2 order trigger so Continue never arms a fight, inside
 //    walk bounds; no checkpoint means the Market start.
 {
  BossProgress p;
  const CheckpointPlacement start=checkpointPlacement(p);
  require(start.area==AreaId::Market&&!start.shopCheckpoint,"no checkpoint continues at Market start");
  for(int i=0;i<kBossCount;i++) {
   const BossId id=static_cast<BossId>(i);
   if(id==BossId::SusanoChicken) continue;
   BossProgress one; one.bosses[static_cast<std::size_t>(i)].defeated=true;
   const CheckpointPlacement place=checkpointPlacement(one);
   float sx=0,sz=0;
   require(bossSpotPosition(id,sx,sz),"checkpoint boss has a shop spot");
   require(place.shopCheckpoint&&place.boss==id,"placement names the checkpoint shop");
   require(place.area==bossMapArea(id),"placement area is the shop district");
   const float dx=place.x-sx,dz=place.z-sz;
   require(std::sqrt(dx*dx+dz*dz)>2.0f,"placement outside the order trigger disc");
   require(std::abs(place.x)<=kWalkBoundX&&std::abs(place.z)<=kWalkBoundZ,"placement inside walk bounds");
  }
 }
 // 4. Save rules: outside fights only. Boss fight, ambush (regional
 //    fight), and QTE cinematic all refuse; exploration allows.
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Market);
  require(s.canSaveNow(),"exploration may save");
  require(s.saveRefusalReason().empty(),"no refusal reason while exploring");
  s.regional=RegionalFight{KettleWardenEncounter{BossId::KettleWarden,1}};
  require(!s.canSaveNow(),"ambush/regional fight refuses save");
  require(has(s.saveRefusalReason(),"fight"),"refusal names the fight");
  s.regional.reset();
  s.cinematic.state=QteState::AwaitingInput;
  require(!s.canSaveNow(),"QTE cinematic refuses save");
  s.cinematic=QteSequence{};
  s.world.exploring=false;
  s.arena.combat=true;
  require(!s.canSaveNow(),"arena boss fight refuses save");
 }
 // 5. Session checkpoint placement and slot metadata text.
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  s.clock.day=3;
  const std::string text=s.saveSlotMetaText(1);
  SaveSlotMeta meta;
  require(loadSlotMeta(text,meta),"session slot metadata loads");
  require(meta.slot==1&&meta.occupied&&meta.day==3,"session metadata fields");
  require(meta.checkpointBoss==static_cast<int>(BossId::KettleWarden),"session metadata checkpoint");
  require(meta.seals==sealCount(s.bossProgress),"session metadata seals");
  s.world.area=AreaId::Market;
  s.applyCheckpointPlacement(1);
  require(s.world.area==AreaId::Canal,"Continue places party in checkpoint district");
  require(s.world.exploring,"Continue resumes exploring, never mid-fight");
  require(!s.regional.has_value(),"Continue clears any regional fight");
  float sx=0,sz=0; bossSpotPosition(BossId::KettleWarden,sx,sz);
  const float dx=s.world.walkers[0].x-sx,dz=s.world.walkers[0].z-sz;
  require(std::sqrt(dx*dx+dz*dz)>2.0f,"party stands outside the order trigger");
  require(has(s.checkpointLabel(),"Harding Street Pressure Kettle"),"checkpoint label names the shop");
 }
 // 6. Migration: a legacy bundle (no RTSLOT) gains slot metadata
 //    derived from its RTBOSS record, every legacy record preserved
 //    byte-identically; the migrated bundle validates; a corrupted
 //    slot bundle fails closed and the input is untouched.
 {
  BossProgress p;
  for(BossId id:{BossId::KettleWarden,BossId::CensusHen}) {
   auto& r=p.bosses[static_cast<std::size_t>(id)];
   r.discovered=r.encountered=r.defeated=true; r.bestPhase=1; r.victoryCount=1;
  }
  std::map<std::string,std::string> legacy;
  legacy["boss"]=saveBossProgress(p);
  legacy["world"]="RTWORLD 8 0\nlegacy-bytes";
  const std::map<std::string,std::string> before=legacy;
  std::map<std::string,std::string> migrated;
  require(migrateLegacyBundle(legacy,0,migrated),"legacy bundle migrates");
  require(legacy==before,"migration never mutates the legacy bundle");
  require(migrated["boss"]==before.at("boss")&&migrated["world"]==before.at("world"),"legacy records byte-identical after migration");
  SaveSlotMeta meta;
  require(loadSlotMeta(migrated["slot"],meta),"migrated bundle carries slot metadata");
  require(meta.slot==0&&meta.occupied,"migrated slot occupied");
  require(meta.checkpointBoss==static_cast<int>(BossId::CensusHen),"migrated checkpoint derived from RTBOSS");
  require(meta.seals==2,"migrated seals derived from RTBOSS");
  require(validSlotBundle(migrated,0),"migrated bundle validates");
  require(!validSlotBundle(migrated,1),"bundle in the wrong slot fails closed");
  std::map<std::string,std::string> corrupt=migrated;
  corrupt["slot"][corrupt["slot"].size()-2]='9';
  require(!validSlotBundle(corrupt,0),"corrupted slot bundle fails closed");
  require(validSlotBundle(migrated,0),"other slot bundle untouched by corruption");
  std::map<std::string,std::string> unknown=migrated;
  unknown["mystery"]="RTNOPE 1 0\nx";
  require(!validSlotBundle(unknown,0),"unknown record magic fails closed");
  require(recordOwner("RTSLOT")==SaveRecordOwner::Campaign,"RTSLOT owned by the campaign bundle");
 }
 // 7. Slot isolation and archetype play across slots: two sessions
 //    in two slots progress independently; saving one slot's
 //    metadata never rewrites the other's.
 {
  HEAP_SESSION(a); HEAP_SESSION(b);
  exploreIn(a,AreaId::Market); exploreIn(b,AreaId::Market);
  a.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  const std::string metaA=a.saveSlotMetaText(0);
  const std::string metaB=b.saveSlotMetaText(1);
  SaveSlotMeta ma,mb;
  require(loadSlotMeta(metaA,ma)&&loadSlotMeta(metaB,mb),"both slot records load");
  require(ma.seals==1&&mb.seals==0,"slots progress independently");
  require(ma.checkpointBoss==static_cast<int>(BossId::KettleWarden)&&mb.checkpointBoss==-1,"checkpoints independent per slot");
  // Stochastic archetype steps in each slot stay finite and saving
  // stays legal while exploring.
  unsigned seed=20261209u;
  for(int tick=0;tick<600;tick++) {
   seed=seed*1664525u+1013904223u;
   Inputs in=idle();
   in[0].x=((seed>>8)%200)/100.0f-1.0f;
   in[0].z=((seed>>16)%200)/100.0f-1.0f;
   a.step(in,1); b.step(in,1);
  }
  require(std::isfinite(a.world.walkers[0].x)&&std::isfinite(b.world.walkers[0].x),"archetype play finite in both slots");
  require(a.canSaveNow()&&b.canSaveNow(),"both slots saveable after exploration");
  require(a.saveSlotMetaText(0)==metaA,"slot A metadata stable across play");
 }
 // 8. Slot label text for the select UI: shape and text, never
 //    color alone; empty slots read empty.
 {
  SaveSlotMeta empty; empty.slot=3;
  require(has(slotLabel(empty),"Slot 4")&&has(slotLabel(empty),"Empty"),"empty slot label");
  SaveSlotMeta full; full.slot=0; full.occupied=true; full.seals=3; full.day=2;
  full.checkpointBoss=static_cast<int>(BossId::Glassbeak);
  const std::string label=slotLabel(full);
  require(has(label,"Slot 1")&&has(label,"Seals 3/14"),"occupied slot label seals");
  require(has(label,"Glass Garden Ramen Conservatory"),"occupied slot label checkpoint shop");
 }
 std::cout<<"save_slots: "<<checks<<" checks passed\n";
 return 0;
}

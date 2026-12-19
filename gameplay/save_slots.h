// Save slots + shop checkpoints (Boss design 2026-12-09 08:35 EST;
// save-format extension approved by Boss 2026-12-09 08:43 EST).
//
// DESIGN. Multiple saves per player, each an independent campaign
// state in its own slot. Saving happens only outside fights: a boss
// fight, a gate ambush (a regional fight), or a QTE cinematic refuses
// the save, so a slot always holds a state the player can resume
// from. Continue resumes at a checkpoint, and the checkpoints are
// the ramen shops: a shop is a valid checkpoint only after that
// shop's boss is defeated, and Continue places the party at the
// furthest valid shop, outside its order trigger so resuming never
// arms a fight. Before any boss falls there is no shop checkpoint
// and Continue resumes at the Market start.
//
// FORMAT EXTENSION. The campaign bundle gains one record, RTSLOT 1,
// carrying the slot metadata (slot index, occupied, seals,
// checkpoint boss, day). A legacy 43-record bundle has no RTSLOT;
// migration derives the metadata from its RTBOSS record and copies
// every legacy record byte-identically, so existing saves load
// losslessly into slot form. Each slot lives in its own prefs file
// on device (Java side); this header owns the record, the
// checkpoint derivation, the save-rule predicate inputs, and bundle
// validation. A corrupted slot bundle fails closed: validation
// rejects it whole and no other slot is touched.
//
// The Susano Chicken never anchors a checkpoint (hidden arena, no
// shop to resume in), and the Golden Chicken anchors Kuru Kuru only
// on a real defeat: the scripted opening records victoryCount,
// never defeated, so the intended loss cannot mint a checkpoint.
#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
#include <locale>
#include <map>
#include <sstream>
#include <string>
#include "boss_progress.h"
#include "boss_shops.h"
#include "save_separation.h"
#include "world_clock.h"
#include "world_map.h"
namespace ramen {
inline constexpr int kSaveSlotCount{4};
struct SaveSlotMeta {
 int slot{0};
 bool occupied{};
 int seals{};
 int checkpointBoss{-1}; // BossId ordinal, or -1 for no shop checkpoint yet
 int day{1};
};
inline bool validSaveSlotMeta(const SaveSlotMeta& meta) {
 if(meta.slot<0 || meta.slot>=kSaveSlotCount) return false;
 if(meta.seals<0 || meta.seals>kSealCount) return false;
 if(meta.checkpointBoss<-1 || meta.checkpointBoss>=kBossCount) return false;
 if(meta.checkpointBoss==static_cast<int>(BossId::SusanoChicken)) return false;
 if(meta.day<1 || meta.day>100000) return false;
 if(!meta.occupied && (meta.seals!=0 || meta.checkpointBoss!=-1)) return false;
 // A seal means a regional boss fell, so a checkpoint shop exists
 // (SaveSlotPolicy parity: the lobby already rejects this shape).
 if(meta.seals>0 && meta.checkpointBoss<0) return false;
 return true;
}
// Save format RTSLOT 1: magic + version + mealHash(payload) header
// line, then one payload line: "<slot> <occupied> <seals>
// <checkpointBoss> <day>". Transactional load with round-trip
// canonicality, same discipline as RTCAMPAIGN.
inline std::string saveSlotMeta(const SaveSlotMeta& meta) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<meta.slot<<' '<<static_cast<int>(meta.occupied)<<' '<<meta.seals<<' '
  <<meta.checkpointBoss<<' '<<meta.day<<'\n';
 const auto payload=s.str();
 return "RTSLOT 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadSlotMeta(const std::string& text,SaveSlotMeta& destination) {
 if(text.size()>1024u) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTSLOT" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 long long slot{},occupied{},seals{},checkpointBoss{},day{};
 if(!(s>>slot>>occupied>>seals>>checkpointBoss>>day)) return false;
 s>>std::ws; if(!s.eof()) return false;
 if(occupied!=0 && occupied!=1) return false;
 SaveSlotMeta candidate;
 candidate.slot=static_cast<int>(slot);
 candidate.occupied=occupied==1;
 candidate.seals=static_cast<int>(seals);
 candidate.checkpointBoss=static_cast<int>(checkpointBoss);
 candidate.day=static_cast<int>(day);
 if(slot!=candidate.slot || seals!=candidate.seals ||
    checkpointBoss!=candidate.checkpointBoss || day!=candidate.day) return false;
 if(!validSaveSlotMeta(candidate)) return false;
 if(saveSlotMeta(candidate)!=text) return false;
 destination=candidate; return true;
}
// A shop checkpoint is valid only after that shop's boss is defeated.
inline bool checkpointShopValid(const BossProgress& progress,BossId id) {
 if(static_cast<int>(id)<0 || static_cast<int>(id)>=kBossCount) return false;
 if(id==BossId::SusanoChicken) return false;
 return progress.bosses[static_cast<std::size_t>(id)].defeated;
}
// The furthest valid checkpoint: the highest progression-order boss
// whose shop is valid, or -1 when no boss has fallen yet.
inline int checkpointBossFor(const BossProgress& progress) {
 int best=-1;
 for(int i=0;i<kBossCount;i++)
  if(checkpointShopValid(progress,static_cast<BossId>(i))) best=i;
 return best;
}
struct CheckpointPlacement {
 AreaId area{AreaId::Market};
 float x{0.f},z{0.f};
 BossId boss{BossId::Count};
 bool shopCheckpoint{};
};
// Where Continue puts the party: outside the checkpoint shop's
// radius-2 order trigger, stepped toward the district centre so the
// shop door reads in front of the party, clamped to walk bounds.
// No valid shop yet: the Market start.
inline CheckpointPlacement checkpointPlacement(const BossProgress& progress) {
 CheckpointPlacement place;
 const int boss=checkpointBossFor(progress);
 if(boss<0) return place;
 const BossId id=static_cast<BossId>(boss);
 float sx=0.f,sz=0.f;
 if(!bossSpotPosition(id,sx,sz)) return place;
 place.area=bossMapArea(id);
 place.boss=id;
 place.shopCheckpoint=true;
 const float len=std::sqrt(sx*sx+sz*sz);
 const float step=2.75f; // trigger radius 2 plus arrival clearance
 if(len>0.001f) { place.x=sx-sx/len*step; place.z=sz-sz/len*step; }
 else { place.x=sx; place.z=sz+step; }
 place.x=std::max(-kWalkBoundX,std::min(kWalkBoundX,place.x));
 place.z=std::max(-kWalkBoundZ,std::min(kWalkBoundZ,place.z));
 return place;
}
// Slot metadata derived from live campaign facts. One derivation, so
// the title screen, the migration, and the save path cannot disagree
// about what a slot holds.
inline SaveSlotMeta slotMetaFor(int slot,const BossProgress& progress,int day) {
 SaveSlotMeta meta;
 meta.slot=slot<0?0:(slot>=kSaveSlotCount?kSaveSlotCount-1:slot); // clamp: derived meta must always round-trip
 meta.occupied=true;
 meta.seals=sealCount(progress);
 meta.checkpointBoss=checkpointBossFor(progress);
 meta.day=day<1?1:(day>100000?100000:day); // clamp: derived meta must always round-trip
 return meta;
}
// Select-screen label. Shape and text carry the state (slot number,
// seals, checkpoint shop name); color is never the only signal.
inline std::string slotLabel(const SaveSlotMeta& meta) {
 std::ostringstream s; s.imbue(std::locale::classic());
 // Corrupt fields clamp to the valid ranges: the label never states
 // Slot 100, Seals 99/14, or Day -5 (depth 2 fixed the shop name).
 const int slot=meta.slot<0?0:(meta.slot>=kSaveSlotCount?kSaveSlotCount-1:meta.slot);
 const int seals=meta.seals<0?0:(meta.seals>kSealCount?kSealCount:meta.seals);
 const int day=meta.day<1?1:(meta.day>100000?100000:meta.day);
 s<<"Slot "<<(slot+1);
 if(!meta.occupied) { s<<" - Empty"; return s.str(); }
 s<<" - Seals "<<seals<<"/"<<kSealCount<<" - Day "<<day<<" - Checkpoint: ";
 if(meta.checkpointBoss>=0 && meta.checkpointBoss<kBossCount &&
    meta.checkpointBoss!=static_cast<int>(BossId::SusanoChicken))
  s<<bossShopSpec(static_cast<BossId>(meta.checkpointBoss)).shopName;
 else s<<"Worcester Public Market (start)";
 return s.str();
}
// A slot bundle is the campaign record set for one slot, keyed by
// prefs key. Validation fails closed: every record is non-empty,
// owned by the campaign bundle (profile and migration records live
// elsewhere), and unique by magic; the RTSLOT record must parse and
// name this slot; an occupied slot's boss record must parse and
// agree with the metadata (seals and checkpoint derive from it, so
// disagreement is corruption, e.g. swapped records); an unoccupied
// slot carries no campaign records. Nothing is mutated.
// The prefs key each campaign record lives under and the magic it
// must carry (GameActivity persistFight is the writer). A record
// under the wrong key is a swapped/corrupt bundle even when both
// magics are campaign-owned: depth 1 caught boss/world, but a
// world/quests swap validated. Unknown keys fail closed too.
inline const char* slotBundleKeyMagic(const std::string& key) {
 static constexpr std::pair<const char*,const char*> kKeys[]={
  {"opening","RTOPEN"},{"meal","RTMEAL"},{"story","RTSTORY"},
  {"cat","RTCAT"},{"weather","RTWEATHER"},{"cooking","RTCOOK"},
  {"customer","RTCUST"},{"world","RTWORLD"},{"winter","RTWINTER"},
  {"chats","RTCHAT"},{"quests","RTQUEST"},{"hospital","RTSOLO"},
  {"fortune","RTFORTUNE"},{"progress","RTPROGRESS"},
  {"levels","RTLEVEL"},{"loadouts","RTLOADOUT"},
  {"mastery","RTMASTERY"},{"campaign","RTCAMPAIGN"},
  {"clock","RTCLOCK"},{"stuggle","RTSTUGGLE"},
  {"turtle","RTTURTLE"},{"missRamen","RTMISSRAMEN"},
  {"missInterior","RTMISSIN"},{"totalityWall","RTTOTALITY"},
  {"worcesterCommon","RTCOMMON"},{"unionStation","RTUNION"},
  {"mechanicsHall","RTMECH"},{"blackstoneCanal","RTBLACKSTONE"},
  {"bancroftTower","RTBANCROFT"},{"greenHillPark","RTGREENHILL"},
  {"antiquarianSociety","RTANTIQUARIAN"},
  {"historicalEasterEggs","RTHISTEGG"},
  {"historicalMap","RTHISTMAP"},{"bettysExterior","RTBETTYS"},
  {"bettysInterior","RTBETTIN"},{"southbridgeNpcs","RTSBNPC"},
  {"historicalNpcs","RTHISTNPC"},{"gear","RTGEAR"},{"brothWalkers","RTBROTH"},
  {"npcs","RTNPC"},{"npcMemory","RTNPCMEM"},
  {"technocopia","RTTECHNO"},{"boss","RTBOSS"},
  {"domain","RTDOMAIN"},{"convergence","RTCONVERGE"},{"kaedama","RTKAEDAMA"},{"ramenPassport","RTPASSPORT"},
 {"wave3Lore","RTWORCESTER"},{"wooBoxes","RTWOOBOX"},
  {"slot","RTSLOT"},{"fight","RTARENA"}};
 for(const auto& entry:kKeys) if(key==entry.first) return entry.second;
 return nullptr;
}
inline bool validSlotBundle(const std::map<std::string,std::string>& bundle,int slot) {
 if(slot<0 || slot>=kSaveSlotCount) return false;
 const auto slotIt=bundle.find("slot");
 if(slotIt==bundle.end()) return false;
 SaveSlotMeta meta;
 if(!loadSlotMeta(slotIt->second,meta)) return false;
 if(meta.slot!=slot) return false;
 std::map<std::string,int> magics;
 for(const auto& entry:bundle) {
  if(entry.second.empty()) return false;
  const std::string magic=recordMagic(entry.second);
  const SaveRecordOwner owner=recordOwner(magic);
  if(owner!=SaveRecordOwner::Campaign && owner!=SaveRecordOwner::LegacyPersonal) return false;
  const char* expected=slotBundleKeyMagic(entry.first);
  if(expected==nullptr || magic!=expected) return false;
  if(++magics[magic]>1) return false;
 }
 if(!meta.occupied) return bundle.size()==1;
 const auto bossIt=bundle.find("boss");
 if(bossIt==bundle.end()) return false;
 BossProgress progress;
 if(!loadBossProgress(bossIt->second,progress)) return false;
 if(meta.seals!=sealCount(progress)) return false;
 if(meta.checkpointBoss!=checkpointBossFor(progress)) return false;
 // The metadata day derives from the clock at save time
 // (Session::slotMetaText), so a bundle whose RTCLOCK disagrees is
 // corrupt or swapped; a corrupt clock record fails closed too.
 const auto clockIt=bundle.find("clock");
 if(clockIt!=bundle.end()) {
  WorldClock clock;
  if(!loadWorldClock(clockIt->second,clock)) return false;
  if(meta.day!=clock.day) return false;
 }
 return true;
}
// Legacy migration: a pre-slot bundle (43 records, no RTSLOT) becomes
// slot form. Every legacy record is copied byte-identically; the
// slot metadata is derived from the RTBOSS record when present. The
// input bundle is never mutated, and a bundle that already carries
// slot metadata is refused so migration cannot run twice.
inline bool migrateLegacyBundle(const std::map<std::string,std::string>& legacy,int slot,
                                std::map<std::string,std::string>& migrated) {
 if(slot<0 || slot>=kSaveSlotCount) return false;
 if(legacy.find("slot")!=legacy.end()) return false;
 BossProgress progress;
 const auto bossIt=legacy.find("boss");
 if(bossIt!=legacy.end() && !loadBossProgress(bossIt->second,progress)) return false;
 std::map<std::string,std::string> candidate=legacy;
 // Derive the day from the legacy clock when present: day 1 for a
 // day-42 campaign understated the slot summary and disagreed with
 // the bundle's own RTCLOCK. A corrupt clock refuses migration.
 int day=1;
 const auto clockIt=legacy.find("clock");
 if(clockIt!=legacy.end()) {
  WorldClock clock;
  if(!loadWorldClock(clockIt->second,clock)) return false;
  day=clock.day;
 }
 candidate["slot"]=saveSlotMeta(slotMetaFor(slot,progress,day));
 if(!validSlotBundle(candidate,slot)) return false;
 migrated=candidate;
 return true;
}
}

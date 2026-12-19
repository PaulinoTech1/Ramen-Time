#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "character_profiles.h"
namespace ramen {
// Save separation (expansion Phase C): who owns what, and the commit
// ordering that keeps profile identity sound across checkpoint restores.
//
// OWNERSHIP. A profile owns one human's character: name, appearance,
// level/XP, loadout, equipment, techniques, mastery, achievements,
// history, credits, and preferences. A campaign owns the shared world:
// story, world state, NPCs, restaurants, bosses, quests, the clock,
// and Domain state. Each datum lives in exactly one place: profile
// data lives ONLY in the RTPROFILE roster record, campaign data ONLY
// in the campaign bundle records (see recordOwner). No new datum is
// written to two places.
//
// DUPLICATION WINDOW (documented, bounded). The legacy slot-keyed
// records RTLEVEL, RTLOADOUT, and RTMASTERY still live in the campaign
// bundle and still drive the 4-player session load path; this phase
// does not change that path, and existing saves load byte-identically
// until migration runs. The migration copies slot progression into
// profiles and leaves the legacy records untouched, so during Phase C
// the same progression exists in both places. The window closes in
// Phase E, when slots derive from profiles and the legacy records
// become inert; Phase H removes them from the bundle. The migration
// journal binds each migrated profile set to the exact legacy bytes
// it came from, so the duplication is auditable, never silent.
//
// M-4 (Grok G-030/G-031): the roster MUST be committed before a
// ProfileId is used anywhere else. Grok demonstrated checkpoint-restore
// id reuse: ids issued in memory but never committed are rewound by a
// restore, and the same id is then issued to a different character.
// The ProfileStore enforces the ordering structurally with a commit
// watermark: committedNextId is the roster nextId as of the last
// successful commit (or restore). An id is usable outside the roster
// only when it exists in the roster AND is below the watermark, so
// every id is born uncommitted no matter which code path created it,
// and only storeConfirmCommitted / storeRestore can advance the
// watermark. Activation, credit, and host designation take the store
// and reject uncommitted ids. confirmMigration takes a CharacterRoster,
// creates only new ids, and does not use existing ones.
// committedNextId is advanced ONLY by those two functions; all other
// code treats it as read-only.
//
// GUEST CREDIT. A guest profile accrues personal credit (boss credits,
// revives, campaign completions) in the roster without touching the
// host campaign's records: applyCredit takes only the store, never
// campaign state. Participation credit counts support, revives, and
// guarding, not damage only: any participation kind grants the boss
// credit bit. Support/guard/revive COUNTS beyond the existing fields
// are Phase H statistics work; the kinds exist in the event now so
// the eligibility rule is pinned before any producer exists.
//
// HOST CAMPAIGN (data level only). CampaignSave names a campaign, its
// host profile, and the migration event that created it. Voting and
// host-authority runtime logic are later phases. The host is NEVER
// guessed from slot order: migration leaves hostId undesignated, and
// designateHost requires a committed id (Phase F supplies the human
// decision). A migrated campaign's id IS its migration event id.
//
// DEFERRED. The Java migration driver (prefs sequencing + the human
// confirmation step) lands in Phase F with the confirmation UI; the
// C++ protocol in save_migration.h is complete and host-tested now,
// and nothing on device triggers a migration in this phase.
enum class SaveRecordOwner { Campaign, Profile, LegacyPersonal, Migration, Unknown };
// The first token of a record (up to the first space or newline), or
// the whole text when there is no separator. Empty text yields "".
inline std::string recordMagic(const std::string& text) {
 const auto end=text.find_first_of(" \n\r\t");
 return end==std::string::npos?text:text.substr(0,end);
}
// Which domain owns a record, by magic. Campaign: every record in the
// campaign bundle, including RTCAMPAIGN (it describes the campaign).
// Profile: the RTPROFILE roster. LegacyPersonal: the slot-keyed
// progression records, grandfathered in the campaign bundle until
// Phase E (see the duplication window above). Migration: the journal
// protocol records. Anything else is Unknown (fail closed).
inline SaveRecordOwner recordOwner(const std::string& magic) {
 static constexpr const char* kCampaignMagics[]={
  "RTANTIQUARIAN","RTARENA","RTBANCROFT","RTBETTIN","RTBETTYS",
  "RTBLACKSTONE","RTBOSS","RTBROTH","RTCAMPAIGN","RTCAT","RTCHAT",
  "RTCLOCK","RTCOMMON","RTCONVERGE","RTCOOK","RTCUST","RTDOMAIN",
  "RTFORTUNE","RTGEAR","RTGREENHILL","RTHISTEGG","RTHISTMAP","RTHISTNPC",
  "RTKAEDAMA","RTMEAL","RTMECH","RTMISSIN","RTMISSRAMEN","RTNPC","RTNPCMEM",
  "RTOPEN","RTPASSPORT","RTPROGRESS","RTQUEST","RTSBNPC","RTSLOT","RTSOLO","RTSTORY",
  "RTSTUGGLE","RTTECHNO","RTTOTALITY","RTTURTLE","RTUNION",
  "RTWEATHER","RTWINTER","RTWOOBOX","RTWORCESTER","RTWORLD"};
 for(const char* m:kCampaignMagics) if(magic==m) return SaveRecordOwner::Campaign;
 if(magic=="RTPROFILE") return SaveRecordOwner::Profile;
 if(magic=="RTLEVEL" || magic=="RTLOADOUT" || magic=="RTMASTERY") return SaveRecordOwner::LegacyPersonal;
 if(magic=="RTBACKUP" || magic=="RTJOURNAL" || magic=="RTAPPLIED") return SaveRecordOwner::Migration;
 return SaveRecordOwner::Unknown;
}
// The roster plus its M-4 commit watermark. See the header comment:
// committedNextId advances ONLY via storeConfirmCommitted (after the
// Java prefs commit succeeds) or storeRestore (which adopts the
// restored roster wholesale, discarding any pending ids).
struct ProfileStore {
 CharacterRoster roster;
 ProfileId committedNextId{1};
};
// Create through the store: the new id is PENDING (unusable outside
// the roster) until the roster is committed. Wraps createProfile, so
// the cap and the INT64_MAX bound apply unchanged.
inline bool storeCreateProfile(ProfileStore& store,int templateIndex,const std::string& displayName,ProfileId& assignedId) {
 return createProfile(store.roster,templateIndex,displayName,assignedId);
}
// The M-4 gate: usable outside the roster only when the id exists AND
// is below the commit watermark. Structural: any id issued after the
// last commit is >= committedNextId by construction, whatever path
// created it, and a restore rewinds both the roster and the watermark
// together, so a pending id can never dangle.
inline bool storeIsCommitted(const ProfileStore& store,ProfileId id) {
 return id!=kInvalidProfileId && id<store.committedNextId && findProfile(store.roster,id)!=nullptr;
}
// Advance the watermark to the current nextId. Called ONLY after the
// roster record has been durably committed (Java confirmProfilesCommitted,
// after the SharedPreferences commit() returns true). Monotonic: never
// moves the watermark backward.
inline void storeConfirmCommitted(ProfileStore& store) {
 store.committedNextId=std::max(store.committedNextId,store.roster.nextId);
}
// Transactional restore: a corrupt record is rejected without touching
// the store. On success the store adopts the restored roster wholesale
// and the watermark becomes the restored nextId: every restored id is
// committed (it came from durable storage), and any pending id the
// restore rewinds past was never usable elsewhere, so nothing dangles.
inline bool storeRestore(ProfileStore& store,const std::string& text) {
 CharacterRoster candidate;
 if(!loadRoster(text,candidate)) return false;
 store.roster=candidate;
 store.committedNextId=candidate.nextId;
 return true;
}
inline std::string storeSave(const ProfileStore& store) { return saveRoster(store.roster); }
inline void storeReset(ProfileStore& store) { store.roster=CharacterRoster{}; store.committedNextId=1; }
// The active-profile set for a session: at most 12 profiles, no
// duplicates, each flagged host or guest. Data level only; Phase E/F
// consume it for slot wiring and the lobby. Activation is gated on the
// M-4 watermark: a pending id cannot be activated.
inline constexpr int kMaxActiveProfiles{12};
struct ActiveProfiles {
 std::array<ProfileId,kMaxActiveProfiles> ids{};
 std::array<bool,kMaxActiveProfiles> guest{};
 int count{0};
};
inline bool activateProfile(const ProfileStore& store,ActiveProfiles& active,ProfileId id,bool isGuest) {
 if(!storeIsCommitted(store,id)) return false;
 if(active.count<0 || active.count>=kMaxActiveProfiles) return false;
 for(int i=0;i<active.count;i++) if(active.ids[static_cast<std::size_t>(i)]==id) return false;
 active.ids[static_cast<std::size_t>(active.count)]=id;
 active.guest[static_cast<std::size_t>(active.count)]=isGuest;
 ++active.count;
 return true;
}
inline bool deactivateProfile(ActiveProfiles& active,ProfileId id) {
 // Profile depth 4: a corrupt count fails closed instead of walking
 // past the fixed array.
 if(active.count<0 || active.count>kMaxActiveProfiles) return false;
 for(int i=0;i<active.count;i++) if(active.ids[static_cast<std::size_t>(i)]==id) {
  for(int j=i+1;j<active.count;j++) {
   active.ids[static_cast<std::size_t>(j-1)]=active.ids[static_cast<std::size_t>(j)];
   active.guest[static_cast<std::size_t>(j-1)]=active.guest[static_cast<std::size_t>(j)];
  }
  --active.count;
  active.ids[static_cast<std::size_t>(active.count)]=kInvalidProfileId;
  active.guest[static_cast<std::size_t>(active.count)]=false;
  return true;
 }
 return false;
}
inline bool isProfileActive(const ActiveProfiles& active,ProfileId id) {
 if(active.count<0 || active.count>kMaxActiveProfiles) return false;
 for(int i=0;i<active.count;i++) if(active.ids[static_cast<std::size_t>(i)]==id) return true;
 return false;
}
// Every active id must be committed and unique, and the tail past
// count must be empty. A restore can rewind the store and invalidate
// a previously-valid set; callers re-validate after every restore.
inline bool validActiveProfiles(const ProfileStore& store,const ActiveProfiles& active) {
 if(active.count<0 || active.count>kMaxActiveProfiles) return false;
 for(int i=0;i<active.count;i++) {
  if(!storeIsCommitted(store,active.ids[static_cast<std::size_t>(i)])) return false;
  for(int j=i+1;j<active.count;j++) if(active.ids[static_cast<std::size_t>(j)]==active.ids[static_cast<std::size_t>(i)]) return false;
 }
 for(int i=active.count;i<kMaxActiveProfiles;i++) if(active.ids[static_cast<std::size_t>(i)]!=kInvalidProfileId) return false;
 return true;
}
// Boss-credit bits: one per BossId. BossId::Count is 19 in
// boss_registry.h; pinned equal by test so a registry append cannot
// silently desync the credit space. (The registry header is not
// included here to keep this header free of boss-definition weight.)
inline constexpr int kProfileBossCreditCount{19};
// One participation-credit grant. eventId is unique per grant and is
// the idempotency key: replaying the same event never double-applies.
// bossId -1 means no boss context; otherwise 0..18. campaignCompleted
// counts a finished campaign (host or guest); the completion POLICY is
// Phase H, this is only the idempotent application mechanism.
enum class CreditKind { Damage, Support, Revive, Guard };
struct CreditEvent {
 std::uint64_t eventId{0};
 ProfileId profileId{kInvalidProfileId};
 CreditKind kind{CreditKind::Damage};
 int bossId{-1};
 bool campaignCompleted{false};
};
inline bool validCreditEvent(const CreditEvent& event) {
 if(event.eventId==0 || event.profileId==kInvalidProfileId) return false;
 if(event.bossId<-1 || event.bossId>=kProfileBossCreditCount) return false;
 switch(event.kind) {
  case CreditKind::Damage: case CreditKind::Support: case CreditKind::Revive: case CreditKind::Guard: break;
  default: return false;
 }
 return true;
}
enum class CreditResult { Applied, AlreadyApplied, Rejected };
// Apply one credit event to a profile in the store. Gated on the M-4
// watermark (a pending id cannot accrue credit) and idempotent on
// eventId: an already-applied event is a no-op returning
// AlreadyApplied, never a double grant. appliedIds is caller-owned
// (Phase H persists the set; here it is an in-memory vector).
// Effects: Revive increments statistics.revives, Support increments
// statistics.supports, Guard increments statistics.guards
// (expansion Phase H); ANY kind with a boss context sets the boss
// credit bit (participation, not damage, earns credit);
// campaignCompleted increments campaignsCompleted. Bounded
// counters saturate at the validProfile caps so the profile stays
// valid; the event is still recorded as applied. Campaign state is
// never touched: a guest accrues personal credit without overwriting
// their own campaign or the host's.
inline CreditResult applyCredit(ProfileStore& store,const CreditEvent& event,std::vector<std::uint64_t>& appliedIds) {
 if(!validCreditEvent(event)) return CreditResult::Rejected;
 if(!storeIsCommitted(store,event.profileId)) return CreditResult::Rejected;
 for(auto id:appliedIds) if(id==event.eventId) return CreditResult::AlreadyApplied;
 CharacterProfile* p=findProfile(store.roster,event.profileId);
 if(!p) return CreditResult::Rejected;
 // Profile depth 3: a corrupt profile accrues nothing. The event is
 // rejected unrecorded, so it can still apply after repair, and no
 // counter is pushed further out of its valid range.
 if(!validProfile(*p)) return CreditResult::Rejected;
 if(event.kind==CreditKind::Revive && p->statistics.revives<100000) ++p->statistics.revives;
 if(event.kind==CreditKind::Support && p->statistics.supports<100000) ++p->statistics.supports;
 if(event.kind==CreditKind::Guard && p->statistics.guards<100000) ++p->statistics.guards;
 if(event.bossId>=0) p->progress.bossCredits|=(1u<<static_cast<unsigned>(event.bossId));
 if(event.campaignCompleted && p->progress.campaignsCompleted<100000) ++p->progress.campaignsCompleted;
 appliedIds.push_back(event.eventId);
 return CreditResult::Applied;
}
// A host campaign, data level only: its id, its host profile, and the
// migration event that created it (0 for a campaign with no migration
// history; fresh-campaign id assignment is Phase H). A migrated
// campaign's id IS its migration event id: the migration is the
// campaign's birth event, and the id is unique per content. The host
// is undesignated (kInvalidProfileId) until designateHost names a
// committed profile; migration never guesses the host from slot order.
struct CampaignSave {
 std::uint64_t campaignId{0};
 ProfileId hostId{kInvalidProfileId};
 std::uint64_t migrationEventId{0};
};
inline bool validCampaignSave(const CampaignSave& campaign) {
 if(campaign.campaignId==0) return false;
 if(campaign.migrationEventId!=0 && campaign.campaignId!=campaign.migrationEventId) return false;
 if(campaign.hostId!=kInvalidProfileId && campaign.hostId>kMaxNextProfileId) return false;
 return true;
}
inline bool designateHost(const ProfileStore& store,CampaignSave& campaign,ProfileId hostId) {
 // Profile depth 4: never name a host into a corrupt campaign record;
 // the result would be an unloadable save.
 if(!validCampaignSave(campaign)) return false;
 if(!storeIsCommitted(store,hostId)) return false;
 campaign.hostId=hostId;
 return true;
}
// Save format RTCAMPAIGN 1: magic + version + mealHash(payload) header
// line, then one payload line: "<campaignId> <hostId>
// <migrationEventId>". Transactional load with round-trip canonicality
// (same discipline as loadRoster): a record whose text differs from
// saveCampaign's output for the parsed value is rejected.
inline std::string saveCampaign(const CampaignSave& campaign) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<campaign.campaignId<<' '<<campaign.hostId<<' '<<campaign.migrationEventId<<'\n';
 const auto payload=s.str(); return "RTCAMPAIGN 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadCampaign(const std::string& text,CampaignSave& destination) {
 if(text.size()>1024u) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTCAMPAIGN" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 std::string campaignToken,hostToken,eventToken;
 if(!(s>>campaignToken>>hostToken>>eventToken)) return false;
 s>>std::ws; if(!s.eof()) return false;
 CampaignSave candidate;
 unsigned long long campaignId{},hostId{},eventId{};
 if(!parseStrictU64(campaignToken,std::numeric_limits<unsigned long long>::max(),campaignId)) return false;
 if(!parseStrictU64(hostToken,static_cast<unsigned long long>(kMaxNextProfileId),hostId)) return false;
 if(!parseStrictU64(eventToken,std::numeric_limits<unsigned long long>::max(),eventId)) return false;
 candidate.campaignId=static_cast<std::uint64_t>(campaignId);
 candidate.hostId=static_cast<ProfileId>(hostId);
 candidate.migrationEventId=static_cast<std::uint64_t>(eventId);
 if(!validCampaignSave(candidate)) return false;
 if(saveCampaign(candidate)!=text) return false;
 destination=candidate; return true;
}
// The campaign record for a migrated campaign (expansion Phase H):
// the campaign id IS the migration event id (Phase C rule), the host
// is undesignated until the lobby names one, and the migration event
// id is recorded as the campaign's birth event. The migration driver
// writes this record to the checkpoint file at commit time; the
// session adopts it through restoreCampaign on the next launch.
// Returns "" for a zero event id (no campaign without an identity).
inline std::string saveMigratedCampaignRecord(std::uint64_t migrationEventId) {
 if(migrationEventId==0) return std::string{};
 CampaignSave c; c.campaignId=migrationEventId; c.hostId=kInvalidProfileId; c.migrationEventId=migrationEventId;
 return saveCampaign(c);
}
}

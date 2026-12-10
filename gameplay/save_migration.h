#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "save_separation.h"
namespace ramen {
// Save migration (expansion Phase C): split a legacy slot-keyed save
// into per-profile progression, without ever trusting the legacy bytes,
// duplicating a one-time reward, or guessing a human identity.
//
// LEGACY IDENTIFICATION. A legacy save is a campaign checkpoint whose
// personal progression still lives in the slot-keyed records RTLEVEL,
// RTLOADOUT, and RTMASTERY. Records carry a slot count: v1 texts hold 4
// slots, v2 texts hold 12 (expansion Phase D). All present records must
// share one version; mixed versions are Invalid, never silently merged.
// slotCount on LegacySave drives proposal/confirm arity, so a v1 save
// migrates exactly its 4 slots and never fabricates progression for
// slots that never existed. identifyLegacySave parses all three with
// the existing validated loaders (loadLevels, loadLoadouts against the
// loaded levels, loadMastery); any failure is Invalid, never a silent
// default. The one documented absence is mastery: older saves without
// an RTMASTERY record load all-zero mastery, and migration matches
// that (hasMastery=false). Levels or loadouts absent while the other
// is present is Invalid (no documented default case covers a partial
// pair); both absent is NothingToMigrate. The original record texts
// are captured byte-exact for the backup and are never modified.
//
// CONFIRMATION. Slot order does NOT prove human identity, so migration
// is two API steps. proposeMigration builds a reviewable proposal: the
// parsed legacy state, the default slot assignments (slot i to the
// fixed identity's template and name), and the backup text. It mutates
// nothing. confirmMigration takes the proposal plus one confirmation
// per slot (confirmed, optional template override, optional name
// override) and builds the commit bundle. Unconfirmed slots are
// skipped: their progression stays in the backup only, and a later
// migration can pick them up. Migration NEVER modifies an existing
// profile: every confirmed slot becomes a NEW profile with a fresh id,
// and adopting slot progression into an existing profile is a Phase H
// decision. At least one confirmed slot is required; the roster cap
// and the INT64_MAX id bound are enforced by building the candidate
// through createProfile and validating the result before anything is
// written. The confirmation UI lands in Phase F; this API is the
// contract it will call, and nothing on device triggers a migration
// in this phase.
//
// NO FABRICATION, NO DUPLICATE REWARDS. Migration copies slot
// progression (level, loadout, mastery) verbatim into the new
// profiles. It fabricates nothing: bossCredits, achievements, and
// campaignsCompleted start at zero, because the legacy save records
// only per-slot boss-win COUNTS (bossWins/repeatWins, preserved in
// the profile level), never which bosses a slot defeated. Per-boss
// credit starts accruing post-migration through participation credit
// events. Campaign-owned one-time rewards (RTBOSS seals, quest marks,
// campaign achievements) stay campaign-owned and are never re-granted
// as profile rewards.
//
// JOURNAL / COMMIT PROTOCOL. The protocol runs against the "profiles"
// SharedPreferences file (keys: roster, journal, backup, applied) and
// relies on exactly one platform guarantee: a SharedPreferences
// commit() writes its whole Editor batch atomically (all keys or
// none). The ProfilePrefs interface abstracts the store so the
// protocol is host-testable with crash injection; the Java driver
// lands in Phase F. The sequence:
//   1. PREPARE: validate the commit bundle, check the applied log for
//      this event id (replay guard), refuse when another migration's
//      journal is present, compare-and-swap the current roster text
//      against the base roster text the candidate was built from
//      (a concurrent roster mutation aborts the run), then atomically
//      write backup + journal (prepared). The journal's EXISTENCE
//      means prepared; there is no committed journal state.
//   2. COMMIT: re-check the journal and the compare-and-swap, append
//      the event id to the applied log, then ONE atomic batch writes
//      roster + applied and removes the journal. A crash before the
//      batch leaves the prepared journal; a crash after it leaves the
//      committed roster with no journal. There is no intermediate
//      state.
//   3. VERIFY: read back roster + applied log + journal presence and
//      confirm they match the commit bundle exactly.
// Recovery (recoverMigration) adjudicates a leftover prepared
// journal: roster already holding the candidate result rolls forward
// (complete the applied log, remove the journal); anything else rolls
// back (remove the journal, leave the roster untouched). A corrupt
// journal, or an applied log claiming an event the roster does not
// show, fails closed and touches nothing. The backup is written by
// prepare and never removed by the protocol: it holds the most recent
// migration's unchanged source, is inert without its journal, and is
// overwritten by the next migration. The original legacy records in
// the campaign bundle are never modified by any step.
// Single-writer assumption: one migration runs at a time per device,
// and the roster is not mutated concurrently with a migration run.
// The compare-and-swap check catches roster mutations between runs
// (prepare, crash, normal play, resume); within a run the protocol is
// synchronous. Concurrent execution is refused by the journal check,
// not serialized.
//
// IDEMPOTENCY. Every migration has a unique event id, derived
// deterministically from its content (FNV-1a-64 over backup + roster
// texts, forced odd so 0 stays reserved). The same legacy source with
// the same confirmations yields the same id, so replaying a migration
// (retry after a crash, double execution) hits the applied log and is
// a no-op returning AlreadyApplied, never a second set of profiles.
// A different migration (different source or confirmations) yields a
// different id with overwhelming probability; the 64-bit content hash
// is the same class of guarantee as the mealHash record integrity.
inline std::uint64_t fnv1a64(const std::string& text) {
 std::uint64_t hash=14695981039346656037ull;
 for(unsigned char c:text) { hash^=c; hash*=1099511628211ull; }
 return hash;
}
// Hex codec for arbitrary record bytes (the name codec in
// character_profiles.h caps at 160 characters; backups hold whole
// records). Lowercase on encode; decode accepts either case and the
// caller's canonicality check rejects non-lowercase spellings. Empty
// input encodes to "" and decodes to "" (the absent-mastery line).
inline std::string hexEncodeBytes(const std::string& bytes) {
 static constexpr char kHex[]="0123456789abcdef";
 std::string out; out.reserve(bytes.size()*2);
 for(unsigned char c:bytes) { out+=kHex[c>>4]; out+=kHex[c&0x0F]; }
 return out;
}
inline bool hexDecodeBytes(const std::string& hex,std::string& out) {
 if(hex.size()%2u!=0u) return false;
 auto nibble=[](char c)->int {
  if(c>='0' && c<='9') return c-'0';
  if(c>='a' && c<='f') return c-'a'+10;
  if(c>='A' && c<='F') return c-'A'+10;
  return -1;
 };
 std::string decoded; decoded.reserve(hex.size()/2);
 for(std::size_t i=0;i<hex.size();i+=2) {
  const int hi=nibble(hex[i]),lo=nibble(hex[i+1]);
  if(hi<0 || lo<0) return false;
  decoded+=static_cast<char>((hi<<4)|lo);
 }
 out=decoded; return true;
}
// Parse a record header line's magic + version (token shape only;
// the record loaders remain the authoritative validators). Mastery
// has no hash header, so its version is detected by prefix instead.
inline bool recordVersion(const std::string& text,const char* magic,int& version) {
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string m; int v{}; std::uint32_t hash{};
 if(!(h>>m>>v>>hash) || m!=magic) return false;
 version=v; return true;
}
// A parsed legacy save: the validated slot arrays plus the EXACT
// original record texts (the backup source). masteryText is empty
// when the save has no mastery record (hasMastery=false, all-zero).
// slotCount is 4 for v1 texts, 12 for v2 texts; only the first
// slotCount array entries carry migrated progression.
struct LegacySave {
 std::array<CharacterLevel,12> levels{};
 std::array<PlayerLoadout,12> loadouts{};
 std::array<TechniqueMastery,12> mastery{};
 int slotCount{4};
 bool hasMastery{false};
 std::string levelsText;
 std::string loadoutsText;
 std::string masteryText;
};
// Parse + validate the three legacy texts into a LegacySave. All three
// must be present and valid (masteryText may be empty for the
// documented absent-mastery case). Never mutates the output on failure.
inline bool parseLegacyTexts(const std::string& levelsText,const std::string& loadoutsText,const std::string& masteryText,LegacySave& out) {
 int levelsVersion{},loadoutsVersion{};
 if(!recordVersion(levelsText,"RTLEVEL",levelsVersion) || !recordVersion(loadoutsText,"RTLOADOUT",loadoutsVersion)) return false;
 if(levelsVersion!=loadoutsVersion) return false;
 const bool hasMastery=!masteryText.empty();
 if(hasMastery) {
  int masteryVersion=0;
  if(masteryText.rfind("RTMASTERY 1\n",0)==0) masteryVersion=1;
  else if(masteryText.rfind("RTMASTERY 2\n",0)==0) masteryVersion=2;
  else return false;
  if(masteryVersion!=levelsVersion) return false;
 }
 std::array<CharacterLevel,12> levels{};
 std::array<PlayerLoadout,12> loadouts{};
 std::array<TechniqueMastery,12> mastery{};
 if(!loadLevels(levelsText,levels)) return false;
 if(!loadLoadouts(loadoutsText,levels,loadouts)) return false;
 if(hasMastery && !loadMastery(masteryText,mastery)) return false;
 out.levels=levels; out.loadouts=loadouts; out.mastery=mastery; out.slotCount=levelsVersion==2?12:4; out.hasMastery=hasMastery;
 out.levelsText=levelsText; out.loadoutsText=loadoutsText; out.masteryText=masteryText;
 return true;
}
enum class LegacyIdentify { Migratable, NothingToMigrate, Invalid };
inline LegacyIdentify identifyLegacySave(const std::string& levelsText,const std::string& loadoutsText,const std::string& masteryText,LegacySave& out) {
 const bool hasLevels=!levelsText.empty(),hasLoadouts=!loadoutsText.empty();
 if(!hasLevels && !hasLoadouts) return LegacyIdentify::NothingToMigrate;
 if(!hasLevels || !hasLoadouts) return LegacyIdentify::Invalid;
 LegacySave parsed;
 if(!parseLegacyTexts(levelsText,loadoutsText,masteryText,parsed)) return LegacyIdentify::Invalid;
 out=parsed; return LegacyIdentify::Migratable;
}
// Save format RTBACKUP 1: magic + version + mealHash(payload) header
// line, then exactly three hex lines (levels, loadouts, mastery; the
// mastery line is empty when the save has no mastery record). The
// backup holds the UNCHANGED legacy bytes: load validates the decoded
// texts with the record parsers and requires round-trip canonicality,
// so a tampered backup is rejected, never trusted.
inline std::string saveBackup(const std::string& levelsText,const std::string& loadoutsText,const std::string& masteryText) {
 const std::string payload=hexEncodeBytes(levelsText)+'\n'+hexEncodeBytes(loadoutsText)+'\n'+hexEncodeBytes(masteryText)+'\n';
 return "RTBACKUP 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadBackup(const std::string& text,LegacySave& out) {
 if(text.size()>65536u) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTBACKUP" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 const auto first=payload.find('\n'); if(first==std::string::npos) return false;
 const auto second=payload.find('\n',first+1); if(second==std::string::npos) return false;
 const auto third=payload.find('\n',second+1);
 if(third==std::string::npos || third+1!=payload.size()) return false;
 std::string levelsText,loadoutsText,masteryText;
 if(!hexDecodeBytes(payload.substr(0,first),levelsText)) return false;
 if(!hexDecodeBytes(payload.substr(first+1,second-first-1),loadoutsText)) return false;
 if(!hexDecodeBytes(payload.substr(second+1,third-second-1),masteryText)) return false;
 LegacySave parsed;
 if(!parseLegacyTexts(levelsText,loadoutsText,masteryText,parsed)) return false;
 if(saveBackup(levelsText,loadoutsText,masteryText)!=text) return false;
 out=parsed; return true;
}
// The reviewable proposal: parsed legacy state, default slot
// assignments, and the backup text. Building it mutates nothing.
struct SlotProposal {
 int slot{0};
 int templateIndex{0};
 std::string displayName;
};
struct MigrationProposal {
 LegacySave legacy;
 std::array<SlotProposal,12> slots{};
 std::string backupText;
};
inline bool proposeMigration(const std::string& levelsText,const std::string& loadoutsText,const std::string& masteryText,MigrationProposal& out) {
 LegacySave legacy;
 if(identifyLegacySave(levelsText,loadoutsText,masteryText,legacy)!=LegacyIdentify::Migratable) return false;
 MigrationProposal proposal;
 proposal.legacy=legacy;
 for(int i=0;i<12;i++) {
  proposal.slots[static_cast<std::size_t>(i)].slot=i;
  proposal.slots[static_cast<std::size_t>(i)].templateIndex=i;
  proposal.slots[static_cast<std::size_t>(i)].displayName=kPlayerIdentities[static_cast<std::size_t>(i)].name;
 }
 proposal.backupText=saveBackup(levelsText,loadoutsText,masteryText);
 out=proposal; return true;
}
// One slot's confirmation: confirmed or skipped, with optional
// overrides. templateIndex -1 keeps the proposed template; an empty
// displayName keeps the proposed name. Values below -1 are invalid.
struct SlotConfirmation {
 bool confirmed{false};
 int templateIndex{-1};
 std::string displayName;
};
// The commit bundle: everything the protocol needs, built and fully
// validated before any write. baseRosterText is the canonical text of
// the roster the candidate was built from (the compare-and-swap
// baseline); rosterText is the candidate; journalText is the prepared
// journal; backupText is the unchanged legacy source.
struct MigrationCommit {
 CharacterRoster candidateRoster;
 std::string rosterText;
 std::string baseRosterText;
 std::string backupText;
 std::string journalText;
 std::uint64_t eventId{0};
 std::array<ProfileId,12> assignedIds{};
};
// The migration event id: content-derived, deterministic, never 0.
// Same legacy source + same confirmations = same id (replay dedup);
// anything different yields a different id with overwhelming
// probability. The unit separator keeps the two texts unambiguous.
inline std::uint64_t migrationEventId(const std::string& backupText,const std::string& rosterText) {
 return fnv1a64(backupText+'\x1f'+rosterText)|1ull;
}
// The prepared journal: the event id, the hashes binding it to the
// exact backup / candidate / base texts, and the slot assignments.
// Presence of the journal record means "prepared"; there is no
// committed journal state (see the protocol comment).
struct MigrationJournal {
 std::uint64_t eventId{0};
 std::uint32_t legacyHash{0};
 std::uint32_t rosterHash{0};
 std::uint32_t baseHash{0};
 std::array<ProfileId,12> assignedIds{};
 int profileCount{0};
};
inline bool validJournal(const MigrationJournal& journal) {
 if(journal.eventId==0) return false;
 if(journal.profileCount<1 || journal.profileCount>12) return false;
 int count=0;
 for(int i=0;i<12;i++) {
  const auto id=journal.assignedIds[static_cast<std::size_t>(i)];
  if(id!=kInvalidProfileId) {
   if(id>=kMaxNextProfileId) return false;
   ++count;
   for(int j=i+1;j<12;j++) if(journal.assignedIds[static_cast<std::size_t>(j)]==id) return false;
  }
 }
 return count==journal.profileCount;
}
// Save format RTJOURNAL 1: magic + version + mealHash(payload) header
// line, then "<eventId> <legacyHash> <rosterHash> <baseHash>
// <profileCount>", then one "<slot> <profileId>" line per assigned
// slot in increasing slot order. Transactional load with round-trip
// canonicality.
inline std::string saveJournal(const MigrationJournal& journal) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<journal.eventId<<' '<<journal.legacyHash<<' '<<journal.rosterHash<<' '<<journal.baseHash<<' '<<journal.profileCount<<'\n';
 for(int i=0;i<12;i++) if(journal.assignedIds[static_cast<std::size_t>(i)]!=kInvalidProfileId) s<<i<<' '<<journal.assignedIds[static_cast<std::size_t>(i)]<<'\n';
 const auto payload=s.str(); return "RTJOURNAL 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadJournal(const std::string& text,MigrationJournal& out) {
 if(text.size()>1024u) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTJOURNAL" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 std::string eventToken,legacyToken,rosterToken,baseToken,countToken;
 if(!(s>>eventToken>>legacyToken>>rosterToken>>baseToken>>countToken)) return false;
 MigrationJournal candidate;
 unsigned long long eventId{},legacyHash{},rosterHash{},baseHash{},countValue{};
 if(!parseStrictU64(eventToken,std::numeric_limits<unsigned long long>::max(),eventId)) return false;
 if(!parseStrictU64(legacyToken,static_cast<unsigned long long>(std::numeric_limits<std::uint32_t>::max()),legacyHash)) return false;
 if(!parseStrictU64(rosterToken,static_cast<unsigned long long>(std::numeric_limits<std::uint32_t>::max()),rosterHash)) return false;
 if(!parseStrictU64(baseToken,static_cast<unsigned long long>(std::numeric_limits<std::uint32_t>::max()),baseHash)) return false;
 if(!parseStrictU64(countToken,12ull,countValue)) return false;
 candidate.eventId=static_cast<std::uint64_t>(eventId);
 candidate.legacyHash=static_cast<std::uint32_t>(legacyHash);
 candidate.rosterHash=static_cast<std::uint32_t>(rosterHash);
 candidate.baseHash=static_cast<std::uint32_t>(baseHash);
 candidate.profileCount=static_cast<int>(countValue);
 int previousSlot=-1;
 std::string slotToken,idToken;
 while(s>>slotToken) {
  if(!(s>>idToken)) return false;
  unsigned long long slot{},id{};
  if(!parseStrictU64(slotToken,11ull,slot)) return false;
  if(!parseStrictU64(idToken,static_cast<unsigned long long>(kMaxNextProfileId)-1ull,id)) return false;
  if(static_cast<int>(slot)<=previousSlot) return false;
  previousSlot=static_cast<int>(slot);
  candidate.assignedIds[static_cast<std::size_t>(slot)]=static_cast<ProfileId>(id);
 }
 if(!s.eof()) return false;
 if(!validJournal(candidate)) return false;
 if(saveJournal(candidate)!=text) return false;
 out=candidate; return true;
}
enum class ConfirmResult { Ok, NothingConfirmed, Invalid };
// Build the commit bundle from a proposal and per-slot confirmations.
// Only the proposal's slotCount slots are read; confirmations beyond
// slotCount are ignored, so a v1 (4-slot) proposal can never migrate
// fabricated progression for slots that never existed.
// Validate-before-commit: every confirmation is checked, the candidate
// roster is built through createProfile (cap + id bound enforced) and
// validated whole, and nothing is written. Slot progression is copied
// verbatim; progress, statistics, and preferences stay at the fresh
// template baseline (no fabricated credits or achievements).
inline ConfirmResult confirmMigration(const MigrationProposal& proposal,const std::array<SlotConfirmation,12>& confirmations,const CharacterRoster& roster,MigrationCommit& out) {
 const int slotCount=proposal.legacy.slotCount;
 // parseLegacyTexts only ever produces 4 (v1) or 12 (v2); a corrupt
 // hand-built proposal must not index past the confirmation/level
 // arrays. Refusal mutates nothing.
 if(slotCount!=4 && slotCount!=12) return ConfirmResult::Invalid;
 int confirmedCount=0;
 for(int i=0;i<slotCount;i++) if(confirmations[static_cast<std::size_t>(i)].confirmed) ++confirmedCount;
 if(confirmedCount==0) return ConfirmResult::NothingConfirmed;
 CharacterRoster candidate=roster;
 MigrationCommit commit;
 for(int i=0;i<slotCount;i++) {
  const auto& confirmation=confirmations[static_cast<std::size_t>(i)];
  if(!confirmation.confirmed) continue;
  if(confirmation.templateIndex<-1) return ConfirmResult::Invalid;
  const int tmpl=confirmation.templateIndex<0?proposal.slots[static_cast<std::size_t>(i)].templateIndex:confirmation.templateIndex;
  if(tmpl<0 || tmpl>=kCharacterTemplateCount) return ConfirmResult::Invalid;
  const std::string name=confirmation.displayName.empty()?proposal.slots[static_cast<std::size_t>(i)].displayName:confirmation.displayName;
  if(!validDisplayName(name)) return ConfirmResult::Invalid;
  ProfileId id=kInvalidProfileId;
  if(!createProfile(candidate,tmpl,name,id)) return ConfirmResult::Invalid;
  CharacterProfile* p=findProfile(candidate,id);
  if(!p) return ConfirmResult::Invalid;
  p->level=proposal.legacy.levels[static_cast<std::size_t>(i)];
  p->loadout=proposal.legacy.loadouts[static_cast<std::size_t>(i)];
  p->mastery=proposal.legacy.mastery[static_cast<std::size_t>(i)];
  commit.assignedIds[static_cast<std::size_t>(i)]=id;
 }
 if(!validRoster(candidate)) return ConfirmResult::Invalid;
 commit.candidateRoster=candidate;
 commit.rosterText=saveRoster(candidate);
 commit.baseRosterText=saveRoster(roster);
 commit.backupText=proposal.backupText;
 commit.eventId=migrationEventId(commit.backupText,commit.rosterText);
 MigrationJournal journal;
 journal.eventId=commit.eventId;
 journal.legacyHash=mealHash(commit.backupText);
 journal.rosterHash=mealHash(commit.rosterText);
 journal.baseHash=mealHash(commit.baseRosterText);
 journal.assignedIds=commit.assignedIds;
 journal.profileCount=confirmedCount;
 commit.journalText=saveJournal(journal);
 out=commit; return ConfirmResult::Ok;
}
// Save format RTAPPLIED 1: magic + version + mealHash(payload) header
// line, then one event id per line in application order. The applied
// log is the replay guard: an event id present here is never applied
// again. Transactional load with round-trip canonicality; duplicate
// ids and zero ids are rejected.
inline std::string saveAppliedLog(const std::vector<std::uint64_t>& eventIds) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(auto id:eventIds) s<<id<<'\n';
 const auto payload=s.str(); return "RTAPPLIED 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadAppliedLog(const std::string& text,std::vector<std::uint64_t>& out) {
 if(text.size()>65536u) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTAPPLIED" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::vector<std::uint64_t> ids;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 std::string line;
 while(std::getline(s,line)) {
  if(line.empty()) return false;
  unsigned long long id{};
  if(!parseStrictU64(line,std::numeric_limits<unsigned long long>::max(),id) || id==0) return false;
  for(auto seen:ids) if(seen==id) return false;
  ids.push_back(static_cast<std::uint64_t>(id));
 }
 if(saveAppliedLog(ids)!=text) return false;
 out=ids; return true;
}
// The "profiles" store: one key/value file with atomic batch commits.
// The production implementation is the Java SharedPreferences bridge
// (Phase F driver); tests use an in-memory fake with crash injection.
// get returns "" for an absent key. putBatch writes every key and
// removes every listed key atomically: all or nothing, matching the
// SharedPreferences commit() guarantee the protocol relies on.
inline constexpr const char* kProfilePrefsRosterKey{"roster"};
inline constexpr const char* kProfilePrefsJournalKey{"journal"};
inline constexpr const char* kProfilePrefsBackupKey{"backup"};
inline constexpr const char* kProfilePrefsAppliedKey{"applied"};
struct ProfilePrefs {
 virtual ~ProfilePrefs()=default;
 virtual bool contains(const std::string& key) const=0;
 virtual std::string get(const std::string& key) const=0;
 virtual bool putBatch(const std::vector<std::pair<std::string,std::string>>& writes,const std::vector<std::string>& removals)=0;
};
inline std::string emptyRosterRecord() { return saveRoster(CharacterRoster{}); }
enum class MigrationOutcome { Prepared, Committed, AlreadyApplied, JournalInFlight, RosterChanged, NotPrepared, InvalidCommit, CorruptStore, StorageFailed, VerifyFailed };
enum class RecoveryOutcome { NoJournal, RolledBack, RolledForward, CorruptJournal, Inconsistent, StorageFailed };
// Defense-in-depth validation of a commit bundle before any write:
// every text must parse, the roster text must match the candidate,
// and the journal must bind exactly these texts and assignments.
// confirmMigration is the only bundle producer; this catches a
// corrupted or hand-built bundle before it can touch the store.
inline bool validCommitBundle(const MigrationCommit& commit) {
 CharacterRoster loaded;
 if(!loadRoster(commit.rosterText,loaded)) return false;
 if(saveRoster(loaded)!=saveRoster(commit.candidateRoster)) return false;
 CharacterRoster base;
 if(!loadRoster(commit.baseRosterText,base)) return false;
 LegacySave backup;
 if(!loadBackup(commit.backupText,backup)) return false;
 MigrationJournal journal;
 if(!loadJournal(commit.journalText,journal)) return false;
 if(journal.eventId!=commit.eventId) return false;
 if(journal.legacyHash!=mealHash(commit.backupText)) return false;
 if(journal.rosterHash!=mealHash(commit.rosterText)) return false;
 if(journal.baseHash!=mealHash(commit.baseRosterText)) return false;
 if(journal.assignedIds!=commit.assignedIds) return false;
 return true;
}
// PREPARE: validate the bundle, refuse replays (applied log) and
// foreign in-flight migrations (another event's journal), run the
// compare-and-swap pre-check against the base roster text, then
// atomically write backup + prepared journal. A crash anywhere in
// this step leaves either nothing or a prepared journal, both of
// which recovery adjudicates. Resuming a prepared journal for the
// SAME event id rewrites the same bytes (idempotent).
inline MigrationOutcome prepareMigration(ProfilePrefs& prefs,const MigrationCommit& commit) {
 if(!validCommitBundle(commit)) return MigrationOutcome::InvalidCommit;
 if(prefs.contains(kProfilePrefsAppliedKey)) {
  std::vector<std::uint64_t> applied;
  if(!loadAppliedLog(prefs.get(kProfilePrefsAppliedKey),applied)) return MigrationOutcome::CorruptStore;
  for(auto id:applied) if(id==commit.eventId) return MigrationOutcome::AlreadyApplied;
 }
 if(prefs.contains(kProfilePrefsJournalKey)) {
  MigrationJournal journal;
  if(!loadJournal(prefs.get(kProfilePrefsJournalKey),journal)) return MigrationOutcome::CorruptStore;
  if(journal.eventId!=commit.eventId) return MigrationOutcome::JournalInFlight;
 }
 const std::string current=prefs.contains(kProfilePrefsRosterKey)?prefs.get(kProfilePrefsRosterKey):emptyRosterRecord();
 if(current!=commit.baseRosterText) return MigrationOutcome::RosterChanged;
 const std::vector<std::pair<std::string,std::string>> writes{{kProfilePrefsBackupKey,commit.backupText},{kProfilePrefsJournalKey,commit.journalText}};
 const std::vector<std::string> removals;
 if(!prefs.putBatch(writes,removals)) return MigrationOutcome::StorageFailed;
 return MigrationOutcome::Prepared;
}
// COMMIT: require the prepared journal for this event, re-run the
// compare-and-swap (authoritative: the roster must still be exactly
// the base text), append the event id to the applied log, then ONE
// atomic batch writes roster + applied and removes the journal. A
// crash before the batch leaves the prepared journal (recovery rolls
// back); a crash after it leaves the committed roster with no journal.
inline MigrationOutcome commitMigration(ProfilePrefs& prefs,const MigrationCommit& commit) {
 if(!validCommitBundle(commit)) return MigrationOutcome::InvalidCommit;
 if(!prefs.contains(kProfilePrefsJournalKey)) return MigrationOutcome::NotPrepared;
 MigrationJournal journal;
 if(!loadJournal(prefs.get(kProfilePrefsJournalKey),journal)) return MigrationOutcome::CorruptStore;
 if(journal.eventId!=commit.eventId) return MigrationOutcome::JournalInFlight;
 const std::string current=prefs.contains(kProfilePrefsRosterKey)?prefs.get(kProfilePrefsRosterKey):emptyRosterRecord();
 if(current!=commit.baseRosterText) return MigrationOutcome::RosterChanged;
 std::vector<std::uint64_t> applied;
 if(prefs.contains(kProfilePrefsAppliedKey)) {
  if(!loadAppliedLog(prefs.get(kProfilePrefsAppliedKey),applied)) return MigrationOutcome::CorruptStore;
  for(auto id:applied) if(id==commit.eventId) return MigrationOutcome::AlreadyApplied;
 }
 applied.push_back(commit.eventId);
 const std::vector<std::pair<std::string,std::string>> writes{{kProfilePrefsRosterKey,commit.rosterText},{kProfilePrefsAppliedKey,saveAppliedLog(applied)}};
 const std::vector<std::string> removals{kProfilePrefsJournalKey};
 if(!prefs.putBatch(writes,removals)) return MigrationOutcome::StorageFailed;
 return MigrationOutcome::Committed;
}
// VERIFY (pure): the store must hold exactly the candidate roster
// text, an applied log containing this event id, and no journal.
inline bool verifyMigrationResult(const std::string& rosterText,const std::string& appliedText,bool journalPresent,const MigrationCommit& commit) {
 if(journalPresent) return false;
 if(rosterText!=commit.rosterText) return false;
 std::vector<std::uint64_t> applied;
 if(!loadAppliedLog(appliedText,applied)) return false;
 for(auto id:applied) if(id==commit.eventId) return true;
 return false;
}
// The full run: prepare, commit, read back, verify.
inline MigrationOutcome runMigration(ProfilePrefs& prefs,const MigrationCommit& commit) {
 const auto prepared=prepareMigration(prefs,commit);
 if(prepared!=MigrationOutcome::Prepared) return prepared;
 const auto committed=commitMigration(prefs,commit);
 if(committed!=MigrationOutcome::Committed) return committed;
 const std::string rosterText=prefs.contains(kProfilePrefsRosterKey)?prefs.get(kProfilePrefsRosterKey):"";
 const std::string appliedText=prefs.contains(kProfilePrefsAppliedKey)?prefs.get(kProfilePrefsAppliedKey):"";
 if(!verifyMigrationResult(rosterText,appliedText,prefs.contains(kProfilePrefsJournalKey),commit)) return MigrationOutcome::VerifyFailed;
 return MigrationOutcome::Committed;
}
// RECOVERY: adjudicate a leftover prepared journal. No journal means
// nothing in flight. A corrupt journal fails closed and touches
// nothing. When the roster already holds exactly the journal's
// candidate result, roll forward: complete the applied log and remove
// the journal. When the applied log claims the event but the roster
// does not show it, fail closed as Inconsistent (the store contradicts
// itself; human intervention, never a fabricated roster). Otherwise
// roll back: remove the journal and leave the roster untouched. The
// backup is never removed (see the protocol comment); a stale backup
// without a journal is inert.
inline RecoveryOutcome recoverMigration(ProfilePrefs& prefs) {
 if(!prefs.contains(kProfilePrefsJournalKey)) return RecoveryOutcome::NoJournal;
 MigrationJournal journal;
 if(!loadJournal(prefs.get(kProfilePrefsJournalKey),journal)) return RecoveryOutcome::CorruptJournal;
 std::vector<std::uint64_t> applied;
 if(prefs.contains(kProfilePrefsAppliedKey) && !loadAppliedLog(prefs.get(kProfilePrefsAppliedKey),applied)) return RecoveryOutcome::Inconsistent;
 bool appliedContains=false;
 for(auto id:applied) if(id==journal.eventId) appliedContains=true;
 const std::string rosterText=prefs.contains(kProfilePrefsRosterKey)?prefs.get(kProfilePrefsRosterKey):"";
 CharacterRoster roster;
 const bool rosterMatches=!rosterText.empty() && loadRoster(rosterText,roster) && mealHash(rosterText)==journal.rosterHash;
 if(appliedContains && !rosterMatches) return RecoveryOutcome::Inconsistent;
 const std::vector<std::pair<std::string,std::string>> noWrites;
 const std::vector<std::string> removeJournal{kProfilePrefsJournalKey};
 if(rosterMatches) {
  if(appliedContains) {
   if(!prefs.putBatch(noWrites,removeJournal)) return RecoveryOutcome::StorageFailed;
  } else {
   applied.push_back(journal.eventId);
   const std::vector<std::pair<std::string,std::string>> writes{{kProfilePrefsAppliedKey,saveAppliedLog(applied)}};
   if(!prefs.putBatch(writes,removeJournal)) return RecoveryOutcome::StorageFailed;
  }
  return RecoveryOutcome::RolledForward;
 }
 if(!prefs.putBatch(noWrites,removeJournal)) return RecoveryOutcome::StorageFailed;
 return RecoveryOutcome::RolledBack;
}
}

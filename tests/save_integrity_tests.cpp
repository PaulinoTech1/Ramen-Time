// Phase J: save/restore integrity (expansion spec section 19).
// Migration re-run + extension, journal recovery matrix, torn
// credit-log commits, adversarial sequences, interruption at every
// step boundary, repeated actions. Every cell drives the real
// Session/roster/migration/journal code paths. The torn-commit
// re-grant in section 3 is a DOCUMENTED PRE-EXISTING RESIDUAL
// (Phase H H4): pinned, never "fixed" here.
#include "gameplay/save_migration.h"
#include "gameplay/boss_registry.h"
#include "gameplay/session.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"save_integrity assertion failed: "<<why<<'\n'; std::exit(1); } }
// Byte-exact string builder: avoids \x escapes (which swallow following
// hex digits) and keeps this file pure ASCII for the MSVC /W4 build.
std::string raw(std::initializer_list<unsigned int> bs) {
 std::string s;
 for(unsigned int b:bs) s+=static_cast<char>(static_cast<unsigned char>(b));
 return s;
}
bool sameLevel(const CharacterLevel& a,const CharacterLevel& b) {
 return a.level==b.level && a.xp==b.xp && a.attributes==b.attributes && a.bossWins==b.bossWins && a.repeatWins==b.repeatWins;
}
bool sameLoadout(const PlayerLoadout& a,const PlayerLoadout& b) {
 return a.bowl==b.bowl && a.ingredients==b.ingredients && a.techniques==b.techniques && a.ownedBowls==b.ownedBowls && a.ownedIngredients==b.ownedIngredients && a.ownedTechniques==b.ownedTechniques;
}
bool sameLevels(const std::array<CharacterLevel,12>& a,const std::array<CharacterLevel,12>& b) {
 for(int i=0;i<12;i++) if(!sameLevel(a[static_cast<std::size_t>(i)],b[static_cast<std::size_t>(i)])) return false;
 return true;
}
bool sameLoadouts(const std::array<PlayerLoadout,12>& a,const std::array<PlayerLoadout,12>& b) {
 for(int i=0;i<12;i++) if(!sameLoadout(a[static_cast<std::size_t>(i)],b[static_cast<std::size_t>(i)])) return false;
 return true;
}
bool sameMastery(const std::array<TechniqueMastery,12>& a,const std::array<TechniqueMastery,12>& b) {
 for(int i=0;i<12;i++) if(a[static_cast<std::size_t>(i)].xp!=b[static_cast<std::size_t>(i)].xp) return false;
 return true;
}
std::array<Input,12> idleInputs() { std::array<Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
// Rebuild a hashed record over a tampered payload, so the rejection
// under test exercises field validation rather than the hash check.
std::string rehashed(const std::string& magicVersion,const std::string& payload) {
 return magicVersion+" "+std::to_string(mealHash(payload))+"\n"+payload;
}
std::string payloadOf(const std::string& record) { return record.substr(record.find('\n')+1); }
std::string headerOf(const std::string& record) {
 const auto sp=record.find(' ');
 return record.substr(0,record.find(' ',sp+1));
}
std::string withPayloadToken(const std::string& record,std::size_t tokenIndex,const std::string& value) {
 const std::string payload=payloadOf(record);
 std::vector<std::string> tokens;
 std::istringstream s(payload);
 std::string token;
 while(s>>token) tokens.push_back(token);
 tokens[tokenIndex]=value;
 std::string rebuilt;
 for(std::size_t i=0;i<tokens.size();i++) { if(i) rebuilt+=' '; rebuilt+=tokens[i]; }
 rebuilt+=' ';
 return rehashed(headerOf(record),rebuilt);
}
std::string v1LevelsText(const std::array<CharacterLevel,12>& party) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(int i=0;i<4;i++) { const auto& c=party[static_cast<std::size_t>(i)]; s<<c.level<<' '<<c.xp<<' '; for(int a:c.attributes) s<<a<<' '; s<<c.bossWins<<' '<<c.repeatWins<<' '; }
 const auto payload=s.str(); return "RTLEVEL 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
std::string v1LoadoutsText(const std::array<PlayerLoadout,12>& party) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(int i=0;i<4;i++) { const auto& l=party[static_cast<std::size_t>(i)]; s<<l.bowl<<' '; for(int v:l.ingredients) s<<v<<' '; for(int t:l.techniques) s<<t<<' '; s<<l.ownedBowls<<' '<<l.ownedIngredients<<' '<<l.ownedTechniques<<' '; }
 const auto payload=s.str(); return "RTLOADOUT 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
std::string v1MasteryText(const std::array<TechniqueMastery,12>& party) {
 std::string out="RTMASTERY 1\n";
 for(int p=0;p<4;p++) { for(int i=0;i<13;i++) { if(i) out+=' '; out+=std::to_string(party[static_cast<std::size_t>(p)].xp[static_cast<std::size_t>(i)]); } out+='\n'; }
 return out;
}
// A legacy party with real, non-default progression in every slot.
struct LegacyFixture {
 std::array<CharacterLevel,12> levels{};
 std::array<PlayerLoadout,12> loadouts{};
 std::array<TechniqueMastery,12> mastery{};
 std::string levelsText,loadoutsText,masteryText;
 std::string v1Levels,v1Loadouts,v1Mastery;
};
LegacyFixture makeFixture() {
 LegacyFixture f;
 for(int i=0;i<12;i++) {
  f.levels[static_cast<std::size_t>(i)].level=1+i%7; f.levels[static_cast<std::size_t>(i)].xp=(i%7)*10; // xp consistent with level: level 1 rejects 70 xp
  f.levels[static_cast<std::size_t>(i)].attributes={{(i%7==0)?0:1,0,0,0,0,0,0}}; // attribute budget: sum <= level-1, so level-1 slots get 0 points
  f.levels[static_cast<std::size_t>(i)].bossWins=i;
  f.loadouts[static_cast<std::size_t>(i)]=startingLoadout();
  for(int t=0;t<13;t++) f.mastery[static_cast<std::size_t>(i)].xp[static_cast<std::size_t>(t)]=i+t;
 }
 f.levels[0].level=5; f.levels[0].xp=120; f.levels[0].attributes={{2,1,1,0,0,0,0}}; f.levels[0].bossWins=3; f.levels[0].repeatWins=1;
 f.levels[3].level=50; f.levels[3].xp=4900; f.levels[3].attributes={{20,20,9,0,0,0,0}}; f.levels[3].bossWins=12; f.levels[3].repeatWins=5;
 grantIngredient(f.loadouts[0],"chashu");
 grantTechnique(f.loadouts[3],"wok_hei");
 f.mastery[0].xp={{150,75,0,0,0,0,0,0,0,0,0,0,0}};
 f.levelsText=saveLevels(f.levels);
 f.loadoutsText=saveLoadouts(f.loadouts);
 f.masteryText=saveMastery(f.mastery);
 f.v1Levels=v1LevelsText(f.levels);
 f.v1Loadouts=v1LoadoutsText(f.loadouts);
 f.v1Mastery=v1MasteryText(f.mastery);
 return f;
}
std::array<SlotConfirmation,12> confirmMask(unsigned mask) {
 std::array<SlotConfirmation,12> c{};
 for(int i=0;i<12;i++) c[static_cast<std::size_t>(i)].confirmed=(mask&(1u<<i))!=0;
 return c;
}
// In-memory ProfilePrefs with crash injection: failOnCall N fails the
// Nth putBatch call (1-based, writes nothing, atomicity preserved) and
// never fails again; failAll fails every putBatch.
struct FakePrefs : ProfilePrefs {
 std::map<std::string,std::string> kv;
 int putBatchCalls{0};
 int failOnCall{-1};
 bool failAll{false};
 bool contains(const std::string& key) const override { return kv.count(key)!=0; }
 std::string get(const std::string& key) const override { auto it=kv.find(key); return it==kv.end()?std::string():it->second; }
 bool putBatch(const std::vector<std::pair<std::string,std::string>>& writes,const std::vector<std::string>& removals) override {
  ++putBatchCalls;
  if(failAll || putBatchCalls==failOnCall) return false;
  for(const auto& w:writes) kv[w.first]=w.second;
  for(const auto& r:removals) kv.erase(r);
  return true;
 }
};
CharacterRoster rosterWith(int count) {
 CharacterRoster roster;
 for(int i=0;i<count;i++) {
  ProfileId id=kInvalidProfileId;
  require(createProfile(roster,i%kCharacterTemplateCount,"P"+std::to_string(i),id),"rosterWith create");
 }
 return roster;
}
// Build a commit bundle from the fixture over the given base roster.
MigrationCommit buildCommit(const LegacyFixture& f,const CharacterRoster& base,unsigned mask) {
 MigrationProposal proposal;
 require(proposeMigration(f.levelsText,f.loadoutsText,f.masteryText,proposal),"buildCommit propose");
 MigrationCommit commit;
 require(confirmMigration(proposal,confirmMask(mask),base,commit)==ConfirmResult::Ok,"buildCommit confirm");
 return commit;
}
// A governed session with n bound profiles (ids returned).
void governN(Session& s,int n,ProfileId ids[12]) {
 ProfileStore store;
 for(int i=0;i<n;i++) require(storeCreateProfile(store,i,"P"+std::to_string(i),ids[i]),"governN create");
 storeConfirmCommitted(store);
 s.beginProfileRestore();
 require(s.restoreProfiles(storeSave(store)),"governN restore");
 s.beginCampaignRestore();
 s.assignFreshCampaignId(123456789ull);
 for(int i=0;i<n;i++) require(s.bindSlotProfile(i,ids[i]),"governN bind");
 require(s.profileGoverned(),"governN governed");
}
bool logHasNoDuplicates(const CreditLog& log) {
 std::set<std::uint64_t> seen;
 for(auto id:log.ids) if(!seen.insert(id).second) return false;
 return true;
}

// ---- 1. Migration re-run + extension ----
void testMigrationExtension() {
 const LegacyFixture f=makeFixture();
 LegacySave parsed;
 // v1 (4-slot): migratable, slotCount 4, progression verbatim.
 require(identifyLegacySave(f.v1Levels,f.v1Loadouts,f.v1Mastery,parsed)==LegacyIdentify::Migratable,"v1 migratable");
 require(parsed.slotCount==4,"v1 slotCount is 4");
 for(int i=0;i<4;i++) require(sameLevel(parsed.levels[static_cast<std::size_t>(i)],f.levels[static_cast<std::size_t>(i)]),"v1 level verbatim");
 {
  MigrationProposal proposal;
  require(proposeMigration(f.v1Levels,f.v1Loadouts,f.v1Mastery,proposal),"v1 proposal");
  MigrationCommit commit;
  auto conf=confirmMask(0xFFFu); // confirmations beyond slotCount ignored
  require(confirmMigration(proposal,conf,CharacterRoster{},commit)==ConfirmResult::Ok,"v1 confirm");
  require(commit.candidateRoster.profiles.size()==4,"v1 migrates exactly 4 profiles, never fabricated slots");
  for(int i=0;i<4;i++) {
   const auto* p=findProfile(commit.candidateRoster,commit.assignedIds[static_cast<std::size_t>(i)]);
   require(p!=nullptr && sameLevel(p->level,f.levels[static_cast<std::size_t>(i)]),"v1 slot progression verbatim");
  }
 }
 // v2 (12-slot): migratable, slotCount 12, all slots verbatim.
 require(identifyLegacySave(f.levelsText,f.loadoutsText,f.masteryText,parsed)==LegacyIdentify::Migratable,"v2 migratable");
 require(parsed.slotCount==12,"v2 slotCount is 12");
 {
  MigrationCommit commit=buildCommit(f,CharacterRoster{},0xFFFu);
  require(commit.candidateRoster.profiles.size()==12,"v2 migrates all 12 profiles");
  for(int i=0;i<12;i++) {
   const auto* p=findProfile(commit.candidateRoster,commit.assignedIds[static_cast<std::size_t>(i)]);
   require(p!=nullptr && sameLevel(p->level,f.levels[static_cast<std::size_t>(i)]) && sameLoadout(p->loadout,f.loadouts[static_cast<std::size_t>(i)]) && p->mastery.xp==f.mastery[static_cast<std::size_t>(i)].xp,"v2 slot progression verbatim");
  }
 }
 // Mixed versions fail closed, every combination.
 require(identifyLegacySave(f.v1Levels,f.loadoutsText,f.masteryText,parsed)==LegacyIdentify::Invalid,"v1 levels + v2 loadouts invalid");
 require(identifyLegacySave(f.levelsText,f.v1Loadouts,f.v1Mastery,parsed)==LegacyIdentify::Invalid,"v2 levels + v1 loadouts invalid");
 require(identifyLegacySave(f.v1Levels,f.v1Loadouts,f.masteryText,parsed)==LegacyIdentify::Invalid,"v1 pair + v2 mastery invalid");
 require(identifyLegacySave(f.levelsText,f.loadoutsText,f.v1Mastery,parsed)==LegacyIdentify::Invalid,"v2 pair + v1 mastery invalid");
 MigrationProposal refused;
 require(!proposeMigration(f.v1Levels,f.loadoutsText,f.masteryText,refused),"mixed proposal refused");
 // 12-slot v2 + pre-existing roster + partial confirmations.
 {
  CharacterRoster base=rosterWith(2);
  const std::string baseText=saveRoster(base);
  MigrationCommit commit=buildCommit(f,base,0x15u); // slots 0, 2, 4
  require(commit.candidateRoster.profiles.size()==5,"partial confirm adds exactly the confirmed profiles (2 base + 3)");
  require(commit.baseRosterText==baseText,"commit records the base text");
  // Pre-existing profiles untouched (H12: migration never modifies them).
  for(int i=0;i<2;i++) {
   const auto* p=findProfile(commit.candidateRoster,commit.candidateRoster.profiles[static_cast<std::size_t>(i)].id);
   require(p!=nullptr,"pre-existing profile survives");
  }
  int assigned=0;
  for(int i=0;i<12;i++) if(commit.assignedIds[static_cast<std::size_t>(i)]!=kInvalidProfileId) ++assigned;
  require(assigned==3,"exactly the confirmed slots are assigned");
  for(int i : {1,3,5}) require(commit.assignedIds[static_cast<std::size_t>(i)]==kInvalidProfileId,"unconfirmed slots get no profile");
 }
 // Idempotent confirm: same proposal + same confirmations = same bundle.
 {
  MigrationProposal proposal;
  require(proposeMigration(f.levelsText,f.loadoutsText,f.masteryText,proposal),"idempotent propose");
  MigrationCommit a,b;
  require(confirmMigration(proposal,confirmMask(0x3u),CharacterRoster{},a)==ConfirmResult::Ok,"idempotent confirm A");
  require(confirmMigration(proposal,confirmMask(0x3u),CharacterRoster{},b)==ConfirmResult::Ok,"idempotent confirm B");
  require(a.rosterText==b.rosterText && a.journalText==b.journalText && a.eventId==b.eventId,"identical confirms build identical bundles");
 }
 // Confirm validation.
 {
  MigrationProposal proposal;
  require(proposeMigration(f.levelsText,f.loadoutsText,f.masteryText,proposal),"validation propose");
  MigrationCommit commit;
  require(confirmMigration(proposal,confirmMask(0),CharacterRoster{},commit)==ConfirmResult::NothingConfirmed,"all-skipped confirms nothing");
  auto bad=confirmMask(0x1u); bad[0].templateIndex=-2;
  require(confirmMigration(proposal,bad,CharacterRoster{},commit)==ConfirmResult::Invalid,"template -2 invalid");
  bad=confirmMask(0x1u); bad[0].templateIndex=kCharacterTemplateCount;
  require(confirmMigration(proposal,bad,CharacterRoster{},commit)==ConfirmResult::Invalid,"template out of range invalid");
  auto over=confirmMask(0x1u); over[0].templateIndex=3; over[0].displayName="Renamed";
  require(confirmMigration(proposal,over,CharacterRoster{},commit)==ConfirmResult::Ok,"template + name override accepted");
  const auto* p=findProfile(commit.candidateRoster,commit.assignedIds[0]);
  require(p!=nullptr && p->displayName=="Renamed","override name lands");
 }
 // Corrupt / adversarial record texts.
 {
  LegacySave out;
  std::string wrongMagic=f.levelsText; wrongMagic.replace(0,7,"RTLEVEK");
  require(identifyLegacySave(wrongMagic,f.loadoutsText,f.masteryText,out)==LegacyIdentify::Invalid,"wrong magic invalid");
  std::string negVersion=f.levelsText; negVersion.replace(0,10,"RTLEVEL -1 ");
  require(identifyLegacySave(negVersion,f.loadoutsText,f.masteryText,out)==LegacyIdentify::Invalid,"negative version invalid");
  std::string v3=f.levelsText; v3.replace(0,9,"RTLEVEL 3");
  require(identifyLegacySave(v3,f.loadoutsText,f.masteryText,out)==LegacyIdentify::Invalid,"version 3 invalid");
  require(identifyLegacySave("RTLEVEL 2 0\n"+payloadOf(f.levelsText),f.loadoutsText,f.masteryText,out)==LegacyIdentify::Invalid,"bad-hash levels invalid");
  require(identifyLegacySave(f.levelsText.substr(0,f.levelsText.size()/2),f.loadoutsText,f.masteryText,out)==LegacyIdentify::Invalid,"truncated levels invalid");
  require(identifyLegacySave(withPayloadToken(f.levelsText,0,"99"),f.loadoutsText,f.masteryText,out)==LegacyIdentify::Invalid,"level-99 invalid");
  require(identifyLegacySave(f.levelsText,withPayloadToken(f.loadoutsText,0,"99"),f.masteryText,out)==LegacyIdentify::Invalid,"bowl-99 invalid");
  require(identifyLegacySave("","","",out)==LegacyIdentify::NothingToMigrate,"empty is nothing to migrate");
  require(identifyLegacySave(f.levelsText,"",f.masteryText,out)==LegacyIdentify::Invalid,"levels-only invalid");
  require(identifyLegacySave("",f.loadoutsText,f.masteryText,out)==LegacyIdentify::Invalid,"loadouts-only invalid");
  require(identifyLegacySave(raw({0x52,0x54,0x4c,0x45,0x56,0x45,0x4c,0x20,0x32,0x20,0x30,0x0a,0x00,0x01,0x02}),f.loadoutsText,f.masteryText,out)==LegacyIdentify::Invalid,"NUL bytes invalid");
 }
 // Bounded loaders reject oversized texts.
 {
  MigrationJournal journal;
  require(!loadJournal(std::string(1025,'x'),journal),"oversized journal rejected");
  LegacySave backup;
  require(!loadBackup(std::string(65537,'x'),backup),"oversized backup rejected");
  std::vector<std::uint64_t> applied;
  require(!loadAppliedLog(std::string(65537,'x'),applied),"oversized applied log rejected");
  // A corrupted journal byte fails the hash; a rehashed truncation
  // fails field validation.
  MigrationCommit commit=buildCommit(f,CharacterRoster{},0x1u);
  std::string corrupt=commit.journalText; corrupt[corrupt.size()-2]='9';
  require(!loadJournal(corrupt,journal),"corrupted journal rejected");
  const std::string trunc=commit.journalText.substr(0,commit.journalText.size()-4);
  require(!loadJournal(trunc,journal),"truncated journal rejected");
 }
}

// ---- 2. Journal recovery matrix ----
void testJournalRecovery() {
 const LegacyFixture f=makeFixture();
 const MigrationCommit commit=buildCommit(f,CharacterRoster{},0x3u);
 const MigrationCommit other=buildCommit(f,CharacterRoster{},0x1u);
 require(commit.eventId!=other.eventId,"distinct confirmations yield distinct event ids");
 // NoJournal: an empty store has nothing in flight.
 {
  FakePrefs prefs;
  require(recoverMigration(prefs)==RecoveryOutcome::NoJournal,"empty store recovers as NoJournal");
  require(prefs.putBatchCalls==0,"NoJournal writes nothing");
 }
 // Happy path: exactly 2 batches, verify passes.
 {
  FakePrefs prefs;
  require(runMigration(prefs,commit)==MigrationOutcome::Committed,"happy path commits");
  require(prefs.putBatchCalls==2,"happy path uses exactly 2 batches");
  require(verifyMigrationResult(prefs.get(kProfilePrefsRosterKey),prefs.get(kProfilePrefsAppliedKey),prefs.contains(kProfilePrefsJournalKey),commit),"happy path verifies");
 }
 // RolledBack: prepared journal, roster still base.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"prepare for rollback");
  require(recoverMigration(prefs)==RecoveryOutcome::RolledBack,"prepared journal rolls back");
  require(!prefs.contains(kProfilePrefsJournalKey),"rollback removes the journal");
  require(!prefs.contains(kProfilePrefsRosterKey),"rollback leaves the roster untouched");
  require(prefs.contains(kProfilePrefsBackupKey),"rollback keeps the backup");
  require(recoverMigration(prefs)==RecoveryOutcome::NoJournal,"recovery is idempotent");
 }
 // RolledForward: roster already holds the candidate, journal remains.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"prepare for roll-forward");
  require(prefs.putBatch({{kProfilePrefsRosterKey,commit.rosterText}},{}),"torn state: roster landed, journal remains");
  require(recoverMigration(prefs)==RecoveryOutcome::RolledForward,"candidate roster rolls forward");
  require(!prefs.contains(kProfilePrefsJournalKey),"roll-forward removes the journal");
  std::vector<std::uint64_t> applied;
  require(loadAppliedLog(prefs.get(kProfilePrefsAppliedKey),applied),"roll-forward writes the applied log");
  require(applied.size()==1 && applied[0]==commit.eventId,"roll-forward records the event");
  require(verifyMigrationResult(prefs.get(kProfilePrefsRosterKey),prefs.get(kProfilePrefsAppliedKey),false,commit),"rolled-forward store verifies");
 }
 // RolledForward with the event already applied: journal removed, log kept.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"prepare for roll-forward-applied");
  require(prefs.putBatch({{kProfilePrefsRosterKey,commit.rosterText},{kProfilePrefsAppliedKey,saveAppliedLog({commit.eventId})}},{}),"torn state with applied log");
  require(recoverMigration(prefs)==RecoveryOutcome::RolledForward,"applied candidate rolls forward");
  std::vector<std::uint64_t> applied;
  require(loadAppliedLog(prefs.get(kProfilePrefsAppliedKey),applied) && applied.size()==1,"applied log untouched by roll-forward");
 }
 // CorruptJournal: fails closed, touches nothing.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"prepare for corrupt journal");
  const std::string before=prefs.get(kProfilePrefsJournalKey);
  prefs.kv[kProfilePrefsJournalKey]=before+"x";
  const int calls=prefs.putBatchCalls;
  require(recoverMigration(prefs)==RecoveryOutcome::CorruptJournal,"corrupt journal fails closed");
  require(prefs.get(kProfilePrefsJournalKey)==before+"x" && prefs.putBatchCalls==calls,"corrupt journal touches nothing");
 }
 // Inconsistent: applied claims the event, roster does not show it.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"prepare for inconsistent");
  require(prefs.putBatch({{kProfilePrefsAppliedKey,saveAppliedLog({commit.eventId})}},{}),"applied log claims the event");
  require(recoverMigration(prefs)==RecoveryOutcome::Inconsistent,"applied-without-roster is inconsistent");
  require(prefs.contains(kProfilePrefsJournalKey),"inconsistent recovery touches nothing");
 }
 // Inconsistent: corrupt applied log + valid journal.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"prepare for inconsistent-log");
  prefs.kv[kProfilePrefsAppliedKey]="RTAPPLIED 1 0\n99\n";
  require(recoverMigration(prefs)==RecoveryOutcome::Inconsistent,"corrupt applied log is inconsistent");
 }
 // StorageFailed: recovery cannot write.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"prepare for storage failure");
  prefs.failAll=true;
  require(recoverMigration(prefs)==RecoveryOutcome::StorageFailed,"failed recovery reports StorageFailed");
  require(prefs.contains(kProfilePrefsJournalKey),"failed recovery keeps the journal");
  prefs.failAll=false;
  require(recoverMigration(prefs)==RecoveryOutcome::RolledBack,"recovery succeeds once storage returns");
 }
 // Concurrent-prepare refusal + idempotent resume.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"first prepare");
  require(prepareMigration(prefs,other)==MigrationOutcome::JournalInFlight,"a foreign in-flight journal refuses a second prepare");
  require(commitMigration(prefs,other)==MigrationOutcome::JournalInFlight,"a foreign commit is refused while prepared");
  const std::string journalBefore=prefs.get(kProfilePrefsJournalKey);
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"same-event prepare resumes idempotently");
  require(prefs.get(kProfilePrefsJournalKey)==journalBefore,"resume rewrites the same bytes");
  require(commitMigration(prefs,commit)==MigrationOutcome::Committed,"the original commit still lands");
 }
 // Crash injection: fail the prepare batch, then the commit batch.
 {
  FakePrefs prefs;
  prefs.failOnCall=1;
  require(runMigration(prefs,commit)==MigrationOutcome::StorageFailed,"prepare-batch crash reports StorageFailed");
  require(recoverMigration(prefs)==RecoveryOutcome::NoJournal,"prepare crash leaves nothing in flight");
  require(runMigration(prefs,commit)==MigrationOutcome::Committed,"migration succeeds after the prepare crash");
 }
 {
  FakePrefs prefs;
  prefs.failOnCall=2;
  require(runMigration(prefs,commit)==MigrationOutcome::StorageFailed,"commit-batch crash reports StorageFailed");
  require(prefs.contains(kProfilePrefsJournalKey),"commit crash leaves the prepared journal");
  require(recoverMigration(prefs)==RecoveryOutcome::RolledBack,"commit crash rolls back");
  require(runMigration(prefs,commit)==MigrationOutcome::Committed,"migration succeeds after the commit crash");
 }
 // RosterChanged: the CAS baseline moved.
 {
  FakePrefs prefs;
  require(prepareMigration(prefs,commit)==MigrationOutcome::Prepared,"prepare for CAS");
  require(prefs.putBatch({{kProfilePrefsRosterKey,saveRoster(rosterWith(1))}},{}),"external roster change");
  require(commitMigration(prefs,commit)==MigrationOutcome::RosterChanged,"commit refuses a moved baseline");
  FakePrefs prefs2;
  require(prefs2.putBatch({{kProfilePrefsRosterKey,saveRoster(rosterWith(1))}},{}),"foreign roster present");
  require(prepareMigration(prefs2,commit)==MigrationOutcome::RosterChanged,"prepare refuses a moved baseline");
 }
 // AlreadyApplied: a second run is a no-op.
 {
  FakePrefs prefs;
  require(runMigration(prefs,commit)==MigrationOutcome::Committed,"first run commits");
  require(runMigration(prefs,commit)==MigrationOutcome::AlreadyApplied,"second run is AlreadyApplied");
  require(prepareMigration(prefs,commit)==MigrationOutcome::AlreadyApplied,"prepare after commit is AlreadyApplied");
 }
 // NotPrepared + InvalidCommit + verify pure-function checks.
 {
  FakePrefs prefs;
  require(commitMigration(prefs,commit)==MigrationOutcome::NotPrepared,"commit without prepare is NotPrepared");
  MigrationCommit bad=commit; bad.rosterText="garbage";
  require(prepareMigration(prefs,bad)==MigrationOutcome::InvalidCommit,"corrupt bundle refused before any write");
  require(prefs.putBatchCalls==0,"invalid commit writes nothing");
  require(!verifyMigrationResult("wrong",saveAppliedLog({commit.eventId}),false,commit),"verify rejects the wrong roster");
  require(!verifyMigrationResult(commit.rosterText,saveAppliedLog({commit.eventId}),true,commit),"verify rejects a lingering journal");
  require(!verifyMigrationResult(commit.rosterText,saveAppliedLog({commit.eventId+2}),false,commit),"verify rejects a missing event");
 }
}

// ---- 3. Torn credit-log commits (H4 residual, pinned not fixed) ----
void testTornCreditLog() {
 // Shared setup: a governed session records a rematch victory.
 auto setupVictory=[](Session& s,ProfileId ids[12]) {
  governN(s,2,ids);
  s.recordRegionalVictory(BossId::GoldenChicken,0x3);
 };
 // (a) Roster + log + campaign together: replay dedups.
 {
  Session s; ProfileId ids[12]={};
  setupVictory(s,ids);
  const std::string rosterText=saveRoster(s.profileStore.roster);
  const std::string logText=s.saveCreditLogText();
  const std::string campaignText=s.saveCampaignText();
  const std::size_t logSize=s.creditLog.ids.size();
  Session s2;
  s2.beginProfileRestore();
  require(s2.restoreProfiles(rosterText),"torn-a roster restore");
  s2.beginCampaignRestore();
  require(s2.restoreCampaign(campaignText),"torn-a campaign restore");
  require(s2.restoreCreditLog(logText),"torn-a log restore");
  require(s2.bindSlotProfile(0,ids[0]) && s2.bindSlotProfile(1,ids[1]),"torn-a re-bind");
  s2.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount=0;
  s2.recordRegionalVictory(BossId::GoldenChicken,0x3);
  require(s2.creditLog.ids.size()==logSize,"replayed victory adds no events when the log survives");
  const auto* pa=findProfile(s2.profileStore.roster,ids[0]);
  require(pa!=nullptr && pa->progress.campaignsCompleted==1,"replayed completion does not double-count");
 }
 // (b) TORN: roster + campaign survive, the log is lost. The replay
 // re-grants. DOCUMENTED PRE-EXISTING RESIDUAL (Phase H H4): the
 // credit log and the roster are separate records with no atomic
 // commit, so a torn write re-grants on replay. Pinned as the current
 // behavior; do not "fix" without a save-format decision.
 {
  Session s; ProfileId ids[12]={};
  setupVictory(s,ids);
  const std::string rosterText=saveRoster(s.profileStore.roster);
  const std::string campaignText=s.saveCampaignText();
  Session s2;
  s2.beginProfileRestore();
  require(s2.restoreProfiles(rosterText),"torn-b roster restore");
  s2.beginCampaignRestore();
  require(s2.restoreCampaign(campaignText),"torn-b campaign restore");
  // The log restore is SKIPPED: the torn write lost it.
  require(s2.creditLog.ids.empty(),"torn-b log starts empty");
  require(s2.bindSlotProfile(0,ids[0]) && s2.bindSlotProfile(1,ids[1]),"torn-b re-bind");
  s2.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount=0;
  s2.recordRegionalVictory(BossId::GoldenChicken,0x3);
  const auto* pa=findProfile(s2.profileStore.roster,ids[0]);
  require(pa!=nullptr && pa->progress.campaignsCompleted==2,"RESIDUAL H4: a torn log re-grants the completion on replay");
  require(s2.creditLog.ids.size()==2,"RESIDUAL H4: the re-grant records fresh events");
 }
 // (c) Log without roster: no phantom grants to profiles that do not
 // exist, and fresh profiles earn exactly once.
 {
  Session s; ProfileId ids[12]={};
  setupVictory(s,ids);
  const std::string logText=s.saveCreditLogText();
  const std::string campaignText=s.saveCampaignText();
  Session s2;
  s2.beginCampaignRestore();
  require(s2.restoreCampaign(campaignText),"torn-c campaign restore");
  require(s2.restoreCreditLog(logText),"torn-c log restore");
  const std::size_t restoredSize=s2.creditLog.ids.size();
  require(restoredSize==2,"torn-c log holds the two original events");
  s2.recordRegionalVictory(BossId::GoldenChicken,0x3);
  require(s2.creditLog.ids.size()==restoredSize,"a log without bindings grants nothing");
  require(findProfile(s2.profileStore.roster,ids[0])==nullptr,"no phantom profile exists for the logged ids");
  // Fresh profiles, same campaign: the victory grants exactly once.
  ProfileStore store; ProfileId c=0,d=0;
  require(storeCreateProfile(store,0,"C",c) && storeCreateProfile(store,1,"D",d),"torn-c fresh profiles");
  storeConfirmCommitted(store);
  s2.beginProfileRestore();
  require(s2.restoreProfiles(storeSave(store)),"torn-c roster restore");
  s2.beginCampaignRestore();
  require(s2.restoreCampaign(campaignText),"torn-c campaign re-restore");
  require(s2.restoreCreditLog(logText),"torn-c log re-restore");
  require(s2.bindSlotProfile(0,c) && s2.bindSlotProfile(1,d),"torn-c bind fresh");
  s2.recordRegionalVictory(BossId::GoldenChicken,0x3);
  const auto* pc=findProfile(s2.profileStore.roster,c);
  require(pc!=nullptr && pc->progress.campaignsCompleted==1,"fresh profiles earn exactly one completion");
  require(s2.creditLog.ids.size()==restoredSize+2,"fresh grants append, old ids untouched");
  require(logHasNoDuplicates(s2.creditLog),"no duplicate event ids across the torn restore");
 }
 // (d) Failed restores are transactional: garbage changes nothing.
 {
  Session s; ProfileId ids[12]={};
  governN(s,2,ids);
  s.recordRegionalVictory(BossId::KettleWarden,0x3);
  const std::string rosterBefore=saveRoster(s.profileStore.roster);
  const std::string campaignBefore=s.saveCampaignText();
  const std::string logBefore=s.saveCreditLogText();
  require(!s.restoreProfiles("garbage"),"garbage roster rejected");
  require(saveRoster(s.profileStore.roster)==rosterBefore,"failed roster restore leaves the roster untouched");
  require(!s.restoreCampaign("RTCAMPAIGN 9 0\n"),"bad-version campaign rejected");
  require(s.saveCampaignText()==campaignBefore,"failed campaign restore leaves the campaign untouched");
  require(!s.restoreCreditLog("RTAPPLIED 1 0\n99\n"),"bad-hash log rejected");
  require(s.saveCreditLogText()==logBefore,"failed log restore leaves the log untouched");
  // Legacy restores are inert when governed (they return true without
  // parsing), so the transactional levels check runs ungoverned.
  Session u;
  u.beginLevelRestore();
  const auto uLevelsBefore=u.levels;
  require(!u.restoreLevels("RTLEVEL 2 0\n"),"bad-hash levels rejected");
  require(sameLevels(u.levels,uLevelsBefore),"failed levels restore leaves levels untouched");
 }
}

// ---- 4. Adversarial sequence v2 ----
struct SessionSnapshot {
 std::string roster,campaign,log,levels,loadouts,mastery;
 std::array<ProfileId,12> bindings{};
 ProfileId host{kInvalidProfileId};
};
SessionSnapshot takeSnapshot(Session& s) {
 // The production save path (saveProfiles JNI) flushes bound slots into
 // the profiles BEFORE serializing; without the flush, victory-earned
 // slot progression sits in s.levels and a governed snapshot would lose
 // it (the legacy texts are suppressed, so the restore re-derives slots
 // from the unflushed profiles). Mirror the production order here.
 s.flushSlotsToProfiles();
 SessionSnapshot snap;
 snap.roster=saveRoster(s.profileStore.roster);
 snap.campaign=s.saveCampaignText();
 snap.log=s.saveCreditLogText();
 snap.levels=s.saveLevelsText();
 snap.loadouts=s.saveLoadoutsText();
 snap.mastery=s.saveMasteryText();
 snap.bindings=s.slotBindings.slot;
 snap.host=s.hostProfileId;
 return snap;
}
bool restoreSnapshot(Session& s,const SessionSnapshot& snap) {
 s.beginProfileRestore();
 s.beginLevelRestore(); s.beginLoadoutRestore(); s.beginMasteryRestore();
 if(!s.restoreProfiles(snap.roster)) return false;
 if(!snap.levels.empty() && !s.restoreLevels(snap.levels)) return false;
 if(!snap.loadouts.empty() && !s.restoreLoadouts(snap.loadouts)) return false;
 if(!snap.mastery.empty() && !s.restoreMastery(snap.mastery)) return false;
 s.beginCampaignRestore();
 if(!snap.campaign.empty() && !s.restoreCampaign(snap.campaign)) return false;
 if(!s.restoreCreditLog(snap.log)) return false;
 for(int i=0;i<12;i++) if(snap.bindings[static_cast<std::size_t>(i)]!=kInvalidProfileId) s.bindSlotProfile(i,snap.bindings[static_cast<std::size_t>(i)]);
 if(snap.host!=kInvalidProfileId) s.setHostProfile(snap.host);
 return true;
}
void testAdversarialV2() {
 const LegacyFixture f=makeFixture();
 const std::string goodLevels=f.levelsText,goodLoadouts=f.loadoutsText,goodMastery=f.masteryText;
 const std::string v1L=f.v1Levels;
 const std::string corruptLevels="RTLEVEL 2 0\n"+payloadOf(f.levelsText);
 const std::string corruptLoadouts="RTLOADOUT 2 0\n"+payloadOf(f.loadoutsText);
 const std::string corruptMastery="RTMASTERY 9\n1 2 3\n";
 ProfileStore poolStore; ProfileId poolIds[4]={};
 for(int i=0;i<4;i++) require(storeCreateProfile(poolStore,i,"Pool"+std::to_string(i),poolIds[i]),"pool create");
 storeConfirmCommitted(poolStore);
 const std::string poolRosterText=storeSave(poolStore);
 const MigrationCommit commit=buildCommit(f,CharacterRoster{},0x3u);
 FakePrefs prefs;
 Session s;
 std::uint64_t rngState=0x9E3779B9ull;
 auto nextRand=[&]() { rngState=rngState*6364136223846793005ull+1442695040888963407ull; return static_cast<unsigned>(rngState>>33); };
 static const BossId kSeals[14]={BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,BossId::RailConductor,BossId::BrineMatriarch,BossId::ChalkComb,BossId::LatticeBantam,BossId::BlizzardBroody,BossId::OrchardHen,BossId::ChimneyRooster,BossId::Bellringer,BossId::ArchivistChick,BossId::BrothBroker,BossId::LanternFowl};
 static const CreditKind kKinds[4]={CreditKind::Damage,CreditKind::Support,CreditKind::Revive,CreditKind::Guard};
 std::map<ProfileId,std::array<long long,4>> counters;
 auto snapshotCounters=[&]() {
  counters.clear();
  for(const auto& p:s.profileStore.roster.profiles) counters[p.id]={p.statistics.revives,p.statistics.supports,p.statistics.guards,p.progress.campaignsCompleted};
 };
 snapshotCounters();
 for(int step=0;step<5000;step++) {
  const unsigned op=nextRand()%16;
  const bool latchBefore=s.legacyWritesSuppressed;
  bool rosterReplacing=false;
  if(op==0) {
   s.beginLevelRestore(); s.beginLoadoutRestore(); s.beginMasteryRestore();
  } else if(op==1) {
   const std::string pick=nextRand()%4==0?v1L:(nextRand()%3==0?corruptLevels:(nextRand()%2==0?goodLevels:std::string()));
   const auto before=s.levels;
   if(!s.restoreLevels(pick)) require(sameLevels(s.levels,before),"failed levels restore never clobbers state");
  } else if(op==2) {
   const auto beforeL=s.loadouts;
   const auto beforeM=s.mastery;
   const std::string pickL=nextRand()%3==0?corruptLoadouts:goodLoadouts;
   const std::string pickM=nextRand()%3==0?corruptMastery:goodMastery;
   if(!s.restoreLoadouts(pickL)) require(sameLoadouts(s.loadouts,beforeL),"failed loadouts restore never clobbers state");
   if(!s.restoreMastery(pickM)) require(sameMastery(s.mastery,beforeM),"failed mastery restore never clobbers state");
  } else if(op==3) {
   rosterReplacing=true;
   const std::string pick=nextRand()%3==0?poolRosterText:(nextRand()%2==0?std::string("garbage"):std::string());
   const std::string before=saveRoster(s.profileStore.roster);
   if(!s.restoreProfiles(pick)) require(saveRoster(s.profileStore.roster)==before,"failed roster restore never clobbers state");
  } else if(op==4) {
   const int slot=static_cast<int>(nextRand()%12);
   const unsigned pick=nextRand()%6;
   const ProfileId id=pick<4?poolIds[pick]:(pick==4?kInvalidProfileId:999999u);
   s.bindSlotProfile(slot,id);
  } else if(op==5) {
   s.unbindSlotProfile(static_cast<int>(nextRand()%12));
  } else if(op==6) {
   const unsigned pick=nextRand()%6;
   s.setHostProfile(pick<4?poolIds[pick]:(pick==4?kInvalidProfileId:999999u));
  } else if(op==7) {
   const std::uint64_t before=s.campaign.campaignId;
   s.assignFreshCampaignId(nextRand());
   if(before!=0) require(s.campaign.campaignId==before,"campaign id never changes once assigned");
   else require(s.campaign.campaignId!=0,"first campaign assign yields a nonzero id");
  } else if(op==8) {
   const unsigned presence=nextRand()%4095u+1u;
   if(nextRand()%5==0) s.recordRegionalVictory(BossId::GoldenChicken,presence);
   else s.recordRegionalVictory(kSeals[nextRand()%14],presence);
  } else if(op==9) {
   const unsigned presence=nextRand()%4095u+1u;
   if(nextRand()%2==0) s.recordOpeningVictory(presence); else s.recordSusanoVictory(presence);
  } else if(op==10) {
   const unsigned sub=static_cast<unsigned>(step)%3u;
   if(sub==0) { (void)prepareMigration(prefs,commit); }
   else if(sub==1) {
    const auto outcome=commitMigration(prefs,commit);
    if(outcome==MigrationOutcome::Committed) require(verifyMigrationResult(prefs.get(kProfilePrefsRosterKey),prefs.get(kProfilePrefsAppliedKey),prefs.contains(kProfilePrefsJournalKey),commit),"a committed migration verifies");
   } else { (void)recoverMigration(prefs); }
  } else if(op==11) {
   if(!s.regional.has_value()) {
    if(s.startRegionalFight(kSeals[nextRand()%14],0xFFFu)) s.regionalCinematicDoneThisFight=true;
   } else {
    auto& arena=s.regional->arena();
    for(int k=0;k<3;k++) {
     const std::size_t slot=nextRand()%12;
     arena.reviveCompletions[slot]+=1+static_cast<int>(nextRand()%3);
     arena.cureCompletions[slot]+=1+static_cast<int>(nextRand()%3);
     arena.guardBlocks[slot]+=1+static_cast<int>(nextRand()%3);
    }
    s.observeParticipationCredit();
    for(auto& p:arena.players) p.health=0;
    int qt=0; for(;qt<50 && s.regional.has_value();qt++) s.stepRegionalFight(idleInputs(),0xFFFu);
    require(!s.regional.has_value(),"a wiped regional fight ends");
   }
  } else if(op==12) {
   rosterReplacing=true;
   const SessionSnapshot snap=takeSnapshot(s);
   require(restoreSnapshot(s,snap),"snapshot restore succeeds");
   require(saveRoster(s.profileStore.roster)==snap.roster,"snapshot restore preserves the roster bytes");
   require(s.saveCampaignText()==snap.campaign,"snapshot restore preserves the campaign bytes");
   require(s.saveCreditLogText()==snap.log,"snapshot restore preserves the log bytes");
  } else if(op==13) {
   const unsigned pool=nextRand()%6;
   const std::uint64_t eventId=pool<3?1001ull+pool:1000000ull+static_cast<std::uint64_t>(step);
   (void)s.grantCredit(static_cast<int>(nextRand()%12),kKinds[nextRand()%4],static_cast<int>(nextRand()%19)-1,eventId,nextRand()%2==0);
  } else if(op==14) {
   s.flushSlotsToProfiles();
   (void)s.deriveSlotsFromProfiles();
  } else {
   rosterReplacing=true;
   s.beginProfileRestore();
   s.beginCampaignRestore();
  }
  // Per-step invariants.
  require(validRoster(s.profileStore.roster),"adversarial: roster always valid");
  if(s.profileGoverned()) require(s.legacyWritesSuppressed,"adversarial: governed implies suppressed");
  require(s.saveLevelsText().empty()==s.legacyWritesSuppressed,"adversarial: levels save honors the latch");
  require(s.saveLoadoutsText().empty()==s.legacyWritesSuppressed,"adversarial: loadouts save honors the latch");
  require(s.saveMasteryText().empty()==s.legacyWritesSuppressed,"adversarial: mastery save honors the latch");
  if(latchBefore && !s.legacyWritesSuppressed) require(op==0 || op==12,"adversarial: the latch clears only via a begin-restore op");
  if(s.hostProfileId!=kInvalidProfileId) {
   bool bound=false;
   for(int i=0;i<12;i++) if(s.slotBindings.slot[static_cast<std::size_t>(i)]==s.hostProfileId) bound=true;
   require(bound,"adversarial: the host is bound or invalid");
  }
  if(!rosterReplacing) {
   for(const auto& p:s.profileStore.roster.profiles) {
    const auto it=counters.find(p.id);
    if(it!=counters.end()) {
     require(p.statistics.revives>=it->second[0] && p.statistics.supports>=it->second[1] && p.statistics.guards>=it->second[2] && p.progress.campaignsCompleted>=it->second[3],"adversarial: counters monotonic within an epoch");
    }
   }
  }
  snapshotCounters();
  if(step%500==499) {
   require(logHasNoDuplicates(s.creditLog),"adversarial: credit log has no duplicates");
   CharacterRoster rt; require(loadRoster(saveRoster(s.profileStore.roster),rt) && saveRoster(rt)==saveRoster(s.profileStore.roster),"adversarial: roster canonicality");
   CreditLog lt; require(loadCreditLog(s.saveCreditLogText(),lt) && saveCreditLog(lt)==s.saveCreditLogText(),"adversarial: log canonicality");
   if(!s.saveCampaignText().empty()) { CampaignSave ct; require(loadCampaign(s.saveCampaignText(),ct) && saveCampaign(ct)==s.saveCampaignText(),"adversarial: campaign canonicality"); }
   if(prefs.contains(kProfilePrefsJournalKey)) { MigrationJournal j; require(loadJournal(prefs.get(kProfilePrefsJournalKey),j),"adversarial: stored journal always parses"); }
   if(prefs.contains(kProfilePrefsAppliedKey)) { std::vector<std::uint64_t> a; require(loadAppliedLog(prefs.get(kProfilePrefsAppliedKey),a),"adversarial: stored applied log always parses"); }
   if(prefs.contains(kProfilePrefsRosterKey)) { CharacterRoster r; require(loadRoster(prefs.get(kProfilePrefsRosterKey),r),"adversarial: stored roster always parses"); }
  }
 }
}

// ---- 5. Interruption at every step boundary ----
struct ScriptState {
 ProfileStore store;
 Session s;
 ProfileId a{kInvalidProfileId},b{kInvalidProfileId};
};
std::string scriptDigest(ScriptState& st) {
 std::string d=saveRoster(st.s.profileStore.roster);
 d+='\x1f'; d+=st.s.saveCampaignText();
 d+='\x1f'; d+=st.s.saveCreditLogText();
 d+='\x1f'; d+=st.s.saveLevelsText();
 d+='\x1f'; d+=st.s.saveLoadoutsText();
 d+='\x1f'; d+=st.s.saveMasteryText();
 d+='\x1f'; d+=std::to_string(st.s.hostProfileId);
 d+='\x1f'; d+=std::to_string(st.s.hostSlot);
 for(int i=0;i<12;i++) { d+='\x1f'; d+=std::to_string(st.s.slotBindings.slot[static_cast<std::size_t>(i)]); }
 return d;
}
void scriptOp(ScriptState& st,int op) {
 switch(op) {
  case 0: require(storeCreateProfile(st.store,0,"A",st.a),"script create A"); break;
  case 1: require(storeCreateProfile(st.store,1,"B",st.b),"script create B"); break;
  case 2: storeConfirmCommitted(st.store); break;
  case 3: st.s.beginProfileRestore(); require(st.s.restoreProfiles(storeSave(st.store)),"script roster restore"); break;
  case 4: st.s.beginCampaignRestore(); st.s.assignFreshCampaignId(123456789ull); break;
  case 5: require(st.s.bindSlotProfile(0,st.a),"script bind 0"); break;
  case 6: require(st.s.bindSlotProfile(1,st.b),"script bind 1"); break;
  case 7: require(st.s.setHostProfile(st.b),"script set host"); break;
  case 8: st.s.recordRegionalVictory(BossId::KettleWarden,0x3); break;
  case 9: st.s.recordOpeningVictory(0x3); break;
  case 10: st.s.recordRegionalVictory(BossId::GoldenChicken,0x3); break;
  case 11: st.s.recordSusanoVictory(0x3); st.s.flushSlotsToProfiles(); break;
  default: break;
 }
}
void interruptBoundary(ScriptState& st,int afterOp) {
 if(afterOp<3) {
  // Store phase: round-trip the store through its record text.
  ProfileStore fresh;
  require(storeRestore(fresh,storeSave(st.store)),"boundary store round-trip");
  st.store=fresh;
 } else {
  // Session phase: full snapshot save + restore + re-bind.
  const SessionSnapshot snap=takeSnapshot(st.s);
  require(restoreSnapshot(st.s,snap),"boundary session round-trip");
 }
}
std::string runScript(bool interrupt) {
 ScriptState st;
 for(int op=0;op<12;op++) {
  scriptOp(st,op);
  if(interrupt && op<11) interruptBoundary(st,op);
 }
 return scriptDigest(st);
}
void testInterruptionBoundaries() {
 const std::string control=runScript(false);
 const std::string interrupted=runScript(true);
 if(control!=interrupted) {
  std::cerr<<"CONTROL:\n"<<control<<"\nINTERRUPTED:\n"<<interrupted<<"\n";
 }
 require(control==interrupted,"a save+restore at every step boundary leaves the final state identical to the uninterrupted run");
}

// ---- 6. Repeated actions ----
void testRepeatedActions() {
 Session s; ProfileId ids[12]={};
 governN(s,2,ids);
 s.recordRegionalVictory(BossId::KettleWarden,0x3);
 // Double-save: identical bytes.
 require(saveRoster(s.profileStore.roster)==saveRoster(s.profileStore.roster),"double roster save identical");
 require(s.saveCampaignText()==s.saveCampaignText(),"double campaign save identical");
 require(s.saveCreditLogText()==s.saveCreditLogText(),"double log save identical");
 require(s.saveLevelsText()==s.saveLevelsText() && s.saveLevelsText().empty(),"double suppressed levels save identical (empty)");
 // Double-restore: idempotent.
 {
  const std::string rosterText=saveRoster(s.profileStore.roster);
  const std::string campaignText=s.saveCampaignText();
  const std::string logText=s.saveCreditLogText();
  Session t;
  t.beginProfileRestore();
  require(t.restoreProfiles(rosterText),"first roster restore");
  t.beginCampaignRestore();
  require(t.restoreCampaign(campaignText),"first campaign restore");
  require(t.restoreCreditLog(logText),"first log restore");
  const std::string r1=saveRoster(t.profileStore.roster),c1=t.saveCampaignText(),l1=t.saveCreditLogText();
  t.beginProfileRestore();
  require(t.restoreProfiles(rosterText),"second roster restore");
  t.beginCampaignRestore();
  require(t.restoreCampaign(campaignText),"second campaign restore");
  require(t.restoreCreditLog(logText),"second log restore");
  require(saveRoster(t.profileStore.roster)==r1 && t.saveCampaignText()==c1 && t.saveCreditLogText()==l1,"double restore idempotent");
 }
 // Double-bind: refused, state unchanged; unbind is idempotent.
 {
  Session t; ProfileId tIds[12]={};
  governN(t,2,tIds);
  const auto before=t.slotBindings.slot;
  require(!t.bindSlotProfile(0,tIds[0]),"re-binding the same slot+id is refused");
  require(t.slotBindings.slot==before,"refused re-bind changes nothing");
  require(!t.bindSlotProfile(1,tIds[0]),"binding one id to two slots is refused");
  require(t.slotBindings.slot==before,"refused duplicate bind changes nothing");
  t.unbindSlotProfile(0);
  require(t.slotBindings.slot[0]==kInvalidProfileId,"unbind clears the slot");
  t.unbindSlotProfile(0);
  require(t.slotBindings.slot[0]==kInvalidProfileId,"double unbind is a no-op");
  require(t.bindSlotProfile(0,tIds[0]),"re-bind after unbind succeeds");
 }
 // Double-confirm: the watermark never moves backward or twice.
 {
  ProfileStore store; ProfileId id=0;
  require(storeCreateProfile(store,0,"A",id),"double-confirm create");
  storeConfirmCommitted(store);
  const ProfileId mark=store.committedNextId;
  storeConfirmCommitted(store);
  require(store.committedNextId==mark,"double confirm leaves the watermark");
 }
 // Double-victory, same ordinal: AlreadyApplied, stats frozen.
 {
  ProfileStore store; ProfileId id=0;
  require(storeCreateProfile(store,0,"A",id),"double-apply create");
  storeConfirmCommitted(store);
  std::vector<std::uint64_t> applied;
  CreditEvent event; event.eventId=777; event.profileId=id; event.kind=CreditKind::Revive; event.bossId=3; event.campaignCompleted=false;
  require(applyCredit(store,event,applied)==CreditResult::Applied,"first apply applies");
  const auto* p=findProfile(store.roster,id);
  require(p!=nullptr && p->statistics.revives==1 && (p->progress.bossCredits&8u)!=0,"first apply increments the revive counter and sets the boss bit");
  require(applyCredit(store,event,applied)==CreditResult::AlreadyApplied,"replay is AlreadyApplied");
  require(findProfile(store.roster,id)->statistics.revives==1,"replay changes no stats");
  require(applied.size()==1,"replay records no second event");
  CreditEvent zero; zero.eventId=0; zero.profileId=id; zero.kind=CreditKind::Damage; zero.bossId=3; zero.campaignCompleted=false;
  require(applyCredit(store,zero,applied)==CreditResult::Rejected,"zero event id rejected");
 }
 // Double begin-restore + double flush: idempotent.
 {
  Session t; ProfileId tIds[12]={};
  governN(t,2,tIds);
  const std::string r0=saveRoster(t.profileStore.roster);
  t.flushSlotsToProfiles();
  require(saveRoster(t.profileStore.roster)==r0,"first flush preserves the roster");
  t.flushSlotsToProfiles();
  require(saveRoster(t.profileStore.roster)==r0,"second flush preserves the roster");
  Session u;
  u.beginLevelRestore(); u.beginLevelRestore();
  require(sameLevels(u.levels,std::array<CharacterLevel,12>{}),"double begin-restore leaves defaults");
  require(!u.legacyWritesSuppressed,"double begin-restore leaves the latch clear");
 }
}
} // namespace
int main() {
 testMigrationExtension();
 testJournalRecovery();
 testTornCreditLog();
 testAdversarialV2();
 testInterruptionBoundaries();
 testRepeatedActions();
 std::cout<<"save_integrity checks="<<checks<<" PASS\n";
 return 0;
}

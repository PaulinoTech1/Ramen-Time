#include "gameplay/save_migration.h"
#include "gameplay/boss_registry.h"
#include "gameplay/session.h"
#include <cstdlib>
#include <iostream>
#include <map>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"save_migration assertion failed: "<<why<<'\n'; std::exit(1); } }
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
bool sameMastery(const TechniqueMastery& a,const TechniqueMastery& b) { return a.xp==b.xp; }
// A legacy party with real, non-default progression in every slot.
struct LegacyFixture {
 std::array<CharacterLevel,12> levels{};
 std::array<PlayerLoadout,12> loadouts{};
 std::array<TechniqueMastery,12> mastery{};
 std::string levelsText,loadoutsText,masteryText;
};
LegacyFixture makeFixture() {
 LegacyFixture f;
 f.levels[0].level=5; f.levels[0].xp=120; f.levels[0].attributes={{2,1,1,0,0,0,0}}; f.levels[0].bossWins=3; f.levels[0].repeatWins=1;
 f.levels[1].level=3; f.levels[1].xp=50; f.levels[1].attributes={{1,1,0,0,0,0,0}}; f.levels[1].bossWins=1; f.levels[1].repeatWins=0;
 f.levels[2].level=1;
 f.levels[3].level=50; f.levels[3].xp=4900; f.levels[3].attributes={{20,20,9,0,0,0,0}}; f.levels[3].bossWins=12; f.levels[3].repeatWins=5;
 for(int i=0;i<4;i++) f.loadouts[static_cast<std::size_t>(i)]=startingLoadout();
 grantIngredient(f.loadouts[0],"chashu");
 grantTechnique(f.loadouts[3],"wok_hei");
 f.mastery[0].xp={{150,75,0,0,0,0,0,0,0,0,0,0,0}};
 for(int i=0;i<13;i++) f.mastery[1].xp[static_cast<std::size_t>(i)]=10;
 for(int i=0;i<13;i++) f.mastery[3].xp[static_cast<std::size_t>(i)]=150;
 f.levelsText=saveLevels(f.levels);
 f.loadoutsText=saveLoadouts(f.loadouts);
 f.masteryText=saveMastery(f.mastery);
 return f;
}
// Rebuild a hashed record (magic + version + mealHash) over a tampered
// payload, so the rejection under test exercises field validation
// rather than the hash check.
std::string rehashed(const std::string& magicVersion,const std::string& payload) {
 return magicVersion+" "+std::to_string(mealHash(payload))+"\n"+payload;
}
std::string payloadOf(const std::string& record) { return record.substr(record.find('\n')+1); }
std::string headerOf(const std::string& record) {
 const auto sp=record.find(' ');
 return record.substr(0,record.find(' ',sp+1));
}
// Replace token <index> in a single-line space-separated payload.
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
std::array<SlotConfirmation,12> confirmAll() {
 std::array<SlotConfirmation,12> c{};
 for(int i=0;i<4;i++) c[static_cast<std::size_t>(i)].confirmed=true;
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
} // namespace
int main() {
 // Section 1: record classification.
 require(recordMagic("RTLEVEL 1 123\nabc")=="RTLEVEL","magic token");
 require(recordMagic("RTPROFILE")=="RTPROFILE","magic whole text");
 require(recordMagic("")=="","magic empty");
 require(recordMagic("RTBOSS 1\n")=="RTBOSS","magic newline");
 static constexpr const char* kCampaign[]={
  "RTANTIQUARIAN","RTARENA","RTBANCROFT","RTBETTIN","RTBETTYS",
  "RTBLACKSTONE","RTBOSS","RTBROTH","RTCAMPAIGN","RTCAT","RTCHAT",
  "RTCLOCK","RTCOMMON","RTCONVERGE","RTCOOK","RTCUST","RTDOMAIN",
  "RTFORTUNE","RTGEAR","RTGREENHILL","RTHISTEGG","RTHISTMAP","RTHISTNPC",
  "RTMEAL","RTMECH","RTMISSIN","RTMISSRAMEN","RTNPC","RTNPCMEM",
  "RTOPEN","RTPROGRESS","RTQUEST","RTSBNPC","RTSOLO","RTSTORY",
  "RTSTUGGLE","RTTECHNO","RTTOTALITY","RTTURTLE","RTUNION",
  "RTWEATHER","RTWINTER","RTWORLD"};
 for(const char* m:kCampaign) require(recordOwner(m)==SaveRecordOwner::Campaign,"campaign-owned magic");
 require(recordOwner("RTPROFILE")==SaveRecordOwner::Profile,"profile-owned magic");
 require(recordOwner("RTLEVEL")==SaveRecordOwner::LegacyPersonal,"legacy levels");
 require(recordOwner("RTLOADOUT")==SaveRecordOwner::LegacyPersonal,"legacy loadouts");
 require(recordOwner("RTMASTERY")==SaveRecordOwner::LegacyPersonal,"legacy mastery");
 require(recordOwner("RTBACKUP")==SaveRecordOwner::Migration,"migration backup");
 require(recordOwner("RTJOURNAL")==SaveRecordOwner::Migration,"migration journal");
 require(recordOwner("RTAPPLIED")==SaveRecordOwner::Migration,"migration applied log");
 require(recordOwner("RTNOPE")==SaveRecordOwner::Unknown,"unknown magic");
 require(recordOwner("")==SaveRecordOwner::Unknown,"unknown empty");
 require(recordOwner("rtlevel")==SaveRecordOwner::Unknown,"unknown case");
 require(recordOwner(recordMagic(makeFixture().levelsText))==SaveRecordOwner::LegacyPersonal,"classify real levels record");
 require(recordOwner(recordMagic(saveRoster(CharacterRoster{})))==SaveRecordOwner::Profile,"classify real roster record");

 // Section 2: ProfileStore and the M-4 watermark.
 {
  ProfileStore store;
  require(store.roster.profiles.empty() && store.committedNextId==1,"fresh store");
  require(!storeIsCommitted(store,1),"fresh id not committed");
  ProfileId a=kInvalidProfileId;
  require(storeCreateProfile(store,0,"June",a) && a==1,"store create A");
  require(!storeIsCommitted(store,a),"new id pending");
  ActiveProfiles active;
  require(!activateProfile(store,active,a,false),"pending id cannot activate");
  std::vector<std::uint64_t> applied;
  require(applyCredit(store,CreditEvent{7,a,CreditKind::Damage,0,false},applied)==CreditResult::Rejected,"pending id cannot accrue credit");
  storeConfirmCommitted(store);
  require(storeIsCommitted(store,a),"confirmed id committed");
  require(activateProfile(store,active,a,false),"committed id activates");
  const std::string textA=storeSave(store);
  ProfileId b=kInvalidProfileId;
  require(storeCreateProfile(store,1,"Theo",b) && b==2,"store create B pending");
  require(storeRestore(store,textA),"restore rewinds to A");
  require(store.roster.profiles.size()==1 && findProfile(store.roster,b)==nullptr,"pending B forgotten by restore");
  require(store.committedNextId==2 && store.roster.nextId==2,"restore rewinds watermark with roster");
  ProfileId c=kInvalidProfileId;
  require(storeCreateProfile(store,2,"Wren",c) && c==2,"rewound id safely reused");
  require(!storeIsCommitted(store,c),"reused id born pending");
  require(!activateProfile(store,active,c,false),"reused pending id cannot activate");
  storeConfirmCommitted(store);
  require(storeIsCommitted(store,c) && findProfile(store.roster,c)->displayName=="Wren","reused id committed as the new character");
  // Raw roster mutation (bypassing the store API) still births a
  // pending id: the gate is structural, not procedural.
  ProfileId d=kInvalidProfileId;
  require(createProfile(store.roster,3,"Sol",d),"raw create");
  require(!storeIsCommitted(store,d),"raw-created id pending");
  require(!activateProfile(store,active,d,false),"raw-created id gated");
  storeConfirmCommitted(store);
  require(storeIsCommitted(store,d),"raw-created id committed by watermark");
  // Transactional restore: garbage leaves the store untouched.
  const std::string before=storeSave(store);
  require(!storeRestore(store,"garbage"),"garbage restore rejected");
  require(storeSave(store)==before,"garbage restore leaves store untouched");
  require(!storeRestore(store,"RTPROFILE 1 0\n"),"bad-hash restore rejected");
  require(storeSave(store)==before,"bad-hash restore leaves store untouched");
  storeReset(store);
  require(store.roster.profiles.empty() && store.committedNextId==1 && store.roster.nextId==1,"store reset");
  // Deletion removes usability: a deleted id is gone, never reused.
  ProfileStore store2;
  ProfileId e=kInvalidProfileId;
  require(storeCreateProfile(store2,0,"June",e),"store2 create");
  storeConfirmCommitted(store2);
  require(storeIsCommitted(store2,e),"store2 committed");
  require(removeProfile(store2.roster,e,true),"store2 delete confirmed");
  require(!storeIsCommitted(store2,e),"deleted id unusable");
  require(!activateProfile(store2,active,e,false),"deleted id cannot activate");
  ProfileId f=kInvalidProfileId;
  require(storeCreateProfile(store2,0,"June",f) && f==2,"deleted id never reused");
 }

 // Section 3: activation.
 {
  ProfileStore store;
  for(int i=0;i<3;i++) { ProfileId id=kInvalidProfileId; require(storeCreateProfile(store,i,"P"+std::to_string(i),id),"activation fixture create"); }
  storeConfirmCommitted(store);
  ActiveProfiles active;
  require(activateProfile(store,active,1,false),"activate 1 host");
  require(activateProfile(store,active,2,true),"activate 2 guest");
  require(activateProfile(store,active,3,true),"activate 3 guest");
  require(!activateProfile(store,active,2,false),"duplicate activation refused");
  require(!activateProfile(store,active,99,false),"unknown activation refused");
  require(isProfileActive(active,2) && !isProfileActive(active,99),"isProfileActive");
  require(validActiveProfiles(store,active),"valid active set");
  require(deactivateProfile(active,2),"deactivate middle");
  require(!isProfileActive(active,2) && active.count==2,"deactivate compacts");
  require(activateProfile(store,active,2,false),"reactivate after deactivate");
  require(!deactivateProfile(active,99),"deactivate unknown refused");
  require(active.guest[0]==false && active.guest[2]==false,"guest flags preserved");
  // Cap: 12 active, the 13th refused.
  ProfileStore big;
  for(int i=0;i<13;i++) { ProfileId id=kInvalidProfileId; require(storeCreateProfile(big,i%kCharacterTemplateCount,"P"+std::to_string(i),id),"cap fixture create"); }
  storeConfirmCommitted(big);
  ActiveProfiles full;
  for(int i=1;i<=12;i++) require(activateProfile(big,full,static_cast<ProfileId>(i),false),"cap fill");
  require(!activateProfile(big,full,13,false),"13th activation refused");
  require(full.count==12 && validActiveProfiles(big,full),"cap set valid");
  // A restore can invalidate a previously-valid set (fail closed:
  // callers re-validate after every restore).
  ProfileStore store3;
  ProfileId g=kInvalidProfileId,h=kInvalidProfileId;
  require(storeCreateProfile(store3,0,"June",g),"rewind fixture g");
  storeConfirmCommitted(store3);
  const std::string textG=storeSave(store3);
  require(storeCreateProfile(store3,1,"Theo",h),"rewind fixture h");
  storeConfirmCommitted(store3);
  ActiveProfiles active3;
  require(activateProfile(store3,active3,g,false) && activateProfile(store3,active3,h,false),"rewind fixture activate");
  require(validActiveProfiles(store3,active3),"rewind fixture valid");
  require(storeRestore(store3,textG),"rewind restore");
  require(!validActiveProfiles(store3,active3),"restore invalidates stale active set");
  // Tail-past-count must be empty.
  ActiveProfiles poked;
  poked.count=1; poked.ids[0]=1; poked.ids[1]=2;
  require(!validActiveProfiles(store,poked),"nonempty tail invalid");
  poked.ids[1]=kInvalidProfileId;
  require(validActiveProfiles(store,poked),"clean tail valid");
 }

 // Section 4: participation credit.
 {
  ProfileStore store;
  ProfileId p=kInvalidProfileId;
  require(storeCreateProfile(store,0,"June",p),"credit fixture");
  storeConfirmCommitted(store);
  std::vector<std::uint64_t> applied;
  require(applyCredit(store,CreditEvent{1,p,CreditKind::Damage,0,false},applied)==CreditResult::Applied,"damage credit");
  require(findProfile(store.roster,p)->progress.bossCredits==1u,"damage sets boss bit 0");
  require(applyCredit(store,CreditEvent{2,p,CreditKind::Support,1,false},applied)==CreditResult::Applied,"support credit");
  require(findProfile(store.roster,p)->progress.bossCredits==3u,"support counts for boss credit");
  require(applyCredit(store,CreditEvent{3,p,CreditKind::Guard,2,false},applied)==CreditResult::Applied,"guard credit");
  require(findProfile(store.roster,p)->progress.bossCredits==7u,"guard counts for boss credit");
  require(applyCredit(store,CreditEvent{4,p,CreditKind::Revive,-1,false},applied)==CreditResult::Applied,"revive credit");
  require(findProfile(store.roster,p)->statistics.revives==1,"revive increments");
  require(findProfile(store.roster,p)->progress.bossCredits==7u,"revive without boss sets no bit");
  require(applyCredit(store,CreditEvent{5,p,CreditKind::Revive,3,false},applied)==CreditResult::Applied,"revive in boss fight");
  require(findProfile(store.roster,p)->statistics.revives==2,"revive counts");
  require(findProfile(store.roster,p)->progress.bossCredits==15u,"revive in boss fight sets bit");
  require(applyCredit(store,CreditEvent{1,p,CreditKind::Damage,0,false},applied)==CreditResult::AlreadyApplied,"replay is a no-op");
  require(findProfile(store.roster,p)->progress.bossCredits==15u && findProfile(store.roster,p)->statistics.revives==2,"replay changes nothing");
  require(applyCredit(store,CreditEvent{2,p,CreditKind::Support,1,false},applied)==CreditResult::AlreadyApplied,"interleaved replay is a no-op");
  require(applyCredit(store,CreditEvent{0,p,CreditKind::Damage,0,false},applied)==CreditResult::Rejected,"zero event id rejected");
  require(applyCredit(store,CreditEvent{6,99,CreditKind::Damage,0,false},applied)==CreditResult::Rejected,"unknown profile rejected");
  require(applyCredit(store,CreditEvent{6,p,CreditKind::Damage,19,false},applied)==CreditResult::Rejected,"boss id 19 rejected");
  require(applyCredit(store,CreditEvent{6,p,CreditKind::Damage,-2,false},applied)==CreditResult::Rejected,"boss id -2 rejected");
  require(applyCredit(store,CreditEvent{6,p,static_cast<CreditKind>(99),0,false},applied)==CreditResult::Rejected,"bad kind rejected");
  require(applyCredit(store,CreditEvent{7,p,CreditKind::Damage,-1,true},applied)==CreditResult::Applied,"campaign completion credit");
  require(findProfile(store.roster,p)->progress.campaignsCompleted==1,"campaign completion counts");
  require(applyCredit(store,CreditEvent{7,p,CreditKind::Damage,-1,true},applied)==CreditResult::AlreadyApplied,"campaign replay is a no-op");
  require(findProfile(store.roster,p)->progress.campaignsCompleted==1,"campaign completion never double-counts");
  // Bounded counters saturate; the event is still recorded.
  findProfile(store.roster,p)->statistics.revives=100000;
  require(applyCredit(store,CreditEvent{8,p,CreditKind::Revive,-1,false},applied)==CreditResult::Applied,"saturated revive applies");
  require(findProfile(store.roster,p)->statistics.revives==100000,"revive counter saturates at the cap");
  require(applyCredit(store,CreditEvent{8,p,CreditKind::Revive,-1,false},applied)==CreditResult::AlreadyApplied,"saturated event recorded");
  require(validProfile(*findProfile(store.roster,p)),"profile stays valid after credit");
  // Guest activation does not gate credit: credit is per-profile.
  ActiveProfiles active;
  require(activateProfile(store,active,p,true),"guest activation");
  require(applyCredit(store,CreditEvent{9,p,CreditKind::Support,4,false},applied)==CreditResult::Applied,"guest accrues credit");
  require(findProfile(store.roster,p)->progress.bossCredits==31u,"guest boss bit set");
 }

 // Section 5: CampaignSave.
 {
  CampaignSave c{12345,0,12345};
  require(validCampaignSave(c),"migrated campaign valid");
  const std::string text=saveCampaign(c);
  CampaignSave loaded;
  require(loadCampaign(text,loaded),"campaign round-trip");
  require(loaded.campaignId==12345 && loaded.hostId==0 && loaded.migrationEventId==12345,"campaign fields round-trip");
  require(saveCampaign(loaded)==text,"campaign canonical");
  CampaignSave bad{0,0,0};
  require(!validCampaignSave(bad),"zero campaign id invalid");
  bad={5,0,6};
  require(!validCampaignSave(bad),"mismatched migration id invalid");
  bad={5,0,0};
  require(validCampaignSave(bad),"fresh campaign valid");
  bad={5,kMaxNextProfileId+1,0};
  require(!validCampaignSave(bad),"oversized host id invalid");
  const std::string payload=payloadOf(text);
  require(!loadCampaign(rehashed("RTCAMPAIGN 2",payload),loaded),"campaign bad version");
  require(!loadCampaign(rehashed("RTCAMPAIGNX 1",payload),loaded),"campaign bad magic");
  require(!loadCampaign("RTCAMPAIGN 1 0\n"+payload,loaded),"campaign bad hash");
  require(!loadCampaign(rehashed("RTCAMPAIGN 1","012345 0 12345\n"),loaded),"campaign leading zero rejected");
  require(!loadCampaign(rehashed("RTCAMPAIGN 1","12345 0 12345 \n"),loaded),"campaign trailing space rejected");
  require(!loadCampaign(rehashed("RTCAMPAIGN 1","12345 0 12345\r\n"),loaded),"campaign CRLF rejected");
  require(!loadCampaign(rehashed("RTCAMPAIGN 1","12345 0 12345 9\n"),loaded),"campaign extra token rejected");
  require(!loadCampaign(rehashed("RTCAMPAIGN 1","12345 -1 12345\n"),loaded),"campaign negative host rejected");
  // Host designation is M-4 gated and never guessed.
  ProfileStore store;
  ProfileId host=kInvalidProfileId;
  require(storeCreateProfile(store,0,"June",host),"host fixture");
  CampaignSave campaign{777,0,777};
  require(!designateHost(store,campaign,host),"pending host refused");
  require(campaign.hostId==kInvalidProfileId,"host stays undesignated");
  require(!designateHost(store,campaign,99),"unknown host refused");
  storeConfirmCommitted(store);
  require(designateHost(store,campaign,host),"committed host designated");
  require(campaign.hostId==host,"host recorded");
  CampaignSave reloaded;
  require(loadCampaign(saveCampaign(campaign),reloaded) && reloaded.hostId==host,"designated host persists");
 }

 // Section 6: legacy identification.
 {
  const LegacyFixture f=makeFixture();
  require(validLevels(f.levels),"fixture levels valid");
  for(int i=0;i<4;i++) require(validLoadout(f.levels[static_cast<std::size_t>(i)],f.loadouts[static_cast<std::size_t>(i)]),"fixture loadout valid");
  for(int i=0;i<4;i++) require(validMastery(f.mastery[static_cast<std::size_t>(i)]),"fixture mastery valid");
  LegacySave legacy;
  require(identifyLegacySave(f.levelsText,f.loadoutsText,f.masteryText,legacy)==LegacyIdentify::Migratable,"fixture migratable");
  for(int i=0;i<4;i++) {
   require(sameLevel(legacy.levels[static_cast<std::size_t>(i)],f.levels[static_cast<std::size_t>(i)]),"legacy levels parsed");
   require(sameLoadout(legacy.loadouts[static_cast<std::size_t>(i)],f.loadouts[static_cast<std::size_t>(i)]),"legacy loadouts parsed");
   require(sameMastery(legacy.mastery[static_cast<std::size_t>(i)],f.mastery[static_cast<std::size_t>(i)]),"legacy mastery parsed");
  }
  require(legacy.hasMastery,"fixture has mastery");
  require(legacy.levelsText==f.levelsText && legacy.loadoutsText==f.loadoutsText && legacy.masteryText==f.masteryText,"legacy exact texts captured");
  LegacySave noMastery;
  require(identifyLegacySave(f.levelsText,f.loadoutsText,"",noMastery)==LegacyIdentify::Migratable,"absent mastery migratable");
  require(!noMastery.hasMastery && noMastery.masteryText.empty(),"absent mastery flagged");
  for(int i=0;i<4;i++) require(sameMastery(noMastery.mastery[static_cast<std::size_t>(i)],TechniqueMastery{}),"absent mastery all-zero");
  LegacySave none;
  require(identifyLegacySave("","",f.masteryText,none)==LegacyIdentify::NothingToMigrate,"mastery-only is nothing to migrate");
  require(identifyLegacySave("","","",none)==LegacyIdentify::NothingToMigrate,"empty is nothing to migrate");
  LegacySave sentinel;
  sentinel.levelsText="sentinel";
  require(identifyLegacySave(f.levelsText,"",f.masteryText,sentinel)==LegacyIdentify::Invalid,"levels-only invalid");
  require(sentinel.levelsText=="sentinel","failed identify leaves output untouched");
  require(identifyLegacySave("",f.loadoutsText,f.masteryText,sentinel)==LegacyIdentify::Invalid,"loadouts-only invalid");
  require(identifyLegacySave("RTLEVEL 1 0\n"+payloadOf(f.levelsText),f.loadoutsText,f.masteryText,sentinel)==LegacyIdentify::Invalid,"bad-hash levels invalid");
  require(identifyLegacySave(withPayloadToken(f.levelsText,0,"99"),f.loadoutsText,f.masteryText,sentinel)==LegacyIdentify::Invalid,"level-99 levels invalid");
  require(identifyLegacySave(f.levelsText,"RTLOADOUT 1 0\n"+payloadOf(f.loadoutsText),f.masteryText,sentinel)==LegacyIdentify::Invalid,"bad-hash loadouts invalid");
  require(identifyLegacySave(f.levelsText,withPayloadToken(f.loadoutsText,0,"99"),f.masteryText,sentinel)==LegacyIdentify::Invalid,"bowl-99 loadouts invalid");
  require(identifyLegacySave(f.levelsText,withPayloadToken(f.loadoutsText,14,"128"),f.masteryText,sentinel)==LegacyIdentify::Invalid,"oversized owned-bits loadouts invalid");
  std::string badMastery=f.masteryText;
  badMastery.replace(badMastery.find("150"),3,"151");
  require(identifyLegacySave(f.levelsText,f.loadoutsText,badMastery,sentinel)==LegacyIdentify::Invalid,"xp-151 mastery invalid");
  require(identifyLegacySave(f.levelsText,f.loadoutsText,"RTMASTERY 2\n",sentinel)==LegacyIdentify::Invalid,"bad-magic mastery invalid");
 }

 // Section 7: proposal.
 {
  const LegacyFixture f=makeFixture();
  MigrationProposal proposal;
  require(proposeMigration(f.levelsText,f.loadoutsText,f.masteryText,proposal),"proposal builds");
  static const char* kNames[]={"June","Theo","Wren","Sol"};
  for(int i=0;i<4;i++) {
   require(proposal.slots[static_cast<std::size_t>(i)].slot==i,"proposal slot");
   require(proposal.slots[static_cast<std::size_t>(i)].templateIndex==i,"proposal template");
   require(proposal.slots[static_cast<std::size_t>(i)].displayName==kNames[i],"proposal name");
  }
  LegacySave backup;
  require(loadBackup(proposal.backupText,backup),"proposal backup loads");
  require(backup.levelsText==f.levelsText && backup.loadoutsText==f.loadoutsText && backup.masteryText==f.masteryText,"backup holds exact legacy bytes");
  MigrationProposal rejected;
  require(!proposeMigration("garbage",f.loadoutsText,f.masteryText,rejected),"proposal rejects corrupt legacy");
  require(!proposeMigration("","",f.masteryText,rejected),"proposal rejects nothing-to-migrate");
 }

 // Section 8: confirmation.
 {
  const LegacyFixture f=makeFixture();
  MigrationProposal proposal;
  require(proposeMigration(f.levelsText,f.loadoutsText,f.masteryText,proposal),"confirm fixture proposal");
  CharacterRoster empty;
  MigrationCommit commit;
  require(confirmMigration(proposal,confirmAll(),empty,commit)==ConfirmResult::Ok,"confirm all");
  require(commit.assignedIds[0]==1 && commit.assignedIds[1]==2 && commit.assignedIds[2]==3 && commit.assignedIds[3]==4,"assigned ids sequential");
  require(commit.candidateRoster.nextId==5 && commit.candidateRoster.profiles.size()==4,"candidate roster grown");
  require(validRoster(commit.candidateRoster),"candidate roster valid");
  for(int i=0;i<4;i++) {
   const auto* p=findProfile(commit.candidateRoster,commit.assignedIds[static_cast<std::size_t>(i)]);
   require(p!=nullptr,"migrated profile exists");
   require(sameLevel(p->level,f.levels[static_cast<std::size_t>(i)]),"slot level copied verbatim");
   require(sameLoadout(p->loadout,f.loadouts[static_cast<std::size_t>(i)]),"slot loadout copied verbatim");
   require(sameMastery(p->mastery,f.mastery[static_cast<std::size_t>(i)]),"slot mastery copied verbatim");
   require(p->displayName==kCharacterTemplates[static_cast<std::size_t>(i)].name,"migrated name is the fixed identity");
   require(p->appearance.r==kCharacterTemplates[static_cast<std::size_t>(i)].r && p->appearance.g==kCharacterTemplates[static_cast<std::size_t>(i)].g && p->appearance.b==kCharacterTemplates[static_cast<std::size_t>(i)].b,"migrated appearance is the template");
   require(p->appearance.symbol==kCharacterTemplates[static_cast<std::size_t>(i)].symbol && p->appearance.silhouette==kCharacterTemplates[static_cast<std::size_t>(i)].silhouette,"migrated symbol/silhouette are the template");
   require(p->progress.achievements==0 && p->progress.campaignsCompleted==0 && p->progress.bossCredits==0,"no fabricated credits or achievements");
   require(p->statistics.sessions==0 && p->statistics.playTicks==0 && p->statistics.revives==0,"no fabricated statistics");
   require(p->preferences.hapticsEnabled && p->preferences.hapticIntensity==1.f && p->preferences.deadZone==0.2f,"default preferences");
  }
  // The key no-duplication pin: slot 0 won 3 bosses (a count, preserved)
  // but earns NO per-boss credit bits (never recorded per boss).
  require(findProfile(commit.candidateRoster,1)->level.bossWins==3,"boss win count preserved");
  require(findProfile(commit.candidateRoster,1)->progress.bossCredits==0,"boss win count never becomes per-boss credit");
  require(commit.eventId!=0 && (commit.eventId&1ull)==1ull,"event id nonzero and odd");
  require(commit.baseRosterText==saveRoster(empty),"base roster text captured");
  require(commit.backupText==proposal.backupText,"commit carries the proposal backup");
  MigrationJournal journal;
  require(loadJournal(commit.journalText,journal),"commit journal loads");
  require(journal.eventId==commit.eventId,"journal event id");
  require(journal.legacyHash==mealHash(commit.backupText),"journal legacy hash");
  require(journal.rosterHash==mealHash(commit.rosterText),"journal roster hash");
  require(journal.baseHash==mealHash(commit.baseRosterText),"journal base hash");
  require(journal.assignedIds==commit.assignedIds && journal.profileCount==4,"journal assignments");
  CharacterRoster loaded;
  require(loadRoster(commit.rosterText,loaded),"commit roster text loads");
  require(saveRoster(loaded)==commit.rosterText,"commit roster text canonical");
  // Determinism: same inputs, same bundle.
  MigrationCommit commit2;
  require(confirmMigration(proposal,confirmAll(),empty,commit2)==ConfirmResult::Ok,"confirm again");
  require(commit2.eventId==commit.eventId && commit2.rosterText==commit.rosterText && commit2.journalText==commit.journalText,"confirmation deterministic");
  // Subset: slots 0 and 2 only.
  std::array<SlotConfirmation,12> subset{};
  subset[0].confirmed=true; subset[2].confirmed=true;
  MigrationCommit partial;
  require(confirmMigration(proposal,subset,empty,partial)==ConfirmResult::Ok,"confirm subset");
  require(partial.assignedIds[0]==1 && partial.assignedIds[1]==0 && partial.assignedIds[2]==2 && partial.assignedIds[3]==0,"subset ids skip unconfirmed");
  require(partial.eventId!=commit.eventId,"subset is a different event");
  MigrationJournal partialJournal;
  require(loadJournal(partial.journalText,partialJournal) && partialJournal.profileCount==2,"subset journal count");
  // All skipped: nothing to migrate.
  std::array<SlotConfirmation,12> none{};
  MigrationCommit nothing;
  require(confirmMigration(proposal,none,empty,nothing)==ConfirmResult::NothingConfirmed,"all skipped is nothing confirmed");
  // Overrides.
  std::array<SlotConfirmation,12> overrides{};
  overrides[0].confirmed=true; overrides[0].templateIndex=5; overrides[0].displayName="Alex";
  overrides[1].confirmed=true; overrides[1].templateIndex=-1; overrides[1].displayName="";
  MigrationCommit overridden;
  require(confirmMigration(proposal,overrides,empty,overridden)==ConfirmResult::Ok,"overrides confirm");
  require(findProfile(overridden.candidateRoster,1)->displayName=="Alex","name override applied");
  require(findProfile(overridden.candidateRoster,1)->appearance.symbol==kCharacterTemplates[5].symbol,"template override applied");
  require(findProfile(overridden.candidateRoster,2)->displayName=="Theo","empty override keeps proposed name");
  require(overridden.eventId!=commit.eventId,"override is a different event");
  // Invalid overrides.
  std::array<SlotConfirmation,12> bad{};
  bad[0].confirmed=true; bad[0].templateIndex=12;
  require(confirmMigration(proposal,bad,empty,commit)==ConfirmResult::Invalid,"template 12 invalid");
  bad[0].templateIndex=-2;
  require(confirmMigration(proposal,bad,empty,commit)==ConfirmResult::Invalid,"template -2 invalid");
  bad[0].templateIndex=-1; bad[0].displayName=raw({0x41,0x01});
  require(confirmMigration(proposal,bad,empty,commit)==ConfirmResult::Invalid,"control-char name invalid");
  bad[0].displayName="abcdefghijklmnopqrstu";
  require(confirmMigration(proposal,bad,empty,commit)==ConfirmResult::Invalid,"21-code-point name invalid");
  // Cap: 31 existing + 2 confirmed refuses; +1 succeeds.
  CharacterRoster full31=rosterWith(31);
  require(confirmMigration(proposal,subset,full31,commit)==ConfirmResult::Invalid,"cap refuses overflow");
  std::array<SlotConfirmation,12> one{};
  one[0].confirmed=true;
  require(confirmMigration(proposal,one,full31,commit)==ConfirmResult::Ok,"cap allows filling to 32");
  require(commit.candidateRoster.profiles.size()==32,"roster filled to cap");
  // Id bound: nextId at INT64_MAX refuses creation.
  CharacterRoster bound;
  bound.nextId=kMaxNextProfileId;
  require(validRoster(bound),"bound roster valid");
  require(confirmMigration(proposal,one,bound,commit)==ConfirmResult::Invalid,"id bound refuses creation");
  // Assigned ids are unusable before commit (unknown to every store).
  ProfileStore store;
  require(!storeIsCommitted(store,commit.assignedIds[0]),"assigned id unknown before commit");
  ActiveProfiles active;
  require(!activateProfile(store,active,commit.assignedIds[0],false),"assigned id cannot activate before commit");
 }

 // Section 9: journal, backup, and applied-log formats.
 {
  MigrationJournal journal{999,11,22,33,{{5,0,7,0}},2};
  require(validJournal(journal),"journal valid");
  const std::string journalText=saveJournal(journal);
  MigrationJournal loaded;
  require(loadJournal(journalText,loaded),"journal round-trip");
  require(loaded.eventId==999 && loaded.legacyHash==11 && loaded.rosterHash==22 && loaded.baseHash==33 && loaded.profileCount==2,"journal fields round-trip");
  require(loaded.assignedIds==journal.assignedIds,"journal assignments round-trip");
  require(saveJournal(loaded)==journalText,"journal canonical");
  const std::string jpayload=payloadOf(journalText);
  require(!loadJournal(rehashed("RTJOURNAL 2",jpayload),loaded),"journal bad version");
  require(!loadJournal(rehashed("RTJOURNALX 1",jpayload),loaded),"journal bad magic");
  require(!loadJournal("RTJOURNAL 1 0\n"+jpayload,loaded),"journal bad hash");
  require(!loadJournal(rehashed("RTJOURNAL 1","0999 11 22 33 2\n0 5\n2 7\n"),loaded),"journal leading zero rejected");
  require(!loadJournal(rehashed("RTJOURNAL 1","999 11 22 33 2\n2 7\n0 5\n"),loaded),"journal out-of-order slots rejected");
  require(!loadJournal(rehashed("RTJOURNAL 1","999 11 22 33 2\n0 5\n0 7\n"),loaded),"journal duplicate slot rejected");
  require(!loadJournal(rehashed("RTJOURNAL 1","999 11 22 33 2\n0 5\n12 7\n"),loaded),"journal slot 12 rejected");
  require(!loadJournal(rehashed("RTJOURNAL 1","999 11 22 33 2\n0 0\n2 7\n"),loaded),"journal zero id rejected");
  require(!loadJournal(rehashed("RTJOURNAL 1","999 11 22 33 1\n0 5\n2 7\n"),loaded),"journal count mismatch rejected");
  require(!loadJournal(rehashed("RTJOURNAL 1","999 11 22 33 2\n0 5\n2 7\n9\n"),loaded),"journal trailing junk rejected");
  require(!loadJournal(rehashed("RTJOURNAL 1","999 11 22 33 2\r\n0 5\r\n2 7\r\n"),loaded),"journal CRLF rejected");
  require(!loadJournal(rehashed("RTJOURNAL 1","999 11 22 33 2\n0 9223372036854775807\n2 7\n"),loaded),"journal INT64_MAX id rejected");
  MigrationJournal badId{999,11,22,33,{{5,0,5,0}},2};
  require(!validJournal(badId),"journal duplicate ids invalid");
  badId.eventId=0;
  require(!validJournal(badId),"journal zero event invalid");
  // Backup.
  const LegacyFixture f=makeFixture();
  const std::string backupText=saveBackup(f.levelsText,f.loadoutsText,f.masteryText);
  LegacySave backup;
  require(loadBackup(backupText,backup),"backup round-trip");
  require(backup.levelsText==f.levelsText && backup.loadoutsText==f.loadoutsText && backup.masteryText==f.masteryText,"backup texts round-trip");
  require(saveBackup(backup.levelsText,backup.loadoutsText,backup.masteryText)==backupText,"backup canonical");
  const std::string bpayload=payloadOf(backupText);
  require(!loadBackup(rehashed("RTBACKUP 2",bpayload),backup),"backup bad version");
  require(!loadBackup("RTBACKUP 1 0\n"+bpayload,backup),"backup bad hash");
  const auto firstNl=bpayload.find('\n');
  require(!loadBackup(rehashed("RTBACKUP 1",bpayload.substr(0,bpayload.rfind('\n'))),backup),"backup missing final newline rejected");
  require(!loadBackup(rehashed("RTBACKUP 1",bpayload+"00\n"),backup),"backup four lines rejected");
  std::string oddHex=bpayload;
  oddHex.insert(firstNl,"0");
  require(!loadBackup(rehashed("RTBACKUP 1",oddHex),backup),"backup odd hex rejected");
  std::string badHex=bpayload;
  badHex[0]='z';
  require(!loadBackup(rehashed("RTBACKUP 1",badHex),backup),"backup non-hex rejected");
  std::string upperHex=bpayload;
  for(char& ch:upperHex) if(ch>='a' && ch<='f') ch=static_cast<char>(ch-'a'+'A');
  require(!loadBackup(rehashed("RTBACKUP 1",upperHex),backup),"backup uppercase hex rejected by canonicality");
  require(!loadBackup(saveBackup("garbage",f.loadoutsText,f.masteryText),backup),"backup with corrupt levels rejected");
  // Absent-mastery backup: the third line is empty.
  const std::string noMasteryBackup=saveBackup(f.levelsText,f.loadoutsText,"");
  LegacySave noMastery;
  require(loadBackup(noMasteryBackup,noMastery),"absent-mastery backup loads");
  require(!noMastery.hasMastery && noMastery.masteryText.empty(),"absent-mastery backup flagged");
  // Applied log.
  std::vector<std::uint64_t> ids;
  require(loadAppliedLog(saveAppliedLog({}),ids) && ids.empty(),"empty applied log is empty");
  require(loadAppliedLog(saveAppliedLog({5,9,13}),ids),"applied log round-trip");
  require(ids.size()==3 && ids[0]==5 && ids[1]==9 && ids[2]==13,"applied ids round-trip in order");
  require(saveAppliedLog(ids)==saveAppliedLog({5,9,13}),"applied log canonical");
  const std::string apayload=payloadOf(saveAppliedLog({5,9,13}));
  require(!loadAppliedLog(rehashed("RTAPPLIED 2",apayload),ids),"applied bad version");
  require(!loadAppliedLog("RTAPPLIED 1 0\n"+apayload,ids),"applied bad hash");
  require(!loadAppliedLog(rehashed("RTAPPLIED 1","5\n9\n5\n"),ids),"applied duplicate rejected");
  require(!loadAppliedLog(rehashed("RTAPPLIED 1","5\n0\n"),ids),"applied zero rejected");
  require(!loadAppliedLog(rehashed("RTAPPLIED 1","5\nx\n"),ids),"applied non-digit rejected");
  require(!loadAppliedLog(rehashed("RTAPPLIED 1","5\n\n9\n"),ids),"applied empty line rejected");
  require(!loadAppliedLog(rehashed("RTAPPLIED 1","5\n9"),ids),"applied missing trailing newline rejected");
  require(!loadAppliedLog(rehashed("RTAPPLIED 1","05\n9\n13\n"),ids),"applied leading zero rejected");
 }

 // Section 10: the journal/commit driver.
 {
  const LegacyFixture f=makeFixture();
  MigrationProposal proposal;
  require(proposeMigration(f.levelsText,f.loadoutsText,f.masteryText,proposal),"driver proposal");
  CharacterRoster empty;
  MigrationCommit commit;
  require(confirmMigration(proposal,confirmAll(),empty,commit)==ConfirmResult::Ok,"driver confirm");
  // Happy path.
  FakePrefs prefs;
  require(runMigration(prefs,commit)==MigrationOutcome::Committed,"happy path commits");
  require(prefs.putBatchCalls==2,"happy path uses exactly two atomic batches");
  require(prefs.get(kProfilePrefsRosterKey)==commit.rosterText,"committed roster text");
  require(!prefs.contains(kProfilePrefsJournalKey),"journal removed on commit");
  require(prefs.contains(kProfilePrefsBackupKey),"backup kept after commit");
  LegacySave keptBackup;
  require(loadBackup(prefs.get(kProfilePrefsBackupKey),keptBackup),"kept backup loads");
  require(keptBackup.levelsText==f.levelsText,"kept backup is the unchanged source");
  std::vector<std::uint64_t> applied;
  require(loadAppliedLog(prefs.get(kProfilePrefsAppliedKey),applied),"applied log loads");
  require(applied.size()==1 && applied[0]==commit.eventId,"applied log holds the event");
  // Idempotent replay: no writes, no duplicate profiles.
  require(runMigration(prefs,commit)==MigrationOutcome::AlreadyApplied,"replay is AlreadyApplied");
  require(prefs.putBatchCalls==2,"replay writes nothing");
  require(prefs.get(kProfilePrefsRosterKey)==commit.rosterText,"replay leaves the roster byte-identical");
  require(loadAppliedLog(prefs.get(kProfilePrefsAppliedKey),applied) && applied.size()==1,"replay adds no applied entry");
  // Crash after prepare: the second batch fails, the journal stays
  // prepared, recovery rolls back, and a re-run commits.
  FakePrefs crashed;
  crashed.failOnCall=2;
  require(runMigration(crashed,commit)==MigrationOutcome::StorageFailed,"crash after prepare fails the run");
  require(crashed.contains(kProfilePrefsJournalKey),"prepared journal survives the crash");
  require(crashed.contains(kProfilePrefsBackupKey),"backup survives the crash");
  require(!crashed.contains(kProfilePrefsRosterKey),"no roster written by the failed commit");
  require(!crashed.contains(kProfilePrefsAppliedKey),"no applied entry from the failed commit");
  require(recoverMigration(crashed)==RecoveryOutcome::RolledBack,"crash recovery rolls back");
  require(!crashed.contains(kProfilePrefsJournalKey),"rollback removes the journal");
  require(crashed.contains(kProfilePrefsBackupKey),"rollback keeps the inert backup");
  require(runMigration(crashed,commit)==MigrationOutcome::Committed,"re-run after rollback commits");
  require(crashed.get(kProfilePrefsRosterKey)==commit.rosterText,"re-run roster correct");
  // Crash during prepare: the first batch fails, nothing is written.
  FakePrefs crashedEarly;
  crashedEarly.failOnCall=1;
  require(runMigration(crashedEarly,commit)==MigrationOutcome::StorageFailed,"crash during prepare fails the run");
  require(!crashedEarly.contains(kProfilePrefsJournalKey) && !crashedEarly.contains(kProfilePrefsBackupKey),"failed prepare writes nothing");
  require(recoverMigration(crashedEarly)==RecoveryOutcome::NoJournal,"nothing to recover after failed prepare");
  require(runMigration(crashedEarly,commit)==MigrationOutcome::Committed,"re-run after failed prepare commits");
  // Commit without prepare is refused.
  FakePrefs unprepared;
  require(commitMigration(unprepared,commit)==MigrationOutcome::NotPrepared,"commit without prepare refused");
  require(unprepared.kv.empty(),"refused commit writes nothing");
  // Concurrent roster change between prepare and commit: the
  // compare-and-swap refuses, recovery rolls back, and a re-proposal
  // against the new roster commits with the user's profile intact.
  FakePrefs raced;
  require(prepareMigration(raced,commit)==MigrationOutcome::Prepared,"race prepare");
  ProfileStore userStore;
  ProfileId userId=kInvalidProfileId;
  require(storeCreateProfile(userStore,4,"Noor",userId),"concurrent user profile");
  storeConfirmCommitted(userStore);
  const std::string userRosterText=storeSave(userStore);
  require(raced.putBatch({{kProfilePrefsRosterKey,userRosterText}},{}),"concurrent writer commits a roster");
  require(commitMigration(raced,commit)==MigrationOutcome::RosterChanged,"concurrent change refused by compare-and-swap");
  require(raced.get(kProfilePrefsRosterKey)==userRosterText,"refused commit leaves the user roster untouched");
  require(recoverMigration(raced)==RecoveryOutcome::RolledBack,"race recovery rolls back");
  require(raced.get(kProfilePrefsRosterKey)==userRosterText,"rollback leaves the user roster untouched");
  CharacterRoster newBase;
  require(loadRoster(userRosterText,newBase),"re-proposal base loads");
  MigrationCommit commit2;
  require(confirmMigration(proposal,confirmAll(),newBase,commit2)==ConfirmResult::Ok,"re-proposal confirms against the new base");
  require(runMigration(raced,commit2)==MigrationOutcome::Committed,"re-proposal commits");
  CharacterRoster merged;
  require(loadRoster(raced.get(kProfilePrefsRosterKey),merged),"merged roster loads");
  require(merged.profiles.size()==5,"merged roster holds user + migrated profiles");
  require(findProfile(merged,userId)!=nullptr && findProfile(merged,userId)->displayName=="Noor","user profile intact after merge");
  // A foreign in-flight journal blocks a different migration.
  FakePrefs busy;
  require(prepareMigration(busy,commit)==MigrationOutcome::Prepared,"foreign prepare");
  LegacyFixture g=makeFixture();
  g.levels[0].bossWins=4;
  g.levelsText=saveLevels(g.levels);
  MigrationProposal proposalB;
  require(proposeMigration(g.levelsText,g.loadoutsText,g.masteryText,proposalB),"foreign proposal B");
  MigrationCommit commitB;
  require(confirmMigration(proposalB,confirmAll(),empty,commitB)==ConfirmResult::Ok,"foreign confirm B");
  require(commitB.eventId!=commit.eventId,"foreign migration is a different event");
  require(runMigration(busy,commitB)==MigrationOutcome::JournalInFlight,"foreign journal blocks");
  require(recoverMigration(busy)==RecoveryOutcome::RolledBack,"foreign recovery rolls back");
  require(runMigration(busy,commitB)==MigrationOutcome::Committed,"foreign migration commits after rollback");
  // Roll-forward: the roster already holds the candidate result.
  FakePrefs ahead;
  require(prepareMigration(ahead,commit)==MigrationOutcome::Prepared,"roll-forward prepare");
  require(ahead.putBatch({{kProfilePrefsRosterKey,commit.rosterText},{kProfilePrefsAppliedKey,saveAppliedLog({commit.eventId})}},{}),"exotic path writes roster + applied");
  require(recoverMigration(ahead)==RecoveryOutcome::RolledForward,"roll-forward completes bookkeeping");
  require(!ahead.contains(kProfilePrefsJournalKey),"roll-forward removes the journal");
  require(ahead.get(kProfilePrefsRosterKey)==commit.rosterText,"roll-forward keeps the roster");
  FakePrefs aheadNoLog;
  require(prepareMigration(aheadNoLog,commit)==MigrationOutcome::Prepared,"roll-forward-no-log prepare");
  require(aheadNoLog.putBatch({{kProfilePrefsRosterKey,commit.rosterText}},{}),"exotic path writes roster only");
  require(recoverMigration(aheadNoLog)==RecoveryOutcome::RolledForward,"roll-forward appends the applied entry");
  require(loadAppliedLog(aheadNoLog.get(kProfilePrefsAppliedKey),applied) && applied.size()==1 && applied[0]==commit.eventId,"roll-forward applied log completed");
  // Inconsistent: the applied log claims an event the roster does not show.
  FakePrefs inconsistent;
  require(prepareMigration(inconsistent,commit)==MigrationOutcome::Prepared,"inconsistent prepare");
  require(inconsistent.putBatch({{kProfilePrefsAppliedKey,saveAppliedLog({commit.eventId})},{kProfilePrefsRosterKey,emptyRosterRecord()}},{}),"inconsistent store built");
  require(recoverMigration(inconsistent)==RecoveryOutcome::Inconsistent,"contradictory store fails closed");
  require(inconsistent.contains(kProfilePrefsJournalKey),"inconsistent recovery touches nothing");
  require(inconsistent.get(kProfilePrefsRosterKey)==emptyRosterRecord(),"inconsistent recovery leaves the roster");
  // Corrupt journal fails closed everywhere.
  FakePrefs corruptJournal;
  require(corruptJournal.putBatch({{kProfilePrefsJournalKey,"garbage"}},{}),"corrupt journal written");
  require(recoverMigration(corruptJournal)==RecoveryOutcome::CorruptJournal,"corrupt journal recovery fails closed");
  require(corruptJournal.get(kProfilePrefsJournalKey)=="garbage","corrupt journal untouched by recovery");
  require(runMigration(corruptJournal,commit)==MigrationOutcome::CorruptStore,"corrupt journal blocks a run");
  // Corrupt applied log blocks runs and poisons recovery adjudication.
  FakePrefs corruptApplied;
  require(corruptApplied.putBatch({{kProfilePrefsAppliedKey,"garbage"}},{}),"corrupt applied written");
  require(runMigration(corruptApplied,commit)==MigrationOutcome::CorruptStore,"corrupt applied blocks a run");
  FakePrefs corruptAppliedRecovery;
  require(prepareMigration(corruptAppliedRecovery,commit)==MigrationOutcome::Prepared,"corrupt-applied recovery prepare");
  require(corruptAppliedRecovery.putBatch({{kProfilePrefsAppliedKey,"garbage"}},{}),"applied log corrupted after prepare");
  require(recoverMigration(corruptAppliedRecovery)==RecoveryOutcome::Inconsistent,"corrupt applied poisons recovery");
  // A corrupt backup does not block rollback: the originals are
  // untouched in the campaign bundle, so nothing is lost.
  FakePrefs corruptBackup;
  require(prepareMigration(corruptBackup,commit)==MigrationOutcome::Prepared,"corrupt-backup prepare");
  require(corruptBackup.putBatch({{kProfilePrefsBackupKey,"garbage"}},{}),"backup corrupted after prepare");
  require(recoverMigration(corruptBackup)==RecoveryOutcome::RolledBack,"corrupt backup still rolls back");
  require(!corruptBackup.contains(kProfilePrefsJournalKey),"rollback removes the journal despite the corrupt backup");
  // A corrupt roster blocks the compare-and-swap pre-check.
  FakePrefs corruptRoster;
  require(corruptRoster.putBatch({{kProfilePrefsRosterKey,"garbage"}},{}),"corrupt roster written");
  require(runMigration(corruptRoster,commit)==MigrationOutcome::RosterChanged,"corrupt roster fails the pre-check");
  require(!corruptRoster.contains(kProfilePrefsJournalKey),"failed pre-check writes nothing");
  // Persistent storage failure: prepare fails, recovery finds nothing.
  FakePrefs dead;
  dead.failAll=true;
  require(runMigration(dead,commit)==MigrationOutcome::StorageFailed,"dead store fails the run");
  require(recoverMigration(dead)==RecoveryOutcome::NoJournal,"dead store has no journal");
  // Verify function, direct.
  require(verifyMigrationResult(commit.rosterText,saveAppliedLog({commit.eventId}),false,commit),"verify accepts the committed state");
  require(!verifyMigrationResult(emptyRosterRecord(),saveAppliedLog({commit.eventId}),false,commit),"verify rejects the wrong roster");
  require(!verifyMigrationResult(commit.rosterText,saveAppliedLog({}),false,commit),"verify rejects a missing applied entry");
  require(!verifyMigrationResult(commit.rosterText,saveAppliedLog({commit.eventId}),true,commit),"verify rejects a leftover journal");
  require(!verifyMigrationResult(commit.rosterText,"garbage",false,commit),"verify rejects a corrupt applied log");
  // Two sequential migrations share the applied log; replaying the
  // first after the second is still a no-op.
  FakePrefs sequential;
  require(runMigration(sequential,commit)==MigrationOutcome::Committed,"first sequential migration");
  CharacterRoster afterFirst;
  require(loadRoster(sequential.get(kProfilePrefsRosterKey),afterFirst),"first roster loads");
  MigrationCommit commitSecond;
  require(confirmMigration(proposalB,confirmAll(),afterFirst,commitSecond)==ConfirmResult::Ok,"second sequential confirm");
  require(runMigration(sequential,commitSecond)==MigrationOutcome::Committed,"second sequential migration");
  require(loadAppliedLog(sequential.get(kProfilePrefsAppliedKey),applied) && applied.size()==2,"applied log holds both events");
  CharacterRoster afterSecond;
  require(loadRoster(sequential.get(kProfilePrefsRosterKey),afterSecond) && afterSecond.profiles.size()==8,"second roster holds eight profiles");
  require(runMigration(sequential,commit)==MigrationOutcome::AlreadyApplied,"first replay after second is a no-op");
  // M-4 end to end: assigned ids are unusable until the roster is
  // restored into a store after the commit.
  FakePrefs endToEnd;
  require(runMigration(endToEnd,commit)==MigrationOutcome::Committed,"end-to-end commit");
  ProfileStore endStore;
  ActiveProfiles endActive;
  require(!activateProfile(endStore,endActive,commit.assignedIds[0],false),"assigned id unusable before restore");
  require(storeRestore(endStore,endToEnd.get(kProfilePrefsRosterKey)),"end-to-end restore");
  require(storeIsCommitted(endStore,commit.assignedIds[0]),"restored ids are committed");
  require(activateProfile(endStore,endActive,commit.assignedIds[0],false),"restored id activates");
  // The Java commit-ack path, modeled: create, save, commit, confirm.
  ProfileStore ackStore;
  ProfileId ackId=kInvalidProfileId;
  require(storeCreateProfile(ackStore,0,"June",ackId),"ack create");
  require(!storeIsCommitted(ackStore,ackId),"ack id pending before commit");
  FakePrefs ackPrefs;
  require(ackPrefs.putBatch({{kProfilePrefsRosterKey,storeSave(ackStore)}},{}),"ack prefs commit");
  storeConfirmCommitted(ackStore);
  require(storeIsCommitted(ackStore,ackId),"ack id committed after the ack");
 }

 // Section 11: legacy saves load byte-identically until migration runs.
 {
  const LegacyFixture f=makeFixture();
  std::array<CharacterLevel,12> levels{};
  std::array<PlayerLoadout,12> loadouts{};
  std::array<TechniqueMastery,12> mastery{};
  require(loadLevels(f.levelsText,levels),"legacy levels load");
  require(saveLevels(levels)==f.levelsText,"levels load/save byte-identical");
  require(loadLoadouts(f.loadoutsText,levels,loadouts),"legacy loadouts load");
  require(saveLoadouts(loadouts)==f.loadoutsText,"loadouts load/save byte-identical");
  require(loadMastery(f.masteryText,mastery),"legacy mastery loads");
  require(saveMastery(mastery)==f.masteryText,"mastery load/save byte-identical");
  // The migration flow never modifies its inputs: the same texts parse
  // to the same arrays after a full run, and re-running the flow over
  // the same texts yields the same event id.
  const std::string heldLevels=f.levelsText,heldLoadouts=f.loadoutsText,heldMastery=f.masteryText;
  MigrationProposal proposal;
  require(proposeMigration(heldLevels,heldLoadouts,heldMastery,proposal),"byte-identical proposal");
  MigrationCommit commit;
  require(confirmMigration(proposal,confirmAll(),CharacterRoster{},commit)==ConfirmResult::Ok,"byte-identical confirm");
  FakePrefs prefs;
  require(runMigration(prefs,commit)==MigrationOutcome::Committed,"byte-identical run");
  require(heldLevels==f.levelsText && heldLoadouts==f.loadoutsText && heldMastery==f.masteryText,"migration inputs untouched by the run");
  require(loadLevels(heldLevels,levels) && loadLoadouts(heldLoadouts,levels,loadouts) && loadMastery(heldMastery,mastery),"legacy texts still load after migration");
  for(int i=0;i<4;i++) {
   require(sameLevel(levels[static_cast<std::size_t>(i)],f.levels[static_cast<std::size_t>(i)]),"post-migration levels unchanged");
   require(sameLoadout(loadouts[static_cast<std::size_t>(i)],f.loadouts[static_cast<std::size_t>(i)]),"post-migration loadouts unchanged");
   require(sameMastery(mastery[static_cast<std::size_t>(i)],f.mastery[static_cast<std::size_t>(i)]),"post-migration mastery unchanged");
  }
  MigrationCommit rerun;
  require(confirmMigration(proposal,confirmAll(),CharacterRoster{},rerun)==ConfirmResult::Ok,"byte-identical re-confirm");
  require(rerun.eventId==commit.eventId,"same inputs yield the same event id");
 }

 // Section 12: Session store wiring and the boss-credit pin.
 {
  static_assert(static_cast<int>(BossId::Count)==kProfileBossCreditCount,"boss credit count matches the registry");
  require(static_cast<int>(BossId::Count)==kProfileBossCreditCount,"boss credit count pin");
  require(kBossCount==kProfileBossCreditCount,"kBossCount pin");
  Session session;
  require(session.profileStore.roster.profiles.empty() && session.profileStore.committedNextId==1,"session store starts empty");
  session.beginProfileRestore();
  require(session.profileStore.roster.profiles.empty(),"begin restore resets the store");
  CharacterRoster roster=rosterWith(2);
  const std::string text=saveRoster(roster);
  require(session.restoreProfiles(text),"session restore profiles");
  require(session.profileStore.roster.profiles.size()==2,"session store holds the restored roster");
  require(session.profileStore.committedNextId==3,"session restore advances the watermark");
  require(!session.restoreProfiles("garbage"),"session corrupt restore rejected");
  require(session.profileStore.roster.profiles.size()==2,"session corrupt restore leaves the store untouched");
  ProfileId pending=kInvalidProfileId;
  require(storeCreateProfile(session.profileStore,0,"June",pending),"session pending create");
  require(!storeIsCommitted(session.profileStore,pending),"session pending id gated");
  session.confirmProfilesCommitted();
  require(storeIsCommitted(session.profileStore,pending),"session confirm advances the watermark");
  // Profile restore never touches campaign state.
  const LegacyFixture f=makeFixture();
  session.levels=f.levels;
  session.loadouts=f.loadouts;
  session.mastery=f.mastery;
  require(session.restoreProfiles(text),"session restore profiles again");
  for(int i=0;i<4;i++) {
   require(sameLevel(session.levels[static_cast<std::size_t>(i)],f.levels[static_cast<std::size_t>(i)]),"profile restore leaves levels alone");
   require(sameLoadout(session.loadouts[static_cast<std::size_t>(i)],f.loadouts[static_cast<std::size_t>(i)]),"profile restore leaves loadouts alone");
   require(sameMastery(session.mastery[static_cast<std::size_t>(i)],f.mastery[static_cast<std::size_t>(i)]),"profile restore leaves mastery alone");
  }
 }
 std::cout<<"save_migration checks="<<checks<<" PASS\n";
 return 0;
}

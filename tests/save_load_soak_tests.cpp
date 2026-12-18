// Save/load robustness soak (autonomous refinement, 2026-12-09).
// A save is a promise: every durable record round-trips byte-identically
// at every seal count and endgame phase, corruption fails closed and
// transactionally, foreign records never load into the wrong slot, and
// repeated save/load cycles are stable. No save-format change: the one
// loader strictness fix here (RTMASTERY canonicality) only rejects text
// the writer never produces.
//
// Documented residual, pinned not hidden: RTMASTERY is the only record
// without a payload hash, so a digit-to-digit flip inside its payload is
// indistinguishable from a legitimately different mastery state. Closing
// that needs a hashed v3 record, which is a save-format change and a
// Boss decision. Every other record rejects every probed corruption.
#include "gameplay/qa_lab.h"
#include "gameplay/replay.h"
#include <functional>
#include <iostream>
#include <memory>
#include <vector>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"save_load_soak assertion failed: "<<why<<'\n'; std::exit(1); } }
struct Rec {
 std::string name,text;
 std::function<bool(const std::string&)> load;
 std::function<std::string()> resave;
};
template<typename T,typename S,typename L>
void add(std::vector<Rec>& v,const char* n,const T& src,S save,L load) {
 auto scratch=std::make_shared<T>();
 v.push_back({n,save(src),
  [scratch,load](const std::string& t){ return load(t,*scratch); },
  [scratch,save](){ return save(*scratch); }});
}
// Every durable record GameActivity persists: the 43-record qa surface
// plus technocopia, kaedama, wave3Lore, wooBoxes, ramenPassport, cooking,
// customer, and the profile roster.
std::vector<Rec> records(const Session& s) {
 std::vector<Rec> v;
 add(v,"arena",s.arena,saveArenaState,loadArenaState);
 add(v,"world",s.world,saveWorld,loadWorld);
 add(v,"quests",s.quests,saveQuests,loadQuests);
 add(v,"progress",s.progress,saveProgress,loadProgress);
 add(v,"clock",s.clock,saveWorldClock,loadWorldClock);
 add(v,"npcMemory",s.npcMemory,saveNpcMemory,loadNpcMemory);
 add(v,"bossProgress",s.bossProgress,saveBossProgress,loadBossProgress);
 add(v,"domain",s.domain,saveDomainState,loadDomainState);
 add(v,"meal",s.meal,saveMealState,loadMealState);
 add(v,"levels",s.levels,saveLevels,loadLevels);
 add(v,"mastery",s.mastery,saveMastery,loadMastery);
 add(v,"opening",s.opening,saveOpeningState,loadOpeningState);
 add(v,"weather",s.weather,saveWeather,loadWeather);
 add(v,"winter",s.winter,saveWinter,loadWinter);
 add(v,"fortune",s.fortune,saveFortune,loadFortune);
 add(v,"chats",s.chats,saveChats,loadChats);
 add(v,"cat",s.cat,saveCat,loadCat);
 add(v,"narrative",s.story,saveNarrative,loadNarrative);
 add(v,"hospital",s.hospital,saveHospital,loadHospital);
 add(v,"creditLog",s.creditLog,saveCreditLog,loadCreditLog);
 add(v,"campaign",s.campaign,saveCampaign,loadCampaign);
 add(v,"npcs",s.npcs,saveNpcRoster,loadNpcRoster);
 add(v,"missRamen",s.missRamen,saveMissRamenExterior,loadMissRamenExterior);
 add(v,"missInterior",s.missInterior,saveMissRamenInterior,loadMissRamenInterior);
 add(v,"bettysExterior",s.bettysExterior,saveHurricaneBettysExterior,loadHurricaneBettysExterior);
 add(v,"bettysInterior",s.bettysInterior,saveHurricaneBettysInterior,loadHurricaneBettysInterior);
 add(v,"totalityWall",s.totalityWall,saveTotalityWall,loadTotalityWall);
 add(v,"worcesterCommon",s.worcesterCommon,saveWorcesterCommon,loadWorcesterCommon);
 add(v,"unionStation",s.unionStation,saveUnionStation,loadUnionStation);
 add(v,"mechanicsHall",s.mechanicsHall,saveMechanicsHall,loadMechanicsHall);
 add(v,"blackstoneCanal",s.blackstoneCanal,saveBlackstoneCanal,loadBlackstoneCanal);
 add(v,"bancroftTower",s.bancroftTower,saveBancroftTower,loadBancroftTower);
 add(v,"greenHillPark",s.greenHillPark,saveGreenHillPark,loadGreenHillPark);
 add(v,"antiquarianSociety",s.antiquarianSociety,saveAntiquarianSociety,loadAntiquarianSociety);
 add(v,"easterEggs",s.easterEggs,saveHistoricalEasterEggs,loadHistoricalEasterEggs);
 add(v,"historicalMap",s.historicalMap,saveHistoricalMap,loadHistoricalMap);
 add(v,"southbridgeNpcs",s.southbridgeNpcs,saveSouthbridgeNpcs,loadSouthbridgeNpcs);
 add(v,"historicalNpcs",s.historicalNpcs,saveHistoricalNpcs,loadHistoricalNpcs);
 add(v,"gear",s.gear,saveGear,loadGear);
 add(v,"convergence",s.convergence,saveConvergence,loadConvergence);
 add(v,"brothWalkers",s.brothWalkers,saveBrothWalkers,loadBrothWalkers);
 add(v,"stuggle",s.stuggle,saveStuggle,loadStuggle);
 add(v,"turtle",s.turtle,saveTurtleBoy,loadTurtleBoy);
 add(v,"technocopia",s.technocopia,saveTechnocopia,loadTechnocopia);
 add(v,"kaedama",s.kaedama,saveKaedamaState,loadKaedamaState);
 add(v,"wave3Lore",s.wave3Lore,saveWave3Lore,loadWave3Lore);
 add(v,"wooBoxes",s.wooBoxes,saveWooBoxes,loadWooBoxes);
 add(v,"ramenPassport",s.districtShopsTastedMask,saveRamenPassport,loadRamenPassport);
 add(v,"cooking",s.cooking,saveCooking,loadCooking);
 add(v,"customer",s.customer,saveCustomer,loadCustomer);
 add(v,"roster",s.profileStore.roster,saveRoster,loadRoster);
 {
  auto scratch=std::make_shared<std::array<PlayerLoadout,12>>();
  const auto levels=s.levels;
  v.push_back({"loadouts",saveLoadouts(s.loadouts),
   [scratch,levels](const std::string& t){ return loadLoadouts(t,levels,*scratch); },
   [scratch](){ return saveLoadouts(*scratch); }});
 }
 return v;
}
// Campaign-arc state: `seals` regional bosses defeated (next discovered),
// levels/clock varied, mastery non-trivial. phase (at 14 seals only):
// 1 Golden rematch won, 2 Domain unlocked, 3 Susano gate open,
// 4 Susano defeated (campaign complete).
Session makeState(int seals,int phase) {
 Session s; s.campaign.campaignId=1; s.fortune.page=3;
 s.opening=MarketOpening::afterOrder();
 s.progress.result=RunResult::Victory; s.progress.victories=1+seals;
 s.progress.openingVictory=seals>0||phase>0;
 for(int i=0;i<seals && i<14;i++) {
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(i)];
  r.discovered=r.encountered=r.defeated=r.restaurantLiberated=r.rewardClaimed=true;
  r.bestPhase=1; r.victoryCount=1;
 }
 if(seals<14) s.bossProgress.bosses[static_cast<std::size_t>(seals)].discovered=true;
 for(int i=0;i<12;i++) {
  auto& l=s.levels[static_cast<std::size_t>(i)];
  l.level=1+(seals+i)%10; l.xp=((seals+i)%10)*10; l.bossWins=seals;
  for(int t=0;t<13;t++) s.mastery[static_cast<std::size_t>(i)].xp[static_cast<std::size_t>(t)]=(seals*7+i*3+t)%151;
 }
 s.clock.day=1+seals;
 if(phase>=1) { auto& g=s.bossProgress.bosses[14]; g.discovered=g.encountered=g.defeated=true; g.bestPhase=3; g.victoryCount=1; }
 if(phase>=2) s.domain.domainUnlocked=true;
 if(phase>=3) { s.bossProgress.susanoDiscovered=true; s.bossProgress.susanoChallengeUnlocked=true; s.bossProgress.susanoBestStage=3; s.bossProgress.susanoAttemptCount=2; }
 if(phase>=4) {
  s.bossProgress.susanoDefeated=true; s.bossProgress.susanoRewardClaimed=true; s.bossProgress.susanoBestStage=5;
  auto& u=s.bossProgress.bosses[18]; u.discovered=u.encountered=u.defeated=true; u.bestPhase=5; u.victoryCount=1;
 }
 return s;
}
bool isDigit(char c) { return c>='0' && c<='9'; }
} // namespace
int main() {
 using namespace ramen;
 long roundTrips=0,corruptions=0,foreign=0,masteryDigitFlips=0;
 // 1. Round-trip byte identity at every seal count and endgame phase.
 for(int seals=0;seals<=14;seals++) for(int phase=0;phase<=4;phase++) {
  if(phase>0 && seals<14) continue;
  Session s=makeState(seals,phase);
  require(sealCount(s.bossProgress)==seals,"fixture seal count");
  for(auto& r:records(s)) {
   require(r.load(r.text),"record loads at campaign-arc state");
   require(r.resave()==r.text,"record round-trips byte-identically");
   ++roundTrips;
  }
 }
 // 2. Corruption matrix at seals 0/7/14 and campaign complete.
 for(auto [seals,phase]:{std::pair{0,0},{7,0},{14,0},{14,4}}) {
  Session s=makeState(seals,phase);
  auto recs=records(s);
  for(auto& r:recs) {
   // Transactional sentinel: load the good text, then every rejected
   // corruption must leave the destination byte-identical.
   require(r.load(r.text),"sentinel load");
   const std::string sentinel=r.resave();
   auto probe=[&](const std::string& bad,bool masteryDigitFlip) {
    ++corruptions;
    if(r.load(bad)) {
     require(masteryDigitFlip,"only documented RTMASTERY digit flips may load");
     ++masteryDigitFlips;
     require(r.load(r.text),"restore sentinel after accepted flip");
    } else {
     require(r.resave()==sentinel,"rejected load leaves destination untouched");
    }
   };
   for(std::size_t i=0;i<r.text.size();i+=7) for(int mask:{1,0x20}) {
    std::string bad=r.text; bad[i]=static_cast<char>(bad[i]^mask);
    const bool digitFlip=r.name=="mastery" && isDigit(r.text[i]) && isDigit(bad[i]);
    probe(bad,digitFlip);
   }
   for(double f:{0.0,0.1,0.5,0.9,0.99}) probe(r.text.substr(0,static_cast<std::size_t>(r.text.size()*f)),false);
   for(const char* suf:{"X","\n"," 0","\n0"," "}) probe(r.text+suf,false);
   probe("",false); probe("NOT A RECORD",false);
   probe(std::string(200000,'A'),false); // oversized foreign blob
   // Foreign records never load into the wrong slot.
   for(auto& o:recs) {
    if(o.name==r.name) continue;
    ++foreign;
    require(!r.load(o.text),"foreign record rejected");
    require(r.resave()==sentinel,"foreign rejection is transactional");
   }
  }
 }
 require(masteryDigitFlips>0,"documented RTMASTERY residual is exercised, not assumed");
 // 3. RTMASTERY canonicality: text the writer never produces is rejected
 // (appended garbage, leading zeros, plus signs, separator abuse), while
 // the legacy v1 four-line form still loads.
 {
  std::array<TechniqueMastery,12> party{}; party[0].xp[0]=42; party[3].xp[12]=150;
  const std::string good=saveMastery(party);
  std::array<TechniqueMastery,12> out{};
  require(loadMastery(good,out) && out[0].xp[0]==42,"canonical mastery loads");
  require(!loadMastery(good+"0\n",out),"mastery trailing line rejected");
  require(!loadMastery(good+"X",out),"mastery trailing garbage rejected");
  std::string zeros=good; zeros.replace(zeros.find("42"),2,"042");
  require(!loadMastery(zeros,out),"mastery leading zero rejected");
  std::string plus=good; plus.replace(plus.find("42"),2,"+42");
  require(!loadMastery(plus,out),"mastery plus sign rejected");
  std::string spaces=good; spaces[spaces.find(' ')]='\n';
  require(!loadMastery(spaces,out),"mastery separator abuse rejected");
  std::string v1="RTMASTERY 1\n";
  for(int p=0;p<4;p++) { for(int i=0;i<13;i++) { if(i) v1+=' '; v1+=std::to_string(party[static_cast<std::size_t>(p)].xp[static_cast<std::size_t>(i)]); } v1+='\n'; }
  require(loadMastery(v1,out) && out[3].xp[12]==150 && out[11].xp[0]==0,"legacy v1 mastery still loads, slots 4-11 zero");
  require(!loadMastery(v1+"0\n",out),"legacy v1 trailing line rejected");
 }
 // 4. Repeated save/load cycles are stable (state hash invariant).
 {
  Session s=makeState(7,0);
  const std::uint32_t before=replayStateHash(s);
  for(int cycle=0;cycle<100;cycle++) {
   Session dst; dst.campaign.campaignId=1;
   std::string detail; int passed=0,failed=0;
   require(qaCodecRoundTripSession(s,dst,detail,passed,failed),"cycle round-trip");
   require(replayStateHash(dst)==before,"cycle state hash stable");
   s=dst;
  }
 }
 // 5. Autosave revision discipline: progress mutations bump the revision
 // Java polls; idle stepping does not (no save churn, no silent loss).
 {
  Session s=makeState(3,0);
  const int rev=s.progress.revision;
  std::array<Input,12> idle{}; for(auto& i:idle) i.connected=true;
  for(int t=0;t<600;t++) s.step(idle,15);
  require(s.progress.revision==rev,"idle exploration does not churn autosave revision");
  s.progress.grantSoy(Soy::Dark);
  require(s.progress.revision!=rev,"soy grant bumps autosave revision");
 }
 std::cout<<"save_load_soak: "<<checks<<" checks, "<<roundTrips<<" round-trips, "
          <<corruptions<<" corruptions, "<<foreign<<" foreign swaps, "
          <<masteryDigitFlips<<" documented RTMASTERY digit flips\n";
 return 0;
}

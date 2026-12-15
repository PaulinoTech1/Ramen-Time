// Boss Suite Batch S3: presets detail, best-times schema, and suite
// HUD polish. The 20-row persisted-times schema mapping in the S2
// layout (rows 0..13 registry encounters, the Opening row 14, the
// rematch row 15, rows 16..19 shifted with Susano last; the Opening
// launch is live in S2, so the live Opening path is pinned here
// too); the preset detail line derived
// from the same tier tables the preset install reads; the session
// best-time delta line with the prior-best latch; the
// machine-readable results trailer that feeds the Java-side
// "boss-suite-times" prefs file (no new JNI); and the select /
// results line order and hint completeness. The persisted side
// (prefs read/write, store-if-better, corrupt-file fail-closed,
// persisted delta wording) lives Java-side and is pinned by
// tests/java/BossSuiteTimesChecks.java plus the review checklist;
// this suite pins the native half and the trailer contract both
// sides share: the trailer carries exactly the latched values, so
// the persisted best and the session best agree after a victory.
// Save isolation across a full suite session lives in
// boss_suite_s1_isolation_tests.cpp and is not re-proven here.
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "gameplay/session.h"
// Stack (C9-2, see boss_suite_s0_tests.cpp): sizeof(Session) is 38,592
// here (38,576 on the 7e903b85 live head; 38,552 on the fb41be82 base) and
// MSVC gives each declaration its own stack slot, so heap-allocate
// every test Session behind a reference.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss suite S3 assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
Inputs stickSlot(int slot,float x,float z) { Inputs in=idle(); in[static_cast<std::size_t>(slot)].x=x; in[static_cast<std::size_t>(slot)].z=z; return in; }
Inputs pressSlot(int slot,bool interact,bool dodge) { Inputs in=idle(); in[static_cast<std::size_t>(slot)].interact=interact; in[static_cast<std::size_t>(slot)].dodge=dodge; return in; }
void navStep(Session& s,unsigned presence,float z) { s.step(stickSlot(0,0.f,z),presence); s.step(idle(),presence); }
void tierStep(Session& s,unsigned presence,float x) { s.step(stickSlot(0,x,0.f),presence); s.step(idle(),presence); }
// RT-8: a Confirm on boss select opens the item loadout; the second
// Confirm (focus starts on Start fight) launches with the default kits.
void confirmStep(Session& s,unsigned presence) { const bool fromSelect=s.suite.screen==SuiteScreen::Select; s.step(pressSlot(0,true,false),presence); s.step(idle(),presence); if(fromSelect && s.suite.screen==SuiteScreen::Loadout) { s.step(pressSlot(0,true,false),presence); s.step(idle(),presence); } }
void dodgeStep(Session& s,unsigned presence) { s.step(pressSlot(0,false,true),presence); s.step(idle(),presence); }
// Force a victory: the boss at zero HP resolves on the next step.
// Copied from the S1 suite.
void forceVictory(Session& s,unsigned presence) {
 for(int i=0;i<10 && s.regionalActive();i++) { s.regional->setBossHealth(0); s.step(idle(),presence); }
 require(!s.regionalActive() && s.suite.screen==SuiteScreen::Results,"the zero-HP boss resolves to the results screen");
 require(s.suite.resultVictory,"the resolution is a victory");
}
// Force a wipe: every present player at zero HP resolves on the
// next step. Copied from the S1 suite.
void forceWipe(Session& s,unsigned presence) {
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.regional->arena().players[i].health=0;
 for(int i=0;i<10 && s.regionalActive();i++) s.step(idle(),presence);
 require(!s.regionalActive() && s.suite.screen==SuiteScreen::Results,"the wipe resolves to the results screen");
 require(!s.suite.resultVictory,"the resolution is a defeat");
}
// Live Opening drivers, copied from the S2 suite
// (boss_suite_s2_tests.cpp): keep the party alive through the
// fight, step through the beats and ending QTE with idle inputs
// (the QTE fails on its deadline; the transition proceeds either
// way), and wait for the boss phase to advance. videoPending
// must stay 0 on every tick.
void topUp(Session& s,unsigned presence) {
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.arena.players[i].health=100;
}
void drivePhaseTransition(Session& s,unsigned presence,int fromPhase) {
 require(s.arena.boss.phase==fromPhase,"the transition starts in the expected phase");
 require(s.cinematicDef==nullptr,"no cinematic is active when the phase is killed");
 s.arena.targetHealth=0;
 bool sawBeats=false,sawQte=false;
 for(int t=0;t<4000;t++) {
  topUp(s,presence);
  s.step(idle(),presence);
  require(s.videoPending==0,"no video pends on any transition tick");
  if(s.transitionCutscene.inBeats()) sawBeats=true;
  if(s.cinematicDef!=nullptr && !s.transitionCutscene.inBeats()) sawQte=true;
  if(s.cinematicDef==nullptr && s.arena.boss.phase==fromPhase+1) break;
  if(t==3999) require(false,"the phase transition completes");
 }
 require(sawBeats,"the transition runs its beats");
 require(sawQte,"the transition runs its ending QTE");
 require(s.arena.boss.phase==fromPhase+1,"the boss advances to the next phase");
 require(s.arena.targetHealth==s.arena.phaseMaxHealth,"the next phase refills to full HP");
 require(s.cinematicDef==nullptr,"the transition consumes its cinematic");
 require(s.suite.screen==SuiteScreen::Fight,"the fight continues after the transition");
}
std::uint64_t driveOpeningVictory(Session& s,unsigned presence) {
 drivePhaseTransition(s,presence,1);
 drivePhaseTransition(s,presence,2);
 require(s.arena.boss.phase==3,"the fight reaches phase 3");
 s.arena.targetHealth=0;
 for(int t=0;t<2000 && s.suite.screen==SuiteScreen::Fight;t++) { topUp(s,presence); s.step(idle(),presence); require(s.videoPending==0,"no video pends on the killing ticks"); }
 require(s.suite.screen==SuiteScreen::Results,"the phase 3 kill resolves to the results screen");
 require(s.suite.resultVictory,"the resolution is a victory");
 return s.suite.resultTicks;
}
std::vector<std::string> linesOf(const std::string& text) {
 std::vector<std::string> out;
 std::size_t at=0;
 for(;;) {
  const std::size_t nl=text.find('\n',at);
  if(nl==std::string::npos) { out.push_back(text.substr(at)); break; }
  out.push_back(text.substr(at,nl-at));
  at=nl+1;
 }
 return out;
}
// Parse the results trailer back into its fields. Returns false
// when the trailer is absent or malformed; the Java parser
// (BossSuiteTimes.parseTrailer) accepts exactly this shape.
struct Trailer { int row{-1}; int tier{-1}; int party{-1}; std::uint64_t ticks{0}; int victory{-1}; int attempts{-1}; };
bool parseTrailer(const std::string& text,Trailer& out) {
 const std::size_t at=text.find("suite-result ");
 if(at==std::string::npos) return false;
 const std::string tail=text.substr(at);
 const auto field=[&](const char* key,long long& value) {
  const std::string needle=std::string(" ")+key+"=";
  const std::size_t pos=tail.find(needle);
  if(pos==std::string::npos) return false;
  const std::size_t begin=pos+needle.size();
  std::size_t end=begin;
  while(end<tail.size() && tail[end]!=' ' && tail[end]!='\n') end++;
  if(end==begin) return false;
  try { value=std::stoll(tail.substr(begin,end-begin)); } catch(...) { return false; }
  return true;
 };
 long long row=-1,tier=-1,party=-1,ticks=-1,victory=-1,attempts=-1;
 if(!field("row",row) || !field("tier",tier) || !field("party",party) || !field("ticks",ticks) || !field("victory",victory) || !field("attempts",attempts)) return false;
 out.row=static_cast<int>(row); out.tier=static_cast<int>(tier); out.party=static_cast<int>(party);
 out.ticks=static_cast<std::uint64_t>(ticks); out.victory=static_cast<int>(victory); out.attempts=static_cast<int>(attempts);
 return true;
}
bool hasDeltaLine(const std::string& text) {
 return text.find("First victory this session")!=std::string::npos ||
  text.find("New best this session")!=std::string::npos ||
  text.find("Tied with the session best")!=std::string::npos ||
  text.find("Behind the session best by")!=std::string::npos;
}
int equippedTechniqueCount(const PlayerLoadout& l) { int n=0; for(int t:l.techniques) if(t>=0) n++; return n; }
int maxEquippedMasteryXp(SuiteTier tier) {
 const PlayerLoadout loadout=suiteTierLoadout(tier);
 const TechniqueMastery mst=suiteTierMastery(tier);
 int best=0;
 for(int t:loadout.techniques) if(t>=0 && t<static_cast<int>(mst.xp.size())) best=std::max(best,mst.xp[static_cast<std::size_t>(t)]);
 return best;
}
} // namespace
int main() {
 // --- The 20-row persisted-times schema mapping ---
 {
  require(kSuiteRowCount==20,"the select screen lists 20 rows with the live Opening row");
  require(kSuiteTimeRowCount==20,"the persisted-times schema sizes 20 rows");
  require(kSuiteOpeningRow==14,"the Opening row is row 14");
  require(kSuiteOpeningRow==static_cast<int>(BossId::GoldenChicken),"the Opening row sits at the Golden Chicken registry position, matching the S2 select layout");
  // The full 20-row table, in S2 layout: rows 0..13 registry
  // encounters, row 14 Opening, row 15 rematch, rows 16..19
  // shifted by one from registry order, Susano last.
  const BossId expectedBoss[20]={BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,BossId::RailConductor,BossId::BrineMatriarch,BossId::ChalkComb,BossId::LatticeBantam,BossId::BlizzardBroody,BossId::OrchardHen,BossId::ChimneyRooster,BossId::Bellringer,BossId::ArchivistChick,BossId::BrothBroker,BossId::LanternFowl,BossId::GoldenChicken,BossId::GoldenChicken,BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant,BossId::SusanoChicken};
  for(int row=0;row<kSuiteTimeRowCount;row++) {
   require(suiteTimeRowBoss(row)==expectedBoss[row],"every schema row names its S2-layout boss");
   require(suiteTimeRowKind(row)==(row==kSuiteOpeningRow?SuiteFightKind::Opening:SuiteFightKind::Encounter),"only row 14 reads as the Opening kind");
   if(row==kSuiteOpeningRow) require(suiteTimeRowFor(SuiteFightKind::Opening,expectedBoss[row])==row,"the Opening row round-trips through the Opening kind");
   else require(suiteTimeRowFor(SuiteFightKind::Encounter,expectedBoss[row])==row,"every encounter row round-trips through the Encounter kind");
  }
  require(suiteTimeRowKind(kSuiteOpeningRow)==SuiteFightKind::Opening,"row 14 is the Opening kind");
  require(suiteTimeRowBoss(kSuiteOpeningRow)==BossId::GoldenChicken,"row 14 is the Golden Chicken");
  require(suiteTimeRowFor(SuiteFightKind::Opening,BossId::GoldenChicken)==kSuiteOpeningRow,"the Opening mapping round-trips");
  require(suiteTimeRowFor(SuiteFightKind::Encounter,BossId::GoldenChicken)==15,"the Golden rematch maps to row 15, distinct from the Opening row 14");
  require(suiteTimeRowFor(SuiteFightKind::Encounter,BossId::SusanoChicken)==19,"Susano maps to the last row 19");
  require(suiteTimeRowFor(SuiteFightKind::Opening,BossId::KettleWarden)==0,"an Opening kind on any other boss maps to its encounter row, never a phantom Opening slot");
  require(suiteTimeRowFor(SuiteFightKind::Opening,BossId::SusanoChicken)==19,"an Opening kind on Susano maps to the Susano encounter row, never a phantom Opening slot");
  require(suiteTimeRowFor(SuiteFightKind::Encounter,BossId::Count)==kSuiteTimeRowCount-1,"an out-of-range boss id clamps to the last schema row");
  require(suiteTimeRowBoss(-1)==BossId::KettleWarden,"a negative row fails closed to the first row");
  require(suiteTimeRowBoss(20)==BossId::KettleWarden,"a row past the schema fails closed to the first row");
  require(suiteTimeRowKind(-1)==SuiteFightKind::Encounter,"a negative row reads as an encounter row");
  require(suiteTimeRowKind(20)==SuiteFightKind::Encounter,"a row past the schema reads as an encounter row");
  require(suitePhaseCount(SuiteFightKind::Opening,BossId::GoldenChicken)==3,"the Opening row carries 3 phases");
  require(suiteRowBoss(19)==BossId::SusanoChicken,"row 19 is the Susano Chicken, last in the 20-row layout");
  require(suiteRowBoss(kSuiteOpeningRow)==BossId::GoldenChicken,"the select row 14 names the Golden Chicken, whose Opening fight the row launches");
 }
 // --- The Opening slot stores and loads through the row mapping ---
 // The struct-level pins exercise the slot without a launch; the
 // live Opening launch is pinned in the block after this one.
 {
  BossSuite suite;
  require(suite.fightRow==0 && suite.resultRow==0 && suite.resultPriorBest==-1,"a fresh suite latches no row and no prior best");
  suite.screen=SuiteScreen::Results;
  suite.resultKind=SuiteFightKind::Opening;
  suite.resultBoss=BossId::GoldenChicken;
  suite.resultVictory=true;
  suite.resultTicks=1234;
  suite.resultPhase=3;
  suite.resultPartySize=3;
  suite.resultTier=SuiteTier::Maxed;
  suite.resultRow=suiteTimeRowFor(SuiteFightKind::Opening,BossId::GoldenChicken);
  suite.resultPriorBest=-1;
  suite.openingAttempts=2;
  const std::string text=suite.resultsText();
  Trailer trailer;
  require(parseTrailer(text,trailer),"the Opening result carries a parseable trailer");
  require(trailer.row==14,"the trailer keys the Opening result to row 14, not the rematch row 15");
  require(suite.attemptsForResult()==2 && suite.attempts[static_cast<std::size_t>(BossId::GoldenChicken)]==0,"the Opening trailer reads the Opening attempts, never the rematch count");
  require(trailer.tier==2 && trailer.party==3 && trailer.ticks==1234 && trailer.victory==1 && trailer.attempts==2,"the trailer carries the exact latched values for the Opening slot");
  require(suiteTimeRowKind(trailer.row)==SuiteFightKind::Opening && suiteTimeRowBoss(trailer.row)==BossId::GoldenChicken,"the stored row loads back to the Opening fight");
  require(text.find("First victory this session")!=std::string::npos,"the first Opening victory reads as a first victory");
 }
 // --- The live Opening fight: row, latch, and trailer end to end ---
 // The struct block above pins the slot; this block proves the live
 // launch latches row 14, the Opening latch records the Opening
 // kind with the Opening best key, and the trailer carries the
 // Opening attempts (never the rematch count). The retry re-launch
 // proves the results-screen retry re-latches the same row.
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"the live Opening fight launches");
  require(s.suite.fightKind==SuiteFightKind::Opening,"the live launch latches the Opening kind");
  require(s.suite.fightRow==14,"the live Opening launch latches row 14");
  require(s.suite.openingAttempts==1 && s.suite.attempts[static_cast<std::size_t>(BossId::GoldenChicken)]==0,"the live Opening launch counts one Opening attempt and no rematch attempt");
  const std::uint64_t ticks=driveOpeningVictory(s,1);
  require(ticks>0,"the live Opening fight takes ticks");
  require(s.suite.resultKind==SuiteFightKind::Opening,"the live Opening latch records the Opening kind");
  require(s.suite.resultRow==14,"the live Opening latch copies row 14 to the result row");
  require(s.suite.resultPriorBest==-1,"the first live Opening victory latches no prior best");
  require(s.suite.openingBestTicks[0][1]==static_cast<std::int64_t>(ticks),"the live Opening victory records the Opening best time");
  require(s.suite.bestTicks[static_cast<std::size_t>(BossId::GoldenChicken)][0][1]==-1,"the live Opening victory records no rematch best time: the keys are separate");
  require(s.bossSuiteText().find("First victory this session")!=std::string::npos,"the live Opening victory reads as a first victory");
  Trailer trailer;
  require(parseTrailer(s.bossSuiteText(),trailer),"the live Opening victory carries a parseable trailer");
  require(trailer.row==14 && trailer.tier==0 && trailer.party==1 && trailer.ticks==ticks && trailer.victory==1 && trailer.attempts==1,"the live Opening trailer carries the exact latched values with the Opening attempt count");
  require(trailer.ticks==static_cast<std::uint64_t>(s.suite.openingBestTicks[0][1]),"the live Opening trailer time and the Opening best agree: Java stores the same ticks");
  // The results-screen retry re-fights the Opening row.
  require(s.launchSuiteFight(s.suite.resultKind,s.suite.resultBoss,1),"the Opening retry starts");
  require(s.suite.fightRow==14 && s.suite.openingAttempts==2,"the Opening retry re-latches row 14 and counts the second Opening attempt");
  driveOpeningVictory(s,1);
  require(s.suite.resultRow==14,"the retry victory latches row 14 again");
  require(s.suite.resultPriorBest==static_cast<std::int64_t>(ticks),"the retry victory latches the first victory as its prior best");
  require(parseTrailer(s.bossSuiteText(),trailer) && trailer.row==14 && trailer.attempts==2,"the retry trailer carries row 14 and the second attempt");
 }
 // --- Preset detail lines: derived from the tier tables ---
 {
  require(suiteTierDetailLine(SuiteTier::Fresh)=="Level 1 | Ordinary Ceramic Bowl | 1 technique | Apprentice | No sauce","the Fresh detail line pins its defining facts");
  require(suiteTierDetailLine(SuiteTier::Seasoned)=="Level 25 | Artisan Ramen Bowl | 4 techniques | Skilled | Aged Shoyu","the Seasoned detail line pins its defining facts");
  require(suiteTierDetailLine(SuiteTier::Maxed)=="Level 50 | Legendary Worcester Bowl | 5 techniques | Master | The Old Chef's Shoyu","the Maxed detail line pins its defining facts");
  for(SuiteTier tier:{SuiteTier::Fresh,SuiteTier::Seasoned,SuiteTier::Maxed}) {
   const std::string line=suiteTierDetailLine(tier);
   const PlayerLoadout loadout=suiteTierLoadout(tier);
   require(line.find("Level "+std::to_string(suiteTierLevel(tier).level))!=std::string::npos,"the detail level comes from the tier level table");
   require(line.find(kBowls[static_cast<std::size_t>(loadout.bowl)].name)!=std::string::npos,"the detail bowl name comes from the bowl catalog via the tier loadout");
   const int count=equippedTechniqueCount(loadout);
   require(line.find(std::to_string(count)+(count==1?" technique":" techniques"))!=std::string::npos,"the detail technique count comes from the tier loadout slots");
   require(line.find(masteryName(masteryTier(maxEquippedMasteryXp(tier))))!=std::string::npos,"the detail mastery tier comes from the tier mastery table");
   require(line.find(kSoy[static_cast<std::size_t>(suiteTierSoy(tier))].name)!=std::string::npos,"the detail soy name comes from the soy catalog via the tier soy");
   require(line.find("HP ")==std::string::npos,"the detail line never matches the HP pattern");
   require(line.find("> ")==std::string::npos,"the detail line never carries the selection marker");
   require(line.find("\xE2\x80\x94")==std::string::npos,"the detail line carries no em dash");
  }
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.step(idle(),1);
  std::vector<std::string> lines=linesOf(s.bossSuiteText());
  require(lines.size()>2 && lines[2]==suiteTierDetailLine(SuiteTier::Fresh),"the select screen shows the Fresh detail line third, after the tier line");
  require(s.levels[0].level==1,"the installed Fresh preset matches the Fresh detail line");
  tierStep(s,1,1.f);
  lines=linesOf(s.bossSuiteText());
  require(lines.size()>2 && lines[2]==suiteTierDetailLine(SuiteTier::Seasoned),"cycling the tier updates the detail line to Seasoned");
  require(s.levels[0].level==25,"the installed Seasoned preset matches the Seasoned detail line");
  tierStep(s,1,1.f);
  lines=linesOf(s.bossSuiteText());
  require(lines.size()>2 && lines[2]==suiteTierDetailLine(SuiteTier::Maxed),"cycling the tier updates the detail line to Maxed");
  tierStep(s,1,1.f);
  lines=linesOf(s.bossSuiteText());
  require(lines.size()>2 && lines[2]==suiteTierDetailLine(SuiteTier::Fresh),"cycling past Maxed wraps the detail line back to Fresh");
 }
 // --- Select screen constraints with the new line, and hints ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  s.step(idle(),1);
  const std::string text=s.bossSuiteText();
  require(text.substr(0,text.find('\n'))=="BOSS SUITE","the first line names the suite");
  require(text.find("HP ")==std::string::npos,"the select text never matches the HP pattern");
  require(text.find(" | HP")==std::string::npos && text.find("| Eggs")==std::string::npos,"the select text never takes the party-row shape");
  require(text.find("Geno")==std::string::npos && text.find("Kuru Kuru")==std::string::npos,"the select text names no canon character or shop");
  require(text.find("\xE2\x80\x94")==std::string::npos,"the select text carries no em dash");
  require(text.find("suite-result ")==std::string::npos,"the select text carries no trailer");
  int markers=0; std::size_t at=0;
  while((at=text.find("\n> ",at))!=std::string::npos) { markers++; at+=3; }
  require(markers==1,"exactly one row carries the marker");
  const std::vector<std::string> lines=linesOf(text);
  require(!lines.empty() && lines.back().find("Press {Confirm}: fight")!=std::string::npos,"the hints are the last select line");
  require(lines.back().find("{Dodge}: leave")!=std::string::npos,"the hints name the leave action");
  require(lines.back().find("Up/down: choose")!=std::string::npos,"the hints name navigation, which the S1 hints omitted");
  require(lines.back().find("Stick left/right: tier")!=std::string::npos,"the hints name the stick-only tier cycle honestly");
  const std::size_t tierAt=text.find("Tier: Fresh"),detailAt=text.find(suiteTierDetailLine(SuiteTier::Fresh)),rowAt=text.find("\n> "),hintsAt=text.find("Press {Confirm}: fight");
  require(tierAt<detailAt && detailAt<rowAt && rowAt<hintsAt,"the select lines order title, tier, detail, rows, hints");
 }
 // --- Session delta: first victory, slower, faster, tie ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the first fight starts");
  require(s.suite.fightRow==0,"the launch latches row 0 for the Kettle Warden");
  for(int t=0;t<5;t++) s.step(idle(),1);
  forceVictory(s,1);
  const std::uint64_t first=s.suite.resultTicks;
  require(s.suite.resultRow==0,"the latch copies the fight row to the result row");
  require(s.suite.resultPriorBest==-1,"the first victory latches no prior best");
  require(s.suite.bestTicks[0][0][1]==static_cast<std::int64_t>(first),"the first victory seeds the session best");
  std::string text=s.bossSuiteText();
  require(text.find("First victory this session")!=std::string::npos,"the first victory reads as a first victory, never a delta against nothing");
  require(text.find("Best this session: "+formatSuiteTime(first))!=std::string::npos,"the first victory shows its own time as the best");
  Trailer trailer;
  require(parseTrailer(text,trailer),"the first victory carries a parseable trailer");
  require(trailer.row==0 && trailer.tier==0 && trailer.party==1 && trailer.ticks==first && trailer.victory==1 && trailer.attempts==1,"the first-victory trailer carries the exact latched values");
  require(trailer.ticks==static_cast<std::uint64_t>(s.suite.bestTicks[0][0][1]),"the trailer time and the session best agree after a record victory: Java stores the same ticks");
  // A slower second victory: the best stands, the delta reads behind.
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the retry starts");
  for(int t=0;t<25;t++) s.step(idle(),1);
  forceVictory(s,1);
  const std::uint64_t slower=s.suite.resultTicks;
  require(slower>first,"the second victory is slower by construction");
  require(s.suite.resultPriorBest==static_cast<std::int64_t>(first),"the slower victory latches the prior best before the update");
  require(s.suite.bestTicks[0][0][1]==static_cast<std::int64_t>(first),"a slower victory never overwrites the session best");
  text=s.bossSuiteText();
  require(text.find("Behind the session best by "+formatSuiteTime(slower-first))!=std::string::npos,"the slower victory reads behind by the exact margin");
  require(parseTrailer(text,trailer) && trailer.ticks==slower && trailer.attempts==2,"the slower-victory trailer carries the slower time and the second attempt");
  require(trailer.ticks>static_cast<std::uint64_t>(s.suite.bestTicks[0][0][1]),"the trailer time exceeds the kept best after a slower victory: Java likewise keeps its prior");
  // A faster third victory: the best moves, the delta reads ahead.
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the third attempt starts");
  forceVictory(s,1);
  const std::uint64_t faster=s.suite.resultTicks;
  require(faster<first,"the third victory is faster by construction");
  require(s.suite.resultPriorBest==static_cast<std::int64_t>(first),"the faster victory latches the old best before replacing it");
  require(s.suite.bestTicks[0][0][1]==static_cast<std::int64_t>(faster),"a faster victory replaces the session best");
  text=s.bossSuiteText();
  require(text.find("New best this session, ahead by "+formatSuiteTime(first-faster))!=std::string::npos,"the faster victory reads as a new best ahead by the exact margin");
  require(parseTrailer(text,trailer) && trailer.ticks==faster && trailer.attempts==3,"the record trailer carries the record time and the third attempt");
  // A tie: two identical drives resolve on identical ticks.
  HEAP_SESSION(tie);
  tie.enterBossSuite();
  require(tie.launchSuiteFight(BossId::KettleWarden,1),"the tie baseline starts");
  for(int t=0;t<5;t++) tie.step(idle(),1);
  forceVictory(tie,1);
  const std::uint64_t tied=tie.suite.resultTicks;
  require(tie.launchSuiteFight(BossId::KettleWarden,1),"the tie repeat starts");
  for(int t=0;t<5;t++) tie.step(idle(),1);
  forceVictory(tie,1);
  require(tie.suite.resultTicks==tied,"an identical drive resolves on identical ticks");
  require(tie.suite.resultPriorBest==static_cast<std::int64_t>(tied),"the tie latches the equal prior best");
  require(tie.suite.bestTicks[0][0][1]==static_cast<std::int64_t>(tied),"a tie keeps the session best");
  require(tie.bossSuiteText().find("Tied with the session best")!=std::string::npos,"an equal time reads as a tie, never a new best");
 }
 // --- Delta wording matrix, pinned directly (deterministic) ---
 {
  BossSuite suite;
  suite.screen=SuiteScreen::Results;
  suite.resultBoss=BossId::KettleWarden;
  suite.resultVictory=true;
  suite.resultPartySize=1;
  suite.resultTier=SuiteTier::Fresh;
  suite.attempts[0]=1;
  suite.bestTicks[0][0][1]=600;
  suite.resultTicks=500; suite.resultPriorBest=600;
  require(suite.resultsText().find("New best this session, ahead by "+formatSuiteTime(100))!=std::string::npos,"a 100-tick margin formats through the shared formatter");
  require(formatSuiteTime(100)=="0:01.66","the shared formatter truncates the margin, never rounding up");
  suite.resultTicks=700; suite.resultPriorBest=600;
  require(suite.resultsText().find("Behind the session best by "+formatSuiteTime(100))!=std::string::npos,"the behind margin uses the same formatter");
  suite.resultTicks=600; suite.resultPriorBest=600;
  require(suite.resultsText().find("Tied with the session best")!=std::string::npos,"the tied wording pins directly");
  suite.resultTicks=600; suite.resultPriorBest=-1;
  require(suite.resultsText().find("First victory this session")!=std::string::npos,"the first-victory wording pins directly");
 }
 // --- Defeat: no delta, no seeding, trailer still exact ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::GoldenChicken,1),"the rematch starts");
  require(s.suite.fightRow==15,"the rematch latches row 15, distinct from the Opening row 14");
  forceWipe(s,1);
  require(s.suite.resultRow==15,"the defeat latches the rematch row 15");
  require(s.suite.resultPriorBest==-1,"a defeat latches no prior best");
  require(s.suite.bestTicks[14][0][1]==-1,"a defeat records no best time");
  std::string text=s.bossSuiteText();
  require(!hasDeltaLine(text),"a defeat card carries no delta line: survival time is not comparable to a victory time");
  require(text.find("No victory yet this session")!=std::string::npos,"the defeat card names the empty best time");
  Trailer trailer;
  require(parseTrailer(text,trailer) && trailer.row==15 && trailer.victory==0 && trailer.attempts==1,"the defeat trailer carries the row and the defeat flag");
  // A victory after the defeat still reads as a first victory.
  require(s.launchSuiteFight(BossId::GoldenChicken,1),"the retry after defeat starts");
  forceVictory(s,1);
  require(s.suite.resultPriorBest==-1,"a defeat never seeds the prior best");
  require(s.bossSuiteText().find("First victory this session")!=std::string::npos,"the victory after a defeat reads as a first victory");
 }
 // --- Tier switches and party sizes: independent keys, exact trailers ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the Fresh fight starts");
  for(int t=0;t<5;t++) s.step(idle(),1);
  forceVictory(s,1);
  const std::uint64_t freshBest=s.suite.resultTicks;
  dodgeStep(s,1);
  require(s.suite.screen==SuiteScreen::Select,"Dodge returns to select");
  tierStep(s,1,1.f);
  require(s.suite.tier==SuiteTier::Seasoned,"the tier switch lands on Seasoned");
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the Seasoned fight starts");
  forceVictory(s,1);
  require(s.suite.resultTier==SuiteTier::Seasoned,"the Seasoned victory latches its tier");
  require(s.suite.resultPriorBest==-1,"the Seasoned victory has no Seasoned prior best");
  require(s.suite.bestTicks[0][0][1]==static_cast<std::int64_t>(freshBest),"the Fresh best is untouched by the Seasoned victory");
  Trailer trailer;
  require(parseTrailer(s.bossSuiteText(),trailer) && trailer.tier==1,"the Seasoned trailer keys tier 1");
  // A 2-player victory keys its own party slot and trailer party.
  HEAP_SESSION(p);
  p.enterBossSuite();
  require(p.launchSuiteFight(BossId::KettleWarden,3),"the 2-player fight starts");
  require(p.suite.fightPartySize==2,"the launch latches the 2-player start size");
  forceVictory(p,3);
  require(p.suite.resultPartySize==2,"the result latches the start party size");
  require(parseTrailer(p.bossSuiteText(),trailer) && trailer.party==2,"the trailer carries the start party size");
  require(p.suite.bestTicks[0][0][2]==static_cast<std::int64_t>(p.suite.resultTicks),"the 2-player victory records its own session best");
  require(p.suite.bestTicks[0][0][1]==-1,"the solo slot stays empty after a 2-player victory");
 }
 // --- Rotation, restart, abandon, and hostile sequences ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the rotation fight starts");
  for(int t=0;t<5;t++) s.step(idle(),1);
  forceVictory(s,1);
  const std::string before=s.bossSuiteText();
  const std::int64_t priorBefore=s.suite.resultPriorBest;
  s.enterBossSuite(); // surface recreation: idempotent re-entry
  require(s.bossSuiteText()==before,"re-entry renders the results card byte-identically");
  require(s.suite.resultRow==0 && s.suite.resultPriorBest==priorBefore,"re-entry preserves the latched row and prior best");
  // Tier input on the results screen is ignored: the trailer tier cannot drift.
  s.step(stickSlot(0,1.f,0.f),1);
  s.step(idle(),1);
  require(s.suite.tier==SuiteTier::Fresh,"a tier excursion on results changes nothing");
  require(s.bossSuiteText()==before,"the results card is unchanged by the ignored tier input");
  // A full host disconnect on results preserves the screen and text.
  Inputs dark{};
  for(auto& i:dark) i.connected=false;
  s.step(dark,1);
  require(s.suite.screen==SuiteScreen::Results && s.bossSuiteText()==before,"a disconnect on results preserves the card");
  // Restart re-derives the row; the victory after restart latches it.
  HEAP_SESSION(r);
  r.enterBossSuite();
  require(r.launchSuiteFight(BossId::CensusHen,1),"the restart fight starts");
  require(r.restartSuiteFight(1),"the restart succeeds");
  require(r.suite.fightRow==1,"the restart re-derives row 1 for the Census Hen");
  forceVictory(r,1);
  require(r.suite.resultRow==1,"the victory after restart latches the restarted row");
  // Abandon records nothing and leaves no trailer behind.
  HEAP_SESSION(a);
  a.enterBossSuite();
  require(a.launchSuiteFight(BossId::KettleWarden,1),"the abandon fight starts");
  forceVictory(a,1);
  const std::int64_t bestBefore=a.suite.bestTicks[0][0][1];
  require(a.launchSuiteFight(BossId::KettleWarden,1),"the second fight starts");
  require(a.abandonSuiteFight(),"the abandon succeeds");
  require(a.suite.bestTicks[0][0][1]==bestBefore,"an abandon records no best time");
  require(a.bossSuiteText().find("suite-result ")==std::string::npos,"the select screen after abandon carries no trailer");
  // A suite victory marks nothing in campaign boss progress.
  HEAP_SESSION(c);
  c.enterBossSuite();
  require(c.launchSuiteFight(BossId::KettleWarden,1),"the progress fight starts");
  forceVictory(c,1);
  const auto& record=c.bossProgress.bosses[0];
  require(!record.defeated && record.victoryCount==0,"a suite victory marks no campaign defeat and no campaign victory count");
 }
 // --- Trailer contract: last line, truthful, Java-validated ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::SusanoChicken,1),"the Susano fight starts");
  forceVictory(s,1);
  const std::string text=s.bossSuiteText();
  const std::size_t lastNl=text.rfind('\n');
  require(lastNl!=std::string::npos && text.substr(lastNl+1).rfind("suite-result ",0)==0,"the trailer is the last line of the results card");
  Trailer trailer;
  require(parseTrailer(text,trailer),"the Susano trailer parses");
  require(trailer.row==19 && trailer.tier==0 && trailer.party==1 && trailer.ticks==s.suite.resultTicks && trailer.victory==1 && trailer.attempts==1,"the Susano trailer carries the exact latched values");
  require(text.find("HP ")==std::string::npos,"the results text with trailer never matches the HP pattern");
  require(text.find("\xE2\x80\x94")==std::string::npos,"the results text carries no em dash");
  require(text.substr(lastNl+1).find(" | ")==std::string::npos,"the trailer carries no spaced pipe, so no display rewrite can touch it");
  // Corrupt struct state passes through truthfully: validation
  // lives Java-side (BossSuiteTimes rejects out-of-range rows and
  // party sizes and persists nothing); native never clamps the
  // trailer into a lie and never crashes on it.
  BossSuite corrupt;
  corrupt.screen=SuiteScreen::Results;
  corrupt.resultBoss=BossId::KettleWarden;
  corrupt.resultVictory=true;
  corrupt.resultTicks=42;
  corrupt.resultRow=25;
  corrupt.resultPartySize=0;
  corrupt.resultPriorBest=-1;
  corrupt.attempts[0]=1;
  const std::string corruptText=corrupt.resultsText();
  Trailer parsed;
  require(parseTrailer(corruptText,parsed) && parsed.row==25 && parsed.party==0,"an out-of-range row and party size survive the trailer verbatim for Java-side rejection");
 }
 // --- Results line order and HUD polish ---
 {
  HEAP_SESSION(s);
  s.enterBossSuite();
  require(s.launchSuiteFight(BossId::KettleWarden,1),"the polish fight starts");
  forceVictory(s,1);
  const std::string text=s.bossSuiteText();
  const std::vector<std::string> lines=linesOf(text);
  require(lines.size()>=7,"the results card carries title, outcome, tier, best, delta, attempts, hints, and trailer");
  require(lines[0]=="BOSS SUITE RESULTS","the results title leads");
  require(lines[1].find("Victory in ")!=std::string::npos,"the outcome line follows the title");
  require(lines[2].find("Tier: Fresh | Party: 1 at start")!=std::string::npos,"the tier and party line follows the outcome");
  require(lines[3]=="Best this session: "+formatSuiteTime(s.suite.resultTicks),"the best line follows the tier line, complete and untruncated");
  require(lines[4]=="First victory this session","the delta line follows the best line, complete and untruncated");
  require(lines[5]=="Attempts: 1","the attempts line follows the delta line");
  require(lines[6]=="Press {Confirm}: retry | {Dodge}: boss select","the hints follow the attempts line and name both results actions");
  require(lines.size()==8 && lines[7].rfind("suite-result ",0)==0,"the trailer closes the card, stripped by Java before display");
  const std::size_t bestAt=text.find("Best this session: "),deltaAt=text.find("First victory this session"),attemptsAt=text.find("Attempts: "),hintsAt=text.find("Press {Confirm}: retry"),trailerAt=text.find("suite-result ");
  require(bestAt<deltaAt && deltaAt<attemptsAt && attemptsAt<hintsAt && hintsAt<trailerAt,"the results lines order best, delta, attempts, hints, trailer");
  require(text.find("Geno")==std::string::npos && text.find("Kuru Kuru")==std::string::npos,"the results text names no canon character or shop");
  // A defeat card keeps the same order minus the delta line. The
  // phase line is encounter-dependent, so the defeat order is
  // pinned by indices, not fixed positions.
  HEAP_SESSION(d);
  d.enterBossSuite();
  require(d.launchSuiteFight(BossId::KettleWarden,1),"the defeat polish fight starts");
  forceWipe(d,1);
  const std::string defeatText=d.bossSuiteText();
  require(!hasDeltaLine(defeatText),"the defeat polish card carries no delta line");
  const std::size_t dTitle=defeatText.find("BOSS SUITE RESULTS"),dOutcome=defeatText.find("You fell at "),dTier=defeatText.find("Tier: Fresh"),dBest=defeatText.find("No victory yet this session"),dAttempts=defeatText.find("Attempts: 1"),dHints=defeatText.find("Press {Confirm}: retry"),dTrailer=defeatText.find("suite-result ");
  require(dTitle<dOutcome && dOutcome<dTier && dTier<dBest && dBest<dAttempts && dAttempts<dHints && dHints<dTrailer,"the defeat lines order title, outcome, tier, best, attempts, hints, trailer");
  const std::vector<std::string> defeatLines=linesOf(defeatText);
  require(!defeatLines.empty() && defeatLines.back().rfind("suite-result ",0)==0,"the defeat trailer closes the card");
 }
 std::cout<<"boss suite S3 checks="<<checks<<" PASS\n";
 return 0;
}

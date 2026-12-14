// Guidance fixes (UX workstream 2, audit-guidance.md F1/F2/F4-F12/F14-F16/
// F18/F19, plus the K1 audit's L3 Done-card corrections from
// audit-fight-ux.md, folded into the F6 card): the objective derivation, circle prompts, victory banners,
// Miss Ramen counting, map header/routing, journal total, ticket path,
// and the spawn goal statement. Every fix is text-only: no save, JNI,
// Java, canon-doc, or engine change. Each group pins the exact wording
// the player reads, the C2 rule (no undiscovered boss name), the Geno
// rule (no bare name in display text), restore-equivalence of the
// derivation, and the F10 banner's appearance through the real fight
// path including the ambientText contention case.
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/opening.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const char* frag) { return s.find(frag)==std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void defeatRecord(Session& s,BossId id,bool discovered=true) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=discovered; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  defeatRecord(s,def.id); ++n;
 }
}
static void grantGoldenDefeat(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
static void governN(Session& s,int n,std::array<ProfileId,12>& ids) {
 ProfileStore store;
 for(int i=0;i<n;i++) {
  ProfileId id=0;
  require(storeCreateProfile(store,i,std::string("P")+std::to_string(i),id),"create profile for governed session");
  ids[static_cast<std::size_t>(i)]=id;
 }
 storeConfirmCommitted(store);
 s.beginProfileRestore();
 require(s.restoreProfiles(storeSave(store)),"roster restore for governed session");
 s.beginCampaignRestore();
 s.assignFreshCampaignId(123456789ull);
 for(int i=0;i<n;i++) require(s.bindSlotProfile(i,ids[static_cast<std::size_t>(i)]),"bind slot");
 require(s.profileGoverned(),"governed");
}
// Round-trip every record the objective derivation reads, into a fresh
// session, and require the identical goal and destination. The
// derivation is pure over durable state, so the restored session must
// agree exactly. The world copy is normalized for visited/visits
// consistency (direct area assignment in test setup does not travel);
// the normalization touches no derivation input (the objective routes
// over the full graph, never the visited mask).
static void checkRestored(const Session& s,const char* what) {
 DistrictWorld w=s.world;
 w.visited|=1u;
 w.visited|=(1u<<static_cast<unsigned>(w.area));
 if(w.visits[0]<=0) w.visits[0]=1;
 if(w.visits[static_cast<std::size_t>(w.area)]<=0) w.visits[static_cast<std::size_t>(w.area)]=1;
 for(int i=0;i<10;i++) {
  if((w.visited&(1u<<static_cast<unsigned>(i)))!=0 && w.visits[static_cast<std::size_t>(i)]<=0) w.visits[static_cast<std::size_t>(i)]=1;
  if(w.visits[static_cast<std::size_t>(i)]>0) w.visited|=(1u<<static_cast<unsigned>(i));
 }
 HEAP_SESSION(r);
 require(loadProgress(saveProgress(s.progress),r.progress),"restore progress for goal equivalence");
 require(loadBossProgress(saveBossProgress(s.bossProgress),r.bossProgress),"restore boss progress for goal equivalence");
 require(loadDomainState(saveDomainState(s.domain),r.domain),"restore domain for goal equivalence");
 require(loadWorld(saveWorld(w),r.world),"restore world for goal equivalence");
 require(loadMissRamenInterior(saveMissRamenInterior(s.missInterior),r.missInterior),"restore interior for goal equivalence");
 require(loadConvergence(saveConvergence(s.convergence),r.convergence),"restore convergence for goal equivalence");
 require(r.explorationGoal()==s.explorationGoal(),what);
 require(r.objectiveArea()==s.objectiveArea(),what);
}
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<1500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
// Land the killing egg on a grounded Golden Chicken (golden_rematch
// pattern): wait for it to land, pin it on the egg's path, re-pin.
static void killGoldenWithEgg(Session& s,unsigned presence) {
 s.regional->setBossHealth(5);
 int t=0;
 for(;t<400 && s.regionalActive();t++) {
  auto& boss=std::get<GoldenChickenEncounter>(s.regional->enc).boss;
  s.regional->setBossPos(0,-2);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto in=idle();
  bool eggActive=false;
  for(const auto& e:s.regional->arena().eggs) if(e.active) eggActive=true;
  if(boss.height<=1.3f && !eggActive) in[0].fire=true;
  s.step(in,presence);
 }
 require(!s.regionalActive(),"the rematch ends on the killing egg");
}
// Kill a regional/pig fight through the production step path: 1 HP,
// boss pinned on the egg's path, re-aimed and re-fired until the
// fight ends (the Golden pattern, minus the phase handling).
static void killRegional(Session& s,unsigned presence) {
 s.regional->setBossHealth(1);
 int t=0;
 for(;t<600 && s.regionalActive();t++) {
  s.regional->setBossPos(0,-2);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto in=idle();
  bool eggActive=false;
  for(const auto& e:s.regional->arena().eggs) if(e.active) eggActive=true;
  if(s.regional->bossHeight()<=1.3f && !eggActive) in[0].fire=true;
  s.step(in,presence);
 }
 require(!s.regionalActive(),"the regional fight ends on the killing egg");
}
int main() {
 // --- Shared venue + area table (F2/F15): every seal holder has the
 // worldText landmark label as its venue; nothing else has one. ---
 {
  static const std::pair<BossId,const char*> want[]={
   {BossId::KettleWarden,"pressure house"},{BossId::CensusHen,"ledger office"},
   {BossId::Glassbeak,"glass garden"},{BossId::RailConductor,"Union Station platform"},
   {BossId::BrineMatriarch,"lake shallows"},{BossId::ChalkComb,"geometry hall"},
   {BossId::LatticeBantam,"machine shop"},{BossId::BlizzardBroody,"Elm Park snowfield"},
   {BossId::OrchardHen,"orchard"},{BossId::ChimneyRooster,"chimneyworks"},
   {BossId::Bellringer,"bell tower"},{BossId::ArchivistChick,"library stacks"},
   {BossId::BrothBroker,"trading floor"},{BossId::LanternFowl,"lantern house"}};
  for(const auto& w:want) require(bossVenue(w.first)!=nullptr && std::string(bossVenue(w.first))==w.second,"venue table names the landmark label");
  require(bossVenue(BossId::GoldenChicken)==nullptr,"the Golden Chicken has no venue");
  require(bossVenue(BossId::ChashuEmperor)==nullptr && bossVenue(BossId::TonkotsuTitan)==nullptr && bossVenue(BossId::TruffleTyrant)==nullptr,"pigs have no venue");
  require(bossVenue(BossId::SusanoChicken)==nullptr && bossVenue(BossId::Count)==nullptr,"Susano and Count have no venue");
  require(std::string(areaShortPhrase(AreaId::PortlandStreet))=="on Portland Street","Portland phrase");
  require(std::string(areaShortPhrase(AreaId::Market))=="in the Market","Market phrase");
  require(std::string(areaShortPhrase(AreaId::QuinsigamondLake))=="at Quinsigamond Lake","Lake phrase");
  require(std::string(areaShortPhrase(AreaId::WorcesterCommon))=="on Worcester Common","Common phrase");
 }
 // --- NextSeal lines (F2/F15): district + area, venue in-area, C2. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true;
  defeatRecord(s,BossId::KettleWarden); defeatRecord(s,BossId::CensusHen); defeatRecord(s,BossId::Glassbeak);
  require(s.explorationGoal()=="Next: A seal holder waits at Union Station, on Portland Street. Seals 3/14. Take the west gate. A boss waits just inside. Press Square to return to the Market if you need to leave.","undiscovered next seal names district + area, no boss name");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered=true;
  require(s.explorationGoal()=="Next: The Rail Conductor holds a seal at Union Station, on Portland Street. Seals 3/14. Take the west gate. A boss waits just inside. Press Square to return to the Market if you need to leave.","discovered next seal names the holder, district + area");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,1); s.progress.openingVictory=true;
  for(auto id:{BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,BossId::RailConductor,BossId::BrineMatriarch}) defeatRecord(s,id);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].discovered=true;
  require(s.explorationGoal()=="Next: The Chalk Comb holds a seal at the geometry hall, here on Worcester Common. Seals 5/14. Walk to the geometry hall, step inside Geometry Hall Ramen Lecture, and press Confirm (X) to step inside, walk to the counter, and order the Axiom Chalk-Dusted Shoyu.","in-area seal names the venue and the walk");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].discovered=false;
  const auto hidden=s.explorationGoal();
  require(has(hidden,"A seal holder waits at the geometry hall, here on Worcester Common. Seals 5/14."),"undiscovered in-area seal names the venue only");
  require(lacks(hidden,"Chalk Comb"),"undiscovered in-area seal names no boss");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); s.progress.openingVictory=true;
  require(s.explorationGoal()=="Next: A seal holder waits at the pressure house, here in the Canal District. Seals 0/14. Walk to the pressure house, step inside its ramen shop, and press Confirm (X) to step inside, walk to the counter, and order.","undiscovered Kettle in-area names the pressure house");
  s.world.area=AreaId::Market;
  require(s.explorationGoal()=="Next: A seal holder waits in Canal District. Seals 0/14. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","same-name district/area keeps the district-only form");
 }
 {
  // C2 sweep: each seal holder as the undiscovered next seal, from the
  // Market, names no boss at all (all 19 display names absent).
  for(const auto& def:kBossDefs) {
   if(std::string(def.tier)!="regional") continue;
   HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true;
   for(const auto& earlier:kBossDefs) {
    if(std::string(earlier.tier)!="regional" || earlier.id==def.id) continue;
    if(static_cast<int>(earlier.id)<static_cast<int>(def.id)) defeatRecord(s,earlier.id);
   }
   const auto goal=s.explorationGoal();
   for(const auto& other:kBossDefs) require(lacks(goal,other.displayName),"undiscovered next-seal line names no boss");
   require(has(goal,"Seals "),"undiscovered next-seal line keeps the count");
  }
 }
 {
  // Technocopia origin: guidance hardening (2026-12-09) replaced
  // the bare Travel fallback with the exit step, never ". .".
  HEAP_SESSION(s); exploreIn(s,AreaId::TechnocopiaLobby,1); s.progress.openingVictory=true;
  const auto goal=s.explorationGoal();
  // RT-12 (Grok Bot, 2026-12-14): the first seal is the Kettle Warden in the
   // Canal District; while Portland's Rail Conductor still guards the east
   // gate the guard-aware route leaves Portland by the south gate, so the
   // interior line now names that gate instead of the guarded east gate.
   require(has(goal,"Exit to Portland Street, then take the south gate via Green Street and Franklin Street."),"Technocopia NextSeal names the exit step");
  require(lacks(goal,". ."),"Technocopia NextSeal has no empty direction");
 }
 // --- DomainCharge (F1) + early-unlock note (F7). ---
 auto domainChargeState=[&](AreaId area,bool charge,bool convComplete) {
  HEAP_SESSION(s); exploreIn(s,area,1); s.progress.openingVictory=true;
  grantSeals(s,14); grantGoldenDefeat(s);
  require(unlockDomain(s.domain),"domain unlocked for the charge state");
  s.domain.domainChargeAvailable=charge;
  s.convergence.complete=convComplete;
  if(convComplete) s.convergence.stepsDone=7;
  require(s.objectiveState().phase==Session::ObjectivePhase::DomainCharge,"the state is DomainCharge");
  return s.explorationGoal();
 };
 {
  const auto inMarket=domainChargeState(AreaId::Market,true,false);
  require(inMarket=="Next: The Domain is awake. Order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter here in the Market, and press Confirm during the fight to spend the Domain charge. Winning with the charge spent opens the secret gate. The Domain already woke at your first victory, so the Convergence ritual is not needed to open the gate.","charge available in Market names the rematch, the input, the gate, and the early-unlock note");
  const auto remote=domainChargeState(AreaId::WorcesterCommon,true,false);
  require(has(remote,"Return to the Worcester Public Market, order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter, and press Confirm during the fight to spend the Domain charge.") && has(remote,"Take the east gate.") && has(remote,"The Domain already woke at your first victory"),"charge available elsewhere names the return, the input, the hop, and the note");
  const auto spent=domainChargeState(AreaId::Market,false,false);
  require(has(spent,"The Domain charge is spent for today. Rest until morning at the ramen counter to restore it, then order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter and press Confirm during the fight to spend it.") && has(spent,"The Domain already woke"),"spent charge names rest and keeps the note");
  const auto ritualUnlock=domainChargeState(AreaId::Market,true,true);
  require(lacks(ritualUnlock,"already woke"),"ritual-unlocked Domain shows no early-unlock note");
  const auto spentRitual=domainChargeState(AreaId::Market,false,true);
  require(has(spentRitual,"spent for today") && lacks(spentRitual,"already woke"),"spent charge after the ritual shows no note");
  require(lacks(inMarket,". .") && lacks(remote,". ."),"DomainCharge lines never end in an empty direction");
 }
 {
  // Golden rematch prompt: the spend sentence only in DomainCharge
  // with a live charge.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true;
  grantSeals(s,14); grantGoldenDefeat(s);
  require(unlockDomain(s.domain),"domain unlocked for the prompt state");
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  const auto charged=s.bossPromptLines(1);
  require(has(charged,"Step inside Kuru Kuru Ramen Counter. Press Confirm to enter, walk to the counter, and order The Four-Ajitama Bowl again. Press Confirm during the fight to spend the Domain charge."),"DomainCharge prompt names the spend input");
  s.domain.domainChargeAvailable=false;
  require(s.bossPromptLines(1)==playerLabel(0)+": Step inside Kuru Kuru Ramen Counter. Press Confirm to enter, walk to the counter, and order The Four-Ajitama Bowl again.","spent charge keeps the plain rematch prompt");
  HEAP_SESSION(g); exploreIn(g,AreaId::Market,1); g.progress.openingVictory=true; grantSeals(g,14);
  g.world.walkers[0].x=-5.f; g.world.walkers[0].z=-2.f;
  require(g.bossPromptLines(1)==playerLabel(0)+": Step inside Kuru Kuru Ramen Counter. Press Confirm to enter, walk to the counter, and order The Four-Ajitama Bowl again.","GoldenRematch phase keeps the plain rematch prompt");
 }
 // --- Convergence purpose (F7) + early-unlock invisibility. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true;
  grantSeals(s,14); grantGoldenDefeat(s);
  require(s.objectiveState().phase==Session::ObjectivePhase::Convergence,"locked Domain after the rematch is Convergence");
  require(s.explorationGoal()=="Next: Begin the Ramen Convergence at Worcester Common to wake the Domain. Seven bowls, one press each, at the convergence circle on the east side. Take the west gate.","remote Convergence names purpose, bowls, and circle");
  s.world.area=AreaId::WorcesterCommon;
  require(s.explorationGoal()=="Next: Begin the Ramen Convergence here at Worcester Common to wake the Domain. Seven bowls, one press each, at the convergence circle on the east side. Press Confirm at the circle to offer the next bowl.","in-area Convergence names the press");
 }
 {
  // Early-unlock path: the guide shows no Convergence line anywhere
  // (the ritual is invisible), the objective carries the F7 note, and
  // the F16 circle prompt still surfaces the runnable ritual.
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,1); s.progress.openingVictory=true;
  grantSeals(s,14); grantGoldenDefeat(s);
  require(unlockDomain(s.domain),"early unlock via the domain show");
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  const auto guide=s.explorationGuideText(1);
  require(lacks(guide,"Convergence circle"),"early-unlock guide shows no Convergence line");
  require(has(guide,"The Domain already woke at your first victory"),"early-unlock objective notes the ritual is unneeded");
  require(has(s.circlePromptLines(1),"offer Convergence bowl 1 of 7"),"early-unlock circle prompt surfaces the runnable ritual");
 }
 // --- Recovery (F9/F12/F14) + Southbridge objective (F5). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat;
  const auto goal=s.explorationGoal();
  require(has(goal,"Next: The errand: finish the tour at Miss Ramen on Southbridge Street. Take the west gate."),"errand line drops the bare name");
  require(lacks(goal,"Geno"),"errand line mentions no name at all");
  s.world.area=AreaId::TechnocopiaLobby;
  require(has(s.explorationGoal(),"The errand: finish the tour at Miss Ramen on Southbridge Street. Exit to Portland Street, then take the south gate."),"Technocopia errand line drops the bare name");
  s.world.area=AreaId::Canal;
  require(has(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"guarded-pocket errand line keeps the retreat");
  require(lacks(s.explorationGoal(),"Geno"),"guarded-pocket errand line mentions no name");
  s.world.area=AreaId::SouthbridgeStreet;
  require(s.explorationGoal()=="Next: Miss Ramen is the lunch car diner on the west side. Press Confirm (X) to examine it, step inside, and finish the tour. Looks left outside: 5 of 5. Do not leave Southbridge Street until the tour is done.","Southbridge objective states the diner action plus the remaining-press counter (wayfinding re-pin: the five-times prose is subsumed by the counter; the do-not-leave clause is kept)");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat;
  s.missInterior.sequenceComplete=true;
  require(s.explorationGoal()=="Next: The errand is done. 1) Press Square (Collect) to open the ramen counter (anywhere else, Square returns you to the Market first; press it again there to open the counter). 2) Tickets: you started with 8, and the errand tour's #812 bowl needed no tickets; earn more by cooking (first cook +2 tickets), serving Mabel (first service +3 tickets), or winning fights. 3) On the counter's Kitchen & Regulars tab, talk to Mabel, ask her to clarify her order, cook a bowl grading 60 or better, and serve it to her. 4) Open the Bowl Builder (touch button or pause menu, with the counter open) to strengthen your bowl and equipment. 5) Eat until Satisfied (fullness 60 or more). 6) Choose \"Challenge the Golden Chicken again\" when ready; it is not gated by tickets, Level 2, or Satisfied.","errand-done Market line names the counter action");
  s.world.area=AreaId::PortlandStreet;
  require(s.explorationGoal()=="Next: The errand is done. 1) Press Square (Collect) to return to the Market from anywhere, Technocopia included, then press Square again to open the ramen counter. 2) Tickets: you started with 8, and the errand tour's #812 bowl needed no tickets; earn more by cooking (first cook +2 tickets), serving Mabel (first service +3 tickets), or winning fights. 3) On the counter's Kitchen & Regulars tab, talk to Mabel, ask her to clarify her order, cook a bowl grading 60 or better, and serve it to her. 4) Open the Bowl Builder (touch button or pause menu, with the counter open) to strengthen your bowl and equipment. 5) Eat until Satisfied (fullness 60 or more). 6) Choose \"Challenge the Golden Chicken again\" when ready; it is not gated by tickets, Level 2, or Satisfied.","errand-done remote line names Collect + the counter action");
  s.world.area=AreaId::TechnocopiaResearch;
  require(s.explorationGoal()=="Next: The errand is done. 1) Press Square (Collect) to return to the Market from anywhere, Technocopia included, then press Square again to open the ramen counter. 2) Tickets: you started with 8, and the errand tour's #812 bowl needed no tickets; earn more by cooking (first cook +2 tickets), serving Mabel (first service +3 tickets), or winning fights. 3) On the counter's Kitchen & Regulars tab, talk to Mabel, ask her to clarify her order, cook a bowl grading 60 or better, and serve it to her. 4) Open the Bowl Builder (touch button or pause menu, with the counter open) to strengthen your bowl and equipment. 5) Eat until Satisfied (fullness 60 or more). 6) Choose \"Challenge the Golden Chicken again\" when ready; it is not gated by tickets, Level 2, or Satisfied.","errand-done Technocopia line names the exit + the counter action");
  require(lacks(s.explorationGoal(),"Retry the chicken"),"no retry line keeps the old underspecified wording");
 }
 {
  // F6: mid-path to level 2, the errand-done line names the
  // remaining designed XP steps; at level 2 the clause drops.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat;
  s.missInterior.sequenceComplete=true; s.levels[0].level=1; s.levels[0].xp=50;
  require(has(s.explorationGoal(),"First cook 25 XP and Mabel's first service 25 XP reach Level 2."),"errand-done line names the level-2 XP steps mid-path");
  s.levels[0].level=2;
  require(lacks(s.explorationGoal(),"reach Level 2"),"errand-done line drops the XP steps at level 2");
 }
 {
  // F14 append: seals before the opening victory ride the Recovery
  // line; zero seals add nothing; the phase does not reorder.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat;
  defeatRecord(s,BossId::KettleWarden); defeatRecord(s,BossId::CensusHen);
  require(has(s.explorationGoal()," Seals: 2/14."),"seals before victory append to the errand line");
  require(s.objectiveState().phase==Session::ObjectivePhase::Recovery,"seals before victory do not reorder the phase");
  s.missInterior.sequenceComplete=true;
  require(has(s.explorationGoal()," Seals: 2/14."),"seals before victory append to the errand-done line");
  HEAP_SESSION(z); exploreIn(z,AreaId::Market,1); z.progress.defeats=1; z.progress.result=RunResult::Defeat;
  require(lacks(z.explorationGoal(),"Seals:"),"zero seals append nothing");
  HEAP_SESSION(f); exploreIn(f,AreaId::Market,1);
  require(f.explorationGoal()=="Next: Fight.","fresh game shows the opening step: the fight (Batch E)");
 }
 // --- Second defeat (F4) + lesson bowl wording (F5). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1;
  s.openingDefeatGuidance();
  require(has(s.ambientText,"Take the west gate to Portland Street, then the south gate to Southbridge Street") && has(s.ambientText,"Finish the tour, eat well"),"first-defeat lesson names the tour path");
  require(lacks(s.ambientText,"Bring bowls back"),"first-defeat lesson drops the inaccurate bowl promise");
  require(has(s.ambientText,"Tenka Manmen no Hasha"),"lesson header carries the full title");
  require(s.ambientTextTicks==1200,"lesson keeps its 1200-tick display");
  s.missInterior.sequenceComplete=true;
  s.openingDefeatGuidance();
  require(has(s.ambientText,"That chicken can wait. The errand is done. Eat well at the counter"),"second-defeat lesson names the done errand, not the route");
  require(lacks(s.ambientText,"Southbridge Street") && lacks(s.ambientText,"Miss Ramen"),"second-defeat lesson re-sends nobody to Miss Ramen");
  require(lacks(s.ambientText,"bowls are fetched"),"second-defeat lesson claims no unfetched bowls");
  require(has(s.ambientText,"sovereignty over the Sacred Ajitama"),"second-defeat lesson keeps the return");
 }
 {
  // The F4 branch keys on durable state: RTMISSIN round-trips it.
  MissRamenInterior m; m.sequenceComplete=true;
  MissRamenInterior loaded;
  require(loadMissRamenInterior(saveMissRamenInterior(m),loaded) && loaded.sequenceComplete,"RTMISSIN persists the errand-done flag");
 }
 // --- Miss Ramen counting (F5) through the production routing. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1);
  s.world.visits[7]=1;
  s.world.walkers[0].x=kMissRamenX; s.world.walkers[0].z=kMissRamenZ;
  require(s.missRamen.nearDiner(s.world.walkers,0) && !s.world.nearGate(0),"the test walker stands at the diner, clear of the gate");
  s.step(idle(),1); // clear the post-enter hold
  auto press=[&]() { auto in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1); };
  press();
  require(has(s.ambientText,"Examine 1 of 5. Stay on Southbridge Street until the tour is done; leaving restarts the count."),"first examine counts 1 of 5");
  press();
  require(has(s.ambientText,"Examine 2 of 5."),"second examine counts 2 of 5");
  // Leaving restarts the count: a new visit resets the per-visit counter.
  s.world.visits[7]=2;
  press();
  require(has(s.ambientText,"Examine 1 of 5."),"a new visit restarts the exterior count");
  for(int i=0;i<4;i++) press();
  require(has(s.ambientText,"Examine 5 of 5.") && s.missRamen.sequenceComplete,"fifth examine completes the exterior");
  // Playtest fix 2026-12-12: the next press steps inside the diner;
  // the tour is a counter menu item inside, counted the same way.
  press();
  require(s.shopVisit.active && s.shopVisit.isMiss(),"press after the exterior steps inside Miss Ramen");
  for(int t=0;t<400 && !s.shopVisit.nearCounter(0);t++) { auto in=idle(); in[0].z=-1.f; in[0].x=std::clamp(-s.shopVisit.x[0],-1.f,1.f); s.step(in,1); }
  require(s.shopVisit.nearCounter(0),"walk to June's counter inside");
  press();
  require(s.shopVisit.menuOpen && has(s.ambientText,"Take the tour with June"),"counter menu offers the tour");
  press();
  require(has(s.ambientText,"Tour beat 1 of 5."),"first interior beat counts 1 of 5");
  for(int i=0;i<3;i++) press();
  require(has(s.ambientText,"Tour beat 4 of 5."),"fourth interior beat counts 4 of 5");
  {
   // The step-4 beat text itself carries no count: exactly one "of 5".
   int n=0; std::size_t at=0;
   while((at=s.ambientText.find("of 5",at))!=std::string::npos) { ++n; at+=4; }
   require(n==1,"the count line does not duplicate the beat text");
  }
  press();
  require(has(s.ambientText,"Tour beat 5 of 5.") && s.missInterior.sequenceComplete,"fifth interior beat completes the tour");
  require(s.shopVisit.menuOpen && has(s.ambientText,"MISS RAMEN"),"ordering stays open at the counter after the tour, no beat wait");
  // The beat texts themselves are unchanged: counting rides the
  // routing site only.
  require(lacks(s.missRamen.text(1),"of 5") && lacks(s.missInterior.text(1),"of 5"),"beat texts carry no count of their own");
 }
 // --- Map header (F2) + unvisited first hop (F8). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,15);
  s.world.visited=1u<<static_cast<unsigned>(AreaId::Market);
  const auto m=mapText(s.world,s.bossProgress,AreaId::NorwichStreet);
  require(has(m,"Seals: 0/14. Defeat the seal holders to open the final Golden Chicken rematch."),"map header names the seal count and purpose");
  // RT-13 grid: Norwich is reached west through Portland Street and the Common.
  require(has(m,"No route yet: that district is unvisited. From here, take the west gate."),"unvisited objective names the first hop, not the area");
  require(lacks(m,"Norwich Street"),"unvisited destination stays unnamed (??? rule)");
  grantSeals(s,14);
  const auto done=mapText(s.world,s.bossProgress,AreaId::NorwichStreet);
  require(has(done,"Seals: 14/14.") && lacks(done,"Defeat the seal holders"),"completed seals drop the stale purpose sentence");
 }
 {
  // Open-world gates (4607abd): the lake is now the Market's south
  // neighbour, so the south-hop street pin reads from the Market.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,15);
  s.world.visited=1u<<static_cast<unsigned>(AreaId::Market);
  require(has(mapText(s.world,s.bossProgress,AreaId::QuinsigamondLake),"From here, take the south gate via Shrewsbury Street."),"south hop names its street");
  s.world.area=AreaId::PortlandStreet;
  s.world.area=AreaId::TechnocopiaLobby; s.world.visited=1u<<static_cast<unsigned>(AreaId::TechnocopiaLobby);
  require(has(mapText(s.world,s.bossProgress,AreaId::Canal),"From here, exit to Portland Street."),"lobby hop names the exit");
  require(has(mapText(s.world,s.bossProgress,AreaId::TechnocopiaResearch),"From here, take the elevator to floor 6."),"lobby hop upstairs names the elevator");
  s.world.area=AreaId::TechnocopiaResearch; s.world.visited=1u<<static_cast<unsigned>(AreaId::TechnocopiaResearch);
  require(has(mapText(s.world,s.bossProgress,AreaId::Canal),"From here, take the elevator to the lobby."),"research hop names the elevator down");
  s.world.visited=1023u; s.world.area=AreaId::Market;
  const auto routed=mapText(s.world,s.bossProgress,AreaId::NorwichStreet);
  require(has(routed,"Route to ") && lacks(routed,"No route"),"a real route shows no explanation line");
 }
 // --- Technocopia endgame directions (F11): all four phases, both
 // interiors, direction computed from Portland Street. ---
 {
  auto checkPhase=[&](AreaId origin) {
   HEAP_SESSION(s); exploreIn(s,origin,1); s.progress.openingVictory=true; grantSeals(s,14);
   // GoldenRematch (target Market: east gate from Portland).
   const auto rematch=s.explorationGoal();
   require(has(rematch,"Exit to Portland Street, then take the east gate.") && lacks(rematch,". ."),"GoldenRematch from Technocopia names the exit + east hop");
   // Convergence (target Common: west gate from Portland).
   grantGoldenDefeat(s);
   const auto conv=s.explorationGoal();
   require(has(conv,"Exit to Portland Street, then take the west gate.") && lacks(conv,". ."),"Convergence from Technocopia names the exit + west hop");
   // DomainCharge (target Market: east gate from Portland).
   require(unlockDomain(s.domain),"domain unlocked for the Technocopia charge state");
   const auto charge=s.explorationGoal();
   require(has(charge,"Exit to Portland Street, then take the east gate.") && lacks(charge,". ."),"DomainCharge from Technocopia names the exit + east hop");
   // SusanoGate (target Common: west gate from Portland).
   s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
   const auto gate=s.explorationGoal();
   require(has(gate,"Exit to Portland Street, then take the west gate.") && lacks(gate,". ."),"SusanoGate from Technocopia names the exit + west hop");
   s.bossProgress.susanoDiscovered=true;
   require(has(s.explorationGoal(),"face the Susano Chicken.") && has(s.explorationGoal(),"Exit to Portland Street"),"discovered SusanoGate from Technocopia keeps the exit direction");
  };
  checkPhase(AreaId::TechnocopiaLobby);
  checkPhase(AreaId::TechnocopiaResearch);
  // From Portland itself the same targets read plain gate words.
  HEAP_SESSION(p); exploreIn(p,AreaId::PortlandStreet,1); p.progress.openingVictory=true; grantSeals(p,14);
  require(has(p.explorationGoal(),"Take the east gate.") && lacks(p.explorationGoal(),"Exit to"),"Portland GoldenRematch reads a plain east gate");
 }
 // --- Circle prompts (F16). ---
 {
  // Ungoverned ritual: bowl numbers, per-player, guide composition.
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,15); s.progress.openingVictory=true;
  grantSeals(s,14); grantGoldenDefeat(s);
  s.convergence.stepsDone=2;
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  s.world.walkers[1].x=5.f; s.world.walkers[1].z=-2.f;
  s.world.walkers[2].x=0.f; s.world.walkers[2].z=0.f;
  const auto lines=s.circlePromptLines(15);
  require(has(lines,playerLabel(0)+": Press Confirm at the convergence circle to offer Convergence bowl 3 of 7."),"circle prompt names the next bowl for P1");
  require(has(lines,playerLabel(1)+": Press Confirm at the convergence circle to offer Convergence bowl 3 of 7."),"circle prompt names the next bowl for P2");
  require(lacks(lines,playerLabel(2)),"a player away from the circle reads no prompt");
  require(lacks(lines,"host"),"ungoverned ritual names no host");
  require(has(s.explorationGuideText(15),"offer Convergence bowl 3 of 7"),"circle prompt rides the guide head");
  s.convergence.stepsDone=6;
  require(has(s.circlePromptLines(15),"offer Convergence bowl 7 of 7."),"seventh bowl counts 7 of 7 ungoverned");
  s.world.area=AreaId::Market;
  require(s.circlePromptLines(15).empty(),"no circle prompt outside the Common");
 }
 {
  // Governed seventh bowl: host actionable + note, non-host note only.
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,3); s.progress.openingVictory=true;
  std::array<ProfileId,12> ids{};
  governN(s,2,ids);
  grantSeals(s,14); grantGoldenDefeat(s);
  s.convergence.stepsDone=6;
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  s.world.walkers[1].x=5.f; s.world.walkers[1].z=-2.f;
  require(s.hostSlot==0,"slot 0 hosts the governed session");
  const auto lines=s.circlePromptLines(3);
  require(has(lines,playerLabel(0)+": Press Confirm at the convergence circle to offer Convergence bowl 7 of 7. (The host offers the seventh bowl.)"),"host reads the actionable seventh-bowl line + note");
  require(has(lines,playerLabel(1)+": The host offers the seventh bowl."),"non-host reads the host-only note, not an actionable line");
  s.convergence.stepsDone=2;
  const auto early=s.circlePromptLines(3);
  require(has(early,playerLabel(0)+": Press Confirm") && has(early,playerLabel(1)+": Press Confirm") && lacks(early,"host"),"bowls 1-6 stay a shared ritual when governed");
 }
 {
  // Gate-open choice: offer step for all, accept host-only when
  // governed, fall-through to the ritual for a blocked non-host.
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,3); s.progress.openingVictory=true;
  grantSeals(s,14); grantGoldenDefeat(s);
  require(unlockDomain(s.domain),"domain unlocked for the gate state");
  s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
  require(susanoGateOpen(s.bossProgress,s.domain),"the secret gate stands open");
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  s.world.walkers[1].x=5.f; s.world.walkers[1].z=-2.f;
  require(has(s.circlePromptLines(3),"face the choice at the secret gate"),"open gate prompts the choice");
  require(lacks(s.circlePromptLines(3),"Susano"),"gate-open prompt names no boss");
  // Governed + active offer + ritual still runnable: the non-host's
  // press falls through to the ritual, so they read the bowl line.
  std::array<ProfileId,12> ids{};
  governN(s,2,ids);
  require(s.susanoChoice.offer(0),"the offer stands");
  s.convergence.stepsDone=2;
  const auto lines=s.circlePromptLines(3);
  require(has(lines,playerLabel(0)+": Press Confirm at the convergence circle to face the choice at the secret gate. (The host accepts the choice.)"),"host reads the actionable accept line + note");
  require(has(lines,playerLabel(1)+": Press Confirm at the convergence circle to offer Convergence bowl 3 of 7."),"blocked non-host reads the ritual line their press would honor");
  // Ritual complete: the blocked non-host reads the host note.
  s.convergence.complete=true; s.convergence.stepsDone=7;
  require(has(s.circlePromptLines(3),playerLabel(1)+": The host accepts the choice."),"blocked non-host with no ritual reads the host note");
  // After Susano falls, the gate branch is dead and the ritual (when
  // still runnable) prompts again.
  s.bossProgress.susanoDefeated=true; s.convergence.complete=false; s.convergence.stepsDone=2;
  require(has(s.circlePromptLines(3),"offer Convergence bowl 3 of 7"),"beaten Susano returns the prompt to the ritual");
 }
 {
  // Boss/circle overlap at (5,0): the trigger discs touch there, so
  // the point is inside both. A live Glassbeak plus a live circle is
  // unreachable in valid campaign states (both need all seals), so
  // the priority guard is pinned directly: the boss claims the press
  // while undefeated and releases it once beaten. With Glassbeak
  // beaten, the overlap point reads the circle line, proving the
  // point is inside the circle trigger.
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,1); s.progress.openingVictory=true;
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=0.f;
  require(s.bossSpotClaimsPress(0),"an undefeated boss at the overlap claims the press");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].defeated=true;
  require(!s.bossSpotClaimsPress(0),"a beaten boss at the overlap releases the press");
  grantSeals(s,14); grantGoldenDefeat(s);
  require(has(s.circlePromptLines(1),"offer Convergence bowl 1 of 7"),"the overlap point reads the circle line once the boss is beaten");
  // Ritual not earned: silence.
  HEAP_SESSION(n); exploreIn(n,AreaId::WorcesterCommon,1); n.progress.openingVictory=true;
  n.world.walkers[0].x=5.f; n.world.walkers[0].z=-2.f;
  require(n.circlePromptLines(1).empty(),"no prompt before the campaign earns the ritual");
 }
 // --- Ticket earning path (F18). ---
 {
  Diner d; d.last=MealResult::NoTickets; d.lastItem=0;
  // Economy depth 5: the line also states the shortfall.
  const std::string nt=resultText(d);
  require(nt.rfind("Not enough noodle tickets for "+std::string(kMenu[0].name)+": need ",0)==0,"counter NoTickets states the shortfall");
  require(nt.find("Earn tickets by cooking (first cook +2), serving Mabel (first service +3), or winning fights.")!=std::string::npos,"counter NoTickets names cooking, Mabel, and fight sources");
  d.last=MealResult::Ordered;
  require(lacks(resultText(d),"Win fights"),"other results stay unchanged");
  const std::string mt=MissRamenInterior::missResultText(MealResult::NoTickets,0,d);
  require(mt.rfind("Not enough noodle tickets for "+std::string(kMissMenu[0].name)+": need ",0)==0,"Miss Ramen NoTickets states the shortfall");
  require(mt.find("Win fights to earn tickets.")!=std::string::npos,"Miss Ramen NoTickets names the earning path");
 }
 // --- Journal total (F19). ---
 {
  QuestLog log; log.discover(0); log.activate(0); log.complete(0,3);
  require(has(questJournalText(log),"Complete: 1/1 known, of 24 quests."),"journal footer states the 24-quest total");
  log.discover(1);
  require(has(questJournalText(log),"Complete: 1/2 known, of 24 quests."),"journal footer counts known quests");
  QuestLog empty;
  require(has(questJournalText(empty),"No quests discovered yet."),"empty journal keeps its line");
 }
 // --- Campaign goal at spawn (F6) + Done-card corrections (K1-L3). ---
 {
  MarketOpening o=MarketOpening::newGame();
  o.arrivalPage=2;
  const auto page=openingText(o);
  require(has(page,"Beyond lunch, fourteen seal holders wait across Worcester, and the final Golden Chicken rematch waits behind them."),"arrival page 3 states the campaign goal");
  require(has(page,"Follow the steam."),"arrival page 3 keeps its lead");
  MovesTutorial t; t.lesson=TutorialLesson::Done;
  require(has(tutorialText(t),"The campaign: fourteen seal holders across Worcester, then the Golden Chicken rematch, and what lies past it."),"tutorial Done card states the campaign goal");
  // L3: qteSucceeded is party-wide (any player's miss fails it), so
  // the QTE line must not claim a per-player result; the scooter
  // line states the full rule (toggle, outdoors only, 2x) as the
  // world guide does.
  MovesTutorial ok; ok.lesson=TutorialLesson::Done; ok.qteRan=true; ok.qteSucceeded=true;
  const auto okCard=tutorialText(ok);
  require(has(okCard,"Practice prompts: clean. Every prompt was answered."),"Done card success line is party-accurate");
  require(lacks(okCard,"You answered both"),"Done card claims no per-player QTE result");
  MovesTutorial missed; missed.lesson=TutorialLesson::Done; missed.qteRan=true; missed.qteSucceeded=false;
  const auto missCard=tutorialText(missed);
  require(has(missCard,"Practice prompts: a prompt was missed. In a real fight, a missed prompt means a hit."),"Done card miss line is party-accurate and keeps the stakes");
  require(lacks(missCard,"one got away"),"Done card drops the per-player miss wording");
  require(lacks(tutorialText(t),"Practice prompts"),"a skipped QTE lesson shows no QTE line");
  require(has(okCard,"{Dodge} mounts or dismounts the scooter (2x walking speed, outdoors only)."),"Done card states the full scooter rule");
  require(lacks(okCard,"rides the scooter"),"Done card drops the scooter shorthand");
  // The card still fits the tutorial focus budget on the measured
  // (success) variant: 6 lines, 400 chars, 230 per line.
  {
   std::size_t lines=1,longest=0,at=0;
   for(std::size_t i=0;i<=okCard.size();i++) if(i==okCard.size() || okCard[i]=='\n') { longest=std::max(longest,i-at); at=i+1; if(i<okCard.size()) ++lines; }
   require(lines<=6 && okCard.size()<=400 && longest<=230,"Done card fits the tutorial focus budget");
  }
 }
 // --- Restore equivalence: the derivation reproduces exactly. ---
 {
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat;
   defeatRecord(s,BossId::KettleWarden);
   checkRestored(s,"Recovery + seals restores the identical objective");
   s.missInterior.sequenceComplete=true; s.world.area=AreaId::PortlandStreet;
   checkRestored(s,"Recovery-done restores the identical objective");
  }
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); s.progress.openingVictory=true; s.progress.victories=1;
   defeatRecord(s,BossId::KettleWarden); defeatRecord(s,BossId::CensusHen); defeatRecord(s,BossId::Glassbeak);
   s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered=true;
   checkRestored(s,"NextSeal remote restores the identical objective");
   s.world.area=AreaId::WorcesterCommon;
   for(auto id:{BossId::RailConductor,BossId::BrineMatriarch}) defeatRecord(s,id);
   s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChalkComb)].discovered=true;
   checkRestored(s,"NextSeal in-area restores the identical objective");
  }
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::TechnocopiaLobby,1); s.progress.openingVictory=true; s.progress.victories=1; grantSeals(s,14);
   checkRestored(s,"GoldenRematch from Technocopia restores the identical objective");
   grantGoldenDefeat(s);
   checkRestored(s,"Convergence restores the identical objective");
   require(unlockDomain(s.domain),"domain unlocked for restore equivalence");
   s.domain.domainChargeAvailable=false;
   checkRestored(s,"DomainCharge spent restores the identical objective");
   s.domain.domainChargeAvailable=true; s.convergence.complete=true; s.convergence.stepsDone=7;
   checkRestored(s,"DomainCharge ritual-unlocked restores the identical objective");
   s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1; s.domain.domainChargeAvailable=false; // spent today: the gate stands open, the charge is gone
   checkRestored(s,"SusanoGate restores the identical objective");
   s.bossProgress.susanoDefeated=true; s.bossProgress.susanoDiscovered=true; s.bossProgress.susanoChallengeUnlocked=true; s.bossProgress.susanoBestStage=5;
   checkRestored(s,"Complete restores the identical objective");
  }
 }
 // --- Victory banners (F10) through the real fight path. ---
 {
  // Regional victory: seal count, 240 ticks, decays on exploring ticks.
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare,1);
  require(s.startRegionalFight(BossId::ArchivistChick,1),"the Archivist fight starts");
  resolveIntro(s,1);
  killRegional(s,1);
  // The boss's outro line leads (c93deca); the F10 banner follows it,
  // and the whole victory text holds for 320 ticks.
  require(s.ambientText.rfind("The Archivist Chick: ",0)==0 && has(s.ambientText,"\nThe Archivist Chick is beaten. Seals 1/14."),"regional victory banners the seal count after the outro");
  require(s.ambientTextTicks==320,"regional banner shows for 320 ticks");
  // Decay in the Market with the day's Broth Walker roll already spent,
  // so no other system can claim the transient line mid-decay.
  s.world.area=AreaId::Market;
  s.brothWalkers.lastEventDay=s.clock.day;
  s.step(idle(),1);
  require(s.ambientTextTicks==319 && has(s.ambientText,"is beaten"),"banner decays on exploring ticks");
  for(int i=0;i<319;i++) s.step(idle(),1);
  require(s.ambientText.empty() && s.ambientTextTicks==0,"banner clears after 320 exploring ticks");
 }
 {
  // Pig victory: no seal, gate-open variant via kGateGuards.
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare,1);
  require(s.startRegionalFight(BossId::ChashuEmperor,1),"the Chashu fight starts");
  resolveIntro(s,1);
  killRegional(s,1);
  require(has(s.ambientText,"\nThe Chashu Emperor is beaten. No seal, but the gate it guarded stands open."),"pig victory banners the opened gate");
  require(sealCount(s.bossProgress)==0,"a pig victory grants no seal");
 }
 {
  // Golden victory without the Domain: plain beaten line, gate closed.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  s.step(idle(),1);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside Kuru Kuru
  require(s.shopVisit.active && !s.regionalActive(),"rematch press steps inside");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  require(s.shopVisit.nearCounter(0),"walked to the Kuru Kuru counter");
  s.step(idle(),1); s.step(press,1);
  require(s.shopVisit.menuOpen,"counter menu opens at Kuru Kuru");
  s.step(idle(),1); s.step(press,1); // order
  require(s.regionalActive(),"the rematch starts");
  resolveIntro(s,1);
  killGoldenWithEgg(s,1);
  require(has(s.ambientText,"The Golden Chicken is beaten.") && lacks(s.ambientText,"secret gate"),"non-Domain Golden victory reads the plain beaten line");
  require(!susanoGateOpen(s.bossProgress,s.domain),"non-Domain victory leaves the gate closed");
 }
 {
  // Domain victory: the gate banner OVERWRITES the live LIMITLESS
  // line (contention case: fight ticks never decay ambientText).
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  require(unlockDomain(s.domain),"domain unlocked for the Domain victory");
  s.step(idle(),1);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside Kuru Kuru
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive(),"the rematch starts");
  resolveIntro(s,1);
  s.step(idle(),1);
  auto use=idle(); use[0].interact=true; s.step(use,1);
  require(has(s.ambientText,"LIMITLESS AJITAMA"),"the spend line is live mid-fight");
  killGoldenWithEgg(s,1);
  require(has(s.ambientText,"The secret gate stands open at Worcester Common. Face what waits beyond it.") && lacks(s.ambientText,"LIMITLESS"),"Domain victory banners the gate opening over the spend line");
  require(s.ambientTextTicks==320,"gate banner shows for 320 ticks");
  require(susanoGateOpen(s.bossProgress,s.domain),"the gate stands open after the Domain victory");
  // The banner is transient: no save record carries it.
  HEAP_SESSION(r);
  require(loadBossProgress(saveBossProgress(s.bossProgress),r.bossProgress),"restore after the banner");
  require(r.ambientText.empty() && r.ambientTextTicks==0,"a restored session starts with no banner");
 }
 {
  // Repeat Domain win with the gate already open: no re-announcement.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantSeals(s,14); grantGoldenDefeat(s);
  require(unlockDomain(s.domain),"domain unlocked for the repeat win");
  s.domain.domainActivatedOnFinalGolden=true; s.domain.worldDay=2; s.domain.domainLastSpentDay=1; // spent on an earlier day: today's charge is fresh
  require(susanoGateOpen(s.bossProgress,s.domain),"the gate already stands open");
  require(s.startGoldenRematch(1),"the repeat rematch starts");
  resolveIntro(s,1);
  s.step(idle(),1);
  auto use=idle(); use[0].interact=true; s.step(use,1);
  require(s.regional->arena().domainActive,"the charge spends in the repeat");
  killGoldenWithEgg(s,1);
  require(has(s.ambientText,"The Golden Chicken is beaten.") && lacks(s.ambientText,"secret gate"),"repeat Domain win reads the plain beaten line");
 }
 {
  // A wipe banners nothing.
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare,1);
  require(s.startRegionalFight(BossId::ArchivistChick,1),"the Archivist fight starts");
  resolveIntro(s,1);
  s.regional->arena().players[0].health=0;
  s.step(idle(),1);
  require(!s.regionalActive(),"the fight ends on the wipe");
  require(lacks(s.ambientText,"is beaten") && lacks(s.ambientText,"secret gate stands open"),"a wipe shows no victory banner");
 }
 {
  // Banner text unit: a name without "The " reads without doubling.
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,1);
  defeatRecord(s,BossId::Glassbeak);
  require(s.victoryBannerText(BossId::Glassbeak,false,false)=="Glassbeak is beaten. Seals 1/14.","Glassbeak banner uses the display name verbatim");
 }
 // --- Geno rule sweep: no new display string carries a bare name. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat;
  require(lacks(s.explorationGoal(),"Geno"),"Recovery goal carries no bare name");
  s.progress.openingVictory=true; grantSeals(s,14); grantGoldenDefeat(s);
  require(lacks(s.explorationGoal(),"Geno"),"Convergence goal carries no bare name");
  require(unlockDomain(s.domain),"domain unlocked for the Geno sweep");
  require(lacks(s.explorationGoal(),"Geno"),"DomainCharge goal carries no bare name");
  s.world.area=AreaId::WorcesterCommon; s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
  require(lacks(s.circlePromptLines(1),"Geno"),"circle prompt carries no bare name");
  require(lacks(s.bossPromptLines(1),"Geno"),"boss prompt carries no bare name");
  require(lacks(mapText(s.world,s.bossProgress),"Geno"),"map text carries no bare name");
 }
 std::cout<<"guidance_fixes: "<<checks<<" checks passed\n";
 return 0;
}

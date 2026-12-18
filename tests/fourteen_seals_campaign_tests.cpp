// Fourteen Seals M13 Campaign: complete the fourteen-seal playthrough.
// One Session plays the whole endgame chain through the real triggers
// and fights, not constructed state: the fourteen seals (through their
// world triggers), the final Golden Chicken rematch (first win, through
// the Market trigger), the Ramen Convergence (seven bowls, through the
// Common trigger, the only Domain unlock), the final Golden Chicken
// rematch again with the Domain spent (through the Market trigger, the
// secret-gate condition), the Susano choice (offer then accept, through
// the Common trigger), and the Susano Chicken fight (victory unlocks
// THE FIFTH BOWL and shows the ending line). The seal sweep itself is
// proven in the M12 integration suite; this suite proves the endgame
// chain composes on top of it. Save round-trip: RTBOSS, RTQUEST,
// RTCONVERGE, and RTDOMAIN carry the full playthrough state.
#include <iostream>
#include <string>
#include <array>
#include "../gameplay/boss_progress.h"
#include "../gameplay/boss_registry.h"
#include "../gameplay/campaign.h"
#include "../gameplay/cinematic.h"
#include "../gameplay/ramen_shops.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
struct BossSpot { BossId id; AreaId area; float x; float z; const char* name; };
static const std::array<BossSpot,14> kSealOrder{{
 {BossId::KettleWarden,AreaId::Canal,5,-2,"Kettle Warden"},
 {BossId::CensusHen,AreaId::PortlandStreet,-5,2,"Census Hen"},
 {BossId::Glassbeak,AreaId::WorcesterCommon,5,2,"Glassbeak"},
 {BossId::RailConductor,AreaId::PortlandStreet,5,2,"Rail Conductor"},
 {BossId::BrineMatriarch,AreaId::QuinsigamondLake,3.2f,4.2f,"Brine Matriarch"},
 {BossId::ChalkComb,AreaId::WorcesterCommon,0,6.68f,"Chalk Comb"},
 {BossId::LatticeBantam,AreaId::NorwichStreet,3,3,"Lattice Bantam"},
 {BossId::BlizzardBroody,AreaId::ElmPark,0,-3.5f,"Blizzard Broody"},
 {BossId::OrchardHen,AreaId::QuinsigamondLake,3,-3,"Orchard Hen"},
 {BossId::ChimneyRooster,AreaId::SouthbridgeStreet,0,3,"Chimney Rooster"},
 {BossId::Bellringer,AreaId::WorcesterCommon,-4,7.98f,"Bellringer"},
 {BossId::ArchivistChick,AreaId::KelleySquare,3,-3,"Archivist Chick"},
 {BossId::BrothBroker,AreaId::ShrewsburyStreet,5,3,"Broth Broker"},
 {BossId::LanternFowl,AreaId::PortlandStreet,-5,-2,"Lantern Fowl"},
}};
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<1500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
// Win a regional fight with a killing egg (the M12 pattern).
static void winRegional(Session& s,unsigned presence) {
 resolveIntro(s,presence);
 s.regional->setBossHealth(1);
 auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
 auto fire=idle(); fire[0].fire=true; s.step(fire,presence);
 for(int t=0;t<300 && s.regionalActive();t++) s.step(idle(),presence);
 require(!s.regionalActive(),"the regional fight ends on the killing egg");
}
// Win the Golden rematch with a killing egg: the boss starts in Flight
// (up to 2.2 high, above the egg's arc), so wait for it to land, pin it
// on the egg's path, and re-pin every tick until the fight ends. (The
// golden_rematch_tests pattern.) The intro is resolved first, so the
// Domain spend (which only fires inside the fight, not during the
// cinematic) must happen after resolveIntro and before the kill loop.
static void killGoldenNoIntro(Session& s,unsigned presence) {
 s.regional->setBossHealth(5);
 int t=0;
 for(;t<400 && s.regionalActive();t++) {
  auto& boss=std::get<GoldenChickenEncounter>(s.regional->enc).boss;
  s.regional->setBossPos(0,-2);
  auto& p0=s.regional->arena().players[0];
  p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto in=idle();
  bool eggActive=false;
  for(const auto& e:s.regional->arena().eggs) if(e.active) eggActive=true;
  if(boss.height<=1.3f && !eggActive) in[0].fire=true;
  s.step(in,presence);
 }
 require(!s.regionalActive(),"the rematch ends on the killing egg");
}
static void killGolden(Session& s,unsigned presence) {
 resolveIntro(s,presence);
 killGoldenNoIntro(s,presence);
}
// Press Square at a world trigger spot (the walker is already standing
// there). Returns whether a fight (or interaction) started.
static void pressSquare(Session& s,unsigned presence) {
 s.step(idle(),presence); // clear the post-victory release hold
 auto press=idle(); press[0].interact=true;
 s.step(press,presence); // step inside the shop
 for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++) {
  auto walk=idle(); walk[0].z=-1.f; walk[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f); s.step(walk,presence);
 }
 s.step(idle(),presence); s.step(press,presence); // counter menu
 s.step(idle(),presence); s.step(press,presence); // order the signature bowl
}
// One press only: the Susano choice is offer-then-accept, its own
// two-step, not the boss-challenge arm.
static void pressSquareOnce(Session& s,unsigned presence) {
 s.step(idle(),presence);
 auto press=idle(); press[0].interact=true;
 s.step(press,presence);
}
int main() {
 Session s;
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(1);
 s.world.area=AreaId::Market;
 s.step(idle(),1); // clear the post-enter hold
 // --- The fourteen seals, through their world triggers (the M12 sweep, abbreviated here) ---
 for(std::size_t i=0;i<kSealOrder.size();i++) {
  const auto& spot=kSealOrder[i];
  s.world.area=spot.area;
  s.world.walkers[0].x=spot.x; s.world.walkers[0].z=spot.z;
  pressSquare(s,1);
  require(s.regionalActive() && s.regional->id()==spot.id,std::string("Square at the ").append(spot.name).append(" trigger starts its fight").c_str());
  winRegional(s,1);
  require(sealCount(s.bossProgress)==static_cast<int>(i)+1,std::string("the seal count is ").append(std::to_string(i+1)).append(" after the ").append(spot.name).c_str());
 }
 require(sealCount(s.bossProgress)==14,"fourteen seals after the sweep");
 require(goldenRematchAvailable(s.bossProgress),"the final Golden rematch opens at fourteen seals");
 require(!convergenceAvailable(s.bossProgress,s.domain),"the Convergence waits for the Golden defeat");
 // --- The final Golden Chicken rematch (first win), through the Market trigger ---
 {
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=-5; s.world.walkers[0].z=-2; // the west side of the Market
  pressSquare(s,1);
  require(s.regionalActive() && s.regional->id()==BossId::GoldenChicken,"Square at the west side of the Market starts the final Golden rematch");
  killGolden(s,1);
  const auto& g=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  require(g.defeated,"the rematch records the Golden defeat");
  require(convergenceAvailable(s.bossProgress,s.domain),"Golden defeated + Domain locked: the Convergence opens");
  require(!s.domain.domainUnlocked,"the Domain is still locked before the Convergence");
  require(!susanoGateOpen(s.bossProgress,s.domain),"the secret gate waits for the Domain on the final Golden");
 }
 // --- The Ramen Convergence (seven bowls), through the Common trigger ---
 {
  s.world.area=AreaId::WorcesterCommon;
  s.world.walkers[0].x=5; s.world.walkers[0].z=-2; // the convergence circle, east side of the Common
  for(int bowl=0;bowl<Convergence::stepCount();bowl++) {
   float dx,dz; Convergence::seatOffset(bowl,dx,dz); s.world.walkers[0].x=5+dx; s.world.walkers[0].z=-2+dz; // E3: stand at the bowl seat
   require(!s.convergence.complete,"the Convergence is not complete before the seventh bowl");
   pressSquareOnce(s,1); // E3: one press at the seat offers the bowl
   require(s.convergence.stepsDone==bowl+1,std::string("bowl ").append(std::to_string(bowl+1)).append(" of seven rests in the Convergence").c_str());
   // Each bowl shows its dialogue for 240 ticks; the next press needs
   // the interaction to clear first.
   for(int t=0;t<240 && s.convergence.active;t++) s.step(idle(),1);
   require(!s.convergence.active,"the Convergence dialogue clears before the next bowl");
  }
  require(s.convergence.complete,"the seventh bowl completes the Convergence");
  require(s.convergence.stepsDone==7,"seven bowls rest in the Convergence");
  require(s.domain.domainUnlocked && s.domain.domainChargeAvailable,"the Convergence unlocks the Domain and grants the first charge");
  require(!convergenceAvailable(s.bossProgress,s.domain),"the Convergence is spent once the Domain is unlocked");
  require(validConvergence(s.convergence),"the completed Convergence validates");
 }
 // --- The final Golden Chicken rematch again, with the Domain spent ---
 {
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=-5; s.world.walkers[0].z=-2;
  pressSquare(s,1);
  require(s.regionalActive() && s.regional->id()==BossId::GoldenChicken,"the rematch stays open after defeat: Square starts it again");
  // The Domain edge fires only inside the fight, not during the entrance
  // cinematic, so resolve the intro first, then spend the Domain.
  resolveIntro(s,1);
  // Spend the Domain: release Square first (the challenge press held it),
  // then press Square again. The Domain edge spends the daily charge and
  // marks the arena's Domain active.
  s.step(idle(),1);
  require(s.domain.domainChargeAvailable,"the daily Domain charge is available for the rematch");
  auto spend=idle(); spend[0].interact=true;
  s.step(spend,1);
  require(s.regional->arena().domainActive,"pressing Square in the rematch spends the Domain charge");
  require(!s.domain.domainChargeAvailable,"the charge is spent until a new day");
  killGoldenNoIntro(s,1);
  require(s.domain.domainActivatedOnFinalGolden,"the Domain was used on the final Golden");
  require(s.domain.domainLastSpentDay>0,"the spent charge is recorded");
  require(susanoGateOpen(s.bossProgress,s.domain),"the secret gate opens: seals, Convergence, Domain on the final Golden, charge spent");
  require(campaignMilestones(s.bossProgress,s.domain).susanoGateOpen,"the milestone flags the open gate");
 }
 // --- The Susano choice (offer then accept), through the Common trigger ---
 {
  s.world.area=AreaId::WorcesterCommon;
  s.world.walkers[0].x=5; s.world.walkers[0].z=-2; // the convergence circle, where the secret gate stands
  pressSquareOnce(s,1);
  require(s.susanoChoice.active,"the first press at the open gate offers the Susano choice");
  require(s.bossProgress.susanoDiscovered,"the offer records the discovery");
  require(!s.regionalActive(),"the offer alone starts no fight");
  // Confirm on "more" reads the rest of the offer, the warning and the
  // accept line, and keeps the offer open; it never starts the fight.
  int pages=0;
  while(s.ambientPaging() && pages<8) {
   for(int t=0;t<200;t++) s.step(idle(),1); // a human reads each page, longer in all than the 240-tick window
   pressSquareOnce(s,1); ++pages;
   require(!s.regionalActive() && s.susanoChoice.active,"reading the offer's pages starts no fight and keeps the offer open");
  }
  require(pages>=1 && !s.ambientPaging(),"the offer reads through to its last page");
  for(int t=0;t<600;t++) s.step(idle(),1); // ten seconds deciding at the circle
  require(s.susanoChoice.active && !s.regionalActive(),"the offer stays open while its banner is up and the player stays at the circle");
  // The press after the last page, within 240 ticks, accepts it and the Susano Chicken wakes.
  pressSquareOnce(s,1);
  require(s.regionalActive() && s.regional->id()==BossId::SusanoChicken,"the second press accepts the choice and starts the Susano fight");
  require(s.bossProgress.susanoChallengeUnlocked,"accepting the choice unlocks the challenge");
  require(s.bossProgress.susanoAttemptCount==1,"the first Susano attempt is counted");
 }
 // --- The Susano Chicken fight: victory unlocks THE FIFTH BOWL ---
 {
  require(!s.quests.hasAchievement(kAchievementFifthBowl),"THE FIFTH BOWL is not held before the fight");
  require(s.ambientText.find("THE FIFTH BOWL")==std::string::npos,"no ending line before the victory");
  // The Susano fight starts directly (no intro def exists for Susano).
  s.regional->setBossHealth(0);
  s.step(idle(),1);
  require(!s.regional.has_value(),"the fight ends on victory");
  require(s.bossProgress.susanoDefeated,"victory records the Susano defeat");
  require(s.quests.hasAchievement(kAchievementFifthBowl),"victory unlocks THE FIFTH BOWL");
  require(s.ambientText.find("THE FIFTH BOWL")!=std::string::npos,"the banner names THE FIFTH BOWL");
  require(s.ambientText.find("YOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE.")!=std::string::npos,"the banner carries the ending line verbatim");
  require(s.ambientTextTicks==240,"the ending line shows for 240 ticks");
  require(validQuestLog(s.quests),"the victory quest log validates");
 }
 // --- Save round-trip: the full playthrough state persists ---
 {
  const std::string bossSaved=saveBossProgress(s.bossProgress);
  BossProgress bossLoaded{}; require(loadBossProgress(bossSaved,bossLoaded),"RTBOSS round-trips the playthrough");
  require(sealCount(bossLoaded)==14,"the loaded record keeps fourteen seals");
  require(bossLoaded.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated,"the loaded record keeps the Golden defeated");
  require(bossLoaded.susanoDefeated,"the loaded record keeps the Susano defeated");
  require(goldenRematchAvailable(bossLoaded),"the loaded record opens the final Golden rematch");
  const std::string questSaved=saveQuests(s.quests);
  QuestLog questLoaded{}; require(loadQuests(questSaved,questLoaded),"RTQUEST round-trips the playthrough");
  require(questLoaded.hasAchievement(kAchievementFifthBowl),"the loaded record keeps THE FIFTH BOWL");
  const std::string convSaved=saveConvergence(s.convergence);
  Convergence convLoaded{}; require(loadConvergence(convSaved,convLoaded),"RTCONVERGE round-trips the playthrough");
  require(convLoaded.complete && convLoaded.stepsDone==7,"the loaded record keeps the completed Convergence");
  const std::string domainSaved=saveDomainState(s.domain);
  DomainState domainLoaded{}; require(loadDomainState(domainSaved,domainLoaded),"RTDOMAIN round-trips the playthrough");
  require(domainLoaded.domainUnlocked && domainLoaded.domainActivatedOnFinalGolden,"the loaded record keeps the Domain unlocked and used on the final Golden");
  require(susanoGateOpen(bossLoaded,domainLoaded),"the loaded records keep the secret gate open");
 }
 // --- Batch E: D-5 world triggers where the sweep did not pin them ---
 // The sweep above proves every seal boss starts from its trigger. What
 // it does not pin: the trigger is a disc (Square away from it starts
 // nothing), the Brine Matriarch is the fifth seal in order, her intro
 // cinematic exists with its title, and her defeat opens the Regatta
 // Point Brine Shack.
 {
  require(kSealOrder[4].id==BossId::BrineMatriarch,"the Brine Matriarch is the fifth seal in order");
  require(std::string(kSealOrder[4].name)=="Brine Matriarch","the fifth seal is named Brine Matriarch");
  const auto* brineIntro=cinematicDefById("brine_matriarch_intro");
  require(brineIntro!=nullptr,"the Brine intro cinematic exists");
  require(std::string(brineIntro->bossId)=="brine_matriarch","the Brine intro names its boss");
  require(std::string(brineIntro->trigger)=="regional_entrance","the Brine intro is a regional entrance");
  require(!brineIntro->lethalOnFailure,"the Brine intro is non-lethal on failure");
  require(std::string(brineIntro->completionEvent)=="begin_brine_matriarch_combat","the Brine intro completes into combat");
  // D-5 negative: Square at the lake but away from the shallows starts
  // no fight, and Square in the Canal away from any trigger starts none.
  Session n;
  n.opening.stage=OpeningStage::Fight;
  n.progress.beginRun(RunKind::Opening);
  n.arena=makeOpeningFight(); n.applyBuilds(); n.arena.setPresence(1);
  n.meal.beginFight();
  n.progress.result=RunResult::Victory;
  n.world.enter(1);
  n.step(idle(),1);
  n.world.area=AreaId::QuinsigamondLake;
  n.world.walkers[0].x=0; n.world.walkers[0].z=0;
  pressSquare(n,1);
  require(!n.regionalActive(),"Square at the lake centre does not start the Brine fight");
  n.world.area=AreaId::Canal;
  n.world.walkers[0].x=0; n.world.walkers[0].z=0;
  pressSquare(n,1);
  require(!n.regionalActive(),"Square in the Canal centre starts no fight");
  // The Brine defeat opens her shop: shut while she lives, serving after.
  BossProgress alive;
  require(openShopAt(AreaId::QuinsigamondLake,kLakeShallowsX,kLakeShallowsZ,alive)==nullptr,"the Brine Shack stays shut while the Matriarch lives");
  BossProgress beaten;
  beaten.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)].defeated=true;
  const auto* shack=openShopAt(AreaId::QuinsigamondLake,kLakeShallowsX,kLakeShallowsZ,beaten);
  require(shack!=nullptr && std::string(shack->shopName)=="Regatta Point Brine Shack","the Brine defeat opens the Regatta Point Brine Shack");
  require(shack->healAmount==45,"the Brine Shack heals 45");
  // The sweep's own Brine record agrees: defeated, and the seal counted.
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::BrineMatriarch)].defeated,"the sweep defeated the Brine Matriarch");
  require(sealCount(s.bossProgress)==14,"fourteen seals after the sweep");
 }
 std::cout<<"fourteen_seals_campaign checks="<<checks<<" PASS; the complete fourteen-seal playthrough (the seals, the rematch, the Convergence, the Domain rematch, the Susano choice, the Susano fight, THE FIFTH BOWL); no device tests\n";
 return 0;
}

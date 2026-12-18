// Susano M9: the final Golden Chicken rematch. All fourteen seals open
// the rematch at the Market; the fight is a regional-style encounter over
// the Golden Chicken's three phases (one HP pool, transitions at the 2/3
// and 1/3 thresholds); victory records the Golden defeat that the Ramen
// Convergence (M10) requires, and a victory with Limitless Ajitama active
// records the secret-gate condition. The rematch is repeatable after
// defeat, so the party can return with the Domain after the Convergence.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
// Resolve the regional entrance cinematic the way a player would: wait
// for the prompt, dodge, wait for the QTE to finish. The encounter is
// frozen until the intro resolves.
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
// Defeat every regional chicken (all fourteen seals). A defeated record
// needs encountered + bestPhase>=1 to stay valid.
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  ++n;
 }
}
static const BossRecord& golden(const Session& s) { return s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)]; }
// Land the killing egg on a grounded Golden Chicken: the boss starts in
// Flight (up to 2.2 high, above the egg's arc), so wait for it to land,
// pin it on the egg's path, and re-pin every tick until the fight ends.
static void killWithEgg(Session& s,unsigned presence) {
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
int main() {
 // --- Registry: the Golden Chicken is the fifteenth chicken, tier golden ---
 {
  const auto* def=bossDef(BossId::GoldenChicken);
  require(def!=nullptr,"the Golden Chicken is in the registry");
  require(std::string(def->idStr)=="golden_chicken","the Golden Chicken's stable id");
  require(std::string(def->tier)=="golden","the Golden Chicken is tier golden, not regional");
  require(def->attackCount==10,"the Golden Chicken lists its ten established attacks");
  require(std::string(def->seal).empty(),"the Golden Chicken grants no seal");
  require(def->requiredForCampaign,"the Golden Chicken is required for the campaign");
  require(std::string(def->arenaId)=="market_arena","the Golden Chicken's arena is the Market");
  require(std::string(def->district)=="Worcester Public Market","the Golden Chicken's district is the Market");
  require(validBossRegistry(),"the registry still validates with the rematch in it");
 }
 // --- Campaign gates: the rematch opens at fourteen seals ---
 {
  BossProgress p;
  require(!goldenRematchAvailable(p),"no seals: the rematch is closed");
  require(!convergenceAvailable(p,DomainState{}),"no seals: the Convergence is closed");
  Session s; grantSeals(s,13);
  require(sealCount(s.bossProgress)==13,"thirteen seals counted");
  require(!goldenRematchAvailable(s.bossProgress),"thirteen seals: the rematch is still closed");
  require(!s.startGoldenRematch(1),"thirteen seals: the rematch cannot start");
  grantSeals(s,14);
  require(sealCount(s.bossProgress)==14,"fourteen seals counted");
  require(goldenRematchAvailable(s.bossProgress),"fourteen seals: the rematch opens");
  require(campaignStatus(s.bossProgress,s.domain).milestones.goldenRematchAvailable,"the campaign status reports the open rematch");
  require(!convergenceAvailable(s.bossProgress,s.domain),"the Convergence waits for the Golden defeat");
  auto& g=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  g.discovered=true; g.encountered=true; g.defeated=true; g.bestPhase=3; g.victoryCount=1;
  require(convergenceAvailable(s.bossProgress,s.domain),"Golden defeated + Domain locked: the Convergence opens");
  require(!susanoGateOpen(s.bossProgress,s.domain),"the secret gate waits for the Domain on the final Golden");
  DomainState d; d.domainUnlocked=true; d.domainActivatedOnFinalGolden=true; d.domainLastSpentDay=1;
  require(susanoGateOpen(s.bossProgress,d),"seals + Convergence + Domain on the final Golden: the secret gate opens");
  require(!susanoGateOpen(s.bossProgress,DomainState{}),"an unlocked-but-unused Domain leaves the gate closed");
 }
 // --- The rematch has its own entry: startRegionalFight refuses the Golden ---
 {
  Session s; grantSeals(s,14);
  require(!s.startRegionalFight(BossId::GoldenChicken,1),"the Golden Chicken cannot start through the regional path");
  require(!s.regionalActive(),"no fight started");
 }
 // --- Encounter HP scales with the party: 1200 solo, +600 per player ---
 {
  GoldenChickenEncounter solo{BossId::GoldenChicken,1200,600,1};
  require(solo.bossMaxHealth==1200 && solo.bossHealth==1200,"solo rematch: 1200 HP");
  GoldenChickenEncounter duo{BossId::GoldenChicken,1200,600,3};
  require(duo.bossMaxHealth==1500,"duo rematch: 1500 HP");
  GoldenChickenEncounter trio{BossId::GoldenChicken,1200,600,7};
  require(trio.bossMaxHealth==1800,"trio rematch: 1800 HP");
  GoldenChickenEncounter quad{BossId::GoldenChicken,1200,600,15};
  require(quad.bossMaxHealth==2100,"quad rematch: 2100 HP");
 }
 // --- Phase transitions fire at the HP thresholds, never skipping a phase ---
 {
  GoldenChickenEncounter enc{BossId::GoldenChicken,1200,600,1};
  require(enc.boss.phase==1 && enc.boss.state==BossState::Flight,"the rematch opens in phase 1, in flight");
  enc.bossHealth=801;
  enc.step(idle());
  require(enc.boss.phase==1,"801 HP: still phase 1");
  enc.bossHealth=800;
  enc.step(idle());
  require(enc.boss.phase==2 && enc.boss.state==BossState::Transition,"800 HP (2/3): Phoenix Flower begins");
  int t=0; for(;t<200 && enc.boss.state!=BossState::Approach;t++) { enc.arena.players[0].health=100; enc.step(idle()); }
  require(enc.boss.phase==2 && enc.boss.state==BossState::Approach,"the Phoenix transition completes into phase 2");
  enc.bossHealth=400;
  enc.step(idle());
  require(enc.boss.phase==3 && enc.boss.state==BossState::Transition,"400 HP (1/3): Poltriumph begins");
  t=0; for(;t<200 && enc.boss.state!=BossState::Approach;t++) { enc.arena.players[0].health=100; enc.step(idle()); }
  require(enc.boss.phase==3 && enc.boss.state==BossState::Approach,"the Poltriumph transition completes into phase 3");
  // Enraged follows the Arena rule (HP at or below a quarter).
  enc.bossHealth=301;
  enc.step(idle());
  require(!enc.boss.enraged,"301 HP: not enraged");
  enc.bossHealth=300;
  enc.step(idle());
  require(enc.boss.enraged,"300 HP (1/4): enraged");
 }
 // --- One massive hit cannot skip Phoenix Flower ---
 {
  GoldenChickenEncounter enc{BossId::GoldenChicken,1200,600,1};
  enc.bossHealth=100;
  enc.step(idle());
  require(enc.boss.phase==2,"a 100-HP hit from full still enters phase 2 first");
  int t=0; for(;t<300 && enc.boss.phase!=3;t++) { enc.arena.players[0].health=100; enc.step(idle()); }
  require(enc.boss.phase==3,"the same wound carries into Poltriumph after the first transition");
 }
 // --- A kill that lands mid-transition waits for the transition to finish ---
 {
  GoldenChickenEncounter enc{BossId::GoldenChicken,1200,600,1};
  enc.bossHealth=800;
  enc.step(idle());
  require(enc.boss.state==BossState::Transition,"the transition is running");
  enc.bossHealth=0;
  enc.step(idle());
  require(!enc.defeated && enc.boss.state==BossState::Transition,"a kill mid-transition does not defeat the boss yet");
  int t=0; for(;t<300 && !enc.defeated;t++) enc.step(idle());
  require(enc.defeated && enc.boss.state==BossState::Defeated,"the boss is defeated once the transition finishes");
  // A clean kill outside a transition defeats at once.
  GoldenChickenEncounter fresh{BossId::GoldenChicken,1200,600,1};
  fresh.bossHealth=0;
  fresh.step(idle());
  require(fresh.defeated,"a killing blow outside a transition defeats at once");
 }
 // --- The rematch entrance cinematic exists and is non-lethal ---
 {
  const auto* def=regionalIntroDef(BossId::GoldenChicken);
  require(def!=nullptr,"the Golden Chicken has a regional entrance cinematic");
  require(std::string(def->id)=="golden_chicken_intro","the rematch intro id");
  require(std::string(def->trigger)=="regional_entrance","the rematch intro is a regional entrance");
  require(!def->lethalOnFailure,"the rematch intro is never lethal");
  require(validCinematicRegistry(),"the cinematic registry still validates with the rematch intro");
  QteSequence q; require(q.begin(def->prompts,def->promptCount,true),"the rematch intro sequence begins");
  require(cinematicDisplay(q,*def)=="THE GOLDEN CHICKEN RETURNS\nDODGE!\n1.3","the rematch intro shows its own title (1.3 s: the 78-tick window, +30% by Boss device verdict 2026-11-15; gate-found pin, was 1.0)");
  QteSequence idleQ;
  require(cinematicDisplay(idleQ,*def).empty(),"an inactive rematch intro displays nothing");
 }
 // --- The rematch spot is the Market's west side; the text names it ---
 {
  Session s; exploreIn(s,AreaId::Market);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  require(s.world.nearGoldenRematch(0),"the rematch spot is (-5,-2) in the Market");
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  require(!s.world.nearGoldenRematch(0),"the market square is not the rematch spot");
  s.world.area=AreaId::Canal;
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  require(!s.world.nearGoldenRematch(0),"the rematch trigger is Market-only");
  DistrictWorld w; w.enter(15); w.area=AreaId::Market;
  require(worldText(w,15).find("Golden Chicken")==std::string::npos,"without the seals the Market names no rematch");
  require(worldText(w,15,false,false,false,false,false,false,false,false,true,false).find("All fourteen seals are collected.\nPress Confirm at the door of the Kuru Kuru Ramen Counter to step inside, then walk to the counter and order The Four-Ajitama Bowl for the final rematch.")!=std::string::npos,"with fourteen seals the Market names the final rematch");
  require(worldText(w,15,false,false,false,false,false,false,false,false,false,true).find("Kuru Kuru Ramen Counter to step inside, then walk to the counter and order The Four-Ajitama Bowl again.")!=std::string::npos,"after the defeat the Market offers the rematch again");
 }
 // --- Interact at the rematch spot starts the fight (solo, fourteen seals) ---
 {
  Session s; exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  auto in=idle(); s.step(in,1); // clear the post-enter hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive(),"interact at the rematch spot starts the final Golden Chicken fight");
  require(s.regional->id()==BossId::GoldenChicken,"the fight is the Golden Chicken");
  require(s.regional->bossHealth()==1200,"solo rematch has 1200 HP");
  require(golden(s).discovered && golden(s).encountered,"the Golden Chicken is discovered and encountered on fight start");
  require(!golden(s).defeated,"the Golden Chicken is not defeated on fight start");
  require(s.ambientText.find("Golden Chicken")!=std::string::npos,"the fight start announces the Golden Chicken");
  require(s.world.area==AreaId::Market,"the fight stays in the Market");
 }
 // --- Interact elsewhere in the Market does not start it ---
 {
  Session s; exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  auto in=idle(); s.step(in,1);
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(!s.regionalActive(),"interact away from the rematch spot starts no fight");
 }
 // --- Landing the killing egg records the Golden defeat, phase 3, no seal ---
 {
  Session s; exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  auto in=idle(); s.step(in,1);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive(),"the fight starts");
  resolveIntro(s,1); // the entrance cinematic runs before combat: the killing egg must wait for it
  killWithEgg(s,1);
  require(golden(s).defeated && golden(s).restaurantLiberated && golden(s).rewardClaimed,"victory records defeat, liberation, and the reward claim");
  require(golden(s).victoryCount==1 && golden(s).bestPhase==3,"victory counts once at phase 3");
  require(sealCount(s.bossProgress)==14,"the rematch grants no seal: still fourteen");
  require(s.levels[0].level==2,"the victory grants 100 XP: level 1 becomes level 2");
  require(convergenceAvailable(s.bossProgress,s.domain),"the Golden defeat opens the Convergence");
  require(!s.domain.domainActivatedOnFinalGolden,"a victory without the Domain leaves the secret-gate flag clear");
  // RTBOSS roundtrips the victory.
  BossProgress reloaded;
  require(loadBossProgress(saveBossProgress(s.bossProgress),reloaded),"RTBOSS saves after the victory");
  require(reloaded.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated && reloaded.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].bestPhase==3,"RTBOSS restores the Golden defeat at phase 3");
  require(sealCount(reloaded)==14,"the reloaded progress still counts fourteen seals");
  require(validBossProgress(reloaded),"the reloaded progress is valid");
 }
 // --- The rematch is repeatable after defeat ---
 {
  Session s; exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
  auto in=idle(); s.step(in,1);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive(),"a defeated Golden Chicken can be challenged again");
  require(s.regional->bossHealth()==1200,"the rematch resets to full HP");
  resolveIntro(s,1);
  killWithEgg(s,1);
  require(golden(s).victoryCount==2,"the second victory counts again");
  require(golden(s).defeated && golden(s).bestPhase==3,"the second victory keeps the defeat at phase 3");
 }
 // --- A party wipe ends the fight with no progress lost ---
 {
  Session s; exploreIn(s,AreaId::Market); grantSeals(s,14);
  auto in=idle(); s.step(in,15);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,15); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,15);}
  s.step(idle(),15); s.step(press,15); s.step(idle(),15); s.step(press,15); // counter menu, order
  require(s.regionalActive(),"the fight starts");
  resolveIntro(s,15);
  for(unsigned i=0;i<4;i++) s.regional->arena().players[i].health=0;
  s.step(idle(),15);
  require(!s.regionalActive(),"the fight ends on a party wipe");
  require(!golden(s).defeated && golden(s).victoryCount==0,"a wipe records no defeat and no victory");
  require(golden(s).encountered,"the wipe still counts as an encounter");
  // The Golden Chicken can be challenged again after a wipe, on the
  // same two-press retry the opening fight offers (Batch P2, A8):
  // the first press arms the retry, the second rebuilds the fight.
  s.step(idle(),15); // clear the post-fight hold
  auto arm=idle(); arm[0].interact=true; s.step(arm,15);
  require(!s.regionalActive() && s.regionalWipeRetryArmed,"the first press after a wipe arms the retry");
  s.step(idle(),15);
  auto again=idle(); again[0].interact=true; s.step(again,15);
  require(s.regionalActive(),"the Golden Chicken can be challenged again after a wipe");
 }
 // --- A Domain victory records the secret-gate condition ---
 {
  Session s; exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  require(unlockDomain(s.domain),"the Domain unlocks in the test session (the Convergence already happened)");
  auto in=idle(); s.step(in,1);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive(),"the fight starts");
  resolveIntro(s,1);
  // A fresh press after a release spends the charge.
  s.step(idle(),1);
  auto use=idle(); use[0].interact=true;
  s.step(use,1);
  require(!s.domain.domainChargeAvailable,"the Domain charge spends in the rematch");
  require(s.domain.domainLastSpentDay==s.domain.worldDay,"the spend is recorded on today's world day");
  require(s.regional->arena().domainActive,"Limitless Ajitama is active in the rematch arena");
  killWithEgg(s,1);
  require(s.domain.domainActivatedOnFinalGolden,"a Domain victory records the secret-gate condition");
  require(susanoGateOpen(s.bossProgress,s.domain),"seals + Golden defeat + Domain on the final Golden: the secret gate opens");
  // RTDOMAIN roundtrips the flag.
  DomainState reloaded;
  require(loadDomainState(saveDomainState(s.domain),reloaded),"RTDOMAIN saves after the Domain victory");
  require(reloaded.domainActivatedOnFinalGolden && reloaded.domainLastSpentDay==reloaded.worldDay,"RTDOMAIN restores the flag and the spent day");
  require(validDomainState(reloaded),"the reloaded Domain state is valid");
 }
 // --- A Domain unlocked but unspent leaves the flag clear ---
 {
  Session s; exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  require(unlockDomain(s.domain),"the Domain unlocks in the test session");
  auto in=idle(); s.step(in,1);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  auto press=idle(); press[0].interact=true; s.step(press,1); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(press,1); s.step(idle(),1); s.step(press,1); // counter menu, order
  require(s.regionalActive(),"the fight starts");
  resolveIntro(s,1);
  killWithEgg(s,1);
  require(!s.domain.domainActivatedOnFinalGolden,"an unspent Domain leaves the secret-gate flag clear");
  require(s.domain.domainChargeAvailable,"the unspent charge is still available");
 }
 // --- Batch B: Market west-gate Golden Rematch soft-lock regression ---
 // The rematch trigger (-5,-2, radius 2) sits 2.24 from the west gate
 // (-6,0, radius 1.45), so the discs overlap: a walker can stand where
 // both triggers hold. That walker must always resolve to exactly one
 // outcome, travel or fight, never neither: the gate wins where the
 // discs overlap (the rematch branch requires !nearGate), the rematch
 // wins at its own spot, and a victory leaves the gate usable.
 {
  // (a) At the west gate disc with all seals, Confirm travels west.
  Session s; exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  auto in=idle(); s.step(in,1);
  s.world.walkers[0].x=-6.f; s.world.walkers[0].z=0.f;
  require(s.world.nearGate(0) && s.world.gateSide(0)==-1,"the walker stands in the west gate disc");
  require(!s.world.nearGoldenRematch(0),"the gate centre is outside the rematch trigger");
  s.world.gateCooldown=0;
  auto press=idle(); press[0].interact=true; s.step(press,1);
  require(!s.regionalActive(),"Confirm at the west gate starts no rematch");
  require(s.world.area==AreaId::PortlandStreet,"Confirm at the west gate travels to Portland Street");
  // (b) Where the discs overlap, the gate still wins over the rematch.
  Session o; exploreIn(o,AreaId::Market,1); grantSeals(o,14);
  auto io=idle(); o.step(io,1);
  o.world.walkers[0].x=-5.5f; o.world.walkers[0].z=-1.f;
  require(o.world.nearGate(0) && o.world.nearGoldenRematch(0),"(-5.5,-1) is inside both trigger discs");
  o.world.gateCooldown=0;
  auto po=idle(); po[0].interact=true; o.step(po,1);
  require(!o.regionalActive(),"Confirm where the discs overlap starts no rematch");
  require(o.world.area==AreaId::PortlandStreet,"Confirm where the discs overlap travels west");
  // (c) At the rematch spot the fight starts, the intro resolves, the
  // victory lands, and the west gate still travels afterwards: no
  // state in the loop leaves the player stuck in the Market.
  Session f; exploreIn(f,AreaId::Market,1); grantSeals(f,14);
  auto fi=idle(); f.step(fi,1);
  f.world.walkers[0].x=-5.f; f.world.walkers[0].z=-2.f;
  auto pf=idle(); pf[0].interact=true; f.step(pf,1); // step inside the shop
  for(int t=0;t<1500 && f.shopVisit.active && !f.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-f.shopVisit.x[0],-1.f,1.f);f.step(w,1);}
  f.step(idle(),1); f.step(pf,1); f.step(idle(),1); f.step(pf,1); // counter menu, order
  require(f.regionalActive() && f.regional->id()==BossId::GoldenChicken,"the rematch spot starts the rematch");
  resolveIntro(f,1);
  require(f.regionalActive(),"the intro resolves into the fight, not a stall");
  killWithEgg(f,1);
  require(golden(f).defeated,"the rematch victory lands");
  require(f.world.area==AreaId::Market,"the victory leaves the party in the Market");
  // The victory path calls requireRelease, so the killing press is
  // still held: one released tick must pass before the next Confirm
  // edge registers, exactly as a player lifting the button would.
  { auto rel = idle(); f.step(rel, 1); }
  f.world.walkers[0].x=-6.f; f.world.walkers[0].z=0.f;
  f.world.gateCooldown=0;
  auto pg=idle(); pg[0].interact=true; f.step(pg,1);
  require(!f.regionalActive(),"no rematch restarts at the gate after victory");
  require(f.world.area==AreaId::PortlandStreet,"the west gate travels after a rematch victory");
  // (d) Before the seals, the same gate press travels with no rematch
  // anywhere in the picture.
  Session n; exploreIn(n,AreaId::Market,1);
  auto ni=idle(); n.step(ni,1);
  n.world.walkers[0].x=-6.f; n.world.walkers[0].z=0.f;
  n.world.gateCooldown=0;
  auto pn=idle(); pn[0].interact=true; n.step(pn,1);
  require(!n.regionalActive() && n.world.area==AreaId::PortlandStreet,"the gate travels before the seals too");
 }
 std::cout<<"golden-rematch tests: "<<checks<<" checks passed\n";
 return 0;
}

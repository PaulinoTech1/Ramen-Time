// The Susano choice and the five stages (Susano M11): the gate-entry
// decision at the open secret gate, the twenty registry attacks across
// the five stages, the 2000+500/player HP pool, the RTBOSS victory and
// wipe records, and the world text for the gate. The choice itself is
// transient (an offer that lapses in 240 ticks); its outcome lives in
// RTBOSS (susanoDiscovered / susanoChallengeUnlocked / susanoDefeated /
// susanoRewardClaimed / susanoBestStage / susanoAttemptCount /
// susanoDomainUsedThisAttempt), which already persisted those fields.
// There is no RTSUSANO record: the choice needs no record of its own.
// The five stages are host-tested via constructed campaign state (all
// fourteen seals, the final Golden Chicken beaten, the Domain unlocked
// and used on the final Golden), because eleven of the fourteen regional
// chickens are still registry-only and the gate is not reachable in live
// play yet.
#include <iostream>
#include <string>
#include <variant>
#include "../gameplay/session.h"
#include "../gameplay/bosses/susano_chicken.h"
#include "../gameplay/susano_choice.h"
#include "../gameplay/bowl_builder.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static Inputs press(unsigned player=0) { auto in=idle(); in[player].interact=true; return in; }
// Drive a session into exploration in the given area.
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight; // reach fightReady without playing the opening
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory; // encounter ended, counter allowed
 s.world.enter(presence);
 s.world.area=area;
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
static void grantGolden(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
// Open the secret gate: fourteen seals, the final Golden Chicken beaten,
// the Domain unlocked and used on the final Golden, the charge spent.
static void openGate(Session& s) {
 grantSeals(s); grantGolden(s);
 s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
}
// Stand player 1 at the convergence circle (5,-2) on Worcester Common.
static void atCircle(Session& s) {
 s.world.walkers[0].x=5.f; s.world.walkers[0].z=-2.f;
}
int main() {
 // --- The registry: twenty Susano attacks, four per stage ---
 {
  int n=0; for(const auto& a:kAttackDefs) if(std::string(a.ownerBossId)=="susano_chicken") ++n;
  require(n==20,"the registry holds twenty Susano attacks");
  const AttackDef* f=attackDef("frame_severance");
  require(f!=nullptr && f->phase==1 && f->telegraphTicks==60 && f->executionTicks==90 && f->recoveryTicks==45 && f->cooldownTicks==300 && f->baseDamage==30,"frame_severance: stage 1, 60/90/45/300, 30 damage");
  const AttackDef* c=attackDef("cross_sheathe");
  require(c!=nullptr && c->phase==2 && c->telegraphTicks==60 && c->executionTicks==90 && c->recoveryTicks==45 && c->cooldownTicks==300 && c->baseDamage==28,"cross_sheathe: stage 2, 60/90/45/300, 28 damage");
  const AttackDef* t=attackDef("tempo_auction");
  require(t!=nullptr && t->phase==3 && t->telegraphTicks==60 && t->executionTicks==120 && t->recoveryTicks==45 && t->cooldownTicks==300 && t->baseDamage==22,"tempo_auction: stage 3, 60/120/45/300, 22 damage");
  const AttackDef* d=attackDef("district_fold");
  require(d!=nullptr && d->phase==4 && d->telegraphTicks==75 && d->executionTicks==90 && d->recoveryTicks==60 && d->cooldownTicks==360 && d->baseDamage==25,"district_fold: stage 4, 75/90/60/360, 25 damage");
  const AttackDef* r=attackDef("final_restraint");
  require(r!=nullptr && r->phase==5 && r->telegraphTicks==60 && r->executionTicks==90 && r->recoveryTicks==60 && r->cooldownTicks==360 && r->baseDamage==35,"final_restraint: stage 5, 60/90/60/360, 35 damage");
  auto s1=SusanoChicken::stageAttacks(1);
  require(std::string(s1[0]->id)=="frame_severance" && std::string(s1[1]->id)=="anchor_of_the_oath" && std::string(s1[2]->id)=="guard_displacement" && std::string(s1[3]->id)=="bone_line_execution","stage 1 attacks are the four Skeletal Oath attacks, in registry order");
  auto s5=SusanoChicken::stageAttacks(5);
  require(std::string(s5[0]->id)=="feather_verdict" && std::string(s5[1]->id)=="last_argument" && std::string(s5[2]->id)=="fifth_decision" && std::string(s5[3]->id)=="final_restraint","stage 5 attacks are the four Unbroken Fifth attacks, in registry order");
  require(validBossRegistry(),"the registry still validates with Susano present");
 }
 // --- Boss unit: defaults, validation, stage helpers ---
 {
  SusanoChicken w;
  require(w.stage==1 && w.state==BossState::Approach && w.x==0 && w.z==-2,"the Susano Chicken starts in stage 1, approaching from (0,-2)");
  require(validSusanoChicken(w),"the default Susano Chicken state is valid");
  require(!w.stuns() && !w.grabs() && !w.poisons(),"stage 1 neither stuns nor grabs nor poisons");
  require(!w.suctionActive() && !w.ventPanelAt(0,0),"no venting or suction mechanic");
  require(w.damage()==0,"no damage without an attack");
  require(std::abs(SusanoChicken::approachSpeed(1)-0.03f)<1e-6f && std::abs(SusanoChicken::approachSpeed(5)-0.05f)<1e-6f,"approach speed rises 0.03 to 0.05 across the stages");
  require(SusanoChicken::approachTicks(1)==60 && SusanoChicken::approachTicks(5)==45,"approach runs 60 ticks in stage 1 and 45 in stage 5");
  require(SusanoChicken::circleRadius(1)==2.f && SusanoChicken::circleRadius(4)==3.f,"circles are radius 2 in stages 1-3 and 3 in stages 4-5");
  require(SusanoChicken::isSweep(attackDef("cross_sheathe")) && SusanoChicken::isSweep(attackDef("district_fold")) && SusanoChicken::isSweep(attackDef("crown_wall")) && !SusanoChicken::isSweep(attackDef("frame_severance")),"three attacks sweep lines; the rest are marked circles");
  SusanoChicken bad=w; bad.stage=6; require(!validSusanoChicken(bad),"stage 6 is invalid");
  SusanoChicken bad2=w; bad2.attack=attackDef("cross_sheathe"); require(!validSusanoChicken(bad2),"a stage-2 attack on a stage-1 boss is invalid");
 }
 // --- Danger and damage per zone shape (direct field setup) ---
 {
  SusanoChicken w;
  w.state=BossState::Execute; w.impact=true; w.attack=attackDef("frame_severance");
  w.sweepAttack=false; w.markX=0; w.markZ=0; w.markR=2.f;
  require(w.danger(0,0) && w.danger(1.9f,0) && !w.danger(2.1f,0),"a marked circle is dangerous inside radius 2 and safe outside it");
  require(w.damage()==30,"frame_severance deals 30");
  w.sweepAttack=true; w.sweepZ=1.f;
  require(w.danger(5,1) && w.danger(-5,1) && !w.danger(0,2.1f),"a sweep line is dangerous across the arena within 1.0 of its z");
  w.impact=false;
  require(!w.danger(0,0),"no danger outside the impact tick");
  w.state=BossState::Telegraph; w.impact=true;
  require(!w.danger(0,0),"no danger during the telegraph");
 }
 // --- Stage sync: thresholds, one stage per call, 90-tick transitions ---
 {
  SusanoChicken w; const int max=1000;
  w.syncPhaseToHealth(800,max);
  require(w.stage==2 && w.state==BossState::Transition && w.timer==90 && !w.enraged,"at 4/5 HP the Skeletal Oath ends and the Armored Court begins (90-tick transition, not yet enraged)");
  SusanoChicken v; v.syncPhaseToHealth(100,max);
  require(v.stage==2,"one sync call advances one stage even on a huge hit");
  std::array<CombatantView,12> views{}; views[0].active=true; views[0].x=0; views[0].z=0; views[0].health=100;
  for(int t=0;t<90;t++) w.step(views);
  require(w.state==BossState::Approach && w.stage==2,"the transition ring runs 90 ticks, then stage 2 approaches");
  w.syncPhaseToHealth(600,max); require(w.stage==3,"at 3/5 HP the Examiner begins");
  for(int t=0;t<90;t++) w.step(views);
  w.syncPhaseToHealth(400,max); require(w.stage==4,"at 2/5 HP the City begins");
  for(int t=0;t<90;t++) w.step(views);
  w.syncPhaseToHealth(200,max);
  require(w.stage==5 && w.enraged,"at 1/5 HP the Unbroken Fifth begins, enraged");
  for(int t=0;t<90;t++) w.step(views);
  require(w.state==BossState::Approach && w.stage==5,"stage 5 fights after its transition");
  SusanoChicken e; e.stage=3; require(e.stuns() && !e.grabs(),"the Examiner's trials stun");
  SusanoChicken g; g.stage=2; require(g.grabs() && !g.stuns(),"the Armored Court grabs");
  SusanoChicken d; d.defeat(); d.syncPhaseToHealth(0,max);
  require(d.stage==1,"a defeated boss does not change stage");
 }
 // --- A full attack cycle: approach, telegraph, midpoint impact, recovery ---
 {
  SusanoChicken w; w.timer=1; // the approach ends on the next tick
  std::array<CombatantView,12> views{}; views[0].active=true; views[0].x=0; views[0].z=3; views[0].health=100;
  w.step(views);
  require(w.state==BossState::Telegraph && w.attack!=nullptr && w.attack->phase==1,"the approach ends in a telegraph with a stage-1 registry attack");
  const int tele=w.attack->telegraphTicks;
  const int exec=w.attack->executionTicks;
  const int rec=w.attack->recoveryTicks;
  const int impactTick=std::max(1,exec/2);
  for(int t=0;t<tele;t++) w.step(views);
  require(w.state==BossState::Execute,"the telegraph runs its registry length, then Execute begins");
  for(int t=0;t<impactTick-1;t++) { w.step(views); require(!w.impact,"no impact before the midpoint tick"); }
  w.step(views);
  require(w.impact,"the impact lands at the midpoint of the Execute window");
  require(w.damage()==w.attack->baseDamage,"damage is the registry value for the chosen attack");
  for(int t=0;t<exec-impactTick;t++) w.step(views);
  require(w.state==BossState::Recovery,"Execute ends in Recovery");
  for(int t=0;t<rec;t++) w.step(views);
  require(w.state==BossState::Approach,"Recovery ends in Approach");
 }
 // --- Encounter HP: 2000 solo, +250 (half step) per extra player (up to 3); defeat ends it ---
 {
  SusanoChickenEncounter solo{BossId::SusanoChicken,2000,500,1};
  require(solo.bossHealth==2000 && solo.bossMaxHealth==2000,"the Susano fight is 2000 HP solo");
  SusanoChickenEncounter duo{BossId::SusanoChicken,2000,500,3};
  require(duo.bossHealth==2250,"half-step per extra player: 2250 duo");
  SusanoChickenEncounter quad{BossId::SusanoChicken,2000,500,15};
  require(quad.bossHealth==2750,"2750 quad");
  SusanoChickenEncounter e{BossId::SusanoChicken,2000,500,1};
  e.bossHealth=0;
  e.step(idle());
  require(e.defeated,"the Susano encounter ends when its HP pool empties");
  require(e.boss.stage==1,"defeat at full health leaves the fight in stage 1");
 }
 // --- The choice: offer, accept, lapse, refuse out-of-range players ---
 {
  SusanoChoice c;
  require(!c.active && validSusanoChoice(c),"a fresh Susano choice is inactive and valid");
  require(c.offer(0),"the offer opens for player 1");
  require(c.active && c.dialogueTicks==240,"the offer stands for 240 ticks");
  require(c.offerText(15).find("Five stages")!=std::string::npos,"the offer names the five stages");
  require(c.offerText(15).find("crownless bowl")!=std::string::npos,"the offer names the crownless bowl");
  require(c.offerText(15).find("every item in the game to carry")!=std::string::npos,"the offer names the carry-all reward");
  require(c.offerText(15).find("stage 1")!=std::string::npos,"the offer warns that a wipe restarts at stage 1");
  // Feel Alive A4: the offer names the real accept input (Confirm).
  // Collect while exploring triggers the C9-1 retreat instead.
  require(c.offerText(15).find("Press Confirm to enter the hidden arena")!=std::string::npos && c.offerText(15).find("Square again")==std::string::npos,"the multiplayer offer names the Confirm input, never Square");
  require(c.offerText(1).find("Press Confirm to enter the hidden arena")!=std::string::npos && c.offerText(1).find("Square again")==std::string::npos,"the solo offer names the Confirm input, never Square");
  require(!c.offer(1),"a second offer does not replace the first");
  require(c.confirm(0),"the choice accepts while the offer stands");
  require(!c.active && !c.confirm(0),"accepting again does nothing once the offer is gone");
  require(c.offer(2),"a new offer opens after the first is accepted");
  for(int t=0;t<240;t++) c.stepChoice();
  require(!c.active,"the offer lapses after 240 ticks");
  require(!c.offer(12) && !c.offer(-1),"the offer refuses an out-of-range player");
  require(c.offerText(15).empty(),"no offer text when no offer is active");
 }
 // --- Session: the gate is closed without fourteen seals ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); atCircle(s);
  s.step(idle(),15); // clear the post-enter hold
  s.step(press(0),15);
  require(!s.susanoChoice.active && !s.regional.has_value(),"the choice is not offered with the secret gate closed");
  require(!s.bossProgress.susanoDiscovered,"nothing is recorded when the gate is closed");
 }
 // --- Session: the first press offers the choice; the second starts the fight ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s);
  require(susanoGateOpen(s.bossProgress,s.domain),"the constructed campaign state opens the secret gate");
  s.step(idle(),15); // clear the post-enter hold
  s.step(press(0),15);
  require(s.susanoChoice.active,"the first press at the open gate offers the choice");
  require(s.bossProgress.susanoDiscovered,"the offer records the discovery");
  require(!s.regional.has_value(),"the offer alone does not start the fight");
  s.step(idle(),15); // release the press
  // Confirm on "more" reads the offer through to its accept line.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(0),15); s.step(idle(),15); require(s.susanoChoice.active && !s.regional.has_value(),"reading the offer keeps it open and starts no fight"); }
  s.step(press(0),15);
  require(!s.susanoChoice.active,"the second press consumes the offer");
  require(s.bossProgress.susanoChallengeUnlocked,"accepting records the unlock");
  require(s.regional.has_value() && s.regional->id()==BossId::SusanoChicken,"the second press starts the Susano Chicken fight");
  require(s.bossProgress.susanoAttemptCount==1,"accepting counts the first attempt");
  require(s.regional->bossHealth()==2750,"the fight is 2750 HP with four players present");
  require(s.regional->susanoStage()==1,"the fight starts in stage 1");
 }
 // --- Session: the offer lapses if the party walks away ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s);
  s.step(idle(),15);
  s.step(press(0),15);
  require(s.susanoChoice.active,"the offer opens");
  for(int t=0;t<600;t++) s.step(idle(),15);
  require(s.susanoChoice.active,"the offer waits while the party stays at the circle");
  for(unsigned p=0;p<4;p++) s.world.walkers[p]={-5.f,-2.f}; // walk away from the circle
  for(int t=0;t<240;t++) s.step(idle(),15);
  require(!s.susanoChoice.active,"the offer lapses 240 ticks after the party walks away");
  require(s.bossProgress.susanoDiscovered && !s.bossProgress.susanoChallengeUnlocked && s.bossProgress.susanoAttemptCount==0,"a lapsed offer records only the discovery, no unlock, no attempt");
  require(!s.regional.has_value(),"a lapsed offer starts no fight");
 }
 // --- Session: victory records defeat, the crownless bowl, best stage 5, XP ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s);
  s.step(idle(),15);
  s.step(press(0),15);
  s.step(idle(),15);
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(0),15); s.step(idle(),15); } // read the offer through
  s.step(press(0),15);
  require(s.regional.has_value(),"the fight starts");
  const int level0=s.levels[0].level;
  s.regional->setBossHealth(0);
  s.step(idle(),15);
  require(!s.regional.has_value(),"the fight ends on victory");
  require(s.bossProgress.susanoDefeated && s.bossProgress.susanoRewardClaimed && s.bossProgress.susanoBestStage==5,"victory records defeat, the crownless bowl, and best stage 5");
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::SusanoChicken)];
  require(r.defeated && r.rewardClaimed && r.bestPhase==5 && r.victoryCount==1,"the Susano record shows defeat, reward, best phase 5, one victory");
  require(!r.restaurantLiberated,"the hidden arena has no restaurant to liberate");
  require(s.levels[0].level==level0+1 && s.levels[0].xp==0 && s.levels[0].bossWins==1,"victory awards 100 XP per present player: player 0 levels up and banks the win");
  for(unsigned i=0;i<4;i++) require(ownsAllItems(s.loadouts[i]),"victory grants every bowl, ingredient, and technique to the present players");
  for(unsigned i=0;i<4;i++) require(s.progress.owned[i]==262143u,"victory grants all eighteen soy sauces to the present players");
  require(validBossProgress(s.bossProgress),"the victory state still validates in RTBOSS");
  // Victory is the endgame: the circle offers no rematch.
  s.step(idle(),15); // clear the post-fight hold
  s.step(press(0),15);
  require(!s.susanoChoice.active && !s.regional.has_value(),"the choice is not offered once the Susano Chicken is beaten");
 }
 // --- Session: a wipe records the best stage reached and restarts at stage 1 ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s);
  s.step(idle(),15);
  s.step(press(0),15);
  s.step(idle(),15);
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(0),15); s.step(idle(),15); } // read the offer through
  s.step(press(0),15);
  require(s.regional.has_value(),"the fight starts");
  std::get<SusanoChickenEncounter>(s.regional->enc).boss.stage=3; // the party reached the Examiner
  for(unsigned i=0;i<4;i++) s.regional->arena().players[i].health=0;
  s.step(idle(),15);
  require(!s.regional.has_value(),"the fight ends on a party wipe");
  require(s.bossProgress.susanoBestStage==3,"a wipe records the best stage reached");
  require(!s.bossProgress.susanoDefeated && s.bossProgress.susanoAttemptCount==1,"a wipe records no defeat and keeps the attempt count");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::SusanoChicken)].bestPhase==3,"the Susano record keeps the best phase too");
  require(validBossProgress(s.bossProgress),"the wipe state still validates in RTBOSS");
  // Batch P2, A8: the wipe return offers the two-press retry, which
  // rebuilds the same attempt through the same constructors the
  // A7 restart uses (guards mirror restartRegionalFight): the
  // choice is not re-offered (it was already accepted) and the
  // attempt count does not move. A fresh challenge after leaving
  // the return still offers the choice and counts a new attempt.
  s.step(idle(),15); // clear the post-fight hold
  s.step(press(0),15);
  require(!s.susanoChoice.active,"the retry does not re-offer the choice");
  require(s.regionalWipeRetryArmed,"the first press after a wipe arms the retry");
  s.step(idle(),15);
  s.step(press(0),15);
  require(s.regional.has_value() && s.bossProgress.susanoAttemptCount==1,"the retry rebuilds the same attempt without counting a new one");
  require(s.regional->susanoStage()==1,"the retried attempt restarts at stage 1");
  // A second wipe, then leaving the return: the fresh challenge
  // offers the choice again and counts a new attempt.
  for(unsigned i=0;i<4;i++) s.regional->arena().players[i].health=0;
  s.step(idle(),15);
  require(!s.regional.has_value(),"the second wipe ends the retried fight");
  require(s.bossProgress.susanoAttemptCount==1,"the second wipe keeps the attempt count");
  s.world.area=AreaId::Market; // travel clears the retry offer
  s.step(idle(),15);
  require(!s.regionalWipeRetry.has_value(),"travel clears the retry offer");
  s.world.area=AreaId::WorcesterCommon;
  s.step(idle(),15);
  s.step(press(0),15);
  require(s.susanoChoice.active,"the choice is offered again after leaving the return");
  s.step(idle(),15);
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(0),15); s.step(idle(),15); } // read the offer through
  s.step(press(0),15);
  require(s.regional.has_value() && s.bossProgress.susanoAttemptCount==2,"a fresh challenge starts and counts a second attempt");
  require(s.regional->susanoStage()==1,"the second attempt restarts at stage 1");
 }
 // --- Session: the Domain charge spends in the Susano fight and is recorded ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s);
  // The gate opened on day 1 (the charge was spent on the final Golden
  // victory). A new day dawns before the fight, so the charge is restored
  // by the Domain day sync; without the new day there is no charge to spend.
  s.clock.day=2;
  s.step(idle(),15);
  require(s.domain.domainChargeAvailable,"a new day restores the Domain charge after the gate opened");
  s.step(press(0),15);
  s.step(idle(),15);
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(0),15); s.step(idle(),15); } // read the offer through
  s.step(press(0),15);
  require(s.regional.has_value(),"the fight starts");
  require(!s.bossProgress.susanoDomainUsedThisAttempt,"the Domain flag starts clear for the attempt");
  s.step(idle(),15); // release the accept press: the charge spends on a fresh edge, not a held button
  s.step(press(0),15); // Square spends the daily Domain charge
  require(s.bossProgress.susanoDomainUsedThisAttempt,"spending the Domain charge in the Susano fight records it");
  require(s.regional->arena().domainActive,"the arena runs with Limitless Ajitama for the fight");
 }
 // --- grantAllItems: the Susano reward owns the full catalog ---
 {
  PlayerLoadout l=startingLoadout();
  require(!ownsAllItems(l),"a starting loadout does not own everything");
  grantAllItems(l);
  require(ownsAllItems(l),"grantAllItems sets every owned bit");
  require(l.ownedBowls==127u && l.ownedIngredients==(1u<<29)-1u && l.ownedTechniques==(1u<<13)-1u,"all 7 bowls, 29 ingredients, 13 techniques owned");
  CharacterLevel lvl; require(validLoadout(lvl,l),"a fully-owned loadout still validates");
  require(ownedBowlList(l).size()==7 && ownedIngredientList(l).size()==29 && ownedTechniqueList(l).size()==13,"the Bowl Builder lists the full catalog after the grant");
  require(l.ingredients[0]==ingredientIndex("shoyu_tare") && l.bowl==0,"the grant changes ownership, not the equipped slots");
 }
 // --- grantAllSoy: all eighteen soy sauces ---
 {
  CampaignProgress p;
  require(p.owned[0]==1u && p.owned[1]==1u,"a fresh campaign owns only the None soy");
  p.grantAllSoy(1);
  require(p.owned[0]==262143u && p.owned[1]==1u,"grantAllSoy covers the present players only");
  require(validProgress(p),"a fully-owned soy catalog still validates");
  p.grantAllSoy(15);
  require(p.owned[1]==262143u && p.owned[2]==262143u && p.owned[3]==262143u,"grantAllSoy(15) covers the whole party");
 }
 // --- Session: the grant covers the present players only ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1); openGate(s); atCircle(s);
  s.step(idle(),1);
  s.step(press(0),1);
  s.step(idle(),1);
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(0),1); s.step(idle(),1); } // read the offer through
  s.step(press(0),1);
  require(s.regional.has_value(),"the solo fight starts");
  s.regional->setBossHealth(0);
  s.step(idle(),1);
  require(!s.regional.has_value(),"the solo fight ends on victory");
  require(ownsAllItems(s.loadouts[0]),"the present player carries every item after victory");
  require(!ownsAllItems(s.loadouts[1]) && s.loadouts[1].ownedBowls==1u,"the absent player keeps the starting loadout");
  require(s.progress.owned[0]==262143u && s.progress.owned[1]==1u,"the absent player keeps only the None soy");
 }
 // --- Session: restore re-applies the grant to a victor ---
 {
  Session s;
  const std::string text=saveLoadouts(s.loadouts);
  s.bossProgress.susanoRewardClaimed=true;
  require(s.restoreLoadouts(text),"the starting loadouts restore");
  require(ownsAllItems(s.loadouts[0]) && ownsAllItems(s.loadouts[3]),"a victor's restored loadouts own every item, including catalog additions");
  Session t;
  require(t.restoreLoadouts(text),"the starting loadouts restore without the flag");
  require(!ownsAllItems(t.loadouts[0]),"without the flag, restore leaves ownership as saved");
 }
 // --- World text: the gate lines at the convergence circle ---
 {
  DistrictWorld w; w.area=AreaId::WorcesterCommon;
  w.enter(15); // worldText returns the EXPLORE DISTRICT string until the world is entered
  const std::string open=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,true,false);
  require(open.find("secret gate stands open")!=std::string::npos,"the Common text names the open secret gate");
  const std::string done=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,true);
  require(done.find("Susano Chicken has fallen")!=std::string::npos && done.find("crownless bowl is claimed")!=std::string::npos && done.find("every item in the game is yours to carry")!=std::string::npos,"the Common text names the fallen Susano Chicken, the claimed crownless bowl, and the carry-all reward");
  const std::string shut=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,true,false,0,false,false);
  require(shut.find("fourteen seals rest here now")!=std::string::npos && shut.find("secret gate")==std::string::npos,"with the gate shut, the Convergence line stands alone");
 }
 std::cout<<"susano: "<<checks<<" checks passed\n";
 return 0;
}

#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include "gameplay/boss_scaling.h"
#include "gameplay/boss_encounter.h"
#include <cstdlib>
#include <iostream>
#include <cmath>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"boss_scaling assertion failed: "<<why<<"\n"; std::exit(1); } }
std::array<Input,12> idle(unsigned presence) { std::array<Input,12> in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
float dist2(float ax,float az,float bx,float bz) { float dx=ax-bx,dz=az-bz; return dx*dx+dz*dz; }

void testDivisor() {
 // D6 DECIDED (Boss, 2026-11-13 11:49 EST): the established formula
 // CAPPED at 200%. n=1..4 is bit-identical to the inline expression
 // the function replaces; n=5..12 all run 200%.
 for(int n=1;n<=4;n++) require(damageScalePercent(n)==100+100*(n-1)/3,"divisor matches the inline formula at n<=4");
 for(int n=5;n<=12;n++) require(damageScalePercent(n)==200,"divisor caps at 200% for n>=5");
 require(damageScalePercent(1)==100,"divisor solo is 100%");
 require(damageScalePercent(2)==133,"divisor at 2 is 133%");
 require(damageScalePercent(3)==166,"divisor at 3 is 166%");
 require(damageScalePercent(4)==200,"divisor at 4 is 200%");
 require(damageScalePercent(5)==200,"divisor at 5 is 200% (cap, was 233%)");
 require(damageScalePercent(12)==200,"divisor at 12 is 200% (cap, was 466%)");
 require(damageScalePercent(0)==100 && damageScalePercent(-5)==100,"divisor clamps below 1 to solo");
 require(damageScalePercent(13)==200 && damageScalePercent(100)==200,"divisor clamps above 12 to the capped 12-player value");
 // Monotonic, diminishing returns below the cap: each extra player
 // adds 33-34 points through n=4, then the cap holds flat at 200.
 for(int n=1;n<4;n++) { int step=damageScalePercent(n+1)-damageScalePercent(n); require(step>=33 && step<=34,"divisor steps are 33-34 points below the cap"); }
 for(int n=4;n<12;n++) require(damageScalePercent(n+1)==damageScalePercent(n),"divisor is flat at the cap for n>=4");
}

void testTables() {
 // Independent literals from the Phase G audit (verified against the
 // pre-migration session.h call sites). The table must match exactly.
 struct Row { BossId id; int base; int per; };
 const Row rows[]={
  {BossId::KettleWarden,400,300},{BossId::CensusHen,600,350},{BossId::Glassbeak,500,350},
  {BossId::RailConductor,550,350},{BossId::BrineMatriarch,600,350},{BossId::ChalkComb,550,350},
  {BossId::LatticeBantam,600,350},{BossId::BlizzardBroody,650,350},{BossId::OrchardHen,650,350},
  {BossId::ChimneyRooster,700,350},{BossId::Bellringer,750,350},{BossId::ArchivistChick,800,350},
  {BossId::BrothBroker,850,350},{BossId::LanternFowl,900,350},{BossId::GoldenChicken,1200,600},
  {BossId::ChashuEmperor,550,350},{BossId::TonkotsuTitan,600,350},{BossId::TruffleTyrant,650,350},
  {BossId::SusanoChicken,2000,500}};
 require(sizeof(rows)/sizeof(rows[0])==19,"table covers all 19 bosses");
 for(const auto& r:rows) {
  const auto t=encounterScaling(r.id);
  require(t.baseHealth==r.base && t.perPlayerHealth==r.per,"encounter table matches the audit");
  require(!t.damageScaled,"encounter damage is flat (established, D6 question)");
  require(scalingHealthFor(t,1)==r.base,"table HP solo is the base");
  require(scalingHealthFor(t,4)==r.base+3*(r.per/2),"table HP at 4 is three half-steps");
  require(scalingHealthFor(t,12)==r.base+3*(r.per/2),"table HP at 12 matches a party of four");
  require(scalingHealthFor(t,0)==r.base && scalingHealthFor(t,13)==r.base+3*(r.per/2),"table HP clamps party size");
  require(scalingHealthFor(t,12)<12*r.base,"no naive HP x12 at 12 players");
  for(int n=1;n<4;n++) require(scalingHealthFor(t,n+1)>scalingHealthFor(t,n),"table HP grows through a party of four"); for(int n=4;n<12;n++) require(scalingHealthFor(t,n+1)==scalingHealthFor(t,n),"table HP is flat past four");
 }
 const auto opening=goldenOpeningScaling();
 require(opening.baseHealth==600 && opening.perPlayerHealth==450 && opening.damageScaled,"opening table is 600+450 with damage scaling");
 require(scalingHealthFor(opening,1)==600 && scalingHealthFor(opening,4)==1275 && scalingHealthFor(opening,12)==1275,"opening HP ladder");
}

void testEncounterConstruction() {
 // The production path (Session::startRegionalFight) latches table HP.
 const BossId regionals[]={BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,
  BossId::RailConductor,BossId::BrineMatriarch,BossId::ChalkComb,BossId::LatticeBantam,
  BossId::BlizzardBroody,BossId::OrchardHen,BossId::ChimneyRooster,BossId::Bellringer,
  BossId::ArchivistChick,BossId::BrothBroker,BossId::LanternFowl,
  BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant};
 for(BossId id:regionals) {
  Session s;
  require(s.startRegionalFight(id,15),"regional fight starts at 4 players");
  const auto t=encounterScaling(id);
  require(s.regional->bossMaxHealth()==t.baseHealth+3*(t.perPlayerHealth/2),"regional fight latches a half-step bar at 4");
  require(s.regional->bossHealth()==s.regional->bossMaxHealth(),"regional fight starts at full HP");
 }
 // Golden rematch through the Session gate (all 14 seals collected).
 {
  Session s;
  for(int i=0;i<14;i++) s.bossProgress.bosses[static_cast<std::size_t>(i)].defeated=true;
  require(s.startGoldenRematch(4095),"rematch starts at 12 players");
  require(s.regional->bossMaxHealth()==1200+3*300,"rematch latches the four-player bar at 12");
 }
 // Susano gate stays closed without the secret-gate conditions; the typed
 // encounter still latches table HP directly.
 {
  Session s;
  require(!s.startSusanoFight(4095),"susano gate closed without the secret-gate conditions");
  SusanoChickenEncounter solo(BossId::SusanoChicken,1);
  require(solo.bossMaxHealth==2000,"susano solo is a single 2000 pool");
  SusanoChickenEncounter full(BossId::SusanoChicken,4095);
  require(full.bossMaxHealth==2000+3*250,"susano latches the four-player bar at 12");
 }
 // The legacy (base,perPlayer) constructor still works for fixtures.
 KettleWardenEncounter fixture(BossId::KettleWarden,400,300,15);
 require(fixture.bossMaxHealth==400+3*150,"fixture constructor uses the half-step cap");
}

void testLatchRules() {
 // Golden latch reads the table; stability under presence churn at 12.
 {
  Arena a(true); a.setPresence(1); a.step(idle(1));
  require(a.phaseMaxHealth==600 && a.encounterPartySize==1,"latch solo 600");
 }
 {
  Arena a(true); a.setPresence(4095); a.step(idle(4095));
  require(a.phaseMaxHealth==1275 && a.encounterPartySize==12,"latch 1275 at 12");
  a.setPresence(1);
  for(int t=0;t<60;t++) a.step(idle(1));
  require(a.phaseMaxHealth==1275 && a.encounterPartySize==12,"latch frozen under presence churn");
 }
 // Encounter HP frozen under mid-fight presence churn; a fresh encounter
 // latches the current presence (retune at checkpoint).
 {
  KettleWardenEncounter e(BossId::KettleWarden,4095);
  require(e.bossMaxHealth==850,"kettle latches 850 at 12, the four-player bar");
  auto in=idle(15); // 8 players disconnect mid-fight
  for(int t=0;t<120;t++) { e.arena.clearEvents(); e.step(in); }
  require(e.bossMaxHealth==850,"encounter HP frozen under mid-fight churn");
  KettleWardenEncounter fresh(BossId::KettleWarden,1);
  require(fresh.bossMaxHealth==400,"fresh encounter latches the current party (retune at checkpoint)");
 }
 // RTARENA restore preserves latched values under presence change.
 {
  Arena a(true); a.setPresence(4095); a.step(idle(4095));
  const std::string saved=saveArenaState(a);
  Arena restored; require(loadArenaState(saved,restored),"mid-fight arena restores");
  require(restored.phaseMaxHealth==1275 && restored.encounterPartySize==12,"restore keeps latched values");
  restored.setPresence(1); restored.step(idle(1));
  require(restored.phaseMaxHealth==1275 && restored.encounterPartySize==12,"restore + presence change never re-latches");
 }
 // Non-pristine fights keep fixture HP (the latch only touches 600).
 {
  Arena a(true); a.setPresence(4095); a.targetHealth=10; a.step(idle(4095));
  require(a.phaseMaxHealth==600 && a.targetHealth==10,"fixture HP untouched by the latch");
 }
}

// Drive one Electric volley from Telegraph to Execute and return the set
// of marked players that received a volley egg (matched by direction).
unsigned driveVolley(GoldenChicken& boss,std::array<CombatantView,12>& views,int target) {
 boss.startTelegraph(BossAttack::Electric,views,target);
 for(int t=0;t<300 && boss.state!=BossState::Execute;t++) boss.step(views);
 require(boss.state==BossState::Execute,"volley drive reaches Execute");
 unsigned got=0; int eggs=0;
 for(const auto& e:boss.volley) {
  if(!e.active) continue;
  ++eggs;
  const float vl=std::sqrt(e.vx*e.vx+e.vz*e.vz);
  require(vl>0.001f,"volley egg has velocity");
  for(int i=0;i<12;i++) {
   const float dx=boss.mark2X[static_cast<std::size_t>(i)]-boss.x,dz=boss.mark2Z[static_cast<std::size_t>(i)]-boss.z;
   const float dl=std::sqrt(dx*dx+dz*dz);
   if(dl<0.001f) continue;
   const float dot=(e.vx*dx+e.vz*dz)/(vl*dl);
   if(dot>0.999f) got|=1u<<i;
  }
 }
 require(eggs==3,"exactly 3 volley eggs spawn");
 return got;
}

void testVolleyRotation() {
 // 12 players on a circle: distinct directions from the boss.
 auto circleViews=[&](int count) {
  std::array<CombatantView,12> views{};
  for(int i=0;i<12;i++) {
   const float ang=static_cast<float>(i)*0.523599f; // 30 degrees apart
   views[static_cast<std::size_t>(i)]={std::cos(ang)*3.5f,std::sin(ang)*3.5f,i<count,false,100};
  }
  return views;
 };
 // 4 players: ascending order, rotation counter untouched (pre-fix behavior).
 {
  GoldenChicken boss; boss.x=0; boss.z=0;
  auto views=circleViews(4);
  const unsigned got=driveVolley(boss,views,0);
  require(got==0b1110u,"4-player volley covers all 3 non-target players");
  require(boss.volleyRotation==0,"no rotation at 3 or fewer marks");
  // Order is ascending: volley[k] targets mark k+1.
  for(int k=0;k<3;k++) {
   const auto& e=boss.volley[static_cast<std::size_t>(k)];
   const float dx=boss.mark2X[static_cast<std::size_t>(k+1)]-boss.x,dz=boss.mark2Z[static_cast<std::size_t>(k+1)]-boss.z;
   const float dl=std::sqrt(dx*dx+dz*dz),vl=std::sqrt(e.vx*e.vx+e.vz*e.vz);
   require((e.vx*dx+e.vz*dz)/(vl*dl)>0.999f,"4-player volley order is ascending");
  }
 }
 // 12 players: all 11 non-target players covered within 4 volleys.
 {
  GoldenChicken boss; boss.x=0; boss.z=0;
  auto views=circleViews(12);
  unsigned covered=0;
  for(int v=0;v<4;v++) covered|=driveVolley(boss,views,0);
  require(covered==0b111111111110u,"12-player volleys cover all 11 non-target players within 4 volleys");
  require(boss.volleyRotation==4,"rotation advances once per >3 volley");
 }
 // Consecutive volleys pick different windows (no sticky first-3).
 {
  GoldenChicken boss; boss.x=0; boss.z=0;
  auto views=circleViews(12);
  const unsigned first=driveVolley(boss,views,0);
  const unsigned second=driveVolley(boss,views,0);
  require(first!=second,"consecutive volleys rotate windows");
  require(first==0b1110u,"first volley window is marks 1-3");
  require(second==0b1110000u,"second volley window is marks 4-6");
 }
 // An inactive marked player is skipped and consumes no volley slot.
 {
  GoldenChicken boss; boss.x=0; boss.z=0;
  auto views=circleViews(12);
  boss.startTelegraph(BossAttack::Electric,views,0);
  views[5].active=false; // disconnects during windup
  for(int t=0;t<300 && boss.state!=BossState::Execute;t++) boss.step(views);
  require(boss.state==BossState::Execute,"inactive-skip drive reaches Execute");
  require((boss.volleyTargets&(1u<<5))==0,"inactive player unmarked during windup");
  int eggs=0; for(const auto& e:boss.volley) if(e.active) ++eggs;
  require(eggs==3,"3 eggs still spawn with an inactive mark");
 }
 // Solo: no marks, no volley eggs, no rotation.
 {
  GoldenChicken boss; boss.x=0; boss.z=0;
  auto views=circleViews(1);
  boss.startTelegraph(BossAttack::Electric,views,0);
  for(int t=0;t<300 && boss.state!=BossState::Execute;t++) boss.step(views);
  require(boss.state==BossState::Execute,"solo drive reaches Execute");
  int eggs=0; for(const auto& e:boss.volley) if(e.active) ++eggs;
  require(eggs==0 && boss.volleyRotation==0,"solo volley spawns nothing");
 }
}

void testTargetingProbes() {
 // Equidistant probe: rotation dominates, spread stays tight.
 {
  GoldenChicken boss; boss.x=0; boss.z=0;
  std::array<CombatantView,12> views{};
  for(int i=0;i<12;i++) { const float ang=static_cast<float>(i)*0.523599f; views[static_cast<std::size_t>(i)]={std::cos(ang)*4.f,std::sin(ang)*4.f,true,false,100}; }
  bool streakOk=true;
  for(int t=0;t<15000;t++) { boss.step(views); streakOk=streakOk && boss.targetStreak<=2; }
  require(streakOk,"golden never targets 3 in a row while alternatives exist");
  int mn=10000,mx=0;
  for(int i=0;i<12;i++) { mn=std::min(mn,boss.timesTargeted[static_cast<std::size_t>(i)]); mx=std::max(mx,boss.timesTargeted[static_cast<std::size_t>(i)]); }
  require(mn>=1,"every player targeted at least once (equidistant)");
  require(mx<=3*mn,"equidistant targeting spread stays within 3x (measured 9/3; the boss moves, so distances vary in practice)");
  std::cout<<"SIM targeting-equidistant min="<<mn<<" max="<<mx<<"\n";
 }
 // Varied-distance probe: nearest dominates, but no slot is excluded.
 {
  GoldenChicken boss; boss.x=0; boss.z=0;
  std::array<CombatantView,12> views{};
  for(int i=0;i<12;i++) { const float r=2.f+static_cast<float>(i)*0.4f; const float ang=static_cast<float>(i)*0.523599f; views[static_cast<std::size_t>(i)]={std::cos(ang)*r,std::sin(ang)*r,true,false,100}; }
  for(int t=0;t<15000;t++) boss.step(views);
  int mn=10000,mx=0;
  for(int i=0;i<12;i++) { mn=std::min(mn,boss.timesTargeted[static_cast<std::size_t>(i)]); mx=std::max(mx,boss.timesTargeted[static_cast<std::size_t>(i)]); }
  require(mn>=1,"every player targeted at least once (varied distance)");
  require(mx<=10*mn,"varied-distance spread stays within the measured 10x baseline (proximity-dominated: radius 2.0-6.4)");
  std::cout<<"SIM targeting-varied min="<<mn<<" max="<<mx<<"\n";
 }
 // Fireball targeting: weighted random over ALL active players.
 {
  GoldenChicken boss; boss.x=0; boss.z=0;
  std::array<CombatantView,12> views{};
  for(int i=0;i<12;i++) { const float ang=static_cast<float>(i)*0.523599f; views[static_cast<std::size_t>(i)]={std::cos(ang)*4.f,std::sin(ang)*4.f,true,false,100}; }
  int picked[12]={};
  for(int k=0;k<1200;k++) { const int t=boss.fireTarget(views); require(t>=0 && t<12,"fireTarget picks a live player"); ++picked[t]; }
  int mn=1200,mx=0;
  for(int i=0;i<12;i++) { mn=std::min(mn,picked[i]); mx=std::max(mx,picked[i]); }
  require(mn>=1,"every player fireball-targeted at least once");
  require(mx<=3*mn,"fireball spread stays within 3x at equal distance");
  std::cout<<"SIM fireTarget min="<<mn<<" max="<<mx<<"\n";
 }
 // Regional nearest targeting follows POSITION, not index: swapping two
 // players' positions swaps the target.
 {
  KettleWarden w; w.x=0; w.z=0;
  std::array<CombatantView,12> views{};
  for(int i=0;i<12;i++) views[static_cast<std::size_t>(i)]={5.f+static_cast<float>(i),0.f,true,false,100};
  views[11]={1.f,0.f,true,false,100};
  w.state=BossState::Approach; w.timer=1;
  w.step(views);
  require(w.target==11,"nearest targeting picks the nearest player, not the lowest slot");
 }
}

void testDomainSingleSpend() {
 // DomainState level: one charge, never stacked, spend is guarded.
 {
  DomainState d;
  require(!canUseDomain(d),"locked domain has no charge");
  require(unlockDomain(d) && canUseDomain(d),"unlock grants exactly one charge");
  require(!unlockDomain(d),"unlock is not repeatable");
  require(spendDomainCharge(d) && !canUseDomain(d),"spend consumes the charge");
  require(!spendDomainCharge(d),"second spend does nothing");
  require(restForNewDay(d,true,false,false) && canUseDomain(d),"rest restores exactly one charge");
  require(restForNewDay(d,true,false,false) && canUseDomain(d),"rest never stacks charges");
  require(!restForNewDay(d,true,true,false),"rest refused during a boss encounter");
 }
 // Session level: 12 simultaneous interact presses spend exactly one charge.
 {
  Session s;
  require(unlockDomain(s.domain),"session domain unlocked");
  require(s.startRegionalFight(BossId::KettleWarden,4095),"kettle fight starts at 12");
  s.regionalCinematicDoneThisFight=true; // bypass the entrance QTE
  std::array<Input,12> in{};
  for(auto& i:in) i.connected=true;
  s.stepRegionalFight(in,4095); // release tick: clears domainUseHeld
  for(auto& i:in) i.interact=true;
  s.stepRegionalFight(in,4095);
  require(!s.domain.domainChargeAvailable && s.regional->arena().domainActive,"12 simultaneous presses spend one charge");
  require(s.domain.domainLastSpentDay==s.domain.worldDay,"spend day recorded");
  // Release, then press again: nothing left to spend.
  for(auto& i:in) i.interact=false;
  s.stepRegionalFight(in,4095);
  for(auto& i:in) i.interact=true;
  s.stepRegionalFight(in,4095);
  require(!s.domain.domainChargeAvailable,"second press spends nothing");
 }
}

void testFriendlyFire() {
 // Practice target: an egg through a teammate deals no teammate damage.
 {
  Arena a(false); a.setPresence(3);
  a.players[0].x=0; a.players[0].z=2; a.players[0].inventory=12;
  a.players[1].x=0; a.players[1].z=0;
  std::array<Input,12> in{}; in[0].connected=in[1].connected=true;
  in[0].aimX=0; in[0].aimZ=-1; in[0].fire=true;
  const int before=a.targetHealth;
  for(int t=0;t<30;t++) { a.clearEvents(); a.step(in); in[0].fire=false; }
  require(a.targetHealth<before,"egg reached the practice target");
  require(a.players[1].health==100,"teammate in the egg path takes no damage");
 }
 // Encounter path: same, against a regional boss.
 {
  KettleWardenEncounter e(BossId::KettleWarden,3);
  e.boss.x=0; e.boss.z=-2; e.boss.timer=1000;
  e.arena.players[0].x=0; e.arena.players[0].z=2; e.arena.players[0].inventory=12;
  e.arena.players[1].x=0; e.arena.players[1].z=0;
  std::array<Input,12> in{}; in[0].connected=in[1].connected=true;
  in[0].aimX=0; in[0].aimZ=-1; in[0].fire=true;
  const int before=e.bossHealth;
  for(int t=0;t<30;t++) { e.arena.clearEvents(); e.step(in); in[0].fire=false; }
  require(e.bossHealth<before,"egg reached the regional boss");
  require(e.arena.players[1].health==100,"teammate in the egg path takes no damage (encounter)");
 }
 // Poison contagion is a status effect, not friendly fire: it still works.
 {
  Arena a(true); a.setPresence(3);
  a.boss.state=BossState::Flight; a.boss.timer=1000;
  a.players[0].x=0; a.players[0].z=0; a.players[0].poisonDoses=2;
  a.players[1].x=0.5f; a.players[1].z=0;
  auto in=idle(3);
  a.clearEvents(); a.step(in);
  require(a.players[1].poisonDoses==1,"2-dose contagion still spreads (established, not friendly fire)");
 }
}

void testReviveAt12() {
 // Tie-break documented: equidistant downed players revive lowest-index first.
 {
  Arena a(true); a.setPresence(4095);
  a.boss.state=BossState::Flight; a.boss.timer=100000;
  a.players[0].x=0; a.players[0].z=0;
  a.players[5].health=0; a.players[5].x=1.5f; a.players[5].z=0;
  a.players[7].health=0; a.players[7].x=-1.5f; a.players[7].z=0;
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  in[0].interact=true;
  a.clearEvents(); a.step(in);
  require(a.players[0].reviveTarget==5,"equidistant revive picks the lowest-index downed player (documented tie-break)");
  for(int t=0;t<90;t++) { a.clearEvents(); a.step(in); }
  require(a.players[5].health==50,"first downed player revived at 50 HP");
  require(a.players[5].reviveProtectionTicks>0,"revived player has protection");
  for(int t=0;t<100;t++) { a.clearEvents(); a.step(in); }
  require(a.players[7].health==50,"second downed player revived next");
 }
 // A high slot can revive: helper 11 revives player 3.
 {
  Arena a(true); a.setPresence(4095);
  a.boss.state=BossState::Flight; a.boss.timer=100000;
  a.players[11].x=0; a.players[11].z=0;
  a.players[3].health=0; a.players[3].x=1.f; a.players[3].z=0;
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  in[11].interact=true;
  for(int t=0;t<100;t++) { a.clearEvents(); a.step(in); }
  require(a.players[3].health==50,"slot 11 revives slot 3");
 }
 // Cure: a poisoned teammate is cured by the same hold.
 {
  Arena a(true); a.setPresence(4095);
  a.boss.state=BossState::Flight; a.boss.timer=100000;
  a.players[0].x=0; a.players[0].z=0;
  a.players[2].x=1.f; a.players[2].z=0; a.players[2].poisonDoses=1;
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  in[0].interact=true;
  for(int t=0;t<100;t++) { a.clearEvents(); a.step(in); }
  require(a.players[2].poisonDoses==0,"poisoned teammate cured by the hold");
 }
}

void testSusanoStagesAt12() {
 // Stage fractions of a 7500 HP fixture (4/5, 3/5, 2/5, 1/5). The live 12-player latch is the four-player bar; this block only checks the fraction math.
 const int maxHp=7500;
 {
  SusanoChicken s; s.state=BossState::Approach;
  s.syncPhaseToHealth(6001,maxHp); require(s.stage==1,"above 4/5 stays stage 1");
  s.syncPhaseToHealth(6000,maxHp); require(s.stage==2,"4/5 threshold enters stage 2");
  s.completeTransition(); s.state=BossState::Approach;
  s.syncPhaseToHealth(4500,maxHp); require(s.stage==3,"3/5 threshold enters stage 3");
  s.completeTransition(); s.state=BossState::Approach;
  s.syncPhaseToHealth(3000,maxHp); require(s.stage==4,"2/5 threshold enters stage 4");
  s.completeTransition(); s.state=BossState::Approach;
  s.syncPhaseToHealth(1500,maxHp); require(s.stage==5 && s.enraged,"1/5 threshold enters enraged stage 5");
 }
 // One stage per call: a single hit cannot skip a stage.
 {
  SusanoChicken s; s.state=BossState::Approach;
  s.syncPhaseToHealth(100,maxHp); require(s.stage==2,"a killing-range hit advances one stage only");
 }
 // A wipe restarts at stage 1 (fresh encounter): the stage is per-attempt state.
 {
  SusanoChickenEncounter e(BossId::SusanoChicken,4095);
  require(e.boss.stage==1,"fresh susano attempt starts at stage 1");
 }
}

void testTrialSoloSolvable() {
 // Palate Trial: a single egg judges a presented plate; no player-count gate.
 TruffleTyrant t;
 // Drive the boss until a trial presents, or force the state directly:
 // tryPlateHit is the mechanism; the test pins the mechanism, not the RNG.
 t.trial=TrialState::Presented; t.trialReal=1;
 t.trialX[0]=-2.f; t.trialZ[0]=0.f; t.trialX[1]=0.f; t.trialZ[1]=0.f; t.trialX[2]=2.f; t.trialZ[2]=0.f;
 require(!t.tryPlateHit(0.f,0.f,0.1f),"a fresh egg cannot judge (0.25s flight rule)");
 require(t.tryPlateHit(0.f,0.f,0.3f),"a flown egg on the real plate judges the trial");
 require(t.trial==TrialState::Judged && t.trialCorrect,"correct plate judged correct");
 require(!t.tryPlateHit(2.f,0.f,0.3f),"one judgment per trial");
 // Solo encounter: an egg onto a presented plate is consumed by judgment.
 {
  TruffleTyrantEncounter e(BossId::TruffleTyrant,1);
  e.boss.trial=TrialState::Presented; e.boss.trialReal=0;
  e.boss.trialX[0]=0.f; e.boss.trialZ[0]=-2.f;
  e.arena.eggs[0]={0.f,-2.f,0.f,0.f,0.3f,0,true,10};
  auto in=idle(1);
  e.arena.clearEvents(); e.step(in);
  require(!e.arena.eggs[0].active && e.boss.trial==TrialState::Judged,"solo egg judges the trial in a live encounter");
 }
}

// ---- Scripted fight sims: real state transitions, spec section 20 ----
// Deterministic driver: strafe orbit + aimed fire + dodge on Execute +
// nearest-helper revive + supply/pad refill. Default builds, default soy.
// No Domain use (tested separately). Metrics print to stdout; the suite
// pins the observed outcomes as regression baselines (see design doc
// section 5) and asserts the invariants on every run.
struct SimResult { bool won=false; int ticks=0; int survivors=0; int dmgMin=0; int dmgMax=0; int stagesReached=1; };

std::array<Input,12> simInputs(Arena& a,float bossX,float bossZ,BossState bossState,unsigned presence,bool combatArena,bool useCharge=false) {
 std::array<Input,12> in{};
 // One reviver: the living player nearest to any downed player.
 int reviver=-1,reviveTarget=-1; float bestD=1e9f;
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0 || a.players[i].health<=0) continue;
  for(unsigned j=0;j<12;j++) {
   if((presence&(1u<<j))==0 || a.players[j].health>0) continue;
   const float d=dist2(a.players[i].x,a.players[i].z,a.players[j].x,a.players[j].z);
   if(d<bestD) { bestD=d; reviver=static_cast<int>(i); reviveTarget=static_cast<int>(j); }
  }
 }
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) { in[i].connected=false; continue; }
  auto& p=a.players[i];
  in[i].connected=true;
  if(p.health<=0) continue;
  if(static_cast<int>(i)==reviver && bossState!=BossState::Execute) {
   const auto& t=a.players[static_cast<std::size_t>(reviveTarget)];
   const float dx=t.x-p.x,dz=t.z-p.z,d2=dx*dx+dz*dz;
   in[i].guard=true; // halves hits while walking to / holding the revive
   if(d2>1.f) { const float d=std::sqrt(d2); in[i].x=dx/d; in[i].z=dz/d; }
   else in[i].interact=true;
   continue;
  }
  float dx=bossX-p.x,dz=bossZ-p.z,d=std::sqrt(dx*dx+dz*dz);
  if(d<0.001f) { dx=0; dz=1; d=1; }
  float tx=-dz/d,tz=dx/d;
  if(i%2==1) { tx=-tx; tz=-tz; }
  float mx=0,mz=0;
  if(bossState==BossState::Telegraph || bossState==BossState::Execute) {
   // Diagonal: marks lock at Telegraph, so leave the marked ground (radial
   // component) and leave cones/lines (tangential component) before the
   // burst. Equal weights handle both ground circles and directed cones.
   mx=-dx/d+tx; mz=-dz/d+tz;
   // Wall awareness: near a boundary, slide toward the middle instead of
   // backing into the wall, where fireballs corner the player.
   const float boundX=combatArena?8.5f:5.5f;
   if(std::abs(p.x)>boundX || p.z>4.f || p.z<-3.5f) {
    const float cx=0-p.x,cz=0.5f-p.z,cl=std::sqrt(cx*cx+cz*cz);
    if(cl>0.001f) { mx=tx+cx/cl*0.8f; mz=tz+cz/cl*0.8f; }
   }
   const float ml=std::sqrt(mx*mx+mz*mz);
   if(ml>0.001f) { mx/=ml; mz/=ml; }
  } else if(p.inventory<=2) {
   // Refill: supply piles in combat arenas, own pad in encounter arenas.
   // Only during safe states (Recovery/Flight, any distance) or during
   // Approach when the pile is close; never abandon the orbit for a long
   // supply run while the boss is closing in.
   float bx=0,bz=0,bd=1e9f;
   if(combatArena) {
    for(int k=0;k<Arena::kSupplyCount;k++) {
     const float sx=Arena::supplyX(k),sz=Arena::supplyZ(k);
     const float dd=dist2(sx,sz,p.x,p.z);
     if(dd<bd) { bd=dd; bx=sx; bz=sz; }
    }
   } else { bx=Arena::pad(static_cast<int>(i)); bz=Arena::padZ(static_cast<int>(i)); bd=dist2(bx,bz,p.x,p.z); }
   const bool safeWindow=bossState==BossState::Recovery || bossState==BossState::Flight ||
     (bossState==BossState::Approach && bd<=16.f);
   if(safeWindow) {
    if(bd>1.f) { const float dd=std::sqrt(bd); mx=(bx-p.x)/dd; mz=(bz-p.z)/dd; }
    else { mx=0; mz=0; in[i].collect=true; }
   } else {
    float rx=0,rz=0;
    const float want=3.2f+static_cast<float>(i%4)*0.7f; // spread the ring: 3.2/3.9/4.6/5.3
    if(d>want+0.8f) { rx=dx/d*0.6f; rz=dz/d*0.6f; }
    else if(d<want-0.8f) { rx=-dx/d*0.6f; rz=-dz/d*0.6f; }
    mx=tx*0.8f+rx; mz=tz*0.8f+rz;
    const float ml=std::sqrt(mx*mx+mz*mz);
    if(ml>0.001f) { mx/=ml; mz/=ml; }
   }
  } else {
   // Strafe orbit: hold radius 2.5-5, tangent with radial correction.
   float rx=0,rz=0;
   const float want=3.2f+static_cast<float>(i%4)*0.7f; // spread the ring: 3.2/3.9/4.6/5.3
   if(d>want+0.8f) { rx=dx/d*0.6f; rz=dz/d*0.6f; }
   else if(d<want-0.8f) { rx=-dx/d*0.6f; rz=-dz/d*0.6f; }
   mx=tx*0.8f+rx; mz=tz*0.8f+rz;
   const float ml=std::sqrt(mx*mx+mz*mz);
   if(ml>0.001f) { mx/=ml; mz/=ml; }
  }
  // Hazard avoidance lives in the final pass below (after
  // dodgePropMarks), so it also covers the reviver branch above, which
  // returns early, and so a prop-mark dodge never steers a player into
  // a hazard. The encounter Arenas hold a dummy boss with no active
  // hazards, so the pass is a no-op there.
  in[i].x=mx; in[i].z=mz;
  in[i].aimX=dx/d; in[i].aimZ=dz/d;
  // Projectile dodge: fireballs and volley eggs outrun walking and persist
  // across boss states, so dodge when one closes within 2 units. The Arena
  // grants the dodge when the cooldown allows; evasion covers the hit.
  bool projectileClose=false;
  if(combatArena) {
   for(const auto& f:a.boss.fireballs) if(f.active) {
    const float fx=p.x-f.x,fz=p.z-f.z;
    if(fx*fx+fz*fz<4.f && f.vx*fx+f.vz*fz>0) projectileClose=true;
   }
   for(const auto& e:a.boss.volley) if(e.active) {
    const float ex=p.x-e.x,ez=p.z-e.z;
    if(ex*ex+ez*ez<4.f && e.vx*ex+e.vz*ez>0) projectileClose=true;
   }
  }
  if(projectileClose) { if(p.dodgeCooldown<=0) in[i].dodge=true; else in[i].guard=true; }
  if(useCharge) {
   // Charged-egg policy (Chashu heat mechanic): hold charge until full,
   // release for one tick, re-charge. Dodging on Execute loses a partial
   // charge; survival comes first.
   if(p.charging && p.chargeTicks>=60) { /* release: charge stays false */ }
   else if(bossState==BossState::Execute) { if(p.dodgeCooldown<=0) in[i].dodge=true; else in[i].guard=true; }
   else in[i].charge=true;
  } else {
   if(bossState==BossState::Execute) { if(p.dodgeCooldown<=0) in[i].dodge=true; else in[i].guard=true; }
   if(p.throwCooldown<=0 && p.inventory>0 && !in[i].guard) in[i].fire=true;
  }
 }
 if(combatArena) for(int i=0;i<12;i++) dodgePropMarks(a,i,in[static_cast<std::size_t>(i)]); // Living Arena: players step out of the Chicken's marked landing zones
 // Hazard avoidance (final movement authority): step out of an active
 // hazard circle — and route around it — instead of standing in the
 // flame (Ember Ring flames, Scorched Earth zones, poison pools). The
 // old in-loop version only fired inside the 1.2 damage radius and was
 // skipped entirely by the reviver branch above, and a prop-mark dodge
 // could steer a player back into a zone: measured dwells of 19-37
 // ticks inside hazards. A human sees the zone and does not walk into
 // it, and does not stand in fire to revive: steering out stalls the
 // revive (interact stays set, but the stillness condition fails) until
 // the zone expires (180 ticks); the downed player takes no hazard
 // damage while down. Trigger radius
 // 1.8 (damage radius 1.2 + 0.6 margin); steers from the nearest hazard
 // in range. Planted exactly underfoot, back away from the boss. Runs
 // last so it wins over the orbit, refill, telegraph-dodge, and
 // prop-mark movement. Aim, throws, and dodges are untouched.
 for(int i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  const auto& p=a.players[static_cast<std::size_t>(i)];
  if(p.health<=0) continue;
  int best=-1; float bestD2=1e9f;
  for(int h=0;h<4;h++) if(a.boss.hazardActive[h]) {
   const float hx=p.x-a.boss.hazardX[h],hz=p.z-a.boss.hazardZ[h],hd=hx*hx+hz*hz;
   if(hd<=3.24f && hd<bestD2) { bestD2=hd; best=h; }
  }
  if(best<0) continue;
  const float hx=p.x-a.boss.hazardX[best],hz=p.z-a.boss.hazardZ[best];
  const float dd=std::sqrt(bestD2);
  if(dd>0.001f) { in[static_cast<std::size_t>(i)].x=hx/dd; in[static_cast<std::size_t>(i)].z=hz/dd; }
  else {
   const float bx=p.x-bossX,bz=p.z-bossZ,bl=std::sqrt(bx*bx+bz*bz);
   if(bl>0.001f) { in[static_cast<std::size_t>(i)].x=bx/bl; in[static_cast<std::size_t>(i)].z=bz/bl; }
   else { in[static_cast<std::size_t>(i)].x=1.f; in[static_cast<std::size_t>(i)].z=0.f; }
  }
 }
 return in;
}

SimResult runArenaSim(unsigned presence,int finalPhase,int tickCap,bool& streakOk) {
 Arena a(true); a.finalPhase=finalPhase; a.setPresence(presence);
 int dmg[12]={}; int prev[12];
 for(int i=0;i<12;i++) prev[i]=100;
 SimResult r; streakOk=true;
 for(int t=0;t<tickCap;t++) {
  int living=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && a.players[i].health>0) ++living;
  if(living>=2) streakOk=streakOk && a.boss.targetStreak<=2;
  a.clearEvents();
  a.step(simInputs(a,a.boss.x,a.boss.z,a.boss.state,presence,true));
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0) continue;
   if(a.players[i].health<prev[i]) dmg[i]+=prev[i]-a.players[i].health;
   prev[i]=a.players[i].health;
  }
  r.ticks=t+1;
  if(a.boss.state==BossState::Defeated) { r.won=true; break; }
  bool any=false; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && a.players[i].health>0) any=true;
  if(!any) break;
 }
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  if(a.players[i].health>0) ++r.survivors;
  if(i==0 || dmg[i]<r.dmgMin) r.dmgMin=dmg[i];
  r.dmgMax=std::max(r.dmgMax,dmg[i]);
 }
 return r;
}

template<typename Encounter>
SimResult runEncounterSim(BossId id,unsigned presence,int tickCap,bool useCharge=false) {
 Encounter e(id,presence);
 int dmg[12]={}; int prev[12];
 for(int i=0;i<12;i++) prev[i]=100;
 SimResult r;
 const int startHp=e.bossHealth;
 for(int t=0;t<tickCap;t++) {
  e.arena.clearEvents();
  e.step(simInputs(e.arena,e.boss.x,e.boss.z,e.boss.state,presence,false,useCharge));
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0) continue;
   if(e.arena.players[i].health<prev[i]) dmg[i]+=prev[i]-e.arena.players[i].health;
   prev[i]=e.arena.players[i].health;
  }
  r.ticks=t+1;
  if(e.defeated) { r.won=true; break; }
  bool any=false; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && e.arena.players[i].health>0) any=true;
  if(!any) break;
 }
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  if(e.arena.players[i].health>0) ++r.survivors;
  if(i==0 || dmg[i]<r.dmgMin) r.dmgMin=dmg[i];
  r.dmgMax=std::max(r.dmgMax,dmg[i]);
 }
 require(e.bossHealth<startHp,"sim eggs land: boss HP decreases");
 return r;
}

SimResult runSusanoSim(unsigned presence,int tickCap) {
 SusanoChickenEncounter e(BossId::SusanoChicken,presence);
 int dmg[12]={}; int prev[12];
 for(int i=0;i<12;i++) prev[i]=100;
 SimResult r;
 for(int t=0;t<tickCap;t++) {
  e.arena.clearEvents();
  e.step(simInputs(e.arena,e.boss.x,e.boss.z,e.boss.state,presence,false));
  r.stagesReached=std::max(r.stagesReached,e.boss.stage);
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0) continue;
   if(e.arena.players[i].health<prev[i]) dmg[i]+=prev[i]-e.arena.players[i].health;
   prev[i]=e.arena.players[i].health;
  }
  r.ticks=t+1;
  if(e.defeated) { r.won=true; break; }
  bool any=false; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && e.arena.players[i].health>0) any=true;
  if(!any) break;
 }
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  if(e.arena.players[i].health>0) ++r.survivors;
  if(i==0 || dmg[i]<r.dmgMin) r.dmgMin=dmg[i];
  r.dmgMax=std::max(r.dmgMax,dmg[i]);
 }
 return r;
}

void printSim(const char* name,const SimResult& r) {
 std::cout<<"SIM "<<name<<" won="<<(r.won?1:0)<<" ticks="<<r.ticks<<" survivors="<<r.survivors
  <<" dmgMin="<<r.dmgMin<<" dmgMax="<<r.dmgMax<<" stages="<<r.stagesReached<<"\n";
}

void testSims() {
 bool streak=true;
 const SimResult soloKettle=runEncounterSim<KettleWardenEncounter>(BossId::KettleWarden,1,18000);
 printSim("solo-kettle",soloKettle);
 require(soloKettle.won,"solo scripted win vs Kettle Warden (no revive needed)");
 const SimResult soloChashu=runEncounterSim<ChashuEmperorEncounter>(BossId::ChashuEmperor,1,18000,true);
 printSim("solo-chashu",soloChashu);
 require(soloChashu.won,"solo scripted win vs Chashu Emperor (pig, no revive needed)");
 const SimResult soloGolden=runArenaSim(1,1,18000,streak);
 printSim("solo-golden-p1",soloGolden);
 require(soloGolden.won,"solo scripted win vs Golden Chicken phase 1");
 const SimResult party4p1=runArenaSim(15,1,18000,streak);
 printSim("party4-golden-p1",party4p1);
 // Re-measured with the four-player opening bar (1275, half-step).
 // The scripted 4-player party wins phase 1 (1083 ticks, 4 survivors).
 // Solo still wins above.
 require(party4p1.won && party4p1.survivors==4 && party4p1.ticks>0 && party4p1.ticks<18000,
         "4-player scripted Golden phase 1 win on the four-player bar");
 const SimResult party4full=runArenaSim(15,3,18000,streak);
 printSim("party4-golden-full",party4full);
 // Measure-only: the scripted default-loadout party's full-fight outcome
 // under the live 2x divisor is D6 evidence, pinned coarsely in
 // testMeasuredBaselines, not a Phase G structural gate.
 (void)party4full;
 require(streak,"golden streak cap holds across the scripted fights");
 const SimResult party8=runEncounterSim<LanternFowlEncounter>(BossId::LanternFowl,255,18000);
 printSim("party8-lantern",party8);
 require(party8.won,"8-player scripted win vs Lantern Fowl");
 const SimResult party12k=runEncounterSim<KettleWardenEncounter>(BossId::KettleWarden,4095,18000);
 printSim("party12-kettle",party12k);
 require(party12k.won,"12-player scripted win vs Kettle Warden (flat regional damage)");
 const SimResult party12g=runArenaSim(4095,3,18000,streak);
 printSim("party12-golden",party12g);
 require(streak,"golden streak cap holds at 12 players");
 const SimResult party12s=runSusanoSim(4095,18000);
 printSim("party12-susano",party12s);
 // 12-player Golden/Susano outcomes are D6 evidence, pinned in
 // testTwelvePlayerBaselines after the first measured run.
 (void)party12g; (void)party12s;
}

void testMeasuredBaselines() {
 // Coarse pins on the measure-only sim outcomes under the DECIDED
 // divisor (D6 DECIDED, Boss 2026-11-13 11:49 EST: cap at 2x; n=1..4
 // bit-identical to the established formula). The pins are coarse
 // (won/lost, survivors, progress bounds), never tick-exact. See
 // design doc section 5 for the measured numbers, before and after
 // the cap.
 bool streak=true;
 const SimResult party4full=runArenaSim(15,3,18000,streak);
 require(!party4full.won,"baseline: scripted 4-player party wipes the full Golden fight under the 2x divisor");
 require(party4full.survivors==0,"baseline: 4-player full-fight wipe leaves no survivors");
 // Re-pinned for the Living Arena (2026-11-18): this single-seed wipe tick is chaotic (props shift the
 // Chicken's timing). Over 30 perturbed starts the mean wipe moved 3370 -> 3160 ticks (dodging bots) and
 // 3116 (prop-using bots, which also deal 5% more boss damage); almost every wipe is in Phase 2.
 require(party4full.ticks>2000 && party4full.ticks<18000,"baseline: 4-player wipe comes deep in the fight, not at the start or by timeout");
 const SimResult party12g=runArenaSim(4095,3,18000,streak);
 // Twelve cooks throw at the four-player bar (1275 per phase). Measured:
 // they clear the full fight, 10 survivors, 1549 ticks.
 require(party12g.won,"baseline: 12 players clear the full Golden fight on the four-player bar");
 require(party12g.survivors==10,"baseline: 10 of 12 survive the 12-player Golden clear");
 require(party12g.ticks>1000 && party12g.ticks<18000,"baseline: the 12-player clear is a real fight, not a one-tick bug or a timeout");
 const SimResult party12s=runSusanoSim(4095,18000);
 require(party12s.won,"baseline: scripted 12-player party beats Susano (flat damage)");
 require(party12s.survivors==12,"baseline: all 12 survive Susano");
 require(party12s.stagesReached==5,"baseline: Susano reaches all 5 stages at 12 players");
 require(party12s.ticks<18000,"baseline: Susano win comes within the tick cap");
 require(streak,"golden streak cap holds across the baseline fights");
}
} // namespace

int main() {
 testDivisor();
 testTables();
 testEncounterConstruction();
 testLatchRules();
 testVolleyRotation();
 testTargetingProbes();
 testDomainSingleSpend();
 testFriendlyFire();
 testReviveAt12();
 testSusanoStagesAt12();
 testTrialSoloSolvable();
 testSims();
 testMeasuredBaselines();
 std::cout<<"boss_scaling checks="<<checks<<"\n";
 return 0;
}

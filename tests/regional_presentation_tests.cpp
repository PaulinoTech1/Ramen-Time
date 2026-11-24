// Regional presentation (Operation Big Screen D3 / Operation Make It
// Work section 3): the RegionalFight accessors the Android renderer and
// HUD consume must report the LIVE encounter, not the opening arena.
// The renderer draws the regional arena and the boss at its live
// position; the top-of-screen HUD bar reads boss HP from these values
// (no overhead bar is drawn above the boss); the HUD names the boss
// from the registry (bossDef displayName), never from a hardcoded
// Java string.
#include <cstdlib>
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/boss_registry.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 // --- Every playable encounter reports its live state ---
 {
  RegionalFight kettle{KettleWardenEncounter{BossId::KettleWarden,400,350,1}};
  require(kettle.id()==BossId::KettleWarden,"the Kettle Warden fight reports its own id");
  require(kettle.bossState()==static_cast<int>(BossState::Approach),"the Kettle Warden starts in Approach");
  require(kettle.bossHeight()==0.f,"a grounded boss reports height 0 (the renderer draws a fixed body, not a height-sized box)");
  require(kettle.bossPhase()==0,"a single-phase regional reports phase 0");
  require(kettle.susanoStage()==0,"a non-Susano fight reports stage 0");
  require(kettle.bossHealth()==400 && kettle.bossMaxHealth()==400,"the Kettle Warden starts at full solo HP");
  RegionalFight rail{RailConductorEncounter{BossId::RailConductor,550,350,1}};
  require(rail.bossState()==static_cast<int>(BossState::Approach),"the Rail Conductor starts in Approach");
  require(rail.bossPhase()==0,"the Rail Conductor has no phase");
  RegionalFight brine{BrineMatriarchEncounter{BossId::BrineMatriarch,600,350,1}};
  require(brine.bossState()==static_cast<int>(BossState::Approach),"the Brine Matriarch starts in Approach");
  require(brine.bossHealth()==600,"the Brine Matriarch starts at 600 solo HP");
  RegionalFight chashu{ChashuEmperorEncounter{BossId::ChashuEmperor,550,350,1}};
  require(chashu.bossState()==static_cast<int>(BossState::Approach),"the Chashu Emperor starts in Approach");
  RegionalFight titan{TonkotsuTitanEncounter{BossId::TonkotsuTitan,600,350,1}};
  require(titan.bossState()==static_cast<int>(BossState::Approach),"the Tonkotsu Titan starts in Approach");
  RegionalFight tyrant{TruffleTyrantEncounter{BossId::TruffleTyrant,650,350,1}};
  require(tyrant.bossState()==static_cast<int>(BossState::Approach),"the Truffle Tyrant starts in Approach");
 }
 // --- The Golden rematch reports phase 1 and Flight; Susano reports stage 1 ---
 {
  RegionalFight golden{GoldenChickenEncounter{BossId::GoldenChicken,1200,600,1}};
  require(golden.bossPhase()==1,"the Golden rematch reports phase 1");
  require(golden.bossState()==static_cast<int>(BossState::Flight),"the Golden rematch starts in Flight");
  require(golden.susanoStage()==0,"the Golden fight is not a Susano stage");
  RegionalFight susano{SusanoChickenEncounter{BossId::SusanoChicken,2000,500,1}};
  require(susano.susanoStage()==1,"a fresh Susano fight reports stage 1");
  require(susano.bossPhase()==0,"Susano has no phase field; the stage is the phase");
  require(susano.bossState()==static_cast<int>(BossState::Approach),"Susano starts in Approach");
 }
 // --- The accessors track live state: a Telegraph and a lifted height show up ---
 {
  RailConductorEncounter e{BossId::RailConductor,550,350,1};
  e.boss.state=BossState::Telegraph;
  e.boss.height=1.5f;
  RegionalFight rf{std::move(e)};
  require(rf.bossState()==static_cast<int>(BossState::Telegraph),"a telegraphing boss reports Telegraph");
  require(rf.bossHeight()==1.5f,"a lifted boss reports its live height");
  GoldenChickenEncounter g{BossId::GoldenChicken,1200,600,1};
  g.boss.state=BossState::Execute;
  g.boss.phase=2;
  RegionalFight rg{std::move(g)};
  require(rg.bossState()==static_cast<int>(BossState::Execute),"an executing Golden reports Execute");
  require(rg.bossPhase()==2,"a phase-2 Golden reports phase 2");
 }
 // --- The registry names every playable boss (the HUD authority, not Java) ---
 {
  const BossId playable[]={BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,BossId::RailConductor,BossId::BrineMatriarch,BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant,BossId::GoldenChicken,BossId::SusanoChicken};
  for(const auto id:playable) {
   const auto* def=bossDef(id);
   require(def!=nullptr,"every playable boss has a registry row");
   require(def->displayName!=nullptr && std::string(def->displayName).size()>0,"every playable boss has a display name for the HUD");
  }
  require(std::string(bossDef(BossId::RailConductor)->displayName)=="The Rail Conductor","the registry names the Rail Conductor");
  require(std::string(bossDef(BossId::BrineMatriarch)->displayName)=="The Brine Matriarch","the registry names the Brine Matriarch");
  require(bossDef(static_cast<BossId>(99))==nullptr,"an out-of-range boss id has no registry row");
 }
 // --- PIG-03 presentation: the Tyrant's trial, judgment, aroma, and
 // trial outcome read through the accessors; every other boss reports
 // 0 for all four (the snapshot slots [55..58] carry these values) ---
 {
  RegionalFight tyrant{TruffleTyrantEncounter{BossId::TruffleTyrant,650,350,1}};
  require(tyrant.bossTrial()==0,"a fresh Tyrant fight reports trial Idle");
  require(tyrant.bossJudgment()==0,"a fresh Tyrant fight reports judgment Rejection");
  require(tyrant.bossAroma()==0,"a fresh Tyrant fight reports aroma Fresh");
  require(tyrant.bossTrialCorrect()==0,"a fresh Tyrant fight reports no correct trial");
  RegionalFight kettle{KettleWardenEncounter{BossId::KettleWarden,400,300,1}};
  require(kettle.bossTrial()==0 && kettle.bossJudgment()==0 && kettle.bossAroma()==0 && kettle.bossTrialCorrect()==0,"a boss without the Tyrant's mechanics reports 0 for all four");
  TruffleTyrantEncounter e{BossId::TruffleTyrant,650,350,1};
  e.boss.trial=TrialState::Presented; e.boss.trialReal=1; e.boss.trialSteam[1]=true;
  e.boss.judgment=CriticsJudgment::Revision; e.boss.state=BossState::Execute; e.boss.attack=TruffleAttack::AromaticOverload; e.boss.elapsed=50;
  RegionalFight rf{std::move(e)};
  require(rf.bossTrial()==1,"a Presented trial reports 1");
  require(rf.bossJudgment()==1,"a Revision judgment reports 1");
  require(rf.bossAroma()==1,"a Concentrated aroma reports 1");
  auto& moved=std::get<TruffleTyrantEncounter>(rf.enc).boss;
  moved.trial=TrialState::Judged; moved.trialCorrect=true;
  require(rf.bossTrial()==2 && rf.bossTrialCorrect()==1,"a Judged correct trial reports 2 and 1");
 }
 // --- Attack-index coverage (D7 tripwire): the Java HUD carries one hint
 // per Golden attack, Cluck 0 through VenomFrenzy 27. If a new attack is
 // added here, the Java attacks[] array and the UNKNOWN ATTACK fallback
 // must be updated with it; a new attack must never silently inherit
 // another attack's guidance.
 {
  require(static_cast<int>(BossAttack::Cluck)==0,"Cluck is attack 0");
  require(static_cast<int>(BossAttack::BlackHole)==19,"BlackHole is attack 19");
  require(static_cast<int>(BossAttack::PinballPeck)==18,"Pinball Peck is attack 18");
  require(static_cast<int>(BossAttack::EmberRing)==20,"Ember Ring is attack 20");
  require(static_cast<int>(BossAttack::TripleVolley)==21,"Triple Volley is attack 21");
  require(static_cast<int>(BossAttack::ScorchedEarth)==22,"Scorched Earth is attack 22");
  require(static_cast<int>(BossAttack::EchoCluck)==23,"Echo Cluck is attack 23");
  require(static_cast<int>(BossAttack::PhoenixDive)==24,"Phoenix Dive is attack 24");
  require(static_cast<int>(BossAttack::AshVolley)==25,"Ash Volley is attack 25");
  require(static_cast<int>(BossAttack::TriplePeck)==26,"Triple Peck is attack 26");
  require(static_cast<int>(BossAttack::VenomFrenzy)==27,"Venom Frenzy is attack 27");
 }
 std::cout<<"regional-presentation: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}

// Pigs depth pass 4 (dual PR train batch 3, 2026-12-10): spawn,
// callouts, rewards, scaling, corrupt state for the three optional
// pigs. Gaps: a negative BossId passed the >=Count guards and read/
// wrote bosses[-1]; a corrupt victoryCount stayed negative (first-win
// XP and gate claim forever, unloadable record); Tonkotsu slickCount
// past 3 indexed the slick arrays out of bounds and a corrupt cage
// weak angle looped millions of normalization steps; Truffle
// trialReal past the plates indexed out of bounds and a NaN egg age
// slipped the flight-time gate; all three pigs' +50% egg windows
// overflowed on huge damage; attack selection read players[tgt]
// unchecked; corrupt attack/state executed as the third attack;
// INT_MIN timers overflowed on decrement; NaN bodies drew NaN zones;
// corrupt emulsion/judgment names fabricated Mixing/Rejection;
// encounterScaling fabricated a 600 HP bar for a corrupt id and
// scalingHealthFor overflowed on a corrupt table.
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
using namespace ramen;
static bool has(const std::string& s,const std::string& sub){return s.find(sub)!=std::string::npos;}
int main(){
 const BossId pigs[3]={BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant};
 const int base[3]={550,600,650};
 std::array<CombatantView,12> players{}; players[0].active=true; players[0].x=0; players[0].z=2;
 const float nan=std::numeric_limits<float>::quiet_NaN();
 // Denominator re-pin: scaling, XP, callouts, optional clause.
 for(int p=0;p<3;p++){
  require(scalingHealthFor(encounterScaling(pigs[p]),1)==base[p],"pig solo HP base");
  require(scalingHealthFor(encounterScaling(pigs[p]),12)==base[p]+3850,"pig 12P HP");
  require(bossVictoryXp(pigs[p])==600,"pig XP 600");
  require(bossIsOptionalPig(pigs[p]),"pig optional");
  for(int o=0;o<3;o++) require(has(telegraphCallout(pigs[p],o),"[!] "),"pig callout named");
 }
 // Negative / corrupt boss id fails closed everywhere.
 {
  Session s;
  require(!s.startRegionalFight(static_cast<BossId>(-1),1u),"negative boss fight does not start");
  require(!s.regional.has_value(),"negative start leaves no fight");
  require(!s.startOpenWorldRematch(static_cast<BossId>(-1),1u),"negative rematch does not start");
  require(s.victoryBannerText(static_cast<BossId>(-1),false,false).empty(),"negative banner empty");
  int before=0; for(const auto& r:s.bossProgress.bosses) before+=r.victoryCount;
  s.recordRegionalVictory(static_cast<BossId>(-1),1u);
  int after=0; for(const auto& r:s.bossProgress.bosses) after+=r.victoryCount;
  require(after==before,"negative victory record mutates nothing");
  require(validBossProgress(s.bossProgress),"progress stays valid after corrupt calls");
 }
 // Corrupt counters repair into the valid record range.
 for(int p=0;p<3;p++){
  Session s; auto& r=s.bossProgress.bosses[static_cast<std::size_t>(pigs[p])];
  r.victoryCount=-5; r.defeatCount=-2; r.bestPhase=99; r.defeated=true; r.encountered=true;
  s.recordRegionalVictory(pigs[p],1u);
  require(r.victoryCount==1,"corrupt victoryCount repairs then counts");
  require(r.defeatCount==0,"corrupt defeatCount repairs");
  require(r.bestPhase>=1 && r.bestPhase<=5,"corrupt bestPhase clamps");
  require(validBossProgress(s.bossProgress),"record valid after repair");
 }
 // Scaling corrupt inputs fabricate nothing and never overflow.
 require(encounterScaling(static_cast<BossId>(99)).baseHealth==0,"corrupt scaling id no bar");
 require(encounterScaling(static_cast<BossId>(-1)).baseHealth==0,"negative scaling id no bar");
 require(scalingHealthFor({std::numeric_limits<int>::max(),350,false},12)==std::numeric_limits<int>::max(),"scaling saturates");
 require(scalingHealthFor({-500,-350,false},12)==0,"scaling floors at zero");
 // Egg windows saturate; corrupt damage never heals.
 {
  ChashuEmperor c; c.heat=3;
  require(c.eggDamageTaken(30,false)==45,"chashu window +50%");
  require(c.eggDamageTaken(std::numeric_limits<int>::max(),false)==std::numeric_limits<int>::max(),"chashu window saturates");
  require(c.eggDamageTaken(-10,false)==0,"chashu corrupt damage zero");
  TonkotsuTitan t; t.emulsion=EmulsionState::Separating;
  require(t.eggDamageTaken(std::numeric_limits<int>::max(),false)==std::numeric_limits<int>::max(),"tonkotsu window saturates");
  require(t.eggDamageTaken(-10,false)==0,"tonkotsu corrupt damage zero");
  TruffleTyrant tr; tr.state=BossState::Execute; tr.attack=TruffleAttack::CriticsRejection; tr.judgment=CriticsJudgment::Approval;
  require(tr.eggDamageTaken(std::numeric_limits<int>::max(),false)==std::numeric_limits<int>::max(),"truffle window saturates");
  require(tr.eggDamageTaken(-10,false)==0,"truffle corrupt damage zero");
 }
 // Tonkotsu slick count and cage angle corrupt inputs.
 {
  TonkotsuTitan t; t.state=BossState::Execute; t.attack=TonkotsuAttack::EmulsionFailure;
  t.impact=true; t.slickActive=true; t.slickCount=99; t.slickX[0]=0; t.slickZ[0]=0;
  require(t.danger(0,0),"slick danger within clamped count");
  require(t.visibleZones().count<=3,"slick zones clamped to array");
  t.slickCount=-5; require(!t.danger(0,0),"negative slick count no danger");
  TonkotsuTitan c; c.state=BossState::Execute; c.attack=TonkotsuAttack::CollagenCage;
  c.impact=true; c.cageActive=true; c.cageWeakAngle=std::numeric_limits<int>::max();
  (void)c.danger(1,0); // must return promptly, normalized in O(1)
  require(std::string(TonkotsuTitan::emulsionName(static_cast<EmulsionState>(99))).empty(),"corrupt emulsion names nothing");
  require(std::string(TonkotsuTitan::emulsionName(EmulsionState::Unstable))=="Unstable","valid emulsion named");
 }
 // Truffle trial corrupt inputs.
 {
  TruffleTyrant tr; tr.trial=TrialState::Presented; tr.trialReal=99;
  require(!tr.tryPlateHit(0,0,1.f),"corrupt trialReal judges nothing");
  tr.trialReal=-1; require(!tr.tryPlateHit(0,0,1.f),"negative trialReal judges nothing");
  TruffleTyrant tr2; tr2.trial=TrialState::Presented; tr2.trialReal=1;
  require(!tr2.tryPlateHit(0,0,nan),"NaN egg age judges nothing");
  require(tr2.trial==TrialState::Presented,"NaN age leaves trial presented");
  require(tr2.tryPlateHit(0,0,1.f) && tr2.trialCorrect,"valid plate still judges");
  require(std::string(TruffleTyrant::judgmentName(static_cast<CriticsJudgment>(99))).empty(),"corrupt judgment names nothing");
  TruffleTyrant g; g.state=BossState::Execute; g.attack=TruffleAttack::CriticsRejection;
  g.judgment=static_cast<CriticsJudgment>(99); require(!g.grabs(),"corrupt judgment does not shove");
 }
 // Selection corrupt target reads no player.
 {
  ChashuEmperor c; require(chashuSelectAttack(c,players,99,ChashuAttack::FatRender)==ChashuAttack::BraisedImpact,"chashu corrupt target default");
  TonkotsuTitan t; require(tonkotsuSelectAttack(t,players,-1,TonkotsuAttack::BrothTension)==TonkotsuAttack::CollagenCage,"tonkotsu corrupt target default");
  TruffleTyrant tr; require(truffleSelectAttack(tr,players,12,TruffleAttack::PerfectPlate)==TruffleAttack::AromaticOverload,"truffle corrupt target default");
 }
 // Corrupt attack/state/timer/body fail closed in step.
 {
  ChashuEmperor c; c.state=BossState::Execute; c.attack=static_cast<ChashuAttack>(99); c.timer=90;
  c.step(players); require(!c.impact,"corrupt chashu attack does not execute");
  TonkotsuTitan t; t.state=BossState::Execute; t.attack=static_cast<TonkotsuAttack>(99); t.timer=90;
  t.step(players); require(!t.impact,"corrupt tonkotsu attack does not execute");
  TruffleTyrant tr; tr.state=BossState::Execute; tr.attack=static_cast<TruffleAttack>(99); tr.timer=90;
  tr.step(players); require(!tr.impact,"corrupt truffle attack does not execute");
  ChashuEmperor c2; c2.timer=std::numeric_limits<int>::min(); c2.step(players);
  require(c2.timer>=0,"INT_MIN timer saturates");
  TonkotsuTitan t2; t2.emulsion=EmulsionState::Separating; t2.separatingTicks=std::numeric_limits<int>::min();
  t2.step(players); require(t2.separatingTicks>=0,"INT_MIN separating saturates");
  ChashuEmperor c3; c3.x=nan; c3.z=nan; c3.step(players);
  require(std::isfinite(c3.x) && std::isfinite(c3.z),"NaN body repairs");
  ChashuEmperor c4; c4.state=BossState::Execute; c4.attack=ChashuAttack::FatRender; c4.impact=true; c4.x=nan;
  require(!c4.danger(0,0) && c4.visibleZones().count==0,"NaN body no danger/zones");
 }
 std::cout<<"pigs_depth4 "<<checks<<" checks pass\n";
}

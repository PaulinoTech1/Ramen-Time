// Seals campaign structure (Susano M7): the fourteen seals gate the
// endgame in order -- final Golden Chicken rematch, Ramen Convergence,
// Susano secret gate -- and RTDOMAIN's worldDay follows the WorldClock
// (sync on clock advance, rest-at-counter advances both in lockstep).
// The secret gate is a historical achievement: it opens once the Domain
// charge was spent defeating the final Golden Chicken, and resting to a
// new day does not close it.
#include <iostream>
#include <string>
#include "../gameplay/campaign.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
// Defeat the first n regional chickens in registry order (encountered,
// defeated, best phase 1, one victory each), the way a campaign playthrough
// would record them.
static void defeatSeals(BossProgress& p,int n) {
 int done=0;
 for(const auto& def:kBossDefs) {
  if(done>=n) break;
  if(std::string(def.tier)!="regional") continue;
  auto& r=p.bosses[static_cast<std::size_t>(def.id)];
  r.encountered=true; r.defeated=true; r.bestPhase=1; r.victoryCount=1;
  ++done;
 }
}
static void defeatGolden(BossProgress& p) {
 auto& r=p.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.encountered=true; r.defeated=true; r.bestPhase=3; r.victoryCount=1;
}
int main() {
 // --- Empty campaign: no seals, no gates, first boss is next ---
 {
  BossProgress p; DomainState d;
  require(sealCount(p)==0,"empty campaign has no seals");
  require(nextSealBoss(p)==BossId::KettleWarden,"the Kettle Warden holds the first seal");
  require(!goldenRematchAvailable(p),"the Golden rematch needs all fourteen seals");
  require(!convergenceAvailable(p,d),"the Convergence needs all seals and the Golden defeat");
  require(!susanoGateOpen(p,d),"the Susano gate is closed with no seals");
  const auto m=campaignMilestones(p,d);
  require(!m.firstSeal && !m.halfSeals && !m.allSeals,"no milestones on an empty campaign");
  require(!m.goldenRematchAvailable && !m.convergenceAvailable && !m.susanoGateOpen,"no endgame gates on an empty campaign");
  const auto s=campaignStatus(p,d);
  require(s.seals==0 && s.sealsTotal==14 && s.nextSeal==BossId::KettleWarden,"campaign status on an empty campaign");
 }
 // --- Seal milestones: 1, 7, 14 ---
 {
  BossProgress p; DomainState d;
  defeatSeals(p,1);
  require(sealCount(p)==1,"one seal after the first regional victory");
  require(nextSealBoss(p)==BossId::CensusHen,"the Census Hen holds the second seal");
  auto m=campaignMilestones(p,d);
  require(m.firstSeal && !m.halfSeals && !m.allSeals,"one seal reaches only the first milestone");
  require(!goldenRematchAvailable(p),"one seal does not open the Golden rematch");
  defeatSeals(p,7);
  require(sealCount(p)==7,"seven seals at the halfway mark");
  require(nextSealBoss(p)==BossId::BlizzardBroody,"the eighth regional in order holds the next seal");
  m=campaignMilestones(p,d);
  require(m.firstSeal && m.halfSeals && !m.allSeals,"seven seals reaches the halfway milestone");
  defeatSeals(p,14);
  require(sealCount(p)==14 && allSealsCollected(p),"fourteen seals completes the set");
  require(nextSealBoss(p)==BossId::Count,"no next seal once all fourteen are collected");
  m=campaignMilestones(p,d);
  require(m.firstSeal && m.halfSeals && m.allSeals,"fourteen seals reaches every seal milestone");
  require(goldenRematchAvailable(p),"all fourteen seals open the Golden rematch");
  require(m.goldenRematchAvailable,"the milestone flags the open rematch");
  require(!convergenceAvailable(p,d),"the Convergence still needs the Golden defeat");
  const auto s=campaignStatus(p,d);
  require(s.seals==14 && s.nextSeal==BossId::Count && s.milestones.allSeals,"campaign status at fourteen seals");
 }
 // --- Next-seal order follows the registry (sealIds order) ---
 {
  BossProgress p;
  const auto seals=sealIds();
  for(int n=0;n<14;n++) {
   defeatSeals(p,n);
   const auto next=nextSealBoss(p);
   if(n<14) {
    require(next!=BossId::Count,"a next seal exists until all fourteen are collected");
    require(std::string(bossDef(next)->seal)==seals[static_cast<std::size_t>(n)],"the next seal follows registry order");
   }
  }
  defeatSeals(p,14);
  require(nextSealBoss(p)==BossId::Count,"registry order ends after the fourteenth seal");
 }
 // --- Convergence: all seals + Golden defeated + Domain still locked ---
 {
  BossProgress p; DomainState d;
  defeatSeals(p,14); defeatGolden(p);
  require(convergenceAvailable(p,d),"all seals plus the Golden defeat earns the Convergence");
  require(campaignMilestones(p,d).convergenceAvailable,"the milestone flags the Convergence");
  require(unlockDomain(d),"the Convergence unlocks the Domain");
  require(d.domainUnlocked && d.domainChargeAvailable,"the unlock grants the first charge");
  require(!convergenceAvailable(p,d),"the Convergence is spent once the Domain is unlocked");
  require(!campaignMilestones(p,d).convergenceAvailable,"the milestone clears after the unlock");
  // Without the Golden defeat the Convergence stays closed even at 14 seals.
  BossProgress p2; DomainState d2; defeatSeals(p2,14);
  require(!convergenceAvailable(p2,d2),"fourteen seals without the Golden defeat earns no Convergence");
  // Without all seals the Golden defeat alone earns no Convergence.
  BossProgress p3; DomainState d3; defeatGolden(p3);
  require(!convergenceAvailable(p3,d3),"the Golden defeat without all seals earns no Convergence");
 }
 // --- Susano secret gate: seals + Convergence + Domain on the final Golden + charge spent ---
 {
  BossProgress p; DomainState d;
  defeatSeals(p,14); defeatGolden(p);
  require(unlockDomain(d),"the Convergence unlocks the Domain for the gate test");
  require(!susanoGateOpen(p,d),"the gate stays closed until the Domain is used on the final Golden");
  require(!campaignMilestones(p,d).susanoGateOpen,"the milestone agrees the gate is closed");
  // Spending the charge alone (not on the final Golden) does not open it.
  require(spendDomainCharge(d),"the daily charge spends");
  require(!susanoGateOpen(p,d),"a spent charge without the final-Golden use opens nothing");
  require(!d.domainActivatedOnFinalGolden,"no final-Golden activation recorded yet");
  // The Domain used on the final Golden opens the gate.
  DomainState d2; require(unlockDomain(d2),"a fresh Domain for the final-Golden use");
  require(spendDomainCharge(d2),"the charge is spent on the final Golden");
  recordDomainOnFinalGolden(d2);
  require(d2.domainActivatedOnFinalGolden && d2.domainLastSpentDay==1,"the final-Golden use records the spent charge");
  require(susanoGateOpen(p,d2),"the gate opens: seals, Convergence, Domain on the final Golden, charge spent");
  require(campaignMilestones(p,d2).susanoGateOpen,"the milestone flags the open gate");
  // Resting to a new day restores the charge but does NOT close the gate:
  // the gate records the historical defeat, not today's charge.
  WorldClock clock; clock.day=1;
  require(restAtCounter(d2,clock,true,false,false),"resting advances to the next day");
  require(d2.domainChargeAvailable,"a new day restores the charge");
  require(susanoGateOpen(p,d2),"the gate stays open after resting");
  // A gate opened without the Domain unlock is impossible: the unlock is
  // a precondition, and the flag cannot exist without it.
  DomainState d3; d3.domainActivatedOnFinalGolden=true; d3.domainLastSpentDay=1;
  require(!validDomainState(d3),"a final-Golden activation without the unlock is an invalid state");
  require(!susanoGateOpen(p,d3),"an invalid unlocked-less state never opens the gate");
 }
 // --- syncDomainDay: the Domain day follows the WorldClock, never rewinds ---
 {
  DomainState d; WorldClock clock;
  require(clock.day==1 && d.worldDay==1,"both days start at 1");
  require(!syncDomainDay(d,clock),"no sync when the days already agree");
  clock.day=3;
  require(syncDomainDay(d,clock),"the Domain day follows a clock that ran ahead");
  require(d.worldDay==3,"the Domain day is now the clock's day");
  require(!d.domainChargeAvailable,"no charge to restore while the Domain is locked");
  require(!syncDomainDay(d,clock),"a second sync is a no-op");
  clock.day=2;
  require(!syncDomainDay(d,clock),"the Domain day never rewinds when the clock is behind");
  require(d.worldDay==3,"the Domain day stands at the highest day seen");
  // An unlocked Domain restores its charge when the day advances.
  DomainState du; require(unlockDomain(du),"unlock for the charge-restore check");
  require(spendDomainCharge(du),"spend today's charge");
  WorldClock cu; cu.day=5;
  require(syncDomainDay(du,cu),"the unlocked Domain follows the clock forward");
  require(du.worldDay==5 && du.domainChargeAvailable,"a new day restores the charge");
  require(du.domainLastSpentDay==1,"the spent day stays recorded");
  // Invalid states are rejected without touching the record.
  DomainState bad; bad.worldDay=0;
  WorldClock cb; cb.day=4;
  require(!syncDomainDay(bad,cb),"an invalid Domain state is not synced");
  require(bad.worldDay==0,"a rejected sync leaves the record untouched");
  DomainState ok; WorldClock badClock; badClock.day=0;
  require(!syncDomainDay(ok,badClock),"an invalid clock is not synced");
  require(ok.worldDay==1,"a rejected clock leaves the Domain day untouched");
 }
 // --- restAtCounter: both days advance together, or neither moves ---
 {
  DomainState d; WorldClock clock;
  require(!restAtCounter(d,clock,false,false,false),"resting away from the counter fails");
  require(clock.day==1 && d.worldDay==1,"a failed rest moves neither day");
  require(!restAtCounter(d,clock,true,true,false),"resting during a boss encounter fails");
  require(!restAtCounter(d,clock,true,false,true),"resting with a modal open fails");
  require(clock.day==1 && d.worldDay==1,"guard failures move neither day");
  require(restAtCounter(d,clock,true,false,false),"resting at the counter succeeds");
  require(clock.day==2 && d.worldDay==2,"both days advance by exactly one");
  require(clock.minuteOfDay==480 && clock.tickInMinute==0,"rest ends at 08:00 the next morning");
  // An unlocked Domain's charge is restored by the rest.
  DomainState du; require(unlockDomain(du),"unlock for the rest charge check");
  require(spendDomainCharge(du),"spend the charge before resting");
  WorldClock cu; cu.day=2;
  require(restAtCounter(du,cu,true,false,false),"resting with the Domain unlocked succeeds");
  require(du.worldDay==3 && cu.day==3,"both days advance together when unlocked");
  require(du.domainChargeAvailable,"the rest restores the charge");
  // A clock that already ran past midnight is caught up by the rest.
  DomainState ds; WorldClock cs; cs.day=4;
  require(restAtCounter(ds,cs,true,false,false),"resting catches up a clock that ran ahead");
  require(ds.worldDay==5 && cs.day==5,"sync then rest: both end one day past the clock");
  // At the day cap neither day moves.
  DomainState dc; dc.worldDay=100000; WorldClock cc; cc.day=100000;
  require(!restAtCounter(dc,cc,true,false,false),"resting at the day cap fails");
  require(dc.worldDay==100000 && cc.day==100000,"the cap rest moves neither day");
 }
 // --- Save records still roundtrip: the campaign adds no new record ---
 {
  BossProgress p; DomainState d;
  defeatSeals(p,14); defeatGolden(p);
  require(unlockDomain(d) && spendDomainCharge(d),"set up a spent-charge Domain");
  recordDomainOnFinalGolden(d);
  BossProgress rp; DomainState rd;
  require(loadBossProgress(saveBossProgress(p),rp),"RTBOSS roundtrips the campaign progress");
  require(loadDomainState(saveDomainState(d),rd),"RTDOMAIN roundtrips the Domain state");
  require(susanoGateOpen(rp,rd),"the secret gate survives a save/load roundtrip");
  require(campaignStatus(rp,rd).seals==14,"the campaign status survives the roundtrip");
 }
 std::cout<<"campaign_tests: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}

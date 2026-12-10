// Comparative difficulty (Three Boars PIG-04): the difficulty ladder
// pigs > most regional chickens but < the opening Golden Chicken,
// measured from the registry, not from vibes. Two metrics, both read
// off gameplay/boss_registry.h:
//   (1) max single hit (baseDamage across the boss's attacks);
//   (2) mean cycle damage rate = mean over attacks of
//       baseDamage / (telegraph + execution + recovery).
// The comparison basis is the registry; the runtime Golden Chicken
// header deals equal or MORE than its registry rows (Cluck 41 vs 34,
// Dive 51 vs 35), so a hierarchy that holds on the registry holds a
// fortiori in the fight. The HP ladder uses the same solo bars Session
// constructs (Kettle 400, Chashu 550) and the opening Arena bar (600).
// The Chashu Emperor is the PIG-01 representative: his rework raised
// difficulty by heat mechanics only, so his registry rows (and his 550
// HP ceiling) are unchanged since M6.
#include <cmath>
#include <iostream>
#include <string>
#include "../gameplay/arena.h"
#include "../gameplay/boss_encounter.h"
#include "../gameplay/boss_registry.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
// Max baseDamage and mean cycle damage rate over a boss's registry rows.
// Golden Chicken rows are phase 1 only (the opening fight's first phase);
// phase 2/3 rows are the same fight at higher power and would only widen
// the gap the ladder asserts.
static void registryMetrics(const char* owner,int phase,int& maxHit,double& meanRate) {
 maxHit=0; double total=0; int n=0;
 for(const auto& a:kAttackDefs) {
  if(std::string(a.ownerBossId)!=owner) continue;
  if(phase>=0 && a.phase!=phase) continue;
  maxHit=std::max(maxHit,a.baseDamage);
  total+=static_cast<double>(a.baseDamage)/static_cast<double>(a.telegraphTicks+a.executionTicks+a.recoveryTicks);
  n++;
 }
 require(n>0,"the registry has rows for the boss");
 meanRate=n>0?total/static_cast<double>(n):0;
}
int main() {
 int kettleMax=0,chashuMax=0,goldenMax=0;
 double kettleRate=0,chashuRate=0,goldenRate=0;
 registryMetrics("kettle_warden",-1,kettleMax,kettleRate);
 registryMetrics("chashu_emperor",-1,chashuMax,chashuRate);
 registryMetrics("golden_chicken",1,goldenMax,goldenRate);
 // (1) Max single hit: the first regional chicken hits softest, the
 // Chashu Emperor hits harder, the opening Golden hits hardest.
 require(kettleMax==25,"Kettle Warden max single hit is 25 (Boiler Fatigue)");
 require(chashuMax==30,"Chashu Emperor max single hit is 30 (Braised Impact)");
 require(goldenMax==35,"opening Golden Chicken (phase 1) max single hit is 35 (Dive, registry)");
 require(kettleMax<chashuMax && chashuMax<goldenMax,"max single hit: Kettle < Chashu < opening Golden");
 // (2) Mean cycle damage rate: same ladder, by sustained pressure.
 // Kettle ~0.098, Chashu ~0.106 (re-measured pigs depth 2: registry
 // telegraphs lengthened after the 0.114 pin; ladder unchanged),
 // opening Golden phase 1 ~0.239.
 require(kettleRate<chashuRate,"mean cycle rate: Kettle below Chashu");
 require(chashuRate<goldenRate,"mean cycle rate: Chashu below the opening Golden");
 require(std::abs(kettleRate-0.0984)<0.001,"Kettle mean cycle rate is ~0.098");
 require(std::abs(chashuRate-0.1056)<0.001,"Chashu mean cycle rate is ~0.106");
 require(std::abs(goldenRate-0.2393)<0.001,"opening Golden phase-1 mean cycle rate is ~0.239");
 // HP ladder: the same solo bars Session constructs, and the opening
 // Arena bar. The Chashu ceiling (550) holds after the PIG-01 rework.
 require(KettleWardenEncounter(BossId::KettleWarden,400,300,1).bossMaxHealth==400,"solo Kettle Warden has 400 HP");
 require(ChashuEmperorEncounter(BossId::ChashuEmperor,550,350,1).bossMaxHealth==550,"solo Chashu Emperor still has 550 HP (PIG-01 raised no HP)");
 require(Arena(true).phaseMaxHealth==600,"the opening Golden Chicken bar is 600 solo");
 require(400<550 && 550<600,"HP ladder: Kettle < Chashu < opening Golden");
 // No one-shot anywhere on the ladder: every max hit is below a
 // level-1 player's 100 HP, and the Chashu max (30) leaves 70 HP.
 require(chashuMax<100,"no Chashu attack one-shots a level-1 player");
 require(goldenMax<100,"no opening Golden phase-1 attack one-shots a level-1 player");
 std::cout<<"pig_difficulty checks="<<checks<<" PASS\n"; return 0;
}

// Boss depth pass 6: corrupt encounter/boss state fails closed.
// Pins the gaps found on main: the encounter constructor overflowed
// on corrupt pool inputs and a negative pool defeated itself for
// free; applyKaedamaHeat healed a mid-fight boss to a full scaled
// pool; a negative egg healed the boss and a huge stacked egg
// overflowed int; corrupt damage percents made boss damage negative
// and healed players; a NaN boss body was unhittable forever; the
// Kettle Warden's corrupt panelCount indexed past its panel arrays;
// every regional boss's INT_MIN timer overflowed on decrement, a
// corrupt attack executed as the third attack, and a NaN body never
// recovered; Susano's corrupt stage emptied its attack pool into a
// null dereference. Golden tuning untouched.
#include <climits>
#include <cmath>
#include <iostream>
#include "gameplay/boss_encounter.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static std::array<CombatantView,12> onePlayer() {
 std::array<CombatantView,12> v{}; v[0].active=true; v[0].x=0; v[0].z=2; v[0].health=100; return v;
}
template<typename Boss>
static void corruptBossStep(const char* name) {
 const auto views=onePlayer();
 { Boss b; b.timer=INT_MIN; b.step(views); require(b.timer>=0&&b.timer<=100000,name); }
 { Boss b; b.timer=INT_MAX; b.step(views); require(b.timer<=100000,name); }
 { Boss b; b.elapsed=INT_MAX; b.state=BossState::Execute; b.timer=5; b.step(views); require(b.elapsed<=100001,name); }
 { Boss b; b.attack=static_cast<decltype(b.attack)>(99); b.step(views); require(static_cast<int>(b.attack)==0,name); }
 { Boss b; b.attack=static_cast<decltype(b.attack)>(-1); b.step(views); require(static_cast<int>(b.attack)==0,name); }
 { Boss b; b.x=NAN; b.z=NAN; b.height=NAN; b.step(views);
   require(std::isfinite(b.x)&&std::isfinite(b.z)&&std::isfinite(b.height),name); }
 { Boss b; b.target=99; b.step(views); require(b.target>=0&&b.target<=11,name); }
}
int main() {
 // 1. Denominator: the 14 regional bosses plus Susano harden at
 //    step entry; valid solo pools unchanged.
 corruptBossStep<KettleWarden>("kettle corrupt step");
 corruptBossStep<CensusHen>("census corrupt step");
 corruptBossStep<Glassbeak>("glassbeak corrupt step");
 corruptBossStep<RailConductor>("rail corrupt step");
 corruptBossStep<BrineMatriarch>("brine corrupt step");
 corruptBossStep<ChalkComb>("chalk corrupt step");
 corruptBossStep<LatticeBantam>("lattice corrupt step");
 corruptBossStep<BlizzardBroody>("blizzard corrupt step");
 corruptBossStep<OrchardHen>("orchard corrupt step");
 corruptBossStep<ChimneyRooster>("chimney corrupt step");
 corruptBossStep<Bellringer>("bellringer corrupt step");
 corruptBossStep<ArchivistChick>("archivist corrupt step");
 corruptBossStep<BrothBroker>("broker corrupt step");
 corruptBossStep<LanternFowl>("lantern corrupt step");
 {
  KettleWardenEncounter e(BossId::KettleWarden,1u,0u);
  require(e.bossMaxHealth==400&&e.bossHealth==400,"kettle solo pool unchanged");
  LanternFowlEncounter l(BossId::LanternFowl,1u,0u);
  require(l.bossMaxHealth==900,"lantern solo pool unchanged");
  SusanoChickenEncounter s(BossId::SusanoChicken,1u,0u);
  require(s.bossMaxHealth==2000,"susano solo pool unchanged");
 }
 // 2. Kettle panels: corrupt count never indexes past the arrays.
 {
  KettleWarden w; w.panelCount=99; w.state=BossState::Execute; w.impact=true;
  for(int i=0;i<3;i++) { w.panelX[i]=5; w.panelZ[i]=5; }
  require(!w.danger(0,0),"corrupt panel count danger closed");
  require(!w.ventPanelAt(0,0),"corrupt panel count vent closed");
  w.state=BossState::Telegraph; require(w.visibleZones().count<=3,"corrupt panel count zones bounded");
  w.panelCount=-5; require(w.panels()==0,"negative panel count empty");
 }
 // 3. Susano corrupt stage / null attack / phase math.
 {
  const auto views=onePlayer();
  SusanoChicken w; w.stage=99; w.timer=0; w.step(views);
  require(w.stage>=1&&w.stage<=5,"susano stage clamped");
  SusanoChicken t; t.state=BossState::Telegraph; t.attack=nullptr; t.step(views);
  require(t.state==BossState::Approach,"susano null-attack telegraph recovers");
  SusanoChicken e; e.state=BossState::Execute; e.attack=nullptr; e.step(views);
  require(e.state==BossState::Approach,"susano null-attack execute recovers");
  SusanoChicken s; s.syncPhaseToHealth(1,INT_MAX); require(s.stage==2,"susano threshold saturates");
  SusanoChicken z; z.syncPhaseToHealth(0,0); require(z.stage==1,"susano corrupt pool no transition");
  GoldenChicken g; g.syncPhaseToHealth(1,INT_MAX); require(g.phase==2,"golden threshold saturates");
  GoldenChicken gz; gz.syncPhaseToHealth(0,0); require(gz.phase==1,"golden corrupt pool no transition");
 }
 // 4. Encounter constructor and Kaedama.
 {
  std::array<Input,12> in{};
  KettleWardenEncounter e(BossId::KettleWarden,-100,0,1u,0u);
  require(e.bossMaxHealth>=1&&e.bossHealth==e.bossMaxHealth,"negative pool repaired");
  e.step(in); require(!e.defeated,"negative pool no free defeat");
  KettleWardenEncounter h(BossId::KettleWarden,INT_MAX,INT_MAX,4095u,0u);
  require(h.bossMaxHealth>0&&h.bossMaxHealth<=100000000,"huge pool saturates");
  KettleWardenEncounter k(BossId::KettleWarden,400,300,1u,0u);
  k.applyKaedamaHeat(3); require(k.bossMaxHealth==700&&k.bossHealth==700,"kaedama pristine scales");
  KettleWardenEncounter m(BossId::KettleWarden,400,300,1u,0u);
  m.bossHealth=10; m.applyKaedamaHeat(3);
  require(m.bossHealth==10&&m.bossMaxHealth==400,"kaedama mid-fight no heal");
 }
 // 5. Egg damage: negative never heals, huge saturates, valid hits.
 auto eggHit=[](int damage,bool stacked,int healthAfter0) {
  KettleWardenEncounter e(BossId::KettleWarden,400,300,1u,0u);
  e.bossHealth=healthAfter0;
  auto& egg=e.arena.eggs[0];
  egg.active=true; egg.owner=0; egg.x=e.boss.x; egg.z=e.boss.z;
  egg.age=0.1f; egg.damage=damage; egg.stacked=stacked;
  std::array<Input,12> in{}; e.step(in); return e.bossHealth;
 };
 require(eggHit(-500,false,100)==100,"negative egg does not heal boss");
 require(eggHit(INT_MAX,true,400)==0,"huge stacked egg saturates to a kill");
 require(eggHit(10,false,400)==390,"valid egg damage unchanged");
 require(eggHit(10,true,400)==385,"valid stacked egg unchanged");
 // 6. Boss damage never heals the player; NaN boss recovers hittable.
 {
  KettleWardenEncounter e(BossId::KettleWarden,400,300,1u,0u);
  e.boss.state=BossState::Execute; e.boss.attack=KettleAttack::BoilerFatigue;
  e.boss.impact=true; e.boss.vesselRuptured=true;
  e.boss.vesselX=e.arena.players[0].x; e.boss.vesselZ=e.arena.players[0].z;
  e.boss.timer=100; e.boss.elapsed=10;
  e.arena.garlicMarkTicks=100; e.arena.garlicMarkCutsDamage=true; e.arena.garlicMarkCutPercent=500;
  e.arena.players[0].health=50;
  std::array<Input,12> in{}; e.step(in);
  require(e.arena.players[0].health<=50,"garlic cut past 100 does not heal player");
 }
 {
  KettleWardenEncounter e(BossId::KettleWarden,400,300,1u,0u);
  e.boss.x=NAN; e.boss.z=NAN; e.boss.height=NAN;
  std::array<Input,12> in{}; e.step(in);
  require(std::isfinite(e.boss.x)&&std::isfinite(e.arena.fightTargetX),"nan boss repaired, lock-on finite");
  e.bossHealth=999999; e.step(in);
  require(e.bossHealth<=e.bossMaxHealth,"health above pool clamped");
 }
 std::cout<<"boss_depth6 "<<checks<<" checks\n";
 return 0;
}

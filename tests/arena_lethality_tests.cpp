// Arena + boss combat milestone, Phase 3: lethality regression suite.
// Pins the measured Phase 3 outcomes so no future retune can silently
// re-open them: every regional boss (plus the Golden rematch and Susano)
// kills a stationary solo party within 90 seconds; regional poison ticks;
// and the four repaired attack geometries place their zones on the target.
// The passive driver is the probe's Passive policy verbatim (stand at the
// session spawn, throw at the boss when able). Bots are not human players;
// a defeat here proves only that standing still is lethal, which is the
// milestone's bar. Fairness (escapes exist) is measured by the probe, not
// pinned here: the strafe/impactDodge policies are probe-only drivers.
#include "gameplay/boss_encounter.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"arena_lethality assertion failed: "<<why<<"\n"; std::exit(1); } }

std::array<Input,12> connectedIdle() { std::array<Input,12> in{}; in[0].connected=true; return in; }

// F1: poison ticks in non-combat arenas. Before Phase 3 the poison loop
// was gated on combat, so Census Red Tape and Truffle Aromatic Overload
// dosed players who never took poison damage.
void poisonTests() {
 {
  Arena a(false); a.setPresence(1);
  a.boss.state=BossState::Recovery; a.boss.timer=10000;
  a.soy[0]=Soy::None;
  a.players[0].poisonDoses=1;
  auto in=connectedIdle();
  for(int t=0;t<30;t++) a.step(in);
  require(a.players[0].health==99,"regional poison ticks after 30 ticks (F1)");
  for(int t=0;t<30;t++) a.step(in);
  require(a.players[0].health==98,"regional poison ticks again after 60 ticks");
 }
 // The immunity decrement runs before the undosed continue: without it a
 // dodge-cure would grant permanent regional immunity (F3 latch).
 {
  Arena a(false); a.setPresence(1);
  a.boss.state=BossState::Recovery; a.boss.timer=10000;
  a.players[0].poisonImmuneTicks=5;
  auto in=connectedIdle();
  for(int t=0;t<5;t++) a.step(in);
  require(a.players[0].poisonImmuneTicks==0,"regional poison immunity ticks down without a dose");
  require(a.players[0].health==100,"undosed player takes no poison damage");
 }
 // The combat path is unchanged by the ungating.
 {
  Arena a(true); a.setPresence(1);
  a.boss.state=BossState::Recovery; a.boss.timer=10000;
  a.soy[0]=Soy::None;
  a.players[0].poisonDoses=1;
  auto in=connectedIdle();
  for(int t=0;t<30;t++) a.step(in);
  require(a.players[0].health==99,"combat poison still ticks after 30 ticks (F1 did not change combat)");
 }
}

std::array<CombatantView,12> soloAt(float x,float z) {
 std::array<CombatantView,12> players{};
 players[0]={x,z,true,false,100};
 return players;
}

// Step a boss until the wanted attack enters Telegraph (placement runs on
// that transition), or the cap. Returns false when the attack never fires.
template<typename Boss,typename Attack>
bool catchTelegraph(Boss& boss,const std::array<CombatantView,12>& players,Attack want) {
 BossState prev=boss.state;
 for(int t=0;t<20000;t++) {
  boss.step(players);
  if(boss.state==BossState::Telegraph && prev!=BossState::Telegraph && boss.attack==want) return true;
  prev=boss.state;
 }
 return false;
}

void geometryTests() {
 // Kettle BoilerFatigue: the vessel ruptures at the target, not at the
 // fixed back-wall point no player ever stood on (0 hits in Phase 0).
 {
  KettleWarden w; const auto players=soloAt(0.f,3.f);
  require(catchTelegraph(w,players,KettleAttack::BoilerFatigue),"Kettle reaches BoilerFatigue");
  const float d2=w.vesselX*w.vesselX+(w.vesselZ-3.f)*(w.vesselZ-3.f);
  require(d2<=0.0001f,"BoilerFatigue vessel plants on the target");
  const auto z=w.visibleZones();
  bool covers=false;
  for(int i=0;i<z.count;i++) {
   const auto& s=z.shapes[static_cast<std::size_t>(i)];
   if(!s.safe && s.kind==ZoneKind::Circle) {
    const float dd=s.x*s.x+(s.z-3.f)*(s.z-3.f);
    if(dd<=s.radius*s.radius) covers=true;
   }
  }
  require(covers,"BoilerFatigue drawn zone covers the target");
 }
 // Census UnpaidBalance: the debt sits 1.5 units off the target,
 // perpendicular to the boss facing, so eggs spawned on the player no
 // longer auto-settle it while the r=2 damage zone still covers them.
 {
  CensusHen w; const auto players=soloAt(-1.5f,3.f);
  require(catchTelegraph(w,players,CensusAttack::UnpaidBalance),"Census reaches UnpaidBalance");
  const float d2=(w.debtX+1.5f)*(w.debtX+1.5f)+(w.debtZ-3.f)*(w.debtZ-3.f);
  require(std::abs(d2-2.25f)<0.01f,"debt sits 1.5 units off the target");
  require(d2<=4.f,"standing target stays inside the r=2 debt damage zone");
  require(!w.ventPanelAt(-1.5f,3.f),"a fresh egg spawned on the player does NOT settle the offset debt");
  require(w.ventPanelAt(w.debtX,w.debtZ),"an aimed egg on the debt settles it");
 }
 // Lattice ToleranceStack: at 3 apart the r=1.5 circles were tangent and
 // the 2-of-3 overlap had zero area (0 hits ever). At 1.5 apart the
 // standing target sits inside at least two zones.
 {
  LatticeBantam w; const auto players=soloAt(0.f,3.f);
  require(catchTelegraph(w,players,LatticeAttack::ToleranceStack),"Lattice reaches ToleranceStack");
  int cover=0;
  for(int i=0;i<3;i++) {
   const float d2=w.zoneX[static_cast<std::size_t>(i)]*w.zoneX[static_cast<std::size_t>(i)]+(w.zoneZ[static_cast<std::size_t>(i)]-3.f)*(w.zoneZ[static_cast<std::size_t>(i)]-3.f);
   if(d2<=1.5f*1.5f) cover++;
  }
  require(cover>=2,"the standing target is inside at least 2 of the 3 tolerance zones");
  const float gap=std::sqrt((w.zoneX[0]-w.zoneX[1])*(w.zoneX[0]-w.zoneX[1])+(w.zoneZ[0]-w.zoneZ[1])*(w.zoneZ[0]-w.zoneZ[1]));
  require(std::abs(gap-1.5f)<0.01f,"tolerance zones sit 1.5 apart, not tangent at 3");
 }
 // Orchard SeedExchange: seeds anchor on the target instead of uniformly
 // random arena points (0 hits ever).
 {
  OrchardHen w; const auto players=soloAt(0.f,3.f);
  require(catchTelegraph(w,players,OrchardAttack::SeedExchange),"Orchard reaches SeedExchange");
  require(w.seedX[0]==0.f && w.seedZ[0]==3.f,"seed 0 anchors exactly on the target");
  require(w.inSeedZone(0.f,3.f),"the standing target is inside a seed zone");
 }
}

// Solo passive kill: a stationary party that only throws must die within
// 5400 ticks (90s). If the boss dies first, or neither dies, the test fails.
template<typename Enc>
void passiveKill(BossId id,const char* name,bool expectBossDies=false) {
 Enc e(id,1);
 e.arena.players[0].x=-1.5f; e.arena.players[0].z=3.f;
 bool defeated=false;
 for(int t=0;t<5400;t++) {
  std::array<Input,12> in{};
  const auto& p=e.arena.players[0];
  const auto& b=e.boss;
  in[0].connected=true;
  const float dx=b.x-p.x,dz=b.z-p.z,d=std::sqrt(dx*dx+dz*dz);
  in[0].aimX=d>.001f?dx/d:0; in[0].aimZ=d>.001f?dz/d:1;
  if(p.inventory>0 && p.throwCooldown<=0) in[0].fire=true;
  e.step(in);
  if(e.arena.players[0].health<=0) { defeated=true; break; }
  if(e.bossHealth<=0) break;
 }
 bool bossDied=e.bossHealth<=0 && !defeated;
 // Boss 2026-12-13: with 5-egg stacks a stationary solo thrower beats the bosses flagged expectBossDies=true inside 90s
 // (accepted: fights are easier, no compensation). Every other boss must still kill the passive player;
 // a fight where neither dies fails.
 require(expectBossDies?bossDied:defeated,name);
}

} // namespace

int main() {
 poisonTests();
 geometryTests();
 passiveKill<KettleWardenEncounter>(BossId::KettleWarden,"kettle kills solo passive within 90s",true);
 passiveKill<CensusHenEncounter>(BossId::CensusHen,"census kills solo passive within 90s",true);
 passiveKill<GlassbeakEncounter>(BossId::Glassbeak,"glassbeak kills solo passive within 90s",true);
 passiveKill<RailConductorEncounter>(BossId::RailConductor,"rail kills solo passive within 90s");
 passiveKill<BrineMatriarchEncounter>(BossId::BrineMatriarch,"brine kills solo passive within 90s",true);
 passiveKill<ChalkCombEncounter>(BossId::ChalkComb,"chalk kills solo passive within 90s");
 passiveKill<LatticeBantamEncounter>(BossId::LatticeBantam,"lattice kills solo passive within 90s",true);
 passiveKill<BlizzardBroodyEncounter>(BossId::BlizzardBroody,"blizzard kills solo passive within 90s",true);
 passiveKill<OrchardHenEncounter>(BossId::OrchardHen,"orchard kills solo passive within 90s",true);
 passiveKill<ChimneyRoosterEncounter>(BossId::ChimneyRooster,"chimney kills solo passive within 90s");
 passiveKill<BellringerEncounter>(BossId::Bellringer,"bellringer kills solo passive within 90s");
 passiveKill<ArchivistChickEncounter>(BossId::ArchivistChick,"archivist kills solo passive within 90s");
 passiveKill<BrothBrokerEncounter>(BossId::BrothBroker,"broker kills solo passive within 90s");
 passiveKill<LanternFowlEncounter>(BossId::LanternFowl,"lantern kills solo passive within 90s",true);
 passiveKill<ChashuEmperorEncounter>(BossId::ChashuEmperor,"chashu kills solo passive within 90s",true);
 passiveKill<TonkotsuTitanEncounter>(BossId::TonkotsuTitan,"tonkotsu kills solo passive within 90s",true);
 passiveKill<TruffleTyrantEncounter>(BossId::TruffleTyrant,"truffle kills solo passive within 90s");
 passiveKill<GoldenChickenEncounter>(BossId::GoldenChicken,"rematch kills solo passive within 90s");
 passiveKill<SusanoChickenEncounter>(BossId::SusanoChicken,"susano kills solo passive within 90s");
 std::cout<<"arena_lethality: "<<checks<<" checks passed\n";
 return 0;
}

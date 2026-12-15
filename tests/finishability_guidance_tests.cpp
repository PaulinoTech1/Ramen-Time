// Finishability batch (Boss 2026-12-09): the guidance surfaces must
// always name a real next step, in the ordering language PR #29 made
// canonical (step inside the shop, order the bowl, Confirm twice),
// from the first seal through the endgame chain to Campaign
// Complete. The arrival warning (formerly the dead pocket warning)
// fires when a living boss guards the far side of the gate the
// player is about to cross.
#include <cmath>
#include <iostream>
#include <random>
#include <memory>
#include <string>
#include "gameplay/boss_shops.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
static void grantSeals(Session& s,int n) {
 int granted=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  if(granted>=n) break;
  auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  rec.defeated=true; rec.discovered=true; rec.encountered=true;
  if(rec.victoryCount==0) rec.victoryCount=1;
  ++granted;
 }
}
int main() {
 // 1. Every seal step: in-area guidance names the shop and the bowl
 //    to order; remote guidance names a gate direction. The next
 //    step is never blank and never a defeated boss.
 for(int seals=0;seals<kSealCount;seals++) {
  HEAP_SESSION(s);
  const BossId next=static_cast<BossId>(seals); // registry order: regionals first
  const AreaId area=bossMapArea(next);
  exploreIn(s,area,1);
  grantSeals(s,seals);
  s.bossProgress.bosses[static_cast<std::size_t>(next)].discovered=true;
  const auto obj=s.objectiveState();
  require(obj.phase==Session::ObjectivePhase::NextSeal && obj.seal==next,"objective names the next undefeated seal holder");
  const std::string goal=s.explorationGoal();
  require(!goal.empty(),"in-area seal guidance is never blank");
  require(has(goal,bossShopSpec(next).shopName),"in-area seal guidance names the ramen shop to step inside");
  require(has(goal,bossShopSpec(next).signatureBowl),"in-area seal guidance names the bowl to order");
  require(has(goal,"walk to the counter"),"in-area seal guidance names the walk-to-counter order");
  require(has(goal,("Seals "+std::to_string(seals)+"/14").c_str()),"seal guidance carries the seal count");
  // Remote: from the Market (or Canal when the seal is in the Market's
  // neighbour set) the line must still route the player.
  HEAP_SESSION(r);
  exploreIn(r,AreaId::Market,1);
  grantSeals(r,seals);
  r.bossProgress.bosses[static_cast<std::size_t>(next)].discovered=true;
  const std::string remote=r.explorationGoal();
  require(!remote.empty(),"remote seal guidance is never blank");
  if(area!=AreaId::Market)
   require(has(remote,"gate")||has(remote,"Travel"),"remote seal guidance routes through a gate");
 }
 // 2. Endgame chain guidance, phase by phase.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantSeals(s,14);
  require(s.objectiveState().phase==Session::ObjectivePhase::GoldenRematch,"14 seals opens the Golden rematch objective");
  const std::string goal=s.explorationGoal();
  require(has(goal,"Kuru Kuru"),"rematch guidance names the Kuru Kuru counter");
  require(has(goal,"Four-Ajitama Bowl"),"rematch guidance names the bowl to order again");
  require(has(goal,"walk to the counter"),"rematch guidance names the walk-to-counter order");
  // Golden defeated, Domain still locked: Convergence.
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated=true;
  require(s.objectiveState().phase==Session::ObjectivePhase::Convergence,"Golden defeat opens the Convergence objective");
  require(has(s.explorationGoal(),"Convergence"),"Convergence guidance names the ritual");
  // Domain unlocked, gate not yet open: DomainCharge.
  require(unlockDomain(s.domain),"domain unlocks for the charge phase");
  require(s.objectiveState().phase==Session::ObjectivePhase::DomainCharge,"unlocked Domain opens the charge objective");
  const std::string charge=s.explorationGoal();
  require(has(charge,"Four-Ajitama Bowl"),"charge guidance names the bowl to order again");
  require(has(charge,"Confirm during the fight"),"charge guidance names the spend input");
  // Gate open: SusanoGate, then Complete + summary.
  s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
  require(s.objectiveState().phase==Session::ObjectivePhase::SusanoGate,"spent charge on the final Golden opens the Susano gate objective");
  require(has(s.explorationGoal(),"secret gate"),"Susano guidance names the secret gate");
  s.bossProgress.susanoDefeated=true; s.bossProgress.susanoDiscovered=true;
  require(s.objectiveState().phase==Session::ObjectivePhase::Complete,"Susano defeat completes the campaign objective");
  require(!s.explorationGoal().empty(),"Complete guidance is never blank");
  const std::string summary=s.campaignCompleteSummary(1);
  require(has(summary,"THE FIFTH BOWL - CAMPAIGN COMPLETE"),"Campaign Complete summary names THE FIFTH BOWL");
  require(has(summary,"Seals: 14/14"),"Campaign Complete summary carries the seal count");
 }
 // 3. Arrival warning: a living boss on the far side of the gate
 //    warns before the crossing, on the direction line, the gate
 //    prompt, and the map route. It clears when that boss falls.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  require(has(s.firstGateDirection(AreaId::Canal),"A boss waits just inside"),
          "Market east warns of the Titan waiting inside Canal");
  HEAP_SESSION(k); exploreIn(k,AreaId::NorwichStreet,1); // RT-13 grid: the Common's south gate is Foster Street from Norwich Street
  require(has(k.firstGateDirection(AreaId::WorcesterCommon),"A boss waits just inside"),
          "Norwich north warns of the Chalk Comb waiting inside the Common");
  require(has(s.firstGateDirection(AreaId::PortlandStreet),"A boss waits just inside"),
          "Market west warns of the Rail Conductor waiting inside Portland Street");
  require(!has(s.firstGateDirection(AreaId::QuinsigamondLake),"A boss waits just inside"),
          "Market south carries no arrival warning");
  // Gate prompt on approach to the Market east gate.
  s.world.walkers[0].x=6.f; // Market east gate centre
  s.world.walkers[0].z=0.f;
  const std::string prompt=s.gatePromptLines(1);
  require(has(prompt,"A boss waits just inside"),"gate prompt warns of the boss inside before crossing");
  // Map route to Canal carries the same warning.
  s.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u;
  const std::string map=mapText(s.world,s.bossProgress,AreaId::Canal);
  require(has(map,"A boss waits just inside"),"map route warns of the boss inside the next district");
  // Once the Titan falls, the warning clears.
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].defeated=true;
  require(!has(s.firstGateDirection(AreaId::Canal),"A boss waits just inside"),
          "arrival warning clears when the far-side boss falls");
 }
 // 4. Human-like play through emulated controllers (Boss
 //    2026-12-09): five archetypes drive the real Input path into an
 //    ordering-initiated fight. Aggressive closes and throws, passive
 //    hangs back, support stays with the party, defensive keeps
 //    distance and dodges, stochastic is seeded sloppy play. This is
 //    a minimal self-contained stand-in until train 2's archetype
 //    harness lands in main; the point is finishability evidence
 //    under human-like input, not an optimal bot.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon,31);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].discovered=true;
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  auto press=[&](unsigned slot){ auto in=idle(); in[slot].interact=true; s.step(in,31); };
  press(0); // step inside the conservatory shop
  require(s.shopVisit.active && !s.regionalActive(),"archetype party steps inside first");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,31);}
  s.step(idle(),31); press(0); s.step(idle(),31); press(0); // counter menu, order
  require(s.regionalActive()&&s.regional->id()==BossId::Glassbeak,"archetype party orders its way into the Glassbeak fight");
  const int bossHp0=s.regional->bossHealth();
  std::mt19937 rng(20261209u);
  auto frand=[&](float lo,float hi){ return std::uniform_real_distribution<float>(lo,hi)(rng); };
  int ticks=0;
  for(int t=0;t<1800 && s.regionalActive();t++,ticks++) {
   auto in=idle();
   const float bx=s.regional->bossX(), bz=s.regional->bossZ();
   for(unsigned i=0;i<5;i++) {
    const auto& pl=s.regional->arena().players[i];
    float dx=bx-pl.x, dz=bz-pl.z;
    const float len=std::sqrt(dx*dx+dz*dz)+0.001f; dx/=len; dz/=len;
    in[i].aimX=dx; in[i].aimZ=dz;
    switch(i) {
     case 0: // aggressive: close in, charge and throw
      in[i].x=dx; in[i].z=dz; in[i].charge=(t%50)<35; in[i].fire=(t%50)==36; break;
     case 1: // passive: hold position, occasional throw
      in[i].fire=(t%140)==70; in[i].dodge=(t%200)==100; break;
     case 2: { // support: stay near the aggressive player, throw cover
      const auto& ally=s.regional->arena().players[0];
      float ax=ally.x-pl.x, az=ally.z-pl.z;
      const float al=std::sqrt(ax*ax+az*az)+0.001f;
      if(al>2.5f) { in[i].x=ax/al; in[i].z=az/al; }
      in[i].fire=(t%90)==45; in[i].interact=(t%300)==150; break; }
     case 3: // defensive: keep distance, guard and dodge
      in[i].x=-dx; in[i].z=-dz; in[i].guard=(t%60)<40; in[i].dodge=(t%75)==0; in[i].fire=(t%160)==80; break;
     default: // stochastic: seeded sloppy human
      in[i].x=frand(-1.f,1.f); in[i].z=frand(-1.f,1.f);
      in[i].aimX=frand(-1.f,1.f); in[i].aimZ=frand(-1.f,1.f);
      in[i].fire=(rng()%40)==0; in[i].dodge=(rng()%90)==0; in[i].charge=(rng()%3)==0; break;
    }
   }
   s.step(in,31);
   if(s.regionalActive()) {
    for(unsigned i=0;i<5;i++) {
     const auto& pl=s.regional->arena().players[i];
     require(std::isfinite(pl.x)&&std::isfinite(pl.z),"archetype play keeps players finite");
    }
   }
  }
  const bool resolved=!s.regionalActive();
  const int bossHp1=resolved?0:s.regional->bossHealth();
  require(ticks>120,"archetype fight ran a human-length stretch without soft-locking");
  require(resolved||bossHp1<bossHp0,"archetype play makes fight progress (boss damaged or fight resolved)");
 }
 std::cout<<"finishability_guidance: "<<checks<<" checks passed\n";
 return 0;
}

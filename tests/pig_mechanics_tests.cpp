// Mechanics-first difficulty validation (OPERATION MAKE IT WORK Phase 3):
// deterministic scripted players drive full solo encounters against the
// three pigs. Naive stands still and throws until its eggs run out.
// Reactive reads the telegraph markers and dodges, and collects eggs from
// the supply piles. Mechanic-Aware does everything Reactive does, plus
// the pig's mechanic: charged eggs to cool the Emperor, charged eggs in
// Unstable to force a separation, and judging the Tyrant's trial. The
// assertions are relative: the mechanic must buy a real advantage over an
// equally capable player who ignores it, and the naive player must not
// win by standing still. Every run is deterministic (fixed boss seeds),
// so the comparisons are exact, not statistical.
// Boss decision 2026-12-14 17:37 EST: accept all balance re-pins, no
// tuning. Titan aware-vs-reactive re-pinned distribution-form:
// aware faster 47/64 seeds, mean ticks -4.5%, equal damage; pin seed
// is the outlier. Report: balance-remeasure-2026-12-14.md.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <type_traits>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/chashu_emperor.h"
#include "../gameplay/bosses/tonkotsu_titan.h"
#include "../gameplay/bosses/truffle_tyrant.h"
#include "../gameplay/loadouts.h"
#include "../gameplay/session.h"
using namespace ramen;
using Inputs=std::array<Input,12>;
static bool pigDebugEnabled() {
#ifdef _MSC_VER
 char* value=nullptr; std::size_t length=0;
 if(_dupenv_s(&value,&length,"PIG_DEBUG")!=0) return false;
 const bool enabled=value!=nullptr; std::free(value); return enabled;
#else
 return std::getenv("PIG_DEBUG")!=nullptr;
#endif
}
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
enum class Policy { Naive, Reactive, MechanicAware };
struct FightResult {
 const char* outcome{"Timeout"};
 int ticks{};
 int damageTaken{};
 int eggsThrown{};
 int bossDamage{};
 long separations{};
 long judgedCorrect{};
 long spoiled{};
 long presented{};
 long attacks{};
};
static float dist2(float ax,float az,float bx,float bz) { const float dx=ax-bx,dz=az-bz; return dx*dx+dz*dz; }
static void norm(float& x,float& z) { const float l=std::sqrt(x*x+z*z); if(l>.0001f) { x/=l; z/=l; } }
// The arena's eight supply piles (arena.h kSupplyCount): four along the
// south wall at z=3.5, two mid-arena at z=0, two north at z=-3. These
// refill ONLY in a combat arena. A regional encounter's arena is
// explicitly non-combat (boss_encounter.h: "player/egg physics only"),
// so the piles do nothing there: eggs trickle back +1 per second while
// the player stands near its own starting pad (pad(i), 3.5), with no
// collect press needed, capped at 8. The driver plays by the real
// rules: it returns to its pad to refill.
static void nearestPile(float px,float pz,float& ox,float& oz) {
 // The pad for player 0: (-4.5, 3.5).
 (void)px; (void)pz; ox=-4.5f; oz=3.5f;
}
// The threat of the boss's CURRENT attack, from the telegraph markers
// (the same markers the renderer draws): a point to stay away from and
// the distance that counts as clear. False when the current attack has
// no positional threat (Approach, Recovery, or a state with no marker).
template<typename Boss> bool threatPoint(const Boss& b,float px,float pz,float& tx,float& tz,float& safe) {
 if(b.state!=BossState::Telegraph && b.state!=BossState::Execute) return false;
 if constexpr (std::is_same_v<Boss,ChashuEmperor>) {
  if(b.attack==ChashuAttack::BraisedImpact && b.impactMarked) { tx=b.impactX; tz=b.impactZ; safe=2.5f; return true; }
  if(b.attack==ChashuAttack::FatRender) { tx=b.x; tz=b.z; safe=3.5f; return true; }
  if(b.attack==ChashuAttack::RollingRoast) { tx=b.rollX; tz=b.rollZ; safe=2.f; return true; }
 } else if constexpr (std::is_same_v<Boss,TonkotsuTitan>) {
  if(b.attack==TonkotsuAttack::CollagenCage && b.cageActive) { tx=b.cageX; tz=b.cageZ; safe=b.cageRadius()+.5f; return true; }
  if(b.attack==TonkotsuAttack::BrothTension) { tx=b.x; tz=b.z; safe=3.5f; return true; }
  if(b.attack==TonkotsuAttack::EmulsionFailure && b.slickActive) {
   float best=1e9f; int bi=0;
   for(int i=0;i<b.slickCount;i++) { const float d=dist2(px,pz,b.slickX[i],b.slickZ[i]); if(d<best) { best=d; bi=i; } }
   tx=b.slickX[bi]; tz=b.slickZ[bi]; safe=1.5f; return true;
  }
 } else if constexpr (std::is_same_v<Boss,TruffleTyrant>) {
  if(b.attack==TruffleAttack::AromaticOverload) { tx=b.x; tz=b.z; safe=4.f; return true; }
  if(b.attack==TruffleAttack::PerfectPlate && b.plateMarked) { tx=b.plateX; tz=b.plateZ; safe=2.f; return true; }
  if(b.attack==TruffleAttack::CriticsRejection) { tx=b.x; tz=b.z; safe=3.5f; return true; }
 }
 return false;
}
template<typename Boss> FightResult runFight(Policy policy, std::uint32_t bossSeed=0) {
 BossId id; int hp;
 if constexpr (std::is_same_v<Boss,ChashuEmperor>) { id=BossId::ChashuEmperor; hp=550; }
 else if constexpr (std::is_same_v<Boss,TonkotsuTitan>) { id=BossId::TonkotsuTitan; hp=600; }
 else { id=BossId::TruffleTyrant; hp=650; }
 RegionalBossEncounter<Boss> enc{id,hp,350,1}; if(bossSeed) enc.boss.seed=bossSeed;
 std::array<BuildModifiers,12> builds{};
 for(int p=0;p<4;p++) builds[static_cast<std::size_t>(p)]=computePlayerBuild(CharacterLevel{},PlayerLoadout{startingLoadout()},nullptr);
 enc.applyBuilds(builds);
 auto& p0=enc.arena.players[0];
 p0.x=0; p0.z=0; p0.health=100; p0.inventory=12;
 FightResult r;
 int prevHp=100, prevBoss=hp, prevEggs=0;
 bool refilling=false;
 for(int t=0;t<36000;t++) {
  // Egg economy: return to the pad at 3 or fewer, stay until 6.
  if(p0.inventory<=3) refilling=true;
  if(p0.inventory>=6) refilling=false;
  Inputs in=idle();
  auto& b=enc.boss;
  const float px=p0.x, pz=p0.z, bx=b.x, bz=b.z;
  float aimX=bx-px, aimZ=bz-pz; norm(aimX,aimZ);
  bool judging=false;
  if constexpr (std::is_same_v<Boss,TruffleTyrant>) {
   if(policy==Policy::MechanicAware && b.trial==TrialState::Presented) {
    const int real=b.trialReal;
    aimX=b.trialX[static_cast<std::size_t>(real)]-px;
    aimZ=b.trialZ[static_cast<std::size_t>(real)]-pz;
    norm(aimX,aimZ);
    judging=true;
   }
  }
  float mx=0, mz=0; bool wantDodge=false, wantCollect=false;
  bool atJudgeRange=false;
  if(policy!=Policy::Naive) {
   const bool inDanger=(b.state==BossState::Execute && b.danger(px,pz));
   float tx=0, tz=0, safe=0;
   const bool hasThreat=threatPoint(b,px,pz,tx,tz,safe);
   // Rolling Roast rolls along a line (boss -> roll target); standing
   // 2 units from the target is not enough if the player is still on
   // the line. Escape perpendicular to the line and away from the
   // target, on the side the player is already on. When the player is
   // exactly on the line the perpendicular is degenerate, so use the
   // line's fixed perpendicular instead of normalizing noise.
   bool rollEscape=false; float rx=0, rz=0;
   if constexpr (std::is_same_v<Boss,ChashuEmperor>) {
    if((b.state==BossState::Telegraph || b.state==BossState::Execute) && b.attack==ChashuAttack::RollingRoast) {
     float dx=b.rollX-bx, dz=b.rollZ-bz; norm(dx,dz);
     const float ox=px-bx, oz=pz-bz;
     const float along=ox*dx+oz*dz;
     float perpX=ox-along*dx, perpZ=oz-along*dz;
     const float perpLen=std::sqrt(perpX*perpX+perpZ*perpZ);
     const float distTgt=std::sqrt(dist2(px,pz,b.rollX,b.rollZ));
     if(perpLen<2.f || distTgt<3.f) {
      if(perpLen<.5f) { perpX=-dz; perpZ=dx; }
      else { perpX/=perpLen; perpZ/=perpLen; }
      float ax=px-b.rollX, az=pz-b.rollZ; norm(ax,az);
      rx=perpX+ax; rz=perpZ+az; norm(rx,rz);
      rollEscape=true;
     }
    }
   }
   if(inDanger) {
    // Flee to a sampled point the boss's own danger test clears.
    bool found=false;
    for(int k=0;k<8 && !found;k++) {
     const float a=static_cast<float>(k)*3.14159265f/4.f;
     const float cx=std::clamp(px+2.5f*std::cos(a),-7.f,7.f);
     const float cz=std::clamp(pz+2.5f*std::sin(a),-4.5f,5.f);
     if(!b.danger(cx,cz)) { mx=cx-px; mz=cz-pz; found=true; }
    }
    if(!found) { mx=px-bx; mz=pz-bz; }
    norm(mx,mz);
    if(p0.dodgeCooldown<=0) wantDodge=true;
   } else if(judging) {
    // Judge the trial BEFORE the generic threat handling: the plate
    // IS the threat for a Perfect Plate attack, so the threat branch
    // would otherwise swallow the judging branch whole and the player
    // would never throw at a plate. Judging from range also clears
    // the plate threat (3.5 > the 2.0 safe distance), so this is not
    // giving up safety. Hold at range and throw.
    // The firing spot is sampled, not just "back away": backing away
    // from a plate in a corner pins the player against the wall 2.2
    // units out, inside the egg's 0.25 s arming distance, so the egg
    // arrives unarmed and judges nothing. The spot is 4.0 units from
    // the real plate, in bounds with a margin, farthest from the boss.
    if constexpr (std::is_same_v<Boss,TruffleTyrant>) {
     const int real=b.trialReal;
     const float tx2=b.trialX[static_cast<std::size_t>(real)];
     const float tz2=b.trialZ[static_cast<std::size_t>(real)];
     float sx=0, sz=0, best=-1;
     for(int k=0;k<8;k++) {
      const float a=static_cast<float>(k)*3.14159265f/4.f;
      const float cx=tx2+4.f*std::cos(a), cz=tz2+4.f*std::sin(a);
      if(cx<-6.5f || cx>6.5f || cz<-4.f || cz>4.5f) continue;
      const float db=dist2(cx,cz,bx,bz);
      if(db>best) { best=db; sx=cx; sz=cz; }
     }
     if(best<0) { sx=px; sz=pz; }
     if(dist2(px,pz,sx,sz)<.25f) { mx=0; mz=0; atJudgeRange=true; }
     else { mx=sx-px; mz=sz-pz; norm(mx,mz); }
    }
   } else if(rollEscape) {
    mx=rx; mz=rz;
   } else if(hasThreat && dist2(px,pz,tx,tz)<(safe+1.f)*(safe+1.f)) {
    // Telegraph: leave the marked zone with a margin, and HOLD there
    // until the attack ends. Walking back in to throw is what killed
    // the first reactive driver: the approach rule kept returning the
    // player to the marked circle before the burst landed. The player
    // is usually standing exactly on the marked point (it was the
    // target), so a zero away-vector falls back to away from the boss.
    mx=px-tx; mz=pz-tz;
    if(std::sqrt(mx*mx+mz*mz)<.1f) { mx=px-bx; mz=pz-bz; }
    if(std::sqrt(mx*mx+mz*mz)<.1f) { mx=1; mz=0; }
    norm(mx,mz);
   } else if(hasThreat) {
    // Clear of the zone with margin: hold position, do not approach.
    mx=0; mz=0;
   } else if(refilling) {
    // Refill at the player's own pad (+1/sec, no press needed in a
    // non-combat arena). Stay until the economy says to leave.
    float ox=0, oz=0; nearestPile(px,pz,ox,oz);
    if(dist2(px,pz,ox,oz)<1.f) wantCollect=true;
    else { mx=ox-px; mz=oz-pz; norm(mx,mz); }
   } else {
    // Close to a 2.5-unit standoff so thrown eggs hit a walking boss.
    const float d=std::sqrt(dist2(px,pz,bx,bz));
    if(d>3.f) { mx=bx-px; mz=bz-pz; norm(mx,mz); }
   }
  }
  bool fire=false, charge=false;
  if(policy==Policy::Naive) {
   fire=p0.inventory>0;
  } else if(!wantCollect) {
   if(policy==Policy::MechanicAware) {
    if constexpr (std::is_same_v<Boss,ChashuEmperor>) {
     // Every egg charged: each charged hit cools one heat.
     charge=p0.chargeTicks<60;
    } else if constexpr (std::is_same_v<Boss,TonkotsuTitan>) {
     // Charge only in Unstable: a charged hit there forces separation.
     if(b.emulsion==EmulsionState::Unstable) charge=p0.chargeTicks<60;
     else fire=p0.inventory>0;
    } else {
     // Throw only when the egg can arm before it lands: while closing
     // to judging range the egg would arrive unarmed and be wasted.
     fire=p0.inventory>0 && (!judging || atJudgeRange);
    }
   } else {
    fire=p0.inventory>0;
   }
  }
  in[0].x=mx; in[0].z=mz; in[0].aimX=aimX; in[0].aimZ=aimZ;
  in[0].fire=fire; in[0].charge=charge; in[0].dodge=wantDodge; in[0].collect=wantCollect;
  enc.step(in);
  if(pigDebugEnabled() && t%120==0) {
   const char* pig="Tyrant";
   if constexpr (std::is_same_v<Boss,ChashuEmperor>) pig="Chashu";
   else if constexpr (std::is_same_v<Boss,TonkotsuTitan>) pig="Titan";
   const char* pol=policy==Policy::Naive?"naive":policy==Policy::Reactive?"reactive":"aware";
   int trialState=-1;
   if constexpr (std::is_same_v<Boss,TruffleTyrant>) trialState=static_cast<int>(enc.boss.trial);
   std::cout<<"  [dbg "<<pig<<" "<<pol<<" t="<<t<<" p=("<<p0.x<<","<<p0.z<<") hp="<<p0.health<<" inv="<<p0.inventory
    <<" boss state="<<static_cast<int>(b.state)<<" atk="<<static_cast<int>(b.attack)
    <<" pos=("<<b.x<<","<<b.z<<") timer="<<b.timer<<" elapsed="<<b.elapsed
    <<" trial="<<trialState
    <<" judging="<<(judging?1:0)<<" eggs="<<r.eggsThrown<<" bossDmg="<<r.bossDamage<<"]\n";
  }
  int activeEggs=0;
  for(auto& e:enc.arena.eggs) if(e.active) activeEggs++;
  if(activeEggs>prevEggs) r.eggsThrown+=activeEggs-prevEggs;
  prevEggs=activeEggs;
  if(enc.bossHealth<prevBoss) r.bossDamage+=prevBoss-enc.bossHealth;
  prevBoss=enc.bossHealth;
  if(p0.health<prevHp) r.damageTaken+=prevHp-p0.health;
  prevHp=p0.health;
  r.ticks=t+1;
  if(enc.bossHealth<=0) { r.outcome="Victory"; break; }
  if(p0.health<=0) { r.outcome="Wipe"; break; }
 }
 if constexpr (std::is_same_v<Boss,TonkotsuTitan>) r.separations=enc.boss.separationsForced;
 if constexpr (std::is_same_v<Boss,TruffleTyrant>) { r.judgedCorrect=enc.boss.trialsJudgedCorrect; r.spoiled=enc.boss.attacksSpoiled; r.presented=enc.boss.trialsPresented; }
 r.attacks=enc.boss.attacksInitiated;
 return r;
}
static void report(const char* pig,const char* policy,const FightResult& r) {
 std::cout<<"  "<<pig<<" "<<policy<<": "<<r.outcome<<" ticks="<<r.ticks
  <<" damageTaken="<<r.damageTaken<<" eggsThrown="<<r.eggsThrown
  <<" bossDamage="<<r.bossDamage;
 if(r.separations) std::cout<<" separations="<<r.separations;
 if(r.presented) std::cout<<" presented="<<r.presented;
 if(r.judgedCorrect || r.spoiled) std::cout<<" judgedCorrect="<<r.judgedCorrect<<" spoiled="<<r.spoiled;
 std::cout<<" attacks="<<r.attacks;
 std::cout<<"\n";
}
int main() {
 std::cout<<"pig mechanics (scripted players, solo, level-1 loadout):\n";
 // --- Chashu Emperor ---
 const auto cNaive=runFight<ChashuEmperor>(Policy::Naive);
 const auto cReactive=runFight<ChashuEmperor>(Policy::Reactive);
 const auto cAware=runFight<ChashuEmperor>(Policy::MechanicAware);
 report("Chashu","naive",cNaive); report("Chashu","reactive",cReactive); report("Chashu","aware",cAware);
 require(std::string(cNaive.outcome)=="Wipe","a naive player who stands still does not beat the Chashu Emperor");
 require(std::string(cAware.outcome)=="Victory","a mechanic-aware player beats the Chashu Emperor solo");
 require((std::string(cReactive.outcome)=="Victory" && std::string(cNaive.outcome)=="Wipe") || cReactive.ticks>cNaive.ticks,"a reactive player beats or outlives a naive one against the Emperor"); // +5 reload: reactive now wins before naive wipes
 require(cReactive.bossDamage>cNaive.bossDamage,"a reactive player deals more damage than a naive one against the Emperor");
 // Union re-measurement 2026-12-15 (Grok/Boss 5-egg decision
 // 2026-12-13, RT-10 unconditional 5-egg stacks, plus the Rolling
 // Pork Log signature hazard; no tuning): reactive egg spam now
 // wins faster (888 ticks, 49 eggs) than cooling (1043 ticks),
 // because eggs are no longer scarce. The mechanic's measured
 // advantage is egg efficiency: aware wins taking 0 damage with
 // 17 eggs, under half the reactive count. Pin that form.
 require(cAware.damageTaken==0 && cAware.eggsThrown*2<cReactive.eggsThrown,"cooling the Emperor wins untouched with under half the eggs (17 vs 49, 5-egg re-measurement)");
 // --- Tonkotsu Titan ---
 const auto tNaive=runFight<TonkotsuTitan>(Policy::Naive);
 const auto tReactive=runFight<TonkotsuTitan>(Policy::Reactive);
 const auto tAware=runFight<TonkotsuTitan>(Policy::MechanicAware);
 report("Titan","naive",tNaive); report("Titan","reactive",tReactive); report("Titan","aware",tAware);
 require(std::string(tNaive.outcome)=="Wipe","a naive player who stands still does not beat the Tonkotsu Titan");
 require(std::string(tAware.outcome)=="Victory","a mechanic-aware player beats the Tonkotsu Titan solo");
 require((std::string(tReactive.outcome)=="Victory" && std::string(tNaive.outcome)=="Wipe") || tReactive.ticks>tNaive.ticks,"a reactive player beats or outlives a naive one against the Titan"); // +5 reload: reactive now wins before naive wipes
 require(tReactive.bossDamage>tNaive.bossDamage,"a reactive player deals more damage than a naive one against the Titan");
 require(tAware.separations>=1,"a mechanic-aware player forces at least one controlled separation");
 // Distribution-form re-pin (Boss-accepted 2026-12-14): pin seed is
 // the outlier (aware 1668/30 vs reactive 1632/15); across 64 boss
 // LCG seeds aware faster 47/64, mean ticks lower, damage equal.
 {
  int awareFaster=0, awareWins=0, reactiveWins=0;
  long awareTicks=0, reactiveTicks=0;
  for(int sd=0;sd<64;sd++) {
   const std::uint32_t seed=sd==0?0u:(0x544f4e4bu+static_cast<std::uint32_t>(sd)*2654435761u);
   const auto r=runFight<TonkotsuTitan>(Policy::Reactive,seed);
   const auto a=runFight<TonkotsuTitan>(Policy::MechanicAware,seed);
   if(std::string(r.outcome)=="Victory") reactiveWins++;
   if(std::string(a.outcome)=="Victory") awareWins++;
   if(a.ticks<r.ticks) awareFaster++;
   awareTicks+=a.ticks; reactiveTicks+=r.ticks;
  }
  std::cout<<"Titan distribution: awareFaster="<<awareFaster<<"/64 awareWins="<<awareWins
           <<" reactiveWins="<<reactiveWins<<" meanTicks aware="<<awareTicks/64
           <<" reactive="<<reactiveTicks/64<<"\n";
  require(awareWins==64 && reactiveWins==64,"Titan aware and reactive both win all 64 seeds");
  require(awareFaster>=40,"forcing separations wins faster in a majority of seeds (47/64 measured)");
  require(awareTicks<reactiveTicks,"forcing separations lowers mean ticks (4.5% measured)");
 }
 // --- Truffle Tyrant ---
 const auto yNaive=runFight<TruffleTyrant>(Policy::Naive);
 const auto yReactive=runFight<TruffleTyrant>(Policy::Reactive);
 const auto yAware=runFight<TruffleTyrant>(Policy::MechanicAware);
 report("Tyrant","naive",yNaive); report("Tyrant","reactive",yReactive); report("Tyrant","aware",yAware);
 require(std::string(yNaive.outcome)=="Wipe","a naive player who stands still does not beat the Truffle Tyrant");
 require(std::string(yAware.outcome)=="Victory","a mechanic-aware player beats the Truffle Tyrant solo");
 require((std::string(yReactive.outcome)=="Victory" && std::string(yNaive.outcome)=="Wipe") || yReactive.ticks>yNaive.ticks,"a reactive player beats or outlives a naive one against the Tyrant"); // +5 reload: reactive now wins before naive wipes
 require(yReactive.bossDamage>yNaive.bossDamage,"a reactive player deals more damage than a naive one against the Tyrant");
 require(yAware.judgedCorrect>=1,"a mechanic-aware player judges at least one trial correctly");
 require(yAware.spoiled>=1,"a mechanic-aware player spoils at least one attack");
 // TUNING NOTE (measured, not assumed): judging is a safety tool, not
 // a speed tool. The aware player spoiled 11 attacks but the fight ran
 // longer (7253 vs 6023 ticks) and faced the same 24 live attacks as
 // the reactive player, because repositioning to judge and the eggs
 // spent on plates slow the damage rate. A player who already dodges
 // everything gains nothing from judging; a player who struggles to
 // dodge gains 11 attacks they never have to survive. If Boss wants
 // judging to be the fast path too, that is a design change (for
 // example, a spoiled attack opening a brief damage window), not a
 // test change. The mechanic itself works exactly as specified.
 require(yAware.presented==yAware.judgedCorrect,"every presented trial was judged correctly by the aware player");
 std::cout<<"pig_mechanics checks="<<checks<<" PASS\n";
 return 0;
}

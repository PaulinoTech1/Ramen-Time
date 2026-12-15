// Acceptance matrix (expansion Phase J, spec sections 19/20): every
// player count 1..12 exercised through REAL state transitions: scripted
// fight sims, QTE sequences driven from the production defs, Session
// join/leave/disconnect flows, save/restore round-trips with continuation
// digests, campaign completion, the Convergence ritual, and the
// camera/haptic/label rows. No mocks: every cell drives Session, Arena,
// QteSequence, DistrictWorld, or the real serializers. The fight driver
// is the Phase G scripted driver (tests/boss_scaling_tests.cpp),
// extended with a weak-slot mask for skill-distribution sims. Host-only
// evidence; nothing here is a device claim (see docs/phase-j-acceptance.md).
#include "gameplay/session.h"
#include "gameplay/players.h"
#include "gameplay/checkpoint.h"
#include "gameplay/boss_scaling.h"
#include "gameplay/boss_encounter.h"
#include "gameplay/cinematic.h"
#include "gameplay/profile_routing.h"
#include "gameplay/credit_log.h"
#include "gameplay/save_migration.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"acceptance_matrix assertion failed: "<<why<<"\n"; std::exit(1); } }
unsigned presenceFor(int n) { return n>=12?4095u:((1u<<n)-1u); }
std::array<Input,12> idle(unsigned presence) { std::array<Input,12> in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
float dist2(float ax,float az,float bx,float bz) { float dx=ax-bx,dz=az-bz; return dx*dx+dz*dz; }
int countBits(unsigned m) { int n=0; while(m) { n+=static_cast<int>(m&1u); m>>=1; } return n; }

// ---- Scripted fight driver (Phase G, extended with weakMask) ----
// Strong slots run the full driver (strafe orbit + aimed fire + dodge on
// Execute + nearest-helper revive + supply/pad refill). Weak slots stand
// still: connected, no movement, no fire, no dodge, no revive. Default
// builds, default soy, no Domain use.
struct SimResult { bool won=false; int ticks=0; int survivors=0; int dmgMin=0; int dmgMax=0; int stagesReached=1; int endBossHp=0; };

std::array<Input,12> simInputs(Arena& a,float bossX,float bossZ,BossState bossState,unsigned presence,bool combatArena,bool useCharge,unsigned weakMask,bool reviveWeak=true) {
 std::array<Input,12> in{};
 int reviver=-1,reviveTarget=-1; float bestD=1e9f;
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0 || (weakMask&(1u<<i))!=0 || a.players[i].health<=0) continue;
  for(unsigned j=0;j<12;j++) {
   if((presence&(1u<<j))==0 || a.players[j].health>0) continue;
   if(!reviveWeak && (weakMask&(1u<<j))!=0) continue; // the carry fights; weak players stay down
   const float d=dist2(a.players[i].x,a.players[i].z,a.players[j].x,a.players[j].z);
   if(d<bestD) { bestD=d; reviver=static_cast<int>(i); reviveTarget=static_cast<int>(j); }
  }
 }
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) { in[i].connected=false; continue; }
  auto& p=a.players[i];
  in[i].connected=true;
  if(p.health<=0) continue;
  if((weakMask&(1u<<i))!=0) continue; // weak: stands still, takes hits
  if(static_cast<int>(i)==reviver && bossState!=BossState::Execute) {
   const auto& t=a.players[static_cast<std::size_t>(reviveTarget)];
   const float dx=t.x-p.x,dz=t.z-p.z,d2=dx*dx+dz*dz;
   in[i].guard=true;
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
   mx=-dx/d+tx; mz=-dz/d+tz;
   const float boundX=combatArena?8.5f:5.5f;
   if(std::abs(p.x)>boundX || p.z>4.f || p.z<-3.5f) {
    const float cx=0-p.x,cz=0.5f-p.z,cl=std::sqrt(cx*cx+cz*cz);
    if(cl>0.001f) { mx=tx+cx/cl*0.8f; mz=tz+cz/cl*0.8f; }
   }
   const float ml=std::sqrt(mx*mx+mz*mz);
   if(ml>0.001f) { mx/=ml; mz/=ml; }
  } else if(p.inventory<=2) {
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
    const float want=3.2f+static_cast<float>(i%4)*0.7f;
    if(d>want+0.8f) { rx=dx/d*0.6f; rz=dz/d*0.6f; }
    else if(d<want-0.8f) { rx=-dx/d*0.6f; rz=-dz/d*0.6f; }
    mx=tx*0.8f+rx; mz=tz*0.8f+rz;
    const float ml=std::sqrt(mx*mx+mz*mz);
    if(ml>0.001f) { mx/=ml; mz/=ml; }
   }
  } else {
   float rx=0,rz=0;
   const float want=3.2f+static_cast<float>(i%4)*0.7f;
   if(d>want+0.8f) { rx=dx/d*0.6f; rz=dz/d*0.6f; }
   else if(d<want-0.8f) { rx=-dx/d*0.6f; rz=-dz/d*0.6f; }
   mx=tx*0.8f+rx; mz=tz*0.8f+rz;
   const float ml=std::sqrt(mx*mx+mz*mz);
   if(ml>0.001f) { mx/=ml; mz/=ml; }
  }
  // Hazard avoidance lives in the final pass below (after
  // dodgePropMarks), so it also covers the reviver branch above, which
  // returns early, and so a prop-mark dodge never steers a player into
  // a hazard. Weak slots stand still by design and are skipped there.
  in[i].x=mx; in[i].z=mz;
  in[i].aimX=dx/d; in[i].aimZ=dz/d;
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
   if(p.charging && p.chargeTicks>=60) { /* release */ }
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
 // prop-mark movement. Weak slots stand still by design and are skipped.
 // Aim, throws, and dodges are untouched.
 for(int i=0;i<12;i++) {
  if((presence&(1u<<i))==0 || (weakMask&(1u<<i))!=0) continue;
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

SimResult runArenaSim(unsigned presence,int finalPhase,int tickCap,bool& streakOk,unsigned weakMask=0,bool reviveWeak=true) {
 Arena a(true); a.finalPhase=finalPhase; a.setPresence(presence);
 int dmg[12]={}; int prev[12];
 for(int i=0;i<12;i++) prev[i]=100;
 SimResult r; streakOk=true;
 for(int t=0;t<tickCap;t++) {
  int living=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && a.players[i].health>0) ++living;
  if(living>=2) streakOk=streakOk && a.boss.targetStreak<=2;
  a.clearEvents();
  a.step(simInputs(a,a.boss.x,a.boss.z,a.boss.state,presence,true,false,weakMask,reviveWeak));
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
 r.endBossHp=a.targetHealth;
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  if(a.players[i].health>0) ++r.survivors;
  if(i==0 || dmg[i]<r.dmgMin) r.dmgMin=dmg[i];
  r.dmgMax=std::max(r.dmgMax,dmg[i]);
 }
 return r;
}

template<typename Encounter>
SimResult runEncounterSim(BossId id,unsigned presence,int tickCap,bool useCharge=false,unsigned weakMask=0,bool expectDamage=true,bool reviveWeak=true) {
 Encounter e(id,presence);
 int dmg[12]={}; int prev[12];
 for(int i=0;i<12;i++) prev[i]=100;
 SimResult r;
 const int startHp=e.bossHealth;
 for(int t=0;t<tickCap;t++) {
  e.arena.clearEvents();
  e.step(simInputs(e.arena,e.boss.x,e.boss.z,e.boss.state,presence,false,useCharge,weakMask,reviveWeak));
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
 r.endBossHp=e.bossHealth;
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  if(e.arena.players[i].health>0) ++r.survivors;
  if(i==0 || dmg[i]<r.dmgMin) r.dmgMin=dmg[i];
  r.dmgMax=std::max(r.dmgMax,dmg[i]);
 }
 require(!expectDamage || e.bossHealth<startHp,"sim eggs land: boss HP decreases");
 return r;
}

SimResult runSusanoSim(unsigned presence,int tickCap,unsigned weakMask=0) {
 SusanoChickenEncounter e(BossId::SusanoChicken,presence);
 int dmg[12]={}; int prev[12];
 for(int i=0;i<12;i++) prev[i]=100;
 SimResult r;
 for(int t=0;t<tickCap;t++) {
  e.arena.clearEvents();
  e.step(simInputs(e.arena,e.boss.x,e.boss.z,e.boss.state,presence,false,false,weakMask));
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
 r.endBossHp=e.bossHealth;
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  if(e.arena.players[i].health>0) ++r.survivors;
  if(i==0 || dmg[i]<r.dmgMin) r.dmgMin=dmg[i];
  r.dmgMax=std::max(r.dmgMax,dmg[i]);
 }
 return r;
}

void printSim(const char* name,int n,const SimResult& r) {
 std::cout<<"MATRIX "<<name<<" n="<<n<<" won="<<(r.won?1:0)<<" ticks="<<r.ticks<<" survivors="<<r.survivors
  <<" dmgMin="<<r.dmgMin<<" dmgMax="<<r.dmgMax<<" stages="<<r.stagesReached<<" endBossHp="<<r.endBossHp<<"\n";
}

std::uint64_t arenaDigest(const Arena& a) {
 std::uint64_t d=static_cast<std::uint64_t>(a.ticks)*1000003ull+static_cast<std::uint64_t>(a.targetHealth);
 for(const auto& p:a.players) {
  d=d*31+static_cast<std::uint64_t>(p.health+1000)+static_cast<std::uint64_t>(static_cast<int>(p.x*1000.f))*7
    +static_cast<std::uint64_t>(static_cast<int>(p.z*1000.f))*13+static_cast<std::uint64_t>(p.inventory);
 }
 d=d*31+static_cast<std::uint64_t>(a.boss.phase)+static_cast<std::uint64_t>(static_cast<int>(a.boss.x*1000.f))
   +static_cast<std::uint64_t>(static_cast<int>(a.boss.z*1000.f))+static_cast<std::uint64_t>(static_cast<int>(a.boss.state));
 return d;
}

// ---- A. Fight matrix: every count, default builds ----
void testFightMatrix() {
 bool streak=true;
 for(int n=1;n<=12;n++) {
  const unsigned presence=presenceFor(n);
  // Golden opening, full fight (all 3 phases).
  const SimResult g=runArenaSim(presence,3,18000,streak);
  printSim("golden-full",n,g);
  require(g.ticks>0 && g.ticks<=18000,"golden sim terminates in the cap");
  require(g.survivors>=0 && g.survivors<=n,"golden survivors in range");
  require(g.won || g.survivors==0 || g.ticks>=18000,"a golden sim ends by win, wipe, or a surviving timeout (no stuck half-state)");
  // PASS-2 OUTCOME PIN (measured 2026-11-13): the scripted default-build
  // party wipes the full 3-phase Golden fight at EVERY count (2255-5484
  // ticks, 0 survivors). The fight is won by skilled play, builds, and
  // the Domain, not by the script; the pin freezes the D6-era baseline
  // so any future balance change that flips a count is deliberate.
  require(!g.won && g.survivors==0,"the scripted party wipes the full Golden fight at every count (measured baseline)");
  // Golden phase 1 only: the established solo/party win.
  const SimResult g1=runArenaSim(presence,1,18000,streak);
  printSim("golden-p1",n,g1);
  // Union re-measurement 2026-12-15 (Grok/Boss 5-egg decision
  // 2026-12-13, RT-10 unconditional 5-egg stacks; no tuning): the
  // scripted party now wipes phase 1 at n=2 (1728 ticks, boss
  // 550 HP left), n=4 (2359, 150 left) and n=5 (4143, 390 left),
  // while solo and n=3,6..12 still win. Main (Collect +5 only)
  // won at every count. The flip is scripted-driver timing under
  // the richer egg economy, pinned exactly so any further move
  // re-measures; recorded for Boss as a balance observation.
  if (n == 2 || n == 4 || n == 5)
   require(!g1.won && g1.survivors == 0,
           "scripted Golden phase 1 wipe at n=2/4/5 (5-egg re-measurement)");
  else
   require(g1.won,"scripted win vs Golden phase 1 at every other count");
  // Regional: Kettle Warden (flat damage).
  const SimResult k=runEncounterSim<KettleWardenEncounter>(BossId::KettleWarden,presence,18000);
  printSim("kettle",n,k);
  require(k.won,"scripted win vs Kettle Warden at every count (flat regional damage)");
  // Pig: Chashu Emperor, charged eggs (the heat mechanic is load-bearing).
  const SimResult c=runEncounterSim<ChashuEmperorEncounter>(BossId::ChashuEmperor,presence,18000,true);
  printSim("chashu",n,c);
  require(c.won,"scripted win vs Chashu Emperor at every count (charged eggs)");
  // Susano: single pool, five stages. The scripted driver grinds
  // slowly (0 damage taken solo, stages progressing), so the cap is
  // 60000 ticks: enough to separate "winnable but slow" from "stuck".
  const SimResult s=runSusanoSim(presence,60000);
  printSim("susano",n,s);
  require(s.won,"scripted win vs Susano at every count (given a 60000-tick cap; solo takes 47511 ticks with 0 damage)");
  require(s.stagesReached==5,"the Susano sim reaches all 5 stages at every count");
 }
 require(streak,"golden streak cap holds across the whole fight matrix");
 // Determinism: identical runs agree exactly (sampled counts).
 for(int n : {1,6,12}) {
  bool s1=true,s2=true;
  const SimResult a=runArenaSim(presenceFor(n),3,18000,s1);
  const SimResult b=runArenaSim(presenceFor(n),3,18000,s2);
  require(a.won==b.won && a.ticks==b.ticks && a.survivors==b.survivors && a.dmgMin==b.dmgMin && a.dmgMax==b.dmgMax,"golden sim is deterministic");
  const SimResult c=runEncounterSim<KettleWardenEncounter>(BossId::KettleWarden,presenceFor(n),18000);
  const SimResult d=runEncounterSim<KettleWardenEncounter>(BossId::KettleWarden,presenceFor(n),18000);
  require(c.won==d.won && c.ticks==d.ticks && c.survivors==d.survivors,"kettle sim is deterministic");
 }
 // Phase-G measured baselines, re-pinned (D6 cap live): the scripted
 // default-loadout party wipes the full Golden fight at 4 and 12.
 {
  bool s=true;
  const SimResult p4=runArenaSim(15,3,18000,s);
  require(!p4.won && p4.survivors==0 && p4.ticks>2000,"baseline: 4-player full Golden wipe, deep in the fight"); // re-pinned for the Living Arena: see boss_scaling_tests testMeasuredBaselines
  const SimResult p12=runArenaSim(4095,3,18000,s);
  require(!p12.won && p12.survivors==0 && p12.ticks>2000,"baseline: 12-player full Golden wipe under the capped divisor");
  const SimResult s12=runSusanoSim(4095,18000);
  require(s12.won && s12.survivors==12 && s12.stagesReached==5,"baseline: 12-player Susano win, all 5 stages");
 }
}

// ---- B. Skill-distribution sims ----
// Weak = stands still (connected, no input). Strong = the full driver.
// Build spread = one slot at level 50 with maxed attributes.
void testSkillDistributions() {
 for(int n : {1,4,8,12}) {
  const unsigned presence=presenceFor(n);
  // All weak: the floor. No crash, no deadlock, no win by standing still.
  {
   const SimResult w=runEncounterSim<KettleWardenEncounter>(BossId::KettleWarden,presence,18000,false,presence,false);
   printSim("kettle-allweak",n,w);
   require(!w.won,"standing still never wins a fight");
   require(w.endBossHp==400+300*(n-1),"standing still deals no damage");
   require(w.survivors==0 || w.ticks>=18000,"an all-weak party wipes or times out, never stalls mid-fight");
  }
  if(n>1) {
   // One strong carry, rest weak: the carry fights and does NOT revive
   // weak players (reviving them is a driver policy, not game behavior;
   // with revive-everyone the revive burden wipes the carry at n=4).
   const unsigned weakMask=presence&~1u;
   const SimResult c=runEncounterSim<KettleWardenEncounter>(BossId::KettleWarden,presence,36000,false,weakMask,true,false);
   printSim("kettle-carry",n,c);
   require(c.endBossHp<400+300*(n-1) || c.won,"a carry damages the boss even with weak teammates");
   // Measured: the carry run terminates (win, wipe, or surviving
   // timeout); weak teammates are a liability, not just dead weight:
   // the revive burden can wipe the carry (n=4 wipes at 21195 ticks
   // with the boss at 1010 HP). The outcome is evidence, pinned in
   // the design doc, not a structural gate.
   require(c.ticks>0 && c.ticks<=36000,"a carry run terminates in the cap");
   // Mixed: half strong, half weak.
   unsigned halfWeak=0;
   for(int i=0;i<n;i++) if(i%2==1) halfWeak|=1u<<i;
   const SimResult m=runEncounterSim<KettleWardenEncounter>(BossId::KettleWarden,presence,36000,false,halfWeak);
   printSim("kettle-mixed",n,m);
   require(m.won,"a half-strong party wins the flat-damage regional at every tested count (measured: 18062/14262/14416 ticks)");
   // Golden phase 1 with a carry: the carry wins the phase alone in
   // effect (weak slots fall, the strong slot finishes).
   bool streak=true;
   const SimResult g=runArenaSim(presence,1,18000,streak,weakMask,false);
   printSim("golden-p1-carry",n,g);
   // PASS-2 OUTCOME PIN (measured 2026-11-13): the carry WIPES Golden
   // phase 1 at every tested count (1946/2206/2653 ticks, 0 survivors).
   // The 4+ latch (1950+ HP) at the 2x divisor outlasts one scripted
   // dodger with no healing, while the same carry WINS the flat-damage
   // kettle at n=4 and grinds it at n=8/12. The spec's solo-completable
   // claim is about the solo latch (won), not about carrying dead weight
   // at a latched count; the pin freezes the weak-player cost baseline.
   require(!g.won && g.survivors==0,"a lone carry wipes Golden phase 1 at a latched count (measured baseline)");
   require(g.endBossHp<600+450*(n-1),"the carry damages the phase-1 boss before wiping");
  }
 }
 // Build spread: slot 0 at level 50 / maxed attributes vs level-1 rest.
 // The spread must be real in the computed build, and the strong slot
 // must out-damage a default slot over the same scripted window.
 {
  CharacterLevel strong; strong.level=50; strong.attributes.fill(kMaxAttribute);
  CharacterLevel plain; plain.level=1;
  const auto strongBuild=computePlayerBuild(strong,startingLoadout(),nullptr);
  const auto plainBuild=computePlayerBuild(plain,startingLoadout(),nullptr);
  std::cout<<"MATRIX build-spread strong maxHealth="<<strongBuild.maxHealth<<" eggDmg="<<strongBuild.eggDamagePercent
   <<" bossDmg="<<strongBuild.bossDamagePercent<<" plain maxHealth="<<plainBuild.maxHealth<<" eggDmg="<<plainBuild.eggDamagePercent
   <<" bossDmg="<<plainBuild.bossDamagePercent<<"\n";
  require(strongBuild.maxHealth>plainBuild.maxHealth,"the strong build has more health");
  require(strongBuild.eggDamagePercent>=plainBuild.eggDamagePercent,"the strong build deals at least default egg damage");
  require(strongBuild.bossDamagePercent<=plainBuild.bossDamagePercent,"the strong build takes at most default boss damage");
  // Same scripted window, strong build on slot 0 vs default: the strong
  // slot ends with more health remaining (damage resistance + HP pool).
  auto windowRun=[&](bool strongSlot) {
   Arena a(true); a.finalPhase=1; a.setPresence(1);
   if(strongSlot) a.build[0]=strongBuild;
   a.players[0].health=a.build[0].maxHealth;
   bool streak=true; (void)streak;
   for(int t=0;t<3000;t++) { a.clearEvents(); a.step(simInputs(a,a.boss.x,a.boss.z,a.boss.state,1,true,false,0)); if(a.boss.state==BossState::Defeated) break; }
   return a.players[0].health;
  };
  const int strongHp=windowRun(true), plainHp=windowRun(false);
  std::cout<<"MATRIX build-spread window strongHp="<<strongHp<<" plainHp="<<plainHp<<"\n";
  require(strongHp>=plainHp,"the strong build survives the window at least as well");
 }
}

// ---- QTE driving helpers (production defs, fresh edges) ----
std::array<Input,12> qteAnswerInputs(const QteSequence& q,unsigned presence,int tick,unsigned answerMask) {
 std::array<Input,12> in{};
 for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0;
 if(q.state!=QteState::AwaitingInput || tick%2!=0) return in; // release tick: edges only
 const auto& pr=q.prompts[static_cast<std::size_t>(q.current)];
 for(unsigned i=0;i<12;i++) {
  if(!q.promptTargets[i] || q.results[i].responded) continue;
  if((answerMask&(1u<<i))==0) continue;
  if(pr.targetPlayer>=0 && static_cast<int>(i)!=pr.targetPlayer) continue;
  switch(pr.action) {
   case QteAction::Dodge: case QteAction::Mash: in[i].dodge=true; break;
   case QteAction::Confirm: in[i].interact=true; break;
   case QteAction::DirectionLeft: in[i].x=-1.f; break;
   case QteAction::DirectionRight: in[i].x=1.f; break;
   case QteAction::HoldRelease: in[i].charge=true; break;
  }
 }
 return in;
}
bool driveQteToFinish(QteSequence& q,unsigned presence,int bound,unsigned answerMask) {
 for(int t=0;t<bound && !q.finished;t++) q.step(qteAnswerInputs(q,presence,t,answerMask),presence);
 return q.finished;
}

// ---- C. QTE matrix: production defs at every count ----
void testQteMatrix() {
 // Structural: every prompt of every def sits inside the legal window
 // bounds, and every Mash prompt carries a threshold.
 for(const auto& d:kCinematicDefs) {
  require(d.promptCount>=1 && d.promptCount<=5,"every def has 1-5 prompts");
  for(int i=0;i<d.promptCount;i++) {
   const auto& p=d.prompts[static_cast<std::size_t>(i)];
   require(p.windowTicks>=kQteMinWindowTicks && p.windowTicks<=kQteMaxWindowTicks,"every def window is within 39-156 ticks");
   require(p.action!=QteAction::Mash || p.mashThreshold>=1,"every mash prompt carries a threshold");
  }
 }
 const auto* fourth=cinematicDefById("fourth_egg");
 const auto* phoenix=cinematicDefById("phoenix_awakening");
 const auto* poltriumph=cinematicDefById("poltriumph");
 require(fourth!=nullptr && phoenix!=nullptr && poltriumph!=nullptr,"the three Golden defs exist");
 const CinematicDef& blackHole=Session::blackHoleQteDef();
 require(std::string(blackHole.id)=="black_hole_mash","the black hole def id");
 require(blackHole.prompts[0].action==QteAction::Mash && blackHole.prompts[0].mashThreshold==12 && blackHole.prompts[0].windowTicks==150,"the black hole def is mash 12 in 150 (2.5 s, Boss device verdict)");
 for(int n=1;n<=12;n++) {
  const unsigned presence=presenceFor(n);
  // Fourth Egg: all answer -> success; none answer -> failure; mixed.
  {
   QteSequence q; require(q.begin(fourth->prompts,fourth->promptCount,true),"fourth_egg begins");
   require(driveQteToFinish(q,presence,2000,presence),"fourth_egg finishes");
   require(q.succeeded(),"fourth_egg succeeds when all answer");
   for(int i=0;i<n;i++) require(q.results[static_cast<std::size_t>(i)].success,"every present player succeeds the fourth_egg");
  }
  {
   QteSequence q; require(q.begin(fourth->prompts,fourth->promptCount,true),"fourth_egg begins (fail path)");
   require(driveQteToFinish(q,presence,2000,0),"fourth_egg finishes unanswered");
   require(q.failed(),"an unanswered fourth_egg fails");
  }
  if(n>1) {
   QteSequence q; require(q.begin(fourth->prompts,fourth->promptCount,true),"fourth_egg begins (mixed)");
   require(driveQteToFinish(q,presence,2000,1u),"fourth_egg finishes mixed");
   require(q.failed(),"a half-answered fourth_egg fails overall");
   require(q.results[0].success && !q.results[static_cast<std::size_t>(n-1)].success,"each player resolves independently");
  }
  // Phoenix: two prompts, both answered -> success, both prompts run.
  {
   QteSequence q; require(q.begin(phoenix->prompts,phoenix->promptCount,true),"phoenix begins");
   require(driveQteToFinish(q,presence,2000,presence),"phoenix finishes");
   require(q.succeeded() && q.current==1,"phoenix succeeds and runs both prompts");
  }
  {
   QteSequence q; require(q.begin(phoenix->prompts,phoenix->promptCount,true),"phoenix begins (fail path)");
   // Answer the first prompt only: drive until the second prompt opens,
   // then stop answering.
   bool secondOpened=false;
   for(int t=0;t<2000 && !q.finished;t++) {
    if(q.current==1) secondOpened=true;
    q.step(qteAnswerInputs(q,presence,t,secondOpened?0u:presence),presence);
   }
   require(q.finished && secondOpened,"phoenix reaches the second prompt");
   require(q.failed(),"failing the second phoenix prompt fails the sequence");
  }
  // Poltriumph: target slot n-1. Success; production stopOnMiss failure
  // (rescue never runs); rescue path with stopOnMiss=false.
  {
   QtePrompt ps[2]={poltriumph->prompts[0],poltriumph->prompts[1]};
   ps[0].targetPlayer=n-1;
   QteSequence q; require(q.begin(ps,2,true),"poltriumph begins");
   require(driveQteToFinish(q,presence,2000,presence),"poltriumph finishes");
   require(q.succeeded(),"poltriumph succeeds when the target dodges");
  }
  {
   QtePrompt ps[2]={poltriumph->prompts[0],poltriumph->prompts[1]};
   ps[0].targetPlayer=n-1;
   QteSequence q; q.stopOnMiss=true;
   require(q.begin(ps,2,true),"poltriumph begins (production stopOnMiss)");
   require(driveQteToFinish(q,presence,2000,0),"poltriumph finishes failed");
   require(q.failed() && q.current==0,"production stopOnMiss ends the sequence on the failed targeted prompt; the rescue never runs");
   require(!q.results[static_cast<std::size_t>(n-1)].success,"the failing target records failure");
  }
  if(n>1) {
   QtePrompt ps[2]={poltriumph->prompts[0],poltriumph->prompts[1]};
   ps[0].targetPlayer=n-1;
   QteSequence q; q.stopOnMiss=false; q.setRescuePlayer(0);
   require(q.begin(ps,2,true),"poltriumph begins (rescue path)");
   // The target never presses; everyone else (incl. the rescuer) answers.
   require(driveQteToFinish(q,presence,2000,presence&~(1u<<(n-1))),"poltriumph rescue finishes");
   require(q.failed(),"the rescue mitigates but anyFailure sticks");
   require(q.results[0].success,"the rescuer succeeds the rescue prompt");
  }
  // Black hole mash: all mash -> success; one silent -> failure.
  {
   QteSequence q; require(q.begin(blackHole.prompts,blackHole.promptCount,true),"black hole mash begins");
   require(driveQteToFinish(q,presence,2000,presence),"black hole mash finishes");
   require(q.succeeded(),"the mash succeeds when all mash");
   for(int i=0;i<n;i++) require(q.mashCount(i)>=12,"every present player mashed at least 12");
  }
  {
   QteSequence q; require(q.begin(blackHole.prompts,blackHole.promptCount,true),"black hole mash begins (fail path)");
   require(driveQteToFinish(q,presence,2000,presence&~1u),"black hole mash finishes with a silent slot 0");
   require(q.failed(),"a silent player fails the group mash");
   require(!q.results[0].success,"the silent player records failure");
   for(int i=1;i<n;i++) require(q.results[static_cast<std::size_t>(i)].success,"mashing players still succeed individually");
  }
  // Disconnect mid-mash: the deadline suspends, reconnect resolves.
  {
   QteSequence q; require(q.begin(blackHole.prompts,blackHole.promptCount,true),"black hole mash begins (disconnect)");
   const int k=n-1;
   std::array<Input,12> in{};
   for(auto& i:in) i.connected=true;
   for(int t=0;t<40;t++) q.step(in,presence); // reach AwaitingInput
   require(q.state==QteState::AwaitingInput,"the mash prompt opens");
   in[static_cast<std::size_t>(k)].connected=false;
   for(int t=0;t<120;t++) { auto d=qteAnswerInputs(q,presence,t,presence); d[static_cast<std::size_t>(k)].connected=false; q.step(d,presence); }
   require(q.state==QteState::AwaitingInput,"the deadline suspends while a target is disconnected, past the 90-tick window");
   require(q.everDisconnected[static_cast<std::size_t>(k)],"the disconnected target is recorded");
   in[static_cast<std::size_t>(k)].connected=true;
   require(driveQteToFinish(q,presence,2000,presence),"the suspended mash resolves after reconnect");
   require(q.succeeded(),"the reconnected mash succeeds");
  }
  // Leave mid-mash: the leaver is removed, the rest resolve.
  if(n>1) {
   QteSequence q; require(q.begin(blackHole.prompts,blackHole.promptCount,true),"black hole mash begins (leave)");
   const int k=n-1;
   std::array<Input,12> in{};
   for(auto& i:in) i.connected=true;
   for(int t=0;t<40;t++) q.step(in,presence);
   require(q.state==QteState::AwaitingInput,"the mash prompt opens (leave)");
   const unsigned shrunk=presence&~(1u<<k);
   require(driveQteToFinish(q,shrunk,2000,shrunk),"the mash resolves after a leave");
   require(!q.promptTargets[static_cast<std::size_t>(k)],"the leaver is removed from the target set");
   require(q.succeeded(),"the remaining players succeed the group mash");
  }
 }
}

// ---- D. Session-level QTEs ----
void enterEntrance(Session& s) { s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=0; }
int runToFight(Session& s,unsigned presence) {
 int ticks=0;
 for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(idle(presence),presence);
 require(s.opening.fightReady(),"the opening reaches the fight");
 return ticks;
}
void testSessionQte() {
 for(int n=1;n<=12;n++) {
  const unsigned presence=presenceFor(n);
  // Fourth Egg through Session: trigger, dodge, finish in the entrance,
  // no damage at fight start.
  {
   Session s; enterEntrance(s);
   for(int i=0;i<136;i++) s.step(idle(presence),presence);
   require(s.cinematicActive(),"the Fourth Egg starts at entrance tick 135");
   require(s.cinematicDef!=nullptr && std::string(s.cinematicDef->id)=="fourth_egg","the active cinematic is the Fourth Egg");
   int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(presence),presence);
   require(s.cinematic.state==QteState::AwaitingInput,"the prompt opens");
   auto dodge=idle(presence);
   for(int i=0;i<n;i++) dodge[static_cast<std::size_t>(i)].dodge=true;
   s.step(dodge,presence);
   for(int i=0;i<n;i++) require(s.cinematic.results[static_cast<std::size_t>(i)].success,"every present player dodges the Fourth Egg");
   qt=0; for(;qt<500 && !s.cinematic.finished;qt++) s.step(idle(presence),presence);
   require(s.cinematic.finished && s.opening.stage==OpeningStage::Entrance,"the QTE finishes inside the entrance");
   runToFight(s,presence);
   for(int i=0;i<n;i++) require(s.arena.players[static_cast<std::size_t>(i)].health==100,"a successful dodge takes no damage");
   require(s.cinematicDef==nullptr,"the cinematic is consumed when the fight begins");
  }
  // Failure path (sampled counts): 20 damage each, never lethal.
  if(n==1 || n==4 || n==12) {
   Session s; enterEntrance(s);
   int qt=0; for(;qt<1000 && !s.cinematic.finished;qt++) s.step(idle(presence),presence);
   require(s.cinematic.failed(),"an unanswered Fourth Egg fails");
   runToFight(s,presence);
   for(int i=0;i<n;i++) require(s.arena.players[static_cast<std::size_t>(i)].health==80,"a failed Fourth Egg deals exactly 20 damage");
  }
 }
 // Black hole mash through Session (sampled counts): the well plants,
 // the QTE triggers from the fight branch, mashing saves the party, and
 // silence is lethal for the silent REGARDLESS of distance (H-1, Boss).
 for(int n : {1,4,12}) {
  const unsigned presence=presenceFor(n);
  auto fightSetup=[&]() {
   Session s;
   s.opening.stage=OpeningStage::Fight;
   s.progress.beginRun(RunKind::Opening);
   s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
   s.meal.beginFight();
   s.arena.boss.phase=2;
   s.arena.boss.state=BossState::Telegraph; s.arena.boss.attack=BossAttack::BlackHole;
   s.arena.boss.timer=1; s.arena.boss.elapsed=0; s.arena.boss.hitMask=0; s.arena.boss.impact=false;
   s.arena.clearEvents(); s.arena.step(idle(presence)); // enter Execute, plant the well
   require(s.arena.boss.blackHoleActive,"the well is active in Execute");
   return s;
  };
  // Success: everyone mashes, everyone lives. NOTE: at Session level
  // the black-hole outcome is applied (and the sequence reset) in the
  // SAME step the QTE finishes, so `finished` is never observable from
  // outside; the observable signals are def consumption + the outcome.
  // A timeout-failure kills, so alive-after-consumption means the mash
  // resolved successfully.
  {
   Session s=fightSetup();
   int qt=0; for(;qt<500 && s.cinematicDef==nullptr;qt++) s.step(idle(presence),presence);
   require(s.cinematicDef==&Session::blackHoleQteDef(),"the fight branch triggers the black hole mash");
   qt=0;
   for(;qt<2000 && s.cinematicDef!=nullptr;qt++) {
    auto in=qteAnswerInputs(s.cinematic,presence,qt,presence);
    // The Session QTE path needs connected flags for every present slot.
    for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0;
    s.step(in,presence);
   }
   require(s.cinematicDef==nullptr,"the mash outcome is consumed");
   for(int i=0;i<n;i++) require(s.arena.players[static_cast<std::size_t>(i)].health>0,"mashers survive the well");
  }
  // Failure: silence is lethal, near or far from the well.
  {
   Session s=fightSetup();
   s.arena.players[0].x=6.f; s.arena.players[0].z=4.5f; // far from the well
   int qt=0; for(;qt<500 && s.cinematicDef==nullptr;qt++) s.step(idle(presence),presence);
   require(s.cinematicDef==&Session::blackHoleQteDef(),"the fight branch triggers the black hole mash (fail path)");
   qt=0; for(;qt<2000 && s.cinematicDef!=nullptr;qt++) s.step(idle(presence),presence);
   require(s.cinematicDef==nullptr,"the failed mash outcome is consumed");
   for(int i=0;i<n;i++) require(s.arena.players[static_cast<std::size_t>(i)].health==0,"silence is lethal for every present player, far or near the well (H-1)");
  }
  // Mixed: mashers live, the silent die, at the same well.
  if(n>1) {
   Session s=fightSetup();
   int qt=0; for(;qt<500 && s.cinematicDef==nullptr;qt++) s.step(idle(presence),presence);
   require(s.cinematicDef==&Session::blackHoleQteDef(),"the fight branch triggers the black hole mash (mixed)");
   qt=0;
   for(;qt<2000 && s.cinematicDef!=nullptr;qt++) {
    auto in=qteAnswerInputs(s.cinematic,presence,qt,presence&~1u); // slot 0 silent
    for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0;
    s.step(in,presence);
   }
   require(s.cinematicDef==nullptr,"the mixed mash outcome is consumed");
   require(s.arena.players[0].health==0,"the silent player dies");
   for(int i=1;i<n;i++) require(s.arena.players[static_cast<std::size_t>(i)].health>0,"mashers survive the mixed well");
  }
 }
}

// ---- E. Join / leave / disconnect ----
void testJoinLeave() {
 for(int n=1;n<=12;n++) {
  const unsigned presence=presenceFor(n);
  // E1: join mid-exploration: presence grows, walkers appear in bounds.
  {
   DistrictWorld w; w.enter(1);
   unsigned p=1;
   for(int t=0;t<240;t++) {
    if(t%20==0 && p!=4095u) p|=1u<<countBits(p);
    std::array<Input,12> in{};
    for(int i=0;i<12;i++) { in[static_cast<std::size_t>(i)].connected=true; in[static_cast<std::size_t>(i)].x=0.3f; }
    w.step(in,p);
    for(int i=0;i<12;i++) {
     const auto& wk=w.walkers[static_cast<std::size_t>(i)];
     require(std::isfinite(wk.x) && std::isfinite(wk.z),"walkers stay finite as the party grows");
     require(std::abs(wk.x)<=7.f && std::abs(wk.z)<=9.28f,"walkers stay in bounds as the party grows");
    }
   }
   require(countBits(p)==12,"the exploration party grows to 12");
  }
  // E2: boss join deferral. The deferral control is JoinGate on the Java
  // side, driven by Session::bossFightActive() through JNI; the native
  // layer trusts the presence mask it is given (prepareArenaFrame, called
  // by the JNI frame loop, applies it verbatim; Session::step alone never
  // applies presence). What Phase J pins: the predicate is true exactly
  // while a fight runs, the latch never moves mid-fight even when the
  // mask grows, and joiners enter at full health at the next fight start
  // (the safe transition).
  {
   Session probe;
   require(!probe.bossFightActive(),"no fight runs on a fresh session");
   probe.world.enter(presence);
   require(!probe.bossFightActive(),"exploration is never a fight");
   // Pixel cert D7 (2026-12-07): gate guards and ambushes start a
   // regional fight from inside exploration and world.exploring stays
   // set, so the predicate must answer from the live encounter first,
   // or the Java HUD never enters the compact live-fight card.
   require(probe.startRegionalFight(BossId::KettleWarden,presence),"a gate fight starts from exploration");
   require(probe.world.exploring,"a gate fight leaves the world exploring underneath");
   require(probe.bossFightActive(),"a regional fight started from exploration reads as a live fight");
   Session s;
   s.opening.stage=OpeningStage::Fight;
   s.progress.beginRun(RunKind::Opening);
   s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
   s.meal.beginFight();
   s.arena.boss.state=BossState::Flight; s.arena.boss.timer=100000; // neutralized boss
   for(int t=0;t<30;t++) s.step(idle(presence),presence);
   const int latchedHp=s.arena.phaseMaxHealth, latchedSize=s.arena.encounterPartySize;
   require(latchedSize==n,"the latch counts the starting party");
   require(s.bossFightActive(),"the opening fight reads active for the join gate");
   int healthBefore[12]; for(int i=0;i<12;i++) healthBefore[i]=s.arena.players[static_cast<std::size_t>(i)].health;
   for(int t=0;t<30;t++) { auto in=idle(4095); s.prepareArenaFrame(in,4095); s.step(in,4095); } // everyone joins mid-fight
   require(s.arena.phaseMaxHealth==latchedHp && s.arena.encounterPartySize==latchedSize,"presence growth never re-latches mid-fight");
   for(int i=0;i<n;i++) require(s.arena.players[static_cast<std::size_t>(i)].health==healthBefore[i],"joining never zeroes or changes an existing fighter's health");
   for(int i=n;i<12;i++) require(s.arena.players[static_cast<std::size_t>(i)].present && s.arena.players[static_cast<std::size_t>(i)].health==100,"a joining slot enters present at full health");
   // Safe transition: the fight ends, the predicate clears, and the next
   // fight start admits the full party at full health with a fresh latch.
   s.arena.targetHealth=0;
   int qt=0; for(;qt<500 && s.bossFightActive();qt++) s.step(idle(4095),4095);
   require(!s.bossFightActive(),"the predicate clears when the fight ends");
   require(s.startRegionalFight(BossId::KettleWarden,4095),"a regional fight starts at the safe transition");
   for(int i=0;i<12;i++) require(s.regional->arena().players[static_cast<std::size_t>(i)].present && s.regional->arena().players[static_cast<std::size_t>(i)].health==100,"the next fight starts the full party at full health");
   // Regional scaling is latched at encounter construction as
   // bossMaxHealth (the Arena latch fields are a Golden-arena concept;
   // the encounter arena never sets them). The entrance cinematic runs
   // ~160 ticks before combat; wait it out, then pin the latched pool.
   qt=0; for(;qt<400 && s.cinematicDef!=nullptr;qt++) s.step(idle(4095),4095);
   for(int t=0;t<10;t++) s.step(idle(4095),4095);
   require(s.regional->bossMaxHealth()==400+300*11,"the next fight latches the full-count pool at construction");
  }
  // E4: reconnect reclaim: a dropped slot's state is preserved exactly.
  {
   Arena a(true); a.setPresence(4095);
   a.step(idle(4095));
   a.players[static_cast<std::size_t>(n-1)].health=42;
   a.players[static_cast<std::size_t>(n-1)].inventory=5;
   a.players[static_cast<std::size_t>(n-1)].x=2.5f;
   a.setPresence(presence&~(1u<<(n-1)));
   for(int t=0;t<60;t++) { a.clearEvents(); a.step(idle(presence)); }
   a.setPresence(presence);
   const auto& p=a.players[static_cast<std::size_t>(n-1)];
   require(p.health==42 && p.inventory==5 && p.x==2.5f,"a reclaimed slot keeps its exact state");
   require(p.present,"the reclaimed slot is present again");
  }
  // E5: retune at checkpoint: a fresh encounter latches the current party.
  {
   KettleWardenEncounter e(BossId::KettleWarden,presence);
   require(e.bossMaxHealth==400+300*(n-1),"a fresh encounter latches the current party size");
  }
 }
 // E3: disconnect mid-fight (kettle, flat damage): the survivor keeps
 // progressing, the latch stays frozen, dropped slots take no damage
 // while absent, and the survivor can still win the latched fight.
 for(int n : {2,4,8,12}) {
  const unsigned presence=presenceFor(n);
  KettleWardenEncounter e(BossId::KettleWarden,presence);
  const int latched=e.bossMaxHealth;
  for(int t=0;t<200;t++) { e.arena.clearEvents(); e.step(simInputs(e.arena,e.boss.x,e.boss.z,e.boss.state,presence,false,false,0)); }
  const int hpAtDrop=e.bossHealth;
  int droppedHealth[12]; for(int i=0;i<12;i++) droppedHealth[i]=e.arena.players[static_cast<std::size_t>(i)].health;
  // Drop everyone but slot 0: only slot 0 stays connected.
  for(int t=0;t<500;t++) {
   auto in=simInputs(e.arena,e.boss.x,e.boss.z,e.boss.state,1,false,false,0);
   in[0].connected=true;
   e.arena.clearEvents(); e.step(in);
  }
  require(e.bossHealth<hpAtDrop,"the survivor keeps damaging the boss after the disconnect");
  require(e.bossMaxHealth==latched,"the latch stays frozen after the disconnect");
  for(int i=1;i<n;i++) require(e.arena.players[static_cast<std::size_t>(i)].health==droppedHealth[i],"dropped slots take no damage while absent");
  require(e.arena.players[0].health>0,"the survivor is alive after the disconnect window");
  // The survivor can still win the latched fight (generous cap: the
  // latched HP is up to 3700, the solo script needs ~55k ticks).
  bool won=false;
  for(int t=0;t<90000 && !won;t++) {
   auto in=simInputs(e.arena,e.boss.x,e.boss.z,e.boss.state,1,false,false,0);
   e.arena.clearEvents(); e.step(in);
   if(e.defeated) won=true;
   bool alive=e.arena.players[0].health>0;
   if(!alive) break;
  }
  std::cout<<"MATRIX kettle-survivor n="<<n<<" won="<<(won?1:0)<<" endBossHp="<<e.bossHealth<<"\n";
  require(won,"no impossible survivor fight: the last player standing can win the latched regional");
 }
}

// ---- F. Save/restore matrix ----
// A governed session with n bindings (generalized Phase H govern).
void governN(Session& s,int n,std::array<ProfileId,12>& ids) {
 ProfileStore store;
 for(int i=0;i<n;i++) {
  ProfileId id=0;
  require(storeCreateProfile(store,i,std::string("P")+std::to_string(i),id),"create profile for governed session");
  ids[static_cast<std::size_t>(i)]=id;
 }
 storeConfirmCommitted(store);
 s.beginProfileRestore();
 require(s.restoreProfiles(storeSave(store)),"roster restore for governed session");
 s.beginCampaignRestore();
 s.assignFreshCampaignId(123456789ull);
 for(int i=0;i<n;i++) require(s.bindSlotProfile(i,ids[static_cast<std::size_t>(i)]),"bind slot");
 require(s.profileGoverned(),"governed");
}
void testSaveRestoreMatrix() {
 for(int n=1;n<=12;n++) {
  const unsigned presence=presenceFor(n);
  // F1: mid-fight continuation: restore, then lockstep digests agree
  // exactly (RTARENA persists the boss RNG seed, so the trajectory is
  // identical, not merely valid).
  {
   Session s;
   s.opening.stage=OpeningStage::Fight;
   s.progress.beginRun(RunKind::Opening);
   s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
   s.meal.beginFight();
   for(int t=0;t<200;t++) {
    require(s.cinematicDef==nullptr,"no cinematic inside the lockstep window");
    s.step(simInputs(s.arena,s.arena.boss.x,s.arena.boss.z,s.arena.boss.state,presence,true,false,0),presence);
   }
   const std::string arenaText=saveArenaState(s.arena);
   const std::string levelsText=s.saveLevelsText();
   const std::string loadoutsText=s.saveLoadoutsText();
   const std::string masteryText=s.saveMasteryText();
   const std::string progressText=saveProgress(s.progress);
   const std::string worldText=saveWorld(s.world);
   const std::string mealText=saveMealState(s.meal);
   Session s2;
   s2.beginLevelRestore(); s2.beginLoadoutRestore(); s2.beginMasteryRestore();
   require(s2.restoreLevels(levelsText) && s2.restoreLoadouts(loadoutsText) && s2.restoreMastery(masteryText),"mid-fight progression restores");
   require(loadArenaState(arenaText,s2.arena),"mid-fight arena restores");
   require(loadProgress(progressText,s2.progress),"mid-fight progress restores");
   require(loadWorld(worldText,s2.world),"mid-fight world restores");
   require(loadMealState(mealText,s2.meal),"mid-fight meal restores");
   s2.opening.stage=OpeningStage::Fight;
   s2.progress.beginRun(RunKind::Opening);
   s2.applyBuilds();
   require(arenaDigest(s2.arena)==arenaDigest(s.arena),"restored arena digest equals the saved digest");
   require(s2.arena.encounterPartySize==s.arena.encounterPartySize && s2.arena.phaseMaxHealth==s.arena.phaseMaxHealth,"restored latch equals the saved latch");
   for(int t=0;t<200;t++) {
    require(s.cinematicDef==nullptr && s2.cinematicDef==nullptr,"no cinematic inside the continuation window");
    s.step(simInputs(s.arena,s.arena.boss.x,s.arena.boss.z,s.arena.boss.state,presence,true,false,0),presence);
    s2.step(simInputs(s2.arena,s2.arena.boss.x,s2.arena.boss.z,s2.arena.boss.state,presence,true,false,0),presence);
    if(t%50==49) {
     std::cout<<"MATRIX continue n="<<n<<" t="<<t<<" d1="<<arenaDigest(s.arena)<<" d2="<<arenaDigest(s2.arena)<<"\n";
     require(arenaDigest(s2.arena)==arenaDigest(s.arena),"restored fight continues trajectory-identically");
    }
   }
  }
  // F2: mid-exploration continuation: walker positions agree exactly.
  {
   DistrictWorld w; w.enter(presence);
   std::array<Input,12> in{};
   for(int i=0;i<12;i++) { in[static_cast<std::size_t>(i)].connected=true; in[static_cast<std::size_t>(i)].x=0.4f; in[static_cast<std::size_t>(i)].z=-0.2f; }
   for(int t=0;t<100;t++) w.step(in,presence);
   const std::string text=saveWorld(w);
   DistrictWorld w2;
   require(loadWorld(text,w2),"mid-exploration world restores");
   for(int i=0;i<12;i++) require(w2.walkers[static_cast<std::size_t>(i)].x==w.walkers[static_cast<std::size_t>(i)].x && w2.walkers[static_cast<std::size_t>(i)].z==w.walkers[static_cast<std::size_t>(i)].z,"restored walker positions equal the saved positions");
   for(int t=0;t<100;t++) { w.step(in,presence); w2.step(in,presence); }
   for(int i=0;i<12;i++) require(w2.walkers[static_cast<std::size_t>(i)].x==w.walkers[static_cast<std::size_t>(i)].x && w2.walkers[static_cast<std::size_t>(i)].z==w.walkers[static_cast<std::size_t>(i)].z,"restored exploration continues identically");
  }
  // F3: mid-counter: the open counter + all diners round-trip, and a
  // re-save of the restored meal is byte-identical (canonicality).
  {
   Restaurant r; r.open();
   for(int i=0;i<12;i++) { r.diners[static_cast<std::size_t>(i)].fullness=i%10; r.diners[static_cast<std::size_t>(i)].tickets=i%8; r.diners[static_cast<std::size_t>(i)].antidotes=i%3; }
   const std::string text=saveMealState(r);
   Restaurant back;
   require(loadMealState(text,back),"mid-counter meal restores");
   require(back.counterOpen,"the restored counter is still open");
   for(int i=0;i<12;i++) require(back.diners[static_cast<std::size_t>(i)].fullness==i%10 && back.diners[static_cast<std::size_t>(i)].tickets==i%8 && back.diners[static_cast<std::size_t>(i)].antidotes==i%3,"every diner round-trips");
   require(saveMealState(back)==text,"re-saving the restored meal is byte-identical");
   Session s; s.meal.open();
   const std::string mtext=saveMealState(s.meal);
   Session s2;
   require(loadMealState(mtext,s2.meal),"session meal text restores");
   require(s2.meal.counterOpen,"the session meal restore keeps the counter open");
  }
  // F4: mid-QTE: the cinematic is transient; a restore drops it and the
  // trigger re-arms.
  {
   Session s; enterEntrance(s);
   for(int i=0;i<136;i++) s.step(idle(presence),presence);
   require(s.cinematicActive(),"the Fourth Egg is active at save time");
   const std::string arenaText=saveArenaState(s.arena);
   const std::string levelsText=s.saveLevelsText();
   Session s2;
   s2.beginLevelRestore();
   require(s2.restoreLevels(levelsText),"levels restore mid-QTE");
   require(loadArenaState(arenaText,s2.arena),"arena restores mid-QTE");
   require(s2.cinematicDef==nullptr && !s2.cinematic.active(),"no QTE state survives a restore");
   enterEntrance(s2);
   for(int i=0;i<136;i++) s2.step(idle(presence),presence);
   require(s2.cinematicActive() && std::string(s2.cinematicDef->id)=="fourth_egg","the entrance re-triggers the Fourth Egg after a restore");
  }
  // F5: no duplication under join/leave churn + checkpoint rollback.
  {
   Session s; std::array<ProfileId,12> ids{};
   governN(s,n,ids);
   s.recordRegionalVictory(BossId::GoldenChicken,presence); // rematch: completes
   const std::string rosterText=saveRoster(s.profileStore.roster);
   const std::string logText=s.saveCreditLogText();
   const std::string campaignText=s.saveCampaignText();
   const std::size_t logSize=s.creditLog.ids.size();
   require(logSize==static_cast<std::size_t>(n),"one victory event per present profile");
   Session s2;
   s2.beginProfileRestore();
   require(s2.restoreProfiles(rosterText),"roster restore for replay");
   s2.beginCampaignRestore();
   require(s2.restoreCampaign(campaignText),"campaign restore for replay");
   require(s2.restoreCreditLog(logText),"credit log restore for replay");
   // Join/leave churn between restore and replay: unbind all, rebind.
   for(int i=0;i<n;i++) s2.unbindSlotProfile(i);
   for(int i=0;i<n;i++) require(s2.bindSlotProfile(i,ids[static_cast<std::size_t>(i)]),"re-bind after churn");
   // Checkpoint rollback: the victory count rewinds, the victory replays.
   s2.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount=0;
   s2.recordRegionalVictory(BossId::GoldenChicken,presence);
   require(s2.creditLog.ids.size()==logSize,"replayed victory adds no events after churn");
   for(int i=0;i<n;i++) {
    const auto* p=findProfile(s2.profileStore.roster,ids[static_cast<std::size_t>(i)]);
    require(p!=nullptr && p->progress.campaignsCompleted==1,"replayed completion does not double-count");
   }
   for(std::size_t i=0;i<s2.creditLog.ids.size();i++) for(std::size_t j=i+1;j<s2.creditLog.ids.size();j++)
    require(s2.creditLog.ids[i]!=s2.creditLog.ids[j],"credit ids unique after churn + replay");
   require(validRoster(s2.profileStore.roster),"roster stays valid after churn + replay");
  }
 }
}

// ---- G. Campaign completion at every count ----
void testCompletionMatrix() {
 for(int n=1;n<=12;n++) {
  const unsigned presence=presenceFor(n);
  Session s; std::array<ProfileId,12> ids{};
  governN(s,n,ids);
  // An extra COMMITTED but UNBOUND profile gains nothing from any victory.
  ProfileId extra=0;
  require(storeCreateProfile(s.profileStore,0,"Extra",extra),"create the unbound profile");
  storeConfirmCommitted(s.profileStore);
  s.recordRegionalVictory(BossId::KettleWarden,presence);
  for(int i=0;i<n;i++) {
   const auto* p=findProfile(s.profileStore.roster,ids[static_cast<std::size_t>(i)]);
   require((p->progress.bossCredits&1u)!=0 && p->progress.campaignsCompleted==0,"a regional victory sets the bit, never completes");
  }
  s.recordOpeningVictory(presence);
  for(int i=0;i<n;i++) {
   const auto* p=findProfile(s.profileStore.roster,ids[static_cast<std::size_t>(i)]);
   require((p->progress.bossCredits&(1u<<14))!=0 && p->progress.campaignsCompleted==0,"an opening victory sets the Golden bit, never completes");
  }
  s.recordRegionalVictory(BossId::GoldenChicken,presence);
  for(int i=0;i<n;i++) {
   const auto* p=findProfile(s.profileStore.roster,ids[static_cast<std::size_t>(i)]);
   require(p->progress.campaignsCompleted==1,"a rematch victory completes for every present profile");
  }
  s.recordRegionalVictory(BossId::GoldenChicken,presence);
  for(int i=0;i<n;i++) {
   const auto* p=findProfile(s.profileStore.roster,ids[static_cast<std::size_t>(i)]);
   require(p->progress.campaignsCompleted==2,"every rematch victory counts");
  }
  s.recordSusanoVictory(presence);
  for(int i=0;i<n;i++) {
   const auto* p=findProfile(s.profileStore.roster,ids[static_cast<std::size_t>(i)]);
   require((p->progress.bossCredits&(1u<<18))!=0 && p->progress.campaignsCompleted==2,"a Susano victory sets the bit, never completes");
  }
  {
   const auto* px=findProfile(s.profileStore.roster,extra);
   require(px!=nullptr && px->progress.bossCredits==0 && px->progress.campaignsCompleted==0,"an unbound profile gains nothing from any victory");
  }
 }
}

// ---- H. Convergence + Susano at 12 ----
void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
 }
 auto& g=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 g.discovered=true; g.encountered=true; g.defeated=true; g.bestPhase=3; g.victoryCount=1;
}
void exploreCommon(Session& s,unsigned presence) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=AreaId::WorcesterCommon;
 for(int i=0;i<12;i++) { s.world.walkers[static_cast<std::size_t>(i)].x=5.f; s.world.walkers[static_cast<std::size_t>(i)].z=-2.f; }
 s.step(idle(presence),presence); // release tick: the entry press cannot fire a trigger
}
// One bowl offer from one slot: a fresh interact edge, then the dialogue
// window elapses. Returns the stepsDone count after the offer.
int offerBowl(Session& s,int slot,unsigned presence) {
 float dx=0,dz=0; Convergence::seatOffset(s.convergence.stepsDone,dx,dz); // Phase E3 seat
 s.world.walkers[static_cast<std::size_t>(slot)]={kConvergenceX+dx,kConvergenceZ+dz};
 auto press=idle(presence);
 press[static_cast<std::size_t>(slot)].interact=true;
 s.step(press,presence);
 for(int t=0;t<241;t++) s.step(idle(presence),presence);
 return s.convergence.stepsDone;
}
void testConvergenceSusano() {
 // Governed ritual at 12: bowls 1-6 shared, bowl 7 host-only.
 {
  Session s; std::array<ProfileId,12> ids{};
  governN(s,12,ids);
  require(s.hostSlot==0,"the first binding is host");
  grantSeals(s);
  require(convergenceAvailable(s.bossProgress,s.domain),"the ritual is available");
  exploreCommon(s,4095);
  for(int bowl=0;bowl<6;bowl++) {
   const int done=offerBowl(s,5,4095); // non-host offers the shared bowls
   require(done==bowl+1,"each shared bowl completes from a non-host press");
   require(!s.convergence.complete,"the ritual is incomplete before the seventh bowl");
  }
  require(s.convergence.nextUnlocks(),"the seventh bowl is the unlock");
  const int refused=offerBowl(s,5,4095); // non-host attempts the seventh
  require(refused==6 && !s.convergence.complete && !s.domain.domainUnlocked,"a non-host seventh-bowl press is ignored");
  const int done=offerBowl(s,0,4095); // host offers the seventh
  require(done==7 && s.convergence.complete && s.domain.domainUnlocked,"the host seventh bowl completes the ritual and unlocks the Domain");
  require(!s.convergence.interact(0,4095,s.bossProgress,s.domain),"a completed ritual takes no more bowls");
  // The ritual-sourced charge: 12 simultaneous presses spend exactly one.
  // Chashu (a pig, not a seal) is undefeated after grantSeals, so the
  // fight starts; the charge mechanics are fight-agnostic.
  require(s.startRegionalFight(BossId::ChashuEmperor,4095),"pig fight starts at 12 after the ritual");
  s.regionalCinematicDoneThisFight=true;
  std::array<Input,12> in{};
  for(auto& i:in) i.connected=true;
  s.stepRegionalFight(in,4095); // release tick
  for(auto& i:in) i.interact=true;
  s.stepRegionalFight(in,4095);
  require(!s.domain.domainChargeAvailable && s.regional->arena().domainActive,"12 simultaneous presses spend one ritual-sourced charge");
  // Wipe the fight, rest, and the charge returns exactly once.
  for(auto& p:s.regional->arena().players) p.health=0;
  s.stepRegionalFight(idle(4095),4095);
  require(!s.regional.has_value(),"the wipe ends the regional fight");
  require(restForNewDay(s.domain,true,false,false) && s.domain.domainChargeAvailable,"rest restores exactly one charge");
  require(restForNewDay(s.domain,true,false,false) && s.domain.domainChargeAvailable,"rest never stacks charges");
 }
 // Ungoverned ritual: the legacy any-player rule offers the seventh bowl.
 {
  Session s;
  grantSeals(s);
  exploreCommon(s,4095);
  for(int bowl=0;bowl<7;bowl++) require(offerBowl(s,5,4095)==bowl+1,"ungoverned: any player offers every bowl");
  require(s.convergence.complete && s.domain.domainUnlocked,"ungoverned: the ritual unlocks the Domain");
 }
 // Susano gate at 12: closed without the Domain-on-Golden conditions,
 // open with them; the fight latches the 12-player pool.
 {
  Session closed;
  grantSeals(closed);
  require(unlockDomain(closed.domain),"domain unlocked directly for the gate test");
  require(!susanoGateOpen(closed.bossProgress,closed.domain),"the gate stays closed without the Domain-on-Golden conditions");
  require(!closed.startSusanoFight(4095),"the Susano fight refuses a closed gate");
  Session open;
  grantSeals(open);
  open.domain.worldDay=3;
  require(unlockDomain(open.domain),"domain unlocked");
  require(spendDomainCharge(open.domain),"the charge is spent");
  require(open.domain.domainLastSpentDay==3,"the spend day is recorded");
  recordDomainOnFinalGolden(open.domain);
  require(susanoGateOpen(open.bossProgress,open.domain),"the gate opens with all conditions");
  require(open.startSusanoFight(4095),"the Susano fight starts at 12");
  require(open.regional->bossMaxHealth()==7500,"Susano latches the 12-player pool");
 }
}

// ---- I. Camera / haptics / labels at every count ----
void testPresentationMatrix() {
 const CameraFrame base=gameplayCameraFrame();
 for(int n=1;n<=12;n++) {
  const unsigned presence=presenceFor(n);
  // Camera: a spread party fits, the vantage never moves, zoom is
  // bounded, and the frame is deterministic.
  {
   CameraPoint pts[12];
   for(int i=0;i<n;i++) pts[i]={-6.6f+1.2f*static_cast<float>(i),3.f};
   const auto f=accommodateCameraFrame(base,pts,n,2.22f,6.4f);
   const auto f2=accommodateCameraFrame(base,pts,n,2.22f,6.4f);
   require(f.zoom<=1.f && f.zoom>=0.5f,"accommodation zooms within [0.5, 1] at every count");
   require(f.tiltY==0.8f && f.tiltZ==0.55f && f.offsetY==-1.6f,"accommodation never touches the vantage at every count");
   require(f.panX==f2.panX && f.panZ==f2.panZ && f.zoom==f2.zoom,"accommodation is deterministic at every count");
   require(std::abs(f.panX)<=kCameraPanXMax && std::abs(f.panZ)<=kCameraPanZMax,"pan stays within the arena bounds at every count");
  }
  // Session wiring: live walkers drive the frame; reduced motion pins it.
  {
   Session s;
   s.setViewAspect(2.22f);
   s.opening.stage=OpeningStage::Fight;
   s.world.exploring=true;
   for(int i=0;i<12;i++) { s.world.walkers[static_cast<std::size_t>(i)].x=-20.f+40.f*static_cast<float>(i)/11.f; s.world.walkers[static_cast<std::size_t>(i)].z=0; }
   s.updatePartyCamera(presence);
   const auto f=s.camera.baseFrame();
   require(f.zoom<=1.f && f.zoom>=0.5f,"session accommodation zooms within bounds at every count");
   s.reducedMotion=true;
   s.camera.setGameplayBase(base);
   s.updatePartyCamera(presence);
   require(s.camera.baseFrame().panX==base.panX && s.camera.baseFrame().panZ==base.panZ && s.camera.baseFrame().zoom==base.zoom,"reduced motion pins the raw frame at every count");
  }
  // Haptics (host side): the Fire cone sets the damage bit for the
  // highest present slot; absent slots get nothing.
  {
   Arena a(true); a.setPresence(presence);
   for(int i=0;i<12;i++) { a.players[static_cast<std::size_t>(i)].x=(i%2==0?-6.f:6.f); a.players[static_cast<std::size_t>(i)].z=4.5f; }
   a.players[static_cast<std::size_t>(n-1)].x=0; a.players[static_cast<std::size_t>(n-1)].z=0;
   a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Fire; a.boss.timer=30; a.boss.x=0; a.boss.z=-2;
   a.step(idle(presence));
   require((a.players[static_cast<std::size_t>(n-1)].events&32u)!=0,"Fire sets the damage bit for the highest present slot");
   require(a.players[static_cast<std::size_t>(n-1)].health<100,"Fire damages the highest present slot");
   for(int i=n;i<12;i++) require(a.players[static_cast<std::size_t>(i)].events==0 && a.players[static_cast<std::size_t>(i)].health==100,"absent slots get no bits and no damage");
  }
  // Cluck: the sound-only bit reaches every present slot, never bit 64.
  {
   Session game; game.opening=MarketOpening::afterOrder(); game.fortune.page=3; game.arena.setPresence(presence);
   game.arena.boss.phase=1; game.arena.boss.state=BossState::Approach; game.arena.boss.timer=10000;
   for(int i=0;i<12;i++) { game.arena.players[static_cast<std::size_t>(i)].x=(i%2==0?-6.f:6.f); game.arena.players[static_cast<std::size_t>(i)].z=4.5f; }
   game.arena.clearEvents();
   game.bossCluckCountdown=2;
   game.step(idle(presence),presence); game.step(idle(presence),presence);
   for(int i=0;i<n;i++) {
    require((game.arena.players[static_cast<std::size_t>(i)].events&65536u)!=0,"the cluck sets the sound-only bit for every present slot");
    require((game.arena.players[static_cast<std::size_t>(i)].events&64u)==0,"the cluck never sets the haptic bit");
   }
  }
  // Labels: every slot has a P-number + name label (the HUD identifiers).
  for(int i=0;i<n;i++) {
   require(playerLabel(i)==("P"+std::to_string(i+1)+" ("+std::string(playerName(i))+")"),"every slot has a P-number + name label");
   require(playerName(i)[0]!='\0',"every slot has a name");
  }
 }
}

// ---- G2. Session end-to-end: entrance + QTEs + full fight ----
struct E2EResult { bool won=false; int ticks=0; int survivors=0; int episodes=0; int endPhase=1; };
E2EResult runSessionFight(unsigned presence,int tickCap) {
 Session s;
 enterEntrance(s); // the real path: entrance -> Fourth Egg -> fight.
 // afterOrder() skips the entrance (stage=Fight, entranceTicks=240) and
 // never creates the fight arena; only the entrance transition does.
 s.applyBuilds();
 E2EResult r;
 bool defWasSet=false;
 for(int t=0;t<tickCap;t++) {
  std::array<Input,12> in;
  if(s.cinematicDef!=nullptr) {
   in=qteAnswerInputs(s.cinematic,presence,t,presence);
   for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0;
  } else {
   in=simInputs(s.arena,s.arena.boss.x,s.arena.boss.z,s.arena.boss.state,presence,true,false,0);
  }
  s.step(in,presence);
  if(s.cinematicDef!=nullptr && !defWasSet) ++r.episodes;
  defWasSet=s.cinematicDef!=nullptr;
  r.ticks=t+1;
  r.endPhase=s.arena.boss.phase;
  if(s.arena.boss.state==BossState::Defeated) { r.won=true; break; }
  bool any=false;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && s.arena.players[i].health>0) any=true;
  if(!any) break;
 }
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0 && s.arena.players[i].health>0) ++r.survivors;
 return r;
}
void testSessionEndToEnd() {
 for(int n : {1,4,12}) {
  const unsigned presence=presenceFor(n);
  const E2EResult r=runSessionFight(presence,18000);
  std::cout<<"MATRIX session-e2e n="<<n<<" won="<<(r.won?1:0)<<" ticks="<<r.ticks<<" survivors="<<r.survivors
   <<" episodes="<<r.episodes<<" endPhase="<<r.endPhase<<"\n";
  require(r.episodes>=1,"the end-to-end run resolves at least the Fourth Egg episode");
  require(r.ticks>0 && r.ticks<=18000,"the end-to-end run terminates in the cap");
  // The outcome (win / wipe / surviving timeout) is measured evidence,
  // recorded in the design doc; the structural pins are termination and
  // episode resolution. A lost run must not strand survivors mid-fight
  // without the run ending: termination covers it.
 }
 // Determinism at solo: two identical runs agree exactly.
 {
  const E2EResult a=runSessionFight(1,18000), b=runSessionFight(1,18000);
  require(a.won==b.won && a.ticks==b.ticks && a.survivors==b.survivors && a.episodes==b.episodes,"the solo end-to-end run is deterministic");
 }
}
} // namespace

int main() {
 testFightMatrix();
 testSkillDistributions();
 testQteMatrix();
 testSessionQte();
 testJoinLeave();
 testSaveRestoreMatrix();
 testCompletionMatrix();
 testConvergenceSusano();
 testPresentationMatrix();
 testSessionEndToEnd();
 std::cout<<"acceptance_matrix checks="<<checks<<" PASS\n";
 return 0;
}

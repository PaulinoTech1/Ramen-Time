// Batch G: charge-stack mechanic (Boss 2026-11-16 scaling; 2026-11-20 option A:
// confirm the stored-damage reading, hit-time placement). Two or three
// players charging together, touching, starting near the same time, standing
// still, deal 1.5x per egg at HIT time only; stored egg damage is unchanged
// (kMaxEggDamage=400 bounds stored damage). Plain `require` harness, same
// shape as lock_aim_tests.cpp. The 400 bound is STORED damage: a maxed
// stacked egg stores 362 and hits for 543.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/arena.h"
#include "../gameplay/boss_encounter.h"
#include "../gameplay/checkpoint.h"
#include "../gameplay/moves_tutorial.h"
#include "../gameplay/replay.h"
#include "../gameplay/session.h"
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"charge-stack assertion failed: "<<why<<'\n'; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle(unsigned mask) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(mask&(1u<<i))!=0; return in; }
Inputs chargeIn(unsigned mask,float mx=0,float mz=0,float ax=0,float az=-1) { Inputs in=idle(mask); for(unsigned i=0;i<12;i++) if((mask&(1u<<i))!=0) { in[i].charge=true; in[i].x=mx; in[i].z=mz; in[i].aimX=ax; in[i].aimZ=az; } return in; }
void stepN(Arena& a,const Inputs& in,int n) { for(int t=0;t<n;t++) a.step(in); }
void place(Arena& a,int slot,float x,float z) { a.players[static_cast<std::size_t>(slot)].x=x; a.players[static_cast<std::size_t>(slot)].z=z; }
void face(Arena& a,int slot,float fx,float fz) { a.players[static_cast<std::size_t>(slot)].facingX=fx; a.players[static_cast<std::size_t>(slot)].facingZ=fz; }
// Non-combat arena: no boss AI, no separation, no danger; the practice
// target at (0,-2) is hittable, so charge flow AND hit damage are both
// deterministic here. The flag is on unless a test says otherwise.
Arena practice(unsigned mask) { Arena a(false); a.setPresence(mask); a.stackEnabled=true; for(int i=0;i<12;i++) a.players[static_cast<std::size_t>(i)].inventory=8; a.targetHealth=1000; a.phaseMaxHealth=1000; return a; } // inventory 8 is the non-combat cap (validState rejects 12); phaseMaxHealth must cover targetHealth or save/load validation fails
Arena combat(unsigned mask) { Arena a(true); a.setPresence(mask); a.stackEnabled=true; for(int i=0;i<12;i++) a.players[static_cast<std::size_t>(i)].inventory=12; a.targetHealth=1000; a.phaseMaxHealth=1000; return a; }
const ArenaEgg* eggFor(const Arena& a,int owner) { for(const auto& e:a.eggs) if(e.active && e.owner==owner) return &e; return nullptr; }
// Release everyone in the mask (charge off, aim kept) and step once; the
// eggs released this tick are live in the arena afterwards.
void releaseAll(Arena& a,unsigned mask) { Inputs in=idle(mask); for(unsigned i=0;i<12;i++) if((mask&(1u<<i))!=0) { in[i].aimX=0; in[i].aimZ=-1; } a.step(in); }
// Charge the mask together for n ticks (all facing the practice target),
// then release; returns after the release tick.
void chargeAndRelease(Arena& a,unsigned mask,int n) { stepN(a,chargeIn(mask),n); releaseAll(a,mask); }
// Step until no egg is active (cap 200 ticks); the eggs have either hit
// the target or flown out.
void settle(Arena& a,const Inputs& in) { for(int t=0;t<200;t++) { bool any=false; for(const auto& e:a.eggs) if(e.active) any=true; if(!any) return; a.step(in); } }
// A manual egg placed ON the boss (combat arena) or in the encounter
// arena: it hits on the first stepped tick. Returns the health delta.
int manualHit(Arena& a,int dmg,bool stacked,bool fullCharge=false) {
 ArenaEgg e{}; e.x=0; e.z=-2; e.vx=0; e.vz=-1; e.age=0; e.owner=0; e.active=true; e.damage=dmg; e.stacked=stacked; e.fullCharge=fullCharge; e.targetHeight=.65f; e.travelTime=1;
 for(auto& s:a.eggs) if(!s.active) { s=e; break; }
 const int before=a.targetHealth; a.step(idle(15)); return before-a.targetHealth;
}
template<typename Enc>
int manualEncounterHit(Enc& enc,int dmg,bool stacked,bool fullCharge=false) {
 ArenaEgg e{}; e.x=0; e.z=-2; e.vx=0; e.vz=-1; e.age=0; e.owner=0; e.active=true; e.damage=dmg; e.stacked=stacked; e.fullCharge=fullCharge; e.targetHeight=.65f; e.travelTime=1;
 for(auto& s:enc.arena.eggs) if(!s.active) { s=e; break; }
 const int before=enc.bossHealth; enc.step(idle(15)); return before-enc.bossHealth;
}
// The maxed level-50 build from the design trace: Aged base 30 -> 37 (x125)
// -> 65 (eggPct 176) -> 81 (Tare x125) -> 97 (mastery x120) -> 111 (Dark
// Tare x115) -> 138 (Grand Emulsion x125) -> 158 (Heavy Noodle x115) ->
// 181 (Heavy Miso x115) -> 362 (Pressure Double x2). Stored damage 362.
BuildModifiers maxedBuild() { BuildModifiers b{}; b.eggDamagePercent=176; b.tareReduction=true; b.masteryChargedDamage=20; b.darkTare=true; b.grandEmulsion=true; b.heavyNoodle=true; b.heavyMiso=true; b.pressureDouble=true; return b; }

void soloPins() {
 // Tap / 30-tick / full / Aged-full, hand-computed, flag on and off.
 for(bool flag:{false,true}) {
  Arena a=practice(1); a.stackEnabled=flag; place(a,0,0,1); face(a,0,0,-1);
  Inputs fire=idle(1); fire[0].fire=true; fire[0].aimZ=-1; a.step(fire);
  const ArenaEgg* e=eggFor(a,0); require(e!=nullptr && e->damage==10 && !e->stacked,"solo tap stores 10, never stacked");
  settle(a,idle(1)); require(a.targetHealth==990,"solo tap hits for 10");
  Arena b=practice(1); b.stackEnabled=flag; place(b,0,0,1); face(b,0,0,-1);
  stepN(b,chargeIn(1),30); releaseAll(b,1); e=eggFor(b,0); require(e!=nullptr && e->damage==20 && !e->stacked,"solo 30-tick stores 20, never stacked");
  settle(b,idle(1)); require(b.targetHealth==980,"solo 30-tick hits for 20");
  Arena c=practice(1); c.stackEnabled=flag; place(c,0,0,1); face(c,0,0,-1);
  stepN(c,chargeIn(1),60); releaseAll(c,1); e=eggFor(c,0); require(e!=nullptr && e->damage==30 && e->fullCharge && !e->stacked,"solo full charge stores 30, never stacked");
  settle(c,idle(1)); require(c.targetHealth==970,"solo full charge hits for 30");
  Arena d=practice(1); d.stackEnabled=flag; d.soy[0]=Soy::Aged; place(d,0,0,1); face(d,0,0,-1);
  stepN(d,chargeIn(1),60); releaseAll(d,1); e=eggFor(d,0); require(e!=nullptr && e->damage==37 && !e->stacked,"solo Aged full charge stores 37, never stacked");
  settle(d,idle(1)); require(d.targetHealth==963,"solo Aged full charge hits for 37");
 }
 // Solo movement is bit-identical flag on vs off: a full-stick walk during
 // a 60-tick charge reaches the same position either way.
 {
  Arena on=practice(1),off=practice(1); off.stackEnabled=false;
  place(on,0,0,1); place(off,0,0,1);
  stepN(on,chargeIn(1,1,0),60); stepN(off,chargeIn(1,1,0),60);
  require(std::fabs(on.players[0].x-off.players[0].x)<1e-4f && std::fabs(on.players[0].z-off.players[0].z)<1e-4f,"solo movement identical flag on vs off");
  require(on.players[0].charging && off.players[0].charging,"solo charge survives movement either way");
 }
 // Convection solo: stored damage is identical flag on vs off (the exact
 // tick parity is an implementation detail; the identity is the pin).
 {
  Arena on=practice(1),off=practice(1); off.stackEnabled=false;
  on.soy[0]=Soy::Convection; off.soy[0]=Soy::Convection;
  place(on,0,0,1); place(off,0,0,1);
  stepN(on,chargeIn(1),30); stepN(off,chargeIn(1),30); releaseAll(on,1); releaseAll(off,1);
  const ArenaEgg* eo=eggFor(on,0); const ArenaEgg* ef=eggFor(off,0);
  require(eo!=nullptr && ef!=nullptr && eo->damage==ef->damage && eo->damage>20,"Convection solo stored damage identical flag on vs off, above the plain 20");
 }
 // Maxed build solo: stored 362 flag off and on; stacked hit 543 needs a
 // partner (pinned in releaseDamage), the solo hit is 362 either way.
 for(bool flag:{false,true}) {
  Arena a=practice(1); a.stackEnabled=flag; a.build[0]=maxedBuild(); a.soy[0]=Soy::Aged; place(a,0,0,1); face(a,0,0,-1);
  stepN(a,chargeIn(1),60); releaseAll(a,1);
  const ArenaEgg* e=eggFor(a,0); require(e!=nullptr && e->damage==362 && !e->stacked,"maxed solo full charge stores 362, never stacked");
  settle(a,idle(1)); require(a.targetHealth==638,"maxed solo full charge hits for 362");
  require(a.players[0].inventory==6,"Pressure Double consumes 2 eggs on a full-charge throw (8 - 2)");
 }
}

void formation() {
 // Touching boundary: 0.99 in, 1.0 in (d2 <= 1.0), 1.01 out; 0.64 (the
 // separation floor) in; 0.0 overlap in. Flags only, not hits.
 for(float d:{0.99f,1.0f,0.64f,0.0f}) {
  Arena a=practice(3); place(a,0,0,0); place(a,1,d,0);
  chargeAndRelease(a,3,10);
  const ArenaEgg* e0=eggFor(a,0); const ArenaEgg* e1=eggFor(a,1);
  require(e0!=nullptr && e1!=nullptr && e0->stacked && e1->stacked,"touching pair stacks");
 }
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,1.01f,0);
  chargeAndRelease(a,3,10);
  const ArenaEgg* e0=eggFor(a,0); const ArenaEgg* e1=eggFor(a,1);
  require(e0!=nullptr && e1!=nullptr && !e0->stacked && !e1->stacked,"1.01 apart does not stack");
 }
 // Clique, not chain: A-B 0.8, B-C 0.8, A-C 1.6 -> A+B stack, C solos.
 {
  Arena a=practice(7); place(a,0,0,0); place(a,1,0.8f,0); place(a,2,1.6f,0);
  chargeAndRelease(a,7,10);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked && !eggFor(a,2)->stacked,"chain A-B-C stacks only the touching pair");
 }
 // Equilateral 0.8: all three pairwise within 1.0 -> a 3-stack.
 {
  Arena a=practice(7); place(a,0,0,0); place(a,1,0.8f,0); place(a,2,0.4f,0.69f);
  chargeAndRelease(a,7,10);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked && eggFor(a,2)->stacked,"equilateral triple stacks all three");
 }
 // Start window, measured from the SEED: +0/+29/+30 in, +31 out. The
 // late joiner stays CONNECTED but idle until joining: a disconnected
 // slot latches chargeBlocked (cancelActions), and only a charge-false
 // tick clears it, so a join straight out of a disconnect never starts.
 for(int delta:{0,29,30}) {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  Inputs solo=idle(3); solo[0].charge=true; solo[0].aimZ=-1; stepN(a,solo,delta);
  stepN(a,chargeIn(3),2); releaseAll(a,3);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"start window accepts the late joiner");
 }
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  Inputs solo=idle(3); solo[0].charge=true; solo[0].aimZ=-1; stepN(a,solo,31);
  stepN(a,chargeIn(3),2); releaseAll(a,3);
  require(!eggFor(a,0)->stacked && !eggFor(a,1)->stacked,"start window rejects +31");
 }
 // Third measured from the seed, not the previous member: P0 t=1, P1
 // t=30 (+29), P2 t=32 (+31 from the seed, +2 from P1) -> P0+P1 stack.
 {
  Arena a=practice(7); place(a,0,0,0); place(a,1,0.8f,0); place(a,2,0.4f,0.69f);
  Inputs solo=idle(7); solo[0].charge=true; solo[0].aimZ=-1; stepN(a,solo,29);
  Inputs pair=idle(7); pair[0].charge=true; pair[1].charge=true; pair[0].aimZ=-1; pair[1].aimZ=-1; stepN(a,pair,2);
  stepN(a,chargeIn(7),3); releaseAll(a,7);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked && !eggFor(a,2)->stacked,"third member measured from the seed, not the previous member");
 }
 // Slot tiebreak: four chargers in a tight 0.7 square, all starting on
 // tick 1: the first three slots form the stack, the fourth solos.
 {
  Arena a=practice(15); place(a,0,0,0); place(a,1,0.7f,0); place(a,2,0,0.7f); place(a,3,0.7f,0.7f);
  chargeAndRelease(a,15,10);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked && eggFor(a,2)->stacked && !eggFor(a,3)->stacked,"fourth charger in a tight cluster solos (slot order breaks the tie)");
 }
 // Two disjoint pairs: A-B and C-D stack independently.
 {
  Arena a=practice(15); place(a,0,0,0); place(a,1,0.8f,0); place(a,2,1.6f,0); place(a,3,2.4f,0);
  chargeAndRelease(a,15,10);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked && eggFor(a,2)->stacked && eggFor(a,3)->stacked,"two disjoint pairs stack independently");
 }
 // Twelve players: four tight triples, all stacked.
 {
  Arena a=practice(4095);
  for(int k=0;k<4;k++) for(int j=0;j<3;j++) place(a,k*3+j,-4.5f+3.f*k-0.35f+0.35f*j,0);
  chargeAndRelease(a,4095,10);
  for(int i=0;i<12;i++) require(eggFor(a,i)!=nullptr && eggFor(a,i)->stacked,"twelve-player four-triple formation stacks");
 }
 // Bystanders never consume a slot: a present non-charger, a downed
 // player, and a disconnected player in the radius change nothing.
 {
  Arena a=practice(7); place(a,0,0,0); place(a,1,0.8f,0); place(a,2,0.4f,0);
  chargeAndRelease(a,3,10);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"a present non-charging bystander does not break the stack");
  Arena b=practice(7); place(b,0,0,0); place(b,1,0.8f,0); place(b,2,0.4f,0); b.players[2].health=0;
  chargeAndRelease(b,3,10);
  require(eggFor(b,0)->stacked && eggFor(b,1)->stacked,"a downed bystander does not break the stack");
  Arena c=practice(7); place(c,0,0,0); place(c,1,0.8f,0); place(c,2,0.4f,0);
  Inputs in=chargeIn(3); in[2].connected=false; stepN(c,in,10); releaseAll(c,3);
  require(eggFor(c,0)->stacked && eggFor(c,1)->stacked,"a disconnected bystander does not break the stack");
 }
 // Mixed starts: Convection + plain starting together group, and each egg
 // carries its OWN damage (1.5x applies per egg, not per group).
 {
  Arena a=practice(3); a.soy[1]=Soy::Convection; place(a,0,0,1); place(a,1,0.8f,1);
  stepN(a,chargeIn(3),30); releaseAll(a,3);
  const ArenaEgg* e0=eggFor(a,0); const ArenaEgg* e1=eggFor(a,1);
  require(e0!=nullptr && e1!=nullptr && e0->stacked && e1->stacked && e0->damage==20 && e1->damage>20,"mixed Convection/plain starters group with per-egg damage");
  const int expected=1000-(e0->damage+e1->damage)*3/2; settle(a,idle(3));
  require(a.targetHealth==expected,"mixed starters hit for 1.5x each own damage");
 }
 // Guard-deferred release: the guarded member keeps the charge; the
 // partner's release is still stacked (group at tick start); the guarded
 // member's later release solos.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),10);
  Inputs rel=idle(3); rel[0].aimZ=-1; rel[1].guard=true; rel[1].aimZ=-1; a.step(rel);
  require(a.players[1].charging,"a guarded release is deferred, the charge is kept");
  require(eggFor(a,0)!=nullptr && eggFor(a,0)->stacked,"the partner's release is stacked at tick start");
  Inputs rel2=idle(3); rel2[1].aimZ=-1; a.step(rel2);
  const ArenaEgg* e1=eggFor(a,1);
  require(e1!=nullptr && !e1->stacked,"the deferred member releases solo once the group is gone");
 }
 // Static: the start edge is the charge press, not the instant-charge
 // set. A Static player with chargeTicks already 60 who presses charge
 // at the same tick as a partner groups; one who never presses never joins.
 {
  Arena a=practice(3); a.soy[1]=Soy::Static; a.players[1].chargeTicks=60; place(a,0,0,0); place(a,1,0.8f,0);
  chargeAndRelease(a,3,10);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"a Static player pressing charge at the same tick groups");
  Arena b=practice(3); b.soy[1]=Soy::Static; b.players[1].chargeTicks=60; place(b,0,0,0); place(b,1,0.8f,0);
  stepN(b,chargeIn(1),10); releaseAll(b,1);
  require(!eggFor(b,0)->stacked,"a Static player who never presses charge never joins");
 }
}

void standStill() {
 // A nudge drops the member and LATCHES: stopping afterwards does not
 // rejoin, and the charge itself keeps growing (solo damage, not cancelled).
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),10);
  Inputs nudge=chargeIn(3); nudge[1].x=1; a.step(nudge);
  stepN(a,chargeIn(3),10); releaseAll(a,3);
  const ArenaEgg* e0=eggFor(a,0); const ArenaEgg* e1=eggFor(a,1);
  require(e0!=nullptr && e1!=nullptr && !e0->stacked && !e1->stacked,"a nudge drops the member and the latch holds after stopping");
  require(e1->damage==17,"the nudged member's charge kept growing (21 ticks -> 17)");
 }
 // 0.09 per axis is still; 0.10 is moving. Diagonal (0.09,0.09) is still.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3,0.09f,0),10); releaseAll(a,3);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"0.09 stick input is still");
  Arena b=practice(3); place(b,0,0,0); place(b,1,0.8f,0);
  stepN(b,chargeIn(3,0.1f,0),10); releaseAll(b,3);
  require(!eggFor(b,0)->stacked && !eggFor(b,1)->stacked,"0.10 stick input is moving");
  Arena c=practice(3); place(c,0,0,0); place(c,1,0.8f,0);
  stepN(c,chargeIn(3,0.09f,0.09f),10); releaseAll(c,3);
  require(eggFor(c,0)->stacked && eggFor(c,1)->stacked,"diagonal 0.09/0.09 is still");
 }
 // Aim stick never breaks a stack; L2 centered never breaks one; L2 plus
 // a move stick does (the move stick is what the latch reads).
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  Inputs in=chargeIn(3); in[1].aimX=1; in[1].aimZ=0; stepN(a,in,10); releaseAll(a,3);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"an aim stick alone never breaks a stack");
  Arena b=practice(3); place(b,0,0,0); place(b,1,0.8f,0);
  Inputs l2=chargeIn(3); l2[1].aimHold=true; stepN(b,l2,10); releaseAll(b,3);
  require(eggFor(b,0)->stacked && eggFor(b,1)->stacked,"L2 held with a centered move stick never breaks a stack");
  Arena c=practice(3); place(c,0,0,0); place(c,1,0.8f,0);
  Inputs l2m=chargeIn(3); l2m[1].aimHold=true; l2m[1].x=1; stepN(c,l2m,10); releaseAll(c,3);
  require(!eggFor(c,0)->stacked && !eggFor(c,1)->stacked,"L2 plus a move stick breaks the stack");
 }
 // Dodge: non-Harmony cancels the charge outright; Harmony keeps the
 // charge but latches the member out of the stack (bonus-only break).
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),5);
  Inputs dodge=chargeIn(3); dodge[1].dodge=true; a.step(dodge);
  require(!a.players[1].charging,"a non-Harmony dodge cancels the charge");
  stepN(a,chargeIn(1),5); releaseAll(a,1);
  require(!eggFor(a,0)->stacked,"the survivor of a non-Harmony dodge releases solo");
  Arena b=practice(3); b.soy[1]=Soy::Harmony; place(b,0,0,0); place(b,1,0.8f,0);
  stepN(b,chargeIn(3),5);
  Inputs hdodge=chargeIn(3); hdodge[1].dodge=true; hdodge[1].z=1; b.step(hdodge); // dodge AWAY from the target, so the later egg stays in flight when read
  require(b.players[1].charging && b.stackBroken[1],"a Harmony dodge keeps the charge but latches the member out");
  stepN(b,chargeIn(3),12); // the dodge window (0.18 s) must expire before the release branch can fire
  Inputs rel=idle(3); rel[0].aimZ=-1; rel[1].aimZ=-1; b.step(rel);
  require(eggFor(b,0)!=nullptr && !eggFor(b,0)->stacked && eggFor(b,1)!=nullptr && !eggFor(b,1)->stacked,"after a Harmony dodge both members release solo");
 }
 // Separation moves bodies without input and never breaks a stack: two
 // players 0.5 apart are pushed to the 0.64 floor and still stack.
 {
  Arena a=combat(3); place(a,0,0,1); place(a,1,0.5f,1);
  stepN(a,chargeIn(3),10); releaseAll(a,3);
  const float dx=a.players[1].x-a.players[0].x,dz=a.players[1].z-a.players[0].z;
  require(std::fabs(std::sqrt(dx*dx+dz*dz)-0.64f)<0.01f,"separation pushed the pair to the 0.64 floor");
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"separation movement without input never breaks a stack");
 }
 // Black-hole pull moves bodies without input and never breaks a stack.
 {
  Arena a=combat(3); place(a,0,0,0); place(a,1,0.8f,0);
  a.boss.blackHoleActive=true; a.boss.blackHoleX=0; a.boss.blackHoleZ=-2;
  stepN(a,chargeIn(3),10); releaseAll(a,3);
  require(a.boss.blackHoleActive,"the black hole stayed active through the charge");
  require(a.players[0].z<-0.3f && a.players[1].z<-0.3f,"the black hole pulled both members toward it");
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"black-hole movement without input never breaks a stack");
 }
 // A charge STARTED while walking never joins, even if the player stops
 // right after: the latch fires on the start tick.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  Inputs walk=chargeIn(3); walk[1].x=1; a.step(walk);
  stepN(a,chargeIn(3),10); releaseAll(a,3);
  require(!eggFor(a,0)->stacked && !eggFor(a,1)->stacked,"a charge started while walking never joins");
 }
}

void releaseDamage() {
 // Per-egg own damage: plain full (30 -> 45) + Aged full (37 -> 55).
 {
  Arena a=practice(3); a.soy[1]=Soy::Aged; place(a,0,0,1); place(a,1,0.8f,1);
  stepN(a,chargeIn(3),60); releaseAll(a,3);
  const ArenaEgg* e0=eggFor(a,0); const ArenaEgg* e1=eggFor(a,1);
  require(e0!=nullptr && e1!=nullptr && e0->stacked && e1->stacked && e0->damage==30 && e1->damage==37,"each egg stores its own build damage");
  settle(a,idle(3)); require(a.targetHealth==900,"each egg hits for 1.5x its own damage (45 + 55)");
 }
 // Maxed build in a stack: stored 362 (unchanged), hit 543; the plain
 // partner stores 30 and hits 45. Total 588.
 {
  Arena a=practice(3); a.build[0]=maxedBuild(); a.soy[0]=Soy::Aged; place(a,0,0,1); place(a,1,0.8f,1);
  stepN(a,chargeIn(3),60); releaseAll(a,3);
  const ArenaEgg* e0=eggFor(a,0); const ArenaEgg* e1=eggFor(a,1);
  require(e0!=nullptr && e1!=nullptr && e0->stacked && e1->stacked && e0->damage==362 && e1->damage==30,"a maxed stacked egg still stores 362");
  settle(a,idle(3)); require(a.targetHealth==412,"a maxed stacked egg hits for 543, partner for 45");
 }
 // Flat bonuses are NOT multiplied: stacked 30 -> 45 + 18 flats = 63;
 // unstacked 30 -> 30 + 18 = 48.
 for(bool stacked:{true,false}) {
  Arena a=combat(1); a.build[0].spicyMiso=true; a.build[0].thunderingShoyu=true; a.build[0].garlicMark=true; a.soy[0]=Soy::OpenBroth; a.garlicMarkTicks=180; place(a,0,0,1);
  const int delta=manualHit(a,30,stacked,true);
  require(delta==(stacked?63:48),"flat bonuses stay unmultiplied under the stack");
 }
 // Boss windows, stack-then-boss: stacked 30 -> 45 -> window 45*3/2 = 67.
 // Odd damage 11 -> 16 -> 24. Direct window math first, then the hit site.
 {
  ChashuEmperor ch; ch.heat=3; require(ch.eggDamageTaken(30,false)==45 && ch.eggDamageTaken(11,false)==16,"Chashu Overheat window is +50%");
  TonkotsuTitan to; to.emulsion=EmulsionState::Separating; require(to.eggDamageTaken(30,false)==45 && to.eggDamageTaken(11,false)==16,"Tonkotsu Separating window is +50%");
  TruffleTyrant tr; tr.state=BossState::Execute; tr.attack=TruffleAttack::CriticsRejection; tr.judgment=CriticsJudgment::Approval; require(tr.eggDamageTaken(30,false)==45 && tr.eggDamageTaken(11,false)==16,"Truffle Approval window is +50%");
  ChashuEmperorEncounter ce(BossId::ChashuEmperor,1u); ce.boss.heat=3;
  require(manualEncounterHit(ce,30,true)==67,"Chashu stacked egg through the Overheat window deals 67");
  ChashuEmperorEncounter ce2(BossId::ChashuEmperor,1u); ce2.boss.heat=3;
  require(manualEncounterHit(ce2,11,true)==24,"Chashu stacked odd egg through the window deals 24");
  TonkotsuTitanEncounter te(BossId::TonkotsuTitan,1u); te.boss.emulsion=EmulsionState::Separating; te.boss.separatingTicks=240; // Separating always carries the 240-tick countdown in game; 0 ticks out on the first step
  require(manualEncounterHit(te,30,true)==67,"Tonkotsu stacked egg through the Separating window deals 67");
  TruffleTyrantEncounter tre(BossId::TruffleTyrant,1u); tre.boss.state=BossState::Execute; tre.boss.attack=TruffleAttack::CriticsRejection; tre.boss.judgment=CriticsJudgment::Approval; tre.boss.elapsed=0;
  require(manualEncounterHit(tre,30,true)==67,"Truffle stacked egg through the Approval window deals 67");
 }
 // Identity spot-checks: every other boss takes the stacked damage
 // unchanged (no window). Golden rematch through the hit site too.
 {
  require(KettleWarden().eggDamageTaken(11,false)==11,"Kettle takes stacked damage unchanged");
  require(CensusHen().eggDamageTaken(11,false)==11,"Census takes stacked damage unchanged");
  require(Glassbeak().eggDamageTaken(11,false)==11,"Glassbeak takes stacked damage unchanged");
  require(RailConductor().eggDamageTaken(11,false)==11,"Rail Conductor takes stacked damage unchanged");
  require(BrineMatriarch().eggDamageTaken(11,false)==11,"Brine Matriarch takes stacked damage unchanged");
  require(ChalkComb().eggDamageTaken(11,false)==11,"Chalk Comb takes stacked damage unchanged");
  require(LatticeBantam().eggDamageTaken(11,false)==11,"Lattice Bantam takes stacked damage unchanged");
  require(BlizzardBroody().eggDamageTaken(11,false)==11,"Blizzard Broody takes stacked damage unchanged");
  require(OrchardHen().eggDamageTaken(11,false)==11,"Orchard Hen takes stacked damage unchanged");
  require(ChimneyRooster().eggDamageTaken(11,false)==11,"Chimney Rooster takes stacked damage unchanged");
  require(Bellringer().eggDamageTaken(11,false)==11,"Bellringer takes stacked damage unchanged");
  require(ArchivistChick().eggDamageTaken(11,false)==11,"Archivist Chick takes stacked damage unchanged");
  require(BrothBroker().eggDamageTaken(11,false)==11,"Broth Broker takes stacked damage unchanged");
  require(LanternFowl().eggDamageTaken(11,false)==11,"Lantern Fowl takes stacked damage unchanged");
  require(GoldenChicken().eggDamageTaken(11,false)==11,"Golden Chicken takes stacked damage unchanged");
  require(SusanoChicken().eggDamageTaken(11,false)==11,"Susano Chicken takes stacked damage unchanged");
  GoldenChickenEncounter ge(BossId::GoldenChicken,1u);
  require(manualEncounterHit(ge,30,true)==45,"Golden rematch stacked egg deals 45, no window");
 }
 // Ricochet, two phases (the ricochet-434 clamp, teach batch): (a) a
 // maxed stacked egg bounces to 400, not 434, and stays stacked; (b) a
 // manual stacked egg at 400 hits for 600. Stored damage is capped at
 // kMaxEggDamage; the hit-time 1.5x still applies on top.
 {
  // Two players (a stack needs a partner): player 0 maxed, player 1
  // plain; both face +x so the eggs fly to the wall, away from the boss.
  Arena a=combat(3); a.build[0]=maxedBuild(); a.build[0].ricochet=true; a.build[0].masteryRicochetDamage=20; a.soy[0]=Soy::Aged; place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3,0,0,1,0),60);
  Inputs rel=idle(3); rel[0].aimX=1; rel[1].aimX=1; a.step(rel); // release keeping the +x aim
  const ArenaEgg* e=eggFor(a,0); require(e!=nullptr && e->damage==362 && e->stacked,"maxed stacked egg leaves at 362");
  stepN(a,idle(1),40);
  e=eggFor(a,0); require(e!=nullptr && e->bounced && e->damage==400 && e->stacked,"a maxed stacked egg ricochets to 400 (clamped) and stays stacked");
  Arena b=combat(1);
  require(manualHit(b,400,true)==600,"a stacked egg at 400 hits for 600");
 }
 // Pressure Double: a stacked full-charge throw consumes 2 eggs, stores
 // the doubled damage, and hits for 1.5x the doubled value.
 {
  Arena a=practice(3); a.build[0].pressureDouble=true; a.build[1].pressureDouble=true; place(a,0,0,1); place(a,1,0.8f,1);
  stepN(a,chargeIn(3),60); releaseAll(a,3);
  const ArenaEgg* e0=eggFor(a,0); const ArenaEgg* e1=eggFor(a,1);
  require(e0!=nullptr && e1!=nullptr && e0->stacked && e1->stacked && e0->damage==60 && e1->damage==60,"Pressure Double stacked eggs store 60");
  require(a.players[0].inventory==6 && a.players[1].inventory==6,"Pressure Double consumed 2 eggs each (8 - 2)");
  settle(a,idle(3)); require(a.targetHealth==820,"Pressure Double stacked eggs hit for 90 each");
 }
 // Opening transition clears in-flight stacked eggs; a regional
 // transition preserves them.
 {
  Arena a=combat(3); a.finalPhase=2; a.targetHealth=10; a.boss.phase=1;
  ArenaEgg e0{}; e0.x=0; e0.z=-1.5f; e0.vx=0; e0.vz=-1; e0.owner=0; e0.active=true; e0.damage=10; e0.stacked=true; e0.targetHeight=.65f; e0.travelTime=1;
  ArenaEgg e1{}; e1.x=0; e1.z=3; e1.vx=0; e1.vz=-1; e1.owner=1; e1.active=true; e1.damage=10; e1.stacked=true; e1.targetHeight=.65f; e1.travelTime=1;
  a.eggs[0]=e0; a.eggs[1]=e1; a.step(idle(3));
  require(a.boss.state==BossState::Transition,"the opening transition fired");
  require(!a.eggs[1].active,"the opening transition clears in-flight stacked eggs");
  GoldenChickenEncounter ge(BossId::GoldenChicken,3u);
  ge.bossHealth=ge.bossMaxHealth*2/3+5;
  ArenaEgg g0{}; g0.x=0; g0.z=-1.5f; g0.vx=0; g0.vz=-1; g0.owner=0; g0.active=true; g0.damage=10; g0.stacked=true; g0.targetHeight=.65f; g0.travelTime=1;
  ArenaEgg g1{}; g1.x=0; g1.z=3; g1.vx=0; g1.vz=-1; g1.owner=1; g1.active=true; g1.damage=10; g1.stacked=true; g1.targetHeight=.65f; g1.travelTime=1;
  ge.arena.eggs[0]=g0; ge.arena.eggs[1]=g1; ge.step(idle(3));
  require(ge.boss.state==BossState::Transition,"the regional transition fired");
  require(ge.arena.eggs[1].active,"the regional transition preserves in-flight stacked eggs");
 }
}

void interruption() {
 // A 600-tick pause is no step at all: the window cannot expire while
 // the sim is frozen, so the stack survives it intact.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),10); /* 600 ticks pass with no step: frozen */ stepN(a,chargeIn(3),10); releaseAll(a,3);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"a frozen pause mid-stack leaves the stack intact");
 }
 // Disconnect mid-charge drops the member (cancelActions clears the
 // start tick); the survivor releases solo. (QTE freeze is the same
 // mechanism as the pause: no Arena::step runs, so no dedicated test.)
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),5);
  Inputs drop=chargeIn(3); drop[1].connected=false; a.step(drop);
  require(!a.players[1].charging && a.chargeStartTick[1]==0,"a disconnect mid-charge cancels the charge and clears the start tick");
  stepN(a,chargeIn(1),5); releaseAll(a,1);
  require(!eggFor(a,0)->stacked,"the survivor of a disconnect releases solo");
 }
 // Reconnect and re-press WITHIN the window re-forms the stack (the new
 // charge starts a new start tick; chargeBlocked clears on the
 // charge-false tick, which the re-press sequence includes).
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),4);
  Inputs drop=chargeIn(3); drop[1].connected=false; a.step(drop); // tick 5: dropped
  Inputs rel=chargeIn(3); rel[1].connected=true; rel[1].charge=false; a.step(rel); // tick 6: reconnected, button released
  stepN(a,chargeIn(3),5); releaseAll(a,3); // ticks 7-11: re-pressed, tick 12: release
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"a reconnect within the window re-forms the stack");
 }
 // Reconnect and re-press AFTER the window solos: the new start tick is
 // 32, thirty-one ticks after the survivor's tick-1 start.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),4);
  Inputs drop=chargeIn(3); drop[1].connected=false; a.step(drop); // tick 5: dropped
  Inputs idle3=idle(3); idle3[0].charge=true; idle3[0].aimZ=-1; stepN(a,idle3,25); // ticks 6-30: survivor holds alone
  Inputs rel=idle(3); rel[0].charge=true; rel[0].aimZ=-1; rel[1].connected=true; a.step(rel); // tick 31: reconnected, button released
  stepN(a,chargeIn(3),3); releaseAll(a,3); // ticks 32-34: re-pressed, tick 35: release
  require(!eggFor(a,0)->stacked && !eggFor(a,1)->stacked,"a reconnect after the window solos");
 }
 // Downed mid-charge, then revived and re-pressed within the window:
 // the revived player starts a NEW charge (new start tick) and regroups.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),4);
  a.players[1].health=0; a.step(chargeIn(3)); // tick 5: downed, charge cancelled
  require(!a.players[1].charging,"a downed member's charge is cancelled");
  a.players[1].health=50; // the revive completion state
  Inputs rel=chargeIn(3); rel[1].charge=false; a.step(rel); // tick 6: button released
  stepN(a,chargeIn(3),5); releaseAll(a,3); // ticks 7-11: re-pressed, tick 12: release
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"a revived member re-presses into a new stack within the window");
 }
 // Production restore: a host round-trip mid-charge restores the charging
 // state; the restore contract (load + cancel-all) leaves no charging
 // player and no start tick. A stacked egg's flag drops on round-trip
 // (never serialized) while its damage is unchanged.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),10);
  const std::string saved=saveArenaState(a);
  Arena b(false); require(loadArenaState(saved,b),"host round-trip loads");
  require(b.players[0].charging && b.players[1].charging && b.players[0].chargeTicks==10 && b.players[1].chargeTicks==10,"host round-trip restores the charging state");
  for(int i=0;i<12;i++) if(b.players[i].charging) b.cancelActions(i); // the production restore contract
  require(!b.players[0].charging && !b.players[1].charging && b.chargeStartTick[0]==0 && b.chargeStartTick[1]==0,"production restore leaves no charging player and no start tick");
  Arena c=practice(3); place(c,0,0,1); place(c,1,0.8f,1);
  stepN(c,chargeIn(3),10); releaseAll(c,3);
  const int stored=eggFor(c,0)->damage;
  const std::string saved2=saveArenaState(c);
  Arena d(false); require(loadArenaState(saved2,d),"stacked-egg round-trip loads");
  const ArenaEgg* e=eggFor(d,0);
  require(e!=nullptr && e->damage==stored && !e->stacked,"a stacked egg's flag drops on save/load while its damage is unchanged");
 }
 // Host round-trip mid-charge, then keep holding: the lazy seed counts
 // both members as starting "now", so the stack re-forms.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),10);
  const std::string saved=saveArenaState(a);
  Arena b(false); require(loadArenaState(saved,b),"mid-charge round-trip loads");
  b.stackEnabled=true; // Session sets the flag once per tick on a live fight
  stepN(b,chargeIn(3),2); releaseAll(b,3);
  require(eggFor(b,0)->stacked && eggFor(b,1)->stacked,"a restored stack re-forms on the lazy seed");
 }
 // Fight end: the flag reads false on the results screen, so a charge
 // started after the fight carries no bonus even in the same arena.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),10);
  a.stackEnabled=false; // the fight is over: no stack on the results screen
  stepN(a,chargeIn(3),2); releaseAll(a,3);
  require(!eggFor(a,0)->stacked && !eggFor(a,1)->stacked,"no stack forms once the flag reads false");
 }
}

void lockOn() {
 // Stacked + locked: the lock survives the charge, the eggs are stacked,
 // and they fly at the boss (the lock faces the target).
 {
  Arena a=combat(3); place(a,0,0,1); place(a,1,0.8f,1);
  Inputs lock=chargeIn(3); lock[0].lockToggle=true; lock[1].lockToggle=true; a.step(lock);
  require(a.players[0].lockedOn && a.players[1].lockedOn,"R3 locks on in a combat arena");
  stepN(a,chargeIn(3),10); releaseAll(a,3);
  require(a.players[0].lockedOn && a.players[1].lockedOn,"the lock survives the charge");
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"locked chargers still stack");
  // No hit assertion here: the live boss moves and sidesteps, so a
  // straight egg can miss; the hit itself is pinned by the manual and
  // practice-target tests. The lock test pins lock + stack coexistence.
 }
 // A lock broken by damage does not break the stack: the bonus reads the
 // charge grouping, not the lock.
 {
  Arena a=combat(3); place(a,0,0,1); place(a,1,0.8f,1);
  Inputs lock=chargeIn(3); lock[0].lockToggle=true; lock[1].lockToggle=true; a.step(lock);
  stepN(a,chargeIn(3),5);
  a.players[0].health-=1; // a hit lands between ticks: the lock breaks on the next step
  a.step(chargeIn(3));
  require(!a.players[0].lockedOn && a.players[1].lockedOn,"damage breaks the lock on the next step");
  stepN(a,chargeIn(3),5); releaseAll(a,3);
  require(eggFor(a,0)->stacked && eggFor(a,1)->stacked,"a broken lock does not break the stack");
 }
}

template<typename Enc>
void regionalFlow(BossId id,const char* why) {
 Enc enc(id,3u); enc.arena.stackEnabled=true;
 place(enc.arena,0,0,0); place(enc.arena,1,0.8f,0);
 Inputs in=chargeIn(3);
 for(int t=0;t<5;t++) enc.step(in);
 releaseAll(enc.arena,3);
 // The release above stepped the ARENA directly, not the encounter: the
 // eggs are live; read the flags from the arena.
 require(eggFor(enc.arena,0)!=nullptr && eggFor(enc.arena,0)->stacked && eggFor(enc.arena,1)!=nullptr && eggFor(enc.arena,1)->stacked,why);
}

void gatePins() {
 // The flag is the gate: off means no bonus anywhere (direct Arena,
 // regional encounter, exploration/counter arenas, which never set it).
 {
  Arena a=practice(3); a.stackEnabled=false; place(a,0,0,0); place(a,1,0.8f,0);
  chargeAndRelease(a,3,10);
  require(!eggFor(a,0)->stacked && !eggFor(a,1)->stacked,"flag off: no bonus in a direct arena");
  KettleWardenEncounter ke(BossId::KettleWarden,3u); // flag off: Session never sets it outside a live fight
  place(ke.arena,0,0,0); place(ke.arena,1,0.8f,0);
  Inputs in=chargeIn(3); for(int t=0;t<5;t++) ke.step(in); releaseAll(ke.arena,3);
  require(!eggFor(ke.arena,0)->stacked && !eggFor(ke.arena,1)->stacked,"flag off: no bonus in a regional encounter");
  Arena e(false); e.setPresence(3); for(int i=0;i<12;i++) e.players[static_cast<std::size_t>(i)].inventory=8; place(e,0,0,0); place(e,1,0.8f,0); // an exploration arena: flag never set
  chargeAndRelease(e,3,10);
  require(!eggFor(e,0)->stacked && !eggFor(e,1)->stacked,"flag off: no bonus in an exploration arena");
 }
 // Session opening fight: the flag is set by Session (bossFightActive),
 // so a live fight stacks. Suite opening fights deliberately do not.
 {
  auto s=std::make_unique<Session>();
  require(setupReplayInitial(*s,kReplayInitialFreshFight,15),"fresh-fight setup succeeds");
  place(s->arena,0,0,1); place(s->arena,1,0.8f,1);
  for(int t=0;t<5;t++) s->step(chargeIn(15),15);
  require(s->arena.stackEnabled,"Session sets the flag on a live opening fight");
  s->step(idle(15),15); // release (charge off; the aim stick stays down the next tick only if held, so read the flags now)
  // The release above stepped with idle inputs: no aim stick, so the
  // eggs fly along the players' facing (already toward the boss).
  require(eggFor(s->arena,0)!=nullptr && eggFor(s->arena,0)->stacked && eggFor(s->arena,1)!=nullptr && eggFor(s->arena,1)->stacked,"a live Session opening fight stacks");
 }
 // Tutorial: three players charging in sync in the tutorial arena get no
 // bonus (the tutorial never sets the flag; it is not a live fight).
 {
  MovesTutorial t; Arena a(false); t.begin(15,a); t.lesson=TutorialLesson::Charge;
  place(a,0,0,0); place(a,1,0.8f,0); place(a,2,0.4f,0.69f);
  for(int i=0;i<10;i++) t.step(chargeIn(7),15,a);
  Inputs rel=idle(7); for(int i=0;i<3;i++) rel[i].aimZ=-1; t.step(rel,15,a);
  require(eggFor(a,0)!=nullptr && !eggFor(a,0)->stacked && eggFor(a,1)!=nullptr && !eggFor(a,1)->stacked && eggFor(a,2)!=nullptr && !eggFor(a,2)->stacked,"the tutorial never stacks");
  const ChargeStackGroups g=chargeStackGroups(a);
  require(g.groupSize[0]==0 && g.groupSize[1]==0 && g.groupSize[2]==0,"the tutorial derivation is empty");
 }
 // Regional subset: the flag on, two players, five ticks, every boss
 // type takes the stacked eggs.
 regionalFlow<KettleWardenEncounter>(BossId::KettleWarden,"Kettle regional fight stacks");
 regionalFlow<ChashuEmperorEncounter>(BossId::ChashuEmperor,"Chashu regional fight stacks");
 regionalFlow<TonkotsuTitanEncounter>(BossId::TonkotsuTitan,"Tonkotsu regional fight stacks");
 regionalFlow<TruffleTyrantEncounter>(BossId::TruffleTyrant,"Truffle regional fight stacks");
 regionalFlow<GoldenChickenEncounter>(BossId::GoldenChicken,"Golden rematch stacks");
 regionalFlow<SusanoChickenEncounter>(BossId::SusanoChicken,"Susano regional fight stacks");
}

void cueDerivation() {
 // The cue reads the same derivation as the bonus: identical state gives
 // identical groups, twice; the sizes encode 2 vs 3.
 {
  Arena a=practice(7); place(a,0,0,0); place(a,1,0.8f,0); place(a,2,0.4f,0.69f);
  stepN(a,chargeIn(7),10);
  const ChargeStackGroups g1=chargeStackGroups(a),g2=chargeStackGroups(a);
  for(int i=0;i<12;i++) require(g1.group[i]==g2.group[i] && g1.groupSize[i]==g2.groupSize[i],"the derivation is deterministic");
  require(g1.groupSize[0]==3 && g1.groupSize[1]==3 && g1.groupSize[2]==3,"a triple derives group size 3");
  Arena b=practice(3); place(b,0,0,0); place(b,1,0.8f,0);
  stepN(b,chargeIn(3),10);
  require(chargeStackGroups(b).groupSize[0]==2,"a pair derives group size 2");
  Arena c=practice(3); c.stackEnabled=false; place(c,0,0,0); place(c,1,0.8f,0);
  stepN(c,chargeIn(3),10);
  require(chargeStackGroups(c).groupSize[0]==0,"flag off derives empty groups");
  Arena d=practice(1); place(d,0,0,0); stepN(d,chargeIn(1),10);
  require(chargeStackGroups(d).groupSize[0]==0,"a solo charger derives empty groups");
 }
}

void replayHash() {
 // Exclusion: mutating the transient stack state never moves the hash.
 {
  Arena a=practice(3); place(a,0,0,0); place(a,1,0.8f,0);
  stepN(a,chargeIn(3),5);
  const std::uint32_t h0=replayArenaHash(a);
  a.stackEnabled=false; a.chargeStartTick[0]=99; a.stackBroken[1]=true;
  require(replayArenaHash(a)==h0,"stack transient fields are excluded from the arena hash");
  releaseAll(a,3);
  const std::uint32_t h2=replayArenaHash(a);
  ArenaEgg* e=const_cast<ArenaEgg*>(eggFor(a,0)); require(e!=nullptr,"a stacked egg exists for the exclusion pin");
  e->stacked=false;
  require(replayArenaHash(a)==h2,"the egg stacked flag is excluded from the arena hash");
 }
 // Sensitivity: a stacked hit vs a solo hit moves the hash (the damage
 // difference is in the saved state).
 {
  Arena a=practice(1),b=practice(1);
  require(manualHit(a,30,true)==45 && manualHit(b,30,false)==30,"stacked vs solo manual hits differ by 15");
  require(replayArenaHash(a)!=replayArenaHash(b),"a stacked hit moves the arena hash");
 }
 // Session-level exclusion: the same transient mutations never move the
 // Session hash either.
 {
  auto s=std::make_unique<Session>();
  require(setupReplayInitial(*s,kReplayInitialFreshFight,15),"fresh-fight setup succeeds for the hash pin");
  const std::uint32_t h0=replayStateHash(*s);
  s->arena.stackEnabled=true; s->arena.chargeStartTick[0]=7; s->arena.stackBroken[1]=true;
  require(replayStateHash(*s)==h0,"stack transient fields are excluded from the Session hash");
 }
}
}
void cueGeometry() {
 // Presentation pins (2026-11-28 device finding: rings occluded by
 // bodies/crates). The outer ring must clear half the touch distance
 // so it reads past the member bodies, stay inside the touch distance
 // so neighbouring groups stay distinct, and the connector spacing
 // must put at least two dots between members at maximum distance.
 require(kChargeStackCueOuterRadius>kChargeStackTouchDistance/2,"cue outer ring clears the body footprint");
 require(kChargeStackCueOuterRadius<kChargeStackTouchDistance,"cue outer ring stays inside the touch distance");
 require(kChargeStackCueInnerRadius<kChargeStackCueOuterRadius,"cue inner ring inside the outer ring");
 require(kChargeStackCueDotSpacing*3<=kChargeStackTouchDistance,"connector carries at least two dots at max member distance");
 require(kChargeStackCueTickHeight>0,"cue tick posts rise above the floor ring");
}
int main() {
 soloPins(); formation(); standStill(); releaseDamage(); interruption(); lockOn(); gatePins(); cueDerivation(); cueGeometry(); replayHash();
 std::cout<<"charge-stack checks="<<checks<<" PASS\n";
 return 0;
}

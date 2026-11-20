#include "gameplay/arena.h"
#include <cstdlib>
#include <iostream>
#include <source_location>
// Phase II (Phoenix Flower) host checks.
static int checks=0;
void check(bool v,const std::source_location loc=std::source_location::current()) { ++checks; if(!v) { std::cerr<<"phoenix check "<<checks<<" failed at line "<<loc.line()<<"\n"; std::abort(); } }
int main() {
 using namespace ramen;
 std::array<Input,12> in{}; in[0].connected=true;
 // Legacy fixture (finalPhase=1) still ends at Phase I.
 { Arena a(true); a.setPresence(1); a.targetHealth=0; a.step(in); check(a.boss.state==BossState::Defeated && a.boss.phase==1); }
 { // Phase transition: explicit 90-tick transformation; HP refills to the phase max, grounded, eggs cleared, event flagged.
  Arena a(true); a.finalPhase=2; a.setPresence(1); a.players[0].x=6; a.players[0].z=4.5f;
 a.targetHealth=10; a.eggs[0]={0,-1.9f,0,-12,0,0,true,10}; a.eggs[5]={6,4,0,1,0,0,true,10};
 a.step(in);
 check(a.boss.state==BossState::Transition && a.boss.phase==2 && a.targetHealth==600 && a.boss.height==0);
 check((a.players[0].events&2048)!=0);
 for(const auto& e:a.eggs) check(!e.active);
 for(int t=0;t<90;t++) a.step(in);
 check(a.boss.phase==2 && a.boss.state==BossState::Approach);
 // Phase II defeat ends the fight.
 a.targetHealth=0; a.step(in); check(a.boss.state==BossState::Defeated); }
 // Danger geometry.
 GoldenChicken b; b.phase=2; b.state=BossState::Execute; b.impact=true; b.x=0; b.z=0;
 b.attack=BossAttack::Scream; check(b.danger(3.9f,0) && !b.danger(4.1f,0) && b.stuns());
 b.attack=BossAttack::Teleport; b.markX=3; b.markZ=2; check(b.danger(3,2) && !b.danger(0,0) && !b.stuns());
 b.impact=false; check(!b.danger(3,2));
 b.attack=BossAttack::BurntEgg; b.orbActive=true; b.orbPreviousX=-1; b.orbPreviousZ=0; b.orbX=1; b.orbZ=0; check(b.danger(0,0) && !b.danger(0,1));
 check(b.damage()==22); b.attack=BossAttack::Teleport; check(b.damage()==36); b.attack=BossAttack::Scream; check(b.damage()==24);
 // Teleport is telegraphed for 75 ticks, then boss appears at the mark on the first execute tick.
 { GoldenChicken t; t.phase=2; t.state=BossState::Telegraph; t.attack=BossAttack::Teleport; t.timer=75; t.markX=-4; t.markZ=3;
   std::array<CombatantView,12> v{}; v[0]={-4,3,true}; int ticks=0;
   while(t.state==BossState::Telegraph) { check(t.x==0 && t.z==-2 && !t.impact); t.step(v); ++ticks; }
   check(ticks==75); t.step(v); check(t.x==-4 && t.z==3 && t.impact); }
 // Scream stuns a hit player for 45 ticks: no movement, no throws; dodge avoids it.
 { Arena s(true); s.finalPhase=2; s.setPresence(3); std::array<Input,12> si{}; si[0].connected=si[1].connected=true;
   s.boss.phase=2; s.boss.x=0; s.boss.z=0; s.players[0].x=2; s.players[0].z=0; s.players[1].x=6; s.players[1].z=4.5f;
   s.boss.state=BossState::Execute; s.boss.attack=BossAttack::Scream; s.boss.timer=1; s.boss.elapsed=0; s.boss.hitMask=0;
   s.step(si);
   check(s.players[0].health==100-24*(100+100*(s.encounterPartySize-1)/3)/100 && s.players[0].stunTicks==45 && (s.players[0].events&512)!=0 && s.players[1].health==100);
   float x0=s.players[0].x; int inv=s.players[0].inventory; si[0].x=1; si[0].fire=true;
   for(int t=0;t<45;t++) { s.clearEvents(); s.step(si); }
   check(s.players[0].x==x0 && s.players[0].inventory==inv && s.players[0].stunTicks==0);
   s.clearEvents(); s.step(si); check(s.players[0].x>x0);
   Arena d(true); d.finalPhase=2; d.setPresence(1); std::array<Input,12> di{}; di[0].connected=true; di[0].dodge=true;
   d.boss.phase=2; d.boss.x=0; d.boss.z=0; d.players[0].x=1; d.players[0].z=0;
   d.boss.state=BossState::Execute; d.boss.attack=BossAttack::Scream; d.boss.timer=1; d.step(di);
   check(d.players[0].health==100 && d.players[0].stunTicks==0); }
 // Seeded Phase II: deterministic, only Phoenix attacks, never flies, in bounds, all nine attacks appear. Phoenix Dive is the one airborne attack (height 1.8 in Telegraph, falling to 0 on landing, Boss 2026-11-19).
 { GoldenChicken s,r; s.enterPhoenix(); r.enterPhoenix(); std::array<CombatantView,12> v{}; v[0]={0,2,true}; v[1]={-3,-1,true}; unsigned seen=0;
   for(int t=0;t<20000;t++) { s.step(v); r.step(v);
     check(s.x==r.x && s.z==r.z && s.state==r.state && s.attack==r.attack);
     check(s.state!=BossState::Flight && (s.height==0 || (s.attack==BossAttack::PhoenixDive && s.height<=1.8f)));
     if(s.state==BossState::Telegraph) { check(s.attack!=BossAttack::Cluck && s.attack!=BossAttack::Electric && s.attack!=BossAttack::Dive); seen|=1u<<static_cast<unsigned>(s.attack); }
     check(s.x>=GoldenChicken::kMarkMinX && s.x<=GoldenChicken::kMarkMaxX && s.z>=-4 && s.z<=4.5f); }
   check(seen==((1u<<1)|(1u<<4)|(1u<<5)|(1u<<6)|(1u<<14)|(1u<<19)|(1u<<20)|(1u<<24)|(1u<<25))); // + False Phoenix feint + Ember Ring (bit 20, Boss 2026-11-12) + Phoenix Dive (bit 24) + Ash Volley (bit 25, Boss 2026-11-19)
 }
 // Winnability sanity: three inventory cycles cover the 4-player scaled phase max (1950); refills are unlimited.
 check(4*24*10*3>=600+450*3);
 std::cout<<"Phoenix Flower: transition, legacy fixture, scream stun/dodge, telegraphed teleport, burnt egg, seeded 20000-tick determinism/bounds/attack set PASS ("<<checks<<" checks)\n";
}

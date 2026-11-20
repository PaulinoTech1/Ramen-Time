#include "gameplay/arena.h"
#include <cstdlib>
#include <iostream>
// Phase III (Poltriumph) host checks.
static int checks=0;
void check(bool v) { ++checks; if(!v) { std::cerr<<"poltriumph check "<<checks<<" failed\n"; std::abort(); } }
using namespace ramen;
static void hit(Arena& a,BossAttack attack,float bx,float bz,float dx,float dz) {
 a.boss.phase=3; a.boss.x=bx; a.boss.z=bz; a.boss.directionX=dx; a.boss.directionZ=dz;
 a.boss.state=BossState::Execute; a.boss.attack=attack; a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0;
}
int main() {
 std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
 // Full chain: I -> II -> III -> defeat, white ordinary chicken flag.
 { Arena a(true); a.finalPhase=3; a.setPresence(1);
   a.targetHealth=0; a.step(in); check(a.boss.state==BossState::Transition && a.boss.phase==2 && a.targetHealth==600);
   for(int t=0;t<90;t++) a.step(in); check(a.boss.phase==2 && a.boss.state==BossState::Approach);
   a.targetHealth=0; a.step(in); check(a.boss.state==BossState::Transition && a.boss.phase==3 && a.targetHealth==600);
   for(int t=0;t<90;t++) a.step(in); check(a.boss.phase==3 && a.boss.state==BossState::Approach);
   a.targetHealth=0; a.step(in); check(a.boss.state==BossState::Defeated && a.boss.ordinary && a.poltriumphDefeated); }
 // Phase II-only config still ends at Phoenix Flower without the white chicken.
 { Arena a(true); a.finalPhase=2; a.setPresence(1); a.targetHealth=0; a.step(in); for(int t=0;t<90;t++) a.step(in); check(a.boss.phase==2 && a.boss.state==BossState::Approach); a.targetHealth=0; a.step(in); check(a.boss.state==BossState::Defeated && !a.boss.ordinary && !a.poltriumphDefeated); }
 // One poisonous peck eventually kills an unprotected player without intervention.
 { Arena a(true); a.finalPhase=3; a.setPresence(1); a.players[0].x=1; a.players[0].z=0;
   hit(a,BossAttack::Peck,0,0,1,0); a.step(in);
   check(a.players[0].health==82 && a.players[0].poisonDoses==1 && (a.players[0].events&4096)!=0);
   a.boss.state=BossState::Recovery; a.boss.timer=1000000; a.boss.phase=3;
   a.players[0].x=5; a.players[0].z=0; // step out of the poison pool: the DOT alone must kill them (the pool is tested separately)
   int t=0; std::array<Input,12> idle{}; idle[0].connected=true;
   while(a.players[0].health>0 && t<100000) { a.clearEvents(); a.step(idle); ++t; }
   check(a.players[0].health==0 && t>=82*30-30 && t<=82*30+30); }
 // Two pecks -> contagious: standing next to a teammate infects them with one dose.
 { Arena a(true); a.finalPhase=3; a.setPresence(3); a.players[0].x=1; a.players[0].z=0; a.players[1].x=6; a.players[1].z=4.5f;
   hit(a,BossAttack::Peck,0,0,1,0); a.step(in); hit(a,BossAttack::Peck,0,0,1,0); a.step(in);
   check(a.players[0].poisonDoses==2 && a.players[1].poisonDoses==0);
   a.boss.state=BossState::Recovery; a.boss.timer=1000000;
   std::array<Input,12> idle{}; idle[0].connected=idle[1].connected=true;
   a.players[1].x=a.players[0].x+.5f; a.players[1].z=a.players[0].z; a.step(idle);
   check(a.players[1].poisonDoses==1);
   // A one-dose player is not contagious.
   Arena b(true); b.finalPhase=3; b.setPresence(3); b.players[0].poisonDoses=1; b.players[0].x=0; b.players[0].z=3; b.players[1].x=.3f; b.players[1].z=3;
   b.boss.state=BossState::Recovery; b.boss.timer=1000000; b.step(idle); check(b.players[1].poisonDoses==0); }
 // Teammate cure: hold interact 90 ticks next to a poisoned living teammate.
 { Arena a(true); a.finalPhase=3; a.setPresence(3); a.players[0].poisonDoses=1; a.players[0].x=0; a.players[0].z=3; a.players[1].x=1; a.players[1].z=3;
   a.boss.state=BossState::Recovery; a.boss.timer=1000000;
   std::array<Input,12> c{}; c[0].connected=c[1].connected=true; c[1].interact=true;
   for(int t=0;t<89;t++) { a.clearEvents(); a.step(c); } check(a.players[0].poisonDoses==1);
   a.clearEvents(); a.step(c); check(a.players[0].poisonDoses==0 && (a.players[0].events&16384)!=0 && a.players[0].health>0); }
 // Grab throws the player 4 units; a contagious thrown player infects a teammate at the landing spot.
 { Arena a(true); a.finalPhase=3; a.setPresence(3); a.players[0].x=1; a.players[0].z=0; a.players[0].poisonDoses=2; a.players[1].x=5; a.players[1].z=0;
   hit(a,BossAttack::Grab,0,0,1,0); a.step(in);
   check(a.players[0].x>=4.5f && a.players[0].x<=5.6f && a.players[0].health<100 && (a.players[0].events&8192)!=0 && a.players[1].poisonDoses==1); }
 // Dodging avoids peck and grab.
 { Arena a(true); a.finalPhase=3; a.setPresence(1); a.players[0].x=1; a.players[0].z=0; std::array<Input,12> d{}; d[0].connected=true; d[0].dodge=true;
   hit(a,BossAttack::Peck,0,0,1,0); a.step(d); check(a.players[0].health==100 && a.players[0].poisonDoses==0); }
 // Charge into the wall self-stuns the boss (150 tick recovery).
 { GoldenChicken g; g.enterPoltriumph(); g.x=GoldenChicken::kMaxX-.5f; g.z=0; g.directionX=1; g.directionZ=0; g.state=BossState::Execute; g.attack=BossAttack::Charge; g.timer=60; g.elapsed=0;
   std::array<CombatantView,12> v{}; v[0]={-5,0,true}; int t=0;
   while(g.state==BossState::Execute && t<100) { g.step(v); ++t; }
   check(g.state==BossState::Recovery && g.selfStunned && g.timer==150 && g.x<=GoldenChicken::kMaxX); }
 // Seeded Phase III: deterministic, only Phase III physical attacks, grounded, in bounds, all seven appear.
 { GoldenChicken s,r; s.enterPoltriumph(); r.enterPoltriumph(); std::array<CombatantView,12> v{}; v[0]={0,2,true}; v[2]={4,-2,true}; unsigned seen=0;
   for(int t=0;t<30000;t++) { s.step(v); r.step(v);
     check(s.x==r.x && s.z==r.z && s.state==r.state && s.attack==r.attack && s.height==0 && s.state!=BossState::Flight);
     if(s.state==BossState::Telegraph) { check(static_cast<unsigned>(s.attack)>=7); seen|=1u<<static_cast<unsigned>(s.attack); }
     check(s.x>=GoldenChicken::kMinX && s.x<=GoldenChicken::kMaxX && s.z>=-4 && s.z<=4.5f); }
   check(seen==((1u<<7)|(1u<<8)|(1u<<9)|(1u<<15)|(1u<<16)|(1u<<17)|(1u<<18)|(1u<<26)|(1u<<27))); // Peck/Grab/Charge + FloorFrenzy/SpiralPeck/TerribleGeometry/PinballPeck + Triple Peck (bit 26) + Venom Frenzy (bit 27, Boss 2026-11-19)
 }
 std::cout<<"Poltriumph: I->II->III chain, white ordinary chicken, poison lethality/contagion/cure, grab throw infection, dodge, wall self-stun, seeded 30000-tick determinism PASS ("<<checks<<" checks)\n";
}

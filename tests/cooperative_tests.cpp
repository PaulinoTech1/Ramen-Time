#include "gameplay/arena.h"
#include <cstdlib>
#include <iostream>
#include <cmath>
void check(bool ok,int line) { if(!ok) { std::cerr<<"Failure at line "<<line<<"\n"; std::exit(1); } }
#define REQUIRE(x) check((x),__LINE__)
ramen::Arena scenario() {
 ramen::Arena a(true); a.setPresence(7); a.boss.state=ramen::BossState::Recovery; a.boss.timer=10000; a.boss.x=5; a.boss.z=-3;
 a.players[0].x=0; a.players[0].z=0; a.players[1].x=1; a.players[1].z=0; a.players[1].health=0; a.players[2].x=-2; a.players[2].z=0;
 return a;
}
int main() {
 std::array<ramen::Input,12> in{}; for(auto& i:in) i.connected=true;
 auto a=scenario(); in[0].interact=true;
 for(int t=0;t<89;t++) a.step(in);
 REQUIRE(a.players[1].health==0 && a.players[0].reviveTicks==89);
 a.step(in); REQUIRE(a.players[1].health==50 && a.players[1].reviveProtectionTicks==60 && (a.players[1].events&128)!=0);
 // G2 (2026-11-11): interact WITH fire never starts a revive. The touch
 // INTERACT button must drive interact alone (like controller Confirm);
 // setting fire alongside it would suppress every revive/cure attempt.
 auto fireBlocksRevive=scenario(); in[0].interact=true; in[0].fire=true;
 for(int t=0;t<90;t++) fireBlocksRevive.step(in);
 REQUIRE(fireBlocksRevive.players[1].health==0 && fireBlocksRevive.players[0].reviveTicks==0 && fireBlocksRevive.players[0].reviveTarget<0);
 in[0].fire=false;
 auto interrupted=scenario(); for(int t=0;t<40;t++) interrupted.step(in);
 in[0].x=.5f; interrupted.step(in); REQUIRE(interrupted.players[0].reviveTicks==0); in[0].x=0;
 interrupted.players[0].x=-5; interrupted.step(in); REQUIRE(interrupted.players[0].reviveTicks==0);
 auto damage=scenario(); for(int t=0;t<40;t++) damage.step(in);
 damage.boss.state=ramen::BossState::Execute; damage.boss.attack=ramen::BossAttack::Fire; damage.boss.timer=30; damage.boss.x=0; damage.boss.z=-2;
 damage.step(in); REQUIRE(damage.players[0].health==100-30*(100+100*(damage.encounterPartySize-1)/3)/100 && damage.players[0].reviveTicks==0);
 auto both=scenario(); both.players[2].x=1; both.players[2].z=1; in[2].interact=true;
 for(int t=0;t<90;t++) both.step(in);
 REQUIRE(both.players[1].health==50 && both.players[1].inventory<=24);
 // Two helpers on the same downed cook: each channel adds 2 ticks, so 45 ticks finishes what used to take 90.
 auto fast=scenario(); fast.players[2].x=1.f; fast.players[2].z=0.f; in[2].interact=true;
 for(int t=0;t<44;t++) fast.step(in);
 REQUIRE(fast.players[1].health==0 && fast.players[0].reviveTicks==88);
 fast.step(in); REQUIRE(fast.players[1].health==50);
 in[2].interact=false;
 // A downed cook holding Confirm passes a handful of eggs to the nearest living friend.
 auto call=scenario(); call.players[0].health=0; call.players[2].inventory=0; call.players[2].x=1.f; call.players[2].z=0.f;
 in[0].interact=true;
 call.step(in); REQUIRE(call.players[2].inventory==4 && call.players[2].lastPickupDelta==4);
 call.step(in); REQUIRE(call.players[2].inventory==4);
 in[0].interact=false;
 // Opening fight: a friend standing on the boss, not charging, halves the hit on the cook who is charging.
 auto covered=scenario(); covered.players[0].x=0; covered.players[0].z=0; covered.players[2].x=0; covered.players[2].z=-1.6f; covered.players[2].health=100;
 covered.boss.state=ramen::BossState::Execute; covered.boss.attack=ramen::BossAttack::Fire; covered.boss.timer=30; covered.boss.x=0; covered.boss.z=-2;
 auto charging=in; charging[0].charge=true;
 covered.step(charging);
 const int full=100-30*(100+100*(covered.encounterPartySize-1)/3)/100;
 REQUIRE(covered.players[0].health==100-(full>1?std::max(1,(100-full)/2):(100-full)));
 in[0].interact=true; in[2].interact=true;
 auto down=scenario(); down.players[0].health=0; for(int t=0;t<100;t++) down.step(in); REQUIRE(down.players[1].health==0);
 auto protectedPlayer=scenario(); protectedPlayer.players[0].reviveProtectionTicks=60; protectedPlayer.boss.x=0; protectedPlayer.boss.z=-2;
 protectedPlayer.boss.state=ramen::BossState::Execute; protectedPlayer.boss.attack=ramen::BossAttack::Fire; protectedPlayer.boss.timer=1000;
 for(int t=0;t<60;t++) { protectedPlayer.clearEvents(); protectedPlayer.step(in); }
 REQUIRE(protectedPlayer.players[0].health==100); protectedPlayer.step(in); REQUIRE(protectedPlayer.players[0].health==100-30*(100+100*(protectedPlayer.encounterPartySize-1)/3)/100);
 // Coincident players, including a wall case, remain finite and separated.
 ramen::Arena collisions(true); collisions.setPresence(15); collisions.boss.height=2.2f; collisions.boss.state=ramen::BossState::Flight; collisions.boss.timer=10000;
 for(auto& p:collisions.players) { p.x=-7; p.z=5; }
 in={}; for(auto& i:in) i.connected=true;
 for(int t=0;t<30;t++) collisions.step(in);
 for(int i=0;i<4;i++) for(int j=i+1;j<4;j++) REQUIRE(ramen::GoldenChicken::distance2(collisions.players[i].x,collisions.players[i].z,collisions.players[j].x,collisions.players[j].z)>.40f);
 float x=0,z=5; ramen::separateBoss(x,z,0,4.5f); REQUIRE(ramen::GoldenChicken::distance2(x,z,0,4.5f)>1.25f && z<=5);
 // 60,000 deterministic gameplay ticks with periodic round resets and random input.
 ramen::Arena soak(true),repeat(true); std::uint32_t seed=17;
 for(int t=0;t<60000;t++) {
  if(t%1200==0) { soak=ramen::Arena(true); repeat=ramen::Arena(true); soak.setPresence(15); repeat.setPresence(15); }
  for(auto& i:in) { seed=seed*1664525u+1013904223u; i={}; i.connected=(seed%19)!=0; i.x=float(int((seed>>8)%3)-1); i.z=float(int((seed>>12)%3)-1); i.aimX=float(int((seed>>16)%3)-1); i.aimZ=float(int((seed>>20)%3)-1); i.fire=(seed%5)==0; i.dodge=(seed%31)==0; i.charge=(seed%7)<3; i.interact=(seed%3)==0; i.collect=(seed%11)==0; }
  soak.clearEvents(); repeat.clearEvents(); soak.step(in); repeat.step(in);
  for(int p=0;p<4;p++) { const auto& s=soak.players[p]; REQUIRE(std::isfinite(s.x) && s.x>=-soak.playerHalfWidth() && s.x<=soak.playerHalfWidth() && s.z>=-4.5f && s.z<=5); REQUIRE(s.inventory>=0 && s.inventory<=24 && s.health>=0 && s.health<=100 && s.reviveTicks<90); REQUIRE(s.x==repeat.players[p].x && s.health==repeat.players[p].health && s.inventory==repeat.players[p].inventory); }
  REQUIRE(soak.targetHealth>=0 && soak.targetHealth<=soak.phaseMaxHealth && soak.boss.height>=0 && soak.boss.height<=2.2f);
 }
 std::cout<<"Revive timing/interruption/damage/range/two helpers/no self-rescue/protection, wall/coincident collision and 60000-tick 4-player repeatable soak PASS\n";
}

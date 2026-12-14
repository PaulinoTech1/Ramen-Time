#include "gameplay/arena.h"
#include <cstdlib>
#include <iostream>
#include <source_location>
void check(bool v,const std::source_location loc=std::source_location::current()) { if(!v) {std::cerr<<"boss check failed at line "<<loc.line()<<"\n";std::abort();} }
int main() {
 check(ramen::Arena::hitTarget(4,4,4,-4,4,0)); // off-center swept target
 ramen::GoldenChicken b;
 b.state=ramen::BossState::Execute; b.attack=ramen::BossAttack::Cluck; b.impact=true;
 check(b.danger(0,-2) && !b.danger(4,-2));
 b.attack=ramen::BossAttack::Fire; b.directionX=0; b.directionZ=1;
 check(b.danger(0,1) && !b.danger(3,-2) && !b.danger(0,-4) && !b.danger(0,4));
 b.attack=ramen::BossAttack::Dive; b.markX=2; b.markZ=1;
 check(b.danger(2,1) && !b.danger(4,1));
 b.attack=ramen::BossAttack::Electric; b.orbActive=true; b.orbPreviousX=-1; b.orbPreviousZ=0; b.orbX=1; b.orbZ=0;
 check(b.danger(0,0) && !b.danger(0,1));
 ramen::Arena fight(true); fight.setPresence(3); std::array<ramen::Input,12> input{}; input[0].connected=input[1].connected=true;
 fight.players[0].x=0; fight.players[0].z=-2;
 for(int hit=0;hit<3;hit++) { fight.boss.state=ramen::BossState::Execute; fight.boss.attack=ramen::BossAttack::Cluck; fight.boss.timer=1; fight.boss.elapsed=0; fight.boss.hitMask=0; fight.step(input); }
 check(fight.players[0].health==0 && fight.players[1].health==100);
 auto oldX=fight.players[0].x; input[0].x=1; input[0].fire=true; fight.step(input); check(fight.players[0].x==oldX);
 ramen::Arena dodge(true); dodge.setPresence(1); dodge.players[0].x=0; dodge.players[0].z=-2;
 dodge.boss.state=ramen::BossState::Execute; dodge.boss.attack=ramen::BossAttack::Cluck; dodge.boss.timer=1; input[0]={}; input[0].connected=true; input[0].dodge=true; dodge.step(input); check(dodge.players[0].health==100);
 ramen::Arena once(true); once.setPresence(1); once.players[0].x=0; once.players[0].z=0;
 once.boss.state=ramen::BossState::Execute; once.boss.attack=ramen::BossAttack::Fire; once.boss.timer=30; input[0].dodge=false;
 for(int i=0;i<25;i++) once.step(input); check(once.players[0].health==70);
 std::array<ramen::CombatantView,12> views{}; views[0]={0,2,true}; unsigned attacks=0;
 ramen::GoldenChicken seeded,repeat;
 for(int t=0;t<15000;t++) { seeded.step(views); repeat.step(views); check(seeded.x==repeat.x && seeded.z==repeat.z && seeded.state==repeat.state && seeded.attack==repeat.attack); if(seeded.state==ramen::BossState::Telegraph) attacks|=1u<<static_cast<unsigned>(seeded.attack); check(seeded.x>=ramen::GoldenChicken::kMinX && seeded.x<=ramen::GoldenChicken::kMaxX && seeded.z>=-4 && seeded.z<=4.5f && seeded.height>=0 && seeded.height<=2.2f); check(seeded.markX>=ramen::GoldenChicken::kMarkMinX && seeded.markX<=ramen::GoldenChicken::kMarkMaxX && seeded.markZ>=-4 && seeded.markZ<=4.5f); }
 check(attacks==14695439); // P1 pool: Cluck/Fire/Electric/Dive + Orbit/Thunderclap/Scramble/RoyalPeck + TripleVolley + ScorchedEarth (bit 22) + EchoCluck (bit 23, Boss 2026-11-19; 2112527 + 4194304 + 8388608)
 seeded.defeat(); check(!seeded.orbActive && !seeded.danger(0,0));
 // Finishing egg cancels an attack before player damage in the same tick.
 ramen::Arena finish(true); finish.setPresence(1); finish.players[0].x=0; finish.players[0].z=-2; finish.targetHealth=10;
 finish.eggs[0]={0,-1.9f,0,-12,0,0,true,10}; finish.boss.state=ramen::BossState::Execute; finish.boss.attack=ramen::BossAttack::Cluck; finish.boss.timer=1;
 finish.step(input); check(finish.targetHealth==0 && finish.players[0].health==100 && finish.boss.state==ramen::BossState::Defeated);
 ramen::Arena ammo(true); ammo.setPresence(15); std::array<ramen::Input,12> refill{};
 for(int i=0;i<4;i++) { check(ammo.players[i].inventory==12); refill[i].connected=true; refill[i].collect=true; }
 for(int t=0;t<80;t++) ammo.step(refill);
 for(int i=0;i<4;i++) check(ammo.players[static_cast<std::size_t>(i)].inventory==24); // refill needs a supply pile: only the 4 present players stand on piles
 ammo.players[0].x=-5; ammo.players[0].z=0; ammo.players[0].inventory=0; ammo.players[0].pickupCooldown=0;
 ammo.step(refill); check(ammo.players[0].inventory==5); // Collect reload +5 (Boss-acked checksum 2749)
 ammo.players[0].x=5; ammo.players[0].z=-3; ammo.players[0].inventory=23; ammo.players[0].pickupCooldown=0; ammo.players[0].refillTicks=0;
 ammo.step(refill); check(ammo.players[0].inventory==24);
 ramen::GoldenChicken flying; float startX=flying.x;
 for(int t=0;t<55;t++) flying.step(views);
 check(flying.state==ramen::BossState::Flight && flying.height>2 && flying.x!=startX);
 for(int t=0;t<60 && flying.height>0;t++) flying.step(views);
 check(flying.height==0);
 ramen::Arena airHit(true); airHit.setPresence(1); airHit.boss.x=airHit.boss.flightX=4; airHit.boss.z=airHit.boss.flightZ=0; airHit.boss.height=2.2f;
 airHit.players[0].x=4; airHit.players[0].z=2; airHit.players[0].inventory=2;
 std::array<ramen::Input,12> shots{}; shots[0].connected=true; shots[0].fire=true;
 airHit.step(shots); shots[0].fire=false;
 for(int t=0;t<25;t++) airHit.step(shots);
 check(airHit.targetHealth==590 && airHit.boss.height>2);
 std::cout<<"Expanded four-player ammo, shared side/rear refills/cap, flight translation/height/landing, airborne off-center egg damage PASS\n";
 std::cout<<"Phase I geometry/counterplay, three-cluck lethality, independent damage, dodge protection, hit-once, dead-player lock, seed repeatability, all attack selection, marker bounds, defeat cleanup PASS\n";
}

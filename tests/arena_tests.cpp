#include "gameplay/arena.h"
#include <cstdlib>
#include <iostream>
#include <limits>
void require(bool ok) { if(!ok) { std::cerr<<"assertion failed\n"; std::abort(); } }
int main() {
 ramen::Arena a; a.setPresence(4095); std::array<ramen::Input,12> in{};
 for(auto& i:in) i.connected=true;
 a.step(in); for(auto& p:a.players) require(p.inventory==5); // RT-10: one egg-stack interaction takes 5
 in[0].x=1; in[1].x=-1; in[0].fire=in[1].fire=true;
 a.clearEvents(); a.step(in); require(a.players[0].x>ramen::Arena::pad(0) && a.players[1].x<ramen::Arena::pad(1));
 require(a.players[0].inventory==4 && a.players[1].inventory==4 && a.players[2].inventory==5);
 require((a.players[0].events&2)!=0 && (a.players[2].events&2)==0);
 float before=a.players[0].x; in[0].connected=false; a.step(in); require(a.players[0].x==before && a.players[1].connected);
 ramen::Arena fight; fight.setPresence(1); std::array<ramen::Input,12> solo{}; solo[0].connected=true;
 fight.players[0].x=0; fight.players[0].z=2; fight.players[0].inventory=8;
 solo[0].fire=true;
 for(int t=0;t<600;t++) { if(t==300) { fight.players[0].x=ramen::Arena::pad(0); fight.players[0].z=3.5f; solo[0].fire=false; } fight.step(solo); }
 require(fight.targetHealth==20); require(fight.players[0].inventory>0);
 fight.players[0].x=0; fight.players[0].z=2; solo[0].fire=true;
 for(int t=0;t<200;t++) fight.step(solo);
 require(fight.targetHealth==0);
 ramen::Arena pool; pool.setPresence(4095); for(auto& e:pool.eggs) { e.active=true; e.x=7; e.z=5; }
 for(auto& p:pool.players) p.inventory=2;
 for(auto& i:in) { i={}; i.connected=true; i.fire=true; }
 pool.step(in); for(auto& p:pool.players) require(p.inventory==7); /* RT-10: 2 + a 5-egg stack take */ // pickup succeeds; full pool does not consume ammo
 ramen::Arena p,q; p.setPresence(15); q.setPresence(15);
 for(int t=0;t<10000;t++) { in[2].x=std::numeric_limits<float>::quiet_NaN(); in[3].z=1; p.step(in); q.step(in); }
 for(int i=0;i<4;i++) { require(p.players[i].x==q.players[i].x); require(std::isfinite(p.players[i].x)); require(p.players[i].z<=5 && p.players[i].x<=7); }
 require(ramen::Arena::hitTarget(0,4,0,-4)); // swept collision cannot tunnel through target
 ramen::Arena charge; charge.setPresence(3); std::array<ramen::Input,12> ci{};
 ci[0].connected=ci[1].connected=true; ci[0].charge=true;
 charge.players[0].x=0; charge.players[0].z=2; charge.players[0].inventory=3;
 for(int t=0;t<60;t++) charge.step(ci);
 require(charge.players[0].chargeTime==1 && charge.players[0].inventory==3);
 ci[0].charge=false; charge.step(ci); require(charge.players[0].inventory==2);
 for(int t=0;t<40;t++) charge.step(ci);
 require(charge.targetHealth==70 && charge.players[1].inventory>0);
 ci[0].charge=true; for(int t=0;t<15;t++) charge.step(ci);
 charge.cancelActions(0); ci[0].charge=false; int ammo=charge.players[0].inventory;
 charge.step(ci); require(charge.players[0].inventory==ammo && !charge.players[0].charging);
 ci[0].charge=true; for(int t=0;t<10;t++) charge.step(ci);
 ci[0].connected=false; charge.step(ci); ci[0].charge=false; ci[0].connected=true; charge.step(ci);
 require(charge.players[0].inventory==ammo);
 ramen::Arena dodge; dodge.setPresence(1); std::array<ramen::Input,12> di{};
 di[0].connected=true; di[0].x=1; di[0].dodge=true;
 float initial=dodge.players[0].x; dodge.step(di);
 require(dodge.players[0].dodgeTime>0 && dodge.players[0].x>initial+.1f);
 di[0].dodge=false; for(int t=0;t<12;t++) dodge.step(di);
 require(dodge.players[0].dodgeTime==0 && dodge.players[0].dodgeCooldown>0);
 di[0].dodge=true; dodge.step(di); require(dodge.players[0].dodgeTime==0);
 di[0].dodge=false; for(int t=0;t<40;t++) dodge.step(di);
 di[0].dodge=true; dodge.step(di); require(dodge.players[0].dodgeTime>0);
 dodge.cancelActions(0); require(dodge.players[0].dodgeTime==0);
 for(int t=0;t<50;t++) { di[0].dodge=false; dodge.step(di); }
 di[0].dodge=true; di[0].cancel=true; dodge.step(di); require(dodge.players[0].dodgeTime==0);
 // Regional separation (12-player visual fix, device finding 2026-11-24,
 // Kettle Warden at 12 players): a non-combat arena with separateParty
 // separates two stacked players to the 0.64 combat rule in one step;
 // a non-combat arena without the flag leaves them stacked, including
 // the tutorial shape (allowRevive on, target at 100 HP). Revive still
 // completes at 0.64 apart (its radius is 1.75).
 for(auto& i:in) { i={}; i.connected=true; }
 ramen::Arena regional; regional.separateParty=true; regional.setPresence(4095);
 regional.players[9].x=0; regional.players[9].z=3.5f; regional.players[11].x=0; regional.players[11].z=3.5f;
 regional.step(in);
 { float dx=regional.players[9].x-regional.players[11].x,dz=regional.players[9].z-regional.players[11].z; require(dx*dx+dz*dz>=.4096f); }
 ramen::Arena plain; plain.setPresence(4095);
 plain.players[9].x=0; plain.players[9].z=3.5f; plain.players[11].x=0; plain.players[11].z=3.5f;
 plain.step(in); require(plain.players[9].x==plain.players[11].x && plain.players[9].z==plain.players[11].z);
 ramen::Arena tutorial; tutorial.allowRevive=true; tutorial.targetHealth=100; tutorial.setPresence(4095);
 tutorial.players[9].x=0; tutorial.players[9].z=3.5f; tutorial.players[11].x=0; tutorial.players[11].z=3.5f;
 tutorial.step(in); require(tutorial.players[9].x==tutorial.players[11].x && tutorial.players[9].z==tutorial.players[11].z);
 ramen::Arena revive; revive.separateParty=true; revive.allowRevive=true; revive.setPresence(3);
 revive.players[0].health=0; revive.players[0].x=0; revive.players[0].z=3.5f;
 revive.players[1].health=100; revive.players[1].x=0; revive.players[1].z=3.5f;
 std::array<ramen::Input,12> ri{}; for(auto& i:ri) i.connected=true; ri[1].interact=true;
 for(int t=0;t<100;t++) revive.step(ri);
 require(revive.players[0].health==50);
 std::cout<<"Regional separation: stacked players part to 0.64 in one step, tutorial shape untouched, revive completes at 0.64 PASS\n";
 std::cout<<"Arena: independent movement/inventories/events, disconnect freeze, renewable ammo, target defeat, pool exhaustion, deterministic 4-player input, bounds, invalid floats, swept hits PASS\n";
}

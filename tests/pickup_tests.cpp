#include "gameplay/arena.h"
#include <cstdlib>
#include <iostream>
void require(bool value) { if(!value) { std::cerr<<"pickup assertion failed\n"; std::exit(1); } }
int main() {
 ramen::Arena a(true); a.setPresence(15); a.boss.state=ramen::BossState::Recovery; a.boss.timer=10000;
 std::array<ramen::Input,12> in{}; for(auto& i:in) i.connected=true;
 for(auto& p:a.players) p.inventory=0;
 for(int t=0;t<30;t++) a.step(in);
 for(const auto& p:a.players) require(p.inventory==0); // No unrequested collection in combat.
 for(int slot=0;slot<4;slot++) {
  in[slot].collect=true; a.clearEvents(); a.step(in); in[slot].collect=false;
  require(a.players[slot].inventory==3 && (a.players[slot].events&1)!=0);
  for(int other=0;other<4;other++) if(other!=slot) require((a.players[other].events&1)==0);
 }
 a.players[0].refillTicks=0; a.players[0].inventory=23; in[0].collect=true;
 a.step(in); require(a.players[0].inventory==24);
 a.players[0].inventory=0; a.step(in); require(a.players[0].inventory==0); // Shared cooldown.
 in[0].collect=false; for(int t=0;t<16;t++) a.step(in);
 a.players[0].x=0; a.players[0].z=0; in[0].collect=true; a.step(in); require(a.players[0].inventory==0);
 a.players[0].x=ramen::Arena::pad(0); a.players[0].z=3.5f;
 in[0].connected=false; a.step(in); require(a.players[0].inventory==0);
 in[0].connected=true; in[0].cancel=true; a.step(in); require(a.players[0].inventory==0);
 in[0].cancel=false; a.players[0].stunTicks=1; a.step(in); require(a.players[0].inventory==0);
 a.players[0].health=0; a.step(in); require(a.players[0].inventory==0);
 a.players[0].health=100; a.players[0].refillTicks=0; in[0].fire=true;
 a.clearEvents(); a.step(in); require(a.players[0].inventory==2 && (a.players[0].events&3)==3);
 // Supply boundary and all eight locations.
 for(int supply=0;supply<8;supply++) {
  auto& p=a.players[0]; p.x=ramen::Arena::supplyX(supply); p.z=ramen::Arena::supplyZ(supply); p.refillTicks=0; p.inventory=0;
  in[0].fire=false; a.step(in); require(p.inventory==3);
 }
 std::cout<<"Square pickup: four-slot inventory/event isolation, explicit request, eight piles, range, cap, cooldown, disconnect/cancel/stun/downed rejection, simultaneous throw PASS\n";
}
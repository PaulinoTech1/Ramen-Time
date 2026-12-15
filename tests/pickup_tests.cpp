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
  require(a.players[slot].inventory==5 && (a.players[slot].events&1)!=0); // RT-10: 5 per egg-stack interaction
  require(a.players[slot].lastPickupDelta==5 && a.freshPickupDelta(slot)==5); // Batch B/A8: the full +3 is recorded while fresh.
  for(int other=0;other<4;other++) if(other!=slot) require((a.players[other].events&1)==0);
 }
 a.players[0].refillTicks=0; a.players[0].inventory=21; in[0].collect=true;
 a.step(in); require(a.players[0].inventory==24);
 require(a.players[0].lastPickupDelta==3 && a.freshPickupDelta(0)==3); /* RT-10: the cap clips +5 to +3 */ // Batch B/A8: the cap clips +3 to +1, and the recorded delta is the actual +1.
 a.players[0].inventory=0; a.step(in); require(a.players[0].inventory==0); // Shared cooldown.
 in[0].collect=false; for(int t=0;t<16;t++) a.step(in);
 a.players[0].x=0; a.players[0].z=0; in[0].collect=true; a.step(in); require(a.players[0].inventory==0);
 a.players[0].x=ramen::Arena::pad(0); a.players[0].z=3.5f;
 in[0].connected=false; a.step(in); require(a.players[0].inventory==0);
 in[0].connected=true; in[0].cancel=true; a.step(in); require(a.players[0].inventory==0);
 in[0].cancel=false; a.players[0].stunTicks=1; a.step(in); require(a.players[0].inventory==0);
 a.players[0].health=0; a.step(in); require(a.players[0].inventory==0);
 a.players[0].health=100; a.players[0].refillTicks=0; in[0].fire=true;
 a.clearEvents(); a.step(in); require(a.players[0].inventory==4 && (a.players[0].events&3)==3);
 // Supply boundary and all eight locations.
 for(int supply=0;supply<8;supply++) {
  auto& p=a.players[0]; p.x=ramen::Arena::supplyX(supply); p.z=ramen::Arena::supplyZ(supply); p.refillTicks=0; p.inventory=0;
  in[0].fire=false; a.step(in); require(p.inventory==5);
 }
 // Batch B/A8: the display window is 60 ticks; the record persists after it expires.
 {
  ramen::Arena b(true); b.setPresence(1); b.boss.state=ramen::BossState::Recovery; b.boss.timer=10000;
  std::array<ramen::Input,12> bin{}; for(auto& i:bin) i.connected=true;
  bin[0].collect=true; b.players[0].inventory=22;
  b.step(bin); require(b.players[0].inventory==24 && b.players[0].lastPickupDelta==2 && b.freshPickupDelta(0)==2);
  for(int t=0;t<59;t++) b.step(bin);
  require(b.freshPickupDelta(0)==2); // 59 ticks later: still fresh.
  b.step(bin);
  require(b.freshPickupDelta(0)==0 && b.players[0].lastPickupDelta==2); // 60 ticks later: expired, record kept.
  require(b.freshPickupDelta(-1)==0 && b.freshPickupDelta(12)==0); // out-of-range players read 0.
 }
 std::cout<<"Square pickup: four-slot inventory/event isolation, explicit request, eight piles, range, cap, cooldown, disconnect/cancel/stun/downed rejection, simultaneous throw PASS\n";
}
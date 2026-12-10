#include "gameplay/session.h"
#include <cstdlib>
#include <iostream>
namespace {
int checks{};
void require(bool ok,const char* why) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<why<<'\n'; std::exit(1); } }
std::array<ramen::Input,12> live(unsigned presence) {
 std::array<ramen::Input,12> in{};
 for(int i=0;i<12;i++) in[i].connected=((presence>>i)&1u)!=0;
 return in;
}
void scatter(ramen::Arena& a) {
 for(int i=0;i<12;i++) { a.players[i].x=(i%2==0?-6.f:6.f); a.players[i].z=4.5f; }
}
}
int main() {
 using namespace ramen;
 // Ground impact reaches all 12 connected players, costs no health,
 // and is not repeated on the next grounded frame.
 {
  Arena a(true); a.setPresence(4095); a.boss.state=BossState::Approach; a.boss.timer=30; a.boss.height=.06f;
  auto in=live(4095); a.step(in);
  for(int i=0;i<12;i++) {
   require((a.players[i].events&32768u)!=0,"ground impact sets bit 32768 for every connected player");
   require(a.players[i].health==100,"landing feedback is independent of damage at 12 players");
  }
  a.clearEvents(); a.step(in);
  for(int i=0;i<12;i++) require((a.players[i].events&32768u)==0,"landing is not repeated every grounded frame at 12 players");
 }
 // Fire damage sets bit 32 for high slots under a real hit.
 for(int slot:{4,11}) {
  Arena a(true); a.setPresence(4095); scatter(a);
  a.players[slot].x=0; a.players[slot].z=0;
  a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Fire; a.boss.timer=30; a.boss.x=0; a.boss.z=-2;
  auto in=live(4095); a.step(in);
  require((a.players[slot].events&32u)!=0,"Fire sets the damage bit for a high slot");
  require(a.players[slot].health<100 && a.players[slot].health>0,"Fire damages a high slot");
  a.clearEvents(); a.step(in);
  require(a.players[slot].events==0,"clearEvents resets the damage bit between frames");
 }
 // The Cluck attack sets bits 32|64 (damage + Cluck-attack haptic)
 // for a high slot in range.
 {
  Arena a(true); a.setPresence(4095); scatter(a);
  a.players[11].x=1; a.players[11].z=0;
  a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Cluck; a.boss.elapsed=0; a.boss.timer=30; a.boss.x=0; a.boss.z=0;
  auto in=live(4095); a.step(in);
  require((a.players[11].events&32u)!=0,"Cluck attack sets the damage bit for slot 11");
  require((a.players[11].events&64u)!=0,"Cluck attack sets the Cluck-attack haptic bit for slot 11");
 }
 // Phase change sets bit 2048 for every present player.
 {
  Arena a(true); a.setPresence(4095); a.finalPhase=2; a.targetHealth=0; a.boss.phase=1; a.boss.state=BossState::Recovery;
  auto in=live(4095); a.step(in);
  require(a.boss.phase==2,"phase transition fires at zero target health");
  for(int i=0;i<12;i++) require((a.players[i].events&2048u)!=0,"phase change sets bit 2048 for every present player");
 }
 // Pickup, throw, and dodge bits for a high slot.
 {
  Arena a(true); a.setPresence(4095); a.boss.state=BossState::Recovery; a.boss.timer=10000;
  auto in=live(4095);
  for(auto& p:a.players) p.inventory=0;
  for(int t=0;t<30;t++) a.step(in);
  for(int i=0;i<12;i++) require(a.players[i].inventory==0,"no unrequested collection in combat at 12 players");
  a.players[7].x=5; a.players[7].z=-3; // supply 7: collect requires standing near a supply
  in[7].collect=true; a.clearEvents(); a.step(in); in[7].collect=false;
  require(a.players[7].inventory==3 && (a.players[7].events&1u)!=0,"collect sets the pickup bit for slot 7");
  for(int i=0;i<12;i++) if(i!=7) require((a.players[i].events&1u)==0,"collect sets the pickup bit only for the collecting slot");
 }
 {
  Arena a(true); a.setPresence(4095); a.boss.state=BossState::Recovery; a.boss.timer=10000;
  auto in=live(4095); in[7].fire=true; a.clearEvents(); a.step(in);
  require((a.players[7].events&2u)!=0,"fire sets the throw bit for slot 7");
 }
 {
  Arena a(true); a.setPresence(4095); a.boss.state=BossState::Recovery; a.boss.timer=10000;
  auto in=live(4095); in[7].dodge=true; a.clearEvents(); a.step(in);
  require((a.players[7].events&8u)!=0,"dodge sets the dodge bit for slot 7");
  require(a.players[7].dodgeTime>0,"dodge starts for slot 7");
 }
 // Revive completion sets bit 128 on the revived high slot and bit
 // 256 on the reviver.
 {
  Arena a(true); a.setPresence(4095); a.boss.state=BossState::Recovery; a.boss.timer=10000; a.boss.x=5; a.boss.z=-3;
  a.players[10].x=0; a.players[10].z=0; a.players[11].x=1; a.players[11].z=0; a.players[11].health=0;
  auto in=live(4095); in[10].interact=true;
  for(int t=0;t<90;t++) a.step(in);
  require(a.players[11].health==50 && (a.players[11].events&128u)!=0,"revive sets the revived bit for slot 11");
  require((a.players[10].events&256u)!=0,"revive sets the reviver bit for slot 10");
 }
 // Menacing cluck: the sound-only bit 65536 reaches all 12 connected
 // players, and bit 64 never fires here.
 {
  Session game; game.opening=MarketOpening::afterOrder(); game.fortune.page=3; game.arena.setPresence(4095);
  game.arena.boss.phase=1; game.arena.boss.state=BossState::Approach; game.arena.boss.timer=10000;
  scatter(game.arena); game.arena.clearEvents();
  game.bossCluckCountdown=2;
  auto in=live(4095);
  game.step(in,4095); game.step(in,4095);
  for(int i=0;i<12;i++) {
   require((game.arena.players[i].events&65536u)!=0,"the menacing cluck sets the sound-only bit for every connected player");
   require((game.arena.players[i].events&64u)==0,"the menacing cluck never sets the Cluck-attack haptic bit");
  }
  require(game.bossCluckCountdown==720,"the cluck interval resets to 720 idle ticks");
 }
 // Disconnected slots stay silent: no damage bit in the fire cone,
 // no ground-impact bit on landing.
 {
  Arena a(true); a.setPresence(4095); scatter(a);
  a.players[11].x=0; a.players[11].z=0;
  a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Fire; a.boss.timer=30; a.boss.x=0; a.boss.z=-2;
  auto in=live(4095); in[11].connected=false; a.step(in);
  require((a.players[11].events&32u)==0,"a disconnected slot takes no damage bit");
  require(a.players[11].health==100,"a disconnected slot takes no damage");
 }
 {
  Arena a(true); a.setPresence(4095); a.boss.state=BossState::Approach; a.boss.timer=30; a.boss.height=.06f;
  auto in=live(4095); in[11].connected=false; a.step(in);
  require((a.players[11].events&32768u)==0,"a disconnected slot gets no ground-impact bit");
  for(int i=0;i<11;i++) require((a.players[i].events&32768u)!=0,"connected players still get the ground-impact bit");
 }
 // Guard block: a guarded direct hit sets bit 1<<24 beside the damage
 // bit, so the pad can feel a block distinctly from an unguarded hit
 // (haptics audit 2026-12-09; the guard ring/pose is the visual twin).
 {
  Arena a(true); a.setPresence(4095); scatter(a);
  a.players[11].x=0; a.players[11].z=0;
  a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Fire; a.boss.timer=30; a.boss.x=0; a.boss.z=-2;
  auto in=live(4095); in[11].guard=true; a.step(in);
  require((a.players[11].events&32u)!=0,"guarded Fire still sets the damage bit for slot 11");
  require((a.players[11].events&(1u<<24))!=0,"guarded Fire sets the guard-block bit for slot 11");
  require(a.guardBlocks[11]>0,"guarded Fire counts a guard block for slot 11");
 }
 {
  Arena a(true); a.setPresence(4095); scatter(a);
  a.players[11].x=0; a.players[11].z=0;
  a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Fire; a.boss.timer=30; a.boss.x=0; a.boss.z=-2;
  auto in=live(4095); a.step(in);
  require((a.players[11].events&(1u<<24))==0,"unguarded Fire never sets the guard-block bit");
 }
 std::cout<<"haptic-events checks="<<checks<<" PASS\n";
}

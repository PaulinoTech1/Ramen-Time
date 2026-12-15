#include "gameplay/opening.h"
#include "gameplay/checkpoint.h"
#include "gameplay/environment.h"
#include <cstdlib>
#include <iostream>
namespace {
int checks{};
void require(bool ok,const char* why) { ++checks; if(!ok) { std::cerr<<"market-space FAIL: "<<why<<'\n'; std::exit(1); } }
using namespace ramen;
std::array<Input,12> idle() { std::array<Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
}
int main() {
 for(float aspect:{16.f/9.f,2243.f/1080.f,21.f/9.f}) {
  float halfWidth=marketViewHalfHeight(aspect)*aspect;
  require(kMarketFloorHalfWidth<halfWidth,"entire hall fits the normal indoor camera");
  require(kMarketPlayerHalfWidth/halfWidth<.96f,"walkable side areas remain on screen");
  float oldMargin=1.f-8.f/(std::max(6.4f,9.f/aspect)*aspect);
  float newMargin=1.f-kMarketFloorHalfWidth/halfWidth;
  require(newMargin<oldMargin*.5f,"side dead space is less than half the old framing");
 }
 {
  MarketOpening room=MarketOpening::newGame(); room.stage=OpeningStage::InsideMarket;
  room.arrivalPage=kArrivalPages; // inside the Market the arrival story is finished (opening depth 4 validity)
  room.walkers[0]={8.f,2.5f}; room.moveWalker(0,1,0);
  require(room.walkers[0].x==9.f && validOpening(room),"new east room area is walkable and valid");
  MarketOpening restored;
  require(loadOpeningState(saveOpeningState(room),restored) && restored.walkers[0].x==9.f,"position beyond the old wall survives save/load");
  room.moveWalker(0,100,0); require(room.walkers[0].x==kMarketPlayerHalfWidth,"new wall still clamps movement");
  require(MarketOpening::blockedWalking(true,8,1),"outer table has collision");
  MarketOpening outside=MarketOpening::newGame(); outside.moveWalker(0,100,0);
  require(outside.walkers[0].x==6.6f,"outside boundaries remain unchanged");
  room.walkers[0]={0,4.25f}; auto in=idle(); in[0].z=1;
  for(int t=0;t<10 && room.stage==OpeningStage::InsideMarket;t++) room.stepWalking(in,1);
  require(room.stage==OpeningStage::OutsideMarket,"existing doorway remains reachable");
 }
 {
  Arena room(true); room.setPresence(1); room.players[0].x=9.2f; room.players[0].z=2; room.players[0].inventory=0;
  auto in=idle(); in[0].collect=true; room.step(in);
  require(room.players[0].x>7.f && room.players[0].inventory==5,"expanded arena side floor has reachable egg supplies");
  require(room.targetHealth==600 && room.phaseMaxHealth==600,"widening does not increase boss HP");
  room.eggs[0]={8.2f,0,3,0,0,0,true,10}; room.step(idle());
  require(room.eggs[0].active && room.eggs[0].x>8.f,"eggs cross the old projectile boundary");
  Arena restored;
  require(loadArenaState(saveArenaState(room),restored) && restored.wideArena && restored.players[0].x>7.f,"extended arena state roundtrips");
  Arena small; require(small.playerHalfWidth()==7.f && !small.nearSupply(9.2f,2),"unrelated small arenas keep their boundaries");
  Arena old(true); old.players[0].x=6.8f;
  StateWriter writer; writer.version=4; fields(writer,old); const auto payload=writer.stream.str();
  require(loadArenaState("RTARENA 4 "+std::to_string(stateHash(payload))+"\n"+payload,restored) && restored.wideArena && restored.players[0].x==6.8f,"v4 save migrates without moving the player");
  old.players[0].x=9.f; StateWriter bad; bad.version=4; fields(bad,old); const auto invalid=bad.stream.str();
  const auto before=saveArenaState(restored);
  require(!loadArenaState("RTARENA 4 "+std::to_string(stateHash(invalid))+"\n"+invalid,restored) && before==saveArenaState(restored),"legacy coordinate rejection stays strict and transactional");
 }
 {
  MarketOpening old=MarketOpening::newGame(); old.stage=OpeningStage::InsideMarket; old.walkers[0]={6.f,2.5f};
  auto version2=[](const MarketOpening& state) {
   auto current=saveOpeningState(state);auto payload=current.substr(current.find('\n')+1);
   // RTOPEN 2 predates the arrival-page field AND the 12-player expansion: keep 9 scalars + 4 walkers (17 tokens).
   int kept=0;for(std::size_t i=0;i<payload.size();i++) if(payload[i]==' ' && ++kept==17) { payload.resize(i+1); break; }
   return "RTOPEN 2 "+std::to_string(openingHash(payload))+"\n"+payload;
  };
  std::string legacy=version2(old); MarketOpening restored;
  require(loadOpeningState(legacy,restored) && restored.walkers[0].x==6.f,"v2 opening position is retained");
  old.walkers[0].x=9.f; legacy=version2(old);
  require(!loadOpeningState(legacy,restored),"new side coordinates cannot masquerade as a legacy opening");
 }
 {
  GoldenChicken boss; std::array<CombatantView,12> party{};
  for(int i=0;i<4;i++) party[i]={-9.f+6.f*float(i),2.f,true};
  boss.startTelegraph(BossAttack::Scramble,party,0);
  for(const auto& p:party) { if(!p.active) continue; bool marked=false; for(int m=0;m<4;m++) marked=marked || GoldenChicken::distance2(p.x,p.z,boss.mark2X[m],boss.mark2Z[m])<.001f; require(marked,"party-aware attack warns every player at their own position"); }
  boss.startTelegraph(BossAttack::Electric,party,0);
  while(boss.state==BossState::Telegraph) boss.step(party);
  int active=0; for(const auto& egg:boss.volley) if(egg.active) ++active;
  require(active==3 && boss.orbActive,"four-player volley is bounded to four visible projectiles");
  Arena snapshot(true); snapshot.setPresence(15); snapshot.phaseMaxHealth=snapshot.targetHealth=1950; snapshot.encounterPartySize=4; snapshot.boss=boss;
  Arena restored;
  require(loadArenaState(saveArenaState(snapshot),restored),"active volley and party scaling roundtrip");
  require(restored.encounterPartySize==4 && restored.boss.volley[2].active,"restored volley retains every projectile");
  boss.step(party);
  require(boss.danger(boss.volley[0].x,boss.volley[0].z),"additional projectile uses swept collision");
  boss.beginTransition(2); active=0; for(const auto& egg:boss.volley) if(egg.active) ++active;
  require(active==0,"transition clears the volley before the QTE");
  party[1].active=party[2].active=party[3].active=false;
  boss.startTelegraph(BossAttack::Electric,party,0); while(boss.state==BossState::Telegraph) boss.step(party);
  active=0; for(const auto& egg:boss.volley) if(egg.active) ++active;
  require(active==0,"solo does not spawn ghost party targets");
 }
 {
  Arena party(true); party.setPresence(15); party.boss.x=party.boss.z=0;
  party.players[0].x=1; party.players[0].z=0;
  party.boss.state=BossState::Execute; party.boss.attack=BossAttack::Cluck; party.boss.timer=1;
  party.step(idle());
  require(party.encounterPartySize==4 && party.players[0].health==20,"party damage scales without one-hit killing a full-health player");
  require(party.phaseMaxHealth==1275,"party HP adds three half-steps and stops");
  party= Arena(true); party.setPresence(15); party.encounterPartySize=4; party.phaseMaxHealth=1950; party.targetHealth=400;
  party.boss.phase=2; party.boss.x=party.boss.z=0; party.boss.state=BossState::Execute; party.boss.attack=BossAttack::Scream; party.boss.timer=31; party.boss.screamSecond=true;
  party.players[0].x=2; party.players[0].z=0;
  for(int i=1;i<4;i++) { party.players[i].x=6; party.players[i].z=4; }
  party.step(idle()); require(party.players[0].health==52,"four-player scream uses scaled damage");
  for(int t=0;t<29;t++) party.step(idle());
  require(party.players[0].health==52,"a player stunned by the first pulse is not trapped into the second hit");
 }
 std::cout<<"market-space checks="<<checks<<" PASS\n";
}

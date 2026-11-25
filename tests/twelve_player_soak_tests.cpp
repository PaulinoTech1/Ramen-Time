#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"twelve_player_soak assertion failed: "<<why<<'\n'; std::exit(1); } }
std::uint32_t lcg(std::uint32_t& seed) { seed=seed*1664525u+1013904223u; return seed; }
// Deterministic 12-player arena soak: presence flapping, disconnects,
// collect edge bits, and real combat transitions. Returns a digest of
// the final state; two identical runs must agree exactly.
std::uint64_t arenaSoak() {
 Arena a(true);
 std::uint32_t seed=0x5eed1234u;
 unsigned presence=4095;
 std::uint64_t digest=0;
 for(int t=0;t<6000;t++) {
  // Presence flap schedule: drop slot 11, drop half the party, restore.
  if(t==1000) presence=4095u&~(1u<<11);
  if(t==2000) presence=0x555u;
  if(t==3000) presence=4095;
  if(t==4000) presence=1u<<11;
  if(t==5000) presence=4095;
  a.setPresence(presence);
  std::array<Input,12> in{};
  for(int i=0;i<12;i++) {
   const auto r=lcg(seed);
   auto& ip=in[static_cast<std::size_t>(i)];
   ip.connected=(r%17)!=0;
   ip.x=float(int((r>>4)%3)-1);
   ip.z=float(int((r>>8)%3)-1);
   ip.aimX=float(int((r>>12)%3)-1);
   ip.aimZ=float(int((r>>16)%3)-1);
   ip.fire=(r%5)==0;
   ip.dodge=(r%29)==0;
   ip.charge=(r%7)<3;
   ip.interact=(r%3)==0;
   ip.collect=(r%11)==0;
   ip.guard=(r%13)==0;
  }
  a.clearEvents();
  a.step(in);
  if(t%100==0) {
   for(const auto& p:a.players) {
    require(std::isfinite(p.x) && std::isfinite(p.z),"soak positions stay finite");
    require(p.health>=0 && p.health<=400,"soak health stays in range");
    require(p.inventory>=0 && p.inventory<=24,"soak inventory stays in range");
    require(p.reviveTarget>=-1 && p.reviveTarget<12,"soak revive target stays in range");
   }
   require(a.targetHealth>=0 && a.targetHealth<=a.phaseMaxHealth,"soak boss health stays in range");
   require(a.boss.target>=-1 && a.boss.target<12,"soak boss target stays in range");
  }
 }
 for(const auto& p:a.players) digest=digest*31u+static_cast<std::uint64_t>(p.health*7+p.inventory+static_cast<int>(p.x*100.f)+static_cast<int>(p.z*100.f));
 digest=digest*31u+static_cast<std::uint64_t>(a.targetHealth);
 digest=digest*31u+static_cast<std::uint64_t>(a.ticks);
 return digest;
}
std::uint64_t worldSoak() {
 DistrictWorld w;
 w.enter(4095);
 std::uint32_t seed=0x77aa11u;
 std::uint64_t digest=0;
 for(int t=0;t<3000;t++) {
  std::array<Input,12> in{};
  for(int i=0;i<12;i++) {
   const auto r=lcg(seed);
   auto& ip=in[static_cast<std::size_t>(i)];
   ip.connected=true;
   ip.x=float(int((r>>3)%3)-1)*0.9f;
   ip.z=float(int((r>>6)%3)-1)*0.9f;
   ip.interact=(r%97)==0;
   ip.collect=(r%89)==0;
  }
  const unsigned presence=(t>=1500 && t<2000)?0x0f0u:4095u;
  w.step(in,presence);
  if(t%250==0) {
   for(const auto& wk:w.walkers) {
    require(std::isfinite(wk.x) && std::isfinite(wk.z),"world soak walkers stay finite");
    require(std::abs(wk.x)<=7.f && std::abs(wk.z)<=6.1f,"world soak walkers stay in bounds");
   }
  }
 }
 for(const auto& wk:w.walkers) digest=digest*31u+static_cast<std::uint64_t>(static_cast<int>(wk.x*100.f)+static_cast<int>(wk.z*100.f)+1000);
 digest=digest*31u+static_cast<std::uint64_t>(w.visits[0]+w.visits[1]*3);
 return digest;
}
}
int main() {
 const auto d1=arenaSoak();
 const auto d2=arenaSoak();
 require(d1==d2,"arena soak is deterministic across runs");
 require(d1!=0,"arena soak digest is non-trivial");
 const auto w1=worldSoak();
 const auto w2=worldSoak();
 require(w1==w2,"world soak is deterministic across runs");
 // Session soak: 12 players through the real Session step, with a
 // mid-soak save/restore round-trip that must preserve the fight.
 {
  Session s;
  s.opening=MarketOpening::afterOrder();
  s.applyBuilds();
  std::uint32_t seed=0x1234567u;
  for(int t=0;t<1200;t++) {
   std::array<Input,12> in{};
   for(int i=0;i<12;i++) {
    const auto r=lcg(seed);
    auto& ip=in[static_cast<std::size_t>(i)];
    ip.connected=(r%13)!=0;
    ip.x=float(int((r>>4)%3)-1);
    ip.z=float(int((r>>7)%3)-1);
    ip.fire=(r%5)==0;
    ip.interact=(r%11)==0;
   }
   s.step(in,4095);
   if(t==600) {
    const auto arenaText=saveArenaState(s.arena);
    const auto levelText=saveLevels(s.levels);
    Session restored;
    restored.opening=MarketOpening::afterOrder();
    require(restored.restoreLevels(levelText),"soak restore levels");
    require(loadArenaState(arenaText,restored.arena),"soak restore arena");
    require(restored.arena.targetHealth==s.arena.targetHealth,"soak restore preserves boss health");
    require(restored.arena.players[11].x==s.arena.players[11].x,"soak restore preserves slot 11");
   }
  }
  require(s.arena.ticks>0,"session soak advanced the arena");
 }
 // QTE soak, phase 1 (L-A1 leave): a group mash prompt with all 12
 // present; slot 5 LEAVES (its presence bit drops) mid-prompt and is
 // removed from the target set; the rest finish and it resolves.
 {
  QteSequence q;
  QtePrompt p{}; p.action=QteAction::Mash; p.targetPlayer=-1; p.mashThreshold=3; p.windowTicks=90;
  require(q.begin(&p,1,true),"group mash begins");
  std::array<Input,12> in{};
  for(auto& i:in) i.connected=true;
  unsigned presence=4095;
  bool resolved=false;
  for(int t=0;t<200 && !resolved;t++) {
   for(int i=0;i<12;i++) in[static_cast<std::size_t>(i)].dodge=(t%2==0);
   if(q.state==QteState::AwaitingInput && presence==4095) presence=4095u&~(1u<<5);
   q.step(in,presence);
   if(q.state==QteState::ResultAnimation || q.state==QteState::NextSequenceOrFinish || q.state==QteState::ReturnToGameplay) resolved=true;
  }
  require(resolved,"group mash resolves after a leave");
  require(!q.promptTargets[5],"leaver is removed from the target set");
  require(q.results[0].success && q.results[11].success,"remaining players succeed the group mash");
 }
 // QTE soak, phase 2 (A-A7 suspension): slot 5's controller drops
 // (connected=false) while its presence bit stays set. The deadline
 // suspends: the prompt must neither resolve nor fail until the
 // controller returns, well past the 90-tick window.
 {
  QteSequence q;
  QtePrompt p{}; p.action=QteAction::Mash; p.targetPlayer=-1; p.mashThreshold=3; p.windowTicks=90;
  require(q.begin(&p,1,true),"suspension mash begins");
  std::array<Input,12> in{};
  for(auto& i:in) i.connected=true;
  in[5].connected=false;
  for(int t=0;t<120;t++) {
   for(int i=0;i<12;i++) in[static_cast<std::size_t>(i)].dodge=(t%2==0);
   q.step(in,4095);
  }
  require(q.state==QteState::AwaitingInput,"deadline suspends while a target is disconnected");
  require(q.everDisconnected[5],"disconnected target is recorded");
  in[5].connected=true;
  bool resolved=false;
  for(int t=0;t<60 && !resolved;t++) {
   for(int i=0;i<12;i++) in[static_cast<std::size_t>(i)].dodge=(t%2==0);
   q.step(in,4095);
   if(q.state==QteState::ResultAnimation || q.state==QteState::NextSequenceOrFinish || q.state==QteState::ReturnToGameplay) resolved=true;
  }
  require(resolved,"suspended prompt resolves after reconnect");
 }
 std::cout<<"twelve_player_soak checks="<<checks<<" arena_digest="<<d1<<" world_digest="<<w1<<"\n";
 return 0;
}

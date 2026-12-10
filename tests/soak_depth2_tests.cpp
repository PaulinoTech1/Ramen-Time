// Soak depth pass 2 (2026-12-10): long-run stability invariants.
//
// Timer-freeze regression: the banner dwell, the boss-order arm window,
// and the district-shop XP cooldown used to tick only in the exploration
// branch, so they froze for whole fights and modal visits while the
// world clock advanced: a 90-tick TEAM OPENING banner stayed up for an
// entire fight, an armed order outlived a Bowl Builder visit and could
// confirm stale on return, and the shop cooldown text promised seconds
// that never elapsed outside exploration. All three now tick with the
// clock on every sim tick (suite/video consume no sim ticks and stay
// frozen by design; tutorial/epilogue keep their own decrement).
//
// Plus soak invariants: 120,000 exploration ticks with presence churn
// (banner length bounded, clock valid, walkers finite), 30 repeated
// rests (one day each, clock valid, morning named), and 20,000 ticks of
// join/leave churn (banner bounded, never grows without limit).
#include "gameplay/session.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"soak_depth2 assertion failed: "<<why<<'\n'; std::exit(1); } }
std::array<Input,12> solo() { std::array<Input,12> in{}; in[0].connected=true; return in; }
void armTimers(Session& s) {
 s.ambientText="TEAM OPENING +25%!"; s.ambientTextTicks=90;
 s.pendingBossChallenge=BossId::KettleWarden; s.pendingBossChallengeTicks=300; s.pendingBossChallengeBy=0;
 s.shopCooldownTicks[0]=3600;
}
void requireTimersElapsed(Session& s,const char* branch) {
 require(s.ambientTextTicks==0 && s.ambientText.empty(),branch);
 require(!s.pendingBossChallenge.has_value() && s.pendingBossChallengeTicks==0,branch);
 require(s.shopCooldownTicks[0]==3200,branch); // 400 ticks elapsed of 3600
}
} // namespace
int main() {
 // Timer freeze regression across the branches that used to freeze.
 {
  Session s; s.opening=MarketOpening::afterOrder(); s.world.enter(1); s.builder.open=true;
  armTimers(s); for(int t=0;t<400;t++) s.step(solo(),1);
  requireTimersElapsed(s,"builder branch ticks banner/arm/cooldown");
 }
 {
  Session s; s.opening=MarketOpening::afterOrder(); s.world.enter(1); s.progress.shopOpen=true;
  armTimers(s); for(int t=0;t<400;t++) s.step(solo(),1);
  requireTimersElapsed(s,"shop branch ticks banner/arm/cooldown");
 }
 {
  Session s; s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  armTimers(s); for(int t=0;t<400;t++) s.step(solo(),1);
  requireTimersElapsed(s,"fight branch ticks banner/arm/cooldown");
 }
 {
  Session s; s.opening=MarketOpening::afterOrder(); s.world.enter(1);
  armTimers(s); for(int t=0;t<400;t++) s.step(solo(),1);
  requireTimersElapsed(s,"exploration still ticks banner/arm/cooldown");
 }
 // Long exploration soak with presence churn: state stays bounded.
 {
  Session s; s.opening=MarketOpening::afterOrder();
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(4095);
  s.meal.beginFight(); s.progress.result=RunResult::Victory; s.progress.victories=1; s.progress.openingVictory=true;
  s.campaign.campaignId=1; s.world.enter(4095);
  std::uint32_t seed=0x50a4u;
  std::size_t maxAmbient=0;
  for(int t=0;t<120000;t++) {
   std::array<Input,12> in{};
   for(int i=0;i<12;i++) {
    seed=seed*1664525u+1013904223u; const auto r=seed;
    auto& ip=in[static_cast<std::size_t>(i)];
    ip.connected=true;
    ip.x=float(int((r>>8)%3)-1); ip.z=float(int((r>>12)%3)-1);
    ip.interact=(r%3)==0; ip.collect=(r%11)==0; ip.dodge=(r%31)==0;
   }
   const unsigned presence=(t%5000>=4500)?0x555u:4095u;
   s.step(in,presence);
   maxAmbient=std::max(maxAmbient,s.ambientText.size());
   if(t%10000==0) {
    require(validWorldClock(s.clock),"clock stays valid through the soak");
    require(s.ambientTextTicks>=0 && s.ambientTextTicks<=600,"banner dwell stays bounded");
    for(const auto& wk:s.world.walkers)
     require(std::isfinite(wk.x) && std::isfinite(wk.z),"walkers stay finite through the soak");
   }
  }
  require(maxAmbient<2000,"banner text never grows without limit");
  require(validWorldClock(s.clock),"clock valid at soak end");
 }
 // Repeated rest: exactly one day each, morning named, clock valid.
 {
  Session s; s.opening=MarketOpening::afterOrder();
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight(); s.progress.result=RunResult::Victory; s.progress.victories=1; s.progress.openingVictory=true;
  s.campaign.campaignId=1; s.world.enter(1);
  require(s.openCounter(),"counter opens for repeated rest");
  const int startDay=s.clock.day;
  for(int i=0;i<30;i++) {
   require(s.restUntilMorning(),"repeated rest succeeds at the counter");
   require(s.clock.day==startDay+i+1,"each rest advances exactly one day");
   require(s.clock.minuteOfDay==480,"rest lands at 08:00");
   require(validWorldClock(s.clock),"clock valid after rest");
   require(s.ambientText.rfind("Morning. Day ",0)==0,"rest names the morning");
  }
 }
 // Join/leave churn every tick: banner replaced, never appended forever.
 {
  Session s; s.opening=MarketOpening::afterOrder(); s.world.enter(4095);
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  std::size_t maxAmbient=0;
  for(int t=0;t<20000;t++) {
   s.step(in,(t%2)?4095u:1u);
   maxAmbient=std::max(maxAmbient,s.ambientText.size());
  }
  require(maxAmbient<2000,"join/leave churn banner stays bounded");
  require(validWorldClock(s.clock),"clock valid after churn");
 }
 std::cout<<"soak_depth2 checks="<<checks<<"\n";
 return 0;
}

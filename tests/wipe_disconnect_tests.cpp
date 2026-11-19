// F4 wipe/defeat with disconnected/reserved slots (Grok Bot G-070, 2026-11-19):
// the fight NEVER ended when every CONNECTED player was down while a reserved
// DISCONNECTED slot existed, because all three wipe/defeat checks counted a
// present-but-disconnected slot (health above 0, untouchable: every damage
// path requires connected) as living. The fix: a present slot counts as
// living only while connected (fightOver, CampaignProgress::observe, and the
// regional wipe tail), with a ticks==0 fallback in fightOver/observe where
// connected is still its never-stepped default.
// Defeat timing (the N bound): observe runs once per fight-branch tick after
// Arena::step, so a wipe with no cinematic active records Defeat on the
// FIRST tick after the last connected player goes down: N = 1 tick (1/60 s).
// A phase-transition cinematic can delay the handoff (QTE suspend is bounded
// at 600 ticks / 10 s, qte.h), but no cinematic runs in these scenarios.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static long checks=0;
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void tick(Session& s,const Inputs& in,unsigned presence=15) { s.arena.setPresence(presence); s.step(in,presence); }
static void finishOpening(Session& s) {
 int guard=0;
 while(!s.opening.fightReady() && guard++<100000) { auto in=idle(); for(int t=0;t<ramen::kOpeningMinLineTicks;t++) tick(s,in); in[0].interact=true; tick(s,in); tick(s,idle()); }
 require(s.opening.fightReady(),"the opening reaches the fight");
}
// Resolve the regional entrance cinematic the way a player would.
static void skipIntro(Session& s,unsigned presence) {
 int t=0;
 for(;t<60 && s.cinematicDef==nullptr;++t) s.step(idle(),presence);
 if(s.cinematicDef==nullptr) return;
 t=0; for(;t<500 && s.cinematic.state!=QteState::AwaitingInput;++t) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 t=0; for(;t<1000 && s.cinematicDef!=nullptr;++t) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
static void winFight(Session& s) { s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true; s.arena.boss.defeat(); s.arena.boss.ordinary=true; tick(s,idle()); }
int main() {
 { // fightOver/observe on a never-stepped arena keep the old health-only
  // reading: connected is still its default (false) there.
  Arena fresh=makeOpeningFight(); fresh.setPresence(15);
  require(fresh.ticks==0,"a fresh arena has never stepped");
  require(!fightOver(fresh),"a fresh arena with living players is not over");
  CampaignProgress p;
  require(!p.observe(fresh,15),"observe on a fresh arena with living players records nothing");
  for(auto& pl:fresh.players) pl.health=0;
  require(fightOver(fresh),"a fresh arena with every player down is over");
  require(p.observe(fresh,15) && p.result==RunResult::Defeat && p.defeats==1,"observe on a fresh arena with every player down records the defeat");
 }
 { // D1 compatibility: a lone DISCONNECTED-but-living player is paused, not
  // defeated. Nobody is down, so there is no loss to record; the fight
  // waits for the reclaim. (The D1 session test pins the same over 2000
  // ticks with poison; this block pins the rule at the wipe-check level.)
  HEAP_SESSION(s); finishOpening(s);
  auto in=idle(); in[0].connected=false; // the sole player drops, alive
  s.arena.players[0].health=100;
  for(int t=0;t<600;t++) tick(s,in,1);
  require(s.progress.result==RunResult::Active,"a lone disconnected living player records no defeat");
  require(!fightOver(s.arena),"fightOver agrees: paused, not wiped");
  require(s.arena.players[0].health==100,"the disconnected player takes no damage while paused");
 }
 { // (a) G-070: every connected player down + reserved disconnected slots.
  HEAP_SESSION(s); finishOpening(s);
  auto in=idle(); in[2].connected=false; in[3].connected=false; // P3,P4 reserved
  s.arena.players[0].health=0; s.arena.players[1].health=0; // connected party down
  s.arena.players[2].health=100; s.arena.players[3].health=100; // reserved slots untouched
  tick(s,in,15);
  require(s.progress.result==RunResult::Defeat,"defeat records on the first tick after the connected wipe (N=1 tick)");
  require(s.progress.defeats==1,"the defeat counts once");
  require(fightOver(s.arena),"fightOver agrees: the fight is over");
  require(s.arena.players[2].health==100 && s.arena.players[3].health==100,"the reserved slots still hold health: the old reading would have stalled here");
 }
 { // (a) negative: one connected player alive keeps the fight going, even
  // with reserved slots present, for 60 ticks.
  HEAP_SESSION(s); finishOpening(s);
  auto in=idle(); in[2].connected=false; in[3].connected=false;
  s.arena.players[0].health=0; s.arena.players[2].health=100; s.arena.players[3].health=100;
  for(int t=0;t<60;t++) { s.arena.players[1].health=100; tick(s,in,15); }
  require(s.progress.result==RunResult::Active,"one living connected player keeps the fight active");
  require(!fightOver(s.arena),"fightOver agrees: the fight is live");
 }
 { // (b) disconnect DURING a downed state: the wipe resolves to defeat.
  HEAP_SESSION(s); finishOpening(s);
  s.arena.players[0].health=0; s.arena.players[1].health=0; // P1,P2 down
  auto in=idle(); tick(s,in,15); // P3,P4 alive and connected
  require(s.progress.result==RunResult::Active,"two down, two alive: still active");
  s.arena.players[2].health=0; in[3].connected=false; // P3 goes down, P4 drops
  tick(s,in,15);
  require(s.progress.result==RunResult::Defeat,"disconnect during a downed state resolves to defeat on the next tick");
  require(fightOver(s.arena),"fightOver agrees after the mid-fight disconnect");
 }
 { // (b) reverse order: the disconnect lands first, then the last connected
  // player goes down.
  HEAP_SESSION(s); finishOpening(s);
  s.arena.players[0].health=0; s.arena.players[1].health=0;
  auto in=idle(); in[3].connected=false; // P4 drops while P3 is alive
  tick(s,in,15);
  require(s.progress.result==RunResult::Active,"a disconnect alone does not end the fight while a connected player lives");
  s.arena.players[2].health=0; // last connected player goes down
  tick(s,in,15);
  require(s.progress.result==RunResult::Defeat,"the last connected player going down ends the fight");
 }
 { // Reconnect rescues: a reserved slot that reconnects before the defeat
  // tick is living again, so the fight continues.
  HEAP_SESSION(s); finishOpening(s);
  s.arena.players[0].health=0; s.arena.players[1].health=0;
  auto in=idle(); in[2].connected=false; in[3].connected=false;
  in[2].connected=true; // P3 reclaims its pad before the tick
  s.arena.players[2].health=100;
  tick(s,in,15);
  require(s.progress.result==RunResult::Active,"a reconnected slot is living again: no false defeat");
  require(!fightOver(s.arena),"fightOver agrees after the reclaim");
 }
 { // Victory path untouched: reserved slots do not block a win.
  HEAP_SESSION(s); finishOpening(s);
  auto in=idle(); in[2].connected=false; in[3].connected=false;
  winFight(s);
  require(s.progress.result==RunResult::Victory,"victory still records with reserved slots present");
  require(s.progress.victories==1,"the victory counts once");
 }
 { // Regional wipe with a reserved slot: the Kettle Warden fight ends and
  // offers the wipe retry (A8).
  HEAP_SESSION(s); finishOpening(s);
  require(s.startRegionalFight(BossId::KettleWarden,15),"the Kettle Warden fight starts");
  skipIntro(s,15);
  auto in=idle(); in[2].connected=false; in[3].connected=false;
  s.regional->arena().players[0].health=0; s.regional->arena().players[1].health=0;
  s.regional->arena().players[2].health=100; s.regional->arena().players[3].health=100;
  s.step(in,15);
  require(!s.regional.has_value(),"the regional wipe ends the encounter on the first tick");
  require(s.regionalWipeRetry.has_value() && *s.regionalWipeRetry==BossId::KettleWarden,"the wipe offers the retry for the wiped boss");
 }
 { // Regional negative: one connected player alive keeps the regional
  // fight going with a reserved slot present.
  HEAP_SESSION(s); finishOpening(s);
  require(s.startRegionalFight(BossId::KettleWarden,15),"the Kettle Warden fight starts");
  skipIntro(s,15);
  auto in=idle(); in[2].connected=false; in[3].connected=false;
  s.regional->arena().players[0].health=0; s.regional->arena().players[2].health=100; s.regional->arena().players[3].health=100;
  for(int t=0;t<30 && s.regional.has_value();t++) { s.regional->arena().players[1].health=100; s.step(in,15); }
  require(s.regional.has_value(),"one living connected player keeps the regional fight active");
  require(!s.regionalWipeRetry.has_value(),"no wipe retry is offered while the fight is live");
 }
 std::cout<<checks<<" wipe-disconnect checks passed\n";
 return 0;
}

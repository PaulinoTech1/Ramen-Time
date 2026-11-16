// Disconnect-modal fairness (audit 2026-11-15, defects D1-D5): a dropped
// controller must never cost health, a dodge, or a stuck overlay, and a
// reconnect must never be judged on a window the disconnect stole. D6
// (hunger decay presence-gating) is EXCLUDED: a product call for Boss,
// flagged not fixed, untouched here.
// D1: poison neither ticks nor spreads for disconnected players.
// D2: the close-QTE caller honors everDisconnected (H-2).
// D3: the phase-cinematic callers judge fair failures (everFairFailed),
// so a disconnect-tainted failure never costs the ring dodge while a
// later fair failure still does. NOTE on the converse: production
// Phoenix runs stopOnMiss, which excludes a player who failed prompt 1
// from prompt 2 entirely, so "tainted fail then fair fail" is
// unreachable through the production path; the converse is pinned at the
// accumulator level with stopOnMiss=false, where both prompts judge
// every player.
// D4: a map-owner disconnect closes the overlay within one tick.
// D5: the Fourth Egg / regional-intro callers honor everDisconnected.
#include <cmath>
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void enterEntrance(Session& s) { s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=0; }
static void runToFight(Session& s,Inputs in,unsigned presence) {
 int ticks=0; for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(in,presence);
 require(s.opening.fightReady(),"the opening reaches the fight");
}
static void awaitPrompt(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the prompt opens");
}
static void awaitFinish(Session& s,unsigned presence) {
 int qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the QTE finishes and the cinematic is consumed");
}
static void stageRing(Session& s,unsigned presence) {
 for(int i=0;i<4;i++) if((presence&(1u<<i))!=0) {
  s.arena.players[i].health=100;
  s.arena.players[i].x=-0.75f+0.5f*static_cast<float>(i);
  s.arena.players[i].z=-2.f;
 }
}
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}

// --- D1: poison vs disconnect, at the Arena level ---
static void poisonArenaTests() {
 {
  Arena a(true); a.setPresence(3);
  a.boss.state=BossState::Recovery; a.boss.timer=10000;
  a.soy[0]=Soy::None; a.soy[1]=Soy::None;
  a.players[0].poisonDoses=2; a.players[0].poisonTicks=17;
  a.players[0].x=0; a.players[0].z=0;
  a.players[1].x=0.5f; a.players[1].z=0;
  auto in=idle(); in[0].connected=false;
  for(int t=0;t<600;t++) a.step(in);
  require(a.players[0].health==100,"D1: a disconnected poisoned player takes no poison damage (combat)");
  require(a.players[0].poisonDoses==2,"D1: doses stay intact while disconnected");
  require(a.players[0].poisonTicks==17,"D1: the poison clock freezes while disconnected");
  require(a.players[1].poisonDoses==0,"D1: a disconnected carrier infects nobody");
  in[0].connected=true; a.step(in);
  require(a.players[1].poisonDoses==1,"D1: contagion resumes on the first connected tick");
  for(int t=0;t<29;t++) a.step(in);
  require(a.players[0].health==98,"D1: poison ticks resume on reconnect with doses intact");
 }
 {
  // Control: both connected, the carrier infects and ticks as before.
  Arena a(true); a.setPresence(3);
  a.boss.state=BossState::Recovery; a.boss.timer=10000;
  a.soy[0]=Soy::None; a.soy[1]=Soy::None;
  a.players[0].poisonDoses=2; a.players[0].x=0; a.players[0].z=0;
  a.players[1].x=0.5f; a.players[1].z=0;
  auto in=idle();
  a.step(in);
  require(a.players[1].poisonDoses==1,"D1 control: a connected carrier infects an adjacent teammate");
  for(int t=0;t<29;t++) a.step(in);
  require(a.players[0].health==98,"D1 control: a connected carrier takes poison damage");
 }
 {
  // Non-combat (regional) poison: same gate, including the Garlic variant.
  Arena a(false); a.setPresence(1);
  a.boss.state=BossState::Recovery; a.boss.timer=10000;
  a.soy[0]=Soy::None; a.players[0].poisonDoses=1;
  auto in=idle(); in[0].connected=false;
  for(int t=0;t<600;t++) a.step(in);
  require(a.players[0].health==100 && a.players[0].poisonDoses==1,"D1: regional poison does not tick while disconnected");
  Arena g(false); g.setPresence(1);
  g.boss.state=BossState::Recovery; g.boss.timer=10000;
  g.soy[0]=Soy::Garlic; g.players[0].poisonDoses=2;
  for(int t=0;t<600;t++) g.step(in);
  require(g.players[0].health==100,"D1: Garlic poison does not tick while disconnected");
 }
 {
  // Partial disconnect: the connected player still takes boss damage
  // (the gate is per-player, not a global freeze). The boss is in
  // Recovery here, so this pins the poison side only: the connected
  // carrier ticks while the disconnected one does not.
  Arena a(true); a.setPresence(3);
  a.boss.state=BossState::Recovery; a.boss.timer=10000;
  a.soy[0]=Soy::None; a.soy[1]=Soy::None;
  a.players[0].poisonDoses=2; a.players[1].poisonDoses=2;
  a.players[0].x=0; a.players[0].z=0; a.players[1].x=4; a.players[1].z=4;
  auto in=idle(); in[0].connected=false;
  for(int t=0;t<60;t++) a.step(in);
  require(a.players[0].health==100,"D1: the disconnected carrier takes no damage while the connected one does");
  require(a.players[1].health==96,"D1: the connected carrier ticks normally during a partial disconnect");
 }
}

// --- D1 at the Session level: 2000 ticks poisoned + disconnected, no defeat ---
static void poisonSessionTests() {
 {
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.soy[0]=Soy::None;
  s.arena.players[0].health=100; s.arena.players[0].poisonDoses=2;
  s.arena.players[0].x=5; s.arena.players[0].z=4;
  s.arena.boss.state=BossState::Recovery; s.arena.boss.timer=10000;
  s.closeQteCooldown=300;
  auto in=idle(); in[0].connected=false;
  for(int t=0;t<2000;t++) s.step(in,1);
  require(s.arena.players[0].health==100,"D1: 2000 ticks poisoned and disconnected costs no health through Session::step");
  require(s.progress.result==RunResult::Active,"D1: no defeat is recorded for a disconnected poisoned player");
  require(s.arena.targetHealth>0,"D1: the fight is still active after the disconnect");
 }
 {
  // Control: the same 300 ticks connected cost exactly the poison ticks.
  Session s; enterEntrance(s); runToFight(s,idle(),1);
  s.arena.soy[0]=Soy::None;
  s.arena.players[0].health=100; s.arena.players[0].poisonDoses=2;
  s.arena.players[0].x=5; s.arena.players[0].z=4;
  s.arena.boss.state=BossState::Recovery; s.arena.boss.timer=10000;
  s.closeQteCooldown=300;
  for(int t=0;t<300;t++) s.step(idle(),1);
  require(s.arena.players[0].health==80,"D1 control: poison ticks through Session::step while connected");
 }
}

// --- D2: close-QTE unfair fail ---
static void armCloseQte(Session& s,Inputs in) {
 s.opening=MarketOpening::afterOrder(); s.fortune.page=3; s.arena.setPresence(1);
 s.arena.boss.phase=2; s.arena.boss.state=BossState::Approach; s.arena.ticks=0; s.closeQteCooldown=0;
 s.arena.players[0].x=s.arena.boss.x; s.arena.players[0].z=s.arena.boss.z+1.5f;
 for(unsigned seed=0;seed<100;seed++){ s.arena.boss.seed=seed; if(s.startCloseQte(in,1)) break; }
 require(s.cinematicActive(),"D2: a valid seed starts the proximity event");
}
static void closeQteTests() {
 {
  Session s; armCloseQte(s,idle());
  awaitPrompt(s,1);
  const int window=s.cinematic.activePrompt().windowTicks;
  require(window>=20,"D2: the close-QTE window leaves room for a 5-tick remainder");
  int qt=0; for(;qt<300 && s.cinematic.ticksInPrompt<window-5;qt++) s.step(idle(),1);
  require(s.cinematic.ticksInPrompt==window-5,"D2: the deadline runs to 5 ticks remaining before the drop");
  const float zBefore=s.arena.players[0].z;
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<10;t++) s.step(disc,1);
  require(s.cinematic.ticksInPrompt==window-5,"D2: the deadline suspends while disconnected");
  require(s.cinematic.everDisconnected[0],"D2: the prompt records the disconnect");
  awaitFinish(s,1);
  require(s.arena.players[0].health==100,"D2: a reconnect-then-fail close QTE deals no damage");
  require(s.arena.players[0].z==zBefore,"D2: a reconnect-then-fail close QTE does not throw the player");
 }
 {
  // Control: the same fail without a disconnect costs the scaled hit.
  Session s; armCloseQte(s,idle());
  awaitPrompt(s,1);
  awaitFinish(s,1);
  require(s.arena.players[0].health==65,"D2 control: a fair close-QTE fail costs exactly one scaled hit");
 }
}

// --- D3: Phoenix / Poltriumph fair-failure judging ---
static void phoenixTests() {
 {
  // Tainted fail prompt 1 + clean pass prompt 2 (via the survivor):
  // the disconnect-tainted failure costs no ring dodge.
  Session s; enterEntrance(s); runToFight(s,idle(),3); stageRing(s,3);
  s.arena.targetHealth=0; s.step(idle(),3);
  awaitPrompt(s,3);
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<20;t++) s.step(disc,3);
  auto dodge=idle(); dodge[0].connected=false; dodge[1].dodge=true; s.step(dodge,3);
  int qt=0; for(;qt<300 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),3);
  require(s.cinematic.state==QteState::ResultAnimation,"D3: the Phoenix Dodge prompt resolves on its deadline");
  require(!s.cinematic.results[0].success && s.cinematic.results[1].success,"D3: the disconnected player fails prompt 1, the survivor succeeds it");
  require(s.cinematic.everDisconnected[0],"D3: prompt 1 records the disconnect");
  awaitPrompt(s,3);
  require(s.cinematic.current==1,"D3: the survivor carries the sequence to prompt 2");
  require(s.cinematic.everFailed[0] && !s.cinematic.everFairFailed[0],"D3: a tainted failure is recorded in everFailed but not in everFairFailed");
  auto confirm=idle(); confirm[1].interact=true; s.step(confirm,3);
  awaitFinish(s,3);
  require(s.arena.boss.ringDodgeMask==3u,"D3: a tainted prompt-1 failure keeps the ring dodge");
  qt=0; for(;qt<500 && !(s.arena.boss.phase==2 && s.arena.boss.state==BossState::Approach);qt++) s.step(idle(),3);
  require(s.arena.boss.phase==2 && s.arena.boss.state==BossState::Approach,"D3: the transition completes");
  require(s.arena.players[0].health==100 && s.arena.players[1].health==100,"D3: neither player takes ring damage after a tainted failure");
 }
 {
  // Control: a FAIR prompt-1 failure still costs the dodge.
  Session s; enterEntrance(s); runToFight(s,idle(),3); stageRing(s,3);
  s.arena.targetHealth=0; s.step(idle(),3);
  awaitPrompt(s,3);
  auto dodge=idle(); dodge[1].dodge=true; s.step(dodge,3);
  int qt=0; for(;qt<300 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),3);
  require(s.cinematic.state==QteState::ResultAnimation,"D3 control: the Phoenix Dodge prompt resolves on its deadline");
  awaitPrompt(s,3);
  require(s.cinematic.everFairFailed[0],"D3 control: a fair failure is recorded in everFairFailed");
  auto confirm=idle(); confirm[1].interact=true; s.step(confirm,3);
  awaitFinish(s,3);
  require(s.arena.boss.ringDodgeMask==2u,"D3 control: a fair prompt-1 failure costs the ring dodge");
  qt=0; for(;qt<500 && !(s.arena.boss.phase==2 && s.arena.boss.state==BossState::Approach);qt++) s.step(idle(),3);
  require(s.arena.players[0].health<100 && s.arena.players[1].health==100,"D3 control: only the fair-failing player takes ring damage");
 }
 {
  // Accumulator converse (stopOnMiss=false, so both prompts judge every
  // player): tainted fail prompt 1 + FAIR fail prompt 2 excludes.
  Session s; enterEntrance(s); runToFight(s,idle(),3); stageRing(s,3);
  const auto* def=cinematicDefById("phoenix_awakening");
  require(def!=nullptr,"D3 converse: the Phoenix def resolves");
  s.cinematicDef=def; s.cinematic.begin(def->prompts,def->promptCount,false); s.cinematic.stopOnMiss=false; s.phaseCinematicTarget=-1;
  awaitPrompt(s,3);
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<20;t++) s.step(disc,3);
  auto dodge=idle(); dodge[0].connected=false; dodge[1].dodge=true; s.step(dodge,3);
  int qt=0; for(;qt<300 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),3);
  require(s.cinematic.state==QteState::ResultAnimation,"D3 converse: prompt 1 resolves");
  awaitPrompt(s,3);
  require(s.cinematic.current==1 && !s.cinematic.everFairFailed[0],"D3 converse: the tainted prompt-1 failure is not a fair failure");
  // Prompt 2: P0 stays connected and silent (fair fail), P1 confirms.
  auto confirm=idle(); confirm[1].interact=true; s.step(confirm,3);
  qt=0; for(;qt<300 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),3);
  qt=0; for(;qt<300 && s.cinematic.state!=QteState::ReturnToGameplay;qt++) s.step(idle(),3);
  require(s.cinematic.state==QteState::ReturnToGameplay,"D3 converse: the sequence reaches ReturnToGameplay before the outcome consumes it");
  require(s.cinematic.everFairFailed[0],"D3 converse: the fair prompt-2 failure is recorded");
  awaitFinish(s,3);
  require(s.arena.boss.ringDodgeMask==2u,"D3 converse: tainted fail + fair fail excludes the player from the dodge");
 }
 {
  // Poltriumph (the black-hole group mash): a disconnect-tainted mash
  // failure keeps the dodge, while the connected players who never
  // mash fail fairly and lose it.
  Session s; enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix();
  for(int i=0;i<3;i++) s.arena.players[i].health=100;
  s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.players[1].x=1; s.arena.players[1].z=0;
  s.arena.players[2].x=-1; s.arena.players[2].z=0;
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.phaseCinematicTarget==-1,"D3 Poltriumph: the mash names no ricochet target");
  awaitPrompt(s,7);
  require(s.cinematic.prompts[0].action==QteAction::Mash,"D3 Poltriumph: the ending QTE is the group mash");
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<20;t++) s.step(disc,7);
  int qt=0; for(;qt<300 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ResultAnimation,"D3 Poltriumph: the mash prompt resolves on its deadline");
  require(s.cinematic.everDisconnected[0],"D3 Poltriumph: the prompt records the disconnect");
  // The fair-failure accumulator runs at the END of ResultAnimation,
  // so the fairness assertions wait for ReturnToGameplay (the D3
  // converse pattern); asserting during ResultAnimation reads it
  // before it runs.
  qt=0; for(;qt<300 && s.cinematic.state!=QteState::ReturnToGameplay;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ReturnToGameplay,"D3 Poltriumph: the sequence reaches ReturnToGameplay before the outcome consumes it");
  require(s.cinematic.everFairFailed[1] && s.cinematic.everFairFailed[2],"D3 Poltriumph: the connected players who never mash fail fairly");
  require(!s.cinematic.everFairFailed[0],"D3 Poltriumph: the disconnect-tainted failure is not a fair failure");
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==1u,"D3 Poltriumph: a tainted mash failure keeps the ring dodge");
  qt=0; for(;qt<500 && !(s.arena.boss.phase==3 && s.arena.boss.state==BossState::Approach);qt++) s.step(idle(),7);
  require(s.arena.players[0].health==100,"D3 Poltriumph: the disconnected player takes no ring damage after a tainted failure");
  require(s.arena.players[1].health==51 && s.arena.players[2].health==51,"D3 Poltriumph: the fair failures take the ring damage");
 }
}

// --- D4: map-owner disconnect ---
static void mapTests() {
 {
  Session s; exploreIn(s,AreaId::Market,15);
  require(openMap(s.map,1) && s.map.open,"D4: player 2 opens the map");
  s.step(idle(),15);
  require(s.map.open && s.map.owner==1,"D4: the map stays open while its owner is connected");
  auto disc=idle(); disc[1].connected=false;
  s.step(disc,15);
  require(!s.map.open && s.map.owner==-1,"D4: the map closes within one tick when its owner disconnects (presence kept)");
 }
 {
  // A non-owner disconnect does not close the map.
  Session s; exploreIn(s,AreaId::Market,15);
  require(openMap(s.map,0) && s.map.open,"D4 control: player 1 opens the map");
  auto disc=idle(); disc[1].connected=false; disc[2].connected=false;
  s.step(disc,15);
  require(s.map.open && s.map.owner==0,"D4 control: a non-owner disconnect leaves the map open");
 }
 {
  // Owner reconnect control: the map stays open across connected ticks.
  Session s; exploreIn(s,AreaId::Market,15);
  require(openMap(s.map,1) && s.map.open,"D4 control: player 2 opens the map");
  for(int t=0;t<10;t++) s.step(idle(),15);
  require(s.map.open && s.map.owner==1,"D4 control: the map stays open while its owner stays connected");
 }
}

// --- D5: Fourth Egg / regional-intro unfair fail ---
static void fourthEggTests() {
 {
  Session s;
  const auto* def=cinematicDefById("fourth_egg");
  require(def!=nullptr,"D5: the Fourth Egg def resolves");
  s.cinematicDef=def; s.cinematic.begin(def->prompts,def->promptCount,true); s.cinematic.stopOnMiss=true;
  int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.stepCinematic(idle(),1);
  require(s.cinematic.state==QteState::AwaitingInput,"D5: the Fourth Egg prompt opens");
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<20;t++) s.stepCinematic(disc,1);
  qt=0; for(;qt<300 && !s.cinematic.finished;qt++) s.stepCinematic(idle(),1);
  require(s.cinematic.finished,"D5: the Fourth Egg prompt resolves");
  require(s.cinematic.everDisconnected[0],"D5: the prompt records the disconnect");
  require(!s.cinematic.results[0].disconnected,"D5: the reconnect clears the current-disconnected flag (the old caller judged only this)");
  s.applyFourthEggOutcome(1);
  require(s.arena.players[0].health==100,"D5: a reconnect-then-fail Fourth Egg deals no damage");
 }
 {
  // Control: a fair fail costs 20, floored at 1 HP (the tutorial rule).
  Session s;
  const auto* def=cinematicDefById("fourth_egg");
  s.cinematicDef=def; s.cinematic.begin(def->prompts,def->promptCount,true); s.cinematic.stopOnMiss=true;
  int qt=0; for(;qt<500 && !s.cinematic.finished;qt++) s.stepCinematic(idle(),1);
  require(s.cinematic.finished,"D5 control: the Fourth Egg prompt resolves");
  s.applyFourthEggOutcome(1);
  require(s.arena.players[0].health==80,"D5 control: a fair Fourth Egg fail costs 20");
  Session low;
  low.arena.players[0].health=15;
  low.cinematicDef=def; low.cinematic.begin(def->prompts,def->promptCount,true); low.cinematic.stopOnMiss=true;
  qt=0; for(;qt<500 && !low.cinematic.finished;qt++) low.stepCinematic(idle(),1);
  low.applyFourthEggOutcome(1);
  require(low.arena.players[0].health==1,"D5 control: the Fourth Egg floor holds at 1 HP");
 }
}
static void regionalIntroTests() {
 {
  Session s;
  require(s.startRegionalFight(BossId::KettleWarden,1),"D5 regional: the Kettle fight starts");
  const int before=s.regional->arena().players[0].health;
  int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.stepRegionalFight(idle(),1);
  require(s.cinematic.state==QteState::AwaitingInput,"D5 regional: the intro prompt opens");
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<20;t++) s.stepRegionalFight(disc,1);
  qt=0; for(;qt<500 && s.cinematicDef!=nullptr;qt++) s.stepRegionalFight(idle(),1);
  require(s.cinematicDef==nullptr,"D5 regional: the intro resolves and the outcome applies");
  require(s.regional->arena().players[0].health==before,"D5 regional: a reconnect-then-fail intro deals no damage");
 }
 {
  Session s;
  require(s.startRegionalFight(BossId::KettleWarden,1),"D5 regional control: the Kettle fight starts");
  const int before=s.regional->arena().players[0].health;
  // The intro starts lazily inside stepRegionalFight: wait for the
  // prompt first, or the def==nullptr loop below exits without stepping.
  int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.stepRegionalFight(idle(),1);
  require(s.cinematic.state==QteState::AwaitingInput,"D5 regional control: the intro prompt opens");
  qt=0; for(;qt<500 && s.cinematicDef!=nullptr;qt++) s.stepRegionalFight(idle(),1);
  require(s.cinematicDef==nullptr,"D5 regional control: the intro resolves");
  require(s.regional->arena().players[0].health==before-20,"D5 regional control: a fair intro fail costs 20");
 }
}

// --- Mash contract (audit sequence 3): counts survive a disconnect ---
static void mashTests() {
 const auto& def=Session::blackHoleQteDef();
 QteSequence q;
 require(q.begin(def.prompts,def.promptCount,false),"mash: the black-hole prompt begins");
 int qt=0; for(;qt<500 && q.state!=QteState::AwaitingInput;qt++) q.step(idle(),1);
 require(q.state==QteState::AwaitingInput,"mash: the prompt opens");
 auto press=idle(); press[0].dodge=true;
 for(int i=0;i<6;i++) { q.step(press,1); q.step(idle(),1); }
 require(q.mashCount(0)==6,"mash: six presses count before the drop");
 auto disc=idle(); disc[0].connected=false;
 for(int t=0;t<50;t++) q.step(disc,1);
 require(q.mashCount(0)==6,"mash: the count is preserved across the disconnect");
 require(q.everDisconnected[0],"mash: the prompt records the disconnect");
 for(int i=0;i<6;i++) { q.step(press,1); q.step(idle(),1); }
 qt=0; for(;qt<300 && !q.finished;qt++) q.step(idle(),1);
 require(q.finished && q.succeeded(),"mash: twelve presses across a disconnect succeed");
 require(q.mashCount(0)==12,"mash: the full count survives the reconnect");
}

// --- Churn smoke (audit sequence 10): 12 players toggling, invariants hold ---
static void churnTests() {
 unsigned seed=12345;
 auto rnd=[&]() { seed=seed*1103515245u+12345u; return (seed>>16)&0x7fff; };
 {
  Arena a(true); a.setPresence(4095);
  a.boss.state=BossState::Recovery; a.boss.timer=100000;
  for(int i=0;i<12;i++) a.soy[i]=Soy::None;
  a.players[0].poisonDoses=2; a.players[1].poisonDoses=2; a.players[2].poisonDoses=1;
  for(int t=0;t<600;t++) {
   Inputs in{};
   for(int i=0;i<12;i++) {
    in[i].connected=(rnd()%3)!=0;
    in[i].x=static_cast<float>(static_cast<int>(rnd()%200)-100)/100.f;
    in[i].z=static_cast<float>(static_cast<int>(rnd()%200)-100)/100.f;
    in[i].dodge=(rnd()%2)!=0; in[i].interact=(rnd()%2)!=0; in[i].fire=(rnd()%2)!=0;
   }
   a.step(in);
   for(int i=0;i<12;i++) {
    const auto& p=a.players[i];
    require(p.health>=0 && p.health<=100,"churn: health stays in range");
    require(p.poisonDoses>=0 && p.poisonDoses<=2,"churn: doses stay in range");
    require(p.poisonTicks>=0 && p.poisonTicks<30,"churn: the poison clock stays in range");
    require(std::isfinite(p.x) && std::isfinite(p.z),"churn: positions stay finite");
   }
  }
  require(a.ticks==600,"churn: the arena steps the full 600 ticks");
  for(int i=0;i<12;i++) require(a.players[i].health>=60,"churn: poison alone cannot kill in 600 ticks");
 }
 {
  const auto* def=cinematicDefById("fourth_egg");
  QteSequence q;
  require(q.begin(def->prompts,def->promptCount,false),"churn: the QTE begins");
  int qt=0;
  for(;qt<1000 && !q.finished;qt++) {
   Inputs in{};
   for(int i=0;i<12;i++) {
    in[i].connected=(rnd()%3)!=0;
    in[i].dodge=(rnd()%2)!=0; in[i].interact=(rnd()%2)!=0;
    in[i].x=(rnd()%2)!=0?-1.f:1.f;
   }
   q.step(in,4095);
  }
  require(q.finished,"churn: the QTE terminates under connection churn");
  for(int i=0;i<12;i++) require(!q.everFairFailed[i] || q.everFailed[i],"churn: every fair failure is a failure (subset invariant)");
 }
}

// --- Video-prefix D3 variants: a disconnect during the video, during
// the following QTE, and a reconnect-held button at QTE seeding ---
static void videoPrefixTests() {
 {
  // Disconnect DURING the video taints nothing: the QTE begins fresh
  // (everDisconnected/everFailed all clear at handoff), and both
  // players can still succeed the Phoenix prompts.
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),3); stageRing(s,3);
  s.arena.targetHealth=0; s.step(idle(),3);
  require(s.videoPending==1,"video D3: the video pends before the disconnect");
  auto disc=idle(); disc[0].connected=false; disc[0].dodge=true; // held through the disconnect
  for(int t=0;t<20;t++) s.step(disc,3);
  require(s.videoPending==1,"video D3: the video waits out the disconnect");
  auto held=idle(); held[0].dodge=true; // reconnect with the same button still held
  s.step(held,3);
  require(s.videoPending==1,"video D3: reconnect-held during the video never skips");
  require(s.reportVideoEnded(1,0),"video D3: the video completes after the disconnect");
  bool clean=true;
  for(int i=0;i<12;i++) clean=clean && !s.cinematic.everDisconnected[static_cast<std::size_t>(i)] && !s.cinematic.everFailed[static_cast<std::size_t>(i)] && !s.cinematic.everFairFailed[static_cast<std::size_t>(i)];
  require(clean,"video D3: a video-phase disconnect leaves the fresh QTE untainted");
  awaitPrompt(s,3);
  auto dodge=idle(); dodge[0].dodge=true; dodge[1].dodge=true; s.step(dodge,3);
  require(s.cinematic.results[0].success && s.cinematic.results[1].success,"video D3: both players succeed the Dodge prompt after the video-phase disconnect");
  awaitPrompt(s,3);
  auto confirm=idle(); confirm[0].interact=true; confirm[1].interact=true; s.step(confirm,3);
  awaitFinish(s,3);
  require(s.arena.boss.ringDodgeMask==3u,"video D3: both players dodge the ring after the video-phase disconnect");
 }
 {
  // Disconnect during the FOLLOWING QTE (video prefix + the D3 Phoenix
  // pattern): the tainted prompt-1 failure keeps the ring dodge.
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),3); stageRing(s,3);
  s.arena.targetHealth=0; s.step(idle(),3);
  require(s.reportVideoEnded(1,0),"video D3 Phoenix: completion hands off");
  awaitPrompt(s,3);
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<20;t++) s.step(disc,3);
  auto dodge=idle(); dodge[0].connected=false; dodge[1].dodge=true; s.step(dodge,3);
  int qt=0; for(;qt<300 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),3);
  require(s.cinematic.state==QteState::ResultAnimation,"video D3 Phoenix: the Dodge prompt resolves on its deadline");
  require(!s.cinematic.results[0].success && s.cinematic.results[1].success,"video D3 Phoenix: the disconnected player fails prompt 1, the survivor succeeds it");
  require(s.cinematic.everDisconnected[0],"video D3 Phoenix: prompt 1 records the disconnect");
  awaitPrompt(s,3);
  require(s.cinematic.current==1,"video D3 Phoenix: the survivor carries the sequence to prompt 2");
  require(s.cinematic.everFailed[0] && !s.cinematic.everFairFailed[0],"video D3 Phoenix: a tainted failure is recorded in everFailed but not in everFairFailed");
  auto confirm=idle(); confirm[1].interact=true; s.step(confirm,3);
  awaitFinish(s,3);
  require(s.arena.boss.ringDodgeMask==3u,"video D3 Phoenix: a tainted prompt-1 failure keeps the ring dodge");
  qt=0; for(;qt<500 && !(s.arena.boss.phase==2 && s.arena.boss.state==BossState::Approach);qt++) s.step(idle(),3);
  require(s.arena.boss.phase==2 && s.arena.boss.state==BossState::Approach,"video D3 Phoenix: the transition completes");
  require(s.arena.players[0].health==100 && s.arena.players[1].health==100,"video D3 Phoenix: neither player takes ring damage after a tainted failure");
 }
 {
  // Reconnect-held AT SEEDING: P0 disconnects holding dodge through
  // the QTE prelude, so the seeding tick seeds the button held; on
  // reconnect the held button resolves nothing, and only a fresh
  // press after release succeeds.
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),1); stageRing(s,1);
  s.arena.targetHealth=0; s.step(idle(),1);
  require(s.reportVideoEnded(1,0),"video D3 seeding: completion hands off");
  int qt=0; for(;qt<100 && s.cinematic.state!=QteState::CameraTransition;qt++) s.step(idle(),1);
  require(s.cinematic.state==QteState::CameraTransition,"video D3 seeding: the prelude reaches CameraTransition");
  auto grip=idle(); grip[0].connected=false; grip[0].dodge=true;
  qt=0; for(;qt<100 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(grip,1);
  require(s.cinematic.state==QteState::AwaitingInput,"video D3 seeding: the prompt opens under the disconnect");
  require(s.cinematic.prev[0].dodge,"video D3 seeding: the seeding tick seeds the held button held");
  require(s.cinematic.promptTargets[0],"video D3 seeding: the disconnected living player stays a prompt target");
  auto held=idle(); held[0].dodge=true;
  s.step(held,1);
  require(!s.cinematic.results[0].responded,"video D3 seeding: reconnect-held resolves nothing");
  s.step(idle(),1);
  require(!s.cinematic.results[0].responded,"video D3 seeding: a release resolves nothing");
  auto edge=idle(); edge[0].dodge=true; s.step(edge,1);
  require(s.cinematic.results[0].responded && s.cinematic.results[0].success,"video D3 seeding: a fresh press after release succeeds");
  awaitFinish(s,1);
  require(s.cinematicDef==nullptr,"video D3 seeding: the sequence finishes and is consumed");
 }
 {
  // Poltriumph mash, video prefix + D3: a disconnect-tainted mash
  // failure keeps the dodge while connected non-mashers lose it.
  Session s; s.videoArmed=true; enterEntrance(s); runToFight(s,idle(),7);
  s.arena.boss.enterPhoenix();
  for(int i=0;i<3;i++) s.arena.players[i].health=100;
  s.arena.players[0].x=0; s.arena.players[0].z=-2;
  s.arena.players[1].x=1; s.arena.players[1].z=0;
  s.arena.players[2].x=-1; s.arena.players[2].z=0;
  s.arena.targetHealth=0; s.step(idle(),7);
  require(s.videoPending==2,"video D3 mash: the video pends at the P2 to P3 trigger");
  require(s.reportVideoEnded(2,0),"video D3 mash: completion hands off");
  require(s.phaseCinematicTarget==-1,"video D3 mash: the mash names no ricochet target");
  awaitPrompt(s,7);
  require(s.cinematic.prompts[0].action==QteAction::Mash,"video D3 mash: the ending QTE is the group mash");
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<20;t++) s.step(disc,7);
  int qt=0; for(;qt<300 && s.cinematic.state==QteState::AwaitingInput;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ResultAnimation,"video D3 mash: the mash prompt resolves on its deadline");
  require(s.cinematic.everDisconnected[0],"video D3 mash: the prompt records the disconnect");
  qt=0; for(;qt<300 && s.cinematic.state!=QteState::ReturnToGameplay;qt++) s.step(idle(),7);
  require(s.cinematic.state==QteState::ReturnToGameplay,"video D3 mash: the sequence reaches ReturnToGameplay before the outcome consumes it");
  require(s.cinematic.everFairFailed[1] && s.cinematic.everFairFailed[2],"video D3 mash: the connected players who never mash fail fairly");
  require(!s.cinematic.everFairFailed[0],"video D3 mash: the disconnect-tainted failure is not a fair failure");
  awaitFinish(s,7);
  require(s.arena.boss.ringDodgeMask==1u,"video D3 mash: a tainted mash failure keeps the ring dodge");
  qt=0; for(;qt<500 && !(s.arena.boss.phase==3 && s.arena.boss.state==BossState::Approach);qt++) s.step(idle(),7);
  require(s.arena.players[0].health==100,"video D3 mash: the disconnected player takes no ring damage after a tainted failure");
  require(s.arena.players[1].health==51 && s.arena.players[2].health==51,"video D3 mash: the fair failures take the ring damage");
 }
}

int main() {
 poisonArenaTests();
 poisonSessionTests();
 closeQteTests();
 phoenixTests();
 mapTests();
 fourthEggTests();
 regionalIntroTests();
 mashTests();
 churnTests();
 videoPrefixTests();
 std::cout<<"disconnect_fairness: "<<checks<<" checks passed\n";
 return 0;
}

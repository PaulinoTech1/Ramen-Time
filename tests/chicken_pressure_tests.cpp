#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
#include <memory>
// Stack (C9-2): Session is 36656 bytes, and main() declares 29 of
// them, all live at once in the top scope plus the final block,
// plus two Arenas. MSVC gives each declaration its own stack slot
// (no cross-scope reuse), so the frame totals over 1 MB and
// overflows the default 1 MB stack (0xC00000FD, zero output; the
// same binary with an 8 MB stack passes all 125 checks).
// Heap-allocate every test Session behind a reference: use sites
// read unchanged, destruction still runs at scope end, and no
// test semantics change. The in-game Session is a global, so
// this was never a gameplay crash.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
using namespace ramen;
static int checks{};
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<why<<"\n";std::exit(1);}}
int main(){
 Arena a(true);a.setPresence(1);a.boss.phase=2;a.boss.state=BossState::Recovery;a.boss.timer=10000;
 a.players[0].x=a.boss.x+.95f;a.players[0].z=a.boss.z;
 std::array<Input,12> in{};in[0].connected=true;
 a.step(in);
 require(a.players[0].health<100,"visible Phoenix flames burn a nearby player");
 const int health=a.players[0].health;a.step(in);
 require(a.players[0].health==health,"flame damage has a bounded cooldown");
 a.players[0].x=5;a.players[0].z=4;for(int t=0;t<60;t++)a.step(in);
 require(a.players[0].health==health,"leaving visible flames avoids their damage");
 require(!a.boss.flameContact(5,4,0),"there is no invisible arena-wide burn");
 a.boss.phase=1;require(!a.boss.flameContact(a.boss.x+.95f,a.boss.z,0),"phase one has no black-flame contact damage");
 a.boss.phase=2;a.boss.state=BossState::Transition;require(!a.boss.flameContact(a.boss.x+.95f,a.boss.z,0),"flames cannot hit during transformation");
 require(GoldenChicken::approachTicks(1)==18 && GoldenChicken::recoveryTicks(1)==18,"shorter approach and recovery increase pressure");
 require(a.targetHealth==600,"aggression does not inflate solo boss health");
 Arena party(true);party.setPresence(15);party.step(in);require(party.phaseMaxHealth==1275,"party HP adds three half-steps and stops");
 HEAP_SESSION(s);s.opening=MarketOpening::afterOrder();s.fortune.page=3;s.arena.setPresence(1);
 s.arena.boss.phase=2;s.arena.boss.state=BossState::Approach;s.arena.ticks=0;s.closeQteCooldown=0;
 s.arena.players[0].x=s.arena.boss.x;s.arena.players[0].z=s.arena.boss.z+1.5f;
 for(unsigned seed=0;seed<100;seed++){s.arena.boss.seed=seed;if(s.startCloseQte(in,1))break;}
 require(s.cinematicActive() && s.phaseCinematicTarget==0,"nearby player can trigger the random targeted QTE");
 const auto frozen=saveArenaState(s.arena);
 for(int t=0;t<10;t++)s.step(in,1);
 require(saveArenaState(s.arena)==frozen,"combat freezes while the close-range prompt is visible");
 for(int t=0;t<200 && s.cinematicDef;t++)s.step(in,1);
 require(s.cinematicDef==nullptr && s.arena.players[0].health==65,"miss causes exactly one scaled hit");
 require(s.arena.players[0].z>2 && (s.arena.players[0].events&8192),"miss throws the target away from the chicken");
 require(s.closeQteCooldown==300,"proximity prompts cannot immediately repeat");
 // Force a legal random seed, then exercise the actual Session outcome path.
 auto arm=[&](Session& game) {
  game.opening=MarketOpening::afterOrder();game.fortune.page=3;game.arena.setPresence(1);
  game.arena.boss.phase=2;game.arena.boss.state=BossState::Approach;game.arena.ticks=0;game.closeQteCooldown=0;
  game.arena.players[0].x=game.arena.boss.x;game.arena.players[0].z=game.arena.boss.z+1.5f;
  for(unsigned seed=0;seed<100;seed++){game.arena.boss.seed=seed;if(game.startCloseQte(in,1))break;}
  require(game.cinematicActive(),"a valid seed starts proximity event");
 };
 HEAP_SESSION(escaped);arm(escaped);
 for(int t=0;t<20 && escaped.cinematic.state!=QteState::AwaitingInput;t++)escaped.step(in,1);
 auto right=in;switch(escaped.cinematic.activePrompt().action){
  case QteAction::Dodge:right[0].dodge=true;break;
  case QteAction::Confirm:right[0].interact=true;break;
  case QteAction::DirectionLeft:right[0].x=-1;break;
  case QteAction::DirectionRight:right[0].x=1;break;
  default:require(false,"proximity prompts use one distinguishable button or direction");break;
 }
 escaped.step(right,1);for(int t=0;t<100 && escaped.cinematicDef;t++)escaped.step(in,1);
 require(escaped.arena.players[0].health==100 && escaped.arena.players[0].z<0,"success escapes without damage or throw");
 HEAP_SESSION(lost);arm(lost);auto disconnected=in;disconnected[0].connected=false;
 for(int t=0;t<800 && lost.cinematicDef;t++)lost.step(disconnected,1);
 require(lost.cinematicDef==nullptr && lost.arena.players[0].health==100,"disconnect timeout does not punish the player");
 HEAP_SESSION(restored);arm(restored);restored.beginProgressRestore();
 require(!restored.cinematicActive() && restored.cinematicDef==nullptr && restored.closeQteCooldown==300,"restore discards the transient grab without applying an old penalty");
 // --- Black Hole mash QTE (Boss 2026-11-12): the well freezes, the party
 // mashes out per player, failures are downed into the void. ---
 auto live=[&](unsigned presence) { std::array<Input,12> v{}; for(unsigned p=0;p<4;p++) v[p].connected=(presence&(1u<<p))!=0; return v; };
 auto armWell=[&](Session& game,unsigned presence) {
  game.opening=MarketOpening::afterOrder();game.fortune.page=3;game.arena.setPresence(presence);
  game.arena.boss.phase=2;game.arena.boss.state=BossState::Execute;game.arena.boss.attack=BossAttack::BlackHole;
  game.arena.boss.timer=10000;game.arena.boss.blackHoleActive=true;
  game.arena.boss.blackHoleX=game.arena.boss.x;game.arena.boss.blackHoleZ=game.arena.boss.z;
 };
 auto awaitPrompt=[&](Session& game,unsigned presence) { for(int t=0;t<30 && game.cinematic.state!=QteState::AwaitingInput;t++) game.step(live(presence),presence); require(game.cinematic.state==QteState::AwaitingInput,"the mash prompt opens"); };
 auto mash=[&](Session& game,int n,unsigned presence,int player) { for(int i=0;i<n;i++) { auto press=live(presence); press[static_cast<std::size_t>(player)].dodge=true; game.step(press,presence); game.step(live(presence),presence); } };
 auto runOut=[&](Session& game,unsigned presence) { for(int t=0;t<400 && game.cinematicDef;t++) game.step(live(presence),presence); require(game.cinematicDef==nullptr,"the mash QTE is consumed"); };
 HEAP_SESSION(mashed);armWell(mashed,1);
 mashed.arena.players[0].x=2;mashed.arena.players[0].z=mashed.arena.boss.z;
 mashed.step(live(1),1);
 require(mashed.cinematicDef==&Session::blackHoleQteDef() && mashed.blackHoleQteFired,"an executing BlackHole starts the mash QTE on the next step");
 require(mashed.cinematic.activePrompt().action==QteAction::Mash && mashed.cinematic.activePrompt().mashThreshold==12 && mashed.cinematic.activePrompt().windowTicks==150 && mashed.cinematic.activePrompt().targetPlayer==-1,"the mash prompt is a 12-press, 150-tick group prompt (2.5 s)");
 const auto frozenBH=saveArenaState(mashed.arena);
 for(int t=0;t<10;t++)mashed.step(live(1),1);
 require(saveArenaState(mashed.arena)==frozenBH,"the pull freezes while the mash prompt is visible");
 awaitPrompt(mashed,1);mash(mashed,12,1,0);runOut(mashed,1);
 require(mashed.arena.players[0].health==100,"mashing out takes no damage");
 require(mashed.arena.boss.blackHoleActive,"the well survives a successful escape");
 const float beforePull=mashed.arena.players[0].x;
 for(int t=0;t<30;t++)mashed.step(live(1),1);
 require(mashed.arena.players[0].x<beforePull,"the pull resumes once the QTE resolves");
 HEAP_SESSION(sucked);armWell(sucked,1);
 sucked.step(live(1),1);awaitPrompt(sucked,1);runOut(sucked,1);
 require(sucked.arena.players[0].health==0,"failing the mash downs the player into the void");
 for(int t=0;t<10 && sucked.progress.result!=RunResult::Defeat;t++)sucked.step(live(1),1);
 require(sucked.progress.result==RunResult::Defeat && sucked.world.exploring,"all players down runs the existing defeat handoff to exploration");
 HEAP_SESSION(split);armWell(split,3);
 split.step(live(3),3);awaitPrompt(split,3);mash(split,12,3,0);runOut(split,3);
 require(split.arena.players[0].health==100 && split.arena.players[1].health==0,"the masher escapes, the silent player is downed");
 require(split.progress.result==RunResult::Active,"one living player keeps the fight running");
 HEAP_SESSION(gone);armWell(gone,1);
 gone.step(live(1),1);awaitPrompt(gone,1);
 auto disc=live(1);disc[0].connected=false;
 for(int t=0;t<800 && gone.cinematicDef;t++)gone.step(disc,1);
 require(gone.cinematicDef==nullptr && gone.arena.players[0].health==100,"a disconnect timeout during the mash is non-lethal");
 HEAP_SESSION(twice);armWell(twice,1);
 twice.step(live(1),1);awaitPrompt(twice,1);mash(twice,12,1,0);runOut(twice,1);
 for(int t=0;t<50;t++)twice.step(live(1),1);
 require(twice.cinematicDef==nullptr && twice.blackHoleQteFired,"the same well never re-fires the QTE");
 twice.arena.boss.blackHoleActive=false; // the well clears at the end of the attack
 twice.step(live(1),1);
 require(!twice.blackHoleQteFired,"a cleared well re-arms the trigger");
 twice.arena.boss.state=BossState::Execute;twice.arena.boss.attack=BossAttack::BlackHole;twice.arena.boss.timer=10000;
 twice.arena.boss.blackHoleActive=true;twice.arena.boss.blackHoleX=twice.arena.boss.x;twice.arena.boss.blackHoleZ=twice.arena.boss.z;
 twice.step(live(1),1);
 require(twice.cinematicDef==&Session::blackHoleQteDef(),"a second BlackHole attack fires the QTE again");
 HEAP_SESSION(dropped);armWell(dropped,1);dropped.bossCluckCountdown=5;
 dropped.step(live(1),1);
 require(dropped.cinematicActive(),"the mash QTE is active before the restore");
 dropped.beginProgressRestore();
 require(!dropped.cinematicActive() && dropped.cinematicDef==nullptr && !dropped.blackHoleQteFired && dropped.bossCluckCountdown==360 && dropped.closeQteCooldown==300,"restore drops the mash QTE and re-arms the trigger and the cluck countdown");
 dropped.step(live(1),1);
 require(dropped.cinematicDef==&Session::blackHoleQteDef(),"the well re-fires the QTE after a restore");
 // --- L-A7 at the Session layer (Grok G-037): a presence change
 // entirely inside a pause (no steps) still removes the leaver from
 // the snapshot. The pause is simulated by calling
 // observeCinematicPresence with the new presence and NO intervening
 // step(), exactly what the zero-step native render does. ---
 HEAP_SESSION(paused);armWell(paused,3);
 paused.step(live(3),3);
 require(paused.cinematicDef==&Session::blackHoleQteDef(),"the mash QTE starts for the paused-presence case");
 awaitPrompt(paused,3);
 require(paused.cinematic.promptTargets[0] && paused.cinematic.promptTargets[1],"both players are snapshotted");
 paused.observeCinematicPresence(live(1),1); // P1 leaves during the pause; no step runs
 require(paused.cinematic.promptTargets[0] && !paused.cinematic.promptTargets[1],"the pause-time leave removes the slot from the snapshot");
 require(paused.cinematic.state==QteState::AwaitingInput,"observation advances nothing");
 mash(paused,12,1,0);runOut(paused,1);
 require(paused.arena.players[0].health==100 && paused.arena.players[1].health==100,"the masher escapes and the leaver is not downed by a prompt they left");
 // Hot swap entirely inside a pause: slot 1 leaves, slot 2 joins.
 // The leaver is removed and the joiner never enters the set.
 HEAP_SESSION(swapped);armWell(swapped,7);
 swapped.step(live(3),3);
 awaitPrompt(swapped,3);
 swapped.observeCinematicPresence(live(5),5);
 require(swapped.cinematic.promptTargets[0] && !swapped.cinematic.promptTargets[1] && !swapped.cinematic.promptTargets[2],"the swap removes the leaver and never adds the joiner");
 mash(swapped,12,5,0);runOut(swapped,5);
 require(swapped.arena.players[2].health==100,"the pause-time joiner is not judged");
 // --- Grok G-025/G-026 mash fixes: H-2 late reconnect, M-1 downed
 // disconnected target, M-3 close-QTE cooldown, L-1 ResultAnimation
 // joiner. H-1 (lethal for every present player) is Boss-decided and
 // unchanged by these fixes. ---
 // H-2: drop at 5 ticks remaining, reconnect late, finish the window
 // without mashing: the player is NOT downed. The leftover window is
 // not a fair chance, and the qte.h contract says a dropped controller
 // never kills. The 200-tick bound separates this path from the
 // 600-tick disconnect timeout (which would not consume in time).
 // 145 ticks = 5 remaining in the 150-tick window (Boss device verdict
 // 2026-11-15; was 85 of 90).
 HEAP_SESSION(late);armWell(late,1);late.step(live(1),1);awaitPrompt(late,1);
 for(int t=0;t<145;t++)late.step(live(1),1);
 require(late.cinematic.ticksInPrompt==145,"the deadline runs 145 ticks before the drop");
 auto lateDisc=live(1);lateDisc[0].connected=false;
 for(int t=0;t<10;t++)late.step(lateDisc,1);
 require(late.cinematic.ticksInPrompt==145,"the deadline suspends while disconnected");
 require(late.cinematic.everDisconnected[0],"the prompt records the disconnect");
 for(int t=0;t<200 && late.cinematicDef;t++)late.step(live(1),1);
 require(late.cinematicDef==nullptr && late.arena.players[0].health==100,"a late reconnect is not downed for the missed window");
 // M-1: a downed disconnected player must not hold the prompt hostage.
 // P1 is at 0 HP with the controller off; P0 is living and silent. The
 // prompt must resolve on the normal deadline (no 600-tick suspend),
 // and P0 must still be judged (no free pass for the group).
 HEAP_SESSION(hostage);armWell(hostage,3);hostage.arena.players[1].health=0;
 hostage.step(live(3),3);
 require(hostage.cinematicDef==&Session::blackHoleQteDef(),"the mash still starts with a living player present");
 auto hostageIn=live(3);hostageIn[1].connected=false;
 for(int t=0;t<400 && hostage.cinematicDef;t++)hostage.step(hostageIn,3);
 require(hostage.cinematicDef==nullptr,"a downed disconnected player does not hold the prompt for the 600-tick timeout");
 require(hostage.arena.players[0].health==0,"the living silent player is still downed: no free pass");
 require(hostage.arena.players[1].health==0,"the already-downed player stays downed");
 // M-3: resolving the mash sets the close-QTE cooldown, so survivors
 // are not dragged into a back-to-back proximity QTE when the freeze
 // lifts. The cooldown starts at 0 here so the assertion is load
 // bearing: without the fix it would still be 0 after the mash.
 HEAP_SESSION(cool);armWell(cool,1);cool.closeQteCooldown=0;
 cool.step(live(1),1);awaitPrompt(cool,1);mash(cool,12,1,0);runOut(cool,1);
 require(cool.closeQteCooldown==300,"resolving the mash sets the close-QTE cooldown");
 for(int t=0;t<30;t++)cool.step(live(1),1);
 require(cool.cinematicDef==nullptr,"no back-to-back close QTE inside the cooldown window");
 // L-1: a player who joins during ResultAnimation was never prompted
 // and must not be downed. P0 mashes out; P1's presence bit appears
 // only after the prompt resolves.
 HEAP_SESSION(joiner);armWell(joiner,1);
 joiner.step(live(1),1);awaitPrompt(joiner,1);mash(joiner,12,1,0);
 require(joiner.cinematic.state==QteState::ResultAnimation,"the prompt resolved before the join");
 for(int t=0;t<5;t++)joiner.step(live(3),3);
 for(int t=0;t<400 && joiner.cinematicDef;t++)joiner.step(live(3),3);
 require(joiner.cinematicDef==nullptr && joiner.arena.players[0].health==100,"the masher escapes");
 require(joiner.arena.players[1].health==100,"the mid-QTE joiner is not downed without a prompt");
 // A-M2: a player who joins at tick 88 of the 90-tick mash window
 // never saw a fair window and must not be downed. P0 is present from
 // the start and silent (downed); P1's presence bit appears only at
 // tick 88, leaving 2 ticks for 12 presses under the old refresh.
 HEAP_SESSION(lateJoin);armWell(lateJoin,1);
 lateJoin.step(live(1),1);awaitPrompt(lateJoin,1);
 for(int t=0;t<88;t++)lateJoin.step(live(1),1);
 require(lateJoin.cinematic.ticksInPrompt==88,"the deadline runs 88 ticks before the join");
 for(int t=0;t<400 && lateJoin.cinematicDef;t++)lateJoin.step(live(3),3);
 require(lateJoin.cinematicDef==nullptr && lateJoin.arena.players[0].health==0,"the silent original player is downed");
 require(lateJoin.arena.players[1].health==100,"the tick-88 joiner is not downed for a window they never saw");
 // L-A1: a player who leaves at tick 10 and returns at tick 88 of the
 // 90-tick mash window was removed from the snapshot at leave time
 // and must not be downed for the 2-tick leftover window. P0 is
 // present throughout and silent (downed); P1 leaves, returns, and
 // is never judged for the window they missed.
 HEAP_SESSION(leaveReturn);armWell(leaveReturn,3);
 leaveReturn.step(live(3),3);awaitPrompt(leaveReturn,3);
 for(int t=0;t<10;t++)leaveReturn.step(live(3),3);
 for(int t=0;t<78;t++)leaveReturn.step(live(1),1);
 require(leaveReturn.cinematic.ticksInPrompt==88,"the deadline runs 88 ticks before the return");
 require(!leaveReturn.cinematic.promptTargets[1],"the leaver is out of the snapshot at return time");
 for(int t=0;t<400 && leaveReturn.cinematicDef;t++)leaveReturn.step(live(3),3);
 require(leaveReturn.cinematicDef==nullptr && leaveReturn.arena.players[0].health==0,"the silent original player is downed");
 require(leaveReturn.arena.players[1].health==100,"the leave-and-return player is not downed for the leftover window");
 // --- Menacing cluck: idle windows only, never telegraphs, execution,
 // or a cinematic freeze. The 65536 bit is sound-only; bit 64 stays
 // the Cluck-attack damage haptic and must never fire here. ---
 auto armIdle=[&](Session& game,BossState state) {
  game.opening=MarketOpening::afterOrder();game.fortune.page=3;game.arena.setPresence(1);
  game.arena.boss.phase=1;game.arena.boss.state=state;game.arena.boss.timer=10000;
  game.arena.players[0].x=5;game.arena.players[0].z=4;game.arena.clearEvents();
 };
 HEAP_SESSION(clucks);armIdle(clucks,BossState::Approach);clucks.bossCluckCountdown=2;
 clucks.step(live(1),1);clucks.step(live(1),1);
 require((clucks.arena.players[0].events&65536)!=0,"the boss clucks after the idle countdown runs out");
 require(clucks.bossCluckCountdown==720,"the cluck interval resets to 720 idle ticks");
 require((clucks.arena.players[0].events&64)==0,"the menacing cluck never sets the Cluck-attack haptic bit");
 HEAP_SESSION(quiet);armIdle(quiet,BossState::Telegraph);quiet.arena.boss.attack=BossAttack::Cluck;quiet.bossCluckCountdown=1;
 for(int t=0;t<5;t++)quiet.step(live(1),1);
 require((quiet.arena.players[0].events&65536)==0 && quiet.bossCluckCountdown==1,"a telegraph never clucks and never ticks the countdown");
 HEAP_SESSION(busy);armIdle(busy,BossState::Execute);busy.arena.boss.attack=BossAttack::Cluck;busy.bossCluckCountdown=1;
 for(int t=0;t<5;t++)busy.step(live(1),1);
 require((busy.arena.players[0].events&65536)==0 && busy.bossCluckCountdown==1,"execution never clucks and never ticks the countdown");
 HEAP_SESSION(frozen2);armWell(frozen2,1);frozen2.bossCluckCountdown=1;
 frozen2.step(live(1),1);awaitPrompt(frozen2,1);mash(frozen2,12,1,0);runOut(frozen2,1);
 require(frozen2.bossCluckCountdown==1 && (frozen2.arena.players[0].events&65536)==0,"the cinematic freeze never ticks the cluck countdown");
 HEAP_SESSION(fresh);fresh.bossCluckCountdown=5;fresh.blackHoleQteFired=true;fresh.startHungryFight(1);
 require(fresh.bossCluckCountdown==360 && !fresh.blackHoleQteFired,"a new fight resets the cluck countdown and the mash flag");
 QtePrompt prompts[2]{{QteAction::Dodge,-1,60},{QteAction::Confirm,-1,60}};
 QteSequence oneMiss;require(oneMiss.begin(prompts,2,true),"two-prompt event is valid");oneMiss.stopOnMiss=true;
 for(int t=0;t<15;t++)oneMiss.step(in,1);
 auto wrong=in;wrong[0].interact=true;oneMiss.step(wrong,1);
 require(oneMiss.state==QteState::ResultAnimation && oneMiss.anyFailure,"wrong button ends the attempt immediately");
 for(int t=0;t<35;t++)oneMiss.step(in,1);
 require(oneMiss.finished && oneMiss.current==0 && !oneMiss.rescueAttempted,"one miss skips all follow-ups and rescue prompts");
 // Post-defeat errand (Boss 2026-11-15): the Recovery objective is the
 // Miss Ramen errand, not the Warden fight. The five pins below replace
 // the old level-via-Warden expectations; each keeps its original intent
 // where the intent survives (one concrete destination, no impossible
 // gate instruction), and pins the errand's independence from Warden
 // state and party level where the old intent is gone.
 s.progress.defeats=1;require(s.explorationGoal().find("The errand")!=std::string::npos && s.explorationGoal().find("west gate")!=std::string::npos && s.explorationGoal().find("Southbridge Street")!=std::string::npos,"defeat gives one concrete next destination");
 s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; s.world.visits[static_cast<int>(AreaId::Canal)]=1;s.world.area=AreaId::Canal;require(s.explorationGoal().find("Press Square (Collect) to return to the Market")!=std::string::npos && s.explorationGoal().find("Kettle Warden")==std::string::npos,"the Canal visit routes the errand home first and names no fight, even discovered");
 HEAP_SESSION(west);west.progress.defeats=1;west.world.exploring=true;west.world.area=AreaId::WorcesterCommon;{ const auto g=west.explorationGoal(); require(g.find("Press Square (Collect)")!=std::string::npos && g.find("west gate")>g.find("Press Square (Collect)"),"a party west of the Market is routed home first, and only then told the gate"); }
 auto& warden=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)]; warden.encountered=true; warden.bestPhase=1; warden.defeated=true; require(s.explorationGoal().find("The errand")!=std::string::npos && s.explorationGoal().find("Kettle Warden")==std::string::npos,"a beaten Warden leaves the errand line intact apart from the seal count: the objective never funnels the fight");
 { const auto before=s.explorationGoal(); s.levels[1].level=2; require(s.explorationGoal()==before,"leveling a party member leaves the errand objective unchanged"); }
 s.levels[0].level=1;require(s.explorationGoal().find("The errand")!=std::string::npos,"the errand objective does not depend on any one member's level");
 s.progress.openingVictory=true;
 // C2: the next seal must be discovered for the campaign objective
 // to name it; the Warden's defeat does not discover the Census Hen.
 s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].discovered=true;
 // Day 3 G3: winning retires the opening recovery objective, and the
 // campaign objective takes over in the same line: the Warden is beaten,
 // so the next seal is the Census Hen (registry order), one seal held,
 // and from the Canal the walkable way to Portland Street is the east
 // gate, around the still-living Tonkotsu Titan on the west gate.
 // Wayfinding re-pin (justification: the patch's guard-aware route
 // prefers the unguarded east detour over naming the Titan on the
 // shut west gate; the destination is unchanged, only the hop is.
 // This overturns the D1 re-pin above it, which named the requirement
 // instead of rerouting; see the DECISIONS draft).
 require(s.explorationGoal().find("Strengthen your bowl")==std::string::npos && s.explorationGoal().find("Retry the chicken")==std::string::npos,"winning retires the opening recovery objective");
 require(s.explorationGoal().find("The Census Hen")!=std::string::npos && s.explorationGoal().find("Seals 1/14")!=std::string::npos,"winning hands the objective to the campaign: the next seal after the beaten Warden");
 require(s.explorationGoal().find("Take the east gate")!=std::string::npos && s.explorationGoal().find("Take the west gate")==std::string::npos,"the campaign objective points from the Canal east around the Titan, not west through it toward Portland Street");
 require(s.objectiveArea()==AreaId::PortlandStreet,"the objective area follows the next seal");
 // --- Restart during a LIVE close QTE / black-hole QTE (C5-3): the
 // restart fix discards the QTE with the fight it belonged to, so no
 // zombie outcome (close-QTE damage/throw, black-hole downing) may
 // land on the fresh arena. The phase-QTE variants live in
 // transition_cutscene_tests. ---
 HEAP_SESSION(closeRestart);arm(closeRestart);
 for(int t=0;t<30 && closeRestart.cinematic.state!=QteState::AwaitingInput;t++)closeRestart.step(in,1);
 require(closeRestart.cinematic.state==QteState::AwaitingInput,"the close QTE prompt is live before the restart");
 require(closeRestart.cinematicDef==&Session::closeQteDef(),"the live QTE is the close QTE");
 closeRestart.restartFight(1);
 require(closeRestart.cinematicDef==nullptr && closeRestart.cinematic.state==QteState::Inactive && closeRestart.phaseCinematicTarget==-1,"restart discards the live close QTE");
 require(closeRestart.closeQteCooldown==300,"restart resets the close-QTE cooldown");
 const int closeTicks=static_cast<int>(closeRestart.arena.ticks);
 for(int t=0;t<20;t++)closeRestart.step(in,1);
 require(closeRestart.arena.ticks>closeTicks,"the fresh fight steps after a close-QTE restart");
 require(closeRestart.arena.players[0].health==100,"no zombie close-QTE damage lands on the fresh fight");
 require(closeRestart.cinematicDef==nullptr,"no zombie QTE reappears on the fresh fight");
 HEAP_SESSION(bhRestart);armWell(bhRestart,1);
 bhRestart.step(live(1),1);
 require(bhRestart.cinematicDef==&Session::blackHoleQteDef() && bhRestart.blackHoleQteFired,"the black-hole mash QTE is live before the restart");
 awaitPrompt(bhRestart,1);
 require(bhRestart.cinematic.state==QteState::AwaitingInput,"the black-hole mash prompt is live before the restart");
 bhRestart.restartFight(1);
 require(bhRestart.cinematicDef==nullptr && bhRestart.cinematic.state==QteState::Inactive && !bhRestart.blackHoleQteFired,"restart discards the live black-hole QTE and re-arms the trigger");
 const int bhTicks=static_cast<int>(bhRestart.arena.ticks);
 for(int t=0;t<20;t++)bhRestart.step(live(1),1);
 require(bhRestart.arena.ticks>bhTicks,"the fresh fight steps after a black-hole-QTE restart");
 require(bhRestart.arena.players[0].health==100,"no zombie black-hole downing lands on the fresh fight");
 require(bhRestart.cinematicDef==nullptr,"no zombie QTE reappears on the fresh fight");
 // --- Longer prompts (Pixel 0.1.23): the session flag reaches the cinematic QTE as a 30-tick bonus. ---
 {
  HEAP_SESSION(def); require(!def.longerPrompts,"longer prompts default off");
  HEAP_SESSION(longer); longer.longerPrompts=true;
  QtePrompt p{QteAction::Dodge,-1,60,0,false};
  require(longer.cinematic.begin(&p,1),"the wiring probe begins a prompt");
  longer.cinematicDef=&Session::closeQteDef();
  longer.stepCinematic(in,1);
  require(longer.cinematic.windowBonus==30,"the flag sets the 30-tick bonus before the QTE steps");
  HEAP_SESSION(plain);
  require(plain.cinematic.begin(&p,1),"the unflagged probe begins a prompt");
  plain.cinematicDef=&Session::closeQteDef();
  plain.stepCinematic(in,1);
  require(plain.cinematic.windowBonus==0,"without the flag the bonus stays zero");
 }
 std::cout<<"chicken-pressure checks="<<checks<<" PASS\n";
}

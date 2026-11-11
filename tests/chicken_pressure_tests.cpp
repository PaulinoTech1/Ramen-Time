#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
using namespace ramen;
static int checks{};
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<why<<"\n";std::exit(1);}}
int main(){
 Arena a(true);a.setPresence(1);a.boss.phase=2;a.boss.state=BossState::Recovery;a.boss.timer=10000;
 a.players[0].x=a.boss.x+.95f;a.players[0].z=a.boss.z;
 std::array<Input,4> in{};in[0].connected=true;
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
 Arena party(true);party.setPresence(15);party.step(in);require(party.phaseMaxHealth==1950,"existing party HP scaling is unchanged");
 Session s;s.opening=MarketOpening::afterOrder();s.fortune.page=3;s.arena.setPresence(1);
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
 Session escaped;arm(escaped);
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
 Session lost;arm(lost);auto disconnected=in;disconnected[0].connected=false;
 for(int t=0;t<800 && lost.cinematicDef;t++)lost.step(disconnected,1);
 require(lost.cinematicDef==nullptr && lost.arena.players[0].health==100,"disconnect timeout does not punish the player");
 Session restored;arm(restored);restored.beginProgressRestore();
 require(!restored.cinematicActive() && restored.cinematicDef==nullptr && restored.closeQteCooldown==300,"restore discards the transient grab without applying an old penalty");
 QtePrompt prompts[2]{{QteAction::Dodge,-1,60},{QteAction::Confirm,-1,60}};
 QteSequence oneMiss;require(oneMiss.begin(prompts,2,true),"two-prompt event is valid");oneMiss.stopOnMiss=true;
 for(int t=0;t<15;t++)oneMiss.step(in,1);
 auto wrong=in;wrong[0].interact=true;oneMiss.step(wrong,1);
 require(oneMiss.state==QteState::ResultAnimation && oneMiss.anyFailure,"wrong button ends the attempt immediately");
 for(int t=0;t<35;t++)oneMiss.step(in,1);
 require(oneMiss.finished && oneMiss.current==0 && !oneMiss.rescueAttempted,"one miss skips all follow-ups and rescue prompts");
 s.progress.defeats=1;require(s.explorationGoal().find("east gate")!=std::string::npos,"defeat gives one concrete next destination");
 s.world.visits[static_cast<int>(AreaId::Canal)]=1;s.world.area=AreaId::Canal;require(s.explorationGoal().find("east side")!=std::string::npos && s.explorationGoal().find("Kettle Warden")!=std::string::npos,"the Canal visit names the fight that can level the party");
 Session west;west.progress.defeats=1;west.world.exploring=true;west.world.area=AreaId::WorcesterCommon;require(west.explorationGoal().find("Head east")!=std::string::npos,"a party already west of the Market is not told to take a gate it is not standing at");
 auto& warden=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)]; warden.encountered=true; warden.bestPhase=1; warden.defeated=true; require(s.explorationGoal().find("another fight")!=std::string::npos,"a beaten warden does not leave the party without a next level");
 s.levels[1].level=2;require(s.explorationGoal().find("when ready")!=std::string::npos,"any party member leveling up advances the objective");
 s.levels[0].level=1;require(s.explorationGoal().find("when ready")!=std::string::npos,"the objective does not stay stuck on player 1");
 s.progress.openingVictory=true;
 // Day 3 G3: winning retires the opening recovery objective, and the
 // campaign objective takes over in the same line: the Warden is beaten,
 // so the next seal is the Census Hen (registry order), one seal held,
 // and from the Canal the way to Portland Street is the west gate.
 require(s.explorationGoal().find("Strengthen your bowl")==std::string::npos && s.explorationGoal().find("Retry the chicken")==std::string::npos,"winning retires the opening recovery objective");
 require(s.explorationGoal().find("The Census Hen")!=std::string::npos && s.explorationGoal().find("Seals 1/14")!=std::string::npos,"winning hands the objective to the campaign: the next seal after the beaten Warden");
 require(s.explorationGoal().find("Take the west gate")!=std::string::npos,"the campaign objective points from the Canal back west toward Portland Street");
 require(s.objectiveArea()==AreaId::PortlandStreet,"the objective area follows the next seal");
 std::cout<<"chicken-pressure checks="<<checks<<" PASS\n";
}

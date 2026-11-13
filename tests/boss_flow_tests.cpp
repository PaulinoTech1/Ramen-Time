#include "gameplay/session.h"
#include <iostream>
#include <cstdlib>
using namespace ramen;
static int checks{};
static void require(bool ok,const char* message) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<message<<'\n'; std::exit(1); } }
static std::array<Input,12> idle() { std::array<Input,12> in{};in[0].connected=true;return in; }
int main() {
 Session s;s.opening=MarketOpening::afterOrder();s.fortune.campaign=true;s.fortune.page=3;s.arena.setPresence(1);s.arena.players[0].health=0;
 s.step(idle(),1);const float x=s.world.walkers[0].x;
 auto mash=idle();mash[0].x=1;mash[0].fire=true;mash[0].interact=true;mash[0].collect=true;
 for(int t=0;t<120;t++)s.step(mash,1);
 require(s.world.walkers[0].x==x && !s.meal.counterOpen,"Geno scene blocks combat-button mashing and movement");
 require(s.genoScene.active && !s.progress.genoGreeted,"scene is unacknowledged until its own confirmation");
 for(int t=0;t<400;t++)s.step(mash,1);
 require(s.genoScene.active,"holding or mashing never skips the scene");
 require(!s.openCounter(),"counter shortcut cannot interrupt the scene");
 for(int t=0;t<30;t++)s.step(idle(),1);
 auto confirm=idle();confirm[0].interact=true;s.step(confirm,1);
 require(!s.genoScene.active && s.progress.genoGreeted,"release then fresh confirmation exits to exploration");
 auto move=idle();move[0].x=1;s.step(move,1);
 require(s.world.walkers[0].x>x,"exploration works after the cutscene");
 Restaurant shop;CounterAction action=CounterAction::None;
 shop.act(0,kActionAntidote,action);
 require(shop.diners[0].antidotes==1 && shop.diners[0].tickets==6,"dedicated antidote is purchased for two tickets");
 Restaurant restored;
 require(loadMealState(saveMealState(shop),restored) && restored.diners[0].antidotes==1,"antidote inventory round trips");
 std::ostringstream old;old<<"0 0";for(int i=0;i<4;i++)old<<" 40 8 0 0 0 0 0 0";
 const auto payload=old.str();
 require(loadMealState("RTMEAL 1 "+std::to_string(mealHash(payload))+"\n"+payload,restored) && restored.diners[0].antidotes==0,"old food saves migrate without losing inventory or creating items");
 s.arena.players[0].health=100;s.arena.players[0].poisonDoses=2;s.meal.diners[0].antidotes=1;
 require(s.useAntidote(0) && s.arena.players[0].poisonDoses==0 && s.meal.diners[0].antidotes==0,"antidote consumes one item and cures the player");
 require(!s.useAntidote(0),"empty inventory cannot cure");
 shop.diners[0].antidotes=6;const int coins=shop.diners[0].tickets;shop.act(0,kActionAntidote,action);
 require(shop.diners[0].antidotes==6 && shop.diners[0].tickets==coins,"full antidote inventory cannot spend tickets");
 GoldenChicken burst;burst.state=BossState::Telegraph;burst.attack=BossAttack::Fire;burst.timer=1;
 std::array<CombatantView,12> targets{};targets[0]={0,3,true,false,100};burst.step(targets);
 int balls=0;for(const auto& f:burst.fireballs)if(f.active){++balls;require(f.target==0,"each fireball retains one target");}
 require(balls==3,"phase-one fire launches three tracking fireballs");
 for(int tick=0;tick<60;tick++)burst.stepFireballs(targets);
 for(const auto& f:burst.fireballs)require(f.turns==2,"each fireball stops steering after two turns");
 GoldenChicken chicken;chicken.state=BossState::Execute;chicken.phase=3;
 for(auto attack:{BossAttack::Fire,BossAttack::Electric,BossAttack::Scream,BossAttack::Dive,BossAttack::Teleport,BossAttack::TerribleGeometry}) {chicken.attack=attack;require(chicken.poisons(),"every final-phase attack carries poison");}
 Arena poison(true);poison.setPresence(3);poison.boss.phase=3;poison.boss.state=BossState::Recovery;poison.boss.timer=10000;
 poison.players[0].x=0;poison.players[1].x=.5f;poison.players[0].z=poison.players[1].z=2;
 poison.players[1].health=400;poison.players[1].poisonDoses=1;
 for(int t=0;t<120;t++)poison.step(confirm);
 require(poison.players[1].poisonDoses>0,"teammate interaction and elapsed time do not cure final-phase poison");
 poison.players[0].poisonDoses=1;poison.build[0].dodgeCuresPoison=true;
 auto dodge=idle();dodge[0].dodge=true;poison.step(dodge);
 require(poison.players[0].poisonDoses==1,"dodge technique cannot remove final-phase poison");
 Session early;early.fortune=FortuneEncounter::mainStory();early.opening=MarketOpening::afterOrder();
 require(!early.fortuneBlocking(),"fortune teller is not introduced during the guided opening");
 early.progress.genoGreeted=true;early.world.enter(1);early.world.visited=7;
 require(early.fortuneBlocking(),"fortune begins after three districts have established the world");
 early.weather.phase=WeatherPhase::Rain;
 require(!early.outdoors() && early.localWeather().particleCount()==0,"Market interior never renders outside rain");
 early.world.area=AreaId::Canal;
 require(early.outdoors(),"outdoor district keeps its weather");
 Session resumed;resumed.genoScene.begin();resumed.beginProgressRestore();
 require(!resumed.genoScene.active,"restore clears transient scene state before loading the world checkpoint");
 std::cout<<"boss_flow: "<<checks<<" checks PASS\n";
}

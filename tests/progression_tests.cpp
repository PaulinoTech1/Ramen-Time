#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include "gameplay/farewell.h"
#include <iostream>
#include <cstdlib>
using namespace ramen;
int checks=0; void require(bool v,const char* label) { ++checks; if(!v) { std::cerr<<label<<"\n"; std::exit(1); } }
std::array<Input,12> idle() { std::array<Input,12> in{}; for(auto& i:in)i.connected=true; return in; }

void acknowledgeGeno(ramen::Session& s,unsigned mask=15) {
 if(!s.genoScene.active)return;
 std::array<ramen::Input,12> input{};for(auto& p:input)p.connected=true;
 for(int t=0;t<390;t++)s.step(input,mask);
 input[0].interact=true;s.step(input,mask);input[0].interact=false;s.step(input,mask);
}

int main() {
 CampaignProgress p; Restaurant meal;
 for(int i=0;i<7;i++) require(validSoy(static_cast<Soy>(i)),"all initial soy types");
 require(!validSoy(static_cast<Soy>(-1))&&!validSoy(static_cast<Soy>(18)),"invalid soy rejected");
 require(!p.select(12,1,meal)&&!p.select(0,7,meal),"purchase bounds");
 require(p.select(0,1,meal)&&meal.diners[0].tickets==4 && p.equipped[0]==Soy::Light,"first purchase charges once");
 require(p.select(0,1,meal)&&meal.diners[0].tickets==4,"owned equip free");
 require(!p.select(0,2,meal)&&meal.diners[0].tickets==4 && p.equipped[0]==Soy::Light,"insufficient tickets atomic");
 require(p.equipped[1]==Soy::None && meal.diners[1].tickets==8,"purchase isolated");
 require(p.combatSoy(0)==Soy::None,"opening always unupgraded"); p.beginRun(RunKind::Rematch);require(p.combatSoy(0)==Soy::Light,"rematch equipment");
 CampaignProgress restored; auto saved=saveProgress(p); require(loadProgress(saved,restored)&&saveProgress(restored)==saved&&!restored.shopOpen,"progress roundtrip");
 auto reject=[&](std::string bad) { auto before=saveProgress(restored);require(!loadProgress(bad,restored)&&saveProgress(restored)==before,"transactional rejection"); };
 for(std::size_t i=0;i<saved.size();i++){ auto bad=saved;bad[i]=bad[i]=='3'?'4':'3';reject(bad); }
 reject(std::string(513,'x'));reject("RTPROGRESS 2 0\n");
 for(const char* raw:{"-1 0 0 0 0 1 0 1 0 1 0 1 0","0 9 0 0 0 1 0 1 0 1 0 1 0","0 0 0 0 1 1 0 1 0 1 0 1 0","0 0 0 0 0 128 0 1 0 1 0 1 0","0 0 0 0 0 1 6 1 0 1 0 1 0","0 0 0 0 0 1 0 1 0 1 0 1 0 extra"}) { std::string rawText=raw;reject("RTPROGRESS 1 "+std::to_string(mealHash(rawText))+"\n"+rawText); }
 CampaignProgress saturated; saturated.victories=100000;saturated.defeats=100000;Arena done=makeOpeningFight();done.targetHealth=0;done.boss.phase=3;done.poltriumphDefeated=true;done.boss.defeat();require(saturated.observe(done,1)&&saturated.victories==100000&&validProgress(saturated),"outcome counters saturate");
 auto in=idle();p.open();p.cursor[1]=2;in[1].interact=true;for(int t=0;t<60;t++)p.stepShop(in,15,meal);require(p.equipped[1]==Soy::None,"held opening confirm blocked");in[1].interact=false;p.stepShop(in,15,meal);in[1].interact=true;for(int t=0;t<100;t++)p.stepShop(in,15,meal);require(p.equipped[1]==Soy::Dark&&meal.diners[1].tickets==2,"held purchase charged once");in[1].dodge=true;p.stepShop(in,15,meal);require(!p.shopOpen,"menu closes");
 Arena base(true),light(true);base.setPresence(1);light.setPresence(1);light.soy[0]=Soy::Light;in=idle();in[0].x=1;base.step(in);light.step(in);require(light.players[0].x>base.players[0].x,"light walking advantage");
 require(eggDamage(Soy::Aged,10)==12&&eggDamage(Soy::Aged,30)==37&&eggDamage(Soy::None,30)==30,"aged damage bounded");
 require(resistantDamage(Soy::Dark,25,true,false)==17&&resistantDamage(Soy::Tamari,22,false,true)==15&&resistantDamage(Soy::Dark,34,false,false)==34,"specific elemental resistance");
 auto attack=[&](Soy soy,BossAttack type) { Arena a(true);a.setPresence(1);a.players[0].x=0;a.players[0].z=0;a.soy[0]=soy;a.boss.x=0;a.boss.z=-2;a.boss.directionZ=1;a.boss.height=0;a.boss.attack=type;a.boss.state=BossState::Execute;a.boss.timer=100;a.step(idle());return a; };
 require(attack(Soy::None,BossAttack::Fire).players[0].health==70&&attack(Soy::Dark,BossAttack::Fire).players[0].health==80,"actual fire pipeline");
 require(attack(Soy::White,BossAttack::Scream).players[0].stunTicks==27&&attack(Soy::None,BossAttack::Scream).players[0].stunTicks==45,"actual stun pipeline");
 Arena poison(true),garlic(true);poison.setPresence(1);garlic.setPresence(1);poison.players[0].poisonDoses=1;garlic.players[0].poisonDoses=1;garlic.soy[0]=Soy::Garlic;poison.boss.state=garlic.boss.state=BossState::Recovery;poison.boss.timer=garlic.boss.timer=10000;
 for(int t=0;t<120;t++){poison.step(idle());garlic.step(idle());require(garlic.players[0].poisonTicks<30,"old checkpoint poison bound");}require(poison.players[0].health==96&&garlic.players[0].health==98,"garlic alternate poison ticks");Arena loaded;require(loadArenaState(saveArenaState(garlic),loaded),"buffed fight checkpoint compatible");
 garlic.setPresence(3);garlic.players[0].poisonDoses=2;garlic.players[1].x=garlic.players[0].x+.7f;garlic.players[1].z=garlic.players[0].z;garlic.step(idle());require(garlic.players[1].poisonDoses==1,"garlic does not remove contagion");
 Arena aged(true);aged.setPresence(1);aged.soy[0]=Soy::Aged;aged.boss.state=BossState::Recovery;aged.boss.timer=1000;auto charge=idle();charge[0].charge=true;
 for(int t=0;t<60;t++) aged.step(charge);charge[0].charge=false;aged.step(charge);bool found=false;for(const auto& egg:aged.eggs) if(egg.active&&egg.damage==37) found=true;
 require(found,"actual charged aged projectile");require(loadArenaState(saveArenaState(aged),loaded),"charged aged projectile save roundtrip");
 aged.eggs[0].damage=401; require(!loadArenaState(saveArenaState(aged),loaded),"damage above new real bound still rejected");
 for(std::uint64_t t=0;t<1000;t++) { auto f=chickenFarewell(t);require(f.white>=0&&f.white<=1&&f.rise>=0&&f.rise<=1&&f.offset>=0&&f.offset<=11.71f,"bounded farewell");if(t<210) require(f.offset==0,"collapse whiten scream before departure"); }
 require(!chickenFarewell(119).scream&&chickenFarewell(120).scream&&!chickenFarewell(150).scream&&chickenFarewell(600).gone,"farewell stages");require(chickenFarewell(~std::uint64_t(0)).gone,"farewell saturation");
 CampaignProgress record; Arena won=makeOpeningFight();won.targetHealth=0;won.boss.phase=3;won.poltriumphDefeated=true;won.boss.defeat();require(record.observe(won,1)&&record.openingVictory&&record.victories==1,"opening victory acknowledged");for(int t=0;t<1000;t++)require(!record.observe(won,1)&&record.victories==1,"idempotent outcome");require(loadProgress(saveProgress(record),restored)&&!restored.observe(won,1),"no repeated victory on reload");
 record.beginRun(RunKind::Rematch);won.targetHealth=600;won.poltriumphDefeated=false;won.players[0].health=0;require(record.observe(won,1)&&record.defeats==1,"defeat recorded");
 Session s;s.opening=MarketOpening::afterOrder();s.arena.setPresence(1);s.arena.players[0].health=0;s.step(idle(),1);acknowledgeGeno(s,1);require(s.progress.result==RunResult::Defeat&&s.openCounter(),"defeat-to-counter loop");s.story.close();require(s.openSoy(),"counter soy case");s.progress.cursor[0]=5;in=idle();s.step(in,1);in[0].interact=true;s.step(in,1);require(s.progress.equipped[0]==Soy::Aged&&s.meal.diners[0].tickets==2,"integrated purchase");s.openSoy();s.startHungryFight(1);s.step(idle(),1);require(s.arena.soy[0]==Soy::Aged&&s.progress.result==RunResult::Active,"persistent rematch modifiers");
 Session simultaneous;s.opening=MarketOpening::afterOrder();simultaneous.opening=s.opening;simultaneous.arena.setPresence(1);simultaneous.arena.players[0].health=0;simultaneous.step(idle(),1);acknowledgeGeno(simultaneous,1);in=idle();in[0].collect=true;in[0].interact=true;simultaneous.step(in,1);require(simultaneous.meal.counterOpen,"counter takes priority over retry on simultaneous input");
 Session exit;exit.opening=MarketOpening::afterOrder();exit.arena.setPresence(1);exit.arena.players[0].health=0;exit.step(idle(),1);acknowledgeGeno(exit,1);exit.openCounter();exit.story.close();exit.meal.diners[0].cursor=kActionLeave;for(int t=0;t<25;t++)exit.step(idle(),1);in=idle();in[0].interact=true;for(int t=0;t<60;t++)exit.step(in,1);require(!exit.meal.counterOpen&&exit.progress.result==RunResult::Defeat&&exit.arena.players[0].health==0,"held menu confirm cannot trigger postfight retry");
 Session late;late.opening=MarketOpening::afterOrder();late.arena.setPresence(1);late.arena.players[0].health=0;late.step(idle(),1);acknowledgeGeno(late,1);late.arena.setPresence(3);auto x=late.arena.players[1].x;in=idle();in[1].x=1;late.step(in,3);require(late.progress.result==RunResult::Defeat&&late.arena.players[1].x==x&&late.counterAllowed(),"late join cannot resurrect ended encounter");
 s.beginProgressRestore();require(s.progress.kind==RunKind::Legacy&&!s.progress.openingVictory,"old save does not invent opening achievement");
 for(int n=0;n<10000;n++) { unsigned player=static_cast<unsigned>(n%4);int choice=n%7;record.select(player,choice,meal);require(validProgress(record),"bounded repeated shop operations");CampaignProgress round;require(loadProgress(saveProgress(record),round),"repeat progress persistence"); }
 std::uint32_t seed=71; Session soak; soak.opening=MarketOpening::afterOrder();soak.progress.beginRun(RunKind::Rematch);soak.arena.setPresence(15);for(unsigned i=0;i<4;i++) {soak.progress.owned[i]=127;soak.progress.equipped[i]=static_cast<Soy>(i+3);}
 for(int t=0;t<12000;t++) { if(t%1200==0) soak.startHungryFight(15);in=idle();for(auto& input:in) {seed=seed*1664525u+1013904223u;input.x=float(int(seed%3)-1);input.z=float(int((seed>>5)%3)-1);input.aimX=float(int((seed>>8)%3)-1);input.aimZ=float(int((seed>>12)%3)-1);input.fire=seed%7==0;input.charge=seed%5==0;input.dodge=seed%29==0;}acknowledgeGeno(soak);soak.step(in,15);require(validProgress(soak.progress),"four-player progression soak valid");if(t%60==0){Arena checkpoint;CampaignProgress account;require(loadArenaState(saveArenaState(soak.arena),checkpoint)&&loadProgress(saveProgress(soak.progress),account),"upgraded simulation checkpoint roundtrip");}}
 // --- Day 3 G8: the post-fight prompt names the Explore binding. ---
 {
  CampaignProgress g8Progress; Restaurant g8Meal;
  g8Progress.result=RunResult::Victory;
  const auto victory=progressText(g8Progress,g8Meal,1);
  require(victory.find("L2: explore")!=std::string::npos,"the victory prompt names L2 for explore");
  require(victory.find("Triangle: explore")==std::string::npos,"the victory prompt never names Triangle for explore");
  require(victory.find("Cross: retry")!=std::string::npos && victory.find("Square: ramen counter")!=std::string::npos,"the retry and counter prompts are unchanged");
  g8Progress.result=RunResult::Defeat;
  const auto defeat=progressText(g8Progress,g8Meal,1);
  require(defeat.find("L2: explore")!=std::string::npos && defeat.find("Triangle: explore")==std::string::npos,"the defeat prompt names L2 for explore too");
  g8Progress.result=RunResult::Active;
  require(progressText(g8Progress,g8Meal,1).find("retry")==std::string::npos,"an active run shows no post-fight prompt");
 }
 std::cout<<"Progression checks="<<checks<<" PASS: shop costs/isolation/holds, modifiers, poison/checkpoint bounds, outcome idempotence, saves, defeat-counter-rematch integration\n";
}

#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include "gameplay/boss_registry.h"
#include "gameplay/save_migration.h"
#include <cstdlib>
#include <iostream>
#include <cmath>
#include <sstream>
#include <vector>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"twelve_player assertion failed: "<<why<<'\n'; std::exit(1); } }
bool nearPos(float a,float b) { return std::abs(a-b)<1e-4f; }
std::array<Input,12> idle() { std::array<Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
// Rebuild a legacy (older-version) record text from a current-version
// text by keeping only the first `tokens` payload tokens and re-hashing.
// The token counts come from the documented per-record formats.
std::string legacyText(const std::string& current,const char* magic,int version,int tokens) {
 const auto nl=current.find('\n');
 std::istringstream s(current.substr(nl+1));
 std::string payload,tok;
 for(int i=0;i<tokens;i++) { if(!(s>>tok)) return ""; payload+=tok; payload+=' '; }
 return std::string(magic)+" "+std::to_string(version)+" "+std::to_string(mealHash(payload))+"\n"+payload;
}
}
int main() {
 // Formations: slots 0-3 keep their authored positions bit-identically;
 // slots 4-11 form further rows inside the arena/world bounds.
 {
  Arena a(true);
  require(a.players[0].x==-4.5f && a.players[0].z==3.5f,"slot 0 spawn unchanged");
  require(a.players[1].x==-1.5f && a.players[1].z==3.5f,"slot 1 spawn unchanged");
  require(a.players[2].x==1.5f && a.players[2].z==3.5f,"slot 2 spawn unchanged");
  require(a.players[3].x==4.5f && a.players[3].z==3.5f,"slot 3 spawn unchanged");
  require(a.players[4].x==-4.5f && a.players[4].z==2.0f,"slot 4 starts row 2");
  require(a.players[7].x==4.5f && a.players[7].z==2.0f,"slot 7 ends row 2");
  require(a.players[8].x==-4.5f && a.players[8].z==0.5f,"slot 8 starts row 3");
  require(a.players[11].x==4.5f && a.players[11].z==0.5f,"slot 11 ends row 3");
  require(Arena::pad(0)==-4.5f && Arena::pad(3)==4.5f && Arena::pad(4)==-4.5f,"pad columns repeat");
  require(Arena::padZ(0)==3.5f && Arena::padZ(4)==2.0f && Arena::padZ(8)==0.5f,"pad rows step");
  require(Arena::supplyX(0)==-4.5f && Arena::supplyX(3)==4.5f,"supply piles unchanged");
 }
 {
  DistrictWorld w;
  require(nearPos(w.walkers[0].x,-1.8f) && w.walkers[0].z==1.5f,"walker 0 unchanged");
  require(nearPos(w.walkers[3].x,1.8f) && w.walkers[3].z==1.5f,"walker 3 unchanged");
  require(nearPos(w.walkers[4].x,-1.8f) && nearPos(w.walkers[4].z,0.3f),"walker 4 row 2");
  require(nearPos(w.walkers[11].x,1.8f) && nearPos(w.walkers[11].z,-0.9f),"walker 11 row 3");
  MarketOpening o;
  require(nearPos(o.walkers[0].x,-1.8f) && o.walkers[0].z==3.5f,"opening walker 0 unchanged");
  require(nearPos(o.walkers[3].x,1.8f) && o.walkers[3].z==3.5f,"opening walker 3 unchanged");
  require(nearPos(o.walkers[4].z,2.3f) && nearPos(o.walkers[8].z,1.1f),"opening walkers form rows");
 }
 // Presence: all 12 bits work; flapping drops and restores cleanly.
 {
  Arena a(true);
  a.setPresence(4095);
  for(int i=0;i<12;i++) require(a.players[static_cast<std::size_t>(i)].present,"all 12 present at 4095");
  a.setPresence(1u<<11);
  require(!a.players[0].present && a.players[11].present,"only slot 11 present at bit 11");
  a.setPresence(0);
  for(int i=0;i<12;i++) require(!a.players[static_cast<std::size_t>(i)].present,"none present at 0");
  a.setPresence(4095|4096u);
  require(a.players[11].present,"bit 12 is ignored by setPresence");
 }
 // Twelve present players fight: movement, damage, latch, revive.
 {
  Arena a(true);
  a.setPresence(4095);
  auto in=idle();
  in[11].x=1.f;
  const float x0=a.players[11].x;
  a.step(in);
  require(a.players[11].x>x0,"slot 11 moves");
  require(a.encounterPartySize==12,"latch counts 12");
  require(a.phaseMaxHealth==1275,"latch scales to 1275 at 12 players, the same bar as four");
  a.players[11].health=0;
  a.players[0].x=a.players[11].x; a.players[0].z=a.players[11].z;
  auto revive=idle();
  revive[0].interact=true;
  for(int t=0;t<200 && a.players[11].health==0;t++) a.step(revive);
  require(a.players[11].health>0,"slot 11 is revivable");
 }
 // Four present players keep the old latch exactly (1-4 preservation).
 {
  Arena a(true);
  a.setPresence(15);
  a.step(idle());
  require(a.encounterPartySize==4,"latch counts 4 at presence 15");
  require(a.phaseMaxHealth==1275,"latch stays 1275 at 4 players");
  Arena solo(true);
  solo.setPresence(1);
  solo.step(idle());
  require(solo.encounterPartySize==1 && solo.phaseMaxHealth==600,"solo latch unchanged");
 }
 // Golden targeting over 12: slot 11 is reachable, fair, and tracked.
 {
  GoldenChicken b;
  std::array<CombatantView,12> v{};
  v[11]={0,2,true,false,100};
  require(b.fireTarget(v)==11,"fireTarget picks the only active slot 11");
  std::array<CombatantView,12> all{};
  for(auto& p:all) p={0,2,true,false,100};
  std::array<int,12> alive{};
  for(int i=0;i<12;i++) alive[static_cast<std::size_t>(i)]=i;
  const int t=b.selectTarget(all,alive,12);
  require(t>=0 && t<12,"selectTarget picks a slot in 0-11");
  b.step(all);
 }
 // Volley marks reach slot 11; Scramble with 12 active stays in bounds.
 {
  GoldenChicken b;
  std::array<CombatantView,12> v{};
  for(auto& p:v) p={1,1,true,false,100};
  b.startTelegraph(BossAttack::Electric,v,0);
  require((b.volleyTargets&(1u<<11))!=0,"volley marks slot 11");
  require(b.mark2X[11]==1.f && b.mark2Z[11]==1.f,"slot 11 mark holds its position");
  GoldenChicken s;
  s.startTelegraph(BossAttack::Scramble,v,0);
  require(s.markCount==4,"scramble keeps 4 zone marks at 12 players");
  GoldenChicken f;
  f.startTelegraph(BossAttack::FloorFrenzy,v,0);
  require(f.markCount==4,"floor frenzy keeps 4 zone marks at 12 players");
 }
 // Regional targeting: nearest wins, lowest slot wins ties, over 12.
 {
  CensusHen hen;
  std::array<CombatantView,12> v{};
  for(auto& p:v) p={9,9,true,false,100};
  v[11]={0.5f,0.5f,true,false,100};
  for(int t=0;t<61;t++) hen.step(v); // the 60-tick Approach timer must expire before selection
  require(hen.target==11,"nearest slot 11 is targeted");
  CensusHen tie;
  std::array<CombatantView,12> vt{};
  for(auto& p:vt) p={1,1,true,false,100};
  tie.target=5;
  for(int t=0;t<61;t++) tie.step(vt);
  require(tie.target==0,"tied distances pick the lowest slot");
 }
 // QTE membership at 12: slot 11 mashes, disconnects, and is judged.
 {
  QteSequence q;
  QtePrompt p{}; p.action=QteAction::Mash; p.targetPlayer=11; p.mashThreshold=2; p.windowTicks=60;
  require(q.begin(&p,1,true),"mash prompt for slot 11 begins");
  std::array<Input,12> in{};
  for(auto& i:in) i.connected=true;
  for(int t=0;t<20;t++) q.step(in,4095);
  in[11].dodge=true;
  q.step(in,4095);
  in[11].dodge=false;
  q.step(in,4095);
  in[11].dodge=true;
  q.step(in,4095);
  require(q.mashCount(11)>=2,"slot 11 mash presses count");
  require(q.results[11].success,"slot 11 mash succeeds");
 }
 // Save round-trips at 12: slot-11-distinct values survive.
 {
  std::array<CharacterLevel,12> levels{};
  levels[11].level=7; levels[11].xp=100; levels[11].attributes[0]=3; levels[11].bossWins=5;
  const auto text=saveLevels(levels);
  require(text.rfind("RTLEVEL 2 ",0)==0,"levels save at version 2");
  std::array<CharacterLevel,12> back{};
  require(loadLevels(text,back),"levels v2 loads");
  require(back[11].level==7 && back[11].xp==100 && back[11].attributes[0]==3 && back[11].bossWins==5,"slot 11 level survives");
  std::array<PlayerLoadout,12> loadouts{};
  loadouts[11]=startingLoadout(); loadouts[11].bowl=1; loadouts[11].ownedBowls=3;
  const auto ltext=saveLoadouts(loadouts);
  require(ltext.rfind("RTLOADOUT 2 ",0)==0,"loadouts save at version 2");
  std::array<PlayerLoadout,12> lback{};
  require(loadLoadouts(ltext,back,lback),"loadouts v2 loads");
  require(lback[11].bowl==1 && lback[11].ownedBowls==3,"slot 11 loadout survives");
  std::array<TechniqueMastery,12> mastery{};
  mastery[11].xp[0]=150;
  const auto mtext=saveMastery(mastery);
  require(mtext.rfind("RTMASTERY 2\n",0)==0,"mastery saves at version 2");
  std::array<TechniqueMastery,12> mback{};
  require(loadMastery(mtext,mback),"mastery v2 loads");
  require(mback[11].xp[0]==150,"slot 11 mastery survives");
 }
 {
  CampaignProgress prog;
  prog.owned[11]=(1u<<18)-1; prog.equipped[11]=Soy::Light;
  const auto text=saveProgress(prog);
  require(text.rfind("RTPROGRESS 4 ",0)==0,"progress saves at version 4");
  CampaignProgress back;
  require(loadProgress(text,back),"progress v4 loads");
  require(back.owned[11]==prog.owned[11] && back.equipped[11]==Soy::Light,"slot 11 soy survives");
 }
 {
  Restaurant r;
  r.diners[11].fullness=9; r.diners[11].tickets=7; r.diners[11].antidotes=2;
  const auto text=saveMealState(r);
  require(text.rfind("RTMEAL 5 ",0)==0,"meal saves at version 5 (RTMEAL 5 adds the Kuru health-buff flag)");
  Restaurant back;
  require(loadMealState(text,back),"meal v5 loads");
  require(back.diners[11].fullness==9 && back.diners[11].tickets==7 && back.diners[11].antidotes==2,"slot 11 diner survives");
 }
 {
  MarketCat c;
  c.relationships[11].trust=80;
  const auto text=saveCat(c);
  require(text.rfind("RTCAT 2 ",0)==0,"cat saves at version 2");
  MarketCat back;
  require(loadCat(text,back),"cat v2 loads");
  require(back.relationships[11].trust==80,"slot 11 cat trust survives");
 }
 {
  DistrictWorld w;
  w.enter(4095);
  w.walkers[11].x=3.25f; w.walkers[11].z=-1.5f; w.scooters[11].owned=false;
  const auto text=saveWorld(w);
  require(text.rfind("RTWORLD 8 ",0)==0,"world saves at version 8");
  DistrictWorld back;
  require(loadWorld(text,back),"world v7 loads");
  require(back.walkers[11].x==3.25f && back.walkers[11].z==-1.5f && !back.scooters[11].owned,"slot 11 walker and scooter survive");
  MarketOpening o=MarketOpening::afterOrder();
  o.walkers[11].x=1.25f; o.walkers[11].z=2.25f;
  const auto otext=saveOpeningState(o);
  require(otext.rfind("RTOPEN 5 ",0)==0,"opening saves at version 5");
  MarketOpening oback;
  require(loadOpeningState(otext,oback),"opening v5 loads");
  require(oback.walkers[11].x==1.25f && oback.walkers[11].z==2.25f,"slot 11 opening walker survives");
 }
 {
  Arena a(true);
  a.setPresence(4095);
  a.step(idle());
  a.players[11].health=42; a.players[11].inventory=5; a.players[11].x=2.5f;
  a.boss.timesTargeted[11]=7;
  const auto text=saveArenaState(a);
  require(text.rfind("RTARENA 7 ",0)==0,"arena saves at version 7");
  Arena back(false);
  require(loadArenaState(text,back),"arena v6 loads");
  require(back.players[11].health==42 && back.players[11].inventory==5 && back.players[11].x==2.5f,"slot 11 arena player survives");
  require(back.boss.timesTargeted[11]==7,"slot 11 boss memory survives");
  require(back.encounterPartySize==12,"arena party size survives");
 }
 // Legacy loads: v1 texts load with the first 4 identical and the
 // rest fresh defaults; nothing is fabricated for slots 4-11.
 {
  std::array<CharacterLevel,12> levels{};
  levels[0].level=5; levels[0].xp=50; levels[3].level=9;
  const auto v1=legacyText(saveLevels(levels),"RTLEVEL",1,44);
  std::array<CharacterLevel,12> back{};
  require(!v1.empty() && loadLevels(v1,back),"levels v1 loads");
  require(back[0].level==5 && back[0].xp==50 && back[3].level==9,"v1 first 4 identical");
  require(back[4].level==1 && back[4].xp==0 && back[11].level==1,"v1 slots 4-11 default");
  std::array<PlayerLoadout,12> loadouts{};
  loadouts[0]=startingLoadout(); loadouts[0].bowl=1; loadouts[0].ownedBowls=3;
  const auto lv1=legacyText(saveLoadouts(loadouts),"RTLOADOUT",1,68);
  std::array<PlayerLoadout,12> lback{};
  require(!lv1.empty() && loadLoadouts(lv1,back,lback),"loadouts v1 loads");
  require(lback[0].bowl==1 && lback[0].ownedBowls==3,"v1 loadout slot 0 identical");
  require(lback[11].bowl==startingLoadout().bowl && lback[11].ownedBowls==startingLoadout().ownedBowls,"v1 loadout slot 11 starts fresh");
  std::array<TechniqueMastery,12> mastery{};
  mastery[1].xp[3]=90;
  std::string mtext=saveMastery(mastery);
  std::string v1m="RTMASTERY 1\n";
  {
   std::istringstream s(mtext); std::string line;
   std::getline(s,line);
   for(int i=0;i<4;i++) { std::getline(s,line); v1m+=line; v1m+='\n'; }
  }
  std::array<TechniqueMastery,12> mback{};
  require(loadMastery(v1m,mback),"mastery v1 loads");
  require(mback[1].xp[3]==90 && mback[11].xp[0]==0,"v1 mastery first 4 identical, rest zero");
 }
 {
  CampaignProgress prog;
  prog.owned[0]=7; prog.equipped[0]=Soy::Light; prog.victories=2;
  const auto v3=legacyText(saveProgress(prog),"RTPROGRESS",3,14);
  CampaignProgress back;
  require(!v3.empty() && loadProgress(v3,back),"progress v3 loads");
  require(back.owned[0]==7 && back.equipped[0]==Soy::Light && back.victories==2,"v3 first slots identical");
  require(back.owned[11]==1 && back.equipped[11]==Soy::None,"v3 slot 11 defaults");
  Restaurant r;
  r.diners[2].fullness=6; r.diners[2].tickets=4;
  // RTMEAL writes three loops (diners, antidotes, miss trays), so a v3
  // payload takes the first 4 diners' segment of EACH loop, not a
  // flat token prefix: scalars + loop1[0..3] + loop2[0..3] + loop3[0..3].
  std::string mv3;
  {
   const auto current=saveMealState(r);
   std::istringstream in(current.substr(current.find('\n')+1));
   std::vector<std::string> tok; std::string t;
   while(in>>t) tok.push_back(t);
   require(tok.size()==158,"v5 meal payload has 158 tokens (146 + 12 Kuru buff flags)");
   std::string payload;
   for(int i=0;i<34;i++) payload+=tok[static_cast<std::size_t>(i)]+' ';
   for(int i=98;i<102;i++) payload+=tok[static_cast<std::size_t>(i)]+' ';
   for(int i=110;i<122;i++) payload+=tok[static_cast<std::size_t>(i)]+' ';
   mv3="RTMEAL 3 "+std::to_string(mealHash(payload))+"\n"+payload;
  }
  Restaurant rback;
  require(!mv3.empty() && loadMealState(mv3,rback),"meal v3 loads");
  require(rback.diners[2].fullness==6 && rback.diners[2].tickets==4,"v3 diner identical");
  require(rback.diners[11].fullness==Diner{}.fullness && rback.diners[11].tickets==Diner{}.tickets && rback.diners[11].antidotes==Diner{}.antidotes,"v3 diner 11 fresh");
  MarketCat c;
  c.relationships[1].trust=55;
  const auto cv1=legacyText(saveCat(c),"RTCAT",1,18);
  MarketCat cback;
  require(!cv1.empty() && loadCat(cv1,cback),"cat v1 loads");
  require(cback.relationships[1].trust==55 && cback.relationships[11].trust==0,"v1 cat first 4 identical, rest zero");
 }
 // Migration arity: v2 migrates 12, v1 migrates 4, mixed is Invalid.
 {
  std::array<CharacterLevel,12> levels{};
  std::array<PlayerLoadout,12> loadouts{};
  for(int i=0;i<12;i++) loadouts[static_cast<std::size_t>(i)]=startingLoadout();
  std::array<TechniqueMastery,12> mastery{};
  MigrationProposal prop;
  require(proposeMigration(saveLevels(levels),saveLoadouts(loadouts),saveMastery(mastery),prop),"v2 proposal builds");
  require(prop.legacy.slotCount==12,"v2 proposal has 12 slots");
  std::array<SlotConfirmation,12> conf{};
  for(auto& c:conf) c.confirmed=true;
  CharacterRoster roster;
  MigrationCommit commit;
  require(confirmMigration(prop,conf,roster,commit)==ConfirmResult::Ok,"v2 confirm builds");
  require(commit.candidateRoster.profiles.size()==12,"v2 migration creates 12 profiles");
  const auto v1levels=legacyText(saveLevels(levels),"RTLEVEL",1,44);
  const auto v1loadouts=legacyText(saveLoadouts(loadouts),"RTLOADOUT",1,68);
  std::string v1mastery="RTMASTERY 1\n";
  for(int i=0;i<4;i++) v1mastery+="0 0 0 0 0 0 0 0 0 0 0 0 0\n";
  MigrationProposal prop1;
  require(proposeMigration(v1levels,v1loadouts,v1mastery,prop1),"v1 proposal builds");
  require(prop1.legacy.slotCount==4,"v1 proposal has 4 slots");
  MigrationCommit commit1;
  require(confirmMigration(prop1,conf,roster,commit1)==ConfirmResult::Ok,"v1 confirm builds");
  require(commit1.candidateRoster.profiles.size()==4,"v1 migration creates 4 profiles despite 12 confirmations");
  MigrationProposal mixed;
  require(!proposeMigration(v1levels,saveLoadouts(loadouts),saveMastery(mastery),mixed),"mixed v1/v2 versions are rejected");
  require(!proposeMigration(saveLevels(levels),saveLoadouts(loadouts),v1mastery,mixed),"mixed mastery version is rejected");
 }
 std::cout<<"twelve_player checks="<<checks<<"\n";
 return 0;
}

// Level-up legend (2026-12-18): the victory banner's level-up line
// carried the seven-attribute legend every time, the longest line on
// each banner. It now carries the legend only until that player has
// spent a point; after that it names only the points to spend.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0, checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static bool has(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
static const std::string kLegend="Vitality +4 HP, Strength +2% egg damage, Agility +2% walk speed, Technique +2% charge, Endurance -2% stun, Precision +2% egg speed, Culinary Mastery +2% synergy";
static std::string lineOf(const std::string& t,const std::string& who) {
 const auto a=t.find(who+" reached level"); if(a==std::string::npos) return {};
 const auto b=t.find('\n',a); return t.substr(a,b==std::string::npos?std::string::npos:b-a);
}
int main() {
 // First level-up with nothing spent: legend shown.
 {
  Session s;
  s.recordRegionalVictory(BossId::KettleWarden,1);
  const auto l=lineOf(s.lastVictoryXpText,"P1 (June)");
  require(has(l,"reached level 2 (+1 attribute point to spend in the Bowl Builder: "+kLegend+")."),"first level-up teaches the legend: "+l);
 }
 // After spending a point: the next level-up names only the points.
 for(int a=0;a<kAttributeCount;a++) {
  Session s;
  s.levels[0].level=3; s.levels[0].xp=xpForLevel(3)-10;
  require(allocate(s.levels[0],static_cast<Attribute>(a)),"a point can be spent on attribute "+std::to_string(a));
  s.recordRegionalVictory(BossId::KettleWarden,1);
  const auto l=lineOf(s.lastVictoryXpText,"P1 (June)");
  require(has(l,"P1 (June) reached level 4 (+1 attribute point to spend in the Bowl Builder)."),"a spender's level-up names the point: "+l);
  require(!has(s.lastVictoryXpText,"Vitality +4 HP"),"no legend once a point was spent ("+std::to_string(a)+")");
 }
 // Multi-level jump with a spent point keeps the plural.
 {
  Session s;
  s.levels[0].level=2; require(allocate(s.levels[0],Attribute::Vitality),"P1 spends its level-2 point");
  s.levels[0].xp=150;
  s.progressionV2Enabled=true; // 450 XP for the Chalk Comb from 150/200 at level 2 lands at level 4
  s.awardVictoryXp(1u,false,BossId::ChalkComb,false);
  const auto l=lineOf(s.lastVictoryXpText,"P1 (June)");
  require(has(l,"reached level 4 (+2 attribute points to spend in the Bowl Builder)."),"multi-level spender reads plural without legend: "+l);
  require(!has(s.lastVictoryXpText,"Vitality +4 HP"),"multi-level spender: no legend");
 }
 // Two players: each line goes by its own player's spending.
 {
  Session s;
  s.levels[1].level=2; require(allocate(s.levels[1],Attribute::Strength),"P2 spends its level-2 point");
  s.levels[1].xp=xpForLevel(2)-10;
  s.levels[0].xp=xpForLevel(1)-10;
  s.recordRegionalVictory(BossId::KettleWarden,3u);
  const auto p1=lineOf(s.lastVictoryXpText,"P1 (June)");
  const auto p2=lineOf(s.lastVictoryXpText,"P2 (Theo)");
  require(has(p1,kLegend),"P1 never spent: legend: "+p1);
  require(!p2.empty() && !has(p2,"Vitality +4 HP") && has(p2,"to spend in the Bowl Builder)."),"P2 spent: no legend: "+p2);
 }
 // Level titles and unlocks still follow the shorter line.
 {
  Session s;
  s.levels[0].level=9; s.levels[0].xp=xpForLevel(9)-10;
  allocate(s.levels[0],Attribute::Agility);
  s.recordRegionalVictory(BossId::KettleWarden,1);
  const auto& t=s.lastVictoryXpText;
  require(has(t,"reached level 10 (+1 attribute point to spend in the Bowl Builder). New title: "),"title follows the short line: "+lineOf(t,"P1 (June)"));
  require(has(t,"Thin Alkaline Noodles"),"the level-10 unlock is still named");
 }
 std::cout<<"levelup_legend: "<<(checks-failures)<<"/"<<checks<<(failures==0?" PASS\n":" FAIL\n");
 return failures==0?0:1;
}

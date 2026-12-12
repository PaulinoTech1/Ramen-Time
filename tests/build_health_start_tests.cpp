// Boss fights start at the build's max health. Before this, every
// regional encounter (all fourteen seals, the Golden rematch and Susano)
// seeded 100 HP in its constructor and applyBuilds only copied the
// modifiers, so Vitality, the health bowls and the health synergies never
// raised starting HP; only Ajitama's pickup heal could reach the cap.
// The audit (solo, no crew, the phone's settings, points spent on
// Vitality and Strength) went from wiping on Lattice Bantam, Bellringer
// and Lantern Fowl to winning them once this was fixed.
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
static long checks=0;
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 // A default build: starting HP stays 100, so untouched saves and the
 // host bench stay bit-identical.
 {
  auto s=std::make_unique<Session>();
  s->applyBuilds();
  require(s->startRegionalFight(BossId::KettleWarden,1u),"a default-build fight starts");
  require(s->regional->arena().players[0].health==100,"a default build starts at 100 HP");
 }
 // Ten Vitality: 140 max HP, and the fight starts there.
 {
  auto s=std::make_unique<Session>();
  s->levels[0].level=11;
  for(int i=0;i<10;i++) require(allocate(s->levels[0],Attribute::Vitality),"a Vitality point spends");
  s->applyBuilds();
  require(s->arena.build[0].maxHealth==140,"ten Vitality is 140 max HP");
  require(s->startRegionalFight(BossId::KettleWarden,1u),"the Vitality fight starts");
  auto& p=s->regional->arena().players[0];
  require(p.health==140,"the fight starts at the build's 140 HP");
  require(p.lockPrevHealth==140,"the damage-interrupt baseline matches, so no false hit on the first step");
  // A mid-fight build refresh (a mastery tier-up) never heals.
  p.health=60; p.lockPrevHealth=60;
  s->regional->applyBuilds(s->arena.build);
  require(s->regional->arena().players[0].health==60,"a mid-fight applyBuilds does not heal");
 }
 // Two players: each slot starts at its own build's max.
 {
  auto s=std::make_unique<Session>();
  s->levels[1].level=6;
  for(int i=0;i<5;i++) require(allocate(s->levels[1],Attribute::Vitality),"player 2 spends Vitality");
  s->applyBuilds();
  require(s->startRegionalFight(BossId::KettleWarden,3u),"the two-player fight starts");
  require(s->regional->arena().players[0].health==100,"player 1 keeps 100");
  require(s->regional->arena().players[1].health==120,"player 2 starts at 120");
 }
 // The Golden rematch and Susano are regional encounters too.
 for(BossId id:{BossId::GoldenChicken,BossId::SusanoChicken}) {
  auto s=std::make_unique<Session>();
  s->levels[0].level=6;
  for(int i=0;i<5;i++) allocate(s->levels[0],Attribute::Vitality);
  s->applyBuilds();
  require(s->constructEncounter(id,1u,true,false),"the Golden or Susano encounter builds");
  require(s->regional->arena().players[0].health==120,"the Golden rematch and Susano start at build HP");
 }
 std::cout<<"build_health_start: "<<checks<<" checks passed\n";
 return 0;
}

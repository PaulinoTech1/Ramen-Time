// Boss health bar removal (Boss 2026-11-24): the overhead boss health
// bar above a boss's head is gone, because the top-of-screen HUD bar
// already measures boss HP. Two draw paths carried the overhead bar:
//  (1) the Golden Chicken opening fight, whose fight model drew the
//      in-model G5 bar through buildTransitionChickenModel;
//  (2) every regional fight, whose drawRegionalFight drew a dark
//      backing plus green fill above the boss for all 19 bosses.
// Both are removed at the draw call: the transition helper now builds
// the fight model with the bar suppressed (the same suppression the
// entrance, the regional rematch, and the domain show already used),
// and the regional box() pair is deleted. The top-of-screen bar is
// untouched: it reads boss HP through Arena targetHealth/phaseMaxHealth
// (opening) and RegionalFight bossHealth()/bossMaxHealth() (regional),
// and this suite pins those values are still live. Player health bars
// are a different feature and are not covered here.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/boss_registry.h"
#include "gameplay/models.h"
#include "gameplay/session.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"boss overhead bar assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
// Exact structural equality: same part count, same per-part colour,
// same vertices. A stray bar part (backing or fill) fails it.
bool modelsEqual(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  const auto& pa=a.parts[i]; const auto& pb=b.parts[i];
  if(pa.r!=pb.r || pa.g!=pb.g || pa.b!=pb.b) return false;
  if(pa.mesh.vertices.size()!=pb.mesh.vertices.size()) return false;
  for(std::size_t v=0;v<pa.mesh.vertices.size();v++) {
   const auto& va=pa.mesh.vertices[v]; const auto& vb=pb.mesh.vertices[v];
   if(va.x!=vb.x || va.y!=vb.y || va.z!=vb.z) return false;
  }
 }
 return true;
}
GoldenChicken chicken(int phase) { GoldenChicken b; b.phase=phase; return b; }
void checkNoBar(int phase,int health,int ticks) {
 GoldenChicken b=chicken(phase);
 const auto fight=buildTransitionChickenModel(b,health,ticks,0.f,600,phase,false,0.f);
 const auto noBar=buildChickenModel(b,health,ticks,0.f,false,600);
 require(!fight.parts.empty(),"the fight model still draws the boss");
 require(modelsEqual(fight,noBar),"the fight model is exactly the no-bar model");
 require(fight.parts.size()==noBar.parts.size(),"the fight model has no extra bar parts");
}
} // namespace
int main() {
 // --- The opening fight model carries no overhead bar, any phase, any HP ---
 for(int ph=1;ph<=3;ph++) checkNoBar(ph,600,0);
 for(int ph=1;ph<=3;ph++) checkNoBar(ph,300,30);
 // --- The bar is gone even when the model gains parts (hackle, stars) ---
 {
  GoldenChicken b=chicken(1); b.enraged=true; b.selfStunned=true;
  const auto fight=buildTransitionChickenModel(b,600,0,0.f,600,1,false,0.f);
  const auto noBar=buildChickenModel(b,600,0,0.f,false,600);
  require(!fight.parts.empty(),"the enraged self-stunned fight model still draws the boss");
  require(modelsEqual(fight,noBar),"the enraged self-stunned fight model has no bar part");
 }
 // --- The cutscene renders carry no bar either: phase override, windup, sink ---
 {
  GoldenChicken b=chicken(1);
  const auto over=buildTransitionChickenModel(b,600,30,0.f,600,2,false,0.f);
  GoldenChicken b2=chicken(2);
  require(modelsEqual(over,buildChickenModel(b2,600,30,0.f,false,600)),"the phase-override render has no bar part");
  const auto raised=buildTransitionChickenModel(b,600,30,0.f,600,1,true,0.f);
  GoldenChicken tele=chicken(1); tele.state=BossState::Telegraph;
  require(modelsEqual(raised,buildChickenModel(tele,600,30,0.f,false,600)),"the windup render has no bar part");
  const auto sunk=buildTransitionChickenModel(b,600,30,0.f,600,1,false,-1.5f);
  auto shifted=buildChickenModel(b,600,30,0.f,false,600);
  for(auto& part:shifted.parts) for(auto& v:part.mesh.vertices) v.y+=-1.5f;
  require(modelsEqual(sunk,shifted),"the sunk render has no bar part");
 }
 // --- The top-of-screen bar's data is intact: the HUD still measures boss HP ---
 {
  Arena arena(true);
  require(arena.targetHealth==600,"the opening fight starts at full boss HP");
  require(arena.phaseMaxHealth==600,"the opening fight's boss max is 600");
  RegionalFight kettle{KettleWardenEncounter{BossId::KettleWarden,400,350,1}};
  require(kettle.bossHealth()==400,"the Kettle Warden starts at full HP");
  require(kettle.bossMaxHealth()==400,"the Kettle Warden's max is its solo HP");
  RegionalFight brine{BrineMatriarchEncounter{BossId::BrineMatriarch,600,350,1}};
  require(brine.bossHealth()==600,"the Brine Matriarch starts at full HP");
  require(brine.bossMaxHealth()==600,"the Brine Matriarch's max is its solo HP");
  RegionalFight golden{GoldenChickenEncounter{BossId::GoldenChicken,1200,600,1}};
  require(golden.bossHealth()==1200,"the Golden rematch starts at full HP");
  require(golden.bossMaxHealth()==1200,"the Golden rematch's max is its solo HP");
 }
 std::cout<<checks<<" boss overhead bar checks passed\n";
 return 0;
}

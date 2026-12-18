// Next fact on the next press (2026-12-18): a landmark examine holds for
// 240 ticks (4 s), and a press inside that window did nothing at all, so
// a player who read a fact and pressed for the next one met several dead
// presses in a row at every landmark. Now the player who started the
// examine moves on with their next press once the banner is on its last
// page and has been up half a second (a double tap still can't skip a
// fact). Page turns still come first; a second player's press still
// waits for the first player's fact.
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static std::unique_ptr<Session> exploreAt(AreaId area,float x,float z,unsigned presence) {
 auto s=std::make_unique<Session>();
 s->opening.stage=OpeningStage::Fight; s->progress.beginRun(RunKind::Opening);
 s->arena=makeOpeningFight(); s->applyBuilds(); s->arena.setPresence(presence); s->meal.beginFight();
 s->progress.result=RunResult::Victory; s->progress.openingVictory=true;
 s->world.enter(presence); s->world.area=area;
 s->clock.minuteOfDay=12*60;
 for(unsigned p=0;p<12;p++) if(presence&(1u<<p)) { s->world.walkers[p].x=x+0.3f*static_cast<float>(p); s->world.walkers[p].z=z; }
 s->step(idle(),presence); s->step(idle(),presence);
 for(unsigned p=0;p<12;p++) if(presence&(1u<<p)) { s->world.walkers[p].x=x+0.3f*static_cast<float>(p); s->world.walkers[p].z=z; }
 return s;
}
static void wait(Session& s,int ticks,unsigned presence) { for(int t=0;t<ticks;t++) s.step(idle(),presence); }
static void press(Session& s,unsigned player,unsigned presence) { s.step(idle(),presence); auto in=idle(); in[player].interact=true; s.step(in,presence); }
struct Landmark { const char* name; AreaId area; float x,z; std::function<int(const Session&)> count; };
int main() {
 const Landmark marks[]={
  {"Turtle Boy",AreaId::WorcesterCommon,0.f,0.f,[](const Session& s){ return s.turtle.interactionsThisVisit; }},
  {"the Common",AreaId::WorcesterCommon,-5.f,-2.f,[](const Session& s){ return s.worcesterCommon.interactionsThisVisit; }},
  {"Mechanics Hall",AreaId::WorcesterCommon,2.f,-2.f,[](const Session& s){ return s.mechanicsHall.interactionsThisVisit; }},
  {"Bancroft Tower",AreaId::WorcesterCommon,-4.f,0.f,[](const Session& s){ return s.bancroftTower.interactionsThisVisit; }},
  {"the Totality wall",AreaId::SouthbridgeStreet,0.f,-2.f,[](const Session& s){ return s.totalityWall.interactionsThisVisit; }},
  {"Union Station",AreaId::PortlandStreet,5.f,-2.f,[](const Session& s){ return s.unionStation.interactionsThisVisit; }},
  {"the Blackstone Canal",AreaId::Canal,-5.f,2.f,[](const Session& s){ return s.blackstoneCanal.interactionsThisVisit; }},
  {"Green Hill Park",AreaId::Market,2.f,0.f,[](const Session& s){ return s.greenHillPark.interactionsThisVisit; }},
  {"the Antiquarian Society",AreaId::NorwichStreet,0.f,-2.f,[](const Session& s){ return s.antiquarianSociety.interactionsThisVisit; }},
 };
 for(const auto& m:marks) {
  const std::string n=m.name;
  // 1. A player reading at their own pace: a press every 40 ticks (2/3 s)
  // turns a page while one is left, and otherwise shows the next fact.
  {
   auto s=exploreAt(m.area,m.x,m.z,1u);
   press(*s,0,1u);
   require(m.count(*s)==1,n+": the first press examines");
   int pageTurns=0;
   for(int k=0;k<30 && m.count(*s)<5;k++) {
    wait(*s,38,1u);
    const bool paging=s->ambientPaging(); const int before=m.count(*s);
    press(*s,0,1u);
    if(paging) { require(m.count(*s)==before,n+": a press with a page left turns the page"); pageTurns++; }
    else require(m.count(*s)==before+1,n+": a press on the last page shows the next fact (no dead press), fact "+std::to_string(before+1));
   }
   require(m.count(*s)==5,n+": five facts in a reading pace of one press every 40 ticks");
   std::cout<<n<<": five facts, "<<pageTurns<<" page turns\n";
  }
  // 2. A double tap on a one-page fact does not skip it.
  {
   auto f=exploreAt(m.area,m.x,m.z,1u);
   press(*f,0,1u);
   if(!f->ambientPaging()) { wait(*f,8,1u); press(*f,0,1u); require(m.count(*f)==1,n+": a double tap on a one-page fact does not skip it"); }
  }
  // 3. A second player's press waits for the first player's fact.
  {
   auto s=exploreAt(m.area,m.x,m.z,3u);
   press(*s,0,3u);
   int guard=0;
   while(s->ambientPaging() && guard++<8) { wait(*s,20,3u); press(*s,0,3u); }
   wait(*s,60,3u);
   press(*s,1,3u);
   require(m.count(*s)==1,n+": a second player's press does not cut the first player's fact short");
  }
 }
 std::cout<<"next_fact_press: "<<checks<<" checks passed\n";
 return 0;
}

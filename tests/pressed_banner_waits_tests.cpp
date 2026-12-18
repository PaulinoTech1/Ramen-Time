// A long banner you pressed for waits while you stand there (2026-12-18).
// The landmark facts speak as "PLAYER 1:", which the talk hold does not
// count, so a three- or four-page fact vanished 6 s after it came up,
// on page 1, unless the player kept pressing "Confirm: more". Now the
// banner waits for the player who pressed while they stand where they
// pressed; walking away lets it run out on its usual schedule, and the
// last page runs out as before.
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
static void walkTo(Session& s,unsigned p,float x,float z,unsigned presence) { s.world.walkers[p].x=x; s.world.walkers[p].z=z; s.step(idle(),presence); }
struct Landmark { const char* name; AreaId area; float x,z; };
int main() {
 const Landmark marks[]={
  {"the Common",AreaId::WorcesterCommon,-5.f,-2.f},
  {"Mechanics Hall",AreaId::WorcesterCommon,2.f,-2.f},
  {"Bancroft Tower",AreaId::WorcesterCommon,-4.f,0.f},
  {"the Totality wall",AreaId::SouthbridgeStreet,0.f,-2.f},
  {"Union Station",AreaId::PortlandStreet,5.f,-2.f},
  {"the Blackstone Canal",AreaId::Canal,-5.f,2.f},
  {"Green Hill Park",AreaId::Market,2.f,0.f},
  {"the Antiquarian Society",AreaId::NorwichStreet,0.f,-2.f},
 };
 for(const auto& m:marks) {
  const std::string n=m.name;
  // 1. Standing still and reading slowly: page 1 waits, then the next
  // press shows page 2, and so on to the end.
  {
   auto s=exploreAt(m.area,m.x,m.z,1u);
   press(*s,0,1u);
   const std::string fact=s->ambientText; const int pages=s->ambientPageCount();
   require(pages>1,n+": the first fact runs past one page");
   wait(*s,1500,1u);
   require(s->ambientText==fact,n+": page 1 is still up after 25 s of standing there");
   require(s->ambientPaging(),n+": and it still says Confirm: more");
   for(int pg=1;pg<pages;pg++) {
    press(*s,0,1u);
    require(s->ambientText==fact && s->ambientPage==pg,n+": the next press shows page "+std::to_string(pg+1));
    if(pg<pages-1) { wait(*s,900,1u); require(s->ambientText==fact && s->ambientPage==pg,n+": page "+std::to_string(pg+1)+" waits too"); }
   }
   int t=0; while(t<2000 && s->ambientText==fact) { s->step(idle(),1u); t++; }
   require(t<=362,n+": the last page runs out on its usual schedule ("+std::to_string(t)+" ticks)");
  }
  // 2. Walking away lets page 1 run out.
  {
   auto s=exploreAt(m.area,m.x,m.z,1u);
   press(*s,0,1u);
   const std::string fact=s->ambientText;
   wait(*s,30,1u);
   walkTo(*s,0,m.x+2.5f,m.z+1.5f,1u);
   int t=0; while(t<2000 && s->ambientText==fact) { s->step(idle(),1u); t++; }
   require(t<=362,n+": walking away lets the fact run out ("+std::to_string(t)+" ticks)");
  }
  // 3. It waits for the player who pressed, not for whoever stays.
  {
   auto s=exploreAt(m.area,m.x,m.z,3u);
   press(*s,0,3u);
   const std::string fact=s->ambientText;
   wait(*s,30,3u);
   walkTo(*s,0,m.x+2.5f,m.z+1.5f,3u);
   int t=0; while(t<2000 && s->ambientText==fact) { s->step(idle(),3u); t++; }
   require(t<=362,n+": a second player standing there does not hold the first player's fact");
  }
  std::cout<<n<<": page 1 waits, walking away lets it go\n";
 }
 std::cout<<"pressed_banner_waits: "<<checks<<" checks passed\n";
}

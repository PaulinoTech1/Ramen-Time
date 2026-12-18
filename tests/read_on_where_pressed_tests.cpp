// Read on where you pressed (2026-12-18): a Confirm that posts a
// multi-page banner, followed by a second Confirm from the same spot,
// reads the next page. Before this, the second press went to whatever
// else claimed that spot: Hurricane Betty's sign answered with a "walk
// to the address plaque" hint before its own page 2, and a Convergence
// seat speech gave way to the talker standing beside the circle. A
// step into a shop is the exception: the interior has its own presses.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static std::unique_ptr<Session> exploreAt(AreaId area,float x,float z,bool allDown) {
 auto s=std::make_unique<Session>();
 s->opening.stage=OpeningStage::Fight; s->progress.beginRun(RunKind::Opening);
 s->arena=makeOpeningFight(); s->applyBuilds(); s->arena.setPresence(1u); s->meal.beginFight();
 s->progress.result=RunResult::Victory; s->progress.openingVictory=true;
 s->world.enter(1u); s->world.area=area;
 if(allDown) for(auto& b:s->bossProgress.bosses) b.defeated=true;
 s->world.walkers[0].x=x; s->world.walkers[0].z=z;
 s->step(idle(),1u); s->step(idle(),1u);
 s->world.walkers[0].x=x; s->world.walkers[0].z=z;
 return s;
}
static void pressAt(Session& s,float x,float z) {
 auto in=idle(); s.step(in,1u); s.world.walkers[0].x=x; s.world.walkers[0].z=z;
 in[0].interact=true; s.step(in,1u);
}
static std::string confirmLine(const std::string& g) {
 std::string line; std::size_t p=0;
 while(p<g.size()) { std::size_t e=g.find('\n',p); if(e==std::string::npos) e=g.size(); auto l=g.substr(p,e-p); if(l.rfind("P1 (",0)==0 && l.find("Press Confirm")!=std::string::npos) line=l; p=e+1; }
 return line;
}
int main() {
 // 1. Sweep: every spot whose guide offers a Confirm line, early game and
 // with every boss down. Where that press posts a paged banner and does
 // not step into a shop, the next press from the same spot turns its
 // page, and every page reads through to the end.
 int paged=0,readThrough=0,shops=0;
 for(int pass=0;pass<2;pass++) for(int a=0;a<kWorldAreas;a++) for(float x=-7.f;x<=7.f;x+=0.5f) for(float z=-5.f;z<=9.f;z+=0.5f) {
  auto sp=exploreAt(static_cast<AreaId>(a),x,z,pass==1); Session& s=*sp;
  const std::string line=confirmLine(s.explorationGuideText(1u));
  if(line.empty()) continue;
  pressAt(s,x,z);
  if(!s.ambientPaging()) continue;
  if(s.shopVisit.active) { shops++; continue; }
  paged++;
  const std::string where="area "+std::to_string(a)+" ("+std::to_string(x)+","+std::to_string(z)+") "+line+": ";
  const std::string text=s.ambientText;
  const int pages=bannerPageCount(text);
  for(int pg=s.ambientPage;pg+1<pages;pg++) {
   pressAt(s,x,z);
   require(s.ambientText==text,where+"the same banner stays up");
   require(s.ambientPage==pg+1,where+"the press turns to page "+std::to_string(pg+2));
  }
  readThrough++;
 }
 require(paged>=1000,"paged banners were exercised ("+std::to_string(paged)+")");
 require(readThrough==paged,"every paged banner read through");
 require(shops>0,"shop steps were seen and left to the interior");
 // 2. Hurricane Betty's: the sign reads through, then the next press at the
 // sign gives the plaque hint, and the plaque still inspects at the plaque.
 {
  float sx=0.f,sz=0.f; HurricaneBettysExterior::featureSpot(0,sx,sz);
  auto sp=exploreAt(AreaId::SouthbridgeStreet,sx,sz,false); Session& s=*sp;
  pressAt(s,sx,sz);
  require(s.ambientPaging(),"Betty's sign posts a paged banner");
  const std::string sign=s.ambientText;
  while(s.ambientPaging()) { const int pg=s.ambientPage; pressAt(s,sx,sz); require(s.ambientText==sign && s.ambientPage==pg+1,"Betty's sign reads on at the sign"); }
  pressAt(s,sx,sz);
  require(s.ambientText.find("walk to the address plaque")!=std::string::npos,"after the last page the hint names the plaque");
  float px=0.f,pz=0.f; HurricaneBettysExterior::featureSpot(1,px,pz);
  for(int t=0;t<300;t++) s.step(idle(),1u); // the walk over; the sign's examine beat ends
  s.world.walkers[0].x=px; s.world.walkers[0].z=pz;
  const int before=s.bettysExterior.interactionsThisVisit;
  pressAt(s,px,pz);
  require(s.bettysExterior.interactionsThisVisit==before+1,"the plaque inspects at the plaque");
 }
 // 3. Moving off the spot ends the read-on: a press from a spot more than
 // 0.6 away goes to what is there (the plaque, with the sign still paged).
 {
  float sx=0.f,sz=0.f; HurricaneBettysExterior::featureSpot(0,sx,sz);
  auto sp=exploreAt(AreaId::SouthbridgeStreet,sx,sz,false); Session& s=*sp;
  pressAt(s,sx,sz);
  require(s.ambientPaging(),"Betty's sign pages");
  const std::string sign=s.ambientText;
  float px=0.f,pz=0.f; HurricaneBettysExterior::featureSpot(1,px,pz);
  for(int t=0;t<300;t++) s.step(idle(),1u); // the walk over; the sign's examine beat ends
  s.world.walkers[0].x=px; s.world.walkers[0].z=pz;
  require(s.ambientText==sign && s.ambientPaging(),"the sign still has pages left when the walk ends");
  pressAt(s,px,pz);
  require(s.bettysExterior.interactionsThisVisit==2,"at the plaque the press inspects the plaque, not the sign's page");
 }
 std::cout<<"read_on_where_pressed: "<<paged<<" paged banners read through, "<<shops<<" shop steps left to the interior; "<<checks<<" checks pass\n";
 return 0;
}

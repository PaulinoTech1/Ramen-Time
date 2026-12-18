// Square inside a shop (2026-12-18): inside a boss shop or Miss Ramen the
// touch bar showed RETURN TO MARKET and the guide and voice still said "Press Square (Collect) to return to the
// Market", but Square does nothing until the party walks out; the shop
// text itself says to walk out the south door. Inside a shop every guide
// and voice line that names Square now names the door first, the touch
// bar hides the button, and the retreat works back on the street.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static std::unique_ptr<Session> exploreIn(AreaId area) {
 auto s=std::make_unique<Session>();
 s->opening.stage=OpeningStage::Fight; s->progress.beginRun(RunKind::Opening);
 s->arena=makeOpeningFight(); s->applyBuilds(); s->arena.setPresence(1u); s->meal.beginFight();
 s->progress.result=RunResult::Victory; s->progress.openingVictory=true;
 s->world.enter(1u); s->world.area=area; s->world.gateCooldown=0;
 s->step(idle(),1u);
 return s;
}
// Every line of text that names Square also names the door.
static void squareLinesNameTheDoor(const std::string& text,const std::string& where) {
 std::size_t p=0;
 while(p<text.size()) {
  std::size_t e=text.find('\n',p); if(e==std::string::npos) e=text.size();
  const std::string l=text.substr(p,e-p);
  const bool namesSquareButton=l.find("Square (")!=std::string::npos || l.find("Press Square")!=std::string::npos || l.find("Square returns")!=std::string::npos;
  if(namesSquareButton && l.find("Market")!=std::string::npos)
   require(l.find("Walk out")!=std::string::npos || l.find("Step outside")!=std::string::npos || l.find("step outside")!=std::string::npos,
           where+": a Square line names the door first: "+l);
  p=e+1;
 }
}
static void walkOut(Session& s) {
 for(int t=0;t<600 && s.shopVisit.active;t++) { auto in=idle(); in[0].z=1.f; s.step(in,1u); }
}
static void pressSquare(Session& s) {
 for(int t=0;t<30;t++) s.step(idle(),1u);
 auto c=idle(); c[0].collect=true; s.step(c,1u); s.step(idle(),1u);
}
int main() {
 int shops=0;
 // 1. Every boss shop but Susano's (no interior) and the Golden Chicken's
 // (the Market, where Square opens the counter), entered on a street away
 // from the Market, early in the run and with every seal held.
 const AreaId streets[]={AreaId::Canal,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::SouthbridgeStreet};
 for(int pass=0;pass<2;pass++) for(AreaId area:streets) for(int b=0;b<kBossCount;b++) {
  const auto id=static_cast<BossId>(b);
  if(id==BossId::SusanoChicken || id==BossId::GoldenChicken) continue;
  auto sp=exploreIn(area); Session& s=*sp;
  if(pass==1) for(auto& r:s.bossProgress.bosses) { r.discovered=true; r.defeated=true; }
  if(!s.enterBossShopVisit(id,0,1u)) continue;
  shops++;
  const std::string where="area "+std::to_string(static_cast<int>(area))+" boss "+std::to_string(b)+(pass?" (all seals)":"");
  squareLinesNameTheDoor(s.explorationGuideText(1u),where+" guide");
  squareLinesNameTheDoor(voiceGuideText(s,1u),where+" voice");
  require(s.explorationGuideText(1u).find("Walk out the south door, then press Square (Collect) to return to the Market.")!=std::string::npos,where+": the guide names the door and Square");
  require(!s.marketRetreatAvailable(),where+": the touch bar shows no RETURN TO MARKET inside the shop");
  pressSquare(s);
  require(s.shopVisit.active && s.world.area==area,where+": Square inside the shop keeps the party inside, as the line says");
  walkOut(s);
  require(!s.shopVisit.active,where+": the south door lets the party out");
  require(s.explorationGuideText(1u).find("\nPress Square (Collect) to return to the Market.")!=std::string::npos,where+": back on the street the plain retreat line returns");
  require(s.marketRetreatAvailable(),where+": back on the street the touch bar offers RETURN TO MARKET");
  pressSquare(s);
  require(s.world.area==AreaId::Market,where+": back on the street Square returns to the Market");
 }
 require(shops>=60,"boss shops were entered ("+std::to_string(shops)+")");
 // 2. Miss Ramen, before and after the #812 errand.
 for(int pass=0;pass<2;pass++) {
  auto sp=exploreIn(AreaId::SouthbridgeStreet); Session& s=*sp;
  if(pass==1) s.finishMissRamenErrand(1u);
  require(s.enterMissRamenVisit(0,1u),"Miss Ramen can be entered");
  const std::string where=std::string("Miss Ramen")+(pass?" (errand done)":"");
  squareLinesNameTheDoor(s.explorationGuideText(1u),where+" guide");
  squareLinesNameTheDoor(voiceGuideText(s,1u),where+" voice");
  require(!s.marketRetreatAvailable(),where+": no RETURN TO MARKET button inside Miss Ramen");
  walkOut(s);
  require(!s.shopVisit.active,where+": the south door lets the party out");
  require(s.marketRetreatAvailable(),where+": RETURN TO MARKET is back on Southbridge Street");
 }
 std::cout<<"shop_square_line: "<<shops<<" boss shop visits and Miss Ramen name the door before Square; "<<checks<<" checks pass\n";
 return 0;
}

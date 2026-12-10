#include "gameplay/session.h"
#include "gameplay/egg_scatter.h"
#include <cstdlib>
#include <iostream>
using namespace ramen;
void check(bool b,const char* m) { if(!b) { std::cerr<<m<<"\n"; std::exit(1); } }
int main() {
 std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
 for(int p=0;p<4;p++) {
  auto o=MarketOpening::newGame();o.arrivalPage=kArrivalPages; unsigned mask=1u<<p; o.walkers[p].x=0;
  for(int t=0;t<160;t++) { in[p].z=-1; o.step(in,mask); }
  check(o.stage==OpeningStage::InsideMarket,"walk through entrance");
  check(o.ajitama==0,"entry alone never enforces");
  in[p].z=1; for(int t=0;t<180;t++) o.step(in,mask);
  check(o.stage==OpeningStage::OutsideMarket,"walk back outside");
  in[p].z=-1; for(int t=0;t<210;t++) o.step(in,mask);
  check(o.stage==OpeningStage::InsideMarket,"reentry not pingpong");
  in[p]={}; in[p].connected=true; o.walkers[p]={0,-2}; o.step(in,mask); in[p].interact=true; o.step(in,mask);
  check(o.stage==OpeningStage::Dialogue && o.ajitama==0,"only nearby confirm begins order");
  in[p].interact=false; o.step(in,mask);
 }
 auto collision=MarketOpening::newGame(); collision.arrivalPage=ramen::kArrivalPages; collision.stage=OpeningStage::InsideMarket; collision.walkers[0]={0,-2}; in={}; in[0].connected=true; in[0].z=-1;
 for(int t=0;t<200;t++) collision.step(in,1); check(collision.walkers[0].z>=-4.5f,"counter solid");
 collision.walkers[0]={-4,2.5f}; for(int t=0;t<150;t++) collision.step(in,1); check(collision.walkers[0].z>=1.79f,"table solid");
 auto absent=MarketOpening::newGame(); auto before=saveOpeningState(absent); for(int t=0;t<100;t++) absent.step(in,0); check(saveOpeningState(absent)==before,"no absent movement");
 for(int q=0;q<100;q++) check(ajitamaEnforcement(q)==(q>=4),"per bowl threshold"); check(!ajitamaEnforcement(1)&&!ajitamaEnforcement(3),"multiple permitted bowls not aggregated");
 for(auto stage:{OpeningStage::OutsideMarket,OpeningStage::InsideMarket}) { auto o=MarketOpening::newGame(); o.stage=stage; if(stage==OpeningStage::InsideMarket) o.arrivalPage=ramen::kArrivalPages; MarketOpening dest; check(loadOpeningState(saveOpeningState(o),dest)&&dest.stage==stage,"new checkpoint roundtrip"); }
 auto edge=MarketOpening::newGame(); edge.arrivalPage=ramen::kArrivalPages; edge.stage=OpeningStage::InsideMarket; edge.walkers[0]={-4,1.8000002f}; MarketOpening roundtrip; check(loadOpeningState(saveOpeningState(edge),roundtrip) && roundtrip.walkers[0].z==edge.walkers[0].z,"collision-edge float persistence exact");
 auto invalid=MarketOpening::newGame(); invalid.arrivalPage=ramen::kArrivalPages; invalid.stage=OpeningStage::InsideMarket; invalid.walkers[0]={0,-5.2f}; MarketOpening untouched; check(!loadOpeningState(saveOpeningState(invalid),untouched),"reject checkpoint inside counter");
 std::string old="0 0 0 -1 -1 0 0 0"; MarketOpening legacy; check(loadOpeningState("RTOPEN 1 "+std::to_string(openingHash(old))+"\n"+old,legacy),"old checkpoint supported");
 auto skip=MarketOpening::afterOrder(); skip.stage=OpeningStage::Entrance; skip.entranceTicks=0; check(skip.skipEntrance(),"skip permitted in arrival"); check(skip.step(in,1)&&skip.fightReady(),"skip hands off through normal init"); check(!skip.step(in,1)&&!skip.skipEntrance(),"no duplicate init");
 // Skip is a one-second Charge/R2 hold (or a touch long-press on SKIP
 // ARRIVAL). Confirm/X never skips, so a mash during the counter
 // conversation cannot drop the party into the fight early.
 {
  auto o=MarketOpening::afterOrder(); o.stage=OpeningStage::Entrance; o.entranceTicks=0;
  std::array<Input,12> idle{}; for(auto& i:idle) i.connected=true;
  check(!o.step(idle,1) && o.stage==OpeningStage::Entrance && o.entranceTicks==1,"idle ticks advance the entrance");
  auto confirmPress=idle; confirmPress[0].interact=true; confirmPress[0].fire=true;
  check(!o.step(confirmPress,1) && o.stage==OpeningStage::Entrance,"a fresh Confirm press does not skip the entrance");
  auto held=MarketOpening::afterOrder(); held.stage=OpeningStage::Entrance; held.entranceTicks=0; held.confirmHeld[0]=true;
  check(!held.step(confirmPress,1) && held.stage==OpeningStage::Entrance,"a held Confirm from dialogue does not skip");
  auto charge=idle; charge[0].charge=true;
  auto skipper=MarketOpening::afterOrder(); skipper.stage=OpeningStage::Entrance; skipper.entranceTicks=0;
  bool skipped=false; for(int t=1;t<=kOpeningSkipHoldTicks;t++) if(skipper.step(charge,1)) skipped=true;
  check(skipped && skipper.fightReady(),"holding Charge for one second skips the entrance");
  auto cancelled=MarketOpening::afterOrder(); cancelled.stage=OpeningStage::Entrance; cancelled.entranceTicks=0;
  auto cancelPress=idle; cancelPress[0].charge=true; cancelPress[0].cancel=true;
  bool cancelSkip=false; for(int t=1;t<=kOpeningSkipHoldTicks;t++) if(cancelled.step(cancelPress,1)) cancelSkip=true;
  check(!cancelSkip && cancelled.stage==OpeningStage::Entrance,"cancel blocks the Charge skip");
  auto ghost=MarketOpening::afterOrder(); ghost.stage=OpeningStage::Entrance; ghost.entranceTicks=0;
  auto ghostPress=idle; ghostPress[0].connected=false; ghostPress[0].charge=true;
  bool ghostSkip=false; for(int t=1;t<=kOpeningSkipHoldTicks;t++) if(ghost.step(ghostPress,1)) ghostSkip=true;
  check(!ghostSkip && ghost.stage==OpeningStage::Entrance,"a disconnected player cannot skip");
  auto second=MarketOpening::afterOrder(); second.stage=OpeningStage::Entrance; second.entranceTicks=0;
  auto secondPress=idle; secondPress[1].charge=true;
  bool secondSkip=false; for(int t=1;t<=kOpeningSkipHoldTicks;t++) if(second.step(secondPress,3)) secondSkip=true;
  check(secondSkip && second.fightReady(),"any present player may skip with Charge");
  auto dialogue=MarketOpening::afterOrder(); dialogue.stage=OpeningStage::Dialogue;
  check(!dialogue.skipEntrance(),"skipEntrance refuses outside the entrance");
  Session g; g.opening=MarketOpening::afterOrder(); g.opening.stage=OpeningStage::Entrance; g.opening.entranceTicks=0;
  std::array<Input,12> gin{}; gin[0].connected=true; gin[0].charge=true;
  for(int t=0;t<kOpeningSkipHoldTicks;t++) g.step(gin,1);
  check(g.opening.fightReady() && g.arena.targetHealth==600 && g.arena.finalPhase==3,"the controller skip hands off the full fight through the session");
 }
 Session s; s.opening=MarketOpening::newGame(); s.fortune=FortuneEncounter::mainStory(); check(!s.fortuneBlocking(),"control outside before fortune"); s.opening.stage=OpeningStage::InsideMarket; check(!s.fortuneBlocking(),"fortune deferred until the world is established");
 // Full Session path: free movement, mandatory fortune, nearby order, one skipped handoff.
 Session flow; flow.opening=MarketOpening::newGame(); flow.fortune=FortuneEncounter::mainStory(); flow.opening.walkers[0].x=0;
 in={};in[0].connected=true;
 for(int page=0;page<kArrivalPages;page++) {for(int t=0;t<kArrivalReadTicks;t++)flow.step(in,1);in[0].interact=true;flow.step(in,1);in[0].interact=false;flow.step(in,1);}
 in[0].z=-1;
 for(int t=0;t<160;t++) flow.step(in,1);
 check(flow.opening.stage==OpeningStage::InsideMarket && !flow.fortuneBlocking(),"session entry lets the Market establish itself first");
 in[0].z=0;
 check(!flow.fortune.complete(),"the fortune remains available later, without interrupting the counter introduction");
 in[0].interact=false; in[0].z=-1; for(int t=0;t<150;t++) flow.step(in,1); in[0].z=0; in[0].interact=true; flow.step(in,1);
 check(flow.opening.stage==OpeningStage::Dialogue,"session proximity orders");
 for(int line=0;line<kOpeningLineCount;line++) { in[0].interact=false; for(int t=0;t<25;t++) flow.step(in,1); in[0].interact=true; flow.step(in,1); }
 check(flow.opening.stage==OpeningStage::Entrance && flow.opening.ajitama==4,"session records four on one bowl");
 flow.opening.skipEntrance(); flow.step(in,1); check(flow.opening.fightReady() && flow.arena.targetHealth==600 && flow.arena.finalPhase==3,"session initializes existing full fight");
 flow.step(in,1); flow.step(in,1); check(flow.arena.ticks==2,"repeated confirmation never reinitializes fight");
 Session indoor; indoor.weather.phase=WeatherPhase::Rain; indoor.weather.wetness=1000;
 check(indoor.catWeather()==CatWeather::Calm,"indoor actors must ignore outdoor rain");
 for(auto stage:{OpeningStage::InsideMarket,OpeningStage::Dialogue,OpeningStage::Entrance,OpeningStage::Fight}) { indoor.opening.stage=stage; check(!indoor.outdoors() && indoor.localWeather().particleCount()==0 && indoor.localWeather().wetness==0,"all indoor scenes sheltered"); }
 indoor.opening=MarketOpening::newGame(); check(indoor.outdoors() && indoor.localWeather().raining(),"outside retains weather");
 indoor.opening=MarketOpening::afterOrder(); indoor.world.exploring=true;indoor.world.area=AreaId::Canal; check(indoor.outdoors(),"district streets exposed"); indoor.meal.counterOpen=true; check(!indoor.outdoors(),"restaurant counter sheltered");
 std::uint32_t seed=27; auto fuzz=MarketOpening::newGame();fuzz.arrivalPage=kArrivalPages;
 for(int t=0;t<10000;t++) { for(auto& i:in) { seed=seed*1664525u+1013904223u; i={}; i.connected=true; i.x=float(int(seed%3)-1); i.z=float(int((seed>>8)%3)-1); } fuzz.step(in,15); check(validOpening(fuzz),"bounded random walk"); MarketOpening restored; check(loadOpeningState(saveOpeningState(fuzz),restored),"walking persistence valid"); }
 for(int e=0;e<kDecorativeEggs;e++) for(int t=0;t<=100;t++) { auto egg=scatterEgg(e,float(t)/100); check(std::isfinite(egg.y) && std::abs(egg.x)<=6.21f && egg.z>=-3.01f && egg.z<=4.51f && egg.y>=.17f,"bounded decorative scatter"); }
 std::cout<<"Walk-in: four-slot entry/exit/reentry, counter/table collision, absence, per-bowl threshold, v1/v2 saves, skip single handoff, fortune gate, 10000-tick fuzz PASS\n";
}

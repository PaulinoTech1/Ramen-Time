#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
using namespace ramen;
static int checks;
static void check(bool ok) { ++checks; if(!ok) { std::fprintf(stderr,"counter-input check %d failed\n",checks); std::exit(1); } }
int main() {
 Session s; s.fortune.page=3; s.opening=MarketOpening::afterOrder();
 s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open();
 s.cat.menuOpen=true; s.cat.relationships[0].trust=30;
 const int tickets=s.meal.diners[0].tickets;
 check(s.counterPanel()==2 && s.backToCounter());
 check(s.counterPanel()==1 && s.meal.counterOpen && s.cat.relationships[0].trust==30 && s.meal.diners[0].tickets==tickets);
 std::array<Input,4> in{}; in[0].connected=true;
 for(int t=0;t<25;t++) s.step(in,1);
 in[0].fire=true; s.step(in,1);
 check(s.meal.diners[0].tray[0]==1 && s.meal.diners[0].tickets==tickets-1);
 for(int t=0;t<10;t++) s.step(in,1);
 check(s.meal.diners[0].tray[0]==1); // held confirm never repeats a purchase
 in[0].fire=false; s.step(in,1); in[0].z=1; s.step(in,1); in[0].z=0; s.step(in,1);
 check(s.meal.diners[0].cursor==1);
 in[0].interact=true; s.step(in,1); in[0].interact=false; s.step(in,1);
 check(s.meal.diners[0].tray[1]==1 && s.meal.diners[0].tickets==tickets-5);
 // Select the existing rematch action, preserving the recorded four-egg opening.
 for(int n=1;n<kActionFightAgain;n++) { in[0].z=1; s.step(in,1); in[0].z=0; s.step(in,1); }
 check(s.meal.diners[0].cursor==kActionFightAgain);
 in[0].fire=true; s.step(in,1);
 check(!s.meal.counterOpen && s.opening.fightReady() && s.opening.ajitama==4 && s.progress.kind==RunKind::Rematch && s.arena.targetHealth==600);
 s.arena.targetHealth=0; s.progress.result=RunResult::Victory;
 s.meal.open(); s.customer.orderState=2; s.customer.open=true;
 check(s.counterPanel()==4 && s.backToCounter() && s.customer.orderState==2);
 s.story.active=true; const int chapter=s.story.stage;
 check(s.counterPanel()==3 && s.backToCounter() && s.story.stage==chapter);
 s.cat.menuOpen=true; s.fortune=FortuneEncounter::mainStory();s.fortune.page=1; // An already-started later encounter still gates menus.
 check(!s.backToCounter() && s.cat.menuOpen); // mandatory gate remains enforced
 Session full; full.fortune.page=3; full.opening=MarketOpening::afterOrder();
 full.progress.result=RunResult::Victory; full.arena.targetHealth=0; full.meal.open();
 auto& diner=full.meal.diners[0]; diner.fullness=0; diner.tickets=9; diner.tray[0]=5; diner.tray[1]=1;
 check(full.counterMenuHint(0).find("tray is full")!=std::string::npos);
 check(full.focusCounterAction(0,3) && diner.cursor==kFoodCount && diner.trayCount()==6 && diner.tickets==9);
 in={}; in[0].connected=true; for(int t=0;t<25;t++) full.step(in,1);
 in[0].fire=true; full.step(in,1); in[0].fire=false; full.step(in,1);
 check(diner.fullness==8 && diner.trayCount()==5 && diner.tickets==9);
 check(full.focusCounterAction(0,4) && full.meal.counterOpen && diner.cursor==kActionFightAgain);
 check(!full.focusCounterAction(4,3) && !full.focusCounterAction(0,99));
 full.cat.menuOpen=true;
 check(!full.focusCounterAction(0,4)); // shortcuts cannot jump through another panel
 // No dialog traps the player: dodge leaves the counter, and the HUD Back
 // path closes every counter modal (cooking, builder, festival, challenge).
 Session dodge; dodge.fortune.page=3; dodge.opening=MarketOpening::afterOrder();
 dodge.progress.result=RunResult::Victory; dodge.arena.targetHealth=0; dodge.meal.open();
 in={}; in[0].connected=true; for(int t=0;t<65;t++) dodge.step(in,1); // past the 60-tick dodge minimum
 check(dodge.meal.counterOpen);
 in[0].dodge=true; dodge.step(in,1); in[0].dodge=false;
 check(!dodge.meal.counterOpen); // dodge closes the counter like Leave
 Session back; back.fortune.page=3; back.opening=MarketOpening::afterOrder();
 back.progress.result=RunResult::Victory; back.arena.targetHealth=0; back.meal.open();
 back.cooking.open=true; check(back.backToCounter() && !back.cooking.open && back.meal.counterOpen);
 back.builder.open=true; check(back.backToCounter() && !back.builder.open && back.meal.counterOpen);
 back.festival.begin(FestivalStage::Hub); check(back.festival.open() && back.backToCounter() && !back.festival.open() && back.meal.counterOpen);
 back.challenge.open=true; check(back.backToCounter() && !back.challenge.open && back.meal.counterOpen);
 std::printf("%d counter-input checks passed\n",checks);
}

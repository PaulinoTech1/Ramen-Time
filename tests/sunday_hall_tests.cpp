// The Sunday Hall (lived-in Worcester, 2026-12-14): Mo's junk hall on
// Southbridge Street, open on world days 7, 14, 21... from 9 to 4.
// Pinned here: the table and the request rotation, the schedule and the
// closed board, placement against the LIVE routing and guide prompt
// (bosses alive and defeated), the whole hunt through real presses
// (ask, wrong box, right box, hand-over, three finds, pay in kind to
// present players only, once a Sunday), and a new Sunday resetting it.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.setCompleteGameMode(true);
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void press(Session& s,unsigned player,unsigned presence) { auto go=idle(); go[player].interact=true; s.step(go,presence); }
static void releaseTick(Session& s,unsigned presence) { s.step(idle(),presence); }
static void settle(Session& s,unsigned presence) { s.step(idle(),presence); s.step(idle(),presence); }
static void at(Session& s,unsigned p,float x,float z,unsigned presence) { s.world.walkers[p]={x,z}; settle(s,presence); }
static void boxAt(Session& s,unsigned p,int box,unsigned presence) { const auto& b=kSundayHallBoxes[static_cast<std::size_t>(box)]; at(s,p,b.x,b.z,presence); }
static void mo(Session& s,unsigned p,unsigned presence) { at(s,p,kSundayHallMoX,kSundayHallMoZ,presence); }
static void tap(Session& s,unsigned p,unsigned presence) { press(s,p,presence); releaseTick(s,presence); }
static void sunday(Session& s,int day,int hour) { s.clock.day=day; s.clock.minuteOfDay=hour*60+5; }
int main() {
 // --- The table. ---
 require(validSundayHall(),"the hall table is valid (unique ids, three different boxes a Sunday)");
 const char* banned[]={"Kunitz","Bishop","Sprague","Wyman","Higgins","Helmutt","Polar","Table Talk","Talbert","Boulevard","George's","Clark","Harvey Ball","Poli","Cousy"};
 for(const auto& it:kSundayHallItems) {
  for(const char* b:banned) {
   require(std::string(it.dug).find(b)==std::string::npos && std::string(it.ask).find(b)==std::string::npos && std::string(it.story).find(b)==std::string::npos,
           std::string("no real business or person is named outright: ")+it.id+" ("+b+")");
  }
  for(const char* q:{"tornado","fire","killed","died","memorial"}) require(std::string(it.story).find(q)==std::string::npos,std::string("the hall keeps the hard history for the quiet places: ")+it.id);
 }
 std::set<int> seen;
 for(int k=1;k<=10;k++) for(int f=0;f<kSundayHallFinds;f++) seen.insert(sundayHallRequest(7*k,f));
 require(static_cast<int>(seen.size())==kSundayHallItemCount,"every item comes round within ten Sundays");
 // --- The schedule. ---
 require(!sundayHallIsSunday(0) && !sundayHallIsSunday(1) && !sundayHallIsSunday(6) && sundayHallIsSunday(7) && !sundayHallIsSunday(8) && sundayHallIsSunday(14),"Sundays are days 7, 14, 21...");
 require(!sundayHallOpen(7,8) && sundayHallOpen(7,9) && sundayHallOpen(7,15) && !sundayHallOpen(7,16) && !sundayHallOpen(8,12),"open 9 AM to 4 PM on a Sunday only");
 require(sundayHallNextSunday(1,8)==7 && sundayHallNextSunday(7,10)==7 && sundayHallNextSunday(7,16)==14 && sundayHallNextSunday(13,23)==14,"the board names the right next Sunday");
 // --- Placement against the live routing, bosses alive and defeated. ---
 for(int defeated=0;defeated<2;defeated++) {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::SouthbridgeStreet,1);
  if(defeated) for(auto& b:s.bossProgress.bosses) b.defeated=true;
  sunday(s,7,11);
  for(int b=0;b<=kSundayHallBoxCount;b++) {
   const float x=b<kSundayHallBoxCount?kSundayHallBoxes[static_cast<std::size_t>(b)].x:kSundayHallMoX;
   const float z=b<kSundayHallBoxCount?kSundayHallBoxes[static_cast<std::size_t>(b)].z:kSundayHallMoZ;
   at(s,0,x,z,1);
   require(std::fabs(s.world.walkers[0].x-x)<0.05f && std::fabs(s.world.walkers[0].z-z)<0.05f,"a hall spot is open floor (the walker is not pushed off): "+std::to_string(b));
   require(!s.world.nearGate(0),"a hall spot is clear of the gates: "+std::to_string(b));
   const auto guide=s.explorationGuideText(1);
   require(guide.find(sundayHallPrompt(b,true))!=std::string::npos,"the guide prompts the hall spot (nothing outranks it): "+std::to_string(b)+" got: "+guide);
   press(s,0,1); releaseTick(s,1);
   require(s.ambientText.rfind(b<kSundayHallBoxCount?"You dig through":"MO:",0)==0,"a press at the hall spot reaches the hall (nothing claims it first): "+std::to_string(b)+" got: "+s.ambientText);
   s.sundayHall=SundayHallState{};
   for(const auto& c:kPropColliders) if(c.area==AreaId::SouthbridgeStreet) { const float dx=x-c.x,dz=z-c.z; require(dx*dx+dz*dz>(c.r+0.6f)*(c.r+0.6f),"a hall spot stands clear of prop colliders: "+std::to_string(b)); }
   for(int o=0;o<b;o++) {
    const float ox=o<kSundayHallBoxCount?kSundayHallBoxes[static_cast<std::size_t>(o)].x:kSundayHallMoX;
    const float oz=o<kSundayHallBoxCount?kSundayHallBoxes[static_cast<std::size_t>(o)].z:kSundayHallMoZ;
    require((x-ox)*(x-ox)+(z-oz)*(z-oz)>=1.6f*1.6f,"hall spots stand at least 1.6 apart: "+std::to_string(o)+" and "+std::to_string(b));
   }
  }
 }
 // --- Closed: Mo's board, no boxes. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::SouthbridgeStreet,1);
  sunday(s,3,11);
  boxAt(s,0,0,1);
  require(s.explorationGuideText(1).find("dig through")==std::string::npos,"no boxes stand on a weekday");
  mo(s,0,1);
  require(s.explorationGuideText(1).find(sundayHallPrompt(kSundayHallMoSpot,false))!=std::string::npos,"the board is always there to read");
  tap(s,0,1);
  require(s.ambientText==sundayHallClosedText(3,11) && s.ambientText.find("Day 7")!=std::string::npos,"the board names the next Sunday");
  sunday(s,7,17); mo(s,0,1); tap(s,0,1);
  require(s.ambientText.find("Day 14")!=std::string::npos,"after closing on a Sunday, the board points a week on");
 }
 // --- The hunt, through real presses. Two players, only P1 present at pay... both present. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::SouthbridgeStreet,3);
  s.loadouts[0].ownedIngredients=0; s.loadouts[1].ownedIngredients=0;
  for(int v=0;v<kPantryVendorCount;v++) s.loadouts[1].ownedIngredients|=1u<<static_cast<unsigned>(pantryIngredientIndex(v)); // P2 owns them all
  s.loadouts[2].ownedIngredients=0; // absent player
  const int day=14;
  sunday(s,day,10);
  s.world.walkers[1]={6.f,6.f};
  // Digging before Mo asks turns things up but takes nothing.
  boxAt(s,0,0,3); tap(s,0,3);
  require(s.ambientText.find("You dig through the diner box")==0 && s.ambientText.find("doesn't have a buyer")!=std::string::npos,"a box can be dug before Mo asks");
  require(s.sundayHall.holding<0,"nothing is taken before a request");
  for(int f=0;f<kSundayHallFinds;f++) {
   const int want=sundayHallRequest(day,f);
   const int box=want/kSundayHallItemsPerBox;
   if(f==0) {
    mo(s,0,3); tap(s,0,3);
    require(s.ambientText==sundayHallAskText(want,0),"Mo asks for the first buyer's piece by its history");
    require(s.ambientText.find(kSundayHallItems[static_cast<std::size_t>(want)].id)==std::string::npos,"the ask never names the piece");
    tap(s,0,3);
    require(s.ambientText==sundayHallAskText(want,0),"asking again repeats the request");
   }
   // A wrong box first.
   const int wrong=(box+1)%kSundayHallBoxCount;
   boxAt(s,0,wrong,3); tap(s,0,3);
   require(s.ambientText.find("Not what the buyer wants")!=std::string::npos && s.sundayHall.holding<0,"a wrong box gives nothing: find "+std::to_string(f));
   // The right box: dig until it turns up (at most three presses).
   boxAt(s,0,box,3);
   int presses=0;
   while(s.sundayHall.holding<0 && presses<kSundayHallItemsPerBox) { tap(s,0,3); presses++; }
   require(s.sundayHall.holding==want,"digging the right box turns up the piece: find "+std::to_string(f));
   require(s.ambientText.find("Take it to Mo")!=std::string::npos,"the find says where to take it");
   mo(s,0,3); tap(s,0,3);
   require(s.ambientText.find(sundayHallDeliveredText(want))==0,"Mo takes it and tells its story: find "+std::to_string(f));
   require(s.sundayHall.finds==f+1,"the find counts");
   if(f+1<kSundayHallFinds) require(s.ambientText.find(sundayHallAskText(sundayHallRequest(day,f+1),f+1))!=std::string::npos,"Mo goes straight to the next buyer");
  }
  const int first=pantryIngredientIndex(0);
  require((s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(first)))!=0,"P1 is paid the first pantry ingredient they lack");
  require(s.ambientText.find(kIngredients[static_cast<std::size_t>(first)].name)!=std::string::npos,"the pay names the ingredient");
  require(s.loadouts[2].ownedIngredients==0,"an absent player is not paid");
  require(s.arena.build[0].maxHealth>=100,"builds are refreshed after pay");
  const unsigned after=s.loadouts[0].ownedIngredients;
  // Confirm where you pressed reads the rest of the banner first.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) tap(s,0,3);
  tap(s,0,3);
  require(s.ambientText.find("Come back next Sunday")!=std::string::npos && s.loadouts[0].ownedIngredients==after,"three finds and the pay are once a Sunday");
  // Nobody lacks anything: the fold chart line.
  {
   HEAP_SESSION(t);
   exploreIn(t,AreaId::SouthbridgeStreet,1);
   for(int v=0;v<kPantryVendorCount;v++) t.loadouts[0].ownedIngredients|=1u<<static_cast<unsigned>(pantryIngredientIndex(v));
   sunday(t,7,12);
   for(int f=0;f<kSundayHallFinds;f++) {
    const int want=sundayHallRequest(7,f);
    mo(t,0,1); tap(t,0,1);
    boxAt(t,0,want/kSundayHallItemsPerBox,1);
    for(int k=0;k<kSundayHallItemsPerBox && t.sundayHall.holding<0;k++) tap(t,0,1);
    mo(t,0,1); tap(t,0,1);
   }
   require(t.sundayHall.finds==kSundayHallFinds && t.ambientText.find("fold chart")!=std::string::npos,"a player who owns every pantry ingredient gets the fold chart line");
  }
  // A new Sunday starts a new hunt.
  sunday(s,21,10); mo(s,0,3); tap(s,0,3);
  require(s.sundayHall.day==21 && s.sundayHall.finds==0 && s.ambientText==sundayHallAskText(sundayHallRequest(21,0),0),"a new Sunday starts a new hunt");
  // XP is untouched by the hall.
 }
 // --- Payout order is the pantry order. ---
 {
  PlayerLoadout l{};
  require(sundayHallPayIngredient(l)==pantryIngredientIndex(0),"an empty loadout gets the first pantry ingredient");
  l.ownedIngredients|=1u<<static_cast<unsigned>(pantryIngredientIndex(0));
  require(sundayHallPayIngredient(l)==pantryIngredientIndex(1),"then the next");
 }
 std::cout<<"sunday_hall: "<<checks<<" checks passed\n";
 return 0;
}

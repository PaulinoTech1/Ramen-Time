// The Super Bowl Ramen Festival (Part XX) and the cross-system reward
// (Part XXII): a standing Market event with several working activities
// (amateur competition, ingredient tasting, the chicken and the director),
// reusing the cooking, competition, and tasting systems. Defeating the
// Chashu Emperor unlocks a specialized chashu preparation.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static std::array<ramen::Input,12> inputWith(bool interact,float z=0.f) { std::array<ramen::Input,12> in{}; in[0].connected=true; in[0].interact=interact; in[0].z=z; return in; }
static std::array<ramen::Input,12> idle(unsigned presence=15) { std::array<ramen::Input,12> in{}; for(unsigned i=0;i<4;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static std::array<ramen::Input,12> withConfirm(unsigned player=0,unsigned presence=15) { auto in=idle(presence); in[player].interact=true; return in; }
static ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
static ramen::BowlEvaluation bowl(int texture,int balance,int temperature,int composition,int technique) {
 ramen::BowlEvaluation e; e.texture=texture; e.balance=balance; e.temperature=temperature; e.composition=composition; e.technique=technique; e.overall=(texture+balance+temperature+composition+technique)/5; return e;
}
int main() {
 using namespace ramen;
 require(validCompetition(),"the competition judging still validates for the festival");
 // --- Cross-system reward: defeating the Chashu Emperor unlocks emperor_chashu ---
 {
  Session s=ready();
  require((s.loadouts[0].ownedIngredients&(1u<<28))==0,"emperor_chashu is not owned before the fight");
  s.recordRegionalVictory(BossId::ChashuEmperor,15);
  require((s.loadouts[0].ownedIngredients&(1u<<28))!=0 && (s.loadouts[1].ownedIngredients&(1u<<28))!=0 && (s.loadouts[2].ownedIngredients&(1u<<28))!=0 && (s.loadouts[3].ownedIngredients&(1u<<28))!=0,"defeating the Chashu Emperor grants emperor_chashu to every present player's loadout");
  require(ingredientIndex("emperor_chashu")==28,"emperor_chashu is ingredient 28");
  require(kIngredients[28].category==IngredientCategory::Topping,"emperor_chashu is a topping");
  const auto before=s.loadouts[0].ownedIngredients;
  s.recordRegionalVictory(BossId::ChashuEmperor,15);
  require(s.loadouts[0].ownedIngredients==before,"a rematch does not double-grant emperor_chashu");
  // Another boss does not grant it.
  Session t=ready();
  t.recordRegionalVictory(BossId::TonkotsuTitan,15);
  require((t.loadouts[0].ownedIngredients&(1u<<28))==0,"defeating the Tonkotsu Titan does not grant emperor_chashu");
  require(kIngredients.size()==29,"the catalog has 29 ingredients with emperor_chashu");
 }
 // --- Festival modal unit: Hub navigation ---
 {
  FestivalModal f;
  require(!f.open(),"festival modal starts closed");
  f.begin(FestivalStage::Hub);
  require(f.open() && f.stage==FestivalStage::Hub && f.selection==0,"begin opens at Hub, selection 0");
  require(has(f.text(),"Super Bowl Ramen Festival") && has(f.text(),"Amateur competition") && has(f.text(),"Ingredient tasting") && has(f.text(),"The chicken and the director") && has(f.text(),"Leave the festival"),"Hub lists the three activities and Leave");
  // Leave.
  f.step(inputWith(false),1); // release the nav hold set by begin
  for(int i=0;i<3;i++) { auto nav=inputWith(false,1.f); f.step(nav,1); f.step(inputWith(false),1); }
  require(f.selection==3,"Hub nav reaches Leave");
  auto r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::Closed && !f.open(),"Leave closes the festival");
 }
 // --- Festival modal unit: the chicken and the director ---
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  // Nav to the chicken (selection 2).
  f.step(inputWith(false),1); // release the nav hold set by begin
  for(int i=0;i<2;i++) { auto nav=inputWith(false,1.f); f.step(nav,1); f.step(inputWith(false),1); }
  require(f.selection==2,"Hub nav reaches the chicken");
  auto r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::Open && f.stage==FestivalStage::Chicken,"the chicken opens");
  require(has(f.text(),"three-ajitama") && has(f.text(),"tournament director") && has(f.text(),"Side with the chicken") && has(f.text(),"Ask for the director"),"Chicken stage shows the comedy setup and the three choices");
  // Ask for the director (selection 2).
  f.step(inputWith(false),1); // release the nav hold set by begin
  for(int i=0;i<2;i++) { auto nav=inputWith(false,1.f); f.step(nav,1); f.step(inputWith(false),1); }
  r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::Open && f.chickenChoice==2,"asking for the director records the choice");
  require(has(f.text(),"another chicken") && has(f.text(),"disagree about the rules"),"the director is another chicken and the two disagree");
  r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::Open && f.stage==FestivalStage::Hub && f.selection==2,"confirming returns to the Hub");
  // Side with the organizers (selection 1).
  r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::Open && f.stage==FestivalStage::Chicken,"the chicken reopens");
  f.step(inputWith(false),1); // release the nav hold set by begin
  { auto nav=inputWith(false,1.f); f.step(nav,1); f.step(inputWith(false),1); }
  r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::Open && f.chickenChoice==1,"siding with the organizers records the choice");
  require(has(f.text(),"I will register") && has(f.text(),"stamps it"),"the chicken registers and the director stamps it");
 }
 // --- Festival modal unit: amateur competition, strong bowl wins an ingredient ---
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  auto r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::Open && f.stage==FestivalStage::Competition,"the amateur competition opens");
  require(has(f.text(),"amateur competition") && has(f.text(),"The elderly chef") && has(f.text(),"Cook your entry"),"Competition stage shows the judges and the cook choice");
  r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::CookRequested && f.openCooking && !f.open(),"cooking an entry requests the cooking modal");
  // The Session would open the cooking modal; simulate the judging.
  f.pending=judgeCompetitionBowl(bowl(80,80,80,80,80)); f.hasPending=true;
  f.lastReward="shio_tare"; f.lastRewardName="Shio Tare";
  f.begin(FestivalStage::CompetitionResult);
  require(has(f.text(),"The elderly chef") && has(f.text(),"highest praise") && has(f.text(),"Shio Tare"),"CompetitionResult shows the judges' scores, the praise, and the reward");
  r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::Open && f.stage==FestivalStage::Hub && !f.hasPending,"back to the festival clears the pending judging");
 }
 // --- Festival modal unit: weak bowl, re-cook ---
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  auto r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1);
  r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::CookRequested,"cooking requested");
  f.pending=judgeCompetitionBowl(bowl(50,50,50,50,50)); f.hasPending=true;
  f.begin(FestivalStage::CompetitionResult);
  require(has(f.text(),"Not the highest praise") && has(f.text(),"Cook another entry"),"a weak bowl shows the re-cook choice");
  f.step(inputWith(false),1); // release the nav hold set by begin
  { auto nav=inputWith(false,1.f); f.step(nav,1); f.step(inputWith(false),1); }
  require(f.selection==1,"CompetitionResult nav reaches Cook another entry");
  r=f.step(inputWith(false),1);
  r=f.step(inputWith(true),1); require(r==FestivalOutcome::CookRequested && f.openCooking && !f.hasPending,"re-cooking requests the cooking modal and clears the pending judging");
 }
 // --- Session integration: festival tasting grants the next unowned ingredient ---
 {
  Session s=ready();
  require(s.openCounter(),"S: openCounter returns to the Market");
  // openCounter() runs the counter tasting, which grants shio_tare. The
  // festival tasting's next unowned is chicken_fat_oil.
  require((s.loadouts[0].ownedIngredients&(1u<<1))!=0,"S: the counter tasting already granted shio_tare");
  require((s.loadouts[0].ownedIngredients&(1u<<5))==0,"S: chicken_fat_oil is not owned yet");
  s.meal.diners[0].cursor=kActionFestival;
  for(int t=0;t<25;t++) s.step(idle(15),15); // the counter's anti-mash gate (20 ticks)
  s.step(withConfirm(0,15),15);
  require(s.festival.open() && s.festival.stage==FestivalStage::Hub,"S: the Festival action opens the festival hub");
  require(has(s.festival.text(),"Super Bowl Ramen Festival"),"S: the hub renders");
  // Tasting (selection 1).
  s.step(idle(15),15); // release the nav hold set by begin
  { auto nav=inputWith(false,1.f); s.step(nav,15); s.step(idle(15),15); }
  require(s.festival.selection==1,"S: Hub nav reaches tasting");
  s.step(idle(15),15); s.step(withConfirm(0,15),15);
  require(s.festival.stage==FestivalStage::Tasting,"S: tasting opens");
  require((s.loadouts[0].ownedIngredients&(1u<<5))!=0 && s.festival.lastTasted=="chicken_fat_oil","S: the tasting grants chicken_fat_oil, the next unowned");
  require(has(s.festival.text(),"Chicken Fat Oil"),"S: the tasting result names the ingredient");
  // Back to the Hub, then leave.
  s.step(idle(15),15); s.step(withConfirm(0,15),15);
  require(s.festival.stage==FestivalStage::Hub,"S: back to the Hub");
  s.step(idle(15),15); // release the nav hold set by begin
  for(int i=0;i<2;i++) { auto nav=inputWith(false,1.f); s.step(nav,15); s.step(idle(15),15); }
  require(s.festival.selection==3,"S: Hub nav reaches Leave");
  s.step(idle(15),15); s.step(withConfirm(0,15),15);
  require(!s.festival.open(),"S: Leave closes the festival");
  require(s.meal.counterOpen,"S: the counter is still open underneath");
 }
 // --- Session integration: festival amateur competition, strong bowl wins ---
 {
  Session s=ready();
  require(s.openCounter(),"T: openCounter returns to the Market");
  s.meal.diners[0].cursor=kActionFestival;
  for(int t=0;t<25;t++) s.step(idle(15),15); // the counter's anti-mash gate (20 ticks)
  s.step(withConfirm(0,15),15);
  require(s.festival.open(),"T: the festival opens");
  s.step(idle(15),15); s.step(withConfirm(0,15),15); // Hub: Amateur competition (selection 0)
  require(s.festival.stage==FestivalStage::Competition,"T: the amateur competition opens");
  s.step(idle(15),15); s.step(withConfirm(0,15),15); // Competition: Cook your entry
  require(s.cooking.open && s.cooking.festivalEntry,"T: the cooking modal opens flagged as the festival entry");
  auto pressConfirm=[&]() { s.step(idle(15),15); s.step(withConfirm(0,15),15); s.step(idle(15),15); };
  pressConfirm(); // Broth: Chintan (house lesson)
  require(s.cooking.stage==CookingStage::Noodles,"T: broth picked");
  pressConfirm(); // Noodles: Standard texture
  require(s.cooking.stage==CookingStage::Heat,"T: noodles picked");
  int guard=0;
  while(s.cooking.open && s.cooking.stage==CookingStage::Heat && guard++<2000) {
   auto in=idle(15);
   if(s.cooking.temperature<88) in[0].interact=true;
   s.step(in,15);
  }
  require(s.cooking.stage==CookingStage::Tare && s.cooking.doneness>=100,"T: heat completes into the tare stage");
  pressConfirm(); // Tare: Shoyu
  require(s.cooking.stage==CookingStage::Assembly,"T: tare picked");
  pressConfirm(); // Assembly: finish the bowl
  require(s.festival.hasPending,"T: the bowl's judging is recorded as the pending judging");
  require(s.festival.pending.overall>=75 && s.festival.pending.remember,"T: a careful bowl earns the highest praise");
  require(!s.festival.lastReward.empty(),"T: the win grants an ingredient");
  pressConfirm(); // Done: close the cooking modal
  require(!s.cooking.open,"T: the cooking modal closes");
  require(s.festival.open() && s.festival.stage==FestivalStage::CompetitionResult,"T: the festival reopens at the competition result");
  require(has(s.festival.text(),"highest praise"),"T: the result shows the highest praise");
  s.step(idle(15),15); s.step(withConfirm(0,15),15); // Back to the festival
  require(s.festival.stage==FestivalStage::Hub && !s.festival.hasPending,"T: back to the Hub, pending cleared");
 }
 // --- A16: Dodge closes the festival from every stage (edge-triggered) ---
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  auto held=idle(15); held[0].dodge=true;
  require(f.step(held,15)==FestivalOutcome::Open && f.open(),"a dodge held across the open does not close the festival");
  require(f.step(idle(15),15)==FestivalOutcome::Open,"releasing dodge keeps the festival open");
  require(f.step(held,15)==FestivalOutcome::Closed && !f.open(),"a fresh dodge edge closes the festival from the Hub");
  FestivalModal h; h.begin(FestivalStage::Hub);
  require(has(h.text(),"Circle: leave"),"the Hub footer names the dodge close");
  for(const auto stage:{FestivalStage::Tasting,FestivalStage::Chicken,FestivalStage::Competition,FestivalStage::CompetitionResult}) {
   FestivalModal g; g.begin(stage);
   require(has(g.text(),"Circle: leave"),"every festival stage names the dodge close");
   auto d=idle(15); d[0].dodge=true;
   require(g.step(idle(15),15)==FestivalOutcome::Open,"release tick before the dodge");
   require(g.step(d,15)==FestivalOutcome::Closed && !g.open(),"dodge closes the festival stage");
  }
  FestivalModal m; m.begin(FestivalStage::Hub);
  auto ghost=idle(15); ghost[0].connected=false; ghost[0].dodge=true;
  require(m.step(ghost,15)==FestivalOutcome::Open && m.open(),"a disconnected player's dodge does not close the festival");
  auto absent=idle(1); absent[1].connected=true; absent[1].dodge=true;
  require(m.step(absent,1)==FestivalOutcome::Open && m.open(),"an absent player's dodge does not close the festival");
  FestivalModal l; l.begin(FestivalStage::Hub); l.selection=3;
  require(l.step(idle(15),15)==FestivalOutcome::Open,"release tick before the Leave confirm");
  require(l.step(withConfirm(0,15),15)==FestivalOutcome::Closed && !l.open(),"the Hub Leave action still closes the festival");
  Session s=ready();
  s.festival.begin(FestivalStage::Hub); s.meal.counterOpen=true;
  s.step(idle(15),15);
  auto dodge=idle(15); dodge[0].dodge=true; s.step(dodge,15);
  require(!s.festival.open() && s.meal.counterOpen,"dodge through the real step closes the festival and leaves the counter open underneath");
 }
 std::cout<<"festival checks="<<checks<<" PASS\n"; return 0;
}

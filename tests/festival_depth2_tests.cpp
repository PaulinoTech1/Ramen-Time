// Festival depth pass 2: the festival as a place in the living city.
// Audit denominator: 4 activities (hub, competition, tasting, chicken)
// across hour (day/night), weather (dry/rain), seals (0/7+), Shell
// Shock (before/after), and completion (before/after Susano), plus
// reward honesty (threshold stated before cooking, pool state stated,
// every distinct grant named) and durability (a tasted ingredient
// bumps the autosave revision like every other durable grant).
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static std::array<ramen::Input,12> idle(unsigned presence=15) { std::array<ramen::Input,12> in{}; for(unsigned i=0;i<4;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static std::array<ramen::Input,12> withConfirm(unsigned player=0,unsigned presence=15) { auto in=idle(presence); in[player].interact=true; return in; }
static ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
static void openFestival(ramen::Session& s) {
 require(s.openCounter(),"openCounter returns to the Market");
 s.meal.diners[0].cursor=ramen::kActionFestival;
 for(int t=0;t<25;t++) s.step(idle(15),15);
 s.step(withConfirm(0,15),15);
 require(s.festival.open() && s.festival.stage==ramen::FestivalStage::Hub,"the Festival action opens the hub");
}
int main() {
 using namespace ramen;
 // --- Hub reads the city: hour, weather, seals, completion ---
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  require(has(f.text(),"The Market is a festival today"),"dry daytime hub keeps the standing line");
  f.contextHour=3;
  require(has(f.text(),"lanterns") && !has(f.text(),"festival today"),"3 AM hub is a night festival, not 'today' in daylight terms");
  f.contextHour=12; f.contextRaining=true;
  require(has(f.text(),"awnings"),"rain hub puts the stalls under awnings");
  f.contextRaining=false; f.contextSeals=7;
  require(has(f.text(),"seals"),"seven seals are noticed at the stalls");
  f.contextComplete=true;
  require(has(f.text(),"settled city"),"post-Susano hub names the settled city");
 }
 // --- Pool state stated on the hub before commitment ---
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  f.tastingPoolLeft=5;
  require(has(f.text(),"5 of 8 still to taste"),"hub states how much of the tasting pool remains");
  f.tastingPoolLeft=0;
  require(has(f.text(),"all 8 tasted"),"hub states an exhausted tasting pool instead of a dead event");
 }
 // --- Competition: threshold and prize stated before cooking ---
 {
  FestivalModal f; f.begin(FestivalStage::Competition); f.tastingPoolLeft=3;
  require(has(f.text(),"75 or better") && has(f.text(),"next tasting ingredient"),"competition states the winning score and the prize before cooking");
  f.tastingPoolLeft=0;
  require(has(f.text(),"no ingredient remains"),"competition states when the prize pool is already won dry");
  FestivalModal w; w.begin(FestivalStage::CompetitionResult);
  w.pending.scores[0]=50; w.pending.scores[1]=50; w.pending.scores[2]=50; w.pending.overall=50; w.pending.remember=false;
  require(has(w.text(),"75 earns it"),"a weak result states the score that would have earned praise");
 }
 // --- Chicken knows the Shell Shock once the world does ---
 {
  FestivalModal f; f.begin(FestivalStage::Chicken);
  require(!has(f.text(),"Shell Shock"),"before any defeat the chicken names no Shell Shock");
  f.contextShellShock=true;
  require(has(f.text(),"Shell Shock"),"after a defeat the chicken's enforcement knows the Shell Shock");
 }
 // --- Session: context is wired from clock, weather, progress ---
 {
  Session s=ready();
  s.clock.minuteOfDay=3*60;
  openFestival(s);
  require(has(s.festival.text(),"lanterns"),"session wires the clock hour into the hub");
  s.step(idle(15),15);
  auto dodge=idle(15); dodge[0].dodge=true; s.step(dodge,15);
  require(!s.festival.open(),"dodge leaves the festival");
 }
 // --- Session: tasting grant is durable (autosave revision) and named ---
 {
  Session s=ready();
  openFestival(s);
  const int revisionBefore=s.progress.revision;
  s.step(idle(15),15);
  { auto nav=idle(15); nav[0].z=1.f; s.step(nav,15); s.step(idle(15),15); }
  require(s.festival.selection==1,"hub nav reaches tasting");
  s.step(idle(15),15); s.step(withConfirm(0,15),15);
  require(s.festival.stage==FestivalStage::Tasting && !s.festival.lastTasted.empty(),"tasting grants an ingredient");
  require(s.progress.revision!=revisionBefore,"a tasted ingredient bumps the autosave revision");
 }
 // --- Session: diverged loadouts, every distinct grant named ---
 {
  Session s=ready();
  // Player 2 already owns the next pool ingredient, so the party grant
  // gives different ingredients to different loadouts.
  require(s.openCounter(),"openCounter for the diverged party");
  const int chickenFat=ingredientIndex("chicken_fat_oil");
  const int scallion=ingredientIndex("scallion_oil");
  s.loadouts[1].ownedIngredients|=1u<<static_cast<unsigned>(chickenFat);
  s.meal.diners[0].cursor=kActionFestival;
  for(int t=0;t<25;t++) s.step(idle(15),15);
  s.step(withConfirm(0,15),15);
  require(s.festival.open(),"festival opens for the diverged party");
  s.step(idle(15),15);
  { auto nav=idle(15); nav[0].z=1.f; s.step(nav,15); s.step(idle(15),15); }
  s.step(idle(15),15); s.step(withConfirm(0,15),15);
  require(s.festival.stage==FestivalStage::Tasting,"tasting opens for the diverged party");
  require((s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(chickenFat)))!=0,"player 1 tastes chicken fat oil");
  require((s.loadouts[1].ownedIngredients&(1u<<static_cast<unsigned>(scallion)))!=0,"player 2 tastes scallion oil");
  require(has(s.festival.text(),"Chicken Fat Oil") && has(s.festival.text(),"Scallion Oil"),"the tasting result names every distinct ingredient granted");
 }
 std::cout<<"festival_depth2 checks="<<checks<<" PASS\n"; return 0;
}

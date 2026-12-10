// Festival depth pass 3: reward named before commitment, party honesty,
// stage texture. The hub and competition named only "the next tasting
// ingredient", never which one, so the prize was unstated before cooking.
// Tasting/competition/chicken stages ignored hour, rain, seals, and
// completion that the hub already read. Party size was never named even
// though grants land on every loadout.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& t,const char* n) { return t.find(n)!=std::string::npos; }
int main() {
 using namespace ramen;
 // Reward named before commitment.
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  f.tastingPoolLeft=5; f.nextTastingNames="Chicken Fat Oil";
  require(has(f.text(),"next: Chicken Fat Oil"),"hub names the next tasting ingredient before choosing");
  f.stage=FestivalStage::Competition;
  require(has(f.text(),"win the Chicken Fat Oil"),"competition names the prize ingredient before cooking");
  f.tastingPoolLeft=0; f.nextTastingNames.clear();
  require(has(f.text(),"no ingredient remains"),"exhausted pool still stated, no phantom prize name");
  f.stage=FestivalStage::Hub;
  require(has(f.text(),"all 8 tasted") && !has(f.text(),"next:"),"exhausted hub names no next ingredient");
 }
 // Diverged loadouts: every distinct next ingredient named.
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  f.tastingPoolLeft=6; f.nextTastingNames="Chicken Fat Oil and Scallion Oil";
  require(has(f.text(),"Chicken Fat Oil and Scallion Oil"),"hub names every distinct next ingredient for diverged loadouts");
 }
 // Party honesty.
 {
  FestivalModal f; f.begin(FestivalStage::Hub); f.contextParty=4;
  require(has(f.text(),"party of 4"),"hub names the present party size");
  f.contextParty=1;
  require(!has(f.text(),"party of"),"solo hub keeps the standing line, no party claim");
  f.stage=FestivalStage::Tasting; f.contextParty=4; f.lastTasted="menma"; f.lastTastedName="Menma";
  require(has(f.text(),"every loadout"),"tasting result states the grant lands on every loadout");
 }
 // Stage texture: hour, rain, seals, completion reach every stage.
 {
  FestivalModal f; f.begin(FestivalStage::Tasting);
  f.contextRaining=true; f.lastTasted="menma"; f.lastTastedName="Menma";
  require(has(f.text(),"awning"),"rain reaches the tasting stall");
  f.contextRaining=false; f.contextHour=3;
  require(has(f.text(),"lantern"),"night reaches the tasting stall");
  f.stage=FestivalStage::Competition;
  require(has(f.text(),"lantern"),"night reaches the competition judges");
  f.contextHour=12; f.contextRaining=true;
  require(has(f.text(),"awning"),"rain reaches the competition");
  f.stage=FestivalStage::Chicken; f.contextRaining=false; f.contextSeals=7;
  require(has(f.text(),"seals"),"seven seals reach the chicken dispute");
  f.contextComplete=true;
  require(has(f.text(),"settled"),"completion reaches the chicken dispute");
 }
 // Session preview: names the next grant without granting it.
 {
  Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15);
  for(auto& p:s.arena.players) p.health=0;
  s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15);
  require(s.openCounter(),"openCounter returns to the Market");
  const auto before=s.loadouts[0].ownedIngredients;
  const std::string next=s.festivalNextTastingNames();
  require(!next.empty(),"session previews a next tasting ingredient");
  require(s.loadouts[0].ownedIngredients==before,"preview grants nothing");
  s.refreshFestivalContext(15);
  require(s.festival.nextTastingNames==next,"refresh wires the preview into the modal");
  require(s.festival.contextParty==4,"refresh wires present party size");
  require(has(s.festival.text(),"next: "),"hub text carries the named next ingredient end to end");
 }
 std::cout<<"festival_depth3 checks="<<checks<<" PASS\n"; return 0;
}

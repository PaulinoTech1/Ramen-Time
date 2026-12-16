// Economy depth pass 2: pre-commitment legibility at every counter and
// cap-honest ticket awards, plus the full-run ledger pins.
// Pass 1 (PR #70) announced transactions after the fact. This pass states
// affordability and state BEFORE the press, at the Kuru Kuru counter, the
// Miss Ramen board, the soy case, and the district shops, and stops
// milestone messages claiming tickets the 99 cap silently ate.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& s,const char* sub) { return s.find(sub)!=std::string::npos; }
using namespace ramen;
int main() {
 // --- Kuru Kuru order label states affordability and tray state. ---
 {
  Diner d; d.tickets=2;
  const std::string label=actionLabel(d,1); // Shoyu Ramen, 4 tickets
  require(has(label,"need 2 more"),"order label states the shortfall before the press");
  d.tickets=99; d.tray[0]=kTrayCapacity;
  require(!has(actionLabel(d,1),"tray full"),"order label no longer names a tray: orders eat at once (46c833ce)");
  d.tray[0]=0; d.tickets=8;
  require(!has(actionLabel(d,1),"need") && !has(actionLabel(d,1),"tray full"),
          "an affordable order carries no warning");
 }
 // --- Antidote label states affordability and the carry cap. ---
 {
  Diner d; d.tickets=1;
  require(has(actionLabel(d,kActionAntidote),"need 1 more"),"antidote label states the shortfall");
  d.tickets=99; d.antidotes=6;
  require(has(actionLabel(d,kActionAntidote),"full"),"antidote label states the carry cap is full");
 }
 // --- Miss Ramen board label states affordability. ---
 {
  Restaurant meal; meal.diners[0].tickets=3;
  MissRamenInterior miss; miss.beginOrder(0); miss.orderCursor=1; // Showroom Special, 5
  require(has(miss.orderText(meal,1),"need 2 more"),"Miss Ramen label states the shortfall");
 }
 // --- Soy case states shortfall, free equip, and equipped state. ---
 {
  CampaignProgress p; Restaurant meal; meal.diners[0].tickets=4;
  p.open(); p.cursor[0]=2; // Dark Shoyu, 6 tickets, unowned
  require(has(progressText(p,meal,1),"need 2 more"),"soy case states the shortfall before the press");
  p.cursor[0]=0; // No sauce: owned and equipped
  require(has(progressText(p,meal,1),"equipped now"),"soy case marks the equipped sauce");
  p.owned[0]|=1u<<1; p.cursor[0]=1; // Light: owned, not equipped
  require(has(progressText(p,meal,1),"equip free"),"soy case states equipping owned sauce is free");
 }
 // --- District shop prompt states price and effect before the press. ---
 for(const auto& shop:kDistrictRamenShops) {
  const std::string prompt=districtShopPrompt(shop);
  require(has(prompt,"free"),"district prompt states the bowl is free");
  require(has(prompt,"HP"),"district prompt states the heal");
  require(has(prompt,"5 min"),"district prompt states the buff duration");
 }
 // --- Milestone awards are cap-honest. ---
 {
  Restaurant meal; meal.diners[0].tickets=98;
  std::array<PlayerLoadout,12> loadouts{};
  const std::string msg=applyRegionalShopFirstTaste(0,1u,1,loadouts,meal);
  require(meal.diners[0].tickets==99,"first taste still caps at 99");
  require(has(msg,", +1 Noodle Tickets") && !has(msg,", +2 Noodle Tickets"),
          "first-taste message claims only tickets actually granted");
  require(has(msg,"cap"),"first-taste message names the cap when it eats tickets");
 }
 {
  Restaurant meal; meal.diners[0].tickets=99;
  std::array<PlayerLoadout,12> loadouts{};
  const std::string msg=applyWooBoxMilestoneReward(3,1,loadouts,meal);
  require(has(msg,"+ 0 Noodle Tickets"),"WooBox message claims zero at the cap");
  const std::string cook=applyCookingBrothMilestone(1,1,loadouts,meal);
  require(has(cook,"+0"),"cooking milestone claims zero at the cap");
 }
 // --- Full-run ledger pins (per present player). ---
 {
  int soyTotal=0; for(const auto& s:kSoy) soyTotal+=s.price;
  require(soyTotal==33,"all six shop soy sauces cost 33 tickets total");
  // Guaranteed first-clear income: start 8 + opening reward 6 +
  // 14 seals x 6 + 3 pigs x 6 + Golden rematch 6 = 122, before sparring
  // repeats (2), daily bounty (3/day), first tastes (10x2+5), WooBoxes
  // (3+4+6), cooking milestones (6x2), Mabel (3), target crown (2).
  const int guaranteed=kStartTickets+kWinTickets+14*6+3*6+6;
  require(guaranteed==122,"guaranteed first-clear ticket income is 122");
  // Full spend: every soy (33) + a full antidote pouch (6x2) = 45, so the
  // whole shop is affordable with 77 to spare before any repeatable income.
  require(guaranteed-(soyTotal+12)==77,"full shop plus antidotes leaves 77 tickets of headroom");
  // Soy is affordable early: start 8 + opening 6 = 14 covers the priciest
  // sauce (6) twice over; no required purchase gates the campaign.
  require(kStartTickets+kWinTickets>=2*6,"opening income covers two top-price sauces");
  // Zero-ticket recovery exists before any seal: two always-open district
  // first tastes (+2 each) and the first cooking milestone (+2).
  int alwaysOpen=0; for(const auto& s:kDistrictRamenShops) if(s.requiredBoss==BossId::Count) ++alwaysOpen;
  require(alwaysOpen==2,"two district shops are open before any boss falls");
 }
 std::cout<<"economy_depth2 "<<checks<<" checks PASS\n";
 return 0;
}

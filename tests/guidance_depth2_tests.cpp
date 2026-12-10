// Guidance depth pass 2: the guide head, scooter pointer, wayfinding
// arrow, map default, and journal objective must agree on where the
// player goes next, in every campaign phase and every area, with and
// without a picked active quest. Edge states: low-HP heal routing,
// spent Domain charge away from the Market, the Susano gate action.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& f) { return s.find(f)!=std::string::npos; }
static void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s) { for(const auto& d:kBossDefs) if(std::string(d.tier)=="regional") defeatRecord(s,d.id); }
static void grantGolden(Session& s) { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)]; r.discovered=true; r.encountered=true; r.defeated=true; r.bestPhase=3; r.victoryCount=1; }
static std::unique_ptr<Session> phaseSession(int phase) {
 auto h=std::make_unique<Session>();
 switch(phase) {
  case 1: h->progress.defeats=1; break;
  case 2: h->progress.openingVictory=true; h->progress.victories=1; break;
  case 3: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); break;
  case 4: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); grantGolden(*h); break;
  case 5: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); grantGolden(*h); unlockDomain(h->domain); break;
  case 6: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); grantGolden(*h); unlockDomain(h->domain); h->domain.domainActivatedOnFinalGolden=true; h->domain.domainLastSpentDay=1; break;
  case 7: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); grantGolden(*h); unlockDomain(h->domain); h->domain.domainActivatedOnFinalGolden=true; h->domain.domainLastSpentDay=1; h->bossProgress.susanoDefeated=true; break;
  default: break;
 }
 h->world.enter(1);
 h->world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u;
 return h;
}
int main() {
 // Sweep: 8 phases x 12 areas. The objective line is never blank;
 // a remote objective names a route (gate, exit, or Collect); the
 // scooter line, when riding, agrees with the objective area.
 int swept=0;
 for(int phase=0;phase<8;phase++) for(int a=0;a<static_cast<int>(AreaId::Count);a++) {
  auto h=phaseSession(phase);
  h->world.area=static_cast<AreaId>(a);
  const std::string goal=h->explorationGoal();
  require(!goal.empty(),"sweep: objective line never blank");
  const auto o=h->objectiveState();
  if(o.area!=AreaId::Count && o.area!=h->world.area && phase!=0)
   require(has(goal,"gate")||has(goal,"Exit")||has(goal,"Collect"),"sweep: remote objective names a route");
  h->world.scooters[0].riding=true;
  const std::string scooter=h->scooterObjectiveLine(1);
  if(o.area==AreaId::Count) require(scooter.empty(),"sweep: no scooter pointer without an objective area");
  else if(o.area==h->world.area) require(has(scooter,"objective is here") || has(scooter,(" in "+std::string(areaShortName(h->world.area))+".").c_str()),"sweep: scooter stays within the objective area (here, or the eight-way waypoint pointer)");
  else if(!scooter.empty()) require(has(scooter,h->firstGateDirection(o.area)) || has(scooter,"Press Square (Collect)"),"sweep: scooter gate sentence matches the objective route (or the depth-3 Collect retreat the guide gives)");
  require(h->mapDestinationEffective()==o.area,"sweep: map default is the objective area without a pick");
  swept++;
 }
 require(swept==96,"sweep denominator 8 phases x 12 areas");

 // Gap 1: a picked active quest drives the guide head and the map,
 // so the scooter pointer and the arrow must follow the pick, not
 // the campaign objective. Quest 0 targets the Market counter;
 // standing in the Market with the first seal in Canal, the guide
 // head says the quest is here while the scooter pointed east.
 {
  auto h=phaseSession(2); // NextSeal, seal in Canal
  h->world.area=AreaId::Market;
  require(h->quests.discover(0)&&h->quests.activate(0),"pick fixture: quest 0 active");
  require(h->setActiveQuest(0),"pick fixture: quest 0 picked");
  require(has(h->explorationGoal(),"Solo Bowl"),"pick: guide head follows the quest");
  require(h->mapDestinationEffective()==AreaId::Market,"pick: map follows the quest");
  h->world.scooters[0].riding=true;
  require(has(h->scooterObjectiveLine(1),"objective is here"),"pick: scooter agrees the objective is here");
  require(h->objectiveGateSide()==0,"pick: no gate side when the picked objective is here");
  float x=0,z=0;
  require(!h->wayfindingWaypoint(x,z),"pick: arrow does not point at the campaign gate");
 }
 // Pick remote while the campaign objective is here: quest 3 targets
 // Canal; standing in Canal is here, standing in Market is remote
 // east even after every seal (campaign GoldenRematch is Market).
 {
  auto h=phaseSession(3); // GoldenRematch in Market
  h->world.area=AreaId::Market;
  require(h->quests.discover(3)&&h->quests.activate(3),"pick fixture: quest 3 active");
  require(h->setActiveQuest(3),"pick fixture: quest 3 picked");
  h->world.scooters[0].riding=true;
  require(has(h->scooterObjectiveLine(1),"EAST"),"pick: scooter points at the picked quest, not the campaign");
  require(h->objectiveGateSide()==1,"pick: gate side follows the pick");
 }

 // Gap 2: spent Domain charge away from the Market names the route
 // back to the counter, like every other remote objective.
 {
  auto h=phaseSession(5); // DomainCharge, charge unspent
  require(spendDomainCharge(h->domain),"spent fixture: spend succeeds");
  require(!canUseDomain(h->domain),"spent fixture: charge spent");
  h->world.area=AreaId::Canal;
  const std::string goal=h->explorationGoal();
  require(has(goal,"spent for today"),"spent: line states the spent charge");
  require(has(goal,"gate")||has(goal,"Collect"),"spent: remote line names the route to the counter");
  h->world.area=AreaId::TechnocopiaLobby;
  require(has(h->explorationGoal(),"Exit to Portland Street"),"spent: interior line names the exit");
 }

 // Gap 3: the Susano gate objective names the place in the area and
 // the press, like the Convergence objective does.
 {
  auto h=phaseSession(6); // SusanoGate
  h->world.area=AreaId::WorcesterCommon;
  const std::string goal=h->explorationGoal();
  require(has(goal,"convergence circle"),"susano: in-area line names the circle");
  require(has(goal,"Press Confirm"),"susano: in-area line names the press");
  require(!has(goal,"Susano"),"susano: name stays hidden until discovered");
  h->bossProgress.susanoDiscovered=true;
  require(has(h->explorationGoal(),"Susano Chicken")&&has(h->explorationGoal(),"Press Confirm"),"susano: discovered line keeps the press");
 }

 // Gap 4: low HP routes to healing in the guide text, not only in
 // the arrow intent. An open district shop in the area is named;
 // otherwise the Market counter route is named.
 {
  auto h=phaseSession(2);
  h->world.area=AreaId::ElmPark; // always-open kiosk
  h->arena.players[0].health=20;
  const std::string guide=h->explorationGuideText(1);
  require(has(guide,"low on health"),"low hp: guide states the state");
  require(has(guide,"Highland Footbridge Ramen Kiosk"),"low hp: guide names the open shop here");
  h->arena.players[0].health=100;
  require(!has(h->explorationGuideText(1),"low on health"),"low hp: line clears at full health");
  auto c=phaseSession(2);
  c->world.area=AreaId::Canal; // shop shut until the Warden falls
  c->arena.players[0].health=20;
  const std::string cGuide=c->explorationGuideText(1);
  require(has(cGuide,"low on health")&&has(cGuide,"Market"),"low hp: shut-shop area routes to the Market counter");
  require(!has(cGuide,"Harding Street Pressure Kettle"),"low hp: a shut shop is never named as the heal");
 }
 std::cout<<"guidance_depth2: "<<checks<<" checks passed\n";
 return 0;
}

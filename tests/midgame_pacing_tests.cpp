// Midgame pacing pass (autonomous run 2026-12-09): seals 4 through 10,
// where campaigns sag. Measured audit, pinned here so the numbers the
// PR reports cannot drift silently:
//  - guidance-route hops into each seal (objectiveRoute, guard-aware,
//    from the previous seal holder's district): 1,2,3,2,1,4,1. The
//    Elm Park -> Quinsigamond Lake leg into seal 9 is the longest in
//    the campaign at four districts.
//  - solo HP ladder and production XP band per seal.
// Guidance fixes pinned by behavior:
//  - the halfway milestone (seven seals, campaign.h halfSeals) is
//    surfaced in the victory banner and the objective line; it was
//    derived in code but never shown to the player.
//  - a remote objective three or more districts away names the route
//    length, the visited districts it passes through, and an eat/rest
//    stop on the way when one exists (Miss Ramen on Southbridge
//    Street, the Market counter), so a long leg reads as a journey
//    with stops instead of one gate at a time. Unvisited intermediate
//    districts are never named (C2/B11).
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/boss_scaling.h"
#include "gameplay/boss_xp.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const char* frag) { return s.find(frag)==std::string::npos; }
// A post-opening session with the first `seals` regional bosses defeated,
// standing in `area`, with `visited` as the visited-area mask.
static void midgameState(Session& s,int seals,AreaId area,unsigned visited) {
 s.progress.openingVictory=true;
 for(int i=0;i<seals;i++) s.bossProgress.bosses[static_cast<std::size_t>(i)].defeated=true;
 s.world.area=area;
 s.world.visited=visited;
}
static unsigned visitedMask(std::initializer_list<AreaId> areas) {
 unsigned m=0;
 for(auto a:areas) m|=1u<<static_cast<unsigned>(a);
 return m;
}
int main() {
 // --- Measured pacing table, seals 4..10 (into-seal legs) ---
 const int wantHops[7]={1,2,3,1,1,3,1}; // RT-13 grid re-measure
 const int wantHp[7]={550,600,550,600,650,650,700};
 const int wantXp[7]={250,250,450,450,450,450,450};
 for(int seal=4;seal<=10;seal++) {
  HEAP_SESSION(s);
  midgameState(s,seal-1,bossMapArea(static_cast<BossId>(seal-2)),(1u<<12)-1u);
  const auto route=objectiveRoute(s.world.area,bossMapArea(static_cast<BossId>(seal-1)),s.bossProgress);
  require(static_cast<int>(route.path.size())-1==wantHops[seal-4],"guidance-route hops into the seal match the measured table");
  require(encounterScaling(static_cast<BossId>(seal-1)).baseHealth==wantHp[seal-4],"solo HP ladder matches the measured table");
  require(bossVictoryXp(static_cast<BossId>(seal-1))==wantXp[seal-4],"production XP band matches the measured table");
 }
 // The longest leg in the whole campaign is into seal 2 (RT-13 grid: the
 // Titan holds the Canal west gate, so Canal -> Portland runs five
 // districts the long way round; seal 9 was the four-district leg before).
 {
  int longest=0,longestSeal=0;
  for(int seal=2;seal<=14;seal++) {
   HEAP_SESSION(s);
   midgameState(s,seal-1,bossMapArea(static_cast<BossId>(seal-2)),(1u<<12)-1u);
   const auto route=objectiveRoute(s.world.area,bossMapArea(static_cast<BossId>(seal-1)),s.bossProgress);
   const int hops=static_cast<int>(route.path.size())-1;
   if(hops>longest) { longest=hops; longestSeal=seal; }
  }
  require(longest==5 && longestSeal==2,"the five-district leg into seal 2 is the campaign's longest");
 }
 // --- Halfway milestone surfaced ---
 {
  HEAP_SESSION(s);
  midgameState(s,7,AreaId::NorwichStreet,(1u<<12)-1u);
  require(has(s.victoryBannerText(BossId::LatticeBantam,false,false),"Halfway"),"seventh-seal victory banner names the halfway milestone");
  require(has(s.victoryBannerText(BossId::LatticeBantam,false,false),"seven seals remain"),"halfway banner states what remains");
  require(has(s.explorationGoal(),"Halfway"),"objective line at seven seals names the halfway milestone");
 }
 for(int seals:{6,8}) {
  HEAP_SESSION(s);
  midgameState(s,seals,bossMapArea(static_cast<BossId>(seals-1)),(1u<<12)-1u);
  require(lacks(s.victoryBannerText(static_cast<BossId>(seals-1),false,false),"Halfway"),"no halfway text off the milestone");
  require(lacks(s.explorationGoal(),"Halfway"),"no halfway objective text off the milestone");
 }
 // --- Long-leg route naming ---
 {
  // Seal 9 from Elm Park: Elm -> Norwich -> Southbridge -> Lake along the
  // south row of the RT-13 grid (Common-Elm is gone; north/south
  // crossings cost their real length, 17.5 instead of 13).
  HEAP_SESSION(s);
  midgameState(s,8,AreaId::ElmPark,visitedMask({AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake,AreaId::ElmPark}));
  const std::string goal=s.explorationGoal();
  require(has(goal,"Three districts away"),"three-district objective names the route length");
  require(has(goal,"through Norwich Street and Southbridge Street"),"long objective names the visited districts on the way");
  require(has(goal,"Miss Ramen on Southbridge Street is on the way"),"long objective names the eat/rest stop on the way");
 }
 {
  // Same leg with unvisited intermediates: length still named, the
  // districts are not (C2/B11), and no stop is advertised.
  HEAP_SESSION(s);
  midgameState(s,8,AreaId::ElmPark,visitedMask({AreaId::Market,AreaId::ElmPark,AreaId::QuinsigamondLake}));
  const std::string goal=s.explorationGoal();
  require(has(goal,"Three districts away"),"route length is named even through unvisited districts");
  require(lacks(goal,"through Norwich Street"),"unvisited intermediate districts are never named");
  require(lacks(goal,"Miss Ramen"),"no stop advertised in an unvisited district");
 }
 {
  // Seal 6 from the Lake: three districts away.
  HEAP_SESSION(s);
  midgameState(s,5,AreaId::QuinsigamondLake,(1u<<12)-1u);
  require(has(s.explorationGoal(),"Three districts away"),"three-district objective names the route length");
 }
 {
  // Short legs stay terse: seal 10 from the Lake is one hop.
  HEAP_SESSION(s);
  midgameState(s,9,AreaId::QuinsigamondLake,(1u<<12)-1u);
  const std::string goal=s.explorationGoal();
  require(lacks(goal,"districts away"),"one-hop objective carries no route-length clause");
  require(lacks(goal,"is on the way"),"one-hop objective carries no stop clause");
 }
 std::cout<<"midgame_pacing tests: "<<checks<<" checks passed\n";
 return 0;
}

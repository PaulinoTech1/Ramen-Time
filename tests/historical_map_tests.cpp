// Historical map tests (Historical Worcester M15): the eighteen
// mappable sites, discovery from landmark sequences and first plaque
// reads, the map listing (visited districts only, undiscovered sites
// counted but never named), the world-map section, the RTHISTMAP 1
// record, and the Session wiring (including the self-heal for saves
// made before this record existed).
#include <cstdlib>
#include <iostream>
#include <string>
#include "../gameplay/historical_map.h"
#include "../gameplay/world_map.h"
#include "../gameplay/session.h"
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"historical-map assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
int sitesInArea(AreaId area) { int n=0; for(const auto& s:kHistoricalMapSites) if(s.area==area) ++n; return n; }
int sitesOfKind(HistoricalMapSiteKind kind) { int n=0; for(const auto& s:kHistoricalMapSites) if(s.kind==kind) ++n; return n; }
} // namespace
int main() {
 // --- Registry: eighteen sites, every id unique, every registry id resolves, positions match their sources ---
 require(kHistoricalMapSiteCount==18,"the historical map holds eighteen sites");
 require(validHistoricalMapSites(),"the site table is valid: unique ids, resolvable registry ids, positions matching the egg defs and the world.h constants");
 require(sitesOfKind(HistoricalMapSiteKind::Plaque)==8,"eight plaques, one per Easter egg");
 require(sitesOfKind(HistoricalMapSiteKind::Landmark)==9,"nine examinable landmarks");
 require(sitesOfKind(HistoricalMapSiteKind::Artwork)==1,"one artwork site, the Totality wall");
 require(sitesInArea(AreaId::WorcesterCommon)==6,"six sites on Worcester Common");
 require(sitesInArea(AreaId::SouthbridgeStreet)==3,"three sites on Southbridge Street");
 require(sitesInArea(AreaId::Market)==3,"three sites in the Market");
 require(sitesInArea(AreaId::PortlandStreet)==2,"two sites on Portland Street");
 require(sitesInArea(AreaId::Canal)==2,"two sites in the Canal District");
 require(sitesInArea(AreaId::KelleySquare)==1,"one site in Kelley Square");
 require(sitesInArea(AreaId::NorwichStreet)==1,"one site on Norwich Street");
 const auto* smiley=historicalMapSiteById("smiley");
 require(smiley!=nullptr && smiley->area==AreaId::Market && smiley->x==0.f && smiley->z==2.f,"the smiley site matches the Easter egg def (Market 0,2)");
 const auto* totality=historicalMapSiteById("totality");
 require(totality!=nullptr && totality->kind==HistoricalMapSiteKind::Artwork && std::string(totality->registryId)=="totality_coney","the Totality site resolves to the public-art registry entry");
 require(artworkById("totality_coney")!=nullptr,"the Totality artwork is in the public-art registry");
 require(historicalLandmarkById("miss_worcester_diner")!=nullptr,"the Miss Ramen site resolves to the historical registry");
 require(historicalMapSiteIndex("nope")==-1 && historicalMapSiteById(nullptr)==nullptr,"an unknown site id resolves to nothing");
 // Every one-liner carries its registry fact's anchor, and none asserts a current operating status.
 require(contains(historicalMapSiteById("smiley")->oneLiner,"1963"),"the smiley one-liner carries 1963");
 require(contains(historicalMapSiteById("valentines")->oneLiner,"1847"),"the valentine one-liner carries 1847");
 require(contains(historicalMapSiteById("convention1850")->oneLiner,"1850"),"the convention one-liner carries 1850");
 require(contains(historicalMapSiteById("turtle_plaque")->oneLiner,"1912"),"the fountain one-liner carries 1912");
 require(contains(historicalMapSiteById("salisbury")->oneLiner,"1772"),"the mansion one-liner carries 1772");
 require(contains(historicalMapSiteById("canal_marker")->oneLiner,"49 locks"),"the canal marker one-liner carries 49 locks");
 require(contains(historicalMapSiteById("triple_deckers")->oneLiner,"6,000"),"the three-decker one-liner carries 6,000");
 require(contains(historicalMapSiteById("elm_park")->oneLiner,"1854"),"the Elm Park one-liner carries 1854");
 require(contains(historicalMapSiteById("miss_ramen")->oneLiner,"1948"),"the Miss Ramen one-liner carries 1948");
 require(contains(historicalMapSiteById("bettys")->oneLiner,"350 Southbridge"),"the Betty's one-liner carries 350 Southbridge Street");
 require(contains(historicalMapSiteById("totality")->oneLiner,"2017"),"the Totality one-liner carries 2017");
 require(contains(historicalMapSiteById("worcester_common")->oneLiner,"1669"),"the Common one-liner carries 1669");
 require(contains(historicalMapSiteById("union_station")->oneLiner,"1911"),"the station one-liner carries 1911");
 require(contains(historicalMapSiteById("mechanics_hall")->oneLiner,"1857"),"the hall one-liner carries 1857");
 require(contains(historicalMapSiteById("blackstone_canal")->oneLiner,"1828"),"the canal trace one-liner carries 1828");
 require(contains(historicalMapSiteById("bancroft_tower")->oneLiner,"1900"),"the tower one-liner carries 1900");
 require(contains(historicalMapSiteById("green_hill_park")->oneLiner,"1905"),"the park one-liner carries 1905");
 require(contains(historicalMapSiteById("antiquarian")->oneLiner,"1812"),"the society one-liner carries 1812");
 // --- Discovery: idempotent, bounded, per-area counts ---
 {
  HistoricalMap m;
  require(m.discoveredCount()==0 && m.discoveredMask()==0 && !m.allDiscovered(),"a fresh map discovers nothing");
  require(m.discover("smiley") && !m.discover("smiley"),"discovering a site returns true once, then false");
  require(m.discovered(historicalMapSiteIndex("smiley")) && m.discoveredCount()==1 && m.discoveredMask()==(1u<<9),"the smiley bit is set");
  require(!m.discover("nope") && !m.discover(-1) && !m.discover(18),"unknown sites and out-of-range indices are rejected");
  require(m.discoveredInArea(AreaId::Market)==1 && m.undiscoveredInArea(AreaId::Market)==2,"the Market shows one discovered and two undiscovered sites");
  require(m.discoveredInArea(AreaId::SouthbridgeStreet)==0 && m.undiscoveredInArea(AreaId::SouthbridgeStreet)==3,"Southbridge Street shows three undiscovered sites");
  for(int i=0;i<kHistoricalMapSiteCount;i++) m.discover(i);
  require(m.discoveredCount()==18 && m.allDiscovered() && m.discoveredMask()==((1u<<18)-1),"discovering every site fills the map");
  require(m.discoveredInArea(AreaId::WorcesterCommon)==6 && m.undiscoveredInArea(AreaId::WorcesterCommon)==0,"a full Common shows six discovered and none left");
 }
 // --- Text: visited districts only, undiscovered sites counted but never named ---
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Market; // Market visited by default
  HistoricalMap m;
  const auto fresh=historicalMapText(m,w);
  require(contains(fresh,"HISTORICAL MAP, 0 / 18 discovered"),"the empty map counts 0 of 18");
  require(contains(fresh,"Market:"),"a visited district is listed");
  require(contains(fresh,"3 undiscovered sites here."),"an undiscovered district counts its sites");
  require(!contains(fresh,"Smiley") && !contains(fresh,"Valentine"),"an undiscovered site is never named");
  require(!contains(fresh,"Southbridge"),"an unvisited district shows nothing at all");
  m.discover("smiley"); m.discover("valentines");
  const auto partial=historicalMapText(m,w);
  require(contains(partial,"HISTORICAL MAP, 2 / 18 discovered"),"the partial map counts 2 of 18");
  require(contains(partial,"Smiley face plaque, Harvey Ball drew the smiley face in 1963"),"a discovered site shows its label and one-liner");
  require(contains(partial,"Valentine card plaque, Esther Howland began making valentines in 1847"),"a second discovered site shows too");
  require(contains(partial,"1 undiscovered site here."),"the one remaining Market site is counted, singular");
  require(!contains(partial,"Green Hill"),"the undiscovered Market site is not named");
  w.visited|=(1u<<static_cast<unsigned>(AreaId::SouthbridgeStreet));
  const auto south=historicalMapText(m,w);
  require(contains(south,"Southbridge Street:"),"a newly visited district appears");
  require(contains(south,"3 undiscovered sites here."),"its three sites are counted, none named");
  for(int i=0;i<kHistoricalMapSiteCount;i++) m.discover(i);
  const auto full=historicalMapText(m,w);
  require(contains(full,"HISTORICAL MAP, 18 / 18 discovered"),"the full map counts 18 of 18");
  require(contains(full,"Every historical site in Worcester is on the map."),"the full map carries the completion line");
  require(!contains(full,"undiscovered"),"a full map has no undiscovered lines left");
 }
 // --- World-map section: absent without a map, present with one ---
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Market;
  BossProgress p;
  require(!contains(mapText(w,p),"HISTORICAL MAP"),"the world map without a HistoricalMap has no historical section");
  HistoricalMap m; m.discover("smiley");
  const auto withMap=mapText(w,p,AreaId::Count,&m);
  require(contains(withMap,"HISTORICAL MAP, 1 / 18 discovered"),"the world map with a HistoricalMap carries the historical section");
  require(contains(withMap,"Smiley face plaque"),"the section names the discovered site");
  require(contains(withMap,"Worcester Public Market"),"the area listing is unchanged by the section");
 }
 // --- Save/load: RTHISTMAP 1 round-trips and rejects corruption ---
 {
  HistoricalMap m; m.discover("smiley"); m.discover("totality"); m.discover("antiquarian");
  const auto saved=saveHistoricalMap(m);
  require(saved.rfind("RTHISTMAP 1 ",0)==0,"the record carries the RTHISTMAP 1 magic");
  HistoricalMap restored;
  require(loadHistoricalMap(saved,restored),"the record restores");
  require(restored.discoveredCount()==3 && restored.discovered(historicalMapSiteIndex("smiley")) && restored.discovered(historicalMapSiteIndex("totality")) && restored.discovered(historicalMapSiteIndex("antiquarian")),"the restored mask matches");
  std::string tampered=saved; tampered[tampered.size()-1]=tampered[tampered.size()-1]=='9'?'8':'9'; // the mask ends in 9, so flip the digit instead of rewriting it
  require(!loadHistoricalMap(tampered,restored),"a tampered payload is rejected");
  require(restored.discoveredCount()==3,"a rejected load keeps the previous state, never partial state");
  require(!loadHistoricalMap("RTHISTMAP 2 0\n0",restored),"a wrong-version record is rejected");
  require(!loadHistoricalMap("RTHISTEGG 1 0\n0",restored),"the Easter eggs record's magic is rejected");
  require(!loadHistoricalMap("RTHISTMAP 1 0",restored),"a record without a payload is rejected");
  const std::string outOfRange="RTHISTMAP 1 "+std::to_string(mealHash("262144"))+"\n262144";
  require(!loadHistoricalMap(outOfRange,restored),"a mask past the eighteenth site is rejected");
  require(!loadHistoricalMap(std::string(2000,'x'),restored),"an oversized record is rejected");
 }
 // --- Session: completing the Totality wall sequence discovers it on the map ---
 {
  Session s; exploreIn(s,AreaId::SouthbridgeStreet);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  require(s.historicalMap.discoveredCount()==0,"the map starts empty in a fresh session");
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=-2.f; // stand at the wall
  for(int e=0;e<5;e++) {
   if(e>0) {
    // Confirm where you pressed reads the rest of a wall fact before the next examine.
    for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(idle(),15); auto more=idle(); more[0].interact=true; s.step(more,15); }
    for(int i=0;i<250;i++) s.step(idle(),15);
   }
   auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  }
  require(s.totalityWall.sequenceComplete,"five examines complete the wall sequence");
  s.step(idle(),15); // the map sync runs before the press is routed, so discovery lands on the next frame
  require(s.historicalMap.discovered("totality"),"the completed wall appears on the historical map");
  require(s.historicalMap.discoveredCount()==1,"only the wall is discovered");
  require(s.historicalMap.discoveredInArea(AreaId::SouthbridgeStreet)==1,"Southbridge Street shows one discovered site");
  s.world.visited|=(1u<<static_cast<unsigned>(AreaId::SouthbridgeStreet)); // exploreIn assigns the area directly, so mark it visited as real travel would
  const auto text=historicalMapText(s.historicalMap,s.world);
  require(contains(text,"Totality wall, Totality mural by Kai Griffiths and Ryan Gardell, 2017"),"the map text names the wall with its one-liner");
  require(contains(text,"2 undiscovered sites here."),"the two remaining Southbridge sites are counted, not named");
  // The record round-trips through a fresh session.
  const auto saved=saveHistoricalMap(s.historicalMap);
  const auto savedWall=saveTotalityWall(s.totalityWall);
  Session s2; s2.beginHistoricalMapRestore();
  require(s2.restoreHistoricalMap(saved),"the map record restores into a fresh session");
  require(s2.historicalMap.discovered("totality"),"the restored map still shows the wall");
  // Self-heal: a save made before RTHISTMAP existed (wall + eggs records
  // only) fills the map back in on the first exploration frame.
  Session s3;
  s3.beginTotalityWallRestore(); require(s3.restoreTotalityWall(savedWall),"the wall record restores");
  s3.beginHistoricalEasterEggsRestore();
  require(s3.restoreHistoricalEasterEggs(saveHistoricalEasterEggs(s.easterEggs)),"the eggs record restores");
  require(s3.historicalMap.discoveredCount()==0,"no map record means an empty map at restore time");
  exploreIn(s3,AreaId::SouthbridgeStreet);
  s3.step(idle(),15);
  require(s3.historicalMap.discovered("totality"),"the first exploration frame heals the wall onto the map");
 }
 // --- Session: reading the smiley plaque discovers it; nothing else is discovered for free ---
 {
  Session s; exploreIn(s,AreaId::Market);
  auto in=idle(); s.step(in,15); // clear the post-enter input hold
  require(s.historicalMap.discoveredCount()==0,"exploring alone discovers nothing");
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=2.f; // stand at the smiley plaque
  auto talk=idle(); talk[0].interact=true; s.step(talk,15);
  require(s.easterEggs.foundCount()==1,"reading the smiley plaque discovers it in the field guide");
  s.step(idle(),15); // the map sync runs before the press is routed, so discovery lands on the next frame
  require(s.historicalMap.discovered("smiley"),"the first plaque read appears on the historical map");
  require(s.historicalMap.discoveredCount()==1,"only the read plaque is discovered");
 }
 std::cout<<"historical-map checks="<<checks<<" PASS; 18 sites, map listing, world-map section, RTHISTMAP 1 round-trip, Session sync + self-heal\n";
 return 0;
}

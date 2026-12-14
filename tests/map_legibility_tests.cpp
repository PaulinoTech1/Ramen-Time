// Map legibility (autonomous refinement, 2026-12-09): the schematic
// markers carry their meaning by shape, height, and position, never
// hue alone; boss markers in a multi-boss district do not overlap;
// cross-street links are drawn (dotted) when both ends are visited,
// mirroring the text map; a destination equal to the current area is
// stated in text instead of silent.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include "gameplay/world_map.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"map legibility assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool overlapXZ(const MapMarkerBox& a,const MapMarkerBox& b) {
 return std::fabs(a.dx-b.dx)<a.halfX+b.halfX && std::fabs(a.dz-b.dz)<a.halfZ+b.halfZ;
}
bool overlapY(const MapMarkerBox& a,const MapMarkerBox& b) {
 return std::fabs(a.y-b.y)<a.halfY+b.halfY;
}
} // namespace
int main() {
 // --- One map order, shared by text and schematic: chain west to
 // east, then the Technocopia interiors. Adjacent chain entries are
 // gate neighbours; the schematic positions follow the same order.
 {
  require(kMapOrder.size()==12,"the map order lists twelve areas");
  std::set<int> seen;
  for(const auto id:kMapOrder) { require(seen.insert(static_cast<int>(id)).second,"each area appears once in the map order"); }
  for(int i=0;i<9;i++) {
   if(i==4) continue; // RT-13 grid: kMapOrder[0..4] is the north row, [5..9] the south row
   float d=0;
   require(mapEdge(kMapOrder[i],kMapOrder[i+1],d),"adjacent chain districts are gate neighbours");
   require(mapSchematicPos(kMapOrder[i]).x<mapSchematicPos(kMapOrder[i+1]).x,"schematic x increases west to east along the chain");
   require(mapSchematicPos(kMapOrder[i]).z==mapSchematicPos(kMapOrder[i+1]).z,"chain districts share the schematic row");
  }
  const auto portland=mapSchematicPos(AreaId::PortlandStreet);
  const auto lobby=mapSchematicPos(AreaId::TechnocopiaLobby);
  const auto research=mapSchematicPos(AreaId::TechnocopiaResearch);
  require(lobby.x==portland.x && research.x==portland.x,"Technocopia sits in Portland Street's column");
  require(lobby.z<portland.z && research.z<lobby.z,"lobby then research floor step north, away from the grid (RT-13)");
  require(mapSchematicPos(AreaId::SouthbridgeStreet).z>mapSchematicPos(AreaId::PortlandStreet).z,"RT-13 grid: the 3D map draws the south row south of the north row");
  // No two schematic blocks overlap.
  for(int i=0;i<12;i++) for(int j=i+1;j<12;j++) {
   const auto a=mapSchematicPos(kMapOrder[i]), b=mapSchematicPos(kMapOrder[j]);
   const auto block=mapAreaBlock(true,false);
   require(std::fabs(a.x-b.x)>=2*block.halfX || std::fabs(a.z-b.z)>=2*block.halfZ,"schematic blocks never overlap");
  }
 }
 // --- Visited, unvisited, and current read by height, not hue alone.
 {
  const auto unvisited=mapAreaBlock(false,false);
  const auto visited=mapAreaBlock(true,false);
  const auto current=mapAreaBlock(true,true);
  require(unvisited.y+unvisited.halfY<visited.y+visited.halfY,"an unvisited block is shorter than a visited one");
  require(visited.y+visited.halfY<current.y+current.halfY,"the current block is the tallest");
 }
 // --- Player and destination markers: distinct shapes, no overlap
 // even when the destination is the current area.
 {
  const auto player=mapPlayerMarker();
  const auto dest=mapDestinationMarker();
  const auto block=mapAreaBlock(true,true);
  require(player.y-player.halfY>=block.y+block.halfY,"the player cube floats clear above the current block");
  require(dest.halfX>block.halfX && dest.halfZ>block.halfZ,"the destination frame is wider than the block, a visible rim");
  require(dest.y+dest.halfY<player.y-player.halfY,"destination frame and player cube never intersect");
  require(dest.halfY<player.halfY,"destination is a flat frame, player is a cube: shape carries it");
 }
 // --- Boss markers: challenge is a tall spike, beaten is a flat
 // slab (never red versus green alone), and up to four discovered
 // bosses in one district get separate slots that fit the block and
 // clear the historical marker.
 {
  for(const bool current:{false,true}) {
   const auto challenge=mapBossMarker(0,1,false,current);
   const auto beaten=mapBossMarker(0,1,true,current);
   const auto block=mapAreaBlock(true,current);
   require(challenge.halfY>2*beaten.halfY,"a challenge boss is a tall spike, a beaten boss a flat slab");
   require(challenge.y+challenge.halfY>beaten.y+beaten.halfY,"the spike stands higher than the slab");
   require(beaten.y-beaten.halfY>=block.y+block.halfY-0.001f,"the beaten slab sits on the block top, never buried in it");
   require(challenge.y-challenge.halfY>=block.y+block.halfY-0.001f,"the challenge spike sits on the block top");
   for(int count=1;count<=4;count++) {
    for(int slot=0;slot<count;slot++) {
     const auto m=mapBossMarker(slot,count,slot%2==0,current);
     require(std::fabs(m.dx)+m.halfX<=block.halfX+0.001f,"boss slots fit inside the block width");
     require(std::fabs(m.dz)+m.halfZ<=block.halfZ+0.001f,"boss slots fit inside the block depth");
     require(!overlapXZ(m,mapHistoricalMarker(current)) || !overlapY(m,mapHistoricalMarker(current)),"boss slots clear the historical marker");
     for(int other=slot+1;other<count;other++) {
      const auto o=mapBossMarker(other,count,other%2==0,current);
      require(!overlapXZ(m,o),"discovered boss markers in one district never overlap");
     }
    }
   }
  }
  // Every district's boss count fits the slot row.
  for(int a=0;a<kWorldAreas;a++) {
   int n=0; for(int b=0;b<kBossCount;b++) if(bossMapArea(static_cast<BossId>(b))==static_cast<AreaId>(a)) n++;
   require(n<=4,"no district holds more bosses than the marker row fits");
  }
 }
 // --- Cross-street links: six in the graph, drawn only when both
 // ends are visited (the text map's rule), each pair once.
 {
  const unsigned all=(1u<<static_cast<unsigned>(AreaId::Count))-1u;
  const auto links=mapCrossStreetLinks(all);
  require(links.size()==4,"four north/south cross-street links join the two grid rows (RT-13)");
  std::set<std::pair<int,int>> pairs;
  for(const auto& l:links) {
   float d=0;
   require(mapEdge(l.a,l.b,d),"a drawn cross-street is a real graph edge");
   require(kAreas[static_cast<std::size_t>(l.a)].south==l.b || kAreas[static_cast<std::size_t>(l.a)].north==l.b,"a drawn cross-street is a north/south link, not the chain");
   require(pairs.insert({std::min((int)l.a,(int)l.b),std::max((int)l.a,(int)l.b)}).second,"each cross-street is drawn once");
  }
  require(mapCrossStreetLinks(1u<<static_cast<unsigned>(AreaId::Market)).empty(),"no cross-street is drawn from a single visited district");
  const unsigned marketLake=(1u<<static_cast<unsigned>(AreaId::Market))|(1u<<static_cast<unsigned>(AreaId::QuinsigamondLake));
  const auto one=mapCrossStreetLinks(marketLake);
  require(one.size()==1,"the Market-lake link appears once both ends are visited");
  const unsigned marketOnly2=marketLake&~(1u<<static_cast<unsigned>(AreaId::QuinsigamondLake));
  require(mapCrossStreetLinks(marketOnly2).empty(),"an unvisited far end keeps the link hidden, like the text map");
 }
 // --- Text map: destination equal to the current area is stated,
 // and the destination line never names an unvisited district.
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Market;
  BossProgress p;
  const auto here=mapText(w,p,AreaId::Market);
  require(here.find("Destination: Worcester Public Ramen Market (you are here).")!=std::string::npos,"a destination at the current area is stated, not silent");
  require(here.find("Route to")==std::string::npos,"no route line when the destination is here");
  const auto none=mapText(w,p);
  require(none.find("Destination:")==std::string::npos,"no destination line when none is set");
  w.visited|=(1u<<static_cast<unsigned>(AreaId::Canal));
  const auto away=mapText(w,p,AreaId::Canal);
  require(away.find("Route to Canal Ramen District")!=std::string::npos,"a destination elsewhere still routes");
  require(away.find("(you are here)")==std::string::npos,"the here line only fires at the destination");
 }
 // --- Gate links accurate both directions, all pairs; undiscovered
 // bosses and unvisited districts leak nothing through the text map.
 {
  for(int a=0;a<kWorldAreas;a++) for(int b=0;b<kWorldAreas;b++) {
   float d1=0,d2=0;
   const bool e1=mapEdge(static_cast<AreaId>(a),static_cast<AreaId>(b),d1);
   const bool e2=mapEdge(static_cast<AreaId>(b),static_cast<AreaId>(a),d2);
   require(e1==e2 && (!e1 || d1==d2),"every gate link is symmetric");
  }
  DistrictWorld w; w.enter(15); w.area=AreaId::Market;
  w.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u;
  BossProgress p;
  const auto fresh=mapText(w,p);
  for(int b=0;b<kBossCount;b++) {
   const auto* bd=bossDef(static_cast<BossId>(b));
   if(bd) require(fresh.find(bd->displayName)==std::string::npos,"no undiscovered boss name leaks through the map");
  }
  require(fresh.find("Susano")==std::string::npos,"Susano stays hidden until discovered");
 }
 std::cout<<"map legibility tests: "<<checks<<" checks passed\n";
}

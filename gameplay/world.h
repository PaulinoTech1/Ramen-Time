#pragma once
#include "restaurant.h"
#include "profiler.h"
#include <iomanip>
#include <limits>
namespace ramen {
// Two hand-authored subareas of the Canal District, not all Worcester or a surveyed map.
enum class AreaId { Market, Canal };
enum class WorldLod { Unloaded, Low, Mid, High };
inline constexpr int kWorldAreas=2,kChunksPerArea=4,kWorldChunks=8,kDetailSlots=2;
struct AreaDefinition { AreaId id; const char* name; AreaId neighbour; float gateX; };
inline constexpr std::array<AreaDefinition,2> kAreas{{
 {AreaId::Market,"Worcester Public Ramen Market",AreaId::Canal,6.5f},
 {AreaId::Canal,"Canal Ramen District - Green / Harding link",AreaId::Market,-6.5f}
}};
inline constexpr std::array<const char*,8> kWorldShops{{
 "Worcester Public Ramen Market","Kuru Kuru Ramen","BirchTree Ramen Broth Company","George's Coney Ramen",
 "Bay State Ramen and Soup Room","Armsby Ramen Abbey","Polar Ramen Park","Union Ramen Station"
}}; // Real Worcester businesses and places, renamed to sell ramen (Bay State Brewery Tap and Room
// becomes Bay State Ramen and Soup Room; Kuru Kuru and Chashu already sell ramen). No real
// hours, prices, or menus. Flying Rhino (closed) and O'Connor's (closure unconfirmed) are left out.
struct WorldLandmark { const char* name; const char* blurb; };
inline constexpr std::array<WorldLandmark,7> kWorldLandmarks{{
 {"Great Bowl Valley","the valley neighborhood, where the broth runs deep"},
 {"Worcester Broth Center","downtown, where every deal closes over noodles"},
 {"The Scroll & Bowl Library","traditional ramen shop aesthetics mixed with an archival theme"},
 {"Venture Slurp","the tech hub, where everyone aggressively slurps noodles while coding"},
 {"The Chashu Collective","melt-in-your-mouth braised pork belly (chashu); rare bowls, antique chopsticks, vintage ramen merch"},
 {"Bocado Tare Bar","mix and match small, modular flavor shots for your ramen bowls"},
 {"Wachusett Stock Yard","cooking stock and live livestock, the same word twice"},
}}; // Real Worcester places, ramen-ified. Bocado Tare Bar's flavor-shot mixing is a future
// gameplay hook, not a mechanic yet. The Chashu Collective was named once; the duplicate
// in the request was the same entry twice.
inline bool validWorldDefinitions() {
 for(int i=0;i<2;i++) { const auto& a=kAreas[static_cast<std::size_t>(i)]; if(static_cast<int>(a.id)!=i || static_cast<int>(a.neighbour)!=1-i || !a.name || !*a.name) return false; }
 return kAreas[0].gateX>0 && kAreas[1].gateX<0;
}
struct WorldWalker { float x{},z{1.5f}; };
struct WorldProp { float x{},y{},z{},sx{},sy{},sz{},r{},g{},b{}; };
struct ChunkDetail { int chunk{-1},count{}; WorldLod lod{WorldLod::Unloaded}; std::array<WorldProp,8> props{}; };
struct DistrictWorld {
 bool exploring{}; AreaId area{AreaId::Market}; unsigned visited{1};
 std::array<int,2> visits{{1,0}};
 std::array<WorldWalker,4> walkers{};
 // Residency is disposable. Persistent campaign facts live in Session, never in a chunk.
 std::array<WorldLod,kWorldChunks> lod{};
 std::array<ChunkDetail,kDetailSlots> details{};
 std::array<bool,4> confirmHeld{};
 int gateCooldown{};
 DistrictWorld() { for(int i=0;i<4;i++) walkers[static_cast<std::size_t>(i)].x=-1.8f+1.2f*static_cast<float>(i); }
 void unload() { lod.fill(WorldLod::Unloaded); for(auto& slot:details) slot=ChunkDetail{}; }
 void requireRelease() { confirmHeld.fill(true); }
 static float chunkX(int id) { return (id%2)==0?-4.f:4.f; }
 static float chunkZ(int id) { return (id%4)<2?-3.f:3.f; }
 static float buildingZ(int id) { return (id%4)<2?-4.8f:4.8f; }
 void build(ChunkDetail& slot,int id,WorldLod level) {
  slot=ChunkDetail{}; slot.chunk=id; slot.lod=level;
  const float x=chunkX(id),z=buildingZ(id),front=z<0?z+.75f:z-.75f;
  const float red=id<4?.38f:.48f;
  slot.props[0]={x,1.2f,z,2.1f,1.2f,.7f,red,.25f,.19f};
  slot.props[1]={x,1.7f,front,1.7f,.17f,.08f,.65f,.17f,.12f};
  slot.count=2;
  if(level==WorldLod::High) {
   slot.props[2]={x,.65f,front,.28f,.65f,.08f,.18f,.16f,.13f};
   slot.props[3]={x,1.35f,front+.02f,1.9f,.06f,.3f,.82f,.65f,.35f};
   for(int i=0;i<4;i++) slot.props[static_cast<std::size_t>(4+i)]={x-1.35f+.9f*static_cast<float>(i),2.03f,front,.19f,.19f,.08f,1.f,.76f,.36f};
   slot.count=8;
  }
 }
 void refresh(unsigned presence=1,Profiler* profiler=nullptr) {
  ProfileSpan streaming(profiler,ProfileMetric::Streaming);
  if(!exploring) { unload(); return; }
  float focusX=0,focusZ=0; int count=0;
  for(unsigned i=0;i<4;i++) if((presence&(1u<<i))!=0) { focusX+=walkers[i].x; focusZ+=walkers[i].z; ++count; }
  if(count) { focusX/=static_cast<float>(count); focusZ/=static_cast<float>(count); } else { focusX=walkers[0].x; focusZ=walkers[0].z; }
  const int base=static_cast<int>(area)*4;
  std::array<int,4> order{{base,base+1,base+2,base+3}};
  auto distance=[&](int id) { const float dx=chunkX(id)-focusX,dz=chunkZ(id)-focusZ; return dx*dx+dz*dz; };
  for(int i=1;i<4;i++) for(int j=i;j>0 && distance(order[static_cast<std::size_t>(j)])<distance(order[static_cast<std::size_t>(j-1)]);j--) std::swap(order[static_cast<std::size_t>(j)],order[static_cast<std::size_t>(j-1)]); // fixed insertion sort, no allocations
  lod.fill(WorldLod::Unloaded);
  lod[static_cast<std::size_t>(order[0])]=WorldLod::High; lod[static_cast<std::size_t>(order[1])]=WorldLod::Mid; lod[static_cast<std::size_t>(order[2])]=WorldLod::Low;
  // Exactly one high + one mid procedural detail resource resident. Replaced in-place.
  for(int i=0;i<2;i++) { auto& slot=details[static_cast<std::size_t>(i)]; const int id=order[static_cast<std::size_t>(i)]; const auto level=lod[static_cast<std::size_t>(id)]; if(slot.chunk!=id || slot.lod!=level) build(slot,id,level); }
 }
 void enter(unsigned presence) { exploring=true; gateCooldown=20; requireRelease(); refresh(presence); }
 void returnMarket() { exploring=false; area=AreaId::Market; unload(); gateCooldown=20; requireRelease(); }
 bool nearGate(unsigned player) const { if(player>=4) return false; const auto& p=walkers[player]; const float dx=p.x-kAreas[static_cast<std::size_t>(area)].gateX; return dx*dx+p.z*p.z<=1.f; }
 bool travel(unsigned player,unsigned presence,Profiler* profiler=nullptr) {
  if(!exploring || player>=4 || (presence&(1u<<player))==0 || gateCooldown>0 || !nearGate(player)) return false;
  area=kAreas[static_cast<std::size_t>(area)].neighbour;
  const auto index=static_cast<std::size_t>(area); visited|=1u<<static_cast<unsigned>(area); visits[index]=std::min(100000,visits[index]+1);
  const float gate=kAreas[index].gateX;
  for(int i=0;i<4;i++) walkers[static_cast<std::size_t>(i)]={gate+(gate<0?1.5f:-1.5f),-.6f+.4f*static_cast<float>(i)};
  gateCooldown=30; requireRelease(); refresh(presence,profiler); return true;
 }
 void step(const std::array<Input,4>& in,unsigned presence,Profiler* profiler=nullptr) {
  if(!exploring) return;
  gateCooldown=std::max(0,gateCooldown-1);
  bool travelled=false;
  for(unsigned i=0;i<4;i++) {
   const bool active=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   const bool down=active && (in[i].interact || in[i].fire),edge=down && !confirmHeld[i]; confirmHeld[i]=down;
   if(!active) continue;
   float x=Arena::safe(in[i].x),z=Arena::safe(in[i].z); const float length=std::sqrt(x*x+z*z); if(length>1) { x/=length; z/=length; }
   float nx=std::clamp(walkers[i].x+x*.04f,-7.f,7.f),nz=std::clamp(walkers[i].z+z*.04f,-3.8f,3.8f);
   if(area==AreaId::Market && std::abs(nx)<2.95f && nz< -2.9f) { if(walkers[i].z< -2.9f) nx=walkers[i].x; else nz=-2.9f; } // simple counter AABB; buildings are outside walk bounds
   walkers[i].x=nx; walkers[i].z=nz;
   if(edge && travel(i,presence,profiler)) { travelled=true; break; } // party travels together, at most once/tick
  }
  if(!travelled) refresh(presence,profiler);
 }
};
inline bool validWorld(const DistrictWorld& w) {
 const int area=static_cast<int>(w.area);
 if(area<0 || area>=2 || (w.visited&~3u)!=0 || (w.visited&1u)==0 || (w.visited&(1u<<static_cast<unsigned>(area)))==0 || (!w.exploring && area!=0)) return false;
 for(int i=0;i<2;i++) if(w.visits[static_cast<std::size_t>(i)]<0 || w.visits[static_cast<std::size_t>(i)]>100000 || (((w.visited&(1u<<static_cast<unsigned>(i)))!=0)!=(w.visits[static_cast<std::size_t>(i)]>0))) return false;
 for(const auto& p:w.walkers) if(!std::isfinite(p.x) || !std::isfinite(p.z) || std::abs(p.x)>7.f || std::abs(p.z)>3.8f) return false;
 return true;
}
inline std::string worldText(const DistrictWorld& w,unsigned presence) {
 if(!w.exploring) return "Triangle (Soy sauce binding) / EXPLORE DISTRICT: walk after a fight; opening/combat cannot be skipped.";
 std::string text=std::string("WALKING | ")+kAreas[static_cast<std::size_t>(w.area)].name+"\nHand-authored schematic: Green Street link, Harding Street buried Blackstone Canal trace, Kelley Square to the south. Not a navigation map.\nWoostah, the city of 7 Bowls, MA 01610 - every storefront sells ramen. Daily special: call 508-555-RAMN.\nLandmarks:\n";
 for(const auto& l:kWorldLandmarks) text+=std::string(" ")+l.name+" - "+l.blurb+"\n";
 text+=w.area==AreaId::Market?"Market gate: east/right (cyan). Square / RAMEN COUNTER: return to restaurant.\n":"Return gate: west/left (cyan). Blue paving marks the BURIED canal, not an existing open waterway. Return to Market for food/customer/cat.\n";
 text+="Left stick / lower-left touch: walk. Cross/R1 / right-half tap at gate: move whole party.\nDetail: high1 / mid1 / low1 / unloaded5; two detail slots, no other area geometry resident.\nNearest fictional ramen shop: ";
 for(const auto& slot:w.details) if(slot.lod==WorldLod::High) text+=kWorldShops[static_cast<std::size_t>(slot.chunk)];
 for(unsigned i=0;i<4;i++) if((presence&(1u<<i))!=0) text+="\n"+playerLabel(i)+(w.nearGate(i)?" AT GATE - Cross to travel":" walking");
 return text;
}
inline std::string saveWorld(const DistrictWorld& w) {
 std::ostringstream s; s.imbue(std::locale::classic()); s<<std::setprecision(std::numeric_limits<float>::max_digits10);
 s<<(w.exploring?1:0)<<' '<<static_cast<int>(w.area)<<' '<<w.visited<<' '<<w.visits[0]<<' '<<w.visits[1]; for(const auto& p:w.walkers) s<<' '<<p.x<<' '<<p.z;
 const auto payload=s.str(); return "RTWORLD 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadWorld(const std::string& text,DistrictWorld& destination) {
 if(text.size()>1024) return false; const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic()); std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTWORLD" || version!=1) return false; h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic()); DistrictWorld w; int exploring{-1},area{-1};
 if(!(s>>exploring>>area>>w.visited>>w.visits[0]>>w.visits[1]) || exploring<0 || exploring>1 || area<0 || area>1) return false;
 w.exploring=exploring==1; w.area=static_cast<AreaId>(area); for(auto& p:w.walkers) if(!(s>>p.x>>p.z)) return false;
 s>>std::ws; if(!s.eof() || !validWorld(w)) return false; w.gateCooldown=30; w.requireRelease(); w.refresh(); destination=w; return true;
}
}
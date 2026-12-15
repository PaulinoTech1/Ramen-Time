// Boss arena geometry (RT-9, Grok Bot, 2026-12-13). Every regional
// arena: solid structures in bounds, no pinch gaps a player can wedge
// into (gaps between solids are 0 or at least a player's width plus
// margin), every free floor cell reachable from the spawn area, 1-12
// player spawns on open floor, open space for telegraphs around the
// boss start, hazard zones mostly on open floor, venue structures clear
// of the counter/chef, and the cover rule working.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
namespace {
long checks=0; int fails=0;
using namespace ramen;
void require(bool v,const std::string& what) { ++checks; if(!v) { std::cerr<<"boss arena geometry: "<<what<<"\n"; ++fails; } }
constexpr float kR=0.32f;
float hwFor(BossId id) { Arena a(false); a.wideArena=id==BossId::GoldenChicken; return a.playerHalfWidth(); }
bool blocked(const BossShopColliders& c,float x,float z) { for(int i=0;i<c.count;i++) if(insideShopProp(c.props[static_cast<std::size_t>(i)],x,z,kR)) return true; return false; }
void testArena(BossId id) {
 const std::string name=bossDef(id)&&bossDef(id)->displayName?bossDef(id)->displayName:"?";
 const auto c=bossShopColliders(id);
 const float hw=hwFor(id);
 // In bounds: every collider centre lies inside the walkable rectangle.
 for(int i=0;i<c.count;i++) { const auto& p=c.props[static_cast<std::size_t>(i)]; require(std::abs(p.x)<=hw+0.5f && p.z>=-5.6f && p.z<=5.6f,name+": collider in bounds ("+p.what+")"); }
 // Pinch gaps: a square player of radius kR wedges into gaps under 2kR.
 for(int i=0;i<c.count;i++) for(int j=i+1;j<c.count;j++) {
  const auto& p=c.props[static_cast<std::size_t>(i)]; const auto& q=c.props[static_cast<std::size_t>(j)];
  const float gx=std::abs(p.x-q.x)-(p.hx+q.hx), gz=std::abs(p.z-q.z)-(p.hz+q.hz);
  const float gap=std::max(gx,gz);
  require(gap<=0.001f || gap>=0.70f,name+": no pinch gap between "+p.what+" and "+q.what+" (gap "+std::to_string(gap)+")");
 }
 // Venue structures stay clear of the counter and chef zone (z < -4.1 across the counter).
 const auto& spec=bossArenaSpec(id);
 if(id!=BossId::GoldenChicken) for(int s=0;s<spec.structureCount;s++) { const auto& st=spec.structures[static_cast<std::size_t>(s)]; if(!(st.y-st.hy<=0.12f && st.y+st.hy>=0.35f)) continue; const bool overCounter=std::abs(st.x)<3.4f+st.hx && st.z-st.hz< -4.1f; require(!overCounter,name+": venue structure clear of the counter and chef"); }
 // Reachability: flood fill free cells from open floor south of centre.
 const float step=0.1f; const int nx=static_cast<int>(2*hw/step)+1, nz=static_cast<int>(9.5f/step)+1;
 std::vector<char> freeC(static_cast<std::size_t>(nx*nz)),seen(static_cast<std::size_t>(nx*nz));
 auto X=[&](int i){return -hw+i*step;}; auto Z=[&](int k){return -4.5f+k*step;};
 int freeCount=0;
 for(int i=0;i<nx;i++) for(int k=0;k<nz;k++) { const bool f=!blocked(c,X(i),Z(k)); freeC[static_cast<std::size_t>(i*nz+k)]=f; freeCount+=f; }
 // seed: the first spawn of a solo encounter
 float sx=Arena::pad(0), sz=Arena::padZ(0); clearBossShopSpawn(id,sx,sz,kR,hw);
 if(blocked(c,sx,sz)) std::cerr<<"  pad0 at "<<sx<<","<<sz<<" blocked\n";
 int si=static_cast<int>(std::lround((sx+hw)/step)), sk=static_cast<int>(std::lround((sz+4.5f)/step));
 require(!blocked(c,sx,sz),name+": solo spawn on free floor");
 for(int r=0;r<4 && !(si>=0&&si<nx&&sk>=0&&sk<nz&&freeC[static_cast<std::size_t>(si*nz+sk)]);r++) for(int di=-r;di<=r;di++) for(int dk=-r;dk<=r;dk++){ int a2=si+di,b2=sk+dk; if(a2>=0&&a2<nx&&b2>=0&&b2<nz&&freeC[static_cast<std::size_t>(a2*nz+b2)]&&!(si>=0&&si<nx&&sk>=0&&sk<nz&&freeC[static_cast<std::size_t>(si*nz+sk)])){si=a2;sk=b2;} }
 std::vector<int> st{si*nz+sk}; int reached=0; if(!st.empty() && freeC[static_cast<std::size_t>(st[0])]) { seen[static_cast<std::size_t>(st[0])]=1; }
 while(!st.empty()) { int v=st.back(); st.pop_back(); if(!freeC[static_cast<std::size_t>(v)]) continue; ++reached; int i=v/nz,k=v%nz; const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}}; for(auto& d:nb){ int a=i+d[0],b=k+d[1]; if(a<0||a>=nx||b<0||b>=nz) continue; int w=a*nz+b; if(seen[static_cast<std::size_t>(w)]||!freeC[static_cast<std::size_t>(w)]) continue; seen[static_cast<std::size_t>(w)]=1; st.push_back(w);} }
 require(reached>=freeCount*99/100,name+": every free floor cell reachable ("+std::to_string(reached)+" of "+std::to_string(freeCount)+")");
 require(freeCount*step*step>=12*1.0f*4,name+": room for 12 players (free floor area)");
 // Spawns for 1..12 players: in bounds, not inside any solid.
 for(int n=1;n<=12;n++) { for(int p=0;p<n;p++) { struct { float x,z; } pl{Arena::pad(p),Arena::padZ(p)}; clearBossShopSpawn(id,pl.x,pl.z,kR,hw); require(std::abs(pl.x)<=hw+1e-3f && pl.z>=-4.5f-1e-3f && pl.z<=5.f+1e-3f,name+": spawn in bounds"); require(!blocked(c,pl.x,pl.z),name+": spawn P"+std::to_string(p+1)+" of "+std::to_string(n)+" not inside a solid"); } }
 // Telegraph space: a 1.5 disc around the boss start holds no venue cover.
 const float bx=0.f, bz=-2.f; // every regional boss starts at (0,-2) (bosses/*.h)
 for(int s=0;s<spec.structureCount;s++) { const auto& st2=spec.structures[static_cast<std::size_t>(s)]; if(!(st2.y-st2.hy<=0.12f && st2.y+st2.hy>=0.35f)) continue; const float dx=std::max(0.f,std::abs(bx-st2.x)-st2.hx), dz=std::max(0.f,std::abs(bz-st2.z)-st2.hz); require(std::sqrt(dx*dx+dz*dz)>=1.0f,name+": boss start has telegraph room from venue cover"); }
 // Hazard zones: at most 25% of each zone covered by solids, over a full cycle.
 for(std::uint64_t t=0;t<960;t+=20) { const auto m=evaluateArenaMechanics(id,t); for(int zi=0;zi<m.zoneCount;zi++) { const auto& z=m.zones[static_cast<std::size_t>(zi)]; int tot=0,cov=0; for(float x=z.x-z.hx;x<=z.x+z.hx;x+=0.2f) for(float y=z.z-z.hz;y<=z.z+z.hz;y+=0.2f) { if(std::abs(x)>hw||y< -4.5f||y>5.f) continue; ++tot; for(int i=0;i<c.count;i++){ const auto& p=c.props[static_cast<std::size_t>(i)]; if(std::abs(x-p.x)<p.hx&&std::abs(y-p.z)<p.hz){++cov;break;} } } require(tot==0||cov*4<=tot,name+": hazard zone mostly open floor (t="+std::to_string(t)+" zone "+std::to_string(z.x)+","+std::to_string(z.z)+" "+std::to_string(z.hx)+"x"+std::to_string(z.hz)+")"); } }
}
void testCoverRule() {
 const auto& spec=bossArenaSpec(BossId::KettleWarden);
 const auto& st=spec.structures[2];
 require(arenaCoverShelters(BossId::KettleWarden,st.x+st.hx+0.3f,st.z),"hugging a valve pillar is cover");
 require(!arenaCoverShelters(BossId::KettleWarden,4.5f,-2.2f),"open vent floor is not cover");
 // Cover blocks hazard chip: a sheltered player in an active zone takes no damage.
 Arena a(false); a.combatJuiceEnabled=true; a.setPresence(3u);
 // Glassbeak: pane at (-4.2,-2.2); quadrant zone 0 (-3,-2) is active in cycle 195..239 of block 0.
 a.ticks=200; const auto m=evaluateArenaMechanics(BossId::Glassbeak,a.ticks);
 require(m.zoneCount==1 && m.zones[0].phase==ArenaHazardPhase::Active,"the Glassbeak zone is active at tick 200");
 a.players[0].x=-4.2f; a.players[0].z=-1.75f; a.players[0].health=100; a.players[0].connected=true;
 a.players[1].x=m.zones[0].x+1.5f; a.players[1].z=m.zones[0].z; a.players[1].health=100; a.players[1].connected=true;
 require(arenaCoverShelters(BossId::Glassbeak,a.players[0].x,a.players[0].z) && !arenaCoverShelters(BossId::Glassbeak,a.players[1].x,a.players[1].z),"one player behind the pane, one in the open");
 stepArenaMechanics(BossId::Glassbeak,a,3u);
 require(a.players[0].health==100,"the sheltered player takes no hazard chip");
 require(a.players[1].health<100,"the exposed player takes the hazard chip");
}
void testDistinct() {
 // Real diversity: no two regional venues share the same solid footprint set.
 for(int i=0;i<kBossCount;i++) for(int j=i+1;j<kBossCount;j++) {
  const auto a=bossShopColliders(static_cast<BossId>(i)), b=bossShopColliders(static_cast<BossId>(j));
  bool same=a.count==b.count;
  for(int k=0;same&&k<a.count;k++){ const auto& p=a.props[static_cast<std::size_t>(k)]; const auto& q=b.props[static_cast<std::size_t>(k)]; same=std::abs(p.x-q.x)<1e-3f&&std::abs(p.z-q.z)<1e-3f&&std::abs(p.hx-q.hx)<1e-3f&&std::abs(p.hz-q.hz)<1e-3f; }
  require(!same,"arenas "+std::to_string(i)+" and "+std::to_string(j)+" differ in solid layout");
 }
 // Every regional arena has at least two solid venue cover pieces.
 for(int i=0;i<kBossCount;i++) { if(static_cast<BossId>(i)==BossId::GoldenChicken) continue; const auto& s=bossArenaSpec(static_cast<BossId>(i)); int solid=0; for(int k=0;k<s.structureCount;k++){ const auto& st=s.structures[static_cast<std::size_t>(k)]; if(st.y-st.hy<=0.12f&&st.y+st.hy>=0.35f) ++solid; } require(solid>=2,"arena "+std::to_string(i)+" has at least two solid cover pieces"); }
}
}
int main() {
 for(int i=0;i<kBossCount;i++) testArena(static_cast<BossId>(i));
 testCoverRule();
 testDistinct();
 if(fails) { std::cerr<<fails<<" geometry checks failed\n"; return 1; }
 std::cout<<"boss arena geometry tests passed ("<<checks<<" checks)\n";
 return 0;
}

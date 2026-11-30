// Resident player bar tags vs the RESIDENT_BOSS vertex branch (graphics
// G1/G2a, hwval 0.1.54 test 9: the health fill never showed on device at
// any HP; the revive bar was missing from the revive frames too).
// The health, charge, and revive fills carry resident pose tags 17-19,
// and the vertex shader scales them by the bars uniform. The renderer R4
// branch for the resident Golden Chicken claimed every tag >= 7, so with
// bossresident on (the default) those fills took the boss transform and
// were drawn inside the boss instead of over the player. bossWanted() is
// a global switch (bossResident && residentActors && stream), so this hit
// every scene, not only Golden fights. The branch must claim the boss
// tags 7-16 only, and no resident player part may carry a tag in 7-16.
// Part 1 reads the shipped shader text in gfx.h: the CPU shader twins in
// actor_pose_tests and anime_breathing_tests copy only the non-boss
// branch, so they could not see the collision. The bar geometry itself
// is pinned by player_models_tests.
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "gameplay/actor_pose.h"
#include "gameplay/boss_resident.h"
#include "gameplay/models.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"player health bar assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;

// The repository root, from this file's own path: absolute under CMake,
// "tests\..." relative to the root when the run-*.cmd batch compiles it.
std::string repoRoot() {
 std::string f=__FILE__;
 for(int up=0;up<2;up++) { const auto at=f.find_last_of("/\\"); f=at==std::string::npos?std::string():f.substr(0,at); }
 return f.empty()?std::string("."):f;
}
std::string readText(const std::string& path) {
 std::ifstream in(path,std::ios::binary);
 require(static_cast<bool>(in),"gfx.h opens from the repository root");
 std::stringstream ss; ss<<in.rdbuf();
 std::string s=ss.str(), out; out.reserve(s.size());
 for(char c:s) if(c!='\r') out+=c;
 return out;
}

// Evaluates a guard made only of tag comparisons joined by &&
// (for example "tag>=7&&tag<=16") for one tag value. Anything else
// fails the suite, so a reshaped guard is re-read by a person rather
// than silently passing.
bool guardHolds(const std::string& guard,int tag) {
 std::string g; for(char c:guard) if(!std::isspace(static_cast<unsigned char>(c))) g+=c;
 bool all=true; std::size_t at=0;
 while(at<g.size()) {
  require(g.compare(at,3,"tag")==0,"the boss guard is a conjunction of tag comparisons");
  at+=3;
  std::string op; while(at<g.size() && (g[at]=='<'||g[at]=='>'||g[at]=='='||g[at]=='!')) op+=g[at++];
  std::size_t end=at; while(end<g.size() && std::isdigit(static_cast<unsigned char>(g[end]))) ++end;
  require(end>at,"each boss guard comparison has a number");
  const int n=std::stoi(g.substr(at,end-at)); at=end;
  bool ok=false;
  if(op==">=") ok=tag>=n; else if(op=="<=") ok=tag<=n; else if(op==">") ok=tag>n; else if(op=="<") ok=tag<n; else if(op=="==") ok=tag==n; else if(op=="!=") ok=tag!=n;
  else require(false,"the boss guard uses a known comparison");
  all=all&&ok;
  if(at<g.size()) { require(g.compare(at,2,"&&")==0,"boss guard comparisons are joined by &&"); at+=2; }
 }
 return all;
}

Player player(int health) {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=3.5f; p.health=health; p.facingX=0; p.facingZ=-1; return p;
}
} // namespace

int main() {
 // --- (1) The shipped vertex shader routes tags 17-19 to the bars. ---
 {
  const std::string gfx=readText(repoRoot()+"/app/src/main/cpp/gfx.h");
  const std::string marker="#ifdef RESIDENT_BOSS\n if(";
  const auto at=gfx.find(marker);
  require(at!=std::string::npos,"gfx.h has the RESIDENT_BOSS pose branch");
  require(gfx.find(marker,at+1)==std::string::npos,"gfx.h has exactly one RESIDENT_BOSS pose branch");
  const auto open=at+marker.size();
  int depth=1; std::size_t close=open;
  for(;close<gfx.size() && depth>0;++close) { if(gfx[close]=='(') ++depth; else if(gfx[close]==')') --depth; }
  require(depth==0,"the RESIDENT_BOSS guard closes");
  const std::string guard=gfx.substr(open,close-1-open);
  for(int tag=kBossTagRigid;tag<=kBossTagFlame+5;tag++) require(guardHolds(guard,tag),"the boss branch poses every boss tag (7 rigid .. 16 flame 5)");
  for(int tag=0;tag<kBossTagRigid;tag++) require(!guardHolds(guard,tag),"player tags 0-6 never take the boss branch");
  for(int tag=17;tag<=19;tag++) require(!guardHolds(guard,tag),"the resident bar tags 17-19 (health, charge, revive) never take the boss branch");
  // And the else branch still scales them, after the guard.
  const auto bars=gfx.find("if(tag==17) pos.x*=bars.x;",close);
  require(bars!=std::string::npos && gfx.find("else if(tag==18) pos.x*=bars.y;",bars)!=std::string::npos && gfx.find("else if(tag==19) pos.x*=bars.z;",bars)!=std::string::npos,"tags 17-19 scale the health, charge, and revive fills by the bars uniform");
 }

 // --- (2) No resident player part carries a boss tag (7-16). ---
 // Every slot, through the same tag derivation the GPU cache packs
 // (gfx.h actorTagForPart), in the states that add bar parts.
 for(int i=0;i<12;i++) {
  for(int state=0;state<5;state++) {
   Player p=player(state==1?20:state==4?0:100);
   if(state==2) { p.charging=true; p.chargeTime=.5f; }
   if(state==3) p.reviveTicks=45;
   const bool living=p.health>0;
   const Model m=buildPlayerModel(i,p,0,true,false,0,true);
   bool health=false, charge=false, revive=false;
   for(std::size_t pi=0;pi<m.parts.size();pi++) {
    const int tag=actorTagForPart(m.parts[pi],pi,living,usesAnimeFigure(i));
    require(tag>=0 && tag<=19,"resident player tags stay within the shader's 0-19 range");
    require(tag<kBossTagRigid || tag>kBossTagFlame+5,"no resident player part carries a boss tag (7-16)");
    health=health||tag==17; charge=charge||tag==18; revive=revive||tag==19;
   }
   if(living) require(health,"a living resident player carries its health fill as tag 17");
   if(state==2) require(charge,"a charging resident player carries its charge bar as tag 18");
   if(state==3) require(revive,"a reviving resident player carries its revive bar as tag 19");
  }
 }
 std::cout<<"player health bar tests: "<<checks<<" checks passed\n";
 return 0;
}

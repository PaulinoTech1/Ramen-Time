// Living Arena (docs/superpowers/specs/2026-11-18-living-arena-design.md):
// the Golden Chicken fight's props and arena changes. Pins the phase layouts,
// every player signature move, revive priority, interruption, the Chicken's
// telegraphed prop throw and its denial, burning stalls, save round trips
// (RTARENA 7 and the v6 migration), and run-to-run determinism.
#include <array>
#include <cmath>
#include <iostream>
#include <string>
#include "../gameplay/checkpoint.h"
#include "../gameplay/opening.h"
#include "../gameplay/arena_props_model.h"
#include "../gameplay/job_pool.h"
#include <cstring>
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; in[0].connected=true; return in; }
static Arena fight() { Arena a=makeOpeningFight(); a.setPresence(1); a.props.bossPropCooldown=100000; return a; }
// Keeps the Chicken calm and where the test wants it: grounded, approaching, never attacking.
static void hold(Arena& a,float x,float z) { a.boss.x=x; a.boss.z=z; a.boss.height=0; a.boss.state=BossState::Approach; a.boss.timer=999; a.boss.hitMask=0; }
static int find(const Arena& a,PropKind kind,PropState state=PropState::Idle) {
 for(int k=0;k<kArenaPropMax;++k) { const auto& p=a.props.props[static_cast<std::size_t>(k)]; if(p.kind==kind && p.state==state) return k; }
 return -1;
}
static int count(const Arena& a,PropState state) { int n=0; for(const auto& p:a.props.props) if(p.state==state) ++n; return n; }
// Stands player 0 next to a prop of this kind, facing the boss placed `bossGap` beyond it.
static int stageAt(Arena& a,PropKind kind,float bossGap) {
 const int k=find(a,kind); require(k>=0,"the prop exists in this phase");
 const auto& p=a.props.props[static_cast<std::size_t>(k)];
 auto& pl=a.players[0]; pl.x=p.x; pl.z=std::clamp(p.z+.5f,-4.5f,5.f);
 const float dir=pl.x>0?-1.f:1.f; pl.facingX=dir; pl.facingZ=0;
 hold(a,std::clamp(pl.x+dir*bossGap,-9.f,9.f),pl.z);
 return k;
}
// Presses Interact once and runs the move to its end, holding the Chicken in place.
static unsigned runMove(Arena& a,int k) {
 Inputs in=idle(); in[0].interact=true;
 const float bx=a.boss.x,bz=a.boss.z;
 unsigned seen=0;
 a.clearEvents(); a.step(in); seen|=a.players[0].events;
 require(a.props.moveProp[0]==k,"Interact in reach starts that prop's move");
 require((seen&kEventPropMove)!=0,"the move start is signalled (sound and rumble)");
 in[0].interact=false;
 for(int t=0;t<200 && (a.props.moveProp[0]>=0 || a.props.hitStop>0);++t) { hold(a,bx,bz); a.clearEvents(); a.step(in); seen|=a.players[0].events; }
 return seen;
}
int main() {
 { // The visible Market racks block the opening fight. RT-9 moved
  // the Golden racks to z=-2/-0.65/0.7 and the opening layout hides
  // the middle row, so z=0 is the authored gap; probe the z=0.7 lane.
  Arena a=fight();
  a.players[0].x=4.8f; a.players[0].z=0.7f;
  auto in=idle(); in[0].x=1.f;
  for(int t=0;t<12;++t) { hold(a,-8.f,-3.f); a.step(in); }
  require(a.players[0].x<5.1f,"opening fighter stops before Golden rack");
  require(a.nearSupply(a.players[0].x,a.players[0].z),"rack leaves nearby egg supply reachable");
  in[0].x=0.f; in[0].z=1.f;
  for(int t=0;t<30;++t) { hold(a,-8.f,-3.f); a.step(in); }
  require(a.players[0].z>1.f,"fighter can move around the rack");
 }
 { // Phase 1 layout on the first step: eight props, all grabbable.
  Arena a=fight(); a.step(idle());
  require(a.props.layoutPhase==1,"the Market is laid out for Phase 1");
  require(a.props.liveCount()==8 && count(a,PropState::Idle)==8,"eight intact props in Phase 1");
  for(PropKind k:{PropKind::Stockpot,PropKind::Awning,PropKind::SoyBarrel,PropKind::Lantern}) require(find(a,k)>=0,"each Phase 1 kind is present");
  require(find(a,PropKind::Debris)<0,"no debris before the Market is damaged");
  for(const auto& p:a.props.props) if(p.state==PropState::Idle) require(!a.nearSupply(p.x,p.z),"props never sit on egg supply piles");
 }
 { // Stockpot: heave, slam, splash. Damage, hit-stop, slow; the player is locked meanwhile.
  Arena a=fight(); a.step(idle());
  const int k=stageAt(a,PropKind::Stockpot,2.f);
  const int before=a.targetHealth; const float px=a.players[0].x,pz=a.players[0].z;
  Inputs in=idle(); in[0].interact=true; a.step(in);
  in[0].interact=false; in[0].x=1.f; in[0].fire=true; // walking and throwing are ignored mid-move
  bool sawStop=false; unsigned seen=0;
  for(int t=0;t<80;++t) { hold(a,a.boss.x,a.boss.z); a.clearEvents(); a.step(in); seen|=a.players[0].events; sawStop=sawStop||a.props.hitStop>0; if(a.props.moveProp[0]<0 && a.props.hitStop==0) break; }
  require(std::abs(a.players[0].x-px)<1e-5f && std::abs(a.players[0].z-pz)<1e-5f,"the player is rooted through the move");
  require(a.targetHealth==before-kPropMoves[0].damage,"the stockpot slam deals its damage");
  require(sawStop,"a prop hit freezes the fight (hit-stop)");
  require((seen&propImpactBit(PropKind::Stockpot))!=0,"the stockpot impact has its own event bit");
  require(a.props.bossSlowTicks>0,"the broth splash slows the Chicken");
  require(a.props.props[static_cast<std::size_t>(k)].state==PropState::Broken,"a used prop is gone for the fight");
 }
 { // Awning pins: the Chicken stands still while pinned.
  Arena a=fight(); a.step(idle());
  const int k=stageAt(a,PropKind::Awning,2.f);
  const int before=a.targetHealth; runMove(a,k);
  require(a.targetHealth==before-kPropMoves[1].damage,"the awning deals its damage");
  require(a.props.bossPinned(),"the awning pins the Chicken");
  const float bx=a.boss.x,bz=a.boss.z; a.boss.state=BossState::Approach; a.boss.timer=5;
  for(int t=0;t<10;++t) a.step(idle());
  require(a.boss.x==bx && a.boss.z==bz,"a pinned Chicken does not move");
 }
 { // Lantern sets the Chicken alight with the existing chili burn.
  Arena a=fight(); a.step(idle());
  const int k=stageAt(a,PropKind::Lantern,2.f);
  const unsigned seen=runMove(a,k);
  require(a.burnTicks>0,"the lantern swing burns the Chicken");
  require((seen&propImpactBit(PropKind::Lantern))!=0,"the lantern impact has its own event bit");
 }
 { // Soy barrel: kicked, it rolls along the facing and hits on contact.
  Arena a=fight(); a.step(idle());
  const int k=stageAt(a,PropKind::SoyBarrel,5.f);
  const int before=a.targetHealth; const float bx=a.boss.x;
  Inputs in=idle(); in[0].interact=true; a.step(in); in[0].interact=false;
  bool rolled=false;
  for(int t=0;t<120;++t) { a.boss.z=a.players[0].z; a.boss.height=0; a.boss.state=BossState::Approach; a.boss.timer=999; if(a.targetHealth==before) a.boss.x=bx; a.step(in); rolled=rolled||a.props.props[static_cast<std::size_t>(k)].state==PropState::Rolling; }
  require(rolled,"the kicked barrel rolls");
  require(a.targetHealth==before-kPropMoves[2].damage,"the rolling barrel hits the Chicken");
  require(a.props.props[static_cast<std::size_t>(k)].state==PropState::Broken,"the barrel breaks on the hit");
 }
 { // Out of reach, Interact does nothing; with a downed teammate near, Interact revives instead.
  Arena a=fight(); a.step(idle());
  a.players[0].x=0; a.players[0].z=4.8f; hold(a,0,-3);
  Inputs in=idle(); in[0].interact=true; a.step(in);
  require(a.props.moveProp[0]<0,"no prop in reach: no move");
  Arena b=fight(); b.setPresence(3); b.step(idle());
  stageAt(b,PropKind::Stockpot,4.f);
  b.players[1].x=b.players[0].x+.5f; b.players[1].z=b.players[0].z; b.players[1].health=0;
  Inputs in2=idle(); in2[1].connected=true; in2[0].interact=true; b.step(in2);
  require(b.props.moveProp[0]<0,"revive keeps Interact's priority over props");
 }
 { // Interrupted mid-move: the prop drops back, still usable.
  Arena a=fight(); a.step(idle());
  const int k=stageAt(a,PropKind::Stockpot,6.f);
  Inputs in=idle(); in[0].interact=true; a.step(in);
  a.cancelActions(0);
  require(a.props.moveProp[0]<0,"the move is cancelled");
  require(a.props.props[static_cast<std::size_t>(k)].state==PropState::Idle,"an interrupted prop is not lost");
  in[0].interact=false; a.step(in); in[0].interact=true; a.step(in);
  require(a.props.moveProp[0]==k,"the prop can be used again");
 }
 { // The Chicken's prop throw: telegraphed reach, marked landing, damage only inside the mark.
  Arena a=fight(); a.step(idle());
  const int k=find(a,PropKind::Stockpot);
  const ArenaProp prop=a.props.props[static_cast<std::size_t>(k)];
  const float sideX=prop.x+(prop.x>0?-2.f:2.f);
  hold(a,prop.x,prop.z-2.f); a.players[0].x=sideX; a.players[0].z=prop.z-1.f;
  a.props.bossPropCooldown=0; const int hp=a.players[0].health;
  int reachTicks=0; float tx=0,tz=0;
  for(int t=0;t<400 && a.props.props[static_cast<std::size_t>(k)].state!=PropState::Broken;++t) {
   const auto& now=a.props.props[static_cast<std::size_t>(k)];
   if(now.state==PropState::BossReach) { ++reachTicks; tx=now.tx; tz=now.tz; }
   a.boss.state=BossState::Approach; a.boss.timer=999;
   a.step(idle());
  }
  require(reachTicks>=kBossReachTicks-1,"the reach is a full, readable telegraph");
  require(std::abs(tx-sideX)<.01f && std::abs(tz-(prop.z-1.f))<.01f,"the landing zone is marked on the target");
  require(a.players[0].health<hp,"standing in the marked zone hurts");
  Arena d=fight(); d.step(idle()); // stepping out of the mark: no damage
  hold(d,prop.x,prop.z-2.f); d.players[0].x=sideX; d.players[0].z=prop.z-1.f; d.props.bossPropCooldown=0;
  for(int t=0;t<kBossReachTicks+2;++t) { d.boss.state=BossState::Approach; d.boss.timer=999; d.step(idle()); }
  Inputs walk=idle(); walk[0].z=1.f;
  for(int t=0;t<kBossFlightTicks+5;++t) { d.boss.state=BossState::Approach; d.boss.timer=999; d.step(walk); }
  require(d.players[0].health==100,"stepping out of the mark avoids the throw");
 }
 { // Denial: grabbing the prop the Chicken reaches for makes the reach whiff.
  Arena a=fight(); a.step(idle());
  const int k=find(a,PropKind::SoyBarrel);
  const ArenaProp prop=a.props.props[static_cast<std::size_t>(k)];
  hold(a,prop.x+(prop.x>0?-1.f:1.f),prop.z); a.players[0].x=prop.x; a.players[0].z=prop.z+.6f; a.props.bossPropCooldown=0; // nearer the barrel than the lantern
  for(int t=0;t<5;++t) { a.boss.state=BossState::Approach; a.boss.timer=999; a.step(idle()); }
  require(a.props.props[static_cast<std::size_t>(k)].state==PropState::BossReach,"the Chicken reaches for the barrel");
  Inputs in=idle(); in[0].interact=true; a.step(in);
  require(a.props.bossProp<0,"the reach is denied");
  require(a.props.moveProp[0]==k,"the player has the barrel");
  require(a.props.bossPropCooldown>0,"a denied reach costs the Chicken its cooldown");
 }
 { // Phase 2: the Market collapses into burning stalls that block and burn; Phase 3 tears them loose.
  Arena a=fight(); a.step(idle());
  a.boss.phase=2; a.step(idle());
  require(a.props.layoutPhase==2,"the Market is reshaped for Phase 2");
  const int burning=count(a,PropState::Burning);
  require(burning>=4,"stalls collapse into burning debris");
  require(find(a,PropKind::Debris)>=0,"debris appears in the scorched Market");
  int b=-1; for(int k=0;k<kArenaPropMax;++k) if(a.props.props[static_cast<std::size_t>(k)].state==PropState::Burning) { b=k; break; }
  const ArenaProp stall=a.props.props[static_cast<std::size_t>(b)];
  a.players[0].x=stall.x; a.players[0].z=stall.z+.3f; a.players[0].health=100; a.hazardCooldown[0]=0; hold(a,-9,-4);
  a.step(idle());
  const float dx=a.players[0].x-stall.x,dz=a.players[0].z-stall.z;
  require(dx*dx+dz*dz>=kBurningRadius*kBurningRadius-1e-3f,"a burning stall is solid");
  require(a.players[0].health<100,"leaning on a burning stall burns");
  a.boss.phase=3; a.step(idle());
  require(a.props.layoutPhase==3 && count(a,PropState::Burning)==0,"Phase 3: no stall is still burning");
  int debris=0; for(const auto& p:a.props.props) if(p.kind==PropKind::Debris && p.state==PropState::Idle) ++debris;
  require(debris>=burning+3,"the wreckage becomes grabbable debris, plus scattered pieces");
 }
 { // Debris: flipped and launched, it hits even an airborne Chicken.
  Arena a=fight(); a.step(idle()); a.boss.phase=3; a.step(idle());
  const int k=stageAt(a,PropKind::Debris,4.f);
  const int before=a.targetHealth;
  Inputs in=idle(); in[0].interact=true; a.step(in); in[0].interact=false;
  const float bx=a.boss.x;
  for(int t=0;t<120 && a.targetHealth==before;++t) { a.boss.state=BossState::Approach; a.boss.timer=999; a.boss.height=1.5f; a.boss.x=bx; a.boss.z=a.players[0].z; a.step(in); }
  require(a.targetHealth==before-kPropMoves[4].damage,"launched debris hits");
  require(a.props.props[static_cast<std::size_t>(k)].state==PropState::Broken,"the debris is spent");
 }
 { // Saves: RTARENA 7 round trip mid-move; a v6 save loads and lays out the arena on the next step.
  Arena a=fight(); a.step(idle());
  stageAt(a,PropKind::Lantern,6.f);
  Inputs in=idle(); in[0].interact=true; a.step(in); a.step(in);
  const std::string text=saveArenaState(a);
  require(text.rfind("RTARENA 7 ",0)==0,"arena saves are version 7");
  Arena b; require(loadArenaState(text,b),"a mid-move save loads");
  require(saveArenaState(b)==text,"the props round-trip exactly");
  require(b.props.moveProp[0]==a.props.moveProp[0] && b.props.moveTicks[0]==a.props.moveTicks[0],"the running move is restored");
  Arena old=fight(); old.step(idle());
  StateWriter w; w.version=6; Arena copy=old; fields(w,copy); const auto payload=w.stream.str();
  const std::string v6="RTARENA 6 "+std::to_string(stateHash(payload))+"\n"+payload;
  Arena m; require(loadArenaState(v6,m),"a v6 save still loads");
  require(m.props.layoutPhase==0,"a v6 save carries no props");
  m.setPresence(1); m.step(idle());
  require(m.props.layoutPhase==m.boss.phase && m.props.liveCount()>0,"the migrated fight lays out its props on the next step");
  Arena c=a; c.props.props[0].kind=static_cast<PropKind>(9);
  require(!validState(c),"an unknown prop kind is rejected");
 }
 { // Presentation: every visible prop builds a finite model in every state, and the
   // JobPool build (one slot per prop) is byte-identical to the serial build.
  Arena a=fight(); a.step(idle()); a.boss.phase=2; a.step(idle());
  const int k=stageAt(a,PropKind::Debris,4.f); (void)k;
  Inputs in=idle(); in[0].interact=true; a.step(in); a.step(in); // a move in progress
  a.props.props[15]=ArenaProp{PropKind::Stockpot,PropState::BossReach,1.f,1.f,0,0,2.f,2.f,10,-1};
  a.props.props[14]=ArenaProp{PropKind::SoyBarrel,PropState::BossFlight,1.f,1.f,0,0,2.f,2.f,10,-1};
  a.props.props[13]=ArenaProp{PropKind::SoyBarrel,PropState::Rolling,0.f,0.f,.2f,0,0,0,10,0};
  a.props.props[12]=ArenaProp{PropKind::Debris,PropState::Flying,0.f,0.f,0,.28f,0,0,10,0};
  std::array<PropPose,kArenaPropMax> poseS{},poseP{}; std::array<Model,kArenaPropMax> modelS{},modelP{};
  for(int i=0;i<kArenaPropMax;++i) buildPropSlot(a,i,poseS[static_cast<std::size_t>(i)],modelS[static_cast<std::size_t>(i)]);
  JobPool pool(3); pool.parallelFor(kArenaPropMax,[&](int i){ buildPropSlot(a,i,poseP[static_cast<std::size_t>(i)],modelP[static_cast<std::size_t>(i)]); });
  bool finite=true,same=true,visibleHasParts=true; int visible=0;
  for(int i=0;i<kArenaPropMax;++i) {
   const auto& m=modelS[static_cast<std::size_t>(i)];
   if(poseS[static_cast<std::size_t>(i)].visible) { ++visible; visibleHasParts=visibleHasParts && !m.parts.empty(); }
   else visibleHasParts=visibleHasParts && m.parts.empty();
   for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) finite=finite && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) && std::abs(v.x)<20 && v.y>-3 && v.y<8;
   const auto& q=modelP[static_cast<std::size_t>(i)];
   same=same && m.parts.size()==q.parts.size();
   for(std::size_t j=0;same && j<m.parts.size();++j) same=m.parts[j].mesh.vertices.size()==q.parts[j].mesh.vertices.size() && (m.parts[j].mesh.vertices.empty() || std::memcmp(m.parts[j].mesh.vertices.data(),q.parts[j].mesh.vertices.data(),m.parts[j].mesh.vertices.size()*sizeof(MeshVertex))==0);
  }
  require(visible>=10,"the scorched Market draws its props, the move, the throw and the launched props");
  require(visibleHasParts,"visible props have models; broken props draw nothing");
  require(finite,"every prop vertex is finite and inside the arena");
  require(same,"the parallel prop build matches the serial build");
 }
 { // The "usable" cues: the wake-up wave runs left to right, every unused prop
   // gleams on its own beat, the invitation grows from twice reach to reach, and
   // none of it touches the fight (a cued build leaves the arena unchanged).
  Arena a=fight(); a.step(idle());
  int left=-1,right=-1;
  for(int k=0;k<kArenaPropMax;++k) { const auto& p=a.props.props[static_cast<std::size_t>(k)]; if(p.state!=PropState::Idle) continue;
   if(left<0 || p.x<a.props.props[static_cast<std::size_t>(left)].x) left=k; if(right<0 || p.x>a.props.props[static_cast<std::size_t>(right)].x) right=k; }
  require(left>=0 && right>=0 && left!=right,"the Market has props to wake");
  require(propCue(a,left,0).wake==0.f && propCue(a,right,0).wake<0.f,"the wave starts at the leftmost prop");
  require(propCue(a,left,10).hop>0.f && propCue(a,left,10).gold>0.f,"a waking prop hops and flashes gold");
  require(propCue(a,right,kPropWakeStagger*(kArenaPropMax-1)+kPropWakeTicks).wake<0.f,"the wave is over for every prop by its span");
  require(propCue(a,left,-1).wake<0.f,"no wave without a layout change");
  std::array<bool,kArenaPropMax> gleamed{};
  for(int t=0;t<kPropGleamPeriod;++t) { Arena g=a; g.ticks=a.ticks+t; for(int k=0;k<kArenaPropMax;++k) if(propCue(g,k,-1).gleam>0.f) gleamed[static_cast<std::size_t>(k)]=true; }
  bool allGleam=true; for(int k=0;k<kArenaPropMax;++k) if(a.props.props[static_cast<std::size_t>(k)].state==PropState::Idle) allGleam=allGleam && gleamed[static_cast<std::size_t>(k)];
  require(allGleam,"every unused prop gleams within one period");
  Arena n=a; const auto& pr=n.props.props[static_cast<std::size_t>(left)]; const float reach=kPropMoves[static_cast<std::size_t>(pr.kind)].reach;
  for(auto& p:n.players) if(p.present) { p.x=100; p.z=100; }
  n.players[0].x=pr.x+reach*2.5f; n.players[0].z=pr.z; require(propCue(n,left,-1).invite==0.f,"no invitation from across the arena");
  n.players[0].x=pr.x+reach*1.5f; const auto mid=propCue(n,left,-1); require(mid.invite>0.f && mid.invite<1.f && mid.leanX>.9f,"the invitation grows and the prop leans toward the player");
  n.players[0].x=pr.x+reach*.5f; require(propCue(n,left,-1).invite==1.f,"in reach the invitation is full (the gold prompt takes over)");
  Arena spent=n; spent.props.props[static_cast<std::size_t>(left)].state=PropState::Burning; require(propCue(spent,left,0).gold==0.f && propCue(spent,left,-1).invite==0.f,"burning props never cue");
  Arena reach2=n; reach2.props.props[static_cast<std::size_t>(left)].state=PropState::BossReach; require(propCue(reach2,left,0).gold==0.f,"the Chicken's red reach is never tinted gold");
  const auto before=saveArenaState(n); PropPose pose; Model m; for(int k=0;k<kArenaPropMax;++k) buildPropSlot(n,k,pose,m,5); require(saveArenaState(n)==before,"cues are presentation only");
 }
 { // Determinism: the same inputs give the same fight, props included.
  auto run=[]{ Arena a=fight(); a.props.bossPropCooldown=kBossPropFirstCooldown; for(int t=0;t<1500;++t) { Inputs in=idle(); in[0].x=std::sin(t*.02f); in[0].z=std::cos(t*.017f); in[0].interact=(t/40)%2==0; in[0].fire=t%25==0; a.step(in); } return saveArenaState(a); };
  require(run()==run(),"two runs of the same fight are identical");
 }
 std::cout<<"arena_props: "<<checks<<" checks passed\n";
}

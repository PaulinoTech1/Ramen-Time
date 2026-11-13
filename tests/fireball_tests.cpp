#include "gameplay/checkpoint.h"
#include <cstdio>
#include <cstdlib>
using namespace ramen;
static int checks;
static void check(bool ok) { ++checks; if(!ok) { std::fprintf(stderr,"FAIL fireball check %d\n",checks); std::exit(1); } }
int main() {
 std::array<CombatantView,12> p{}; p[0]={1,-2,true,false,100}; p[1]={9,-2,true,false,100};
 GoldenChicken b; int near=0,far=0;
 for(int i=0;i<10000;i++) { int t=b.fireTarget(p); check(t==0 || t==1); t==0?++near:++far; }
 check(near>far*3 && far>500);
 b.launchFireball(p); auto& f=b.fireballs[0]; const int target=f.target; check(f.active);
 p[target].z=3;
 for(int i=0;i<19;i++) b.stepFireballs(p);
 check(f.turns==0 && f.target==target);
 b.stepFireballs(p); check(f.turns==1);
 p[target].z=-3;
 for(int i=0;i<20;i++) b.stepFireballs(p);
 check(f.turns==2 && f.target==target);
 const float vx=f.vx,vz=f.vz; p[target].x=-9;
 for(int i=0;i<20;i++) b.stepFireballs(p);
 check(f.turns==2 && f.vx==vx && f.vz==vz);
 GoldenChicken lost; lost.launchFireball(p); int original=lost.fireballs[0].target;
 p[original].active=false;
 for(int i=0;i<40;i++) lost.stepFireballs(p);
 check(lost.fireballs[0].target==original && lost.fireballs[0].turns==2);
 for(int i=0;i<120;i++) lost.stepFireballs(p);
 check(!lost.fireballs[0].active);
 p[0].active=true; b.fireballs={}; b.launchFireball(p); b.beginTransition(2);
 check(!b.fireballs[0].active);
 Arena a; a.combat=true; a.wideArena=true; a.boss.state=BossState::Approach;
 a.boss.launchFireball(p); a.boss.stepFireballs(p); Arena restored;
 check(loadArenaState(saveArenaState(a),restored));
 check(restored.boss.fireballs[0].active && restored.boss.fireballs[0].target==a.boss.fireballs[0].target && restored.boss.fireballs[0].life==a.boss.fireballs[0].life);
 a.boss.fireballs[0].turns=3; check(!validState(a));
 a.boss.fireballs={}; a.boss.phase=2; a.boss.state=BossState::Execute; a.boss.attack=BossAttack::BlackHole;
 a.boss.blackHoleActive=true; a.boss.blackHoleX=8;
 a.boss.hazardActive[0]=a.boss.hazardPoison[0]=true; a.boss.hazardTimer[0]=100;
 check(loadArenaState(saveArenaState(a),restored));
 check(restored.boss.blackHoleActive && restored.boss.blackHoleX==8 && restored.boss.hazardPoison[0]);
 std::printf("%d fireball/save checks passed\n",checks);
}

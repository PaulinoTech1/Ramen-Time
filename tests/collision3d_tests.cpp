#include "gameplay/arena.h"
#include <cstdlib>
#include <iostream>
#include <limits>
void require(bool value,int line) { if(!value) { std::cerr<<"3D collision assertion at "<<line<<"\n"; std::exit(1); } }
#define REQUIRE(value) require(value,__LINE__)
int main() {
 using ramen::hitsChicken3D; using ramen::sweptBox3D;
 REQUIRE(hitsChicken3D({0,1,4},{0,1,-4},0,0,0)); // High-speed crossing, neither endpoint inside.
 REQUIRE(!hitsChicken3D({0,1,4},{0,1,-4},0,0,2.2f)); // Same XZ, below flying boss.
 REQUIRE(hitsChicken3D({0,3.2f,4},{0,3.2f,-4},0,0,2.2f));
 REQUIRE(!hitsChicken3D({0,5,4},{0,5,-4},0,0,0));
 REQUIRE(hitsChicken3D({0,2.3f,1},{0,2.3f,0},0,0,0)); // Head above body.
 REQUIRE(!hitsChicken3D({1,2.3f,1},{1,2.3f,0},0,0,0)); // Not a giant enclosing hurt box.
 REQUIRE(hitsChicken3D({0,4,0},{0,-1,0},0,0,0)); // Vertical sweep.
 REQUIRE(hitsChicken3D({0,1,0},{0,1,0},0,0,0));
 REQUIRE(!hitsChicken3D({2,1,0},{2,1,0},0,0,0));
 REQUIRE(sweptBox3D({1.1f,0,0},{1.1f,0,0},{.1f,.1f,.1f},{-1,-1,-1},{1,1,1}));
 REQUIRE(!hitsChicken3D({std::numeric_limits<float>::quiet_NaN(),1,0},{0,1,0},0,0,0));
 ramen::ArenaEgg arc; arc.targetHeight=3.1f; arc.travelTime=.5f;
 REQUIRE(std::abs(arc.heightAt(0)-.65f)<.0001f && std::abs(arc.heightAt(.5f)-3.1f)<.0001f);
 REQUIRE(arc.heightAt(2)<0); // Gravity, not permanent upward visual interpolation.
 std::array<ramen::Input,12> input{}; input[0].connected=true;
 ramen::Arena low(true); low.setPresence(1); low.boss.height=2.2f;
 low.boss.state=ramen::BossState::Flight; low.boss.timer=10000; low.boss.flightX=low.boss.x; low.boss.flightZ=low.boss.z;
 low.eggs[0]={0,low.boss.z+1,0,-120,0,0,true,10};
 low.step(input); REQUIRE(low.targetHealth==600);
 ramen::Arena high=low; high.eggs[0]={0,high.boss.z+1,0,-120,.5f,0,true,10}; high.eggs[0].targetHeight=3.1f; high.eggs[0].travelTime=.5f;
 high.step(input); REQUIRE(high.targetHealth==590 && !high.eggs[0].active && (high.players[0].events&4)!=0);
 high.step(input); REQUIRE(high.targetHealth==590); // Only one damage application.
 ramen::Arena ground; ground.eggs[0]={7,5,0,0,1.5f,0,true,10}; ground.step(input); REQUIRE(!ground.eggs[0].active);
 std::cout<<"3D eggs: swept crossing/vertical/stationary/tangent, height miss/hit, head-only volume, NaN rejection, gravity/endpoints, live airborne damage-once and ground retirement PASS\n";
}
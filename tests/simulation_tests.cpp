#include "gameplay/simulation.h"
#include <cstdlib>
#include <iostream>
void require(bool ok) { if(!ok) std::abort(); }
int main() {
 ramen::Simulation s;
 s.step(0,0,false); require(s.inventory==1);
 s.step(0,0,true); require(s.inventory==0);
 for(int i=0;i<60;++i) s.step(0,0,false);
 require(s.health==90);
 for(int i=0;i<1000;++i) s.step(1,1,false);
 require(s.x<=7 && s.z<=5);
 ramen::Simulation a,b;
 for(int i=0;i<300;++i) { a.step(.2f,-.1f,i%60==0); b.step(.2f,-.1f,i%60==0); }
 require(a.x==b.x && a.health==b.health && a.inventory==b.inventory);
 std::cout << "simulation tests passed\n";
}

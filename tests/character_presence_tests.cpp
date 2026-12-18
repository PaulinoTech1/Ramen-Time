// Character sheet presence (2026-12-18): the pause Character sheet
// listed all twelve slots, so a solo player scrolled past eleven
// level-1 strangers. It now lists only the players in the game; a
// mask of 0 (no one reported) or the default shows every slot.
#include <iostream>
#include <string>
#include "gameplay/session.h"
#include "gameplay/pause_menu.h"
using namespace ramen;
static int failures=0, checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static bool contains(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
static const char* kNames[12]={"June","Theo","Wren","Sol","Noor","Pax","Ember","Nori","Ciel","Lou","Inez","Reed"};
static std::string head(int p) { return "P"+std::to_string(p+1)+" "+kNames[p]+" | Lv "; }
int main() {
 Session s;
 for(auto& l:s.loadouts) l=startingLoadout();
 // Every mask: exactly the present players' blocks, in slot order.
 for(unsigned mask=1;mask<4096;mask+=37) for(int known=0;known<2;known++) {
  const auto t=characterText(s.levels,s.loadouts,s.mastery,known!=0,mask);
  std::size_t last=0; bool ordered=true;
  for(int p=0;p<12;p++) {
   const bool present=(mask&(1u<<p))!=0;
   const auto at=t.find(head(p));
   require(present==(at!=std::string::npos),"mask "+std::to_string(mask)+": P"+std::to_string(p+1)+(present?" listed":" hidden"));
   if(present && at!=std::string::npos) { if(at<last) ordered=false; last=at; }
  }
  require(ordered,"mask "+std::to_string(mask)+": blocks stay in slot order");
  require(contains(t,"CHARACTER\n"),"the sheet keeps its title");
  require(known==0 || contains(t,"Attributes per point:"),"the attribute legend stays once the Builder is known");
 }
 // Solo: one block, and P1's lines match the full sheet's P1 lines.
 const auto solo=characterText(s.levels,s.loadouts,s.mastery,true,1u);
 const auto all=characterText(s.levels,s.loadouts,s.mastery,true);
 require(!contains(solo,"Theo") && !contains(solo,"Reed"),"solo sheet names no other slot");
 const auto p1=[&](const std::string& t){ const auto a=t.find(head(0)); const auto b=t.find(head(1)); return t.substr(a,b==std::string::npos?std::string::npos:b-a); };
 require(p1(solo)==p1(all),"the solo block reads the same as P1's block on the full sheet");
 // Default and mask 0 show every slot (older callers unchanged).
 const auto zero=characterText(s.levels,s.loadouts,s.mastery,true,0u);
 require(zero==all,"mask 0 shows every slot");
 for(int p=0;p<12;p++) require(contains(all,head(p)),"the default sheet lists P"+std::to_string(p+1));
 // Bits past slot 12 are ignored.
 require(characterText(s.levels,s.loadouts,s.mastery,true,1u|(1u<<20))==solo,"high bits are ignored");
 // Absent players keep their progress: P3 levels up while away and
 // shows the new level on rejoining.
 s.levels[2].level=7;
 require(!contains(characterText(s.levels,s.loadouts,s.mastery,true,1u),"Wren"),"P3 absent: hidden");
 require(contains(characterText(s.levels,s.loadouts,s.mastery,true,5u),"P3 Wren | Lv 7"),"P3 rejoins: level 7 shows");
 // A solo sheet is short: well under a phone screen of lines.
 int lines=0; for(char c:solo) if(c=='\n') ++lines;
 require(lines<=12,"the solo sheet is at most 12 lines (measured "+std::to_string(lines)+")");
 std::cout<<"character_presence: "<<(checks-failures)<<"/"<<checks<<(failures==0?" PASS\n":" FAIL\n");
 return failures==0?0:1;
}

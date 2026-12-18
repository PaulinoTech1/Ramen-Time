// Technique level notice (2026-12-18): Pressure Extraction (The Perfect
// Pressure quest, min level 5) and Double Soup (all 18 shops, min level
// 20) can be owned before their level. Confirm on one said only "not
// owned or below the level"; it now names the level the technique needs
// and the player's level, ahead of any slot refusal, in the panel and
// in the spoken builder line.
#include <iostream>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
using namespace ramen;
static int failures=0, checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static bool contains(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
static int techIndex(const char* id) { for(int i=0;i<static_cast<int>(kTechniques.size());i++) if(std::string(kTechniques[static_cast<std::size_t>(i)].id)==id) return i; return -1; }
int main() {
 Session s;
 auto& b=s.builder; b.openBuilder(); b.section[0]=2;
 auto& l=s.loadouts[0]; l=startingLoadout();
 auto& lv=s.levels[0]; lv.level=3;
 const auto text=[&](){ return bowlBuilderText(b,s.levels,s.loadouts,1,&s.mastery); };
 const int pe=techIndex("pressure_extraction"), ds=techIndex("double_soup_tech"), tr=techIndex("tare_reduction");
 require(pe>=0 && ds>=0 && tr>=0,"technique ids exist");
 grantTechnique(l,"pressure_extraction");
 b.select(0,pe,lv,l);
 require(b.notice[0]==2,"Pressure Extraction below level 5 is refused");
 auto t=text();
 require(contains(t,"| Cannot equip yet: Pressure Extraction needs level 5 (you are level 3)"),"the refusal names the level: "+t);
 require(!contains(t,"not owned or below the level"),"the generic line is gone: "+t);
 const auto v=voiceBuilderText(s,1);
 require(contains(v,playerLabel(0)+": Cannot equip yet: Pressure Extraction needs level 5 (you are level 3)"),"the spoken line says the same: "+v);
 // The cursor moving on does not change what the notice is about.
 b.cursor[0]=0;
 t=text();
 require(contains(t,"Pressure Extraction needs level 5"),"the notice stays about the refused technique: "+t);
 // Both slots full: the level refusal comes first, not "No free slot".
 grantTechnique(l,"tare_reduction");
 b.select(0,tr,lv,l);
 require(b.notice[0]==1,"Tare Reduction fills the second slot");
 b.select(0,pe,lv,l);
 require(b.notice[0]==2,"full slots and below level: the level refusal wins");
 t=text();
 require(contains(t,"Pressure Extraction needs level 5 (you are level 3)") && !contains(t,"No free slot"),"no wrong way out: "+t);
 // Double Soup names level 20.
 grantTechnique(l,"double_soup_tech");
 b.select(0,ds,lv,l);
 t=text();
 require(b.notice[0]==2 && contains(t,"Double Soup needs level 20 (you are level 3)"),"Double Soup names level 20: "+t);
 // At the level, it equips (after freeing a slot).
 lv.level=5;
 b.select(0,tr,lv,l);
 require(b.notice[0]==3,"Tare Reduction comes off");
 b.select(0,pe,lv,l);
 require(b.notice[0]==1,"at level 5 Pressure Extraction equips");
 t=text();
 require(contains(t,"| Equipped") && !contains(t,"Cannot equip"),"equipped line: "+t);
 // Full slots at the level still read the slot refusal.
 b.select(0,tr,lv,l);
 require(b.notice[0]==4,"full slots at the level: No free slot");
 require(contains(text(),"No free slot: Confirm an equipped technique to take it off"),"slot refusal unchanged");
 // An unowned item or a non-technique refusal keeps the generic line.
 b.notice[0]=2; b.noticeItem[0]=techIndex("wok_hei");
 t=text();
 require(contains(t,"| Cannot equip (not owned or below the level)"),"unowned technique keeps the generic line: "+t);
 b.section[0]=1; b.notice[0]=2; b.noticeItem[0]=pe;
 t=text();
 require(contains(t,"| Cannot equip (not owned or below the level)"),"ingredients section keeps the generic line: "+t);
 const auto v2=voiceBuilderText(s,1);
 require(contains(v2,playerLabel(0)+": Cannot equip (not owned or below the level)"),"voice keeps the generic line: "+v2);
 // Two players: each reads their own level.
 s.levels[1].level=2; s.loadouts[1]=startingLoadout(); grantTechnique(s.loadouts[1],"pressure_extraction");
 b.section[1]=2; b.select(1,pe,s.levels[1],s.loadouts[1]);
 t=bowlBuilderText(b,s.levels,s.loadouts,3,&s.mastery);
 require(contains(t,playerLabel(1)+" ") && contains(t,"needs level 5 (you are level 2)"),"P2 reads their own level: "+t);
 std::cout<<(checks-failures)<<"/"<<checks<<" PASS\n";
 return failures?1:0;
}

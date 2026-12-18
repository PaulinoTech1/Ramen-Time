// Bowl leads (2026-12-18): the Bowl Builder's Bowl section counts the
// bowls a player owns out of all of them and names the next bowl with
// its slots, capacity and source. A quest names itself only once the
// journal has it; the Master Chef Bowl (a level grant) is never a lead;
// no boss is ever named.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0, checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static bool contains(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
static std::string bowlLine(const std::string& text) {
 const auto at=text.find(playerLabel(0)+" | Bowl: ");
 if(at==std::string::npos) return "";
 return text.substr(at,text.find('\n',at)-at);
}
int main() {
 Session s;
 s.builder.open=true; s.builder.section[0]=0; s.builder.cursor[0]=0;
 auto& l=s.loadouts[0];
 l=startingLoadout();
 const auto line=[&](){ return bowlLine(bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,1u,&s.quests)); };
 const std::string total="/"+std::to_string(kBowls.size())+" bowls";
 // A fresh loadout: only the ceramic bowl, and the next is the first win's.
 auto t=line();
 require(contains(t,"| 1"+total+" | Next bowl: Reinforced Street Bowl (3 slots, capacity 5): win a boss fight"),"a fresh loadout names the first win's bowl: "+t);
 // With no quest in the journal, the next quest bowl names no quest.
 grantBowl(l,"reinforced_street");
 t=line();
 require(contains(t,"| 2"+total+" | Next bowl: Artisan Ramen Bowl (4 slots, capacity 7): reward of a story quest you have not found yet"),"an undiscovered quest's bowl names no quest: "+t);
 for(int q=0;q<kQuestCount;q++) { const auto* r=questRecord(q); if(r!=nullptr && r->title!=nullptr) require(!contains(t,r->title),std::string("no quest title before discovery: ")+r->title); }
 // A quest in the journal wins over a smaller bowl whose quest is not.
 s.quests.discover(23);
 t=line();
 require(contains(t,"| Next bowl: Imperial Ramen Bowl (7 slots, capacity 14): reward of The Last Bowl of Worcester, in the quest journal"),"a discovered quest's bowl leads: "+t);
 // Two discovered: the smaller bowl first.
 s.quests.discover(8);
 t=line();
 require(contains(t,"| Next bowl: Artisan Ramen Bowl (4 slots, capacity 7): reward of The Stolen Broth, in the quest journal"),"the smaller discovered bowl leads: "+t);
 // The Master Chef Bowl is a level grant: never a lead.
 for(const char* id:{"artisan","forged_iron","imperial"}) grantBowl(l,id);
 t=line();
 require(!contains(t,"Master Chef") && contains(t,"| Next bowl: Legendary Worcester Bowl (8 slots, capacity 17): finish every story quest"),"the level-granted bowl is skipped: "+t);
 grantBowl(l,"legendary_worcester");
 t=line();
 require(contains(t,"| 6"+total) && !contains(t,"Next bowl"),"only the level-granted bowl left: no lead: "+t);
 grantBowl(l,"master_chef");
 t=line();
 require(contains(t,"| 7"+total) && !contains(t,"Next bowl"),"every bowl owned: the count alone: "+t);
 // Without a quest log the lead never names a quest.
 l=startingLoadout(); grantBowl(l,"reinforced_street");
 require(contains(bowlLead(l,nullptr),"a story quest you have not found yet"),"no log: no quest named");
 // The lead's quest is the quest whose completion grants that bowl.
 for(int q=0;q<kQuestCount;q++) {
  const auto* r=questRecord(q);
  if(r==nullptr || r->reward.bowl<0) continue;
  Session g; g.loadouts[0]=startingLoadout();
  g.grantStoryLoadoutRewards(q);
  require((g.loadouts[0].ownedBowls&(1u<<static_cast<unsigned>(r->reward.bowl)))!=0,std::string("the named quest grants its bowl: ")+r->title);
  require(questGrantingBowl(r->reward.bowl)==q,std::string("one quest per bowl: ")+r->title);
 }
 // No boss is named at any ownership or journal state.
 for(int mask=0;mask<(1<<static_cast<int>(kBowls.size()));mask++) for(int disc=0;disc<2;disc++) {
  PlayerLoadout p=startingLoadout(); p.ownedBowls=static_cast<unsigned>(mask);
  QuestLog log; if(disc) for(int q=0;q<kQuestCount;q++) log.discover(q);
  const auto lead=bowlLead(p,&log);
  // The starting bowl and the level-granted bowl never lead.
  const unsigned noLead=(1u<<static_cast<unsigned>(bowlIndex("ordinary_ceramic")))|(1u<<static_cast<unsigned>(bowlIndex("master_chef")));
  const unsigned all=(1u<<kBowls.size())-1u;
  const bool expectEmpty=((all&~p.ownedBowls)&~noLead)==0;
  require(expectEmpty==lead.empty(),"a lead reads unless only the starting or level bowl is left: mask "+std::to_string(mask)+" "+lead);
  for(int bi=0;bi<kBossCount;bi++) { const auto* d=bossDef(static_cast<BossId>(bi)); if(d!=nullptr && d->displayName!=nullptr) require(!contains(lead,d->displayName),"no boss is named: "+lead); }
 }
 // Other sections show no bowl count or lead.
 for(int sec:{1,2,3}) {
  s.builder.section[0]=sec;
  const auto text=bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,1u,&s.quests);
  require(!contains(text,"Next bowl") && !contains(text,total),"no bowl lead outside the Bowl section, section "+std::to_string(sec));
 }
 std::cout<<(failures?"FAIL":"PASS")<<" bowl_lead "<<(checks-failures)<<"/"<<checks<<"\n";
 return failures?1:0;
}

// XP pop-up (Boss 2026-12-13): XP won gets a celebratory pop-up with
// slot-machine energy (rolling count-up, star burst, payoff), level-up
// gets the biggest version. Presentation only: amounts, tuning, save
// format, snapshot, and checksum untouched. Covers the queue policy
// (count-up lands exact, coalescing, level-up exactly once per award,
// multi-level jump, queue cap never drops an award, expiry) and the
// session path (awardXp queues a card with source and recipients,
// level-up card names points/unlocks/title from the real grant,
// restore clears transient cards, tick animation advances only with
// Session::step).
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/xp_popup.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static XpPopup card(int amount,const char* source="First cook",const char* who="P1") {
 XpPopup p; p.amount=amount; p.source=source; p.recipients=who; return p;
}
int main() {
 // Count-up: starts at shownFrom, climbs monotonically, lands exact.
 {
  XpPopupQueue q; require(q.enqueue(card(25),100),"enqueue creates card");
  const XpPopup* p=q.active(100); require(p!=nullptr,"card active at award tick");
  require(p->shownAmount(100)==0,"count starts at zero");
  int prev=0; bool climbed=false;
  for(long long t=100;t<=100+kXpPopupCountTicks;t+=5) {
   const int shown=p->shownAmount(t);
   require(shown>=prev && shown<=25,"count monotonic and bounded");
   if(shown>prev) climbed=true;
   prev=shown;
  }
  require(climbed,"count actually rolls");
  require(p->shownAmount(100+kXpPopupCountTicks)==25,"count lands exact");
  require(p->shownAmount(100+kXpPopupDwellTicks-1)==25,"total holds through dwell");
  const std::string block=xpPopupBlock(q,130);
  require(has(block,"[[XP_POPUP]]") && has(block,"XP - First cook") && has(block,"P1"),"block carries amount, source, recipient");
  require(has(block,"\xE2\x98\x85"),"burst stars present");
  require(q.active(100+kXpPopupDwellTicks)==nullptr,"card expires on its own");
 }
 // Coalescing: rapid plain awards to same recipients merge, never lost.
 {
  XpPopupQueue q; q.enqueue(card(25),0);
  require(!q.enqueue(card(25,"Mabel's first service"),20),"second rapid award coalesces");
  require(q.entries.size()==1,"one card after coalesce");
  require(q.entries[0].amount==50,"coalesced amount is the sum");
  require(has(q.entries[0].source,"First cook") && has(q.entries[0].source,"Mabel"),"coalesced sources both named");
  require(q.entries[0].shownAmount(20+kXpPopupCountTicks)==50,"coalesced count lands on sum");
  // Different recipients do not coalesce into the wrong card.
  XpPopupQueue q2; q2.enqueue(card(25,"First cook","P1"),0);
  require(q2.enqueue(card(25,"First cook","P2"),10),"other recipients get their own card");
  require(q2.entries.size()==2,"two cards queued in award order");
  require(q2.active(10)->recipients=="P1","first card shows first");
  require(q2.active(kXpPopupDwellTicks+1)->recipients=="P2","second card follows");
 }
 // Level-up: own big card, exactly once, multi-level stated, longer dwell.
 {
  XpPopupQueue q;
  XpPopup up=card(250,"Boss victory","P1, P2");
  up.levelUps.push_back({"P1",1,3}); up.levelUps.push_back({"P2",2,3});
  up.detail="P1 unlocked: Test Technique.";
  require(q.enqueue(up,0),"level-up card queued");
  require(!q.enqueue(card(25),10) || q.entries.size()==2,"plain award after level-up never merges into it");
  const std::string early=xpPopupBlock(q,10);
  require(has(early,"LEVEL UP!"),"big version header");
  require(has(early,"P1 reached level 1"),"level rolls from old level while counting");
  const std::string landed=xpPopupBlock(q,kLevelPopupCountTicks);
  require(has(landed,"+250 XP - Boss victory"),"landed XP exact with source");
  require(has(landed,"P1 reached level 3 (+2 attribute points"),"multi-level jump states levels and points");
  require(has(landed,"P2 reached level 3 (+1 attribute point"),"second player attributed");
  require(has(landed,"unlocked: Test Technique"),"detail carried");
  require(q.active(kLevelPopupDwellTicks-1)!=nullptr,"level-up dwell is the long payoff");
  require(kLevelPopupDwellTicks>kXpPopupDwellTicks,"level-up outlasts plain XP card");
 }
 // Queue cap: overflow folds in, no award dropped.
 {
  XpPopupQueue q;
  for(int i=0;i<20;i++) { XpPopup p=card(10,"Source",("P"+std::to_string(i%12+1)).c_str()); p.recipients="P"+std::to_string(i); q.enqueue(p,0); }
  long long total=0; for(const auto& e:q.entries) total+=e.amount;
  // Sequential scheduling means later cards start after earlier dwell;
  // every banked point is represented exactly once across the queue.
  require(total==200,"cap folding loses no XP");
  require(q.entries.size()<=kXpPopupQueueCap,"queue bounded");
 }
 // Dismissing the presentation clears the backlog without undoing XP or level-ups.
 {
  HEAP_SESSION(s);
  s.levels[0].level=4; s.levels[0].xp=390;
  s.awardXp(1u,25,false,"First cook");
  s.awardXp(1u,30,false,"Errand");
  require(s.xpPopups.entries.size()==2,"a second reward is queued behind the level-up");
  const auto xp=s.levels[0].xp;
  const auto level=s.levels[0].level;
  s.dismissXpPopups();
  require(s.xpPopupText().empty() && s.xpPopups.entries.empty(),"dismissal clears the current and queued cards");
  require(s.levels[0].xp==xp && s.levels[0].level==level,"dismissal preserves both XP and the level earned");
  s.awardXp(1u,10,false,"New quest");
  require(has(s.xpPopupText(),"New quest"),"the next award after dismissal still gets a card");
 }
 // Session path: awardXp queues source/recipients; amounts unchanged.
 {
  HEAP_SESSION(s);
  const int beforeXp=s.levels[0].xp;
  s.awardXp(1u,25,false,"First cook");
  require(s.levels[0].xp==beforeXp+25,"banked amount unchanged by presentation");
  const std::string block=s.xpPopupText();
  require(has(block,"XP - First cook") && has(block,"P1"),"session card names source and recipient");
  require(!has(block,"LEVEL UP"),"plain award is not the big card");
  // Tick animation: no step, no advance; steps roll the count.
  require(s.xpPopupText()==block,"card frozen without session ticks");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int t=0;t<kXpPopupCountTicks+2;t++) s.step(in,1u);
  require(has(s.xpPopupText(),"+25 XP"),"count lands exact after ticks");
  for(int t=0;t<kXpPopupDwellTicks;t++) s.step(in,1u);
  require(s.xpPopupText().empty(),"card dismisses itself");
 }
 // Session level-up: exactly one big card per award, real rewards named.
 {
  HEAP_SESSION(s);
  s.levels[0].level=4; s.levels[0].xp=390; // 400 to level 5, title threshold
  s.awardXp(1u,25,false,"First cook");
  require(s.levels[0].level==5,"level banked");
  require(s.xpPopups.entries.size()==1,"exactly one card for the award");
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int t=0;t<kLevelPopupCountTicks+2;t++) s.step(in,1u);
  const std::string block=s.xpPopupText();
  require(has(block,"LEVEL UP!") && has(block,"reached level 5 (+1 attribute point"),"big card with points");
  require(has(block,"new title: Beginning cook"),"crossed title named from levels.h");
  // Multiplayer attribution: both present players named, one card.
  HEAP_SESSION(s2);
  s2.awardXp(3u,50,false,"Miss Ramen errand");
  require(s2.xpPopups.entries.size()==1,"party award is one card");
  require(has(s2.xpPopupText(),"P1 (") && has(s2.xpPopupText(),"P2 ("),"both recipients named");
  require(s2.levels[0].xp==50 && s2.levels[1].xp==50,"both banked");
  // Restore clears transient cards: no replay after load.
  require(s2.restoreLevels(saveLevels(s2.levels)),"restore round-trips");
  require(s2.xpPopupText().empty(),"no card replay after restore");
 }
 std::cout<<"xp_popup: "<<checks<<" checks passed\n";
 return 0;
}

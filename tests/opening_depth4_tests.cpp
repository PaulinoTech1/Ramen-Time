// Opening depth pass 4 (dual PR train, 2026-12-10): first-hour
// truth audit. Steps audited (10): arrival pages, outside walk,
// inside walk (screen + voice), counter dialogue plain lines,
// dialogue choices, entrance segments + skip, fight handoff
// guidance, intended-loss recovery errand, first-seal guidance,
// skip-practice path. Gaps fixed: a Confirm pressed during the
// dialogue read gate was silently dropped (held button never
// advanced the line, unlike the arrival A23 queue); same-tick
// nav+confirm answered the newly scrolled choice unread; the
// spoken inside line still used the bare cardinal the screen
// dropped in depth 3; entrance guidance omitted charge/guard;
// invalid line/page state read out of bounds instead of failing
// closed; a save could claim InsideMarket with the arrival story
// unfinished, replaying it on exit.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/opening.h"
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }

int main() {
 // 1. Confirm during the read gate is remembered, not dropped:
 //    press-and-hold early, the line turns when the gate opens,
 //    and the still-held button does not chain into the next line.
 {
  MarketOpening o; // Dialogue line 0
  Inputs in=idle(); in[0].interact=true;
  for(int t=0;t<kOpeningMinLineTicks+5;t++) o.step(in,1u);
  require(o.line==1,"early held Confirm advances once the read gate opens");
  for(int t=0;t<kOpeningMinLineTicks+5;t++) o.step(in,1u);
  require(o.line==1,"held Confirm does not chain through the next line");
  in[0].interact=false; o.step(in,1u);
  in[0].interact=true; o.step(in,1u);
  require(o.line==2,"fresh press after release advances again");
 }
 // 2. Same-tick nav+confirm at a choice moves only: another
 //    player's stick cannot scroll an answer under a Confirm.
 {
  MarketOpening o;
  o.line=kOpeningFirstChoiceLine; o.lineTicks=kOpeningMinLineTicks;
  o.requireRelease(); o.step(idle(),3u);
  Inputs in=idle(); in[0].z=1.f; in[1].interact=true;
  o.step(in,3u);
  require(o.line==kOpeningFirstChoiceLine,"nav+confirm does not answer the scrolled choice");
  require(o.selection==1,"nav still moves the selection");
  require(o.firstChoice==-1,"no choice recorded on the scroll tick");
  in=idle(); o.step(in,3u);
  in[1].interact=true; o.step(in,3u);
  require(o.line==kOpeningFirstChoiceLine+1 && o.firstChoice==1,"fresh Confirm answers the shown choice");
 }
 // 3. Spoken inside line matches the screen: screen-relative
 //    doorway, no bare cardinal.
 {
  MarketOpening o=MarketOpening::newGame();
  o.arrivalPage=kArrivalPages; o.stage=OpeningStage::InsideMarket;
  const std::string voice=voiceOpeningText(o,false);
  require(has(voice,"behind you"),"voice inside line locates exit behind the player");
  require(!has(voice,"South doorway"),"voice inside line avoids bare cardinal doorway");
  require(voice==openingText(o,1u),"voice and screen inside lines agree");
 }
 // 4. Entrance guidance names every basic, charge and guard
 //    included, like the entrance text itself.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Entrance;
  const std::string g=s.openingGuidanceLine();
  require(has(g,"Square") && has(g,"R1") && has(g,"Circle"),"entrance guidance names collect/throw/dodge");
  require(has(g,"R2"),"entrance guidance names R2 charge");
  require(has(g,"L1"),"entrance guidance names L1 guard");
 }
 // 5. Invalid opening state fails closed, never reads the script
 //    or story tables out of bounds.
 {
  MarketOpening o; o.line=kOpeningLineCount;
  require(openingText(o,1u).empty(),"screen text empty on invalid dialogue line");
  require(!o.step(idle(),1u),"step refuses invalid dialogue line");
  o.line=-1;
  require(openingText(o,1u).empty(),"screen text empty on negative dialogue line");
  MarketOpening a=MarketOpening::newGame(); a.arrivalPage=-1;
  require(openingText(a,1u).empty(),"screen text empty on invalid arrival page");
  HEAP_SESSION(s);
  s.opening.line=kOpeningLineCount;
  require(has(s.openingGuidanceLine(),"Confirm (X)"),"guidance stays honest on invalid dialogue line");
 }
 // 6. Arrival unfinished is only valid outside: an inside save
 //    with pages unread would replay the story on exit.
 {
  MarketOpening o=MarketOpening::newGame();
  require(validOpening(o),"fresh outside arrival state valid");
  o.stage=OpeningStage::InsideMarket;
  require(!validOpening(o),"inside with arrival unfinished rejected");
  o.arrivalPage=kArrivalPages;
  require(validOpening(o),"inside after arrival valid");
  MarketOpening d; // Dialogue, arrival complete by construction
  require(validOpening(d),"dialogue after arrival valid");
  d.arrivalPage=1;
  require(!validOpening(d),"dialogue with arrival unfinished rejected");
 }
 std::cout<<"opening_depth4: "<<checks<<" checks passed\n";
 return 0;
}

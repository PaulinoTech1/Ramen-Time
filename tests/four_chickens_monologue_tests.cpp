// Four chickens monologue (Boss 2026-12-17): Marty Vale on
// Norwich Street delivers Boss's verbatim celebration of four
// defeated chickens, paged, only after at least four chickens are
// defeated. Counter proof: sealCount (gameplay/boss_progress.h)
// counts defeated regional chickens, one seal each, so the gate
// is sealCount(bossProgress)>=4. Pins: verbatim text integrity,
// paging completeness, threshold gating both sides (3 absent, 4
// present), advance/dismiss/walk-away/repeat through the real
// Session routing, placement clearance, and speech scoping.
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
 s.step(idle(),presence);
}
static void pressInteract(Session& s,unsigned presence=1) {
 Inputs in=idle(); in[0].interact=true; s.step(in,presence);
 s.step(idle(),presence);
}
// A page longer than one screen reads through on Confirm before the
// next page (the banner shows one screen at a time).
static void readRest(Session& s) {
 for(int k=0;k<8 && s.ambientPaging();k++) {
  const std::string t=s.ambientText; const int page=s.ambientPage;
  pressInteract(s);
  require(s.ambientText==t && s.ambientPage==page+1,"Confirm shows the rest of the page first");
 }
}
static void markSeals(Session& s,int n) {
 int done=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=done<n; r.encountered=done<n; r.defeated=done<n;
  r.bestPhase=done<n?1:0;
  if(done<n) done++;
 }
}
int main() {
 // Verbatim integrity: exact byte length, word count, FNV-1a hash,
 // and first/last sentences of Boss's text, em dashes and
 // ellipsis included. Any edit breaks this.
 const std::string text=kFourChickensMonologue;
 require(text.size()==1049,"monologue is 1049 bytes");
 std::uint64_t h=1469598103934665603ULL;
 for(unsigned char c:text) { h^=c; h*=1099511628211ULL; }
 require(h==0xaeae08faff25a5ddULL,"monologue hash verbatim");
 int words=0; bool inWord=false;
 for(char c:text) { const bool w=c!=' '&&c!='\n'; if(w&&!inWord) words++; inWord=w; }
 require(words==180,"monologue is 180 words");
 require(text.rfind("Hey! Look at that",0)==0,"opens verbatim");
 require(has(text,"defeated four chickens"),"four chickens verbatim");
 require(has(text,"twenty-four-karat wrath"),"golden chicken verbatim");
 require(has(text,"revolution is just getting warmed up!"),"closes verbatim");
 int paras=1; for(char c:text) if(c=='\n') paras++;
 require(paras==4,"four paragraphs");

 // Paging: complete, ordered, no loss or duplication. Joining pages
 // with single spaces equals the monologue with paragraph breaks
 // flattened to spaces.
 const auto pages=fourChickensMonologuePages();
 require(pages.size()>=3 && pages.size()<=10,"page count sane");
 std::string joined;
 for(const auto& p:pages) {
  require(!p.empty() && p.size()<=340,"page bounded");
  if(!joined.empty()) joined+=' ';
  joined+=p;
 }
 std::string flat=text;
 for(auto& c:flat) if(c=='\n') c=' ';
 require(joined==flat,"pages reproduce the whole monologue exactly once");

 // Placement: his spot overlaps no other Norwich Street trigger.
 require(nearFourChickens(AreaId::NorwichStreet,kFourChickensX,kFourChickensZ),"near at his spot");
 require(!nearFourChickens(AreaId::ElmPark,kFourChickensX,kFourChickensZ),"area scoped");
 auto far=[&](float x,float z){ const float dx=x-kFourChickensX,dz=z-kFourChickensZ; return dx*dx+dz*dz>4.f; };
 require(far(kMachineShopX,kMachineShopZ),"clear of machine shop trigger");
 require(far(kAntiquarianX,kAntiquarianZ),"clear of Antiquarian Society");
 require(far(-6.5f,3.5f),"clear of Frank");
 require(far(6.5f,-3.5f),"clear of Molly");
 require(far(-6.5f,-3.5f),"clear of Clara");
 require(far(6.5f,3.5f),"clear of Hugo");
 require(far(-4.2f,4.8f),"clear of heritage plaque post");
 require(far(5.4f,3.5f),"clear of film stand");

 // State machine: advance through every page, end, repeat.
 FourChickensMonologue m;
 require(!m.active(),"idle at start");
 for(int i=0;i<m.pageCount();i++) {
  require(m.advance(0)==i,"advance shows page in order");
  require(m.pageText()==pages[static_cast<std::size_t>(i)],"page text matches");
  require(has(m.bannerText(),"MARTY VALE"),"banner names him");
  require(has(m.speechText(),"MARTY VALE: "),"speech scoped to him");
 }
 require(m.advance(0)==-1 && !m.active(),"press past last page ends it");
 require(m.advance(0)==0,"repeatable from page one");
 m.dismiss(); require(!m.active(),"dismiss clears");

 // Gating: below four defeated chickens he is not present, no
 // prompt, and Confirm at his spot does not start the celebration.
 // sealCount is the counter: defeated regional chickens.
 HEAP_SESSION(before);
 exploreIn(before,AreaId::NorwichStreet);
 markSeals(before,3);
 require(sealCount(before.bossProgress)==3,"counter reads three defeated chickens");
 before.world.walkers[0].x=kFourChickensX; before.world.walkers[0].z=kFourChickensZ;
 require(!before.fourChickensPresent(),"absent at three defeated chickens");
 require(before.fourChickensPromptLines(1).empty(),"no prompt at three");
 pressInteract(before);
 require(!before.fourChickens.active(),"no celebration at three");
 // The fourth defeated chicken brings him out.
 markSeals(before,4);
 require(sealCount(before.bossProgress)==4,"counter reads four defeated chickens");
 require(before.fourChickensPresent(),"present at four defeated chickens");
 require(has(before.fourChickensPromptLines(1),"Marty Vale"),"prompt names him at four");

 // Session routing: talk at his spot pages the banner and speech.
 HEAP_SESSION(s);
 exploreIn(s,AreaId::NorwichStreet);
 markSeals(s,4);
 s.world.walkers[0].x=kFourChickensX; s.world.walkers[0].z=kFourChickensZ;
 require(s.fourChickensPresent(),"present at four defeated chickens");
 require(has(s.fourChickensPromptLines(1),"Marty Vale"),"prompt names him");
 pressInteract(s);
 require(s.fourChickens.active() && s.fourChickens.page==0,"talk starts page one");
 require(has(s.ambientText,"[!] MARTY VALE (page 1 of"),"banner page one");
 require(has(s.ambientText,pages[0].c_str()),"banner carries verbatim page");
 require(s.npcDialogueSpeech==std::string("MARTY VALE: ")+pages[0],"speech is page one, scoped");
 require(has(speakableText(s,1),"MARTY VALE: "),"speakable while showing");
 readRest(s); pressInteract(s);
 require(s.fourChickens.page==1,"second Confirm advances");
 require(has(s.ambientText,pages[1].c_str()),"banner page two verbatim");

 // Dodge dismisses and stops speech.
 { Inputs in=idle(); in[0].dodge=true; s.step(in,1); s.step(idle(),1); }
 require(!s.fourChickens.active(),"Dodge dismisses");
 require(s.ambientText.find("MARTY VALE")==std::string::npos,"banner cleared on dismiss");

 // Walk-away ends it cleanly.
 pressInteract(s);
 require(s.fourChickens.active(),"restart after dismiss");
 s.world.walkers[0].x=-6.f; s.world.walkers[0].z=-6.f;
 s.step(idle(),1);
 require(!s.fourChickens.active(),"walk-away ends the celebration");

 // Full run through Session: every page, then end, then repeat.
 s.world.walkers[0].x=kFourChickensX; s.world.walkers[0].z=kFourChickensZ;
 for(int i=0;i<m.pageCount();i++) {
  if(i>0) readRest(s);
  pressInteract(s);
  require(s.fourChickens.page==i,"session page order");
  require(has(s.ambientText,pages[static_cast<std::size_t>(i)].c_str()),"session page verbatim");
 }
 readRest(s); pressInteract(s);
 require(!s.fourChickens.active(),"session press past end closes");
 pressInteract(s);
 require(s.fourChickens.active() && s.fourChickens.page==0,"session repeat from page one");

 std::cout<<"four_chickens_monologue "<<checks<<" checks, "<<pages.size()<<" pages\n";
 return 0;
}

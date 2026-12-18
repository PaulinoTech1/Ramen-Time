// Eight chickens monologue (Boss 2026-12-17): Walter Pruitt in
// the Canal District delivers Boss's verbatim reckoning after
// eight defeated chickens, paged, only at sealCount>=8. Counter
// proof: sealCount (gameplay/boss_progress.h) counts defeated
// regional chickens, one seal each. Pins: verbatim integrity,
// paging completeness, threshold gating both sides (7 absent, 8
// present), advance/dismiss/walk-away/repeat through Session
// routing, placement clearance, speech scoping. Marisol Vega's
// disappearance at eight is pinned in her own test once landed.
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
 const std::string text=kEightChickensMonologue;
 require(text.size()==931,"monologue is 931 bytes");
 std::uint64_t h=1469598103934665603ULL;
 for(unsigned char c:text) { h^=c; h*=1099511628211ULL; }
 require(h==0x617f5e434d2f7b0cULL,"monologue hash verbatim");
 int words=0; bool inWord=false;
 for(char c:text) { const bool w=c!=' '&&c!='\n'; if(w&&!inWord) words++; inWord=w; }
 require(words==156,"monologue is 156 words");
 require(text.rfind("Wow.",0)==0,"opens verbatim");
 require(has(text,"Eight chickens down now"),"eight chickens verbatim");
 require(has(text,"black hole made by the golden chicken"),"black hole verbatim");
 require(has(text,"keep my atoms where they belong."),"closes verbatim");
 int paras=1; for(char c:text) if(c=='\n') paras++;
 require(paras==5,"five paragraphs");

 // Paging: complete, ordered, no loss or duplication. Joining pages
 // with single spaces equals the monologue with paragraph breaks
 // flattened to spaces.
 const auto pages=eightChickensMonologuePages();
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

 // Placement: his spot overlaps no other Canal District trigger.
 require(nearEightChickens(AreaId::Canal,kEightChickensX,kEightChickensZ),"near at his spot");
 require(!nearEightChickens(AreaId::NorwichStreet,kEightChickensX,kEightChickensZ),"area scoped");
 auto far=[&](float x,float z){ const float dx=x-kEightChickensX,dz=z-kEightChickensZ; return dx*dx+dz*dz>4.f; };
 require(far(-1.f,-3.5f),"clear of Anselm Crowe");
 require(far(2.f,-3.5f),"clear of Irene walk-up");
 require(far(0.f,-2.f),"clear of canal marker");
 require(far(-5.f,2.f),"clear of canal trace");
 require(far(5.f,-2.f),"clear of Kettle Warden venue");

 // State machine: advance through every page, end, repeat.
 EightChickensMonologue m;
 require(!m.active(),"idle at start");
 for(int i=0;i<m.pageCount();i++) {
  require(m.advance(0)==i,"advance shows page in order");
  require(m.pageText()==pages[static_cast<std::size_t>(i)],"page text matches");
  require(has(m.bannerText(),"WALTER PRUITT"),"banner names him");
  require(has(m.speechText(),"WALTER PRUITT: "),"speech scoped to him");
 }
 require(m.advance(0)==-1 && !m.active(),"press past last page ends it");
 require(m.advance(0)==0,"repeatable from page one");
 m.dismiss(); require(!m.active(),"dismiss clears");

 // Gating: below eight defeated chickens he is not present, no
 // prompt, and Confirm at his spot does not start the celebration.
 // sealCount is the counter: defeated regional chickens.
 HEAP_SESSION(before);
 exploreIn(before,AreaId::Canal);
 markSeals(before,7);
 require(sealCount(before.bossProgress)==7,"counter reads seven defeated chickens");
 before.world.walkers[0].x=kEightChickensX; before.world.walkers[0].z=kEightChickensZ;
 require(!before.eightChickensPresent(),"absent at seven defeated chickens");
 require(before.eightChickensPromptLines(1).empty(),"no prompt at seven");
 pressInteract(before);
 require(!before.eightChickens.active(),"no reckoning at seven");
 // The eighth defeated chicken brings him out.
 markSeals(before,8);
 require(sealCount(before.bossProgress)==8,"counter reads eight defeated chickens");
 require(before.eightChickensPresent(),"present at eight defeated chickens");
 require(has(before.eightChickensPromptLines(1),"Walter Pruitt"),"prompt names him at eight");

 // Session routing: talk at his spot pages the banner and speech.
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Canal);
 markSeals(s,8);
 s.world.walkers[0].x=kEightChickensX; s.world.walkers[0].z=kEightChickensZ;
 require(s.eightChickensPresent(),"present at eight defeated chickens");
 require(has(s.eightChickensPromptLines(1),"Walter Pruitt"),"prompt names him");
 pressInteract(s);
 require(s.eightChickens.active() && s.eightChickens.page==0,"talk starts page one");
 require(has(s.ambientText,"[!] WALTER PRUITT (page 1 of"),"banner page one");
 require(has(s.ambientText,pages[0].c_str()),"banner carries verbatim page");
 require(s.npcDialogueSpeech==std::string("WALTER PRUITT: ")+pages[0],"speech is page one, scoped");
 require(has(speakableText(s,1),"WALTER PRUITT: "),"speakable while showing");
 readRest(s); pressInteract(s);
 require(s.eightChickens.page==1,"second Confirm advances");
 require(has(s.ambientText,pages[1].c_str()),"banner page two verbatim");

 // Dodge dismisses and stops speech.
 { Inputs in=idle(); in[0].dodge=true; s.step(in,1); s.step(idle(),1); }
 require(!s.eightChickens.active(),"Dodge dismisses");
 require(s.ambientText.find("WALTER PRUITT")==std::string::npos,"banner cleared on dismiss");

 // Walk-away ends it cleanly.
 pressInteract(s);
 require(s.eightChickens.active(),"restart after dismiss");
 s.world.walkers[0].x=-6.f; s.world.walkers[0].z=-6.f;
 s.step(idle(),1);
 require(!s.eightChickens.active(),"walk-away ends the reckoning");

 // Full run through Session: every page, then end, then repeat.
 s.world.walkers[0].x=kEightChickensX; s.world.walkers[0].z=kEightChickensZ;
 for(int i=0;i<m.pageCount();i++) {
  if(i>0) readRest(s);
  pressInteract(s);
  require(s.eightChickens.page==i,"session page order");
  require(has(s.ambientText,pages[static_cast<std::size_t>(i)].c_str()),"session page verbatim");
 }
 readRest(s); pressInteract(s);
 require(!s.eightChickens.active(),"session press past end closes");
 pressInteract(s);
 require(s.eightChickens.active() && s.eightChickens.page==0,"session repeat from page one");

 std::cout<<"eight_chickens_monologue "<<checks<<" checks, "<<pages.size()<<" pages\n";
 return 0;
}

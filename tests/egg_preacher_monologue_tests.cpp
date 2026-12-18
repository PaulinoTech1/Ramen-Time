// Egg preacher monologue (Boss 2026-12-17): Brother Amos Tally in
// Kelley Square delivers Boss's verbatim sermon on the four-ajitama
// order and the chicken extortion ring, paged, after the opening
// order has resolved. Pins: verbatim text integrity, paging
// completeness, post-order gating, advance/dismiss/walk-away/repeat
// through the real Session routing, placement clearance, and speech
// scoping.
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
int main() {
 // Verbatim integrity: exact byte length, word count, FNV-1a hash,
 // and first/last sentences of Boss's text, em dashes and stage
 // direction included. Any edit breaks this.
 const std::string text=kEggPreacherMonologue;
 require(text.size()==1051,"monologue is 1051 bytes");
 std::uint64_t h=1469598103934665603ULL;
 for(unsigned char c:text) { h^=c; h*=1099511628211ULL; }
 require(h==0x76516d8c0f37d35dULL,"monologue hash verbatim");
 int words=0; bool inWord=false;
 for(char c:text) { const bool w=c!=' '&&c!='\n'; if(w&&!inWord) words++; inWord=w; }
 require(words==168,"monologue is 168 words");
 require(text.rfind("Four ajitama in one bowl.",0)==0,"opens verbatim");
 require(has(text,"feathered extortion ring"),"chicken extortion reveal verbatim");
 require(has(text,"(Whispering, eyes locked on the hens)"),"stage direction verbatim");
 require(has(text,"the equilibrium just snapped."),"closes verbatim");
 int paras=1; for(char c:text) if(c=='\n') paras++;
 require(paras==5,"five paragraphs");

 // Paging: complete, ordered, no loss or duplication. Joining pages
 // with single spaces equals the monologue with paragraph breaks
 // flattened to spaces.
 const auto pages=eggPreacherMonologuePages();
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

 // Placement: his spot overlaps no other Kelley Square trigger.
 require(nearEggPreacher(AreaId::KelleySquare,kEggPreacherX,kEggPreacherZ),"near at his spot");
 require(!nearEggPreacher(AreaId::Canal,kEggPreacherX,kEggPreacherZ),"area scoped");
 auto far=[&](float x,float z){ const float dx=x-kEggPreacherX,dz=z-kEggPreacherZ; return dx*dx+dz*dz>4.f; };
 require(far(0.f,3.5f),"clear of Otis walk-up");
 require(far(0.f,0.f),"clear of Ana and Ben");
 require(far(kPorkHouseX,kPorkHouseZ),"clear of pork house");
 require(far(kLibraryStacksX,kLibraryStacksZ),"clear of library stacks");
 require(far(2.f,2.f),"clear of three-decker plaque");
 require(far(1.f,-6.f),"clear of Wojtek pantry window");

 // State machine: advance through every page, end, repeat.
 EggPreacherMonologue m;
 require(!m.active(),"idle at start");
 for(int i=0;i<m.pageCount();i++) {
  require(m.advance(0)==i,"advance shows page in order");
  require(m.pageText()==pages[static_cast<std::size_t>(i)],"page text matches");
  require(has(m.bannerText(),"AMOS TALLY"),"banner names him");
  require(has(m.speechText(),"AMOS TALLY: "),"speech scoped to him");
 }
 require(m.advance(0)==-1 && !m.active(),"press past last page ends it");
 require(m.advance(0)==0,"repeatable from page one");
 m.dismiss(); require(!m.active(),"dismiss clears");

 // Gating: before the opening order resolves he is not present,
 // no prompt, and Confirm at his spot does not start the sermon.
 HEAP_SESSION(before);
 exploreIn(before,AreaId::KelleySquare);
 before.progress.openingVictory=false; before.progress.defeats=0;
 before.world.walkers[0].x=kEggPreacherX; before.world.walkers[0].z=kEggPreacherZ;
 require(!before.eggPreacherPresent(),"absent before the order resolves");
 require(before.eggPreacherPromptLines(1).empty(),"no prompt before the order resolves");
 pressInteract(before);
 require(!before.eggPreacher.active(),"no sermon before the order resolves");
 // A defeat also resolves the order: he appears.
 before.progress.defeats=1;
 require(before.eggPreacherPresent(),"present after a defeat");

 // Session routing: talk at his spot pages the banner and speech.
 HEAP_SESSION(s);
 exploreIn(s,AreaId::KelleySquare);
 s.world.walkers[0].x=kEggPreacherX; s.world.walkers[0].z=kEggPreacherZ;
 require(s.eggPreacherPresent(),"present after opening victory");
 require(has(s.eggPreacherPromptLines(1),"Brother Amos Tally"),"prompt names him");
 pressInteract(s);
 require(s.eggPreacher.active() && s.eggPreacher.page==0,"talk starts page one");
 require(has(s.ambientText,"[!] AMOS TALLY (page 1 of"),"banner page one");
 require(has(s.ambientText,pages[0].c_str()),"banner carries verbatim page");
 require(s.npcDialogueSpeech==std::string("AMOS TALLY: ")+pages[0],"speech is page one, scoped");
 require(has(speakableText(s,1),"AMOS TALLY: "),"speakable while showing");
 readRest(s); pressInteract(s);
 require(s.eggPreacher.page==1,"second Confirm advances");
 require(has(s.ambientText,pages[1].c_str()),"banner page two verbatim");

 // Dodge dismisses and stops speech.
 { Inputs in=idle(); in[0].dodge=true; s.step(in,1); s.step(idle(),1); }
 require(!s.eggPreacher.active(),"Dodge dismisses");
 require(s.ambientText.find("AMOS TALLY")==std::string::npos,"banner cleared on dismiss");

 // Walk-away ends it cleanly.
 pressInteract(s);
 require(s.eggPreacher.active(),"restart after dismiss");
 s.world.walkers[0].x=6.f; s.world.walkers[0].z=6.f;
 s.step(idle(),1);
 require(!s.eggPreacher.active(),"walk-away ends the sermon");

 // Full run through Session: every page, then end, then repeat.
 s.world.walkers[0].x=kEggPreacherX; s.world.walkers[0].z=kEggPreacherZ;
 for(int i=0;i<m.pageCount();i++) {
  if(i>0) readRest(s);
  pressInteract(s);
  require(s.eggPreacher.page==i,"session page order");
  require(has(s.ambientText,pages[static_cast<std::size_t>(i)].c_str()),"session page verbatim");
 }
 readRest(s); pressInteract(s);
 require(!s.eggPreacher.active(),"session press past end closes");
 pressInteract(s);
 require(s.eggPreacher.active() && s.eggPreacher.page==0,"session repeat from page one");

 std::cout<<"egg_preacher_monologue "<<checks<<" checks, "<<pages.size()<<" pages\n";
 return 0;
}

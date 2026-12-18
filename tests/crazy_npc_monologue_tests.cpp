// Crazy NPC monologue (Boss 2026-12-14): Professor Anselm Crowe in
// the Canal District delivers Boss's verbatim rant, paged, in an
// angry voice. Pins: verbatim text integrity, paging completeness,
// advance/dismiss/walk-away/repeat through the real Session routing,
// placement clearance, and speech scoping.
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
 // Verbatim integrity: exact length, word count, FNV-1a hash, and
 // first/last sentences of Boss's text. Any edit breaks this.
 const std::string text=kCrazyNpcMonologue;
 require(text.size()==3212,"monologue is 3212 chars");
 std::uint64_t h=1469598103934665603ULL;
 for(unsigned char c:text) { h^=c; h*=1099511628211ULL; }
 require(h==0xf2d31362031cc52dULL,"monologue hash verbatim");
 int words=0; bool inWord=false;
 for(char c:text) { const bool w=c!=' '&&c!='\n'; if(w&&!inWord) words++; inWord=w; }
 require(words==515,"monologue is 515 words");
 require(text.rfind("Listen, you ambulatory broth accident,",0)==0,"opens verbatim");
 require(has(text,"residual value of human survival to be negative."),"closes verbatim");
 int paras=1; for(char c:text) if(c=='\n') paras++;
 require(paras==4,"four paragraphs");

 // Paging: complete, ordered, no loss or duplication. Joining pages
 // with single spaces equals the monologue with paragraph breaks
 // flattened to spaces.
 const auto pages=crazyNpcMonologuePages();
 require(pages.size()>=8 && pages.size()<=20,"page count sane");
 std::string joined;
 for(const auto& p:pages) {
  require(!p.empty() && p.size()<=340,"page bounded");
  if(!joined.empty()) joined+=' ';
  joined+=p;
 }
 std::string flat=text;
 for(auto& c:flat) if(c=='\n') c=' ';
 require(joined==flat,"pages reproduce the whole monologue exactly once");

 // Placement: his spot overlaps no other Canal trigger or talker.
 require(nearCrazyNpc(AreaId::Canal,kCrazyNpcX,kCrazyNpcZ),"near at his spot");
 require(!nearCrazyNpc(AreaId::Market,kCrazyNpcX,kCrazyNpcZ),"area scoped");
 auto far=[&](float x,float z){ const float dx=x-kCrazyNpcX,dz=z-kCrazyNpcZ; return dx*dx+dz*dz>4.f; };
 require(far(-3.f,0.f),"clear of Dev");
 require(far(0.f,2.f),"clear of Priya");
 require(far(3.f,2.f),"clear of Vance");
 require(far(2.f,-3.5f),"clear of Irene walk-up");
 require(far(kPressureHouseX,kPressureHouseZ),"clear of pressure house");
 require(far(kBrothLabX,kBrothLabZ),"clear of broth lab");
 require(far(kBlackstoneCanalX,kBlackstoneCanalZ),"clear of canal marker");

 // State machine: advance through every page, end, repeat.
 CrazyNpcMonologue m;
 require(!m.active(),"idle at start");
 for(int i=0;i<m.pageCount();i++) {
  require(m.advance(0)==i,"advance shows page in order");
  require(m.pageText()==pages[static_cast<std::size_t>(i)],"page text matches");
  require(has(m.bannerText(),"ANSELM CROWE"),"banner names him");
  require(has(m.speechText(),"ANSELM CROWE: "),"speech scoped to him");
 }
 require(m.advance(0)==-1 && !m.active(),"press past last page ends it");
 require(m.advance(0)==0,"repeatable from page one");
 m.dismiss(); require(!m.active(),"dismiss clears");

 // Session routing: talk at his spot pages the banner and speech.
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Canal);
 s.world.walkers[0].x=kCrazyNpcX; s.world.walkers[0].z=kCrazyNpcZ;
 require(has(s.crazyNpcPromptLines(1),"Professor Anselm Crowe"),"prompt names him");
 pressInteract(s);
 require(s.crazyNpc.active() && s.crazyNpc.page==0,"talk starts page one");
 require(has(s.ambientText,"[!] ANSELM CROWE (page 1 of"),"banner page one");
 require(has(s.ambientText,pages[0].c_str()),"banner carries verbatim page");
 require(s.npcDialogueSpeech==std::string("ANSELM CROWE: ")+pages[0],"speech is page one, scoped");
 require(has(speakableText(s,1),"ANSELM CROWE: "),"speakable while showing");
 readRest(s); pressInteract(s);
 require(s.crazyNpc.page==1,"second Confirm advances");
 require(has(s.ambientText,pages[1].c_str()),"banner page two verbatim");

 // Dodge dismisses and stops speech.
 { Inputs in=idle(); in[0].dodge=true; s.step(in,1); s.step(idle(),1); }
 require(!s.crazyNpc.active(),"Dodge dismisses");
 require(s.ambientText.find("ANSELM CROWE")==std::string::npos,"banner cleared on dismiss");

 // Walk-away ends it cleanly.
 pressInteract(s);
 require(s.crazyNpc.active(),"restart after dismiss");
 s.world.walkers[0].x=6.f; s.world.walkers[0].z=6.f;
 s.step(idle(),1);
 require(!s.crazyNpc.active(),"walk-away ends the rant");

 // Full run through Session: every page, then end, then repeat.
 s.world.walkers[0].x=kCrazyNpcX; s.world.walkers[0].z=kCrazyNpcZ;
 for(int i=0;i<m.pageCount();i++) {
  if(i>0) readRest(s);
  pressInteract(s);
  require(s.crazyNpc.page==i,"session page order");
  require(has(s.ambientText,pages[static_cast<std::size_t>(i)].c_str()),"session page verbatim");
 }
 readRest(s); pressInteract(s);
 require(!s.crazyNpc.active(),"session press past end closes");
 pressInteract(s);
 require(s.crazyNpc.active() && s.crazyNpc.page==0,"session repeat from page one");

 std::cout<<"crazy_npc_monologue "<<checks<<" checks, "<<pages.size()<<" pages\n";
 return 0;
}

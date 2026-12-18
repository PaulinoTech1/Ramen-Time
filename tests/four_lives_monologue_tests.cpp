// Four lives monologue (Boss 2026-12-17): Odell Fenn on
// Shrewsbury Street delivers Boss's verbatim tally of fours,
// paged, after at least four chickens are defeated (sealCount>=4).
// Pins: verbatim text integrity, paging completeness, gating both
// sides of four seals, advance/dismiss/walk-away/repeat through
// the real Session routing, placement clearance, and speech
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
static void defeatRegional(Session& s,int n) {
 int done=0;
 for(const auto& def:kBossDefs) {
  if(done>=n) break;
  if(std::string(def.tier)=="regional") { s.bossProgress.bosses[static_cast<std::size_t>(def.id)].defeated=true; done++; }
 }
}
int main() {
 // Verbatim integrity: exact byte length, word count, FNV-1a hash,
 // and first/last sentences of Boss's text, em dashes and
 // ellipsis included. Any edit breaks this.
 const std::string text=kFourLivesMonologue;
 require(text.size()==893,"monologue is 893 bytes");
 std::uint64_t h=1469598103934665603ULL;
 for(unsigned char c:text) { h^=c; h*=1099511628211ULL; }
 require(h==0x635924d65a9ecd24ULL,"monologue hash verbatim");
 int words=0; bool inWord=false;
 for(char c:text) { const bool w=c!=' '&&c!='\n'; if(w&&!inWord) words++; inWord=w; }
 require(words==150,"monologue is 150 words");
 require(text.rfind("This guy really likes the number four, huh?",0)==0,"opens verbatim");
 require(has(text,"collecting fours like loyalty stamps"),"loyalty stamps verbatim");
 require(has(text,"counts in heat, ash, and finality"),"finality verbatim");
 require(has(text,"see if he makes it to five."),"closes verbatim");
 int paras=1; for(char c:text) if(c=='\n') paras++;
 require(paras==4,"four paragraphs");

 // Paging: complete, ordered, no loss or duplication. Joining pages
 // with single spaces equals the monologue with paragraph breaks
 // flattened to spaces.
 const auto pages=fourLivesMonologuePages();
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

 // Placement: his spot overlaps no other Shrewsbury trigger.
 require(nearFourLives(AreaId::ShrewsburyStreet,kFourLivesX,kFourLivesZ),"near at his spot");
 require(!nearFourLives(AreaId::NorwichStreet,kFourLivesX,kFourLivesZ),"area scoped");
 auto far=[&](float x,float z){ const float dx=x-kFourLivesX,dz=z-kFourLivesZ; return dx*dx+dz*dz>4.f; };
 require(far(0.f,-2.5f),"clear of tasting hall counter");
 require(far(-3.6f,2.6f),"clear of west patio table");
 require(far(3.6f,2.6f),"clear of east patio table");
 require(far(-2.5f,0.f),"clear of pasta window");
 require(far(5.f,3.f),"clear of Broth Broker shop");
 require(far(4.2f,-4.8f),"clear of WooBox cabinet");
 require(far(-4.2f,4.2f),"clear of heritage plaque post");

 // State machine: advance through every page, end, repeat.
 FourLivesMonologue m;
 require(!m.active(),"idle at start");
 for(int i=0;i<m.pageCount();i++) {
  require(m.advance(0)==i,"advance shows page in order");
  require(m.pageText()==pages[static_cast<std::size_t>(i)],"page text matches");
  require(has(m.bannerText(),"ODELL FENN"),"banner names him");
  require(has(m.speechText(),"ODELL FENN: "),"speech scoped to him");
 }
 require(m.advance(0)==-1 && !m.active(),"press past last page ends it");
 require(m.advance(0)==0,"repeatable from page one");
 m.dismiss(); require(!m.active(),"dismiss clears");

 // Gating: below four defeated chickens he is not present, no
 // prompt, and Confirm at his spot does not start the tally. At
 // three seals still absent; the fourth seal brings him.
 HEAP_SESSION(before);
 exploreIn(before,AreaId::ShrewsburyStreet);
 before.world.walkers[0].x=kFourLivesX; before.world.walkers[0].z=kFourLivesZ;
 require(sealCount(before.bossProgress)==0,"no seals at start");
 require(!before.fourLivesPresent(),"absent with no chickens defeated");
 require(before.fourLivesPromptLines(1).empty(),"no prompt below four chickens");
 pressInteract(before);
 require(!before.fourLives.active(),"no tally below four chickens");
 defeatRegional(before,3);
 require(sealCount(before.bossProgress)==3,"three seals counted");
 require(!before.fourLivesPresent(),"absent at three chickens");
 require(before.fourLivesPromptLines(1).empty(),"no prompt at three chickens");
 pressInteract(before);
 require(!before.fourLives.active(),"no tally at three chickens");
 defeatRegional(before,4);
 require(sealCount(before.bossProgress)==4,"four seals counted");
 require(before.fourLivesPresent(),"present at four chickens");

 // Session routing: talk at his spot pages the banner and speech.
 HEAP_SESSION(s);
 exploreIn(s,AreaId::ShrewsburyStreet);
 defeatRegional(s,4);
 s.world.walkers[0].x=kFourLivesX; s.world.walkers[0].z=kFourLivesZ;
 require(s.fourLivesPresent(),"present at four chickens");
 require(has(s.fourLivesPromptLines(1),"Odell Fenn"),"prompt names him");
 pressInteract(s);
 require(s.fourLives.active() && s.fourLives.page==0,"talk starts page one");
 require(has(s.ambientText,"[!] ODELL FENN (page 1 of"),"banner page one");
 require(has(s.ambientText,pages[0].c_str()),"banner carries verbatim page");
 require(s.npcDialogueSpeech==std::string("ODELL FENN: ")+pages[0],"speech is page one, scoped");
 require(has(speakableText(s,1),"ODELL FENN: "),"speakable while showing");
 readRest(s); pressInteract(s);
 require(s.fourLives.page==1,"second Confirm advances");
 require(has(s.ambientText,pages[1].c_str()),"banner page two verbatim");

 // Dodge dismisses and stops speech.
 { Inputs in=idle(); in[0].dodge=true; s.step(in,1); s.step(idle(),1); }
 require(!s.fourLives.active(),"Dodge dismisses");
 require(s.ambientText.find("ODELL FENN")==std::string::npos,"banner cleared on dismiss");

 // Walk-away ends it cleanly.
 pressInteract(s);
 require(s.fourLives.active(),"restart after dismiss");
 s.world.walkers[0].x=-6.f; s.world.walkers[0].z=-6.f;
 s.step(idle(),1);
 require(!s.fourLives.active(),"walk-away ends the tally");

 // Full run through Session: every page, then end, then repeat.
 s.world.walkers[0].x=kFourLivesX; s.world.walkers[0].z=kFourLivesZ;
 for(int i=0;i<m.pageCount();i++) {
  if(i>0) readRest(s);
  pressInteract(s);
  require(s.fourLives.page==i,"session page order");
  require(has(s.ambientText,pages[static_cast<std::size_t>(i)].c_str()),"session page verbatim");
 }
 readRest(s); pressInteract(s);
 require(!s.fourLives.active(),"session press past end closes");
 pressInteract(s);
 require(s.fourLives.active() && s.fourLives.page==0,"session repeat from page one");

 std::cout<<"four_lives_monologue "<<checks<<" checks, "<<pages.size()<<" pages\n";
 return 0;
}

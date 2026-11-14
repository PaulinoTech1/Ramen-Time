#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <iostream>
#include <cstdlib>
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"dialogue assertion failed: "<<why<<'\n'; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
void finish(ramen::NpcChats& c,unsigned slot) { for(int t=0;t<ramen::kCounterMinTicks;t++) c.step(idle(),15); auto in=idle(); in[slot].interact=true; c.step(in,15); require(!c.active(),"another connected player may acknowledge shared dialogue"); }
void reject(const std::string& text) { ramen::NpcChats c; const auto before=ramen::saveChats(c); require(!ramen::loadChats(text,c) && ramen::saveChats(c)==before,"invalid chat record transactionally rejected"); }
ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
}
int main() {
 using namespace ramen;
 NpcChats chats; DistrictWorld w; w.enter(15); for(auto& p:w.walkers) p={5,2};
 // A10: chats open on Confirm through Session routing (or the NPC CHAT
 // button), never on Dodge/Collect; the per-slot initiation below goes
 // through open(), the shared primitive both paths use.
 for(unsigned slot=0;slot<4;slot++) { require(chats.open(3,static_cast<int>(slot)) && chats.initiator==static_cast<int>(slot) && chats.speaker==3,"each player initiates the shared NPC"); require(chatText(chats).find("TESS:")!=std::string::npos,"new NPC dialogue actually shown"); finish(chats,(slot+1)%4); }
 require(chats.heard[3]==15 && chats.talks[3]==4,"heard-player masks and shared counts persist");
 for(int speaker=0;speaker<6;speaker++) for(int line=0;line<3;line++) { require(chats.open(speaker,line%4),"all authored NPC variants accessible"); const auto text=chatText(chats); require(!text.empty() && text.find(kFortunePrediction)==std::string::npos,"repeatable dialogue never repeats or explains prediction"); if(speaker==0 && chats.variant==2) require(text.find(kCatSafetyNotice)!=std::string::npos,"cook discussion repeats exact safety notice"); finish(chats,3); }
 const auto saved=saveChats(chats); NpcChats restored; require(loadChats(saved,restored) && saveChats(restored)==saved && !restored.active(),"chat counters/recognition restore, modal closes");
 for(std::size_t i=0;i<saved.size();i++) { auto bad=saved; bad[i]=bad[i]=='8'?'7':'8'; reject(bad); }
 reject(""); reject(std::string(513,'x')); reject("RTCHAT 2 0\n0"); auto bad=chats; bad.talks[0]=-1; reject(saveChats(bad)); bad=chats; bad.heard[0]=4096; reject(saveChats(bad)); bad=NpcChats{}; bad.talks[0]=1; bad.heard[0]=15; reject(saveChats(bad));
 // Couple ambient lines do not replace/advance their original six-moment story.
 Session s=ready(); s.world.area=AreaId::Canal; s.world.visited=3; s.world.visits[1]=1; s.world.walkers[2]={-3,2.4f}; s.winter.progress.stage=1; s.winter.progress.events=1; s.winter.progress.flags=kAskedSpecials; s.winter.progress.visits=1; s.winter.moments[0]=1; s.winter.lastCanalVisit=1;
 const auto romance=saveWinter(s.winter),marketCat=saveCat(s.cat),customer=saveNarrative(s.story),food=saveMealState(s.meal),fight=saveArenaState(s.arena);
 require(s.openNpcChat(4) && s.chats.speaker==1 && s.chats.initiator==2,"P3 can talk to Mira directly"); const auto positions=saveWorld(s.world); auto in=idle(); in[2].x=1;
 for(int t=0;t<30;t++) s.step(in,15); require(saveWorld(s.world)==positions,"shared conversation freezes traversal"); in=idle(); in[1].interact=true; s.step(in,15); require(!s.chats.active(),"P2 can continue P3's conversation"); require(s.openNpcChat(4) && s.chats.speaker==2,"Eli has his own repeatable lines");
 require(saveWinter(s.winter)==romance && saveCat(s.cat)==marketCat && saveNarrative(s.story)==customer && saveMealState(s.meal)==food && saveArenaState(s.arena)==fight,"ambient chats do not steer or mutate prior stories/cat/economy/fight"); s.chats.close();
 s.world.area=AreaId::Market; s.world.walkers[0]={-5,2}; require(s.openNpcChat(1) && s.chats.speaker==5 && chatText(s.chats).find("woman has moved on")!=std::string::npos,"already-met interaction is an empty-place observation, not returning woman"); require(s.fortune.complete() && fortuneText(s.fortune).empty(),"fortune still exactly once after repeatable interaction");
 s.chats.close(); s.world.area=AreaId::Canal; s.world.walkers[3]={3,2}; s.step(idle(),15); in=idle(); in[3].interact=true; s.step(in,15); require(s.chats.active() && s.chats.speaker==4 && s.chats.initiator==3,"P4 can initiate Bram via Confirm in Session routing");
 auto blocked=ready();blocked.world.visited=7;blocked.progress.genoGreeted=true; blocked.beginFortuneRestore(); require(!blocked.openNpcChat(15),"ambient cannot bypass forced fortune");
 // Speech bubbles: every speaker has a distinct visual voice and noise cue.
 for(int speaker=0;speaker<6;speaker++) {
  const auto& style=kChatBubbleStyles[static_cast<std::size_t>(speaker)];
  require(style.glyph!=nullptr && *style.glyph && style.colorHex!=nullptr && std::string(style.colorHex).size()==7 && style.colorHex[0]=='#',"bubble style has glyph and #RRGGBB color");
  require(style.cueHz>=300 && style.cueHz<=900 && style.cueMs>=60 && style.cueMs<=120,"bubble cue is a short blip");
  for(int other=speaker+1;other<6;other++) require(style.cueHz!=kChatBubbleStyles[static_cast<std::size_t>(other)].cueHz,"each speaker's blip pitch is distinct");
  require(chats.open(speaker,0),"bubble variant opens");
  const auto text=chatText(chats);
  require(text.find('[')!=std::string::npos && text.find(style.colorHex)!=std::string::npos,"bubble carries tone tag and speaker color");
  require(chatCueHz(chats)==style.cueHz && chatCueMs(chats)==style.cueMs,"bubble cue matches the speaker's blip");
  finish(chats,3);
 }
 // Worcester flavor: Woostah and the 508 appear in the spoken lines.
 bool woostah=false,fiveOhEight=false;
 for(const auto& lines:kChatLines) for(const auto* line:lines) { if(std::string(line).find("Woostah")!=std::string::npos) woostah=true; if(std::string(line).find("508")!=std::string::npos) fiveOhEight=true; }
 require(woostah && fiveOhEight,"NPC lines name Woostah and the 508");
 // Boasts are corrected, except Geno's greatness (Boss 2026-11-09): the
 // cook claims Kuru Kuru is the best ramen in the world, and Mira corrects
 // him by asking how many bowls in the world he has tasted.
 {
  const auto& cook=kChatLines[static_cast<std::size_t>(NpcSpeaker::Cook)];
  const auto& mira=kChatLines[static_cast<std::size_t>(NpcSpeaker::Mira)];
  require(std::string(cook[0]).find("best ramen in the world")!=std::string::npos,"the cook claims Kuru Kuru is the best ramen in the world");
  require(std::string(mira[0]).find("how many bowls in the world")!=std::string::npos,"Mira corrects the cook by asking how many bowls he has tasted");
 }
 std::cout<<"dialogue checks="<<checks<<" PASS; six repeatable contexts, four-player initiation/shared continuation, RTCHAT1, absence-only fortune response, preserved canon\n";
}
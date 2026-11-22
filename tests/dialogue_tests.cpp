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
 // Batch G (R8, fork 4): stage-gated dialogue. The cook's stage line
 // fires on the R5 signal predicates (branch/result at the counter), so
 // the line and the counter signal can never disagree; Mira/Eli name the
 // last OBSERVED winter moment (its authored node title), never the next.
 {
  Session c=ready(); c.world.area=AreaId::Market; c.world.walkers[0]={0,-2.4f};
  require(c.quests.discover(4) && c.quests.activate(4),"quest 4 (Topology of Rain) activates");
  c.story.visits=storyBranchClock(4);
  require(c.openNpcChat(1) && c.chats.speaker==0,"the cook answers at the counter");
  require(chatText(c.chats).find("A choice is waiting at the counter")!=std::string::npos,"the cook names a waiting choice at the counter");
  c.chats.close();
  // A finished story has a result to read: quest 4 completed with a
  // choice, on the visit after the choice.
  Session r=ready(); r.world.area=AreaId::Market; r.world.walkers[0]={0,-2.4f};
  require(r.quests.discover(4) && r.quests.activate(4) && r.quests.complete(4,1),"quest 4 completes");
  r.story.visits=5; r.quests.choices[4]=1; r.quests.chosenAt[4]=4;
  require(r.openNpcChat(1) && r.chats.speaker==0,"the cook answers for a finished story");
  require(chatText(r.chats).find("A finished story has a result to read at the counter")!=std::string::npos,"the cook names a finished story's result");
  r.chats.close();
  // Branch wins over result: quest 4 at branch AND quest 5 with a result
  // due on the same visit -> the branch line.
  Session p=ready(); p.world.area=AreaId::Market; p.world.walkers[0]={0,-2.4f};
  require(p.quests.discover(4) && p.quests.activate(4),"quest 4 activates for the precedence pin");
  p.story.visits=storyBranchClock(4);
  require(p.quests.discover(5) && p.quests.activate(5) && p.quests.complete(5,1),"quest 5 completes for the precedence pin");
  p.quests.choices[5]=1; p.quests.chosenAt[5]=static_cast<std::uint8_t>(p.story.visits-1);
  require(p.openNpcChat(1),"the cook answers for the precedence pin");
  const auto ptext=chatText(p.chats);
  require(ptext.find("A choice is waiting at the counter")!=std::string::npos && ptext.find("A finished story") == std::string::npos,"branch wins over result");
  p.chats.close();
  // Nothing pending or due: the rotating line, no stage line.
  Session n=ready(); n.world.area=AreaId::Market; n.world.walkers[0]={0,-2.4f};
  require(n.openNpcChat(1),"the cook answers with nothing pending");
  const auto ntext=chatText(n.chats);
  require(ntext.find("A choice is waiting")==std::string::npos && ntext.find("A finished story")==std::string::npos,"no stage line when nothing is pending or due");
  n.chats.close();
  // An undiscovered quest never triggers: discovered but not active is
  // not at branch, so no line.
  Session u=ready(); u.world.area=AreaId::Market; u.world.walkers[0]={0,-2.4f};
  require(u.quests.discover(4),"quest 4 discovered but not active");
  u.story.visits=storyBranchClock(4);
  require(u.openNpcChat(1),"the cook answers for the undiscovered pin");
  require(chatText(u.chats).find("A choice is waiting")==std::string::npos,"a discovered-but-inactive quest never triggers the branch line");
  u.chats.close();
  // Memory wins over the stage line: the opening-victory line fires
  // instead of the branch line.
  Session m=ready(); m.world.area=AreaId::Market; m.world.walkers[0]={0,-2.4f};
  require(m.quests.discover(4) && m.quests.activate(4),"quest 4 activates for the memory pin");
  m.story.visits=storyBranchClock(4); m.progress.openingVictory=true;
  require(m.openNpcChat(1),"the cook answers for the memory pin");
  const auto mtext=chatText(m.chats);
  require(mtext.find("After the chicken")!=std::string::npos && mtext.find("A choice is waiting")==std::string::npos,"the memory line wins over the stage line");
  m.chats.close();
 }
 // Mira/Eli moment titles: the last observed moment's authored title.
 {
  Session mt=ready(); mt.world.area=AreaId::Canal; mt.world.visited=3; mt.world.visits[1]=1; mt.world.walkers[2]={-3,2.4f}; mt.winter.progress.stage=1; mt.winter.progress.events=1; mt.winter.progress.flags=kAskedSpecials; mt.winter.progress.visits=1; mt.winter.moments[0]=1; mt.winter.lastCanalVisit=1;
  const auto beforeWinter=saveWinter(mt.winter);
  require(mt.openNpcChat(4) && mt.chats.speaker==1,"Mira answers at the Canal table");
  require(chatText(mt.chats).find("MIRA: The spare stool")!=std::string::npos,"Mira names the first observed moment");
  mt.chats.close();
  require(mt.openNpcChat(4) && mt.chats.speaker==2,"Eli answers at the Canal table");
  require(chatText(mt.chats).find("ELI: The spare stool")!=std::string::npos,"Eli names the same observed moment");
  mt.chats.close();
  require(saveWinter(mt.winter)==beforeWinter,"moment-title chats do not mutate the winter story");
  require(mt.chats.momentTitle==nullptr,"the moment title is transient and clears on close");
  // Completion: the epilogue title stands after the first arc ends.
  Session e=ready(); e.world.area=AreaId::Canal; e.world.visited=3; e.world.visits[1]=1; e.world.walkers[2]={-3,2.4f}; e.winter.progress.stage=6; e.winter.progress.events=6; e.winter.progress.visits=6; e.winter.lastCanalVisit=1;
  require(e.openNpcChat(4) && e.chats.speaker==1,"Mira answers after completion");
  require(chatText(e.chats).find("MIRA: Next winter's bowls")!=std::string::npos,"Mira names the epilogue after completion");
  e.chats.close();
  // Year Two: once Year Two moments exist, the Year Two title applies.
  Session y=ready(); y.world.area=AreaId::Canal; y.world.visited=3; y.world.visits[1]=1; y.world.walkers[2]={-3,2.4f}; y.winter.progress.stage=6; y.winter.progress.events=6; y.winter.progress.visits=6; y.winter.continuation.stage=1; y.winter.lastCanalVisit=1;
  require(y.openNpcChat(4) && y.chats.speaker==1,"Mira answers in Year Two");
  require(chatText(y.chats).find("MIRA: A second summer")!=std::string::npos,"Mira names the first Year Two moment");
  y.chats.close();
 }
 std::cout<<"dialogue checks="<<checks<<" PASS; six repeatable contexts, four-player initiation/shared continuation, RTCHAT1, absence-only fortune response, preserved canon\n";
}
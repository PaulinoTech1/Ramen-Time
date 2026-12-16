// Voice milestone (C4) host tests: the VoiceQueue state machine and the
// speakableText derivation. The derivation is pinned against the display
// text it mirrors: every speakable line (minus the "Moment X of 6"
// normalization) must appear in the corresponding display text, and
// status that changes every tick must never change the speakable. The
// queue is pinned for advance-interrupt, idempotent stop,
// re-presentation, fresh-session restart, and the changed-lines delta:
// a menu move speaks only the newly selected line, never the page.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/boss_dialogue.h"
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static bool contains(const std::string& hay,const std::string& needle) { return hay.find(needle)!=std::string::npos; }
static std::vector<std::string> linesOf(const std::string& text) {
 std::vector<std::string> out; std::size_t at=0;
 while(at<text.size()) { const auto nl=text.find('\n',at); if(nl==std::string::npos) { out.push_back(text.substr(at)); break; } out.push_back(text.substr(at,nl-at)); at=nl+1; }
 return out;
}
// Every non-empty speakable line must appear in the display text, except
// the "Moment X of 6" line (the display writes "Moment X/6"). Option
// groups speak the selected line bare, so no voice-only line exists.
static void requireSubset(const std::string& speak,const std::string& display,const char* what) {
 for(const auto& line:linesOf(speak)) {
  if(line.empty()) continue;
  if(line.rfind("Moment ",0)==0) continue;
  std::string probe=line;
  // Player-prefixed lines ("P1 (June): <text>") name the speaker; the display
  // carries the text without the prefix, so check the remainder.
  if(probe.size()>3 && probe[0]=='P' && probe[1]>='0' && probe[1]<='9') {
   const std::size_t cut=probe.find(": ");
   if(cut!=std::string::npos) probe=probe.substr(cut+2);
  }
  require(contains(display,probe),what);
 }
}
static void testQueue() {
 VoiceQueue objective;
 objective.announceFrame("GENO: Listen.","Quest: Take the west gate.");
 require(objective.text=="GENO: Listen.","quest waits for dialogue");
 objective.announceFrame("","Quest: Take the west gate.");
 const auto westSequence=objective.sequence;
 objective.announceFrame("","Quest: Take the west gate.");
 require(objective.sequence==westSequence && objective.text=="Quest: Take the west gate.","steady quest speaks once without stopping itself");
 objective.announceFrame("","");
 objective.announceFrame("","Quest: Take the west gate.");
 require(objective.sequence==westSequence,"closing a modal does not repeat the quest");
 objective.announceFrame("","Quest: Take the south gate.");
 require(objective.sequence==westSequence+1 && objective.text=="Quest: Take the south gate.","a changed objective is spoken in full");
 VoiceQueue q;
 require(q.sequence==0 && q.stopSequence==0 && q.text.empty(),"queue: fresh queue is empty at sequence 0");
 q.announce("");
 require(q.sequence==0 && q.stopSequence==0 && q.text.empty(),"queue: announcing empty on a fresh queue is a no-op");
 q.announce("A");
 require(q.sequence==1 && q.stopSequence==0 && q.text=="A","queue: first utterance takes sequence 1");
 q.announce("A");
 require(q.sequence==1 && q.text=="A","queue: repeating the same text is a no-op (no re-speak)");
 q.announce("B");
 require(q.sequence==2 && q.text=="B","queue: a different line replaces and advances the sequence (advance-interrupt)");
 q.announce("");
 require(q.sequence==2 && q.stopSequence==1 && q.text.empty(),"queue: announcing empty clears and bumps the stop sequence");
 q.announce("");
 require(q.sequence==2 && q.stopSequence==1,"queue: announcing empty on an empty queue is a no-op");
 q.announce("A");
 require(q.sequence==3 && q.text=="A","queue: re-presenting a line after a stop re-speaks it with a new sequence");
 q.stop();
 require(q.sequence==3 && q.stopSequence==2 && q.text.empty(),"queue: stop clears and bumps the stop sequence");
 q.stop();
 require(q.stopSequence==2,"queue: stop on an empty queue is idempotent");
 q.announce("X");
 q.stop();
 q.announce("X");
 require(q.sequence==5 && q.stopSequence==3 && q.text=="X","queue: stop then re-announce re-speaks");
 // Alternating lines advance the sequence every flip; the stop sequence
 // stays put while text is present.
 VoiceQueue flip;
 for(int i=0;i<50;i++) flip.announce(i%2?"B":"A");
 require(flip.sequence==50 && flip.stopSequence==0 && flip.text=="B","queue: 50 alternating announcements advance the sequence each time");
 // Whitespace differences are real differences (exact equality).
 VoiceQueue ws;
 ws.announce("A"); ws.announce("A ");
 require(ws.sequence==2,"queue: trailing whitespace makes a different utterance");
 // Long text and newlines/unicode survive verbatim.
 VoiceQueue big;
 const std::string blob(10000,'x');
 big.announce(blob);
 require(big.sequence==1 && big.text==blob,"queue: 10KB text stored verbatim");
 big.announce("line1\nline2\n\xe3\x81\x82");
 require(big.sequence==2 && big.text=="line1\nline2\n\xe3\x81\x82","queue: newlines and multibyte text stored verbatim");
 // A fresh Session restarts the queue at 0 (Java observes the restart
 // as a change via the != comparison).
 HEAP_SESSION(s);
 s.voice.announce("hello");
 require(s.voice.sequence==1,"queue: session queue advances");
 s=Session{};
 require(s.voice.sequence==0 && s.voice.stopSequence==0 && s.voice.text.empty(),"queue: a fresh Session restarts the queue at 0");
}
// The changed-lines delta (TTS limit fix): the queue speaks only what
// changed between consecutive derivations. A menu move re-speaks the
// newly selected line alone; an open, a surface change, and a pure
// deletion speak whole; the tracked full text stays the no-op key.
static void testQueueDelta() {
 // The delta helper on its own: one changed middle line.
 require(voiceDeltaText("A\nB\nC","A\nX\nC")=="X","delta: one changed middle line speaks alone");
 require(voiceDeltaText("A\nB","A\nB\nC")=="C","delta: an appended line speaks alone");
 require(voiceDeltaText("A\nB\nC","A\nC")=="A\nC","delta: a pure deletion falls back to the whole new text");
 require(voiceDeltaText("A\nB","X\nY")=="X\nY","delta: no shared lines speaks whole");
 require(voiceDeltaText("","A\nB")=="A\nB","delta: no old text speaks whole");
 require(voiceDeltaText("A","A ")== "A ","delta: a whitespace-only change speaks the whole new text");
 require(voiceDeltaText("H\nS1\nF","H\nS2\nF")=="S2","delta: a changed selection between shared lines speaks alone");
 // A scripted menu nav sequence through the queue: open speaks heading
 // plus selection, each move speaks only the new selection, and
 // re-deriving the same frame never re-speaks.
 VoiceQueue q;
 q.announce("COOKING\nSTAGE 1 OF 5: BROTH\nPick the broth foundation.\nShoyu Tare");
 require(q.sequence==1 && q.text=="COOKING\nSTAGE 1 OF 5: BROTH\nPick the broth foundation.\nShoyu Tare","delta: opening a menu speaks heading plus selection");
 q.announce("COOKING\nSTAGE 1 OF 5: BROTH\nPick the broth foundation.\nShoyu Tare");
 require(q.sequence==1,"delta: re-deriving the open menu is a no-op");
 q.announce("COOKING\nSTAGE 1 OF 5: BROTH\nPick the broth foundation.\nShio Tare");
 require(q.sequence==2 && q.text=="Shio Tare","delta: first move speaks only the new selection");
 q.announce("COOKING\nSTAGE 1 OF 5: BROTH\nPick the broth foundation.\nMiso Tare");
 require(q.sequence==3 && q.text=="Miso Tare","delta: second move speaks only the new selection");
 q.announce("COOKING\nSTAGE 1 OF 5: BROTH\nPick the broth foundation.\nMiso Tare");
 require(q.sequence==3 && q.text=="Miso Tare","delta: the delta never re-announces the next identical frame");
 // A prompt appearing in the guide speaks only the new line.
 VoiceQueue g;
 g.announce("Next: find the counter.\nTip: Dodge mounts your scooter (2x walking speed).");
 g.announce("Next: find the counter.\nP1 (June): talk to Mara.\nTip: Dodge mounts your scooter (2x walking speed).");
 require(g.sequence==2 && g.text=="P1 (June): talk to Mara.","delta: an appearing prompt speaks alone");
 // A stop clears the tracked text: the next announcement speaks whole.
 g.stop();
 require(g.stopSequence==1 && g.text.empty(),"delta: stop clears the utterance");
 g.announce("Next: find the counter.\nP1 (June): talk to Mara.\nTip: Dodge mounts your scooter (2x walking speed).");
 require(g.sequence==3 && g.text=="Next: find the counter.\nP1 (June): talk to Mara.\nTip: Dodge mounts your scooter (2x walking speed).","delta: re-announcing after a stop speaks whole");
 // A surface change with no shared lines speaks whole.
 VoiceQueue s;
 s.announce("Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson\nListen.");
 s.announce("WORLD MAP\nCurrent area: Market");
 require(s.sequence==2 && s.text=="WORLD MAP\nCurrent area: Market","delta: a surface change speaks whole");
}
static void testOpening() {
 // Fresh session: dialogue line 0 (the default stage is Dialogue),
 // minus the "Order so far" status line the display appends.
 HEAP_SESSION(s);
 require(speakableTextAllSurfaces(s,1)==std::string(kOpeningScript[0].speaker)+": "+kOpeningScript[0].text,"opening: fresh session speaks dialogue line 0");
 require(!contains(speakableTextAllSurfaces(s,1),"Order so far"),"opening: fresh session speakable excludes the order status line");
 require(speakableTextAllSurfaces(s,1)==voiceOpeningText(s.opening,s.tutorialOfferDue()),"opening: speakable delegates to the opening branch");
 s.opening.stage=OpeningStage::OutsideMarket; s.opening.arrivalPage=kArrivalPages;
 require(speakableTextAllSurfaces(s,1)=="160 GREEN STREET | Walk with the left stick through the lit center doorway."+tutorialOfferLine(),"opening: walking outside speaks the green street line");
 // Arrival pages: story plus the offer line on every page while due
 // (H-FH-1 re-offer), no read-gate footer.
 s.opening=MarketOpening::newGame();
 require(s.opening.arrivalActive(),"opening: newGame arms the arrival");
 for(int page=0;page<kArrivalPages;page++) {
  s.opening.arrivalPage=page; s.opening.arrivalTicks=0;
  const std::string first=speakableTextAllSurfaces(s,1);
  require(first==std::string(kArrivalStory[static_cast<std::size_t>(page)])+tutorialOfferLine(),"opening: arrival page speaks the story plus the re-offered tutorial offer");
  require(!contains(first,"Page "), "opening: arrival speakable has no page footer");
  s.opening.arrivalTicks=89;
  require(speakableTextAllSurfaces(s,1)==first,"opening: arrival speakable is stable before the read gate");
  s.opening.arrivalTicks=90;
  require(speakableTextAllSurfaces(s,1)==first,"opening: arrival speakable is stable across the read-gate flip (footer excluded)");
  s.opening.arrivalTicks=1000;
  require(speakableTextAllSurfaces(s,1)==first,"opening: arrival speakable is stable long after the read gate");
 }
 // The offer line disappears once the tutorial is decided.
 s.opening.arrivalPage=0; s.opening.arrivalTicks=0; s.tutorial.decided=true;
 require(speakableTextAllSurfaces(s,1)==std::string(kArrivalStory[0]),"opening: no offer line once the tutorial is decided");
 s.tutorial.decided=false;
 // Dialogue lines: speaker + text, no "Order so far" status line.
 s.opening.arrivalPage=kArrivalPages; s.opening.stage=OpeningStage::Dialogue;
 for(int line=0;line<kOpeningLineCount;line++) {
  s.opening.line=line; s.opening.selection=0; s.opening.firstChoice=0; s.opening.secondChoice=0;
  const auto& l=kOpeningScript[static_cast<std::size_t>(line)];
  const std::string speak=voiceOpeningText(s.opening,false);
  const std::string display=openingText(s.opening);
  require(!speak.empty(),"opening: every dialogue line speaks");
  require(!contains(speak,"Order so far"),"opening: dialogue speakable excludes the order status line");
  requireSubset(speak,display,"opening: dialogue speakable lines appear in the display text");
  if(line==kOpeningFirstChoiceLine+1) {
   require(speak==std::string(l.speaker)+": "+kOpeningFirstResponses[0],"opening: first response line speaks the chosen response");
  } else if(line==kOpeningSecondChoiceLine+1) {
   require(speak==std::string(l.speaker)+": "+kOpeningSecondResponses[0],"opening: second response line speaks the chosen response");
  } else if(l.choices==0) {
   require(speak==std::string(l.speaker)+": "+openingLineBody(line,0,0,makePartyView(1u)),"opening: plain line speaks speaker plus text");
  }
 }
 // First choice: the speaker line plus the selected option only; the
 // unselected options never speak, and moving the selection changes
 // only the option line (the queue delta speaks that line alone).
 s.opening.line=kOpeningFirstChoiceLine;
 for(int sel=0;sel<4;sel++) {
  s.opening.selection=sel;
  const std::string speak=voiceOpeningText(s.opening,false);
  for(int i=0;i<4;i++) {
   if(i==sel) require(contains(speak,kOpeningFirstOptions[static_cast<std::size_t>(i)]),"opening: first choice speaks the selected option");
   else require(!contains(speak,kOpeningFirstOptions[static_cast<std::size_t>(i)]),"opening: first choice never speaks an unselected option");
  }
  require(!contains(speak,"Selected:"),"opening: first choice has no Selected line");
  require(!contains(speak,"> "),"opening: choice speakable has no selection markers");
 }
 // Second choice: the selected option only, selection clamped.
 s.opening.line=kOpeningSecondChoiceLine;
 for(int sel=0;sel<3;sel++) {
  s.opening.selection=sel;
  const std::string speak=voiceOpeningText(s.opening,false);
  for(int i=0;i<3;i++) {
   if(i==sel) require(contains(speak,kOpeningSecondOptions[static_cast<std::size_t>(i)]),"opening: second choice speaks the selected option");
   else require(!contains(speak,kOpeningSecondOptions[static_cast<std::size_t>(i)]),"opening: second choice never speaks an unselected option");
  }
 }
 s.opening.selection=99;
 require(contains(voiceOpeningText(s.opening,false),kOpeningSecondOptions[2]),"opening: out-of-range selection clamps to the last option");
 s.opening.selection=-5;
 require(contains(voiceOpeningText(s.opening,false),kOpeningSecondOptions[0]),"opening: negative selection clamps to the first option");
 // Response lines follow the recorded choices, clamped.
 s.opening.line=kOpeningFirstChoiceLine+1;
 for(int c=0;c<4;c++) { s.opening.firstChoice=c; require(contains(voiceOpeningText(s.opening,false),kOpeningFirstResponses[static_cast<std::size_t>(c)]),"opening: first response follows the recorded choice"); }
 s.opening.firstChoice=99;
 require(contains(voiceOpeningText(s.opening,false),kOpeningFirstResponses[3]),"opening: out-of-range first choice clamps");
 s.opening.line=kOpeningSecondChoiceLine+1;
 for(int c=0;c<3;c++) { s.opening.secondChoice=c; require(contains(voiceOpeningText(s.opening,false),kOpeningSecondResponses[static_cast<std::size_t>(c)]),"opening: second response follows the recorded choice"); }
 s.opening.secondChoice=-1;
 require(contains(voiceOpeningText(s.opening,false),kOpeningSecondResponses[0]),"opening: negative second choice clamps");
 // Out-of-range lines are silent, never an out-of-bounds read.
 s.opening.line=kOpeningLineCount;
 require(voiceOpeningText(s.opening,false).empty(),"opening: line past the end is silent");
 s.opening.line=-1;
 require(voiceOpeningText(s.opening,false).empty(),"opening: negative line is silent");
 // Entrance bands: three texts, stable within each band.
 s.opening.stage=OpeningStage::Entrance;
 const char* bands[3]={"THE MARKET GOES QUIET","SOMETHING GOLDEN DROPS IN","EGGS EVERYWHERE"};
 const int edges[4]={0,80,160,241}; // depth5: past the entrance clock is corrupt and fails closed, not a fourth band
 for(int b=0;b<3;b++) {
  std::string first;
  for(int t=edges[b];t<edges[b+1];t+=37) {
   s.opening.entranceTicks=t;
   const std::string speak=voiceOpeningText(s.opening,false);
   require(contains(speak,bands[b]),"opening: entrance band speaks its title");
   if(first.empty()) first=speak; else require(speak==first,"opening: entrance speakable is stable within its band");
  }
 }
 // Walking inside: near the counter prompts the order, far away prompts
 // the search. The counter test is positional, not textual.
 s.opening.stage=OpeningStage::InsideMarket; s.opening.arrivalPage=kArrivalPages;
 s.opening.walkers[0].x=0; s.opening.walkers[0].z=0;
 require(voiceOpeningText(s.opening,false).find("Chef Geno is waiting at the ramen counter at the far end.")==0,"opening: entry guidance directs the player to Chef Geno");
 s.opening.walkers[0].x=0; s.opening.walkers[0].z=-2;
 require(voiceOpeningText(s.opening,false)=="KURU KURU RAMEN\nPress Confirm (X) to order one bowl.","opening: near the counter speaks the order line");
 // Fight stage: the opening branch yields to the fight branch.
 s.opening.stage=OpeningStage::Fight;
 require(voiceOpeningText(s.opening,false).empty(),"opening: fight stage is silent in the opening branch");
 // Out-of-range arrival pages are silent, never an out-of-bounds read.
 s.opening.stage=OpeningStage::OutsideMarket; s.opening.arrivalPage=-1;
 require(voiceOpeningText(s.opening,false).empty(),"opening: negative arrival page is silent");
 s.opening.arrivalPage=kArrivalPages; // arrivalActive false: walking line, not a crash
 require(!voiceOpeningText(s.opening,false).empty(),"opening: arrival page past the end falls back to walking");
}
static void testTutorial() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 // Every lesson speaks its card whole; placeholders stay for Java to
 // resolve with the player's real bindings.
 for(int i=0;i<12;i++) {
  s.tutorial.active=true; s.tutorial.lesson=static_cast<TutorialLesson>(i);
  const std::string speak=speakableTextAllSurfaces(s,15);
  require(!speak.empty(),"tutorial: every lesson speaks");
  require(speak==tutorialText(s.tutorial),"tutorial: lesson speakable equals the lesson card");
  requireSubset(speak,tutorialText(s.tutorial),"tutorial: lesson lines appear in the card");
 }
 // The charge lesson changes when the ready line appears, and only then.
 s.tutorial.active=true; s.tutorial.lesson=TutorialLesson::Charge;
 s.tutorial.chargeReadySeen=false;
 const std::string before=speakableTextAllSurfaces(s,15);
 s.tutorial.chargeReadySeen=true;
 const std::string after=speakableTextAllSurfaces(s,15);
 require(before!=after,"tutorial: charge ready line changes the speakable once");
 require(after==tutorialText(s.tutorial),"tutorial: charge speakable still equals the card");
 // The done lesson speaks the completion card.
 s.tutorial.lesson=TutorialLesson::Done;
 require(speakableTextAllSurfaces(s,15)==tutorialText(s.tutorial),"tutorial: done lesson speaks the completion card");
 // Inactive tutorial falls through to the world branch.
 s.tutorial.active=false;
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"tutorial: inactive tutorial falls through to the guide");
}
static void testChat() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 // All six speakers, all three variants: the line verbatim, winning over
 // the guide, a subset of the display chat text.
 for(int speaker=0;speaker<6;speaker++) for(int variant=0;variant<3;variant++) {
  s.chats.turn.active=true; s.chats.speaker=speaker; s.chats.variant=variant; s.chats.cookOverride=nullptr;
  const std::string expected=kChatLines[static_cast<std::size_t>(speaker)][static_cast<std::size_t>(variant)];
  require(voiceChatLine(s.chats)==expected,"chat: line is verbatim as authored");
  require(speakableTextAllSurfaces(s,15)==expected,"chat: chat line wins over the guide");
  requireSubset(expected,chatText(s.chats),"chat: line appears in the display chat text");
 }
 // The cook's third line excludes the repeated cat safety notice.
 s.chats.turn.active=true; s.chats.speaker=0; s.chats.variant=2; s.chats.cookOverride=nullptr;
 require(!contains(speakableTextAllSurfaces(s,15),kCatSafetyNotice),"chat: cook third line excludes the safety notice");
 require(contains(chatText(s.chats),kCatSafetyNotice),"chat: display still carries the safety notice (voice-only exclusion)");
 // The cook override replaces the rotating line; it never applies to
 // other speakers.
 s.chats.variant=0; s.chats.cookOverride="OVERRIDE LINE";
 require(speakableTextAllSurfaces(s,15)=="OVERRIDE LINE","chat: cook override speaks");
 s.chats.speaker=3;
 require(speakableTextAllSurfaces(s,15)==std::string(kChatLines[3][0]),"chat: override is ignored for other speakers");
 s.chats.cookOverride=nullptr;
 // Inactive and out-of-range chats are silent, never out-of-bounds.
 s.chats.turn.active=false;
 require(voiceChatLine(s.chats).empty(),"chat: inactive chat is silent");
 s.chats.turn.active=true; s.chats.speaker=6;
 require(voiceChatLine(s.chats).empty(),"chat: speaker past the end is silent");
 s.chats.speaker=-1;
 require(voiceChatLine(s.chats).empty(),"chat: negative speaker is silent");
 s.chats.speaker=0; s.chats.variant=3;
 require(voiceChatLine(s.chats).empty(),"chat: variant past the end is silent");
 // Advance-interrupt end to end: open, speak, acknowledge, fall back.
 s.chats.close();
 require(s.chats.open(0,0),"chat: open succeeds");
 s.voice.announce(speakableTextAllSurfaces(s,15));
 require(s.voice.sequence==1 && s.voice.text==std::string(kChatLines[0][0]),"chat: opened line is announced once");
 Inputs in=idle();
 for(int t=0;t<25;t++) s.chats.step(in,15);
 require(s.chats.active(),"chat: idle ticks do not close the chat");
 in[0].interact=true;
 s.chats.step(in,15);
 require(!s.chats.active(),"chat: confirm after the minimum ticks closes the chat");
 s.voice.announce(speakableTextAllSurfaces(s,15));
 require(s.voice.sequence==2 && s.voice.text==voiceGuideText(s,15),"chat: closing advances to the guide (advance-interrupt)");
}
static void testWinter() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Canal,15);
 s.winter.progress.talk();
 s.winter.progress.stage=0; s.winter.progress.ready=true; s.winter.progress.visits=1;
 const std::string first=speakableTextAllSurfaces(s,15);
 require(contains(first,"TWO BOWLS, ONE WINTER"),"winter: title speaks");
 require(contains(first,"Moment 0 of 6"),"winter: moment position speaks");
 require(contains(first,kWinterStory[0].title),"winter: node title speaks");
 require(contains(first,kWinterStory[0].text),"winter: node text speaks");
 require(contains(first,"Listen without interrupting") && !contains(first,"Give them room to talk"),"winter: only the selected choice speaks");
 require(!contains(first,"Selected:"),"winter: no Selected line");
 require(!contains(first,"Cross/R1"),"winter: continue footer is excluded");
 requireSubset(first,winterText(s.winter,s.world,15),"winter: speakable lines appear in the display text");
 s.winter.progress.selection=1;
 const std::string moved=speakableTextAllSurfaces(s,15);
 require(contains(moved,"Give them room to talk") && !contains(moved,"Listen without interrupting"),"winter: the moved selection speaks alone");
 s.winter.progress.ready=false;
 const std::string reread=speakableTextAllSurfaces(s,15);
 require(!contains(reread,"Listen without interrupting") && !contains(reread,"Give them room to talk"),"winter: reread has no choices to speak");
 require(contains(reread,kWinterStory[0].text),"winter: reread still speaks the node");
 s.winter.progress.ready=true; s.winter.progress.stage=3;
 require(contains(speakableTextAllSurfaces(s,15),"Moment 3 of 6"),"winter: later moment position speaks");
 require(contains(speakableTextAllSurfaces(s,15),kWinterStory[3].text),"winter: later node speaks");
 s.winter.progress.stage=kCustomerScenes; s.winter.progress.ready=false;
 const std::string done=speakableTextAllSurfaces(s,15);
 require(contains(done,"STORY COMPLETE - their shared home and Pip's adoption persist."),"winter: completion line speaks");
 requireSubset(done,winterText(s.winter,s.world,15),"winter: completion speakable lines appear in the display text");
 // Year two: the continuation arc, its own table and completion line.
 s.winter.progress.active=false;
 s.winter.continuation.talk();
 s.winter.continuation.stage=2; s.winter.continuation.ready=true; s.winter.continuation.visits=3;
 const std::string yearTwo=speakableTextAllSurfaces(s,15);
 require(contains(yearTwo,"TWO BOWLS, ANOTHER WINTER"),"winter: year-two title speaks");
 require(contains(yearTwo,"Moment 2 of 6"),"winter: year-two moment position speaks");
 require(contains(yearTwo,kWinterYearTwo[2].text),"winter: year-two node speaks");
 s.winter.continuation.stage=kCustomerScenes; s.winter.continuation.ready=false;
 require(contains(speakableTextAllSurfaces(s,15),"STORY COMPLETE - their second year, shared home, and Pip's adoption persist."),"winter: year-two completion line speaks");
 // Inactive arc (direct call): the table line plus the eligibility /
 // proximity line for each state.
 WinterRomance fresh;
 DistrictWorld world;
 world.enter(15); world.area=AreaId::Canal;
 const std::string idleArc=voiceWinterText(fresh,world,15);
 require(contains(idleArc,"Mira and Eli's table"),"winter: inactive arc speaks the table line");
 require(contains(idleArc,"They are living between visits."),"winter: fresh arc speaks the between-visits line");
 fresh.progress.visits=1;
 const std::string awayArc=voiceWinterText(fresh,world,15);
 require(contains(awayArc,"Walk toward their table to observe."),"winter: eligible arc far from the table speaks the walk-toward line");
 world.walkers[0].x=-3; world.walkers[0].z=2.4f;
 const std::string nearArc=voiceWinterText(fresh,world,15);
 require(contains(nearArc,"A moment is available here."),"winter: eligible arc at the table speaks the availability line");
 // Canal and exploring gates.
 world.area=AreaId::Market;
 require(voiceWinterText(fresh,world,15).empty(),"winter: silent outside the Canal");
 world.area=AreaId::Canal; world.exploring=false;
 require(voiceWinterText(fresh,world,15).empty(),"winter: silent while not exploring");
}
static void testGuide() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 const std::string guide=voiceGuideText(s,15);
 const std::string display=s.explorationGuideText(15);
 requireSubset(guide,display,"guide: speakable lines appear in the display guide");
 require(guide.size()<display.size(),"guide: speakable is strictly smaller than the display guide");
 require(!contains(guide,"Stay together"),"guide: tether status is excluded");
 require(!contains(guide,"Nearby:"),"guide: nearby profiles are excluded");
 require(!contains(guide,"Press Square (Collect) to return to the Market."),"guide: no retreat line in the Market");
 HEAP_SESSION(c);
 exploreIn(c,AreaId::Canal,15);
 require(contains(voiceGuideText(c,15),"Press Square (Collect) to return to the Market."),"guide: retreat line speaks outside the Market");
 // Gate prompts stay silent (TTS limit fix): standing at a gate names
 // the place beyond it, and speaking that reads every place passed.
 // The display still carries the prompt; only the voice drops it.
 HEAP_SESSION(gate);
 exploreIn(gate,AreaId::Market,15);
 gate.world.walkers[0].x=6.5f; gate.world.walkers[0].z=0.f;
 require(!gate.gatePromptLines(15).empty(),"guide: the gate prompt exists at the gate");
 require(contains(gate.gatePromptLines(15),"East street: ???. Walk east to go."),"guide: the gate prompt hides the unvisited destination");
 require(!contains(voiceGuideText(gate,15),"AT GATE"),"guide: gate prompts stay silent");
 require(!contains(voiceGuideText(gate,15),"Cross to travel") && !contains(voiceGuideText(gate,15),"to go."),"guide: no travel-to line speaks at a gate");
 require(contains(gate.explorationGuideText(15),"AT GATE"),"guide: the display still carries the gate prompt");
 // Stability: 3600 idle ticks (a full in-game hour of clock advance)
 // must not change the speakable or re-announce.
 HEAP_SESSION(st);
 exploreIn(st,AreaId::Market,15);
 st.brothWalkers.lastEventDay=st.clock.day; // one walker event per day: block spawns
 Inputs in=idle();
 for(int t=0;t<300;t++) st.step(in,15); // drain any arrival banner
 const std::string base=speakableTextAllSurfaces(st,15);
 st.voice.announce(base);
 for(int t=0;t<3600;t+=60) {
  for(int k=0;k<60;k++) st.step(in,15);
  require(speakableTextAllSurfaces(st,15)==base,"guide: speakable is stable over 3600 idle ticks");
  st.voice.announce(speakableTextAllSurfaces(st,15));
 }
 require(st.voice.sequence==1,"guide: no re-announcement over 3600 idle ticks (clock and status excluded)");
}
static void testAmbientAndGeno() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 s.ambientText="FERN: The market smells like rain and broth."; s.ambientTextTicks=240;
 require(speakableTextAllSurfaces(s,15)==s.ambientText,"ambient: ambient line beats the guide");
 s.ambientTextTicks=0;
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"ambient: expired ambient falls back to the guide");
 s.ambientText=""; s.ambientTextTicks=240;
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"ambient: empty ambient falls back to the guide");
 // Arrival banners speak the area name only (TTS limit fix): the
 // objective/arrival line under the name stays silent, so travel
 // announces the arrival once and nothing more.
 HEAP_SESSION(arr);
 exploreIn(arr,AreaId::Market,15);
 arr.showArrivalBanner(1u);
 require(arr.ambientTextTicks>0,"ambient: the arrival banner arms its timer");
 require(speakableTextAllSurfaces(arr,15)==std::string("Now entering ")+areaShortName(AreaId::Market)+".","ambient: the arrival banner speaks the Now entering line only");
 require(contains(arr.ambientText,"\n"),"ambient: the banner still carries its second line on display");
 HEAP_SESSION(arrCanal);
 exploreIn(arrCanal,AreaId::Canal,15);
 arrCanal.showArrivalBanner(1u);
 require(speakableTextAllSurfaces(arrCanal,15)==std::string("Now entering ")+areaShortName(AreaId::Canal)+".","ambient: the Canal arrival speaks the Now entering line only");
 // A banner whose first line names a DIFFERENT area is not this
 // area's arrival banner and speaks whole.
 HEAP_SESSION(other);
 exploreIn(other,AreaId::Market,15);
 other.ambientText=std::string(kAreas[static_cast<std::size_t>(AreaId::Canal)].name)+"\nSomething about the Canal.";
 other.ambientTextTicks=240;
 require(speakableTextAllSurfaces(other,15)==other.ambientText,"ambient: a foreign area name speaks whole");
 s.ambientText="GENO: Listen."; s.ambientTextTicks=240;
 s.genoScene.active=true; s.genoScene.ticks=0; s.genoScene.armed=false;
 require(speakableTextAllSurfaces(s,15)=="Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson\nGENO: Listen.\nListen to Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen). Controls are paused.","geno: lesson speaks with the paused control line");
 s.genoScene.armed=true;
 require(speakableTextAllSurfaces(s,15)=="Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson\nGENO: Listen.\nListen to Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen). Controls are paused.","geno: armed lesson inside the listen window still speaks the paused line");
 s.genoScene.ticks=400;
 require(speakableTextAllSurfaces(s,15)=="Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson\nGENO: Listen.\nPress Confirm to explore Worcester.","geno: armed lesson past the listen window speaks the confirm line");
 s.genoScene.armed=false;
 require(speakableTextAllSurfaces(s,15)=="Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson\nGENO: Listen.\nRelease all controls, then press Confirm to explore Worcester.","geno: unarmed lesson past the listen window speaks the release line");
 s.genoScene.ticks=359;
 require(contains(speakableTextAllSurfaces(s,15),"Controls are paused."),"geno: tick 359 is still the listen window");
 s.genoScene.ticks=360;
 require(contains(speakableTextAllSurfaces(s,15),"Release all controls"),"geno: tick 360 leaves the listen window");
 s.ambientText=""; s.genoScene.ticks=0; s.genoScene.armed=false;
 require(speakableTextAllSurfaces(s,15)=="Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson\n\nListen to Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen). Controls are paused.","geno: empty ambient keeps the display's composition shape");
}
static void testFortune() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 s.fortune=FortuneEncounter::mainStory();
 s.progress.genoGreeted=true; s.world.visited=7;
 for(int page=0;page<3;page++) {
  s.fortune.page=page;
  const auto& node=kFortuneScene[static_cast<std::size_t>(page)];
  const std::string expected=std::string("A RAMEN READING | ")+node.title+"\n"+node.text;
  require(speakableTextAllSurfaces(s,15)==expected,"fortune: page speaks title plus text");
  requireSubset(expected,fortuneText(s.fortune),"fortune: speakable lines appear in the display text");
  require(!contains(expected,"Cross/R1"),"fortune: continue footer is excluded");
 }
 s.fortune.page=3;
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"fortune: completed fortune falls through to the guide");
 s.fortune.page=99;
 const auto& last=kFortuneScene[2];
 require(speakableTextAllSurfaces(s,15)==std::string("A RAMEN READING | ")+last.title+"\n"+last.text,"fortune: corrupt page clamps to the last page (the display would read out of bounds)");
 s.fortune.page=0; s.progress.genoGreeted=false; s.world.visited=0;
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"fortune: unestablished page 0 is not blocking");
 s.fortune.page=1;
 require(contains(speakableTextAllSurfaces(s,15),"A RAMEN READING"),"fortune: page past 0 blocks without establishment");
 s.opening.stage=OpeningStage::OutsideMarket; s.opening.arrivalPage=kArrivalPages; s.world.exploring=false;
 require(speakableTextAllSurfaces(s,15)=="160 GREEN STREET | Walk with the left stick through the lit center doorway."+tutorialOfferLine(),"fortune: outside-market stage suppresses the fortune branch");
}
static void testModalShape() {
 require(voiceShapeModalText("Line one\nCross/R1: back to the counter\nLine two",false)=="Line one\nLine two","shape: Cross/R1 footer dropped");
 require(voiceShapeModalText("Line one\nLeft stick up/down: choose | Cross/R1: decide.\nLine two",false)=="Line one\nLine two","shape: Left stick footer dropped");
 require(voiceShapeModalText("STAGE 3 OF 5: HEAT | hints\nHeat [####----------------] 80 | Band 60-80 | Doneness 10% | Scorch 0%\n",false)=="STAGE 3 OF 5: HEAT","shape: heat meter dropped and heading stripped");
 require(voiceShapeModalText("PRESSURE CHALLENGE | Up/Down: parameter | Confirm: run\nBody",false)=="PRESSURE CHALLENGE\nBody","shape: challenge heading stripped");
 require(voiceShapeModalText("[The Perfect Pressure] Batch 1 of 3 (3 left) | Up/Down: dial | Confirm: run\nBody",false)=="[The Perfect Pressure] Batch 1 of 3 (3 left)\nBody","shape: retitled challenge heading stripped (cf2b1ae3)");
 require(voiceShapeModalText("STAGE 1 OF 5: BROTH | Up/Down: choose\nBody",false)=="STAGE 1 OF 5: BROTH\nBody","shape: stage heading stripped");
 require(voiceShapeModalText("COOKING AT THE KURU KURU COUNTER | The cook shows you the pot.",false)=="COOKING AT THE KURU KURU COUNTER | The cook shows you the pot.","shape: cooking header kept whole");
 require(voiceShapeModalText("> Alpha\n  Beta\n  Gamma",false)=="Alpha","shape: an option group speaks its marked line only");
 require(voiceShapeModalText("  Alpha\n> Beta\n  Gamma",false)=="Beta","shape: a moved cursor speaks its line only");
 require(voiceShapeModalText("> Only action",false)=="Only action","shape: lone action speaks plainly");
 require(voiceShapeModalText("Intro\n> One\n  Two\nMiddle\n> Three\n  Four",false)=="Intro\nOne\nMiddle\nThree","shape: each option group speaks its marked line only");
 require(voiceShapeModalText("> P1 pick\n> P2 pick\n  Unpicked",false)=="P1 pick\nP2 pick","shape: every marked line speaks, unmarked lines stay silent");
 require(voiceShapeModalText("Heading\n  Static one\n  Static two",false)=="Heading\nStatic one\nStatic two","shape: an unmarked indented group is static content and speaks whole");
 require(voiceShapeModalText("Judges:\n - Ann: broth.\n - Bo: noodles.",false)=="Judges:\n - Ann: broth.\n - Bo: noodles.","shape: dash list lines kept verbatim");
 require(voiceShapeModalText(std::string("Before\n")+kCatSafetyNotice+"\nAfter",true)=="Before\nAfter","shape: safety notice dropped mid-text");
 require(voiceShapeModalText(std::string(kCatSafetyNotice)+"\nAfter",true)=="After","shape: safety notice dropped at the start");
 require(voiceShapeModalText(std::string("Before\n")+kCatSafetyNotice,true)=="Before","shape: safety notice dropped at the end");
 require(contains(voiceShapeModalText(std::string("Before\n")+kCatSafetyNotice+"\nAfter",false),kCatSafetyNotice),"shape: safety notice kept when not requested");
 require(voiceShapeModalText("\n\nA\n\nB\n\n",false)=="A\nB","shape: empty lines dropped");
 require(voiceShapeModalText("",false).empty(),"shape: empty display stays empty");
}
static void testChallenge() {
 HEAP_SESSION(s);
 s.opening.stage=OpeningStage::Fight;
 PressureChallenge& c=s.challenge;
 require(speakableTextAllSurfaces(s,15).empty(),"challenge: closed challenge is silent");
 c.open=true;
 const char* names[4]={"Pressure (atm): 2","Duration (min): 12","Heating power: 3","Broth volume (cups): 4"};
 for(int cur=0;cur<4;cur++) {
  c.cursor=cur; c.pressure=2; c.duration=12; c.power=3; c.volume=4; c.lastQuality=-1;
  const std::string speak=speakableTextAllSurfaces(s,15);
  require(contains(speak,"The Perfect Pressure"),"challenge: title speaks (cf2b1ae3 title)");
  require(!contains(speak,"Up/Down"),"challenge: header hints excluded");
  require(contains(speak,"Tune the cooker to 70+ quality"),"challenge: flavor speaks (cf2b1ae3 flavor)");
  for(int n=0;n<4;n++) {
   if(n==cur) require(contains(speak,names[static_cast<std::size_t>(n)]),"challenge: the cursor parameter speaks");
   else require(!contains(speak,names[static_cast<std::size_t>(n)]),"challenge: unselected parameters stay silent until the cursor reaches them");
  }
  require(!contains(speak,"Selected:"),"challenge: no Selected line");
  require(contains(speak,"Optimal is near 2 atm"),"challenge: optimal hint speaks before any run");
  requireSubset(speak,pressureChallengeText(c),"challenge: speakable lines appear in the display text");
 }
 c.cursor=0; c.pressure=3;
 require(contains(speakableTextAllSurfaces(s,15),"Pressure (atm): 3"),"challenge: adjusted value speaks");
 c.lastQuality=85;
 require(contains(speakableTextAllSurfaces(s,15),"Last run: quality 85/100 (success)"),"challenge: successful run speaks");
 c.lastQuality=40;
 require(contains(speakableTextAllSurfaces(s,15),"Last run: quality 40/100 (need 70)"),"challenge: failed run speaks");
 require(contains(speakableTextAllSurfaces(s,15),c.hint()),"challenge: hint speaks after a run");
}
static void testCooking() {
 HEAP_SESSION(s);
 s.opening.stage=OpeningStage::Fight;
 Cooking& c=s.cooking;
 require(speakableTextAllSurfaces(s,15).empty(),"cooking: closed cooking is silent");
 c.open=true;
 c.brothOptions={0,1,2}; c.tareOptions={3,4}; c.oilOptions={-1,6}; c.toppingOptions={-1,5};
 c.orderHint="Mabel's old way";
 c.headCook=0;
 c.stage=CookingStage::Broth; c.cursor=1;
 std::string speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"COOKING AT THE KURU KURU COUNTER"),"cooking: header speaks");
 require(contains(speak,"ORDER: Mabel's old way"),"cooking: order hint speaks");
 require(contains(speak,"Head cook: "+playerLabel(0)),"cooking: head cook speaks");
 require(contains(speak,"STAGE 1 OF 5: BROTH"),"cooking: stage heading speaks");
 require(!contains(speak,"Up/Down: choose"),"cooking: stage hints excluded");
 for(int idx:{0,1,2}) {
  if(idx==1) require(contains(speak,kIngredients[idx].name),"cooking: the cursor broth speaks");
  else require(!contains(speak,kIngredients[idx].name),"cooking: unselected broths stay silent");
 }
 require(!contains(speak,"Selected:"),"cooking: no Selected line");
 requireSubset(speak,cookingText(c,15),"cooking: broth speakable lines appear in the display text");
 c.houseLesson=true;
 require(contains(speakableTextAllSurfaces(s,15),"house Chintan lesson"),"cooking: house lesson instruction speaks");
 c.houseLesson=false;
 c.stage=CookingStage::Noodles; c.cursor=2; c.textureTarget=0; c.notice=2;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"STAGE 2 OF 5: NOODLES"),"cooking: noodles heading speaks");
 require(contains(speak,"Target texture: "+std::string(cookingTextureName(0))),"cooking: texture target speaks");
 require(contains(speak,"The last pot scorched past saving."),"cooking: scorch notice speaks");
 c.stage=CookingStage::Heat; c.chosenBroth=0; c.temperature=80; c.doneness=10; c.scorch=0; c.notice=0;
 const std::string heatBase=speakableTextAllSurfaces(s,15);
 require(contains(heatBase,"STAGE 3 OF 5: HEAT"),"cooking: heat heading speaks");
 require(contains(heatBase,"Band "+std::to_string(cookingHeatBandMin(0))+"-"+std::to_string(cookingHeatBandMax(0))),"cooking: heat band speaks");
 require(!contains(heatBase,"Heat [") && !contains(heatBase,"Doneness 10%") && !contains(heatBase,"Scorch 0%"),"cooking: live meter values excluded (the instruction still names the concepts)");
 for(int t:{0,60,80,100}) for(int d:{0,50,100}) for(int sc:{0,30}) {
  c.temperature=t; c.doneness=d; c.scorch=sc;
  require(speakableTextAllSurfaces(s,15)==heatBase,"cooking: heat speakable frozen across live values");
 }
 c.chosenBroth=27;
 require(contains(speakableTextAllSurfaces(s,15),"Band 75-97"),"cooking: special broth band speaks");
 c.chosenBroth=0;
 c.stage=CookingStage::Tare; c.cursor=0; c.oilCursor=1; c.notice=1;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"STAGE 4 OF 5: TARE AND SEASONING"),"cooking: tare heading speaks");
 require(contains(speak,kIngredients[3].name) && !contains(speak,kIngredients[4].name),"cooking: only the cursor tare speaks");
 require(contains(speak,"Oil: "+std::string(kIngredients[6].name)),"cooking: selected oil speaks");
 require(contains(speak,"Noodles ready. The cook nods at the pot."),"cooking: noodles-ready notice speaks");
 c.oilCursor=0;
 require(contains(speakableTextAllSurfaces(s,15),"Oil: none"),"cooking: no oil speaks");
 c.stage=CookingStage::Assembly; c.cursor=0; c.notice=0;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"STAGE 5 OF 5: ASSEMBLY"),"cooking: assembly heading speaks");
 require(contains(speak,"No topping"),"cooking: none topping speaks");
 require(!contains(speak,kIngredients[5].name),"cooking: the unselected topping stays silent");
 require(!contains(speak,"Selected:"),"cooking: assembly has no Selected line");
 c.stage=CookingStage::Done;
 c.evaluation.grade="S"; c.evaluation.overall=95; c.evaluation.texture=90; c.evaluation.balance=95; c.evaluation.temperature=100; c.evaluation.composition=90; c.evaluation.technique=95;
 c.bowlsCooked=3; c.bestScore=95; c.serveOffered=true;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"YOUR BOWL | S | Overall 95/100"),"cooking: grade speaks");
 require(contains(speak,"Texture 90 | Balance 95"),"cooking: sub-scores speak");
 require(contains(speak,"Bowls cooked: 3 | Best score: 95"),"cooking: bowls summary speaks");
 require(contains(speak,"Confirm: serve it to Mabel"),"cooking: serve prompt speaks");
 c.serveOffered=false;
 require(contains(speakableTextAllSurfaces(s,15),"Confirm or Circle: back to the counter."),"cooking: keep prompt speaks");
 c.stage=CookingStage::Broth; c.restaurantEntry=true; c.competitionEntry=true; c.festivalEntry=true; c.lateNightEntry=true; c.notice=3;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"Signature bowl for the struggling restaurant"),"cooking: restaurant entry speaks");
 require(contains(speak,"Competition entry for the Last Bowl."),"cooking: competition entry speaks");
 require(contains(speak,"Festival amateur competition entry."),"cooking: festival entry speaks");
 require(contains(speak,"A bowl for the chef at 2:13 AM."),"cooking: late-night entry speaks");
 require(contains(speak,"Handoff: "+playerLabel(0)+" takes over the pot."),"cooking: handoff speaks");
}
static void testBuilder() {
 HEAP_SESSION(s);
 s.opening.stage=OpeningStage::Fight;
 s.builder.open=true;
 require(speakableTextAllSurfaces(s,15)=="BOWL BUILDER","builder: heading only with no notices");
 std::array<CharacterLevel,12> levels{}; std::array<PlayerLoadout,12> loadouts{}; std::array<TechniqueMastery,12> mastery{};
 for(int n=1;n<=7;n++) {
  s.builder.notice.fill(0); s.builder.notice[1]=n;
  const std::string speak=speakableTextAllSurfaces(s,15);
  require(contains(speak,"BOWL BUILDER"),"builder: heading speaks with a notice");
  const std::string display=bowlBuilderText(s.builder,levels,loadouts,15,&mastery);
  const std::string line=speak.substr(speak.find('\n')+1);
  require(contains(display,line.substr(line.find(": ")+2)),"builder: notice text appears in the display text");
 }
 s.builder.notice[1]=99; s.builder.notice[2]=-1;
 require(speakableTextAllSurfaces(s,15)=="BOWL BUILDER","builder: out-of-range notices ignored");
 s.builder.notice.fill(0); s.builder.notice[0]=1; s.builder.notice[1]=2; s.builder.notice[3]=6;
 const std::string multi=speakableTextAllSurfaces(s,15);
 require(contains(multi,playerLabel(0)+": Equipped") && contains(multi,playerLabel(1)+": Cannot equip") && contains(multi,playerLabel(3)+": Attribute improved"),"builder: multiple notice lines speak");
 s.builder.notice.fill(0); s.builder.notice[5]=1;
 require(speakableTextAllSurfaces(s,15)=="BOWL BUILDER","builder: absent player's notice stays silent");
 require(contains(speakableTextAllSurfaces(s,63),playerLabel(5)+": Equipped"),"builder: present player's notice speaks");
 s.builder.open=false;
 require(speakableTextAllSurfaces(s,15).empty(),"builder: closed builder is silent");
}
static void testSoy() {
 HEAP_SESSION(s);
 s.opening.stage=OpeningStage::Fight;
 s.progress.shopOpen=true;
 require(speakableTextAllSurfaces(s,15)=="SOY SAUCE CASE","soy: heading only with no notices");
 for(int n=1;n<=3;n++) {
  s.progress.notice.fill(0); s.progress.notice[0]=n;
  const std::string speak=speakableTextAllSurfaces(s,15);
  const std::string display=progressText(s.progress,s.meal,15);
  const std::string line=speak.substr(speak.find('\n')+1);
  require(contains(display,line.substr(line.find(": ")+2)),"soy: notice text appears in the display text");
 }
 s.progress.notice[0]=99;
 require(speakableTextAllSurfaces(s,15)=="SOY SAUCE CASE","soy: out-of-range notice ignored");
 s.progress.notice.fill(0); s.progress.notice[0]=1; s.progress.notice[2]=2;
 const std::string multi=speakableTextAllSurfaces(s,15);
 require(contains(multi,playerLabel(0)+": Not enough tickets") && contains(multi,playerLabel(2)+": Equipped"),"soy: multiple notice lines speak");
 s.progress.shopOpen=false;
 require(speakableTextAllSurfaces(s,15).empty(),"soy: closed soy case is silent");
}
static void testCat() {
 HEAP_SESSION(s);
 s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
 s.story.stage=0;
 require(contains(voiceCatText(s,15),"The market cat has not arrived yet"),"cat: preview speaks the not-arrived line");
 s.story.stage=1;
 require(voiceCatText(s,15)=="MARKET CAT: meet the customer's stray cat","cat: preview speaks the meet line");
 s.cat.menuOpen=true; s.cat.clock=0; s.story.active=false;
 require(contains(voiceCatText(s,15),"Activity: wandering"),"cat: wandering speaks");
 s.cat.clock=5400;
 require(contains(voiceCatText(s,15),"Activity: resting"),"cat: resting speaks");
 s.story.active=true;
 require(contains(voiceCatText(s,15),"Activity: beside customer"),"cat: company speaks");
 // Shelter is unreachable on the voice path: the counter is indoors, so
 // catWeather() is always Calm while the panel is shown (the display has
 // the same property). Pin the mapping directly, and pin that rain at the
 // counter does not change the spoken activity.
 require(s.cat.activity(CatWeather::Inclement,false)==CatActivity::Shelter,"cat: shelter mapping exists");
 s.story.active=false; s.cat.clock=0; s.weather.phase=WeatherPhase::Rain;
 require(contains(voiceCatText(s,15),"Activity: wandering"),"cat: rain at the counter keeps the calm activity");
 require(!contains(voiceCatText(s,15),"sheltering"),"cat: shelter never speaks at the counter");
 s.weather.phase=WeatherPhase::Clear;
 s.cat.temperament=CatTemperament::Cautious;
 require(contains(voiceCatText(s,15),"Temperament: cautious"),"cat: cautious speaks");
 s.cat.temperament=CatTemperament::Social;
 require(contains(voiceCatText(s,15),"Temperament: social"),"cat: social speaks");
 s.cat.adopter=-1;
 require(contains(voiceCatText(s,15),"Not adopted;"),"cat: not-adopted speaks");
 s.cat.adopter=2;
 require(contains(voiceCatText(s,15),"Adopted by P3 / local party"),"cat: adopter speaks");
 s.cat.hunger=45;
 require(!contains(voiceCatText(s,15),"Hunger"),"cat: hunger excluded");
 require(!contains(voiceCatText(s,15),kCatSafetyNotice),"cat: safety notice excluded");
 require(contains(voiceCatText(s,15),"BLOCKED"),"cat: feeding rule speaks");
 require(!contains(voiceCatText(s,15),"Trust"),"cat: trust lines excluded");
 s.cat.result[0]=CatResult::Petted; s.cat.result[1]=CatResult::Fed;
 require(contains(voiceCatText(s,15),playerLabel(0)+": You offer a hand;"),"cat: petted result speaks");
 require(contains(voiceCatText(s,15),playerLabel(1)+": The cook's separate cat-safe ramen is eaten."),"cat: fed result speaks");
 requireSubset(voiceCatText(s,15),catText(s.cat,s.story,15,s.catWeather()),"cat: speakable lines appear in the display text");
 require(speakableTextAllSurfaces(s,15)==voiceCatText(s,15),"cat: counter branch speaks the cat panel alone");
 require(!contains(speakableTextAllSurfaces(s,15),"Hospital") && !contains(speakableTextAllSurfaces(s,15),"young man"),"cat: no hospital append on the cat panel");
}
static void testRestaurant() {
 HEAP_SESSION(s);
 s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
 for(auto& d:s.meal.diners) d.fullness=50;
 s.progress.openingVictory=false;
 require(contains(voiceRestaurantText(s,15),"Look at the menu board"),"restaurant: ordinary greeting speaks");
 s.meal.diners[0].fullness=0;
 require(contains(voiceRestaurantText(s,15),"You look starving"),"restaurant: starving greeting speaks");
 for(auto& d:s.meal.diners) d.fullness=100;
 require(contains(voiceRestaurantText(s,15),"go settle things with that chicken"),"restaurant: all-full greeting speaks");
 s.progress.openingVictory=true;
 require(contains(voiceRestaurantText(s,15),"You earned a quiet minute"),"restaurant: victory all-full greeting speaks");
 s.meal.diners[0].fullness=50;
 require(contains(voiceRestaurantText(s,15),"still talking about that fight"),"restaurant: victory greeting speaks");
 const std::string speak=voiceRestaurantText(s,15);
 require(contains(speak,"KURU KURU RAMEN COUNTER - prices in noodle tickets"),"restaurant: counter name speaks");
 require(!contains(speak,"Woostah") && !contains(speak,"508-555"),"restaurant: address/phone excluded");
 for(const auto& f:kMenu) require(contains(speak,f.name),"restaurant: menu item speaks");
 require(!contains(speak,"Fullness") && !contains(speak,"Tickets") && !contains(speak,"Tray"),"restaurant: diner status excluded");
 s.meal.diners[0].last=MealResult::Ate; s.meal.diners[0].lastItem=0;
 s.meal.diners[1].last=MealResult::Ordered; s.meal.diners[1].lastItem=1;
 require(contains(voiceRestaurantText(s,15),playerLabel(0)+": Ate "+std::string(kMenu[0].name)),"restaurant: ate result speaks");
 require(contains(voiceRestaurantText(s,15),playerLabel(1)+": Ordered "+std::string(kMenu[1].name)),"restaurant: ordered result speaks");
 const std::string rest=voiceRestaurantText(s,15);
 requireSubset(rest.substr(rest.find('\n')+1),restaurantText(s.meal,15,s.progress.openingVictory),"restaurant: speakable lines appear in the display text");
}
static void testCounter() {
 HEAP_SESSION(s);
 s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight; s.world.exploring=false;
 s.story.stage=0;
 s.hospital.stage=HospitalStage::Unseen;
 std::string speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"KURU KURU RAMEN COUNTER"),"counter: restaurant speaks");
 require(contains(speak,"observe the customer"),"counter: story observe prompt speaks");
 require(contains(speak,"The market cat has not arrived yet"),"counter: cat preview speaks");
 require(contains(speak,"Hospital ramen is no good"),"counter: hospital line speaks");
 require(!contains(speak,"WORCESTER WEATHER"),"counter: weather excluded");
 s.customer.open=true;
 require(contains(speakableTextAllSurfaces(s,15),"MABEL, THE MORNING REGULAR"),"counter: customer panel beats restaurant");
 require(!contains(speakableTextAllSurfaces(s,15),"KURU KURU RAMEN COUNTER"),"counter: restaurant hidden under customer panel");
 require(!contains(speakableTextAllSurfaces(s,15),"Hospital ramen is no good"),"counter: hospital does not speak under the customer panel (Batch 2: a panel that owns input owns the display alone)");
 s.customer.open=false;
 s.festival.stage=FestivalStage::Hub;
 require(contains(speakableTextAllSurfaces(s,15),"Super Bowl Ramen Festival"),"counter: festival panel beats restaurant");
 s.festival.stage=FestivalStage::Closed;
 s.story.active=true; s.story.stage=0; s.story.ready=true; s.story.visits=1;
 require(contains(speakableTextAllSurfaces(s,15),"THE RIGHT RAMEN"),"counter: story panel beats restaurant");
 s.story.active=false;
 s.cat.menuOpen=true; s.customer.open=true;
 require(contains(speakableTextAllSurfaces(s,15),"MARKET CAT"),"counter: cat panel beats customer panel");
 require(!contains(speakableTextAllSurfaces(s,15),"MABEL"),"counter: customer hidden under cat panel");
 s.cat.menuOpen=false; s.customer.open=false;
 s.meal.counterOpen=false;
 require(speakableTextAllSurfaces(s,15).empty(),"counter: closed counter falls through");
 s.meal.counterOpen=true;
 s.hospital.stage=HospitalStage::Routine;
 require(contains(speakableTextAllSurfaces(s,15),"like always"),"counter: hospital routine speaks");
 s.hospital.stage=HospitalStage::Changed; s.hospital.visitsSinceChange=0;
 require(contains(speakableTextAllSurfaces(s,15),"SOLO BOWL"),"counter: hospital changed speaks");
 s.hospital.visitsSinceChange=2;
 require(contains(speakableTextAllSurfaces(s,15),"He looks tired"),"counter: hospital changed-later speaks");
 s.hospital.stage=HospitalStage::Epilogue;
 require(contains(speakableTextAllSurfaces(s,15),"eating one bowl quietly"),"counter: hospital epilogue speaks");
}
static void testCounterLadder() {
 // Text-bombardment Batch 2: the counter speakable follows the display
 // ladder (cat > story > open modal > customer > festival > default).
 // A panel or modal that owns input speaks alone; the hospital line and
 // the quest text speak only in the default view.
 HEAP_SESSION(s);
 s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight; s.world.exploring=false;
 s.story.stage=0; s.hospital.stage=HospitalStage::Unseen;
 s.quests.stages[6]=2; s.quests.choices[6]=0; s.story.visits=7;
 s.storyQuests.debate.begin();
 s.customer.open=true;
 std::string speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"[The Great Ramen Debate]"),"ladder: open modal beats customer panel");
 require(!contains(speak,"MABEL"),"ladder: customer hidden under open modal");
 require(!contains(speak,"Hospital ramen is no good"),"ladder: hospital silent under open modal");
 s.customer.open=false; s.festival.stage=FestivalStage::Hub;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"[The Great Ramen Debate]"),"ladder: open modal beats festival panel");
 require(!contains(speak,"Super Bowl Ramen Festival"),"ladder: festival hidden under open modal");
 s.festival.stage=FestivalStage::Closed;
 s.story.active=true; s.story.stage=0; s.story.ready=true;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"THE RIGHT RAMEN"),"ladder: story beats open modal");
 require(!contains(speak,"[The Great Ramen Debate]"),"ladder: modal hidden under story panel");
 s.story.active=false;
 s.cat.menuOpen=true;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"MARKET CAT"),"ladder: cat beats open modal");
 require(!contains(speak,"[The Great Ramen Debate]"),"ladder: modal hidden under cat panel");
 s.cat.menuOpen=false;
 // The closed modal's entry menu speaks in the default view, with the
 // hospital line and the restaurant: the default rung keeps everything.
 s.storyQuests.debate.close(); s.storyQuests.debate.closedAt=-1;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"[The Great Ramen Debate]"),"ladder: closed modal entry menu speaks in the default view");
 require(contains(speak,"Hospital ramen is no good"),"ladder: hospital speaks in the default view");
 require(contains(speak,"KURU KURU RAMEN COUNTER"),"ladder: restaurant speaks in the default view");
 // A deferred modal speaks its deferral in the default view, never alone.
 s.storyQuests.debate.closedAt=7;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"The debate continues. Come back on another visit."),"ladder: deferral speaks in the default view");
 require(contains(speak,"KURU KURU RAMEN COUNTER"),"ladder: restaurant speaks alongside the deferral");
 // The quest beat line speaks in the default view and goes silent under
 // a panel: the quest text rides the default rung only.
 s.quests.stages[6]=0; s.storyQuests.debate.closedAt=-1;
 s.quests.stages[7]=2; s.quests.choices[7]=1; s.story.visits=1;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"OPTIMAL RAMEN"),"ladder: quest beat speaks in the default view");
 s.customer.open=true;
 speak=speakableTextAllSurfaces(s,15);
 require(!contains(speak,"OPTIMAL RAMEN"),"ladder: quest beat silent under the customer panel");
 require(!contains(speak,"Hospital ramen is no good"),"ladder: hospital silent under the customer panel");
}
static void testFestival() {
 HEAP_SESSION(s);
 s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
 FestivalModal& f=s.festival;
 f.stage=FestivalStage::Hub; f.selection=2;
 std::string speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"Super Bowl Ramen Festival"),"festival: hub header speaks");
 require(contains(speak,"The chicken and the director"),"festival: the hub selection speaks");
 require(!contains(speak,"Amateur competition: cook a bowl") && !contains(speak,"Ingredient tasting") && !contains(speak,"Leave the festival"),"festival: unselected hub options stay silent");
 require(!contains(speak,"Selected:"),"festival: no Selected line");
 require(!contains(speak,"Left stick"),"festival: footer excluded");
 f.stage=FestivalStage::Tasting; f.lastTasted=""; f.lastTastedName="";
 require(contains(speakableTextAllSurfaces(s,15),"You have tasted them all"),"festival: tasting empty speaks");
 f.lastTasted="shio"; f.lastTastedName="Shio Tare";
 require(contains(speakableTextAllSurfaces(s,15),"You taste the Shio Tare. It is yours now, on every loadout."),"festival: tasting speaks");
 f.stage=FestivalStage::Chicken; f.chickenChoice=-1; f.selection=1;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"three-ajitama limit"),"festival: chicken story speaks");
 require(contains(speak,"Side with the organizers"),"festival: chicken selection speaks");
 f.chickenChoice=0;
 require(contains(speakableTextAllSurfaces(s,15),"The rule is the rule"),"festival: chicken outcome 0 speaks");
 f.chickenChoice=1;
 require(contains(speakableTextAllSurfaces(s,15),"I will register"),"festival: chicken outcome 1 speaks");
 f.chickenChoice=2;
 require(contains(speakableTextAllSurfaces(s,15),"another chicken"),"festival: chicken outcome 2 speaks");
 f.stage=FestivalStage::Competition; f.selection=0;
 speak=speakableTextAllSurfaces(s,15);
 for(const auto& j:kCompetitionJudges) require(contains(speak,j.name),"festival: judge speaks");
 require(contains(speak,"Cook your entry"),"festival: competition selection speaks");
 f.stage=FestivalStage::CompetitionResult; f.pending.scores[0]=70; f.pending.scores[1]=80; f.pending.scores[2]=90; f.pending.overall=80; f.pending.remember=true; f.lastReward="miso"; f.lastRewardName="Miso Tare"; f.selection=1;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"Overall: 80."),"festival: overall score speaks");
 require(contains(speak,"You win the Miso Tare, on every loadout."),"festival: reward speaks");
 require(contains(speak,"Cook another entry"),"festival: result selection speaks");
 f.pending.remember=false;
 require(contains(speakableTextAllSurfaces(s,15),"Not the highest praise"),"festival: non-remember speaks");
 requireSubset(voiceShapeModalText(s.festival.text(),false),s.festival.text(),"festival: speakable lines appear in the display text");
}
static void testCustomer() {
 HEAP_SESSION(s);
 s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
 Customer& c=s.customer;
 c.open=true;
 c.orderState=0; c.selection=1;
 std::string speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"MABEL, THE MORNING REGULAR"),"customer: header speaks");
 require(contains(speak,"I want the old way"),"customer: order line speaks");
 require(contains(speak,"I'll cook it") && !contains(speak,"Ask what she means by the old way"),"customer: only the selected choice speaks");
 require(!contains(speak,"Selected:"),"customer: no Selected line");
 require(!contains(speak,"Cross/R1"),"customer: footer excluded");
 c.orderState=1;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"Clear and salty, the old way"),"customer: state 1 speaks");
 require(contains(speak,"I'll cook it"),"customer: state 1 action speaks");
 require(!contains(speak,"Selected:"),"customer: lone action has no Selected line");
 c.orderState=2;
 require(contains(speakableTextAllSurfaces(s,15),"Chintan and shio"),"customer: state 2 speaks");
 c.orderState=3;
 require(contains(speakableTextAllSurfaces(s,15),"That was the old way"),"customer: state 3 speaks");
 c.showVerdict=true; c.verdict="The old way, perfected.";
 require(contains(speakableTextAllSurfaces(s,15),"The old way, perfected."),"customer: verdict speaks");
 require(!contains(speakableTextAllSurfaces(s,15),"Cross/R1"),"customer: verdict footer excluded");
 requireSubset(voiceShapeModalText(customerText(c),false),customerText(c),"customer: speakable lines appear in the display text");
}
static void testStoryPanel() {
 HEAP_SESSION(s);
 s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
 s.story.active=true; s.story.stage=0; s.story.ready=true; s.story.visits=1; s.story.selection=0;
 std::string speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"THE RIGHT RAMEN"),"story: title speaks");
 require(contains(speak,kCustomerStory[0].title) && contains(speak,kCustomerStory[0].text),"story: node speaks");
 require(contains(speak,"Ask which special he is considering") && !contains(speak,"Let him compare quietly"),"story: only the selected choice speaks");
 require(!contains(speak,"Selected:"),"story: no Selected line");
 require(!contains(speak,"Cross/R1"),"story: footer excluded");
 s.story.stage=3; s.story.ready=true;
 require(!contains(speakableTextAllSurfaces(s,15),kCatSafetyNotice),"story: safety notice excluded from the voice");
 require(contains(narrativeText(s.story),kCatSafetyNotice),"story: display still carries the safety notice");
 s.story.stage=kCustomerScenes; s.story.ready=false;
 require(contains(speakableTextAllSurfaces(s,15),"QUEST COMPLETE"),"story: completion speaks");
 requireSubset(voiceShapeModalText(narrativeText(s.story),true),narrativeText(s.story),"story: speakable lines appear in the display text");
}
static void testStoryText() {
 HEAP_SESSION(s);
 s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight;
 s.story.visits=100;
 const auto* rec7=questRecord(7);
 require(rec7!=nullptr,"storytext: quest 7 record found");
 const auto* branch7=questStage(*rec7,rec7->dialogueHooks.branchStage);
 s.quests.stages[7]=3; s.quests.chosenAt[7]=99; s.quests.choices[7]=1;
 std::string speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,std::string("[")+kQuestRegistry[7].title+"]"),"storytext: result title speaks");
 require(contains(speak,kQuestOptions[static_cast<std::size_t>(branch7->optionsOffset)].result),"storytext: result text speaks");
 require(!contains(speak,"Left stick"),"storytext: result footer excluded");
 s.quests.stages[7]=2; s.quests.chosenAt[7]=0; s.quests.choices[7]=0; s.storyQuests.selection=1;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"Choose what happens next:"),"storytext: branch header speaks");
 for(int oi=0;oi<branch7->optionCount;oi++) {
  const std::string optText=kQuestOptions[static_cast<std::size_t>(branch7->optionsOffset+oi)].text;
  if(oi==1) require(contains(speak,optText),"storytext: the branch selection speaks");
  else require(!contains(speak,optText),"storytext: unselected branch options stay silent");
 }
 require(!contains(speak,"Selected:"),"storytext: no Selected line");
 require(!contains(speak,"Left stick"),"storytext: branch footer excluded");
 s.quests.stages[7]=0; s.quests.choices[7]=0;
 // Beats render only for stage-2 quests NOT at branch (a choice already
 // made keeps storyAtBranch false); modal quests 6/13/15/23 render their
 // beats inside their modals, never here.
 int beatQuest=-1; const QuestStageDef* beatStage=nullptr;
 for(int quest:kStoryQuestOrder) {
  const auto* rec=questRecord(quest);
  if(rec==nullptr || rec->trigger!=QuestTrigger::Counter || quest==6 || quest==13 || quest==15 || quest==23) continue;
  for(int st=0;st<rec->stageCount;st++) { const auto* stage=questStage(*rec,st); if(stage->advanceKind==StageAdvance::Visit && stage->text[0]!=0) { beatQuest=quest; beatStage=stage; break; } }
  if(beatStage!=nullptr) break;
 }
 require(beatQuest>=0 && beatStage!=nullptr,"storytext: beat stage found");
 s.story.visits=beatStage->advanceParam;
 s.quests.stages[static_cast<std::size_t>(beatQuest)]=2;
 s.quests.choices[static_cast<std::size_t>(beatQuest)]=1;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,beatStage->text),"storytext: beat text speaks");
 s.quests.stages[static_cast<std::size_t>(beatQuest)]=0;
 s.quests.choices[static_cast<std::size_t>(beatQuest)]=0;
 s.story.visits=100;
 s.quests.stages[6]=2; s.quests.choices[6]=0;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"[The Great Ramen Debate]"),"storytext: debate title speaks");
 require(!contains(speak,"Left stick") && !contains(speak,"Cross/R1"),"storytext: debate footer excluded");
}
static void testMap() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 s.map.open=true;
 std::string speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"WORLD MAP"),"map: heading speaks");
 require(contains(speak,"Current area: "+std::string(kAreas[static_cast<std::size_t>(AreaId::Market)].name)),"map: current area speaks");
 require(!contains(speak,"???"),"map: unvisited areas stay silent");
 require(!contains(speak,"Cross-street"),"map: cross-streets stay silent");
 s.map.destination=AreaId::Canal;
 s.world.visited|=(1u<<static_cast<unsigned>(AreaId::Canal));
 speak=speakableTextAllSurfaces(s,15);
 const std::string mapDisplay=mapText(s.world,s.bossProgress,s.mapDestinationEffective(),&s.historicalMap);
 require(contains(speak,"Route to "),"map: route speaks");
 for(const auto& line:linesOf(speak)) if(line.rfind("Route to ",0)==0) require(contains(mapDisplay,line),"map: route line appears verbatim in the display text");
 // A multi-hop route speaks the destination only: the intermediate
 // areas are places passed, and the TTS limit fix silences pass-bys.
 s.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1;
 s.map.destination=AreaId::NorwichStreet;
 speak=speakableTextAllSurfaces(s,15);
 require(contains(speak,"Route to "+areaShortName(AreaId::NorwichStreet)),"map: the destination speaks");
 require(!contains(speak," -> "),"map: route intermediates never speak");
 require(!contains(speak,"Portland Street - Union Station"),"map: the Portland intermediate stays silent");
 require(!contains(speak,"Worcester Common - Burnside Fountain"),"map: the Common intermediate stays silent");
 require(!contains(speak,"walk ") && !contains(speak,"scooter "),"map: route times stay silent");
 s.map.destination=AreaId::Market;
 require(!contains(speakableTextAllSurfaces(s,15),"Route to "),"map: no route line for the current area");
 s.map.open=false;
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"map: closed map falls back to the guide");
 HEAP_SESSION(o);
 o.map.open=true; o.opening.stage=OpeningStage::Dialogue; o.opening.line=0; o.opening.arrivalPage=kArrivalPages;
 require(speakableTextAllSurfaces(o,15)==voiceOpeningText(o.opening,o.tutorialOfferDue(),15),"map: dialogue wins over the map when not exploring");
 HEAP_SESSION(m);
 exploreIn(m,AreaId::Market,15);
 m.map.open=true; m.challenge.open=true;
 require(contains(speakableTextAllSurfaces(m,15),"The Perfect Pressure"),"map: modal wins over the map (cf2b1ae3 title)");
 require(!contains(speakableTextAllSurfaces(m,15),"WORLD MAP"),"map: map summary suppressed under a modal");
 for(int a=0;a<static_cast<int>(AreaId::Count);a++) {
  s.world.area=static_cast<AreaId>(a); s.map.open=true; s.map.destination=static_cast<AreaId>(a);
  require(contains(speakableTextAllSurfaces(s,15),"Current area: "+std::string(kAreas[static_cast<std::size_t>(a)].name)),"map: every area names itself");
 }
}
static void testModalPriority() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 s.challenge.open=true; s.cooking.open=true; s.builder.open=true; s.progress.shopOpen=true;
 s.fortune=FortuneEncounter::mainStory(); s.fortune.page=1; s.progress.genoGreeted=true; s.world.visited=7;
 s.chats.turn.active=true; s.chats.speaker=0; s.chats.variant=0;
 require(contains(speakableTextAllSurfaces(s,15),"The Perfect Pressure"),"priority2: challenge beats cooking, builder, soy, fortune, chat");
 s.challenge.open=false;
 require(contains(speakableTextAllSurfaces(s,15),"COOKING AT THE KURU KURU"),"priority2: cooking beats builder, soy, fortune, chat");
 s.cooking.open=false;
 require(speakableTextAllSurfaces(s,15)=="BOWL BUILDER","priority2: builder beats soy, fortune, chat");
 s.builder.open=false;
 require(speakableTextAllSurfaces(s,15)=="SOY SAUCE CASE","priority2: soy beats fortune, chat");
 s.progress.shopOpen=false;
 require(contains(speakableTextAllSurfaces(s,15),"A RAMEN READING"),"priority2: fortune beats chat");
}
static std::string qteExpected(const QteSequence& q,const CinematicDef& def) {
 const std::string display=cinematicDisplay(q,def);
 const auto first=display.find('\n');
 if(first==std::string::npos) return "";
 const auto second=display.find('\n',first+1);
 return display.substr(0,first)+"\n"+(second==std::string::npos?display.substr(first+1):display.substr(first+1,second-first-1));
}
static void testQte() {
 const CinematicDef* def=cinematicDefById("fourth_egg");
 require(def!=nullptr,"qte: fourth_egg def exists");
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 s.cinematicDef=def;
 require(s.cinematic.begin(def->prompts,def->promptCount,true),"qte: sequence begins with the prelude skipped");
 require(s.cinematicActive(),"qte: cinematic is active");
 const std::string prompt=speakableTextAllSurfaces(s,15);
 require(prompt==qteExpected(s.cinematic,*def),"qte: prompt speakable is the display's title plus command");
 require(contains(prompt,"DODGE!"),"qte: prompt command speaks");
 require(!contains(prompt,"seconds") && !contains(prompt,"LEFT") && !contains(prompt,"P1:"),"qte: countdown and per-player status never speak");
 // Step through the whole sequence with no input: the prompt speakable
 // is frozen through the deadline, then the result speaks once.
 bool sawPrep=false,sawAwait=false,sawResult=false;
 Inputs in=idle();
 for(int t=0;t<600 && !s.cinematic.finished;t++) {
  const auto st=s.cinematic.state;
  const std::string speak=speakableTextAllSurfaces(s,15);
  if(st==QteState::PromptPreparation || st==QteState::AwaitingInput) {
   sawPrep=sawPrep || st==QteState::PromptPreparation;
   sawAwait=sawAwait || st==QteState::AwaitingInput;
   require(speak==prompt,"qte: prompt speakable is frozen through preparation and the countdown");
  } else if(st==QteState::ResultAnimation) {
   sawResult=true;
   require(speak==prompt.substr(0,prompt.find('\n'))+"\nSTRUCK!","qte: failed prompt speaks STRUCK!");
  }
  s.cinematic.step(in,15);
 }
 require(sawPrep && sawAwait && sawResult,"qte: sequence progressed through preparation, deadline, and result");
 require(s.cinematic.finished,"qte: sequence finished");
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"qte: finished cinematic falls through to the guide");
 // The prelude speaks the guide; the prompt speaks only once visible.
 HEAP_SESSION(pre);
 exploreIn(pre,AreaId::Market,15);
 pre.cinematicDef=def;
 require(pre.cinematic.begin(def->prompts,def->promptCount,false),"qte: sequence begins with the prelude");
 require(pre.cinematic.state==QteState::CinematicStart,"qte: prelude starts in CinematicStart");
 require(speakableTextAllSurfaces(pre,15)==voiceGuideText(pre,15),"qte: prelude speaks the guide, not the prompt");
 bool appeared=false;
 for(int t=0;t<600 && !appeared;t++) { pre.cinematic.step(idle(),15); appeared=pre.cinematic.promptVisible(); }
 require(appeared,"qte: prompt appears after the prelude");
 require(speakableTextAllSurfaces(pre,15)==qteExpected(pre.cinematic,*def),"qte: prompt speaks once visible");
 // Multi-prompt: succeeding the first prompt advances to the second.
 const CinematicDef* phoenix=cinematicDefById("phoenix_awakening");
 require(phoenix!=nullptr && phoenix->promptCount==2,"qte: phoenix def has two prompts");
 HEAP_SESSION(ph);
 exploreIn(ph,AreaId::Market,15);
 ph.cinematicDef=phoenix;
 require(ph.cinematic.begin(phoenix->prompts,phoenix->promptCount,true),"qte: phoenix sequence begins");
 for(int t=0;t<300 && ph.cinematic.state!=QteState::AwaitingInput;t++) ph.cinematic.step(idle(),15);
 require(ph.cinematic.state==QteState::AwaitingInput,"qte: phoenix prompt reaches its deadline");
 Inputs dodge=idle();
 for(int i=0;i<4;i++) dodge[i].dodge=true;
 ph.cinematic.step(dodge,15);
 for(int t=0;t<600 && ph.cinematic.current<1 && !ph.cinematic.finished;t++) ph.cinematic.step(idle(),15);
 require(ph.cinematic.current==1,"qte: succeeding the first prompt advances to the second");
 require(speakableTextAllSurfaces(ph,15)==qteExpected(ph.cinematic,*phoenix),"qte: second prompt speaks its own command");
 require(contains(speakableTextAllSurfaces(ph,15),"PRESS CONFIRM!"),"qte: second prompt command speaks");
 // Mash: counts change every press; the speakable never does.
 HEAP_SESSION(mash);
 exploreIn(mash,AreaId::Market,15);
 CinematicDef mashDef{};
 mashDef.id="black_hole_mash"; mashDef.promptCount=1;
 QtePrompt mp{};
 mp.action=QteAction::Mash; mp.targetPlayer=-1; mp.windowTicks=90; mp.mashThreshold=12;
 mashDef.prompts[0]=mp;
 mash.cinematicDef=&mashDef;
 require(mash.cinematic.begin(mashDef.prompts,1,true),"qte: mash sequence begins");
 for(int t=0;t<300 && mash.cinematic.state!=QteState::AwaitingInput;t++) mash.cinematic.step(idle(),15);
 require(mash.cinematic.state==QteState::AwaitingInput,"qte: mash prompt reaches its deadline");
 const std::string mashSpeak=speakableTextAllSurfaces(mash,15);
 require(mashSpeak==qteExpected(mash.cinematic,mashDef),"qte: mash prompt speaks title plus command");
 require(contains(mashSpeak,"MASH DODGE!"),"qte: mash command speaks");
 for(int t=0;t<20;t++) {
  Inputs press=idle(); for(int i=0;i<4;i++) press[i].dodge=(t%2==0);
  mash.cinematic.step(press,15);
  require(speakableTextAllSurfaces(mash,15)==mashSpeak,"qte: mash counts never change the speakable");
 }
 require(mash.cinematic.mashCount(0)>0 && mash.cinematic.mashCount(3)>0,"qte: mash presses were counted for every present player");
 require(mash.cinematic.state==QteState::AwaitingInput,"qte: mash prompt still awaits input below threshold");
 for(int t=0;t<20 && mash.cinematic.state==QteState::AwaitingInput;t++) {
  Inputs press=idle(); for(int i=0;i<4;i++) press[i].dodge=(t%2==0);
  mash.cinematic.step(press,15);
 }
 for(int t=0;t<120 && mash.cinematic.state!=QteState::ResultAnimation && !mash.cinematic.finished;t++) mash.cinematic.step(idle(),15);
 require(mash.cinematic.state==QteState::ResultAnimation,"qte: mash success reaches the result");
 require(speakableTextAllSurfaces(mash,15)==mashSpeak.substr(0,mashSpeak.find('\n'))+"\nDODGED!","qte: mash success speaks DODGED!");
 // Tutorial practice prompt speaks through the tutorial QTE path.
 HEAP_SESSION(tut);
 exploreIn(tut,AreaId::Market,15);
 tut.tutorial.active=true; tut.tutorial.lesson=TutorialLesson::Qte; tut.tutorial.qteStarted=true;
 QtePrompt pp{};
 pp.action=QteAction::Dodge; pp.targetPlayer=-1; pp.windowTicks=60;
 require(tut.tutorial.qte.begin(&pp,1,true),"qte: tutorial practice sequence begins");
 require(tut.tutorial.qteVisible(),"qte: tutorial practice prompt is visible");
 require(speakableTextAllSurfaces(tut,15)==qteExpected(tut.tutorial.qte,MovesTutorial::practiceDef()),"qte: practice prompt speaks title plus command");
 require(contains(speakableTextAllSurfaces(tut,15),"DODGE!"),"qte: practice command speaks");
 // Boss transitions speak their titles; other transitions stay silent.
 HEAP_SESSION(tr);
 tr.opening.stage=OpeningStage::Fight;
 tr.arena.boss.state=BossState::Transition; tr.arena.boss.transitionTo=2;
 require(speakableTextAllSurfaces(tr,15)=="PHOENIX FLOWER","qte: phase 2 transition speaks its title");
 tr.arena.boss.transitionTo=3;
 require(speakableTextAllSurfaces(tr,15)=="POLTRIUMPH","qte: phase 3 transition speaks its title");
 tr.arena.boss.transitionTo=1;
 require(speakableTextAllSurfaces(tr,15).empty(),"qte: transition to phase 1 is silent");
 tr.arena.boss.transitionTo=4;
 require(speakableTextAllSurfaces(tr,15).empty(),"qte: transition to phase 4 is silent");
 tr.arena.boss.transitionTo=2;
 tr.regional.emplace(KettleWardenEncounter{BossId::KettleWarden,15});
 require(speakableTextAllSurfaces(tr,15).empty(),"qte: stale opening transition is silent during a regional fight");
 // The Geno branch wins over the QTE overlay when Geno is active.
 HEAP_SESSION(geno);
 exploreIn(geno,AreaId::Market,15);
 geno.cinematicDef=def;
 require(geno.cinematic.begin(def->prompts,def->promptCount,true),"qte: Geno test sequence begins");
 geno.genoScene.active=true; geno.genoScene.armed=true; geno.genoScene.ticks=0; geno.ambientText="GENO: Listen.";
 require(contains(speakableTextAllSurfaces(geno,15),"Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson"),"qte: Geno branch wins over the QTE overlay");
 require(!contains(speakableTextAllSurfaces(geno,15),"DODGE!"),"qte: Geno-armed prompt does not speak as a QTE command");
}
static void testFight() {
 HEAP_SESSION(s);
 s.opening.stage=OpeningStage::Fight;
 s.arena=makeOpeningFight(); s.arena.setPresence(15);
 require(speakableTextAllSurfaces(s,15).empty(),"fight: mid-fight is silent");
 for(int hp:{600,300,1}) {
  s.arena.targetHealth=hp;
  require(speakableTextAllSurfaces(s,15).empty(),"fight: boss HP never speaks mid-fight");
 }
 s.arena.players[0].health=1;
 require(speakableTextAllSurfaces(s,15).empty(),"fight: player HP never speaks mid-fight");
 s.arena.players[0].health=100;
 s.arena.targetHealth=0;
 const std::string victory=speakableTextAllSurfaces(s,15);
 require(contains(victory,"Victory!\nThe chicken returns to normal and leaves."),"fight: victory heading speaks (Java mirror, pinned)");
 require(!contains(victory,"VICTORY RECORDED"),"fight: victory speakable drops the progress first line");
 s.progress.result=RunResult::Victory;
 const std::string victoryRetry=speakableTextAllSurfaces(s,15);
 require(contains(victoryRetry,"Cross: retry"),"fight: victory speakable includes the retry line");
 require(!contains(victoryRetry,"VICTORY RECORDED"),"fight: victory retry speakable drops the progress first line");
 s.progress.retryArmed=true;
 const std::string armed=speakableTextAllSurfaces(s,15);
 require(armed!=victoryRetry && contains(armed,"press again to confirm"),"fight: retry-armed line speaks");
 s.progress.result=RunResult::Defeat; s.arena.targetHealth=300; s.progress.retryArmed=false;
 const std::string defeat=speakableTextAllSurfaces(s,15);
 require(contains(defeat,"You're cooked\nYour campaign progress is safe."),"fight: defeat heading speaks (Java mirror, pinned)");
 require(!contains(defeat,"DEFEAT RECORDED"),"fight: defeat speakable drops the progress first line");
 require(contains(defeat,"Cross: retry"),"fight: defeat speakable includes the retry line");
 s.progress.result=RunResult::Active;
 for(auto& p:s.arena.players) if(p.present) p.health=0;
 require(contains(speakableTextAllSurfaces(s,15),"You're cooked"),"fight: all present players down speaks defeat");
 s.arena.players[0].health=10;
 require(speakableTextAllSurfaces(s,15).empty(),"fight: one living player silences the defeat");
 s.arena.setPresence(0);
 require(speakableTextAllSurfaces(s,15).empty(),"fight: no present players is silent, never a false defeat");
 exploreIn(s,AreaId::Market,15);
 s.arena.targetHealth=0;
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"fight: exploring suppresses the fight branch");
 HEAP_SESSION(r);
 r.opening.stage=OpeningStage::Fight;
 r.regional.emplace(KettleWardenEncounter{BossId::KettleWarden,1});
 r.regional->arena().players[0].health=0;
 require(contains(speakableTextAllSurfaces(r,15),"You're cooked"),"fight: regional defeat speaks");
 r.regional->arena().players[0].health=10;
 require(speakableTextAllSurfaces(r,15).empty(),"fight: regional fight with a living player is silent");
 r.regional->arena().players[0].present=false;
 require(speakableTextAllSurfaces(r,15).empty(),"fight: regional fight with no present players is silent");
 r.regional->arena().players[0].present=true; r.regional->arena().players[0].health=10;
 r.regional->setBossHealth(0);
 require(speakableTextAllSurfaces(r,15).empty(),"fight: regional boss at 0 HP with living players stays silent (snapshot rule)");
}
static void testPriority() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 s.fortune=FortuneEncounter::mainStory(); s.fortune.page=1; s.progress.genoGreeted=true; s.world.visited=7;
 const CinematicDef* def=cinematicDefById("fourth_egg");
 s.cinematicDef=def;
 require(s.cinematic.begin(def->prompts,def->promptCount,true),"priority: sequence begins");
 s.tutorial.active=true; s.tutorial.lesson=TutorialLesson::Move;
 s.genoScene.active=true; s.genoScene.ticks=0; s.ambientText="AMBIENT"; s.ambientTextTicks=240;
 s.chats.turn.active=true; s.chats.speaker=0; s.chats.variant=0;
 require(contains(speakableTextAllSurfaces(s,15),"A RAMEN READING"),"priority: fortune beats QTE, tutorial, Geno, chat, ambient");
 s.fortune.campaign=false;
 require(speakableTextAllSurfaces(s,15)==tutorialText(s.tutorial),"priority: tutorial beats the Geno-gated QTE and the world chain");
 s.tutorial.active=false;
 require(contains(speakableTextAllSurfaces(s,15),"Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson"),"priority: Geno beats chat and ambient");
 s.genoScene.active=false;
 require(contains(speakableTextAllSurfaces(s,15),"DODGE!"),"priority: QTE beats chat and ambient");
 s.cinematicDef=nullptr; s.cinematic.reset();
 require(speakableTextAllSurfaces(s,15)==std::string(kChatLines[0][0]),"priority: chat beats ambient and guide");
 s.chats.turn.active=false;
 require(speakableTextAllSurfaces(s,15)=="AMBIENT","priority: ambient beats guide");
 s.ambientTextTicks=0;
 require(speakableTextAllSurfaces(s,15)==voiceGuideText(s,15),"priority: guide is the world fallback");
 HEAP_SESSION(w);
 exploreIn(w,AreaId::Canal,15);
 w.winter.progress.talk(); w.winter.progress.stage=0; w.winter.progress.ready=true; w.winter.progress.visits=1;
 w.ambientText="AMBIENT"; w.ambientTextTicks=240;
 require(contains(speakableTextAllSurfaces(w,15),"TWO BOWLS, ONE WINTER"),"priority: winter beats ambient");
 w.chats.turn.active=true; w.chats.speaker=1; w.chats.variant=1;
 require(speakableTextAllSurfaces(w,15)==std::string(kChatLines[1][1]),"priority: chat beats winter");
}
// Dialogue only (Boss play-test 2026-11-16): characters talking speak; prompts, menus, the
// tutorial, the map, QTE commands, guide text, arrival banners, and fight results never do.
static void testDialogueOnly() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 require(speakableText(s,15).empty(),"dialogue only: the exploration guide is silent");
 s.ambientText="Portland Street\nNext: the errand"; s.ambientTextTicks=240;
 require(speakableText(s,15).empty(),"dialogue only: an arrival banner is silent");
 s.ambientText="CHEF GENO: Bring the bowls back hot.";
 require(speakableText(s,15).empty(),"dialogue only: an unprompted speaker banner stays silent");
 s.markNpcDialogue(s.ambientText);
 require(speakableText(s,15)==s.ambientText,"dialogue only: an interacted speaker banner speaks");
 announceVoiceFrame(s,15);
 const auto first=s.voice.sequence;
 announceVoiceFrame(s,15);
 require(s.voice.sequence==first,"dialogue only: idle frames never repeat the line");
 s.markNpcDialogue(s.ambientText);
 announceVoiceFrame(s,15);
 require(s.voice.sequence==first+1,"dialogue only: another interaction repeats the same line");
 s.ambientText="STUGGLE BROTHER: \"VIBE CHECK!\"";
 require(speakableText(s,15)==s.ambientText,"dialogue only: Stuggle Brother speaks without interaction");
 s.ambientTextTicks=0;
 s.chats.turn.active=true; s.chats.speaker=0; s.chats.variant=0;
 require(speakableText(s,15)==std::string(kChatLines[0][0]),"dialogue only: NPC chat speaks");
 s.chats.turn.active=false;
 s.openingDefeatGuidance();
 const std::string lesson=speakableText(s,15);
 require(lesson.starts_with("GENO: That chicken can wait.") && contains(lesson,"Cook the #812 with June"),
         "defeat: Geno reads the full errand lesson as soon as the scene begins");
 require(!contains(lesson,"You're cooked") && !contains(lesson,"Press Confirm"),
         "defeat: result banners and control instructions stay out of Geno's speech");
 announceVoiceFrame(s,15);
 const auto lessonSequence=s.voice.sequence;
 s.genoScene.armed=true;
 announceVoiceFrame(s,15);
 require(s.voice.sequence==lessonSequence,"defeat: the lesson does not repeat when Confirm is enabled");
 s.missInterior.sequenceComplete=true;
 s.openingDefeatGuidance();
 require(contains(speakableText(s,15),"The errand is done.") && !contains(speakableText(s,15),"Cook the #812"),
         "defeat: Geno reads the appropriate lesson after the errand");
 s.genoScene.active=false;
 s.tutorial.active=true; s.tutorial.lesson=TutorialLesson::Move;
 require(contains(speakableText(s,15),"Coach:") && contains(speakableText(s,15),"Lesson 1 of 21"),"spoken tutorial: the Field Manual speaks out loud via Coach");
 s.tutorial.active=false;
 s.tutorialBoss.start();
 require(contains(speakableText(s,15),"Practice Rooster:") && contains(speakableText(s,15),"Step 1 of 5"),"spoken tutorial: the Practice Rooster warm-up speaks out loud");
 s.tutorialBoss.active=false;
 const CinematicDef* def=cinematicDefById("fourth_egg"); s.cinematicDef=def;
 require(s.cinematic.begin(def->prompts,def->promptCount,true),"dialogue only: QTE begins");
 require(speakableText(s,15)!="DODGE!" && !contains(speakableText(s,15),"DODGE!"),"dialogue only: QTE commands are silent");
 s.cinematicDef=nullptr; s.cinematic.reset();
 HEAP_SESSION(c);
 c.meal.counterOpen=true; c.opening.stage=OpeningStage::Fight;
 require(speakableText(c,15)==cookGreeting(c.meal,15,c.progress.openingVictory),"dialogue only: the counter speaks the cook's greeting only, never the menu board");
 require(!contains(speakableText(c,15),"MENU:"),"dialogue only: the menu board is silent");
 HEAP_SESSION(f);
 f.opening.stage=OpeningStage::Fight;
 require(speakableText(f,15).empty(),"dialogue only: fights are silent");
}
static void testPresenceAndIntegration() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 require(speakableTextAllSurfaces(s,0xFFFFFFFF)==speakableTextAllSurfaces(s,4095),"presence: garbage bits are masked");
 require(speakableTextAllSurfaces(s,0xFFFF)==speakableTextAllSurfaces(s,4095),"presence: high bits are masked");
 require(voiceGuideText(s,0xFFFFFFFF)==voiceGuideText(s,4095),"presence: guide masks garbage bits");
 require(speakableTextAllSurfaces(s,0)==voiceGuideText(s,0),"presence: zero presence still derives the guide");
 require(speakableTextAllSurfaces(s,4095)==speakableTextAllSurfaces(s,4095),"presence: 12-player derivation is deterministic");
 // A presence change re-derived through the queue (the steps=0 pause
 // render) advances the sequence, so the Java poll speaks the new text
 // on resume; the Batch 3 H1 poll gate relies on this native half.
 HEAP_SESSION(q);
 q.meal.counterOpen=true; q.opening.stage=OpeningStage::Fight;
 for(auto& d:q.meal.diners) d.fullness=50;
 q.meal.diners[1].last=MealResult::Ordered; q.meal.diners[1].lastItem=1;
 q.voice.announce(speakableTextAllSurfaces(q,3));
 const std::uint64_t before=q.voice.sequence;
 require(contains(q.voice.text,playerLabel(1)+": Ordered"),"pause-resume: P2 result speaks with P2 present");
 q.voice.announce(speakableTextAllSurfaces(q,1)); // P2 disconnects during the pause
 require(q.voice.sequence==before+1,"pause-resume: the presence change advances the sequence exactly once");
 require(!contains(q.voice.text,playerLabel(1)+": Ordered"),"pause-resume: P2 result leaves with P2");
 q.voice.announce(speakableTextAllSurfaces(q,1));
 require(q.voice.sequence==before+1,"pause-resume: re-deriving the same presence is a no-op");
 // Rapid modal churn: 100 open/close cycles end consistent.
 HEAP_SESSION(c);
 exploreIn(c,AreaId::Market,15);
 for(int i=0;i<100;i++) {
  c.chats.turn.active=true; c.chats.speaker=i%6; c.chats.variant=i%3;
  c.voice.announce(speakableTextAllSurfaces(c,15));
  c.chats.turn.active=false;
  c.voice.announce(speakableTextAllSurfaces(c,15));
 }
 require(c.voice.text==voiceGuideText(c,15),"churn: 100 chat open/close cycles end on the guide");
 require(c.voice.sequence==200,"churn: every open and close advanced the sequence exactly once");
 // Scripted playthrough: the queue advances exactly on speakable changes.
 HEAP_SESSION(p);
 std::vector<std::string> script;
 p.opening=MarketOpening::newGame();
 script.push_back(speakableTextAllSurfaces(p,1));
 p.opening.arrivalPage=1;
 script.push_back(speakableTextAllSurfaces(p,1));
 p.opening.arrivalPage=kArrivalPages; p.opening.stage=OpeningStage::Dialogue; p.opening.line=0;
 script.push_back(speakableTextAllSurfaces(p,1));
 p.opening.line=2;
 script.push_back(speakableTextAllSurfaces(p,1));
 p.opening.stage=OpeningStage::Entrance; p.opening.entranceTicks=0;
 script.push_back(speakableTextAllSurfaces(p,1));
 p.opening.stage=OpeningStage::Fight; p.arena=makeOpeningFight(); p.arena.setPresence(1);
 script.push_back(speakableTextAllSurfaces(p,1));
 p.arena.targetHealth=0;
 script.push_back(speakableTextAllSurfaces(p,1));
 exploreIn(p,AreaId::Market,1);
 script.push_back(speakableTextAllSurfaces(p,1));
 p.chats.turn.active=true; p.chats.speaker=0; p.chats.variant=0;
 script.push_back(speakableTextAllSurfaces(p,1));
 p.chats.turn.active=false;
 script.push_back(speakableTextAllSurfaces(p,1));
 p.cooking.open=true;
 script.push_back(speakableTextAllSurfaces(p,1));
 require(script.size()==11,"playthrough: script has eleven frames");
 require(script[5].empty(),"playthrough: the mid-fight frame is silent");
 require(!script[10].empty() && script[10]==voiceCookingText(p.cooking,1),"playthrough: the cooking frame speaks the cooking modal");
 for(const auto& text:script) p.voice.announce(text);
 require(p.voice.sequence==10,"playthrough: sequence counts the ten spoken lines");
 require(p.voice.stopSequence==1,"playthrough: stop counts the one silence");
 require(p.voice.text==voiceCookingText(p.cooking,1),"playthrough: the queue ends on the cooking text");
}
// Voice selection: which voice speaks which line. The Java speaker
// assigns a voice from the speaker prefix before the first colon, so
// the C++ contract is that the prefix is stable per character: one
// speaker, one prefix, one voice, across every line that character
// speaks. Narrator lines carry no prefix and speak as the narrator.
static void testVoiceSelection() {
  auto prefix = [](const std::string& line) {
    const auto colon = line.find(':');
    return colon == std::string::npos ? std::string() : line.substr(0, colon);
  };
  // Chat speakers 0-4: one stable prefix across all three variants.
  const char* want[5] = {"COOK", "MIRA", "ELI", "TESS", "BRAM"};
  for (int s = 0; s < 5; ++s) {
    std::string first;
    for (int v = 0; v < 3; ++v) {
      const std::string line =
          kChatLines[static_cast<std::size_t>(s)][static_cast<std::size_t>(v)];
      const std::string p = prefix(line);
      require(!p.empty(), "a chat line carries a speaker prefix");
      if (v == 0) first = p;
      require(p == first, "a chat speaker keeps one prefix across variants");
    }
    require(first == want[s], "a chat speaker's prefix is its name");
  }
  // Speaker 5 is narration: no prefix, so the narrator voice speaks it.
  for (int v = 0; v < 3; ++v)
    require(prefix(kChatLines[5][static_cast<std::size_t>(v)]).empty(),
            "a narration line carries no character prefix");
  // Boss lines: intro and outro share one prefix per boss, so one voice
  // speaks both, and the prefix is the boss display name.
  for (int b = 0; b < kBossCount; ++b) {
    const auto id = static_cast<BossId>(b);
    require(prefix(bossIntroLine(id)) == prefix(bossOutroLine(id)),
            "a boss intro and outro share one speaker prefix");
    require(prefix(bossIntroLine(id)) == bossDef(id)->displayName,
            "a boss prefix is its display name");
  }
  // The spoken chat line is the authored line, prefix included, so the
  // Java speaker sees the same speaker the display shows.
  HEAP_SESSION(s);
  exploreIn(s, AreaId::Market, 15);
  for (int speaker = 0; speaker < 5; ++speaker) {
    s.chats.turn.active = true;
    s.chats.speaker = speaker;
    s.chats.variant = 1;
    s.chats.cookOverride = nullptr;
    const std::string spoken = voiceChatLine(s.chats);
    require(prefix(spoken) == want[speaker],
            "the spoken chat line prefixes its speaker");
  }
  s.chats.speaker = 5;
  require(prefix(voiceChatLine(s.chats)).empty(), "the spoken narration line has no prefix");
}
int main() {
 testQueue();
 testQueueDelta();
 testOpening();
 testTutorial();
 testChat();
 testWinter();
 testGuide();
 testAmbientAndGeno();
 testFortune();
 testModalShape();
 testChallenge();
 testCooking();
 testBuilder();
 testSoy();
 testCat();
 testRestaurant();
 testCounter();
 testCounterLadder();
 testFestival();
 testCustomer();
 testStoryPanel();
 testStoryText();
 testMap();
 testModalPriority();
 testQte();
 testFight();
 testPriority();
 testPresenceAndIntegration();
 testDialogueOnly();
 testVoiceSelection();
 std::cout<<"voice_tests: "<<checks<<" checks passed\n";
 return 0;
}

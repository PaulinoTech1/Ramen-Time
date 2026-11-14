// Voice milestone (C4) host tests: the VoiceQueue state machine and the
// speakableText derivation. The derivation is pinned against the display
// text it mirrors: every speakable line (minus the voice-only "Selected:"
// lines and the "Moment X of 6" normalization) must appear in the
// corresponding display text, and status that changes every tick must
// never change the speakable. The queue is pinned for advance-interrupt,
// idempotent stop, re-presentation, and fresh-session restart.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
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
// the voice-only "Selected:" lines and the "Moment X of 6" line (the
// display writes "Moment X/6").
static void requireSubset(const std::string& speak,const std::string& display,const char* what) {
 for(const auto& line:linesOf(speak)) {
  if(line.empty()) continue;
  if(line.rfind("Selected:",0)==0) continue;
  if(line.rfind("Moment ",0)==0) continue;
  require(contains(display,line),what);
 }
}
static void testQueue() {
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
static void testOpening() {
 // Fresh session: dialogue line 0 (the default stage is Dialogue),
 // minus the "Order so far" status line the display appends.
 HEAP_SESSION(s);
 require(speakableText(s,1)==std::string(kOpeningScript[0].speaker)+": "+kOpeningScript[0].text,"opening: fresh session speaks dialogue line 0");
 require(!contains(speakableText(s,1),"Order so far"),"opening: fresh session speakable excludes the order status line");
 require(speakableText(s,1)==voiceOpeningText(s.opening,s.tutorialOfferDue()),"opening: speakable delegates to the opening branch");
 s.opening.stage=OpeningStage::OutsideMarket; s.opening.arrivalPage=kArrivalPages;
 require(speakableText(s,1)=="160 GREEN STREET | Walk through the lit center doorway.","opening: walking outside speaks the green street line");
 // Arrival pages: story only, no read-gate footer, offer line on page 0.
 s.opening=MarketOpening::newGame();
 require(s.opening.arrivalActive(),"opening: newGame arms the arrival");
 for(int page=0;page<kArrivalPages;page++) {
  s.opening.arrivalPage=page; s.opening.arrivalTicks=0;
  const std::string first=speakableText(s,1);
  require(first==std::string(kArrivalStory[static_cast<std::size_t>(page)])+(page==0?tutorialOfferLine():""),"opening: arrival page speaks the story (plus the offer on page 0)");
  require(!contains(first,"Page "), "opening: arrival speakable has no page footer");
  s.opening.arrivalTicks=89;
  require(speakableText(s,1)==first,"opening: arrival speakable is stable before the read gate");
  s.opening.arrivalTicks=90;
  require(speakableText(s,1)==first,"opening: arrival speakable is stable across the read-gate flip (footer excluded)");
  s.opening.arrivalTicks=1000;
  require(speakableText(s,1)==first,"opening: arrival speakable is stable long after the read gate");
 }
 // The offer line disappears once the tutorial is decided.
 s.opening.arrivalPage=0; s.opening.arrivalTicks=0; s.tutorial.decided=true;
 require(speakableText(s,1)==std::string(kArrivalStory[0]),"opening: no offer line once the tutorial is decided");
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
   require(speak==std::string(l.speaker)+": "+l.text,"opening: plain line speaks speaker plus text");
  }
 }
 // First choice: all four options plus the named selection; moving the
 // selection changes only the Selected line.
 s.opening.line=kOpeningFirstChoiceLine;
 for(int sel=0;sel<4;sel++) {
  s.opening.selection=sel;
  const std::string speak=voiceOpeningText(s.opening,false);
  for(int i=0;i<4;i++) require(contains(speak,kOpeningFirstOptions[static_cast<std::size_t>(i)]),"opening: first choice speaks every option");
  require(contains(speak,std::string("Selected: ")+kOpeningFirstOptions[static_cast<std::size_t>(sel)]),"opening: first choice names the selection");
  require(!contains(speak,"> "),"opening: choice speakable has no selection markers");
 }
 // Second choice: three options, selection clamped.
 s.opening.line=kOpeningSecondChoiceLine;
 for(int sel=0;sel<3;sel++) {
  s.opening.selection=sel;
  const std::string speak=voiceOpeningText(s.opening,false);
  for(int i=0;i<3;i++) require(contains(speak,kOpeningSecondOptions[static_cast<std::size_t>(i)]),"opening: second choice speaks every option");
  require(contains(speak,std::string("Selected: ")+kOpeningSecondOptions[static_cast<std::size_t>(sel)]),"opening: second choice names the selection");
 }
 s.opening.selection=99;
 require(contains(voiceOpeningText(s.opening,false),std::string("Selected: ")+kOpeningSecondOptions[2]),"opening: out-of-range selection clamps to the last option");
 s.opening.selection=-5;
 require(contains(voiceOpeningText(s.opening,false),std::string("Selected: ")+kOpeningSecondOptions[0]),"opening: negative selection clamps to the first option");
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
 const int edges[4]={0,80,160,100000};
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
 require(voiceOpeningText(s.opening,false)=="Find the north ramen counter. South doorway: return outside.","opening: far from the counter speaks the search line");
 s.opening.walkers[0].x=0; s.opening.walkers[0].z=-2;
 require(voiceOpeningText(s.opening,false)=="STEAM LANTERN RAMEN\nPress X to order one bowl.","opening: near the counter speaks the order line");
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
  const std::string speak=speakableText(s,15);
  require(!speak.empty(),"tutorial: every lesson speaks");
  require(speak==tutorialText(s.tutorial),"tutorial: lesson speakable equals the lesson card");
  requireSubset(speak,tutorialText(s.tutorial),"tutorial: lesson lines appear in the card");
 }
 // The charge lesson changes when the ready line appears, and only then.
 s.tutorial.active=true; s.tutorial.lesson=TutorialLesson::Charge;
 s.tutorial.chargeReadySeen=false;
 const std::string before=speakableText(s,15);
 s.tutorial.chargeReadySeen=true;
 const std::string after=speakableText(s,15);
 require(before!=after,"tutorial: charge ready line changes the speakable once");
 require(after==tutorialText(s.tutorial),"tutorial: charge speakable still equals the card");
 // The done lesson speaks the completion card.
 s.tutorial.lesson=TutorialLesson::Done;
 require(speakableText(s,15)==tutorialText(s.tutorial),"tutorial: done lesson speaks the completion card");
 // Inactive tutorial falls through to the world branch.
 s.tutorial.active=false;
 require(speakableText(s,15)==voiceGuideText(s,15),"tutorial: inactive tutorial falls through to the guide");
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
  require(speakableText(s,15)==expected,"chat: chat line wins over the guide");
  requireSubset(expected,chatText(s.chats),"chat: line appears in the display chat text");
 }
 // The cook's third line excludes the repeated cat safety notice.
 s.chats.turn.active=true; s.chats.speaker=0; s.chats.variant=2; s.chats.cookOverride=nullptr;
 require(!contains(speakableText(s,15),kCatSafetyNotice),"chat: cook third line excludes the safety notice");
 require(contains(chatText(s.chats),kCatSafetyNotice),"chat: display still carries the safety notice (voice-only exclusion)");
 // The cook override replaces the rotating line; it never applies to
 // other speakers.
 s.chats.variant=0; s.chats.cookOverride="OVERRIDE LINE";
 require(speakableText(s,15)=="OVERRIDE LINE","chat: cook override speaks");
 s.chats.speaker=3;
 require(speakableText(s,15)==std::string(kChatLines[3][0]),"chat: override is ignored for other speakers");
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
 s.voice.announce(speakableText(s,15));
 require(s.voice.sequence==1 && s.voice.text==std::string(kChatLines[0][0]),"chat: opened line is announced once");
 Inputs in=idle();
 for(int t=0;t<25;t++) s.chats.step(in,15);
 require(s.chats.active(),"chat: idle ticks do not close the chat");
 in[0].interact=true;
 s.chats.step(in,15);
 require(!s.chats.active(),"chat: confirm after the minimum ticks closes the chat");
 s.voice.announce(speakableText(s,15));
 require(s.voice.sequence==2 && s.voice.text==voiceGuideText(s,15),"chat: closing advances to the guide (advance-interrupt)");
}
static void testWinter() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Canal,15);
 s.winter.progress.talk();
 s.winter.progress.stage=0; s.winter.progress.ready=true; s.winter.progress.visits=1;
 const std::string first=speakableText(s,15);
 require(contains(first,"TWO BOWLS, ONE WINTER"),"winter: title speaks");
 require(contains(first,"Moment 0 of 6"),"winter: moment position speaks");
 require(contains(first,kWinterStory[0].title),"winter: node title speaks");
 require(contains(first,kWinterStory[0].text),"winter: node text speaks");
 require(contains(first,"Listen without interrupting") && contains(first,"Give them room to talk"),"winter: choices speak");
 require(contains(first,"Selected: Listen without interrupting"),"winter: selection is named");
 require(!contains(first,"Cross/R1"),"winter: continue footer is excluded");
 requireSubset(first,winterText(s.winter,s.world,15),"winter: speakable lines appear in the display text");
 s.winter.progress.selection=1;
 require(contains(speakableText(s,15),"Selected: Give them room to talk"),"winter: moved selection is named");
 s.winter.progress.ready=false;
 const std::string reread=speakableText(s,15);
 require(!contains(reread,"Selected:"),"winter: reread has no choices to name");
 require(contains(reread,kWinterStory[0].text),"winter: reread still speaks the node");
 s.winter.progress.ready=true; s.winter.progress.stage=3;
 require(contains(speakableText(s,15),"Moment 3 of 6"),"winter: later moment position speaks");
 require(contains(speakableText(s,15),kWinterStory[3].text),"winter: later node speaks");
 s.winter.progress.stage=kCustomerScenes; s.winter.progress.ready=false;
 const std::string done=speakableText(s,15);
 require(contains(done,"STORY COMPLETE - their shared home and Pip's adoption persist."),"winter: completion line speaks");
 requireSubset(done,winterText(s.winter,s.world,15),"winter: completion speakable lines appear in the display text");
 // Year two: the continuation arc, its own table and completion line.
 s.winter.progress.active=false;
 s.winter.continuation.talk();
 s.winter.continuation.stage=2; s.winter.continuation.ready=true; s.winter.continuation.visits=3;
 const std::string yearTwo=speakableText(s,15);
 require(contains(yearTwo,"TWO BOWLS, ANOTHER WINTER"),"winter: year-two title speaks");
 require(contains(yearTwo,"Moment 2 of 6"),"winter: year-two moment position speaks");
 require(contains(yearTwo,kWinterYearTwo[2].text),"winter: year-two node speaks");
 s.winter.continuation.stage=kCustomerScenes; s.winter.continuation.ready=false;
 require(contains(speakableText(s,15),"STORY COMPLETE - their second year, shared home, and Pip's adoption persist."),"winter: year-two completion line speaks");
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
 require(!contains(guide,"Press Collect to return to the Market."),"guide: no retreat line in the Market");
 HEAP_SESSION(c);
 exploreIn(c,AreaId::Canal,15);
 require(contains(voiceGuideText(c,15),"Press Collect to return to the Market."),"guide: retreat line speaks outside the Market");
 // Stability: 3600 idle ticks (a full in-game hour of clock advance)
 // must not change the speakable or re-announce.
 HEAP_SESSION(st);
 exploreIn(st,AreaId::Market,15);
 st.brothWalkers.lastEventDay=st.clock.day; // one walker event per day: block spawns
 Inputs in=idle();
 for(int t=0;t<300;t++) st.step(in,15); // drain any arrival banner
 const std::string base=speakableText(st,15);
 st.voice.announce(base);
 for(int t=0;t<3600;t+=60) {
  for(int k=0;k<60;k++) st.step(in,15);
  require(speakableText(st,15)==base,"guide: speakable is stable over 3600 idle ticks");
  st.voice.announce(speakableText(st,15));
 }
 require(st.voice.sequence==1,"guide: no re-announcement over 3600 idle ticks (clock and status excluded)");
}
static void testAmbientAndGeno() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 s.ambientText="FERN: The market smells like rain and broth."; s.ambientTextTicks=240;
 require(speakableText(s,15)==s.ambientText,"ambient: ambient line beats the guide");
 s.ambientTextTicks=0;
 require(speakableText(s,15)==voiceGuideText(s,15),"ambient: expired ambient falls back to the guide");
 s.ambientText=""; s.ambientTextTicks=240;
 require(speakableText(s,15)==voiceGuideText(s,15),"ambient: empty ambient falls back to the guide");
 s.ambientText="GENO: Listen."; s.ambientTextTicks=240;
 s.genoScene.active=true; s.genoScene.ticks=0; s.genoScene.armed=false;
 require(speakableText(s,15)=="GENO'S LESSON\nGENO: Listen.\nListen to Chef Geno. Controls are paused.","geno: lesson speaks with the paused control line");
 s.genoScene.armed=true;
 require(speakableText(s,15)=="GENO'S LESSON\nGENO: Listen.\nListen to Chef Geno. Controls are paused.","geno: armed lesson inside the listen window still speaks the paused line");
 s.genoScene.ticks=400;
 require(speakableText(s,15)=="GENO'S LESSON\nGENO: Listen.\nPress Confirm to explore Worcester.","geno: armed lesson past the listen window speaks the confirm line");
 s.genoScene.armed=false;
 require(speakableText(s,15)=="GENO'S LESSON\nGENO: Listen.\nRelease all controls, then press Confirm to explore Worcester.","geno: unarmed lesson past the listen window speaks the release line");
 s.genoScene.ticks=359;
 require(contains(speakableText(s,15),"Controls are paused."),"geno: tick 359 is still the listen window");
 s.genoScene.ticks=360;
 require(contains(speakableText(s,15),"Release all controls"),"geno: tick 360 leaves the listen window");
 s.ambientText=""; s.genoScene.ticks=0; s.genoScene.armed=false;
 require(speakableText(s,15)=="GENO'S LESSON\n\nListen to Chef Geno. Controls are paused.","geno: empty ambient keeps the display's composition shape");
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
  require(speakableText(s,15)==expected,"fortune: page speaks title plus text");
  requireSubset(expected,fortuneText(s.fortune),"fortune: speakable lines appear in the display text");
  require(!contains(expected,"Cross/R1"),"fortune: continue footer is excluded");
 }
 s.fortune.page=3;
 require(speakableText(s,15)==voiceGuideText(s,15),"fortune: completed fortune falls through to the guide");
 s.fortune.page=99;
 const auto& last=kFortuneScene[2];
 require(speakableText(s,15)==std::string("A RAMEN READING | ")+last.title+"\n"+last.text,"fortune: corrupt page clamps to the last page (the display would read out of bounds)");
 s.fortune.page=0; s.progress.genoGreeted=false; s.world.visited=0;
 require(speakableText(s,15)==voiceGuideText(s,15),"fortune: unestablished page 0 is not blocking");
 s.fortune.page=1;
 require(contains(speakableText(s,15),"A RAMEN READING"),"fortune: page past 0 blocks without establishment");
 s.opening.stage=OpeningStage::OutsideMarket; s.opening.arrivalPage=kArrivalPages; s.world.exploring=false;
 require(speakableText(s,15)=="160 GREEN STREET | Walk through the lit center doorway.","fortune: outside-market stage suppresses the fortune branch");
}
static void testModalGuard() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 s.chats.turn.active=true; s.chats.speaker=0; s.chats.variant=0;
 s.ambientText="LOUD"; s.ambientTextTicks=240;
 s.fortune=FortuneEncounter::mainStory(); s.fortune.page=1; s.progress.genoGreeted=true; s.world.visited=7;
 require(contains(speakableText(s,15),"A RAMEN READING"),"guard: loud content speaks with no modal open");
 s.progress.shopOpen=true;
 require(speakableText(s,15).empty(),"guard: soy case silences the voice");
 s.progress.shopOpen=false;
 s.builder.open=true;
 require(speakableText(s,15).empty(),"guard: bowl builder silences the voice");
 s.builder.open=false;
 s.challenge.open=true;
 require(speakableText(s,15).empty(),"guard: pressure challenge silences the voice");
 s.challenge.open=false;
 s.cooking.open=true;
 require(speakableText(s,15).empty(),"guard: cooking modal silences the voice");
 s.cooking.open=false;
 s.customer.open=true;
 require(speakableText(s,15).empty(),"guard: customer modal silences the voice");
 s.customer.open=false;
 s.festival.stage=FestivalStage::Hub;
 require(speakableText(s,15).empty(),"guard: festival modal silences the voice");
 s.festival.stage=FestivalStage::Closed;
 s.story.active=true;
 require(speakableText(s,15).empty(),"guard: story modal silences the voice");
 s.story.active=false;
 s.cat.menuOpen=true;
 require(speakableText(s,15).empty(),"guard: cat menu silences the voice");
 s.cat.menuOpen=false;
 require(contains(speakableText(s,15),"A RAMEN READING"),"guard: closing the modal restores the voice");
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
 const std::string prompt=speakableText(s,15);
 require(prompt==qteExpected(s.cinematic,*def),"qte: prompt speakable is the display's title plus command");
 require(contains(prompt,"DODGE!"),"qte: prompt command speaks");
 require(!contains(prompt,"seconds") && !contains(prompt,"LEFT") && !contains(prompt,"P1:"),"qte: countdown and per-player status never speak");
 // Step through the whole sequence with no input: the prompt speakable
 // is frozen through the deadline, then the result speaks once.
 bool sawPrep=false,sawAwait=false,sawResult=false;
 Inputs in=idle();
 for(int t=0;t<600 && !s.cinematic.finished;t++) {
  const auto st=s.cinematic.state;
  const std::string speak=speakableText(s,15);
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
 require(speakableText(s,15)==voiceGuideText(s,15),"qte: finished cinematic falls through to the guide");
 // The prelude speaks the guide; the prompt speaks only once visible.
 HEAP_SESSION(pre);
 exploreIn(pre,AreaId::Market,15);
 pre.cinematicDef=def;
 require(pre.cinematic.begin(def->prompts,def->promptCount,false),"qte: sequence begins with the prelude");
 require(pre.cinematic.state==QteState::CinematicStart,"qte: prelude starts in CinematicStart");
 require(speakableText(pre,15)==voiceGuideText(pre,15),"qte: prelude speaks the guide, not the prompt");
 bool appeared=false;
 for(int t=0;t<600 && !appeared;t++) { pre.cinematic.step(idle(),15); appeared=pre.cinematic.promptVisible(); }
 require(appeared,"qte: prompt appears after the prelude");
 require(speakableText(pre,15)==qteExpected(pre.cinematic,*def),"qte: prompt speaks once visible");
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
 require(speakableText(ph,15)==qteExpected(ph.cinematic,*phoenix),"qte: second prompt speaks its own command");
 require(contains(speakableText(ph,15),"PRESS CONFIRM!"),"qte: second prompt command speaks");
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
 const std::string mashSpeak=speakableText(mash,15);
 require(mashSpeak==qteExpected(mash.cinematic,mashDef),"qte: mash prompt speaks title plus command");
 require(contains(mashSpeak,"MASH DODGE!"),"qte: mash command speaks");
 for(int t=0;t<20;t++) {
  Inputs press=idle(); for(int i=0;i<4;i++) press[i].dodge=(t%2==0);
  mash.cinematic.step(press,15);
  require(speakableText(mash,15)==mashSpeak,"qte: mash counts never change the speakable");
 }
 require(mash.cinematic.mashCount(0)>0 && mash.cinematic.mashCount(3)>0,"qte: mash presses were counted for every present player");
 require(mash.cinematic.state==QteState::AwaitingInput,"qte: mash prompt still awaits input below threshold");
 for(int t=0;t<20 && mash.cinematic.state==QteState::AwaitingInput;t++) {
  Inputs press=idle(); for(int i=0;i<4;i++) press[i].dodge=(t%2==0);
  mash.cinematic.step(press,15);
 }
 for(int t=0;t<120 && mash.cinematic.state!=QteState::ResultAnimation && !mash.cinematic.finished;t++) mash.cinematic.step(idle(),15);
 require(mash.cinematic.state==QteState::ResultAnimation,"qte: mash success reaches the result");
 require(speakableText(mash,15)==mashSpeak.substr(0,mashSpeak.find('\n'))+"\nDODGED!","qte: mash success speaks DODGED!");
 // Tutorial practice prompt speaks through the tutorial QTE path.
 HEAP_SESSION(tut);
 exploreIn(tut,AreaId::Market,15);
 tut.tutorial.active=true; tut.tutorial.lesson=TutorialLesson::Qte; tut.tutorial.qteStarted=true;
 QtePrompt pp{};
 pp.action=QteAction::Dodge; pp.targetPlayer=-1; pp.windowTicks=60;
 require(tut.tutorial.qte.begin(&pp,1,true),"qte: tutorial practice sequence begins");
 require(tut.tutorial.qteVisible(),"qte: tutorial practice prompt is visible");
 require(speakableText(tut,15)==qteExpected(tut.tutorial.qte,MovesTutorial::practiceDef()),"qte: practice prompt speaks title plus command");
 require(contains(speakableText(tut,15),"DODGE!"),"qte: practice command speaks");
 // Boss transitions speak their titles; other transitions stay silent.
 HEAP_SESSION(tr);
 tr.opening.stage=OpeningStage::Fight;
 tr.arena.boss.state=BossState::Transition; tr.arena.boss.transitionTo=2;
 require(speakableText(tr,15)=="PHOENIX FLOWER","qte: phase 2 transition speaks its title");
 tr.arena.boss.transitionTo=3;
 require(speakableText(tr,15)=="POLTRIUMPH","qte: phase 3 transition speaks its title");
 tr.arena.boss.transitionTo=1;
 require(speakableText(tr,15).empty(),"qte: transition to phase 1 is silent");
 tr.arena.boss.transitionTo=4;
 require(speakableText(tr,15).empty(),"qte: transition to phase 4 is silent");
 tr.arena.boss.transitionTo=2;
 tr.regional.emplace(KettleWardenEncounter{BossId::KettleWarden,15});
 require(speakableText(tr,15).empty(),"qte: stale opening transition is silent during a regional fight");
 // The Geno branch wins over the QTE overlay when Geno is active.
 HEAP_SESSION(geno);
 exploreIn(geno,AreaId::Market,15);
 geno.cinematicDef=def;
 require(geno.cinematic.begin(def->prompts,def->promptCount,true),"qte: Geno test sequence begins");
 geno.genoScene.active=true; geno.genoScene.armed=true; geno.genoScene.ticks=0; geno.ambientText="GENO: Listen.";
 require(contains(speakableText(geno,15),"GENO'S LESSON"),"qte: Geno branch wins over the QTE overlay");
 require(!contains(speakableText(geno,15),"DODGE!"),"qte: Geno-armed prompt does not speak as a QTE command");
}
static void testFight() {
 HEAP_SESSION(s);
 s.opening.stage=OpeningStage::Fight;
 s.arena=makeOpeningFight(); s.arena.setPresence(15);
 require(speakableText(s,15).empty(),"fight: mid-fight is silent");
 for(int hp:{600,300,1}) {
  s.arena.targetHealth=hp;
  require(speakableText(s,15).empty(),"fight: boss HP never speaks mid-fight");
 }
 s.arena.players[0].health=1;
 require(speakableText(s,15).empty(),"fight: player HP never speaks mid-fight");
 s.arena.players[0].health=100;
 s.arena.targetHealth=0;
 const std::string victory=speakableText(s,15);
 require(contains(victory,"Victory!\nThe chicken returns to normal and leaves."),"fight: victory heading speaks (Java mirror, pinned)");
 require(!contains(victory,"VICTORY RECORDED"),"fight: victory speakable drops the progress first line");
 s.progress.result=RunResult::Victory;
 const std::string victoryRetry=speakableText(s,15);
 require(contains(victoryRetry,"Cross: retry"),"fight: victory speakable includes the retry line");
 require(!contains(victoryRetry,"VICTORY RECORDED"),"fight: victory retry speakable drops the progress first line");
 s.progress.retryArmed=true;
 const std::string armed=speakableText(s,15);
 require(armed!=victoryRetry && contains(armed,"press again to confirm"),"fight: retry-armed line speaks");
 s.progress.result=RunResult::Defeat; s.arena.targetHealth=300; s.progress.retryArmed=false;
 const std::string defeat=speakableText(s,15);
 require(contains(defeat,"You're cooked\nYour campaign progress is safe."),"fight: defeat heading speaks (Java mirror, pinned)");
 require(!contains(defeat,"DEFEAT RECORDED"),"fight: defeat speakable drops the progress first line");
 require(contains(defeat,"Cross: retry"),"fight: defeat speakable includes the retry line");
 s.progress.result=RunResult::Active;
 for(auto& p:s.arena.players) if(p.present) p.health=0;
 require(contains(speakableText(s,15),"You're cooked"),"fight: all present players down speaks defeat");
 s.arena.players[0].health=10;
 require(speakableText(s,15).empty(),"fight: one living player silences the defeat");
 s.arena.setPresence(0);
 require(speakableText(s,15).empty(),"fight: no present players is silent, never a false defeat");
 exploreIn(s,AreaId::Market,15);
 s.arena.targetHealth=0;
 require(speakableText(s,15)==voiceGuideText(s,15),"fight: exploring suppresses the fight branch");
 HEAP_SESSION(r);
 r.opening.stage=OpeningStage::Fight;
 r.regional.emplace(KettleWardenEncounter{BossId::KettleWarden,1});
 r.regional->arena().players[0].health=0;
 require(contains(speakableText(r,15),"You're cooked"),"fight: regional defeat speaks");
 r.regional->arena().players[0].health=10;
 require(speakableText(r,15).empty(),"fight: regional fight with a living player is silent");
 r.regional->arena().players[0].present=false;
 require(speakableText(r,15).empty(),"fight: regional fight with no present players is silent");
 r.regional->arena().players[0].present=true; r.regional->arena().players[0].health=10;
 r.regional->setBossHealth(0);
 require(speakableText(r,15).empty(),"fight: regional boss at 0 HP with living players stays silent (snapshot rule)");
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
 require(contains(speakableText(s,15),"A RAMEN READING"),"priority: fortune beats QTE, tutorial, Geno, chat, ambient");
 s.fortune.campaign=false;
 require(speakableText(s,15)==tutorialText(s.tutorial),"priority: tutorial beats the Geno-gated QTE and the world chain");
 s.tutorial.active=false;
 require(contains(speakableText(s,15),"GENO'S LESSON"),"priority: Geno beats chat and ambient");
 s.genoScene.active=false;
 require(contains(speakableText(s,15),"DODGE!"),"priority: QTE beats chat and ambient");
 s.cinematicDef=nullptr; s.cinematic.reset();
 require(speakableText(s,15)==std::string(kChatLines[0][0]),"priority: chat beats ambient and guide");
 s.chats.turn.active=false;
 require(speakableText(s,15)=="AMBIENT","priority: ambient beats guide");
 s.ambientTextTicks=0;
 require(speakableText(s,15)==voiceGuideText(s,15),"priority: guide is the world fallback");
 HEAP_SESSION(w);
 exploreIn(w,AreaId::Canal,15);
 w.winter.progress.talk(); w.winter.progress.stage=0; w.winter.progress.ready=true; w.winter.progress.visits=1;
 w.ambientText="AMBIENT"; w.ambientTextTicks=240;
 require(contains(speakableText(w,15),"TWO BOWLS, ONE WINTER"),"priority: winter beats ambient");
 w.chats.turn.active=true; w.chats.speaker=1; w.chats.variant=1;
 require(speakableText(w,15)==std::string(kChatLines[1][1]),"priority: chat beats winter");
}
static void testPresenceAndIntegration() {
 HEAP_SESSION(s);
 exploreIn(s,AreaId::Market,15);
 require(speakableText(s,0xFFFFFFFF)==speakableText(s,4095),"presence: garbage bits are masked");
 require(speakableText(s,0xFFFF)==speakableText(s,4095),"presence: high bits are masked");
 require(voiceGuideText(s,0xFFFFFFFF)==voiceGuideText(s,4095),"presence: guide masks garbage bits");
 require(speakableText(s,0)==voiceGuideText(s,0),"presence: zero presence still derives the guide");
 require(speakableText(s,4095)==speakableText(s,4095),"presence: 12-player derivation is deterministic");
 // Rapid modal churn: 100 open/close cycles end consistent.
 HEAP_SESSION(c);
 exploreIn(c,AreaId::Market,15);
 for(int i=0;i<100;i++) {
  c.chats.turn.active=true; c.chats.speaker=i%6; c.chats.variant=i%3;
  c.voice.announce(speakableText(c,15));
  c.chats.turn.active=false;
  c.voice.announce(speakableText(c,15));
 }
 require(c.voice.text==voiceGuideText(c,15),"churn: 100 chat open/close cycles end on the guide");
 require(c.voice.sequence==200,"churn: every open and close advanced the sequence exactly once");
 // Scripted playthrough: the queue advances exactly on speakable changes.
 HEAP_SESSION(p);
 std::vector<std::string> script;
 p.opening=MarketOpening::newGame();
 script.push_back(speakableText(p,1));
 p.opening.arrivalPage=1;
 script.push_back(speakableText(p,1));
 p.opening.arrivalPage=kArrivalPages; p.opening.stage=OpeningStage::Dialogue; p.opening.line=0;
 script.push_back(speakableText(p,1));
 p.opening.line=2;
 script.push_back(speakableText(p,1));
 p.opening.stage=OpeningStage::Entrance; p.opening.entranceTicks=0;
 script.push_back(speakableText(p,1));
 p.opening.stage=OpeningStage::Fight; p.arena=makeOpeningFight(); p.arena.setPresence(1);
 script.push_back(speakableText(p,1));
 p.arena.targetHealth=0;
 script.push_back(speakableText(p,1));
 exploreIn(p,AreaId::Market,1);
 script.push_back(speakableText(p,1));
 p.chats.turn.active=true; p.chats.speaker=0; p.chats.variant=0;
 script.push_back(speakableText(p,1));
 p.chats.turn.active=false;
 script.push_back(speakableText(p,1));
 p.cooking.open=true;
 script.push_back(speakableText(p,1));
 require(script.size()==11,"playthrough: script has eleven frames");
 require(script[5].empty() && script[10].empty(),"playthrough: mid-fight and modal-guard frames are silent");
 for(const auto& text:script) p.voice.announce(text);
 require(p.voice.sequence==9,"playthrough: sequence counts the nine spoken lines");
 require(p.voice.stopSequence==2,"playthrough: stop counts the two silences");
 require(p.voice.text.empty(),"playthrough: the guard leaves the queue empty");
}
int main() {
 testQueue();
 testOpening();
 testTutorial();
 testChat();
 testWinter();
 testGuide();
 testAmbientAndGeno();
 testFortune();
 testModalGuard();
 testQte();
 testFight();
 testPriority();
 testPresenceAndIntegration();
 std::cout<<"voice_tests: "<<checks<<" checks passed\n";
 return 0;
}

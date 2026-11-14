// Speakable text derivation (Voice milestone, C4; Boss decision
// 2026-11-14: on-device TTS, one voice for everything).
//
// speakableText() answers one question each rendered frame: what is the
// player reading right now? The frame loop feeds the answer to the
// VoiceQueue (gameplay/voice_queue.h); the Java poll speaks it. The
// derivation is pure and host-tested; it reads Session state and
// changes nothing.
//
// PRINCIPLE (recorded in DECISIONS.md): dialogue and prompts are
// spoken; status is never spoken. Status lines (HP, party lines, clock,
// tether, fullness/tickets/tray, QTE countdowns and per-player status,
// per-player menu cursors, static control hints, the repeated cat
// safety notice) change constantly or repeat identically, so speaking
// them would chatter or dump. What speaks: dialogue lines, the
// exploration prompts, tutorial lessons, QTE commands, modal headings
// and single-focus selections, fight-result headings. Single-focus
// selections (opening choices, winter choices, the pause menu) speak a
// trailing "Selected: ..." line naming the focus; multi-cursor menus
// (counter, cat, soy case, bowl builder) have no single focus to name,
// so they speak headings and static content only.
//
// PRIORITY mirrors the display branches (GameActivity.onDrawFrame and
// the JNI text getters): modal guard, fortune, QTE overlay, tutorial,
// the in-world chain (Geno, chat, winter, ambient, guide prompts),
// counter, opening, fight result. Every branch reuses the display's own
// predicates and component functions, so the voice cannot drift from
// the screen: where the speakable differs from the display text it is
// strictly a subset (plus "Selected:" lines), pinned by correspondence
// tests in tests/voice_tests.cpp.
//
// BOUNDS: the derivation never reads beyond the tables it indexes (all
// indices are clamped), never allocates unboundedly (one small string
// per frame), and takes presence masked to 12 bits (callers pass the
// frame mask; garbage bits are ignored, never trusted).
#pragma once
#include <algorithm>
#include <string>
#include "session.h"
namespace ramen {
// A QTE prompt/result token: the only second lines cinematicDisplay()
// ever emits while a prompt is visible (qte.h promptText plus the two
// ResultAnimation outcomes). Anything else on line 2 means no prompt is
// showing, so the QTE branch yields to the branch below it.
inline bool voiceIsQtePromptLine(const std::string& line) {
 return line=="DODGE!" || line=="PRESS CONFIRM!" || line=="DODGE LEFT!" || line=="DODGE RIGHT!" || line=="HOLD, THEN RELEASE!" || line=="MASH DODGE!" || line=="STRUCK!" || line=="DODGED!";
}
// The QTE overlay speakable: title + command, never the countdown or the
// per-player status (both change every tick/press and would restart the
// utterance constantly). Mirrors the cinematicText JNI's source order
// (cinematic, tutorial practice, boss transition) except the Geno-armed
// prompt, which the Geno branch speaks as its own control line, and
// except stale opening-arena transitions during a regional fight (the
// regional arena is separate; a Transition left in the idle opening
// arena is stale by construction, so it stays silent here).
inline std::string voiceQteText(const Session& s) {
 std::string display;
 if(s.cinematicActive() && s.cinematicDef!=nullptr) display=cinematicDisplay(s.cinematic,*s.cinematicDef);
 else if(s.tutorial.qteVisible()) display=cinematicDisplay(s.tutorial.qte,MovesTutorial::practiceDef());
 else if(!s.regionalActive() && s.arena.boss.state==BossState::Transition) {
  if(s.arena.boss.transitionTo==2) return "PHOENIX FLOWER";
  if(s.arena.boss.transitionTo==3) return "POLTRIUMPH";
  return "";
 } else return "";
 if(display.empty()) return "";
 const auto first=display.find('\n');
 if(first==std::string::npos) return "";
 const auto second=display.find('\n',first+1);
 const std::string command=second==std::string::npos?display.substr(first+1):display.substr(first+1,second-first-1);
 if(!voiceIsQtePromptLine(command)) return "";
 return display.substr(0,first)+"\n"+command;
}
// The current chat bubble line, verbatim as authored (the line carries
// its own speaker prefix for speakers 0-4; the empty-panel lines are
// narration). The CONVERSATION header, tone tag, glyph, and continue
// hint are display chrome, not spoken; the repeated cat safety notice
// appended to the cook's third line is excluded by the status rule.
inline std::string voiceChatLine(const NpcChats& c) {
 if(!c.active() || c.speaker<0 || c.speaker>=kChatSpeakers || c.variant<0 || c.variant>=3) return "";
 if(c.speaker==0 && c.cookOverride!=nullptr) return c.cookOverride;
 return kChatLines[static_cast<std::size_t>(c.speaker)][static_cast<std::size_t>(c.variant)];
}
// The winter modal speakable: title, moment position, the moment's node
// title and text, the choice list with the selection named, and the
// completion line. The calendar preamble, the continue footer, and the
// safety notice are excluded. When no moment is playing, the table line
// and the availability/eligibility line speak instead. Mirrors
// winterText()'s field reads; the caller gates on modalActive().
inline std::string voiceWinterText(const WinterRomance& w,const DistrictWorld& world,unsigned presence) {
 if(!world.exploring || world.area!=AreaId::Canal) return "";
 const bool yearTwo=w.progress.complete() && !w.progress.active;
 const Narrative& arc=yearTwo?w.continuation:w.progress;
 const auto& story=yearTwo?kWinterYearTwo:kWinterStory;
 const std::string title=yearTwo?"TWO BOWLS, ANOTHER WINTER":"TWO BOWLS, ONE WINTER";
 if(arc.active) {
  const int stage=arc.stage;
  const int page=arc.ready?stage:std::max(0,stage-1);
  if(page<0 || page>=6) return title;
  const auto& node=story[static_cast<std::size_t>(page)];
  std::string out=title+"\nMoment "+std::to_string(stage)+" of 6\n"+node.title+"\n"+node.text;
  if(!yearTwo && page==0 && arc.ready) {
   out+="\nListen without interrupting\nGive them room to talk";
   out+=std::string("\nSelected: ")+(arc.selection==0?"Listen without interrupting":"Give them room to talk");
  }
  if(arc.complete()) out+=yearTwo?"\nSTORY COMPLETE - their second year, shared home, and Pip's adoption persist.":"\nSTORY COMPLETE - their shared home and Pip's adoption persist.";
  return out;
 }
 std::string out=title+"\nMira and Eli's table is at (-3, 2.4), near Copper Spoon Ramen. Square or CANAL MOMENT nearby: observe.";
 const int stage=std::min(5,std::max(0,arc.stage));
 if(yearTwo) {
  if(!w.eligibleYearTwo()) out+="\nThey are living between visits. Return in "+std::string(kRomanceSeasons[static_cast<std::size_t>(kYearTwoConditions[static_cast<std::size_t>(stage)])])+" for the next Year Two moment; the final epilogue needs a later winter.";
  else out+=w.nearby(world,presence)!=0?"\nA Year Two moment is available here.":"\nWalk toward their table to observe.";
 } else {
  if(!w.eligible()) out+="\nThey are living between visits. Return in "+std::string(kRomanceSeasons[static_cast<std::size_t>(kRomanceConditions[static_cast<std::size_t>(stage)])])+" for the next moment; the adoption also needs their growing bond, and the epilogue a later winter.";
  else out+=w.nearby(world,presence)!=0?"\nA moment is available here.":"\nWalk toward their table to observe.";
 }
 return out;
}
// The exploration guide speakable: the guide head's prompts, in the
// same order explorationGuideText() composes them (objective, boss
// prompts, selection line, talk prompts, chat prompts, walk-up prompts,
// gate prompts, first-time hints, retreat line). Excluded: the nearby
// profiles (presence facts that flicker as walkers move), the clock
// line (advances constantly), the tether line (status), and the area
// detail below the head (per-player status that changes every step).
// The result changes only when a prompt appears, disappears, or is
// replaced, so walking never re-triggers speech.
inline std::string voiceGuideText(const Session& s,unsigned presence) {
 presence&=4095u;
 std::string head;
 auto add=[&](std::string part) {
  while(!part.empty() && part.back()=='\n') part.pop_back();
  if(part.empty()) return;
  if(!head.empty()) head+="\n";
  head+=part;
 };
 add(s.explorationGoal());
 add(s.bossPromptLines(presence));
 add(s.selectionPromptLines(presence));
 add(s.npcPromptLines(presence));
 add(s.chatPromptLines(presence));
 add(s.walkupPromptLines(presence));
 add(s.gatePromptLines(presence));
 add(s.hintLines());
 if(s.world.area!=AreaId::Market && !s.world.inTechnocopia()) add("Press Collect to return to the Market.");
 return head;
}
// The opening speakable, mirroring openingText() minus the read-gate
// footer (its "reading..." / "Press X to continue." flip would restart
// the page mid-read), the "Order so far" status line, and the selection
// markers (the "Selected:" line names the focus instead). Choice lines
// speak the speaker line, every option, and the selection; response
// lines speak the speaker line and the response.
inline std::string voiceOpeningText(const MarketOpening& o,bool offerDue) {
 std::string out;
 if(o.arrivalActive()) {
  if(o.arrivalPage<0 || o.arrivalPage>=kArrivalPages) return "";
  out=kArrivalStory[static_cast<std::size_t>(o.arrivalPage)];
 } else if(o.stage==OpeningStage::Fight) {
  return "";
 } else if(o.walking()) {
  if(o.stage==OpeningStage::OutsideMarket) out="160 GREEN STREET | Walk through the lit center doorway.";
  else {
   bool near=false;
   for(unsigned i=0;i<12;i++) near=near||o.nearCounter(i);
   out=near?"STEAM LANTERN RAMEN\nPress X to order one bowl.":"Find the north ramen counter. South doorway: return outside.";
  }
 } else if(o.stage==OpeningStage::Entrance) {
  if(o.entranceTicks<80) out="THE MARKET GOES QUIET: Four ajitama hit the counter. Every chopstick in the market stops mid-air.";
  else if(o.entranceTicks<160) out="SOMETHING GOLDEN DROPS IN: THE GOLDEN CHICKEN has smelled the ajitama.";
  else out="EGGS EVERYWHERE: Your four ajitama scatter, and hundreds more eggs spill across the market floor. Square picks them up. Fight!";
 } else {
  if(o.line<0 || o.line>=kOpeningLineCount) return "";
  const auto& l=kOpeningScript[static_cast<std::size_t>(o.line)];
  out=std::string(l.speaker)+": ";
  if(o.line==kOpeningFirstChoiceLine+1) out+=kOpeningFirstResponses[static_cast<std::size_t>(std::clamp(o.firstChoice,0,3))];
  else if(o.line==kOpeningSecondChoiceLine+1) out+=kOpeningSecondResponses[static_cast<std::size_t>(std::clamp(o.secondChoice,0,2))];
  else out+=l.text;
  if(l.choices>0) {
   const bool first=o.line==kOpeningFirstChoiceLine;
   const int count=first?4:3;
   for(int i=0;i<l.choices && i<count;i++) out+=std::string("\n")+(first?kOpeningFirstOptions[static_cast<std::size_t>(i)]:kOpeningSecondOptions[static_cast<std::size_t>(i)]);
   const int selected=std::clamp(o.selection,0,count-1);
   out+=std::string("\nSelected: ")+(first?kOpeningFirstOptions[static_cast<std::size_t>(selected)]:kOpeningSecondOptions[static_cast<std::size_t>(selected)]);
  }
 }
 if(offerDue) out+=tutorialOfferLine();
 return out;
}
// The fight-result speakable, mirroring the Java fight branch
// (GameActivity.onDrawFrame) and the snapshot[125] outcome rule in
// native.cpp: the result heading plus progressText minus its first line
// (the heading replaces that line on screen, so it is dropped here too).
// Mid-fight the branch is empty: boss HP and party lines are status.
// The two heading strings mirror the Java literals; the mirror pair is
// recorded in DECISIONS.md and pinned by tests/voice_tests.cpp.
inline std::string voiceFightText(const Session& s,unsigned presence) {
 presence&=4095u;
 const bool inRegional=s.regionalActive();
 const Arena& snapArena=inRegional?s.regional->arena():s.arena;
 bool any=false,living=false;
 for(const auto& p:snapArena.players) if(p.present) { any=true; living=living||p.health>0; }
 int outcome=0;
 if(inRegional) outcome=(any && !living)?2:0;
 else if(s.world.exploring || !s.opening.fightReady()) return "";
 else if(s.progress.result==RunResult::Defeat) outcome=2;
 else if(s.arena.targetHealth==0) outcome=1;
 else if(any && !living) outcome=2;
 if(outcome==0) return "";
 std::string out=outcome==1?"Victory!\nThe chicken returns to normal and leaves.":"You're cooked\nYour campaign progress is safe.";
 std::string rest=progressText(s.progress,s.meal,presence);
 const auto first=rest.find('\n');
 if(first==std::string::npos) return out;
 rest=rest.substr(first+1);
 while(!rest.empty() && (rest.back()=='\n' || rest.back()==' ')) rest.pop_back();
 if(!rest.empty()) out+="\n"+rest;
 return out;
}
// What the player is reading right now, or "" when nothing speakable is
// shown. Priority mirrors the display branches; see the header comment.
// Batch 1 voices the world/opening/cinematic/tutorial/fight surfaces;
// the modal guard returns "" for the counter and the cooking, builder,
// challenge, soy, customer, festival, story, and cat modals until
// Batch 2 voices each one (an open modal silences the voice rather than
// speaking the covered content underneath it).
inline std::string speakableText(const Session& s,unsigned presence) {
 presence&=4095u;
 if(s.progress.shopOpen || s.builder.open || s.challenge.open || s.cooking.open || s.customer.open || s.festival.open() || s.story.active || s.cat.menuOpen) return "";
 if(s.fortuneBlocking()) {
  const int page=std::clamp(s.fortune.page,0,2);
  const auto& node=kFortuneScene[static_cast<std::size_t>(page)];
  return std::string("A RAMEN READING | ")+node.title+"\n"+node.text;
 }
 if(!s.genoScene.active) {
  const std::string qte=voiceQteText(s);
  if(!qte.empty()) return qte;
 }
 if(s.tutorial.active) return tutorialText(s.tutorial);
 if(s.world.exploring) {
  if(s.genoScene.active) {
   std::string out="GENO'S LESSON\n"+s.ambientText;
   out+=s.genoScene.ticks<360?"\nListen to Chef Geno. Controls are paused.":s.genoScene.armed?"\nPress Confirm to explore Worcester.":"\nRelease all controls, then press Confirm to explore Worcester.";
   return out;
  }
  if(s.chats.active()) return voiceChatLine(s.chats);
  if(s.winter.modalActive()) return voiceWinterText(s.winter,s.world,presence);
  if(!s.ambientText.empty() && s.ambientTextTicks>0) return s.ambientText;
  return voiceGuideText(s,presence);
 }
 if(s.meal.counterOpen) return "";
 if(!s.opening.fightReady()) return voiceOpeningText(s.opening,s.tutorialOfferDue());
 return voiceFightText(s,presence);
}
} // namespace ramen

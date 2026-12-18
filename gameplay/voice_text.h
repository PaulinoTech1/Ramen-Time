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
// and the selected option, fight-result headings. Option groups speak
// the selected line only, never the full list: the player learns the
// list by moving through it, and the queue's line delta (voice_queue.h)
// re-speaks only the changed line on a move, so a menu never re-reads
// its whole page at a choice. Travel speaks the arrival area name once
// on entry and nothing about places passed: gate prompts (proximity
// names for the place beyond the gate) and map route intermediates
// stay silent, and arrival banners speak their area-name line only.
//
// PRIORITY mirrors the display branches (GameActivity.onDrawFrame and
// the JNI text getters): challenge, cooking, builder, soy, fortune, QTE
// overlay, tutorial, map summary (exploring only), the in-world chain
// (Geno, chat, winter, ambient, guide prompts), counter, opening, fight
// result. Every branch reuses the display's own predicates and component
// functions, so the voice cannot drift from the screen: where the
// speakable differs from the display text it is strictly a subset,
// pinned by correspondence tests in tests/voice_tests.cpp. Modal texts
// are derived from the display text itself by voiceShapeModalText
// (footer/meter/safety-notice removal, marked-lines-only option groups),
// so new content lines speak by default.
//
// BOUNDS: the derivation never reads beyond the tables it indexes (all
// indices are clamped), never allocates unboundedly (one small string
// per frame), and takes presence masked to 12 bits (callers pass the
// frame mask; garbage bits are ignored, never trusted).
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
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
// title and text, the selected choice, and the completion line. The
// calendar preamble, the continue footer, and the safety notice are
// excluded, and the unselected choice never speaks: moving the choice
// re-speaks only the newly selected line (the queue delta). When no
// moment is playing, the table line and the availability/eligibility
// line speak instead. Mirrors winterText()'s field reads; the caller
// gates on modalActive().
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
   out+=std::string("\n")+(arc.selection==0?"Listen without interrupting":"Give them room to talk");
  }
  if(arc.complete()) out+=yearTwo?"\nSTORY COMPLETE - their second year, shared home, and Pip's adoption persist.":"\nSTORY COMPLETE - their shared home and Pip's adoption persist.";
  return out;
 }
 std::string out=title+"\nMira and Eli's table is at (-3, 2.4), near Copper Spoon Ramen. Square or CANAL MOMENT nearby: observe.";
 const int stage=std::min(5,std::max(0,arc.stage));
 // H-F3 (mirror of winterText): the between-moments line names only
 // the season condition, never the adoption or the epilogue. H-F11
 // (mirror): when feeding is unavailable, say so.
 if(yearTwo) {
  if(!w.eligibleYearTwo()) out+="\nThey are living between visits. Return in "+std::string(kRomanceSeasons[static_cast<std::size_t>(kYearTwoConditions[static_cast<std::size_t>(stage)])])+" for the next Year Two moment.";
  else out+=w.nearby(world,presence)!=0?"\nA Year Two moment is available here.":"\nWalk toward their table to observe.";
 } else {
  if(!w.eligible()) out+="\nThey are living between visits. Return in "+std::string(kRomanceSeasons[static_cast<std::size_t>(kRomanceConditions[static_cast<std::size_t>(stage)])])+" for the next moment.";
  else out+=w.nearby(world,presence)!=0?"\nA moment is available here.":"\nWalk toward their table to observe.";
 }
 if(stage>=3 && w.stray.hunger<20) out+="\nPip is full for now, so feeding adds no trust.";
 return out;
}
// The exploration guide speakable: the guide head's prompts, in the
// same order explorationGuideText() composes them (objective,
// story-quest line, boss prompts, selection line, talk prompts, chat
// prompts, walk-up prompts, first-time hints, retreat line). The
// story-quest line is the same helper the visual guide calls, with
// the same persisted inputs, so voice and screen agree on whether
// the line is present. Excluded: the nearby profiles
// (presence facts that flicker as walkers move), the clock line
// (advances constantly), the tether line (status), the area detail
// below the head (per-player status that changes every step), and the
// gate prompts: a gate prompt names the place beyond the gate and
// appears whenever a walker passes a gate, so speaking it reads every
// place the party goes by (TTS limit fix: travel speaks the arrival
// area name once, in the ambient branch below, and nothing passed).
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
 const QuestDerivationInputs questIn{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
 // Batch C (R2): single-active, mirroring the visual guide head: while
 // the picked quest drives the guide line, the story line stays out of
 // voice too, so voice and screen keep agreeing on whether the line is
 // present. During Recovery the pick is dormant and voice behaves
 // exactly as today.
 if(!s.activeQuestGuidanceActive()) add(storyQuestGuidanceLine(questIn,&s.bossProgress,s.world.area));
 // Batch F (R5): the Market signal line speaks here. Voice composes
 // the prompt helpers without the visual guide head, and the prompt
 // suffix carries the counter signal only, so without this line the
 // Market signal would be silent in voice output.
 if(s.world.area==AreaId::Market) add(s.marketSignalLine());
 // Errand notes speak too, so voice and the guide head agree.
 if(!s.regional.has_value()) add(storyErrandLines(s.quests));
 add(s.bossPromptLines(presence));
 add(s.selectionPromptLines(presence));
 add(s.npcPromptLines(presence));
 add(s.chatPromptLines(presence));
 add(s.walkupPromptLines(presence));
 add(s.hintLines());
 if(s.world.area!=AreaId::Market && !s.world.inTechnocopia()) add(s.marketRetreatLine());
 // Batch F (R5) coherence fix F1: the prompt blocks above each carry
 // the counter signal line, so with several players at different talk
 // spots the same line repeats; keep the first occurrence only.
 return Session::dedupeRepeatedLine(head,s.counterSignalLine());
}
// The opening speakable, mirroring openingText() minus the read-gate
// footer (its "reading..." / "Press X to continue." flip would restart
// the page mid-read), the "Order so far" status line, and the selection
// markers (the selected option speaks bare, like the pause menu).
// Choice lines speak the speaker line and the selected option only:
// the unselected options never speak, so moving the choice re-speaks
// only the newly selected line (the queue delta). Response lines speak
// the speaker line and the response.
inline std::string voiceOpeningText(const MarketOpening& o,bool offerDue,unsigned presence=1u,unsigned companions=0u) {
 std::string out;
 if(o.arrivalActive()) {
  if(o.arrivalPage<0 || o.arrivalPage>=kArrivalPages) return "";
  out=kArrivalStory[static_cast<std::size_t>(o.arrivalPage)];
 } else if(o.stage==OpeningStage::Fight) {
  return "";
 } else if(o.walking()) {
  if(o.stage==OpeningStage::OutsideMarket) out="160 GREEN STREET | Walk with the left stick through the lit center doorway.";
  else {
   bool near=false;
   for(unsigned i=0;i<12;i++) near=near||((presence&(1u<<i))!=0 && o.nearCounter(i));
   out=near?"KURU KURU RAMEN\nPress Confirm (X) to order one bowl.":kOpeningMeetGeno;
  }
 } else if(o.stage==OpeningStage::Entrance) {
  if(o.entranceTicks<0 || o.entranceTicks>kOpeningEntranceTicks) return "";
  if(o.entranceTicks<80) out="THE MARKET GOES QUIET: Four ajitama hit the counter. Every chopstick in the market stops mid-air.";
  else if(o.entranceTicks<160) out="SOMETHING GOLDEN DROPS IN: THE GOLDEN CHICKEN has smelled the ajitama.";
  else out="EGGS EVERYWHERE: Your four ajitama scatter, and hundreds more eggs spill across the market floor. Square picks them up, R1 throws, Circle dodges, hold R2 to charge, L1 guards. Fight!";
 } else {
  if(o.line<0 || o.line>=kOpeningLineCount) return "";
  const auto& l=kOpeningScript[static_cast<std::size_t>(o.line)];
  const PartyView view=makePartyView(presence,companions);
  out=std::string(l.speaker)+": "+openingLineBody(o.line,o.firstChoice,o.secondChoice,view);
  if(l.choices>0) {
   const bool first=o.line==kOpeningFirstChoiceLine;
   const int count=first?4:3;
   const int selected=std::clamp(o.selection,0,count-1);
   out+=std::string("\n")+(first?kOpeningFirstOptions[static_cast<std::size_t>(selected)]:kOpeningSecondOptions[static_cast<std::size_t>(selected)]);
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
 // Batch E (R3): the victory handoff speaks on the victory result,
 // the same derivation the results screen appends. Defeat results
 // never carry it.
 if(outcome==1) { const auto handoff=s.victoryHandoffText(); if(!handoff.empty()) out+="\n"+handoff; }
 return out;
}
// Shared shaping for modal display texts (Batch 2): the display text is
// the source of truth, so the speakable is derived from it by line
// surgery rather than duplicated literals. Dropped: control footers
// ("Cross/R1..." and "Left stick..." lines), the live Heat meter line,
// empty lines, and (optionally) the repeated cat safety notice.
// Stripped: the hint suffix on STAGE and PRESSURE CHALLENGE headings
// (cut at the first " | "). Option groups (maximal runs of "> " / "  "
// lines) speak their MARKED lines only, bare: the cursor is the
// selection, so the unmarked options never speak and a move re-speaks
// only the newly selected line (with the queue delta). A group with no
// marker is static indented content, not a choice, and speaks whole.
// A lone marker line (a single action, e.g. "> I'll cook it") speaks
// plainly, as before. Every other line speaks verbatim, so new content
// lines speak by default and only the known status lines stay silent.
inline std::string voiceShapeModalText(const std::string& display,bool dropSafetyNotice) {
 std::string text=display;
 if(dropSafetyNotice) {
  const std::string notice=kCatSafetyNotice;
  std::size_t at=0;
  while((at=text.find(notice,at))!=std::string::npos) {
   std::size_t end=at+notice.size();
   if(end<text.size() && text[end]=='\n') ++end;
   else if(at>0 && text[at-1]=='\n') --at;
   text.erase(at,end-at);
  }
 }
 std::vector<std::string> lines;
 for(std::size_t at=0;at<text.size();) {
  const auto nl=text.find('\n',at);
  if(nl==std::string::npos) { lines.push_back(text.substr(at)); break; }
  lines.push_back(text.substr(at,nl-at));
  at=nl+1;
 }
 std::string out;
 auto emit=[&](const std::string& line) { if(!out.empty()) out+="\n"; out+=line; };
 for(std::size_t i=0;i<lines.size();) {
  const std::string& line=lines[i];
  if(line.empty() || line.rfind("Cross/R1",0)==0 || line.rfind("Left stick",0)==0 || line.rfind("Heat [",0)==0) { ++i; continue; }
  if(line.rfind("> ",0)==0 || line.rfind("  ",0)==0) {
   std::size_t j=i;
   bool marked=false;
   while(j<lines.size() && (lines[j].rfind("> ",0)==0 || lines[j].rfind("  ",0)==0)) {
    marked=marked || lines[j].rfind("> ",0)==0;
    ++j;
   }
   for(std::size_t k=i;k<j;k++) if(!marked || lines[k].rfind("> ",0)==0) emit(lines[k].substr(2));
   i=j;
   continue;
  }
  std::string kept=line;
  // cf2b1ae3 retitled the challenge heading "[The Perfect Pressure] Batch N
  // of 3 ..."; its control hints are stripped the same way.
  if((kept.rfind("STAGE ",0)==0 || kept.rfind("PRESSURE CHALLENGE",0)==0 || kept.rfind("[The Perfect Pressure]",0)==0)) {
   const auto bar=kept.find(" | ");
   if(bar!=std::string::npos) kept=kept.substr(0,bar);
  }
  emit(kept);
  ++i;
 }
 return out;
}
// The pressure challenge speakable: title, flavor, the cursor
// parameter, and the last-run/hint line. The other parameters stay
// silent until the cursor reaches them (option groups speak the marked
// line only). Adjusting a parameter changes its value line, so the new
// value speaks as feedback.
inline std::string voiceChallengeText(const PressureChallenge& c) {
 if(!c.open) return "";
 return voiceShapeModalText(pressureChallengeText(c),false);
}
// The cooking speakable: header, order hint, entry lines, head-cook and
// handoff lines, the stage heading and instruction, the selected stage
// option, notices, and (at Done) the grade and scores.
// The live Heat meter line is dropped (temperature, doneness, and
// scorch change every tick); the static band for the chosen broth
// speaks instead. Threshold announcements for the Heat stage are future
// work, not part of this derivation.
inline std::string voiceCookingText(const Cooking& c,unsigned presence) {
 if(!c.open) return "";
 std::string out=voiceShapeModalText(cookingText(c,presence),false);
 if(c.stage==CookingStage::Heat) {
  if(!out.empty()) out+="\n";
  out+="Band "+std::to_string(cookingHeatBandMin(c.chosenBroth))+"-"+std::to_string(cookingHeatBandMax(c.chosenBroth));
 }
 return out;
}
// The bowl builder speakable: the heading plus one notice line per
// present player with a live notice. The per-player section, loadout,
// synergy, and stat lines are multi-cursor status and stay silent; the
// notices are the equip/attribute feedback. The notice texts mirror the
// bowlBuilderText suffixes (recorded mirror pair, pinned by tests).
inline std::string voiceBuilderText(const Session& s,unsigned presence) {
 presence&=4095u;
 if(!s.builder.open) return "";
 static constexpr const char* notices[8]={"","Equipped","Cannot equip (not owned or below the level)","Unequipped","No free slot","Would exceed the bowl's capacity","Attribute improved","No attribute points available"};
 std::string out="BOWL BUILDER";
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
  const int n=s.builder.notice[i];
  // Notice 2 speaks the same level line the panel shows for an owned
  // technique the player is still below (builderRefusalText).
  if(n==2) out+="\n"+playerLabel(i)+": "+builderRefusalText(s.builder,i,s.levels[i],s.loadouts[i]).substr(3);
  else if(n>=1 && n<=7) out+="\n"+playerLabel(i)+": "+notices[static_cast<std::size_t>(n)];
 }
 return out;
}
// The soy case speakable: the heading plus one notice line per present
// player with a live notice. The per-player cursor lines are
// multi-cursor status and stay silent. The notice texts mirror the
// progressText shop suffixes (recorded mirror pair, pinned by tests).
inline std::string voiceSoyText(const Session& s,unsigned presence) {
 presence&=4095u;
 if(!s.progress.shopOpen) return "";
 std::string out="SOY SAUCE CASE";
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
  const int n=s.progress.notice[i];
  if(n==1) out+="\n"+playerLabel(i)+": Not enough tickets";
  else if(n==2) out+="\n"+playerLabel(i)+": Equipped";
  else if(n==3) out+="\n"+playerLabel(i)+": Earned by completing a quest, not bought";
 }
 return out;
}
// The market cat speakable. Menu closed: the preview line verbatim.
// Menu open: header, temperament/activity (hunger excluded: a slowly
// changing stat), the adopter line, the feeding rule, and one result
// line per present player with a live result. The repeated safety
// notice, the per-player trust lines, and the multi-cursor actions stay
// silent; the control footer is excluded. The activity and adopter
// wordings mirror catText (pinned by correspondence tests).
inline std::string voiceCatText(const Session& s,unsigned presence) {
 presence&=4095u;
 const MarketCat& cat=s.cat;
 if(!cat.menuOpen) return catText(cat,s.story,presence,s.catWeather());
 const auto state=cat.activity(s.catWeather(),s.story.active);
 const char* activity=state==CatActivity::Shelter?"sheltering at familiar warm tile":state==CatActivity::Company?"beside customer":state==CatActivity::Rest?"resting":"wandering";
 std::string out="MARKET CAT | same stray from THE RIGHT RAMEN";
 out+="\nFamiliar place: Kuru Kuru warm tile. Temperament: ";
 out+=cat.temperament==CatTemperament::Cautious?"cautious":"social";
 out+=" | Activity: "+std::string(activity);
 int presentCount=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++presentCount;
 out+=cat.adopter>=0?(presentCount<=1?"\nAdopted by P"+std::to_string(cat.adopter+1)+"; remains a market companion.":"\nAdopted by P"+std::to_string(cat.adopter+1)+" / local party; remains a market companion."):"\nNot adopted; adoption waits until the customer's six encounters are complete.";
 out+="\nOrdinary human ramen feeding is BLOCKED. A separate cat-safe bowl costs 1 noodle ticket; it never uses your tray.";
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
  const std::string r=catResultText(cat.result[i]);
  if(!r.empty()) out+="\n"+playerLabel(i)+": "+r;
 }
 return out;
}
// The restaurant speakable: counter name, the cook's greeting, the menu
// board, and one result line per present player with a live result
// (ordered/ate feedback). The per-player fullness/tickets/tray lines
// are status and the per-player cursors are multi-cursor; both stay
// silent. The address/phone tail of the display header is display
// flavor and is not spoken.
inline std::string voiceRestaurantText(const Session& s,unsigned presence) {
 presence&=4095u;
 std::string out=std::string(kCounterName)+" - prices in noodle tickets";
 out+="\n"+cookGreeting(s.meal,presence,s.progress.openingVictory,sealCount(s.bossProgress),s.bossProgress.susanoDefeated);
 std::string menu="MENU:";
 for(const auto& f:kMenu) menu+=std::string(" ")+f.name+" "+std::to_string(f.cost)+"t +"+std::to_string(f.fullness)+" |";
 out+="\n"+menu;
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
  const std::string result=resultText(s.meal.diners[i]);
  if(!result.empty()) out+="\n"+playerLabel(i)+": "+result;
 }
 return out;
}
// The counter speakable, mirroring the restaurantText JNI ladder
// exactly: the cat panel alone when the cat menu is open; then the
// story panel alone while the story is active; then the open
// story-quest modal alone; then the customer or festival panel alone;
// else the restaurant plus the story observe prompt plus the cat
// preview plus the hospital line plus the quest text plus the handoff
// and the counter signal line. The hospital line, the quest text, the
// handoff, and the counter signal speak ONLY in the default view, matching
// the display (text-bombardment Batch 2: a panel or modal that owns
// input owns the display alone). The weather line the Java counter
// branch prepends is excluded (its intensity/wetness change over
// time: status, like the clock).
// R1 M5: voice reads the single stage renderer directly. Queue,
// pacing, and interruption rules are untouched by the re-point.
inline std::string voiceCounterText(const Session& s,unsigned presence) {
 presence&=4095u;
 if(s.cat.menuOpen) return voiceCatText(s,presence);
 std::string out;
 auto add=[&](std::string part) {
  while(!part.empty() && part.back()=='\n') part.pop_back();
  if(part.empty()) return;
  if(!out.empty()) out+="\n";
  out+=part;
 };
 const std::string modal=storyModalText(s.quests,s.story.visits,StoryTrigger::Counter,&s.storyQuests.debate,&s.storyQuests.restaurant,&s.storyQuests.competition,&s.storyQuests.lateNight,s.clock.minuteOfDay,s.storyQuests.selection);
 if(s.story.active) add(voiceShapeModalText(narrativeText(s.story),true));
 else if(s.hospital.watching) add(voiceShapeModalText(hospitalSceneText(s.hospital),true));
 else if(!modal.empty()) add(voiceShapeModalText(modal,false));
 else if(s.customer.open) add(voiceShapeModalText(customerText(s.customer),false));
 else if(s.festival.open()) add(voiceShapeModalText(s.festival.text(),false));
 else {
  add(voiceRestaurantText(s,presence));
  add(voiceShapeModalText(narrativeText(s.story),true));
  add(voiceCatText(s,presence));
  add(hospitalText(s.hospital));
  add(voiceShapeModalText(storyTextFromStages(s.quests,s.story.visits,StoryTrigger::Counter,s.weather.raining(),s.storyQuests.selection,&s.storyQuests.debate,&s.storyQuests.restaurant,&s.storyQuests.competition,&s.storyQuests.lateNight,s.clock.minuteOfDay),false));
  // Batch E (R3): the arc-quest next-step lines speak last in the
  // default view, the same derivation the counter JNI appends.
  add(s.counterQuestHandoffText());
  // Batch F (R5) coherence fix F2: the counter signal line speaks in
  // the default view, after the handoff, mirroring the counter JNI
  // (native.cpp: the handoff, then counterSignalLine). Panels and
  // modals above own the display alone and never see it.
  add(s.counterSignalLine());
 }
 return out;
}
// The map speakable: a bounded summary, never the full 10-area list.
// Heading, the current area, and the destination line the map text
// shows, in the same words: route when a visited-street route exists,
// destination-here when it resolves here, and the explained empty
// route (unvisited destination never named, visited destination with
// no visited-street route named) with its first hop. Guidance depth
// 4: the spoken summary used to fall silent in exactly those states,
// so a TTS player heard no destination while the map text stated one.
// The intermediate areas on the route stay silent: they are places
// the party passes, and the TTS limit fix silences pass-bys (travel
// speaks the arrival area name once, in the ambient branch). The
// walk/scooter times stay silent with them. The area list,
// discovered-boss lines, cross-streets, and historical text stay
// silent: reading the whole map aloud would be a monster dump.
// Speaks only while exploring (see speakableText).
inline std::string voiceMapText(const Session& s) {
 std::string out="WORLD MAP";
 const int area=static_cast<int>(s.world.area);
 if(area>=0 && area<static_cast<int>(AreaId::Count)) out+="\nCurrent area: "+std::string(kAreas[static_cast<std::size_t>(area)].name);
 const AreaId dest=s.mapDestinationEffective();
 if(mapAreaValid(dest) && dest==s.world.area) {
  out+="\nDestination: "+areaShortName(dest)+" (you are here).";
 } else if(mapAreaValid(dest) && mapAreaValid(s.world.area)) {
  const auto route=objectiveRoute(s.world.area,dest,s.bossProgress,s.world.visited);
  if(!route.path.empty()) out+="\nRoute to "+areaShortName(dest);
  else {
   std::string hop=firstHopGateText(s.world.area,dest);
   if(hop.empty() && s.world.inTechnocopia()) {
    const auto full=mapRoute(s.world.area,dest);
    if(full.path.size()>=2) {
     if(full.path[1]==AreaId::TechnocopiaLobby) hop="Take the elevator to the lobby";
     else if(full.path[1]==AreaId::TechnocopiaResearch) hop="Take the elevator to floor 6";
     else if(full.path[1]==AreaId::PortlandStreet) hop="Exit to Portland Street";
    }
   }
   if((s.world.visited&(1u<<static_cast<unsigned>(dest)))==0) out+="\nNo route yet: that district is unvisited.";
   else out+="\nNo visited-street route to "+areaShortName(dest)+" yet; the way runs through unvisited districts.";
   if(!hop.empty()) {
    if(hop[0]>='A' && hop[0]<='Z') hop[0]=static_cast<char>(hop[0]-'A'+'a');
    out+=" From here, "+hop+".";
   }
  }
 }
 return out;
}
// The ambient speakable: transient banner text, verbatim, EXCEPT the
// arrival banner, which speaks its area-name line only. The arrival
// banner (Session::showArrivalBanner) is the one ambient text whose
// first line is exactly the current area's name: every other writer
// leads with a speaker ("NAME: ..."), a title ("THE FIFTH BOWL"), or a
// sentence ("The party returns..."), so the first-line match
// identifies the banner with no new state. The objective/arrival line
// under the name stays silent: travel speaks the arrival name once and
// nothing more. A banner whose first line names a DIFFERENT area is not
// an arrival banner for this area and speaks whole.
inline std::string voiceAmbientText(const Session& s) {
 const int area=static_cast<int>(s.world.area);
 if(area>=0 && area<static_cast<int>(AreaId::Count)) {
  const std::string entering=std::string("Now entering ")+areaShortName(s.world.area)+".";
  if(s.ambientText==entering || s.ambientText.rfind(entering+"\n",0)==0) return entering;
  const std::string name=kAreas[static_cast<std::size_t>(area)].name;
  if(s.ambientText==name || s.ambientText.rfind(name+"\n",0)==0) return name;
 }
 return s.ambientText;
}
// What the player is reading right now, or "" when nothing speakable is
// shown. Priority mirrors the display branches (GameActivity.onDrawFrame
// else-if chain, then the in-world chain): challenge, cooking, builder,
// soy, fortune, QTE overlay, tutorial, map summary (exploring only),
// the in-world chain (Geno, chat, winter, ambient, guide prompts),
// counter, opening, fight result. Batch 2 voices the modal and counter
// surfaces; Batch 1's blanket modal guard is replaced by the per-modal
// branches above. The map summary replaces the guide only while
// exploring: elsewhere the branch content wins (a map opened over
// dialogue does not silence the story).
// DIALOGUE ONLY (Boss play-test 2026-11-16: "the speech is driving me
// crazy, make sure it is just for dialog"). This supersedes the
// "dialogue and prompts are spoken" principle above: only characters
// talking speak. Menus, shops, the builder, cooking, the challenge, QTE
// commands, the tutorial, the map, guide and mission prompts, arrival
// banners, opening narration and walking prompts, and fight results are
// all silent. The per-surface helpers above are kept (and still tested)
// as the source of the dialogue pieces.
// A speaker line: "NAME: text", where NAME is capitals, spaces, and
// name punctuation (the ambient-banner convention, see voiceAmbientText).
inline std::string voiceOpeningDialogue(const MarketOpening& o,unsigned presence=1u,unsigned companions=0u) {
 if(o.arrivalActive() || o.walking() || o.stage==OpeningStage::Entrance || o.stage==OpeningStage::Fight) return "";
 if(!o.dialogueInteracted || o.line<0 || o.line>=kOpeningLineCount) return "";
 const auto& l=kOpeningScript[static_cast<std::size_t>(o.line)];
 const PartyView view=makePartyView(presence,companions);
 std::string out=std::string(l.speaker)+": "+openingLineBody(o.line,o.firstChoice,o.secondChoice,view);
 return out; // choice options are menu items: silent
}
inline std::string voiceWinterDialogue(const WinterRomance& w,const DistrictWorld& world) {
 if(!world.exploring || world.area!=AreaId::Canal) return "";
 const bool yearTwo=w.progress.complete() && !w.progress.active;
 const Narrative& arc=yearTwo?w.continuation:w.progress;
 if(!arc.active) return ""; // availability and directions are prompts: silent
 const auto& story=yearTwo?kWinterYearTwo:kWinterStory;
 const int page=arc.ready?arc.stage:std::max(0,arc.stage-1);
 if(page<0 || page>=6) return "";
 return story[static_cast<std::size_t>(page)].text;
}
inline std::string voiceCounterDialogue(const Session& s,unsigned presence) {
 presence&=4095u;
 if(s.cat.menuOpen) return "";
 if(s.story.active) return voiceShapeModalText(narrativeText(s.story),true);
 if(s.customer.open) return voiceShapeModalText(customerText(s.customer),false);
 if(s.festival.open()) return "";
 const std::string modal=storyModalText(s.quests,s.story.visits,StoryTrigger::Counter,&s.storyQuests.debate,&s.storyQuests.restaurant,&s.storyQuests.competition,&s.storyQuests.lateNight,s.clock.minuteOfDay,s.storyQuests.selection);
 if(!modal.empty()) return ""; // story modal is not dialogue: live counter speech silences (r1_m5 pin)
 return cookGreeting(s.meal,presence,s.progress.openingVictory,sealCount(s.bossProgress),s.bossProgress.susanoDefeated); // the cook talking; the menu board stays silent
}
inline std::string voicePracticeRoosterText(const Session& s,unsigned presence) {
 const auto& tb=s.tutorialBoss;
 if(!tb.active) return "";
 if(tb.quickSparring) return tb.awaitingConfirm?"Practice Rooster: Spar complete. Press {Confirm} to continue.":"Practice Rooster: Final spar! Dodge the rattle and land your throws. Hold {Charge}, then release for a harder shot.";
 const unsigned humanMask=((presence&~s.companions.mask)&4095u)!=0u?((presence&~s.companions.mask)&4095u):(presence&4095u);
 unsigned pCount=0;
 for(unsigned i=0;i<12;++i) if((humanMask&(1u<<i))!=0) ++pCount;
 pCount=std::max(1u,pCount);
 std::string out="Practice Rooster: ";
 const std::string credit=tb.stepAttributionLine();
 if(!credit.empty()) out+=credit+" ";
 else if(tb.step==TutorialStep::MoveAndFace) out+="Cock-a-doodle-warm-up! ";
 switch(tb.step) {
  case TutorialStep::MoveAndFace:
   out+="Step 1 of 5. Move with the left stick and face the Practice Rooster. Hold {Guard} and {Explore} anytime to skip.";
   break;
  case TutorialStep::CollectAndThrow:
   out+="Step 2 of 5. Grab a glowing egg with {Collect}, aim with the right stick, and hit the Practice Rooster with {Throw}!";
   break;
  case TutorialStep::ReadTelegraph:
   out+="Step 3 of 5. Watch the broad wind-up, and press {Dodge} while the Practice Rooster rattles!";
   break;
  case TutorialStep::HelpOrRecover:
   out+=pCount>1
    ?"Step 4 of 5. Hold {Confirm} beside a downed partner to revive them, or hold {Guard} to brace together!"
    :"Step 4 of 5. Hold {Guard} to brace and practice recovery!";
   break;
  case TutorialStep::WinAndContinue:
   out+="Step 5 of 5. Land your throws on the Practice Rooster to finish the warm-up! Hold {Charge} to charge an egg, release to throw it harder!";
   break;
  default:
   return "";
 }
 return out;
}
inline std::string voiceStripTouchAndSkipChrome(const std::string& raw) {
 std::string cleaned;
 std::size_t at=0;
 while(at<raw.size()) {
  const auto nl=raw.find('\n',at);
  std::string line=(nl==std::string::npos)?raw.substr(at):raw.substr(at,nl-at);
  at=(nl==std::string::npos)?raw.size():nl+1;
  if(line=="MOVES PRACTICE") continue;
  if(line.rfind("Hold {Guard} + {Explore}",0)==0 || line.rfind("Skipping lesson...",0)==0) continue;
  // Strip "(touch: ...)" parentheticals so controller voice coaching stays crisp and natural.
  while(true) {
   const auto tp=line.find("(touch:");
   if(tp==std::string::npos) break;
   const auto close=line.find(')',tp);
   if(close==std::string::npos) break;
   std::size_t start=(tp>0 && line[tp-1]==' ')?tp-1:tp;
   line.erase(start,close-start+1);
  }
  if(line.empty()) continue;
  if(!cleaned.empty()) cleaned+=" ";
  cleaned+=line;
 }
 return cleaned;
}
inline std::string voiceMovesTutorialText(const Session& s,unsigned presence) {
 const auto& t=s.tutorial;
 if(!t.active) return "";
 const unsigned humanMask=((presence&~s.companions.mask)&4095u)!=0u?((presence&~s.companions.mask)&4095u):(presence&4095u);
 if(t.qteVisible()) {
  const std::string qte=voiceQteText(s);
  if(!qte.empty()) {
   const auto nl=qte.find('\n');
   const std::string cmd=(nl==std::string::npos)?qte:qte.substr(nl+1);
   return "Coach: Quick prompt! "+cmd;
  }
 }
 if(t.lesson==TutorialLesson::Charge && t.chargeReadySeen) {
  return "Coach: Charged! Release {Charge} now to throw a charged egg toward the practice target!";
 }
 MovesTutorial cleanView=t;
 cleanView.lastStepCreditTicks=0; // attribution is prepended explicitly below so credit timer expiry never re-triggers TTS
 cleanView.skipHoldTicks=0;
 const std::string body=voiceStripTouchAndSkipChrome(tutorialText(cleanView,humanMask,s.companions.crewEnabled));
 std::string out="Coach: ";
 const std::string credit=t.stepAttributionLine();
 if(!credit.empty()) out+=credit+" ";
 out+=body;
 if(t.lesson==TutorialLesson::Move) {
  if(!t.roosterAfterPractice) out+=" Hold {Guard} and {Explore} anytime to skip a lesson.";
 }
 return out;
}
inline std::string speakableText(const Session& s,unsigned presence) {
 presence&=4095u;
 if(s.suite.active) return ""; // Boss Suite (S1): suite TTS is silent everywhere (fork default F3); without this the fresh session's opening dialogue would speak over the select screen.
 if(s.challenge.open || s.cooking.open || s.builder.open || s.progress.shopOpen) return "";
 if(s.fortuneBlocking()) {
  const int page=std::clamp(s.fortune.page,0,2);
  if(page!=1) return "";
  return kFortuneScene[static_cast<std::size_t>(page)].text;
 }
 if(s.tutorialBoss.active) return voicePracticeRoosterText(s,presence);
 if(s.tutorial.active) return voiceMovesTutorialText(s,presence);
 if(!s.ambientText.empty() && s.ambientTextTicks>0 && s.ambientText.rfind("Practice Rooster:",0)==0) return s.ambientText;
 if(s.world.exploring && s.map.open) return "";
 if(s.ambientTextTicks>0 && s.ambientText==s.npcDialogueBanner && !s.npcDialogueSpeech.empty()) return s.npcDialogueSpeech;
 if(s.domainShowScene.active) return s.ambientText; // scene line is authored dialogue (DECISIONS: ambient + TTS)
 if(s.world.exploring) {
  if(s.genoScene.active) return s.genoScene.dialogue.empty()?std::string{}:"GENO: "+s.genoScene.dialogue;
  if(s.chats.active()) return voiceChatLine(s.chats);
  if(s.winter.modalActive()) return voiceWinterDialogue(s.winter,s.world);
  if(s.ambientTextTicks>0 && (s.ambientText.starts_with("STUGGLE BROTHER:") ||
      (s.ambientText.starts_with("PEDESTRIAN:") && s.ambientText==s.stuggle.currentText()))) return s.ambientText;
  if(s.shopVisit.isMiss() && s.shopVisit.note.starts_with("JUNE (the cook):"))
   return s.shopVisit.note.substr(0,s.shopVisit.note.find('\n'));
  if(s.shopVisit.menuOpen) return s.shopVisitGreeting(presence);
  return "";
 }
 if(s.meal.counterOpen) return voiceCounterDialogue(s,presence);
 if(!s.opening.fightReady()) return voiceOpeningDialogue(s.opening,presence,s.companions.mask);
 return "";
}
inline void announceVoiceFrame(Session& s,unsigned presence) {
 auto dialogue=speakableText(s,presence);
 // Phase E2 TTS decoupling: speech completion no longer rides the
 // banner timer. A fresh dialogue line arms a hold for its estimated
 // speech length; if the banner expires or pages first, the hold
 // keeps the speakable alive until the estimate ends, so the queue
 // never stops mid-sentence. A new line replaces the hold at once
 // (advance-interrupts), and modal/map silence still wins below.
 if(!dialogue.empty() && dialogue!=s.voiceHoldText) {
  s.voiceHoldText=dialogue;
  s.voiceHoldUntilTick=s.sessionTick+bannerSpeechTicks(dialogue);
 } else if(dialogue.empty() && !s.voiceHoldText.empty()
     && s.sessionTick<s.voiceHoldUntilTick && !s.map.open
     && !s.genoScene.active && !s.domainShowScene.active
     && !s.chats.active() && !s.winter.modalActive() && !s.fortuneBlocking()
     && !s.challenge.open && !s.cooking.open && !s.builder.open
     && !s.progress.shopOpen && !s.tutorial.active && !s.tutorialBoss.active) {
  dialogue=s.voiceHoldText;
 }
 if(s.sessionTick>=s.voiceHoldUntilTick && dialogue!=s.voiceHoldText) s.voiceHoldText.clear();
 const bool showQuest=dialogue.empty() && s.world.exploring && !s.map.open && !s.genoScene.active && !s.domainShowScene.active
   && !s.chats.active() && !s.winter.modalActive() && !s.fortuneBlocking()
   && !s.challenge.open && !s.cooking.open && !s.builder.open
   && !s.progress.shopOpen && !s.tutorial.active && !s.tutorialBoss.active
   && s.marketStoryModalText().empty();
 const bool freshInteraction=s.npcDialoguePending && !dialogue.empty() && dialogue==s.npcDialogueSpeech;
 // Standing next to someone, the voice invites the talk and adds
 // one sentence of the quest. The full objective stays on screen
 // under that invitation; it is not read as a lecture over them.
 std::string questSpoken;
 if(showQuest) {
  const auto people=s.nearbyTalkPrompt(presence);
  if(people.empty()) questSpoken=s.questGuidance();
  else {
   questSpoken=guidanceFirstPromptLine(people);
   const auto quest=s.questGuidance();
   if(!quest.empty()) {
    const auto cut=quest.find(". ");
    std::string brief=cut==std::string::npos?quest:quest.substr(0,cut+1);
    if(brief.size()>140) brief=guidanceBudgetTrim(brief,140);
    if(!questSpoken.empty()) questSpoken.push_back('\n');
    questSpoken+=brief;
   }
  }
 }
 if(freshInteraction) s.voice.announce(dialogue,true);
 else s.voice.announceFrame(dialogue,questSpoken);
 s.npcDialoguePending=false;
}
inline std::string speakableTextAllSurfaces(const Session& s,unsigned presence) { // pre-2026-11-16 behaviour, kept for the correspondence tests
 presence&=4095u;
 if(s.suite.active) return ""; // S1: gated on the suite flag like speakableText (the S0 owed item); correspondence tests use non-suite sessions, so they are unaffected.
 if(s.challenge.open) return voiceChallengeText(s.challenge);
 if(s.cooking.open) return voiceCookingText(s.cooking,presence);
 if(s.builder.open) return voiceBuilderText(s,presence);
 if(s.progress.shopOpen) return voiceSoyText(s,presence);
 if(s.fortuneBlocking()) {
  const int page=std::clamp(s.fortune.page,0,2);
  const auto& node=kFortuneScene[static_cast<std::size_t>(page)];
  return std::string("A RAMEN READING | ")+node.title+"\n"+node.text;
 }
 if(!s.genoScene.active && !s.domainShowScene.active) {
  const std::string qte=voiceQteText(s);
  if(!qte.empty()) return qte;
 }
 if(s.tutorial.active) return tutorialText(s.tutorial);
 if(s.map.open && s.world.exploring) return voiceMapText(s);
 if(s.domainShowScene.active) {
  std::string out=genoSceneHeader(true)+"\n"+s.ambientText;
  out+=s.domainShowScene.ticks<kDomainShowWatchEnd?"\nWatch the vision. Controls are paused.":s.domainShowScene.armed?"\nPress Confirm to see the results.":"\nRelease all controls, then press Confirm to see the results.";
  return out;
 }
 if(s.world.exploring) {
  if(s.genoScene.active) {
   std::string out=genoSceneHeader(false)+"\n"+s.ambientText;
   out+=s.genoScene.ticks<360?"\n"+genoPausedLine():s.genoScene.armed?"\nPress Confirm to explore Worcester.":"\nRelease all controls, then press Confirm to explore Worcester.";
   return out;
  }
  if(s.chats.active()) return voiceChatLine(s.chats);
  if(s.winter.modalActive()) return voiceWinterText(s.winter,s.world,presence);
  if(!s.ambientText.empty() && s.ambientTextTicks>0) return voiceAmbientText(s);
  return voiceGuideText(s,presence);
 }
 if(s.meal.counterOpen) return voiceCounterText(s,presence);
 if(!s.opening.fightReady()) return voiceOpeningText(s.opening,s.tutorialOfferDue(),presence,s.companions.mask);
 return voiceFightText(s,presence);
}
} // namespace ramen

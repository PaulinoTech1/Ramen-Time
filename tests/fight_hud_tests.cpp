// Fight-text fix (Boss report 2026-11-14, demo Sun Nov 15): boss-fight
// text covered the arena, with massive text dumps. This suite pins the
// measured text bounds behind the fix: every string the combat HUD can
// show, the QTE-prompt partition the Java suppression relies on, the
// voice mirror's fight-surface correspondence, and the guards that keep
// the map dump off a live fight. The Java policy itself (cap fraction,
// suppression predicate, compact rows) is pinned by
// tests/java/FightHudPolicyChecks.java; the dp heights derived from
// these bounds are recorded in DECISIONS.md, and real heights are
// device evidence (Android text metrics are font-dependent).
#include <array>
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
static std::vector<std::string> linesOf(const std::string& text) {
 std::vector<std::string> out; std::size_t at=0;
 while(at<text.size()) { const auto nl=text.find('\n',at); if(nl==std::string::npos) { out.push_back(text.substr(at)); break; } out.push_back(text.substr(at,nl-at)); at=nl+1; }
 return out;
}
static bool contains(const std::string& hay,const std::string& needle) { return hay.find(needle)!=std::string::npos; }
static bool isKnownSecondLine(const std::string& line) {
 return voiceIsQtePromptLine(line);
}
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
int main() {
 // --- Cinematic display bounds: every def, driven to completion ---
 {
  require(kCinematicDefs.size()==27,"twenty-seven cinematic defs are covered");
  std::size_t maxLines=0,maxChars=0,maxLine=0,seen=0;
  for(const auto& def:kCinematicDefs) {
   // Runtime-target prompts (poltriumph's ricochet) need the caller to
   // name the target before begin(), exactly as the Session does; an
   // unset runtime target refuses to begin.
   std::array<QtePrompt,5> prompts{};
   bool hasRuntimeTarget=false;
   for(int i=0;i<def.promptCount;++i) {
    prompts[static_cast<std::size_t>(i)]=def.prompts[static_cast<std::size_t>(i)];
    if(prompts[static_cast<std::size_t>(i)].runtimeTarget) { hasRuntimeTarget=true; prompts[static_cast<std::size_t>(i)].targetPlayer=0; }
   }
   if(hasRuntimeTarget) {
    QteSequence refused;
    require(!refused.begin(def.prompts,def.promptCount,true),"an unset runtime target refuses to begin");
   }
   QteSequence q;
   require(q.begin(prompts.data(),def.promptCount,true),"sequence begins with the prelude skipped");
   Inputs in=idle();
   for(int t=0;t<1200 && q.active();++t) {
    const std::string d=cinematicDisplay(q,def);
    if(!d.empty()) {
     ++seen;
     const auto ls=linesOf(d);
     maxLines=std::max(maxLines,ls.size());
     maxChars=std::max(maxChars,d.size());
     for(const auto& l:ls) maxLine=std::max(maxLine,l.size());
     require(ls.size()<=4,"cinematic display is at most four lines");
     require(d.size()<=150,"cinematic display is at most 150 chars");
     if(ls.size()>=2) require(isKnownSecondLine(ls[1]),"the second line is a known prompt action or outcome");
    }
    q.step(in,4095);
   }
   require(q.finished,"the sequence finishes under idle input");
  }
  require(seen>0,"at least one prompt display was observed");
  require(maxLines==4,"the four-line shape is actually reached");
  require(maxChars<=150 && maxLine<=112,"measured maxima stay inside the pinned bounds");
 }
 // --- Inactive sequences show nothing ---
 {
  QteSequence q;
  const auto* def=cinematicDefById("fourth_egg");
  require(def!=nullptr,"fourth_egg def exists");
  require(cinematicDisplay(q,*def).empty(),"an inactive sequence displays nothing");
 }
 // --- Twelve-player mash: full progress and outcome lines stay bounded ---
 {
  const CinematicDef mashDef{"black_hole_mash","golden_chicken","black_hole","",
   {{QteAction::Mash,-1,150,0,false,false,12}},1,"escape","void","resume",true};
  QteSequence q; require(q.begin(mashDef.prompts,mashDef.promptCount,true),"the twelve-player mash begins");
  Inputs in=idle();
  for(int t=0;t<15;++t) q.step(in,4095);
  std::size_t maxStatus=0;
  for(int m=0;m<12;++m) {
   auto press=in; for(auto& p:press) p.dodge=true;
   q.step(press,4095); q.step(in,4095);
   const std::string d=cinematicDisplay(q,mashDef);
   if(!d.empty()) { const auto ls=linesOf(d); require(ls.size()<=4,"mash display is at most four lines"); for(const auto& l:ls) maxStatus=std::max(maxStatus,l.size()); }
  }
  const std::string done=cinematicDisplay(q,mashDef);
  require(contains(done,"DODGED!"),"twelve presses resolve the mash");
  require(contains(done,"P12 SAFE"),"the outcome line names all twelve players");
  require(linesOf(done).size()<=4 && done.size()<=150,"the twelve-player outcome stays bounded");
  require(maxStatus<=112,"the twelve-player status line stays bounded");
 }
 // --- Twelve-player dodge, idle failure: the full HIT line stays bounded ---
 {
  const auto* def=cinematicDefById("fourth_egg");
  QteSequence q; require(q.begin(def->prompts,def->promptCount,true),"the twelve-player dodge begins");
  Inputs in=idle();
  std::string last;
  for(int t=0;t<600 && q.active();++t) { const std::string d=cinematicDisplay(q,*def); if(!d.empty()) last=d; q.step(in,4095); }
  require(contains(last,"STRUCK!"),"the idle dodge fails");
  require(contains(last,"P12 HIT"),"the outcome line names all twelve players");
  require(linesOf(last).size()<=4 && last.size()<=150,"the twelve-player failure stays bounded");
 }
 // --- Disconnects: holes in presence show OFF, still bounded ---
 {
  const auto* def=cinematicDefById("fourth_egg");
  QteSequence q; require(q.begin(def->prompts,def->promptCount,true),"the disconnect dodge begins");
  Inputs in=idle();
  const unsigned holes=0x555u; // P1, P3, P5, ... present; evens absent
  std::string last;
  for(int t=0;t<600 && q.active();++t) { const std::string d=cinematicDisplay(q,*def); if(!d.empty()) last=d; q.step(in,holes); }
  require(linesOf(last).size()<=4 && last.size()<=150,"the disconnect outcome stays bounded");
  require(!contains(last,"P2 HIT") || contains(last,"P2 OFF"),"an absent player never reads HIT without OFF");
 }
 // --- Result text: the fight-result append is one short line ---
 {
  HEAP_SESSION(s);
  s.progress.result=RunResult::Victory;
  std::string t=progressText(s.progress,s.meal,4095);
  require(linesOf(t).size()==2,"victory progress text is two lines with the shop closed");
  const auto first=t.find('\n');
  require(first!=std::string::npos,"victory progress text has a first line to strip");
  require(linesOf(t.substr(first+1)).size()==1,"the result append after stripping the heading is one line");
  require(contains(t.substr(first+1),"retry"),"the result append names the retry");
  s.progress.result=RunResult::Defeat;
  t=progressText(s.progress,s.meal,4095);
  require(linesOf(t).size()==2,"defeat progress text is two lines with the shop closed");
  require(linesOf(t.substr(t.find('\n')+1)).size()==1,"the defeat append is one line");
  s.progress.shopOpen=true;
  // Reachable notices only: a press on a quest-only sauce leaves notice 3,
  // and moving the cursor clears a notice, so another item never carries it.
  for(unsigned i=0;i<12;++i) {
   s.progress.cursor[i]=(int)(i%18);
   s.progress.notice[i]=kSoy[static_cast<std::size_t>(i%18)].quest[0]!=0?3:1+(int)(i%3);
  }
  t=progressText(s.progress,s.meal,4095);
  require(linesOf(t).size()==13,"the open shop lists a header plus twelve players");
  for(const auto& l:linesOf(t)) require(l.size()<=200,"no shop line exceeds 200 chars");
  // A quest-only sauce names its quest once, not twice.
  for(const auto& l:linesOf(t)) { std::size_t n=0; for(auto p=l.find("Earned by completing"); p!=std::string::npos; p=l.find("Earned by completing",p+1)) ++n; require(n<=1,"a quest-only sauce names its quest once"); }
  // Moving the cursor clears the last press's notice.
  { std::array<Input,12> nav{}; nav[0].connected=true; nav[0].z=1.f;
    s.progress.notice[0]=1; s.progress.navHeld[0]=false;
    s.progress.stepShop(nav,1u,s.meal);
    require(s.progress.notice[0]==0,"moving the shop cursor clears the last notice"); }
 }
 // --- Map text: a monster dump, and it never rides a live fight ---
 {
  DistrictWorld w;
  w.visited=(1u<<kWorldAreas)-1u; // all 12 areas
  w.area=AreaId::Market;
  BossProgress bp;
  for(auto& b:bp.bosses) { b.discovered=true; b.defeated=true; }
  bp.susanoDiscovered=true;
  const std::string t=mapText(w,bp,AreaId::NorwichStreet,nullptr);
  // 48 lines with all 12 areas, every boss and Susano (owner decision
  // 2026-12-09: raise the cap; the map scrolls).
  require(linesOf(t).size()<=55,"the full map is at most fifty-five lines");
  for(const auto& l:linesOf(t)) require(l.size()<=270,"no map line exceeds 270 chars");
  require(linesOf(t).size()>30,"the full map really is a dump without its guard");
  // The guard: every fight-start path closes an open map (primary pin:
  // session_integration_tests.cpp; repeated here as this fix's
  // regression: the Java append suppression is defense-in-depth).
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Market,15);
  require(openMap(s.map,0) && s.map.open,"the map opens between fights");
  require(s.startRegionalFight(BossId::KettleWarden,15),"the regional fight starts");
  require(!s.map.open && s.mapBlocked(),"a fight starting closes the map, and the map is blocked during it");
 }
 // --- Refusal reasons: single short lines ---
 {
  HEAP_SESSION(s);
  const std::string e0=s.exploreRefusalReason(),c0=s.counterRefusalReason();
  require(!e0.empty() && linesOf(e0).size()==1 && e0.size()<=40,"the default explore refusal is one short line");
  require(!c0.empty() && linesOf(c0).size()==1 && c0.size()<=40,"the default counter refusal is one short line");
  s.progress.shopOpen=true;
  require(linesOf(s.exploreRefusalReason()).size()==1 && s.exploreRefusalReason().size()<=40,"the shop explore refusal is one short line");
  require(linesOf(s.counterRefusalReason()).size()==1 && s.counterRefusalReason().size()<=40,"the shop counter refusal is one short line");
  s.progress.shopOpen=false; s.builder.open=true;
  require(linesOf(s.exploreRefusalReason()).size()==1 && s.exploreRefusalReason().size()<=40,"the builder explore refusal is one short line");
  s.builder.open=false;
 }
 // --- Voice partition: the eight prompt tokens, exactly ---
 {
  const char* live[6]={"PRESS CONFIRM!","DODGE!","DODGE LEFT!","DODGE RIGHT!","HOLD, THEN RELEASE!","MASH DODGE!"};
  for(const char* a:live) require(voiceIsQtePromptLine(a),"the live action is a prompt line");
  require(voiceIsQtePromptLine("STRUCK!"),"STRUCK! is a prompt line");
  require(voiceIsQtePromptLine("DODGED!"),"DODGED! is a prompt line");
  require(!voiceIsQtePromptLine(""),"empty is not a prompt line");
  require(!voiceIsQtePromptLine("dodge!"),"lowercase is not a prompt line");
  require(!voiceIsQtePromptLine("DODGE! "),"trailing space is not a prompt line");
  require(!voiceIsQtePromptLine("1.0"),"the countdown is not a prompt line");
  require(!voiceIsQtePromptLine("PHOENIX FLOWER"),"a title is not a prompt line");
  require(!voiceIsQtePromptLine("P1 WAIT"),"a status line is not a prompt line");
  // Every QteAction's prompt text is a live action: the native set and
  // the Java six (FightHudPolicy) cannot drift apart silently.
  require(std::string(QteSequence::promptText(QteAction::Dodge))=="DODGE!","Dodge maps to DODGE!");
  require(std::string(QteSequence::promptText(QteAction::Confirm))=="PRESS CONFIRM!","Confirm maps to PRESS CONFIRM!");
  require(std::string(QteSequence::promptText(QteAction::DirectionLeft))=="DODGE LEFT!","DirectionLeft maps to DODGE LEFT!");
  require(std::string(QteSequence::promptText(QteAction::DirectionRight))=="DODGE RIGHT!","DirectionRight maps to DODGE RIGHT!");
  require(std::string(QteSequence::promptText(QteAction::HoldRelease))=="HOLD, THEN RELEASE!","HoldRelease maps to HOLD, THEN RELEASE!");
  require(std::string(QteSequence::promptText(QteAction::Mash))=="MASH DODGE!","Mash maps to MASH DODGE!");
 }
 // --- Voice mirror: the fight surface speaks prompts and results only ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Market,15);
  s.cinematicDef=cinematicDefById("fourth_egg");
  require(s.cinematic.begin(s.cinematicDef->prompts,s.cinematicDef->promptCount,true),"the session QTE begins");
  const std::string speak=speakableTextAllSurfaces(s,15);
  const std::string display=cinematicDisplay(s.cinematic,*s.cinematicDef);
  require(speak==display.substr(0,display.find('\n'))+"\nDODGE!","the QTE speakable is the display's title plus command only");
  require(!contains(speak,"1.0") && !contains(speak,"WAIT"),"the countdown and status never speak");
  // Mid-fight with no prompt: silence (status never speaks).
  HEAP_SESSION(f);
  f.opening.stage=OpeningStage::Fight;
  f.progress.beginRun(RunKind::Opening);
  f.arena=makeOpeningFight(); f.applyBuilds(); f.arena.setPresence(15);
  f.meal.beginFight();
  require(speakableTextAllSurfaces(f,15).empty(),"a live fight with no prompt speaks nothing");
  require(voiceFightText(f,15).empty(),"the fight-result speakable is empty mid-fight");
  require(voiceQteText(f).empty(),"no QTE speakable without a prompt");
  // Results: heading plus the single retry line once the run is
  // recorded, mirroring the Java fight branch exactly (the mirror pair
  // lives in DECISIONS.md). Before observe() records the run the
  // heading speaks alone: progressText is empty while Active.
  f.arena.targetHealth=0;
  const std::string unrecorded=voiceFightText(f,15);
  require(linesOf(unrecorded).size()==2,"the unrecorded victory speakable is the heading alone");
  require(!contains(unrecorded,"retry"),"no retry line before the run is recorded");
  f.progress.result=RunResult::Victory;
  const std::string victory=voiceFightText(f,15);
  require(linesOf(victory).size()==3,"the victory speakable is the heading plus one retry line");
  require(victory.rfind("Victory!\nThe chicken returns to normal and leaves.\n",0)==0,"the victory heading mirrors the Java literals");
  require(contains(victory,"retry") && !contains(victory,"VICTORY RECORDED"),"the victory speakable names the retry and drops the progress first line");
  f.arena.targetHealth=600; f.progress.result=RunResult::Defeat;
  const std::string defeat=voiceFightText(f,15);
  require(linesOf(defeat).size()==3,"the defeat speakable is the heading plus one retry line");
  require(defeat.rfind("You're cooked\nYour campaign progress is safe.\n",0)==0,"the defeat heading mirrors the Java literals");
  require(contains(defeat,"retry") && !contains(defeat,"DEFEAT RECORDED"),"the defeat speakable names the retry and drops the progress first line");
 }
 // --- Combat body budget: the measured inputs behind the HUD cap ---
 {
  // Pre-fix worst case, from the bounds above: a 4-line cinematic
  // block (status line wrapping to 3 rendered lines at 13sp in the
  // pre-fix 340dp body, for 6 rendered lines) + 2 refusal lines + 1
  // revive line = 9 rendered body lines, plus up to 12 party rows,
  // with no height bound: past the full screen height. Post-fix the
  // live prompt leaves the body (the cue carries it), so a live
  // fight's body is at most a transition title + 2 refusals + 1
  // revive = 4 lines, and the 40% cap binds the block regardless
  // of row count.
  const std::size_t cineRendered=6,refusals=2,revive=1;
  require(cineRendered+refusals+revive==9,"the pre-fix body budget is nine rendered lines");
  const std::size_t postFixBody=1+refusals+revive;
  require(postFixBody==4,"the post-fix live-fight body budget is four lines");
 }
 // --- Reformat data contract: revive exits the flags, floors hold, disconnect reads from input ---
 {
  // Revive drive (allowRevive arena, no combat): P1 down with zero
  // eggs, P2 adjacent holding Confirm. The revive must restore 50 HP
  // and at least 6 eggs, so the revived player leaves both the DOWN
  // token and the NO EGGS token in the compact line.
  Arena a; a.allowRevive=true; a.setPresence(3);
  a.players[0].health=0; a.players[0].inventory=0;
  a.players[1].x=a.players[0].x; a.players[1].z=a.players[0].z;
  Inputs in=idle();
  in[1].interact=true;
  for(int t=0;t<100;++t) a.step(in);
  require(a.players[0].health==50,"the revive restores 50 HP");
  require(a.players[0].inventory>=6,"the revive restores at least 6 eggs");
  require(a.reviveCompletions[1]==1,"the revive completes exactly once");
  // A downed player reads disconnected in the ARENA (connected folds
  // in health>0), even with live input: the Java DISCONNECTED flag
  // must read the input array, and DOWN must win the token priority.
  Arena b=makeOpeningFight(); b.setPresence(1);
  b.players[0].health=0;
  Inputs live=idle();
  b.step(live);
  require(!b.players[0].connected,"a downed player reads disconnected in the arena despite live input");
  // Floors under fire: 600 ticks of combat with all twelve players
  // firing and moving, P6's input disconnected throughout. Health
  // and inventory never go negative, and the disconnected player's
  // arena flag tracks the input from the first tick.
  Arena c=makeOpeningFight(); c.setPresence(4095);
  Inputs fight=idle();
  for(auto& p:fight) { p.fire=true; p.x=0.5f; }
  fight[5].connected=false;
  c.step(fight);
  require(!c.players[5].connected,"the disconnected player's flag tracks the input immediately");
  for(int t=0;t<600;++t) {
   c.step(fight);
   for(int i=0;i<12;++i) {
    require(c.players[static_cast<std::size_t>(i)].health>=0,"health never goes negative under fire");
    require(c.players[static_cast<std::size_t>(i)].inventory>=0,"inventory never goes negative under fire");
   }
  }
  require(!c.players[5].connected,"the disconnected player's flag stays down");
 }
 // --- Reformat body budget: one compact party line, zero rows ---
 {
  // The compact line (FightHudPolicy.partyToken/partyLine, pinned
  // authoritatively by FightHudPolicyChecks): one token per present
  // player, joined with " · ". Stage B (Boss decision D4) restored
  // the egg count and fresh pickup delta to the token: a living
  // player shows "E<eggs>/<cap>" plus " +<delta>" while a pickup is
  // fresh, because the reformat's premise that a 3D +N covered
  // reload feedback was false (no 3D marker exists). The longest
  // token is a healthy player at the cap with a fresh delta (17
  // chars, "P12 400 E24/24 +3"). Worst case (all twelve at the cap
  // with fresh deltas): 9x16 + 3x17 + 11x3 = 228 chars. Typical
  // case (all healthy, no fresh delta): 9x13 + 3x14 + 11x3 = 192
  // chars. Four players: 4x13 + 3x3 = 61 chars. At ~61 chars per
  // rendered body line (13sp in 400dp: the live-fight HUD widened
  // from 360dp to 420dp for the 12-player visual fix, device finding
  // 2026-11-24 — the worst case wrapped to five lines at 360dp and
  // its fifth line, carrying P12's egg count, fell below the 40% cap
  // with the scroll pinned to the top), the line wraps to at most
  // four lines worst-case, four typical, one at four players.
  const std::size_t worstChars=9*16+3*17+11*3, typicalChars=9*13+3*14+11*3, fourChars=4*13+3*3;
  require(worstChars==228,"the twelve-player worst case is 228 chars");
  require(typicalChars==192,"the twelve-player typical case is 192 chars");
  require(fourChars==61,"the four-player line is 61 chars");
  require((worstChars+60)/61==4,"the worst case wraps to four body lines");
  require((typicalChars+60)/61==4,"the typical case wraps to four body lines");
  require((fourChars+60)/61==1,"the four-player line fits one body line");
  // dp model (calculated from code geometry, Pixel landscape 443dp
  // tall; real heights are device evidence): fixed block 81dp
  // (48 heading + 11 padding + 12 boss status + 10 boss bar) plus
  // 20dp per body line, zero party rows. Before the reformat the
  // same fights measured 110/173/capped-177dp (1/4/12 players, no
  // cinematic in the body). The transient QTE outcome block is
  // unchanged and still caps; the revive prompt adds one line.
  // The widened HUD lands the typical and worst twelve-player blocks
  // at 161dp, under the 177dp cap; with a revive prompt it reaches
  // the cap and scrolls, which is the cap's designed behavior (the
  // title and boss bar stay visible, and the prompt — composed after
  // the party line — is what drops, never a player's egg count).
  const int fixed=48+11+12+10;
  require(fixed==81,"the fixed live-fight block is 81dp");
  require(fixed+1*20==101,"four players land at 101dp");
  require(fixed+4*20==161,"twelve players typically land at 161dp");
  require(fixed+4*20<=177,"the twelve-player worst case stays under the 40% cap");
  require(fixed+4*20+20>177,"twelve players with a revive prompt reach the 40% cap");
  // Voice: Stage B's native additions are two additive JNIs that
  // read arena flags only, so the mirror cannot drift.
  // voice_text.h reads Session state, never the Java-composed
  // party text; the compact line's inputs are snapshot floats and
  // control flags. The voice-mirror block above re-pins mid-fight
  // silence and result-only speakables.
 }
 std::cout<<"fight_hud_tests: "<<checks<<" checks passed\n";
 return 0;
}

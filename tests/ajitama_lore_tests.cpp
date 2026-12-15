// Ajitama lore (Boss 2026-12-08): after the Golden Chicken loss, the
// whole world carries the event under different names and meanings.
// Lines are rumor and lived consequence, not exposition; reactions
// shift as seals fall, and not all of the shift is gratitude.
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/session.h"
#include "gameplay/text_presentation.h"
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
 auto in=idle(); in[0].interact=true; s.step(in,presence);
}
int main() {
 // Coverage: 24 NPCs, two in every one of the 12 areas, six per
 // opinion. Name distribution (Boss 2026-12-15): Shell Shock most
 // common but under half, 10/24 = 41.7%; Tare Nightmare,
 // Inevitable Revolt, Four is the charm 4/24 = 16.7% each;
 // Humanity's Last Bowl 2/24 = 8.3%.
 require(validAjitamaLore(),"ajitama lore table is structurally valid");
 int perArea[12]={}; int perOpinion[4]={}; int perName[5]={};
 std::set<std::string> lines;
 for(const auto& e:kAjitamaLore) {
  perArea[static_cast<int>(e.area)]++;
  perOpinion[static_cast<int>(e.opinion)]++;
  perName[static_cast<int>(e.eventName)]++;
  require(lines.insert(e.line).second,"every lore line is distinct");
  require(has(e.line,ajitamaEventNameText(e.eventName)),"each line names the event the way that NPC names it");
  require(has(e.line,"sacred") && has(e.line,"ajitama"),"each line carries the sacred ajitama underneath the talk");
 }
 for(int a=0;a<12;a++) require(perArea[a]==2,"two lore NPCs in every area");
 for(int o=0;o<4;o++) require(perOpinion[o]==6,"six NPCs per opinion");
 require(perName[static_cast<int>(AjitamaEventName::ShellShock)]==10,"Shell Shock 10/24, most common, under half");
 require(perName[static_cast<int>(AjitamaEventName::HumanitysLastBowl)]==2,"Humanity's Last Bowl 2/24, nihilist name rarest");
 require(perName[static_cast<int>(AjitamaEventName::TareNightmare)]==4,"Tare Nightmare of the Sunken Sky 4/24");
 require(perName[static_cast<int>(AjitamaEventName::InevitableRevolt)]==4,"The Inevitable Revolt 4/24");
 require(perName[static_cast<int>(AjitamaEventName::FourIsTheCharm)]==4,"Four is the charm 4/24");
 require(perName[static_cast<int>(AjitamaEventName::ShellShock)]*2<24,"Shell Shock is a plurality, not a majority");
 // Opinion markers, in Boss's terms.
 bool sawPoltriology=false,sawChallenged=false,sawDontCare=false,sawJustRamen=false;
 for(const auto& e:kAjitamaLore) {
  const std::string line=e.line;
  if(e.opinion==AjitamaOpinion::Poltriology) sawPoltriology=sawPoltriology||has(line,"poltriology");
  if(e.opinion==AjitamaOpinion::Challenged) sawChallenged=sawChallenged||has(line,"finally challenged");
  if(e.opinion==AjitamaOpinion::DontCare) sawDontCare=sawDontCare||has(line,"don't care");
  if(e.opinion==AjitamaOpinion::JustRamen) sawJustRamen=sawJustRamen||has(line,"just want ramen");
 }
 require(sawPoltriology,"poltriology spelling is kept as the in-world term");
 require(sawChallenged&&sawDontCare&&sawJustRamen,"every opinion is audible in the lines");
 // Ramenomy (Boss 2026-12-08): the world economy has a name in the
 // world. People feel it tighten and loosen; nobody defines it. It
 // spreads across areas and speakers without being forced into
 // every line, and it rides the same post-loss trigger.
 {
  int speakers=0; std::set<int> areas;
  for(const auto& e:kAjitamaLore) {
   const std::string all=std::string(e.line)+" "+e.mid+" "+e.late;
   if(has(all,"Ramenomy")) { speakers++; areas.insert(static_cast<int>(e.area)); }
  }
  require(speakers>=6,"the Ramenomy is spoken of by several NPCs");
  require(speakers<24,"the Ramenomy is not forced into every line");
  require(areas.size()>=6,"the Ramenomy is spoken of across areas");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Southbridge,0,true,0),"Ramenomy"),"June feels the Ramenomy tight since Shell Shock");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Walkup,35,true,3),"Ramenomy"),"Vera feels the Ramenomy loosen as seals fall");
  require(!has(ajitamaLoreLine(AjitamaSpeakerKind::Southbridge,0,false,0),"Ramenomy"),"no Ramenomy talk before the loss");
  bool stuggle=false;
  for(const char* d:kStuggleDialogue) {
   stuggle=stuggle||has(d,"Ramenomy");
   require(!has(d,"ramen economy") && !has(d,"In this economy"),"the old economy wording is gone");
  }
  require(stuggle,"the Stuggle Brother names the Ramenomy too");
 }
 // Trigger: absent before the Golden Chicken loss, present after.
 require(ajitamaLoreLine(AjitamaSpeakerKind::Walkup,0,false,0).empty(),"no lore before the loss");
 require(has(ajitamaLoreLine(AjitamaSpeakerKind::Walkup,0,true,0),"Tare Nightmare of the Sunken Sky"),"Ruth carries the event after the loss");
 require(ajitamaLoreLine(AjitamaSpeakerKind::Walkup,2,true,0).empty(),"uncovered speakers stay silent on it");
 // Tiers: reactions shift as seals fall, and late lines are not all
 // gratitude.
 const auto early=ajitamaLoreLine(AjitamaSpeakerKind::Walkup,0,true,0);
 const auto mid=ajitamaLoreLine(AjitamaSpeakerKind::Walkup,0,true,3);
 const auto late=ajitamaLoreLine(AjitamaSpeakerKind::Walkup,0,true,7);
 require(mid!=early && has(mid,"shadows are smaller"),"mid-tier reaction shifts with seals");
 require(late!=mid && has(late,"poor composition"),"late-tier reaction is uneasy, not pure gratitude");
 // Session wiring, walk-up: Ruth before and after the loss.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.world.walkers[0]={3.5f,-0.5f};
  pressInteract(s);
  require(has(s.ambientText,"Ruth:") && !has(s.ambientText,"Tare Nightmare"),"Ruth says nothing of it before the loss");
  HEAP_SESSION(t); exploreIn(t,AreaId::WorcesterCommon);
  t.progress.defeats=1;
  t.world.walkers[0]={3.5f,-0.5f};
  pressInteract(t);
  require(has(t.ambientText,"Ruth:") && has(t.ambientText,"Tare Nightmare of the Sunken Sky"),"Ruth carries it after the loss");
 }
 // Session wiring, roster: Mara in the Market.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.clock.minuteOfDay=720;
  s.progress.defeats=1;
  s.world.walkers[0]={0.f,-0.5f}; // in Mara's ring, outside the cook chat disc
  pressInteract(s);
  require(has(s.ambientText,"Shell Shock") && has(s.ambientText,"poltriology"),"Mara carries Shell Shock after the loss");
 }
 // Session wiring, Southbridge local: Eddie.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  s.clock.minuteOfDay=720;
  s.progress.defeats=1;
  s.world.walkers[0]={4.f,1.f};
  pressInteract(s);
  require(has(s.ambientText,"Four is the charm"),"Eddie carries his name for it after the loss");
 }
 // Playtest regression (2026-12-12): lore dwell must cover the FULL
 // composed banner (talk line + lore) at the repo reading budget of
 // 15 chars/sec (4 ticks/char at 60 Hz). The old formula saturated at
 // 300 chars and capped at 900 ticks, and the Wave 2 resident site
 // used the generic banner dwell capped at 600 ticks/10 s, so the
 // Shell Shock banner (and its slaved TTS) expired mid-sentence.
 {
  int entries=0;
  for(const auto& e:kAjitamaLore) {
   for(int seals:{0,3,7}) {
    const std::string lore=ajitamaLoreLine(e.kind,e.key,true,seals);
    const std::string composed=std::string(120,'x')+"\n"+lore;
    std::size_t visible=0; for(char c:composed) if(c!='\n') ++visible;
    require(ajitamaLoreDwellTicks(composed)<=360,
            "Phase E2 lore dwell is per page within the 6 s ceiling");
    require(bannerPageCount(composed)>=2 && bannerPage(composed,0).size()<=170,
            "Phase E2 composed lore pages at 170 chars");
    require(ajitamaLoreDwellTicks(composed,true)>=ajitamaLoreDwellTicks(composed),
            "longer prompts never shortens lore dwell");
   }
   const std::string settled=std::string(120,'x')+"\n"+ajitamaLoreLine(e.kind,e.key,true,0,true);
   std::size_t visible=0; for(char c:settled) if(c!='\n') ++visible;
   require(ajitamaLoreDwellTicks(settled)<=360,
           "Phase E2 settled lore dwell per page within ceiling");
   ++entries;
  }
  require(entries==24,"dwell audited over every lore entry");
 }
 // Session wiring, Wave 2 resident: Valerie in Shrewsbury Street
 // carries Shell Shock, and her banner dwell is the lore dwell, not
 // the generic 600-tick banner cap.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ShrewsburyStreet);
  s.clock.minuteOfDay=720;
  s.progress.defeats=1;
  s.world.walkers[0]={-2.5f,3.2f};
  pressInteract(s);
  require(has(s.ambientText,"Shell Shock"),"Valerie carries Shell Shock after the loss");
  require(s.ambientTextTicks==ajitamaLoreDwellTicks(s.ambientText),
          "Wave 2 resident banner uses the lore dwell");
  std::size_t visible=0; for(char c:s.ambientText) if(c!='\n') ++visible;
  require(s.ambientTextTicks<=360 && bannerPageCount(s.ambientText)>=2,
          "Phase E2 Valerie banner pages instead of pinning");
 }

 // Reaction diversity (Boss 2026-12-15): no conformity. All 11
 // reactions present over 24; early areas (Market, Canal, Kelley,
 // Common, Portland, Southbridge = 12) weighted to disbelief,
 // denial, and incorrect interpretations before seals fall.
 {
  int perReaction[11]={}; int earlyNonConform=0; int earlyTotal=0;
  for(const auto& e:kAjitamaLore) {
   perReaction[static_cast<int>(e.reaction)]++;
   const bool earlyArea=e.area==AreaId::Market||e.area==AreaId::Canal||
    e.area==AreaId::KelleySquare||e.area==AreaId::WorcesterCommon||
    e.area==AreaId::PortlandStreet||e.area==AreaId::SouthbridgeStreet;
   if(earlyArea) { earlyTotal++;
    if(e.reaction==AjitamaReaction::Disbelief||e.reaction==AjitamaReaction::Denial||
       e.reaction==AjitamaReaction::EggsToGo||e.reaction==AjitamaReaction::ExtraBowl)
     earlyNonConform++; }
   require(std::string(e.line).size()<=360,"reaction line pages within two banner pages");
  }
  for(int r=0;r<11;r++) require(perReaction[r]>=1,"every reaction category is present");
  require(perReaction[static_cast<int>(AjitamaReaction::Disbelief)]==2,"disbelief counted");
  require(perReaction[static_cast<int>(AjitamaReaction::EvilInfinite)]==2,"evil/infinite suspicion counted");
  require(earlyTotal==12 && earlyNonConform>=5,"early game weighted disbelief/denial/misreading");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Roster,0,true,0),"beyond two eggs"),"Mara disbelief math");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Roster,6,true,0),"extra bowl from home"),"extra-bowl diversion interpretation");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Walkup,4,true,0),"to go"),"eggs-to-go interpretation");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Walkup,17,true,0),"infinite ajitama"),"infinite ajitama suspicion");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Walkup,15,true,0),"outside possible"),"beyond-possible awe");
 }
 std::cout<<"ajitama_lore: "<<checks<<" checks passed\n";
}

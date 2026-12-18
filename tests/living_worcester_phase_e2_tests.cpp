// Living Worcester Phase E2: banner discipline (human review
// option 2). Page budget, dwell ceiling, priority queue single slot,
// XP pop-up suppression/deferral, lore paging with Confirm, and TTS
// completion decoupled from banner dwell/page turns.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/text_presentation.h"
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static std::array<Input,12> idle() { std::array<Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
int main() {
 // Dwell ceiling + page budget.
 require(bannerDwellTicks(std::string(500,'x'),420)==360,"generic dwell ceiling 6 s");
 require(bannerDwellTicks(std::string(500,'x'),420,true)==540,"longer ceiling 9 s");
 require(ajitamaLoreDwellTicks(std::string(510,'x'))==360,"lore per-page ceiling, no 29-44 s pin");
 const std::string lore="SHELL SHOCK: "+std::string(480,'x')+". The end.";
 const int pages=bannerPageCount(lore);
 require(pages>=3,"510-char lore pages");
 for(int p=0;p<pages;p++) require(bannerPage(lore,p).size()<=170,"every page within 170 chars");
 require(bannerPage(lore,0).find("Confirm: more (1/")!=std::string::npos,"page suffix names Confirm");
 require(bannerPage(lore,pages-1).find("Confirm: more")==std::string::npos,"last page has no suffix");
 require(bannerPageCount("Short.")==1,"short banner one page");
 // Priority classification + replacement rule.
 require(bannerPriorityOf("Quest complete: Solo Bowl")==BannerPriority::Important,"quest complete important");
 require(bannerPriorityOf("VALERIE: hello")==BannerPriority::Talk,"speaker line is talk");
 require(bannerPriorityOf("Now entering Canal District.")==BannerPriority::Routine,"arrival routine");
 require(bannerPriorityOf("P2 joined the party.")==BannerPriority::Low,"churn low");
 require(!bannerShouldReplace(BannerPriority::Important,200,BannerPriority::Low),"low cannot replace important");
 require(bannerShouldReplace(BannerPriority::Low,200,BannerPriority::Important),"important replaces low");
 require(bannerShouldReplace(BannerPriority::Talk,0,BannerPriority::Low),"expired slot accepts");
 // Priority queue single slot in Session.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  require(s.postBanner("Quest complete: Solo Bowl",300,BannerPriority::Important),"important shows");
  require(!s.postBanner("P2 joined the party.",240,BannerPriority::Low),"low waits in pending slot");
  require(s.ambientText.rfind("Quest complete",0)==0,"live banner not overwritten");
  s.ambientTextTicks=1;
  auto in=idle(); s.step(in,1);
  require(s.ambientText.find("joined the party")!=std::string::npos,"pending banner promotes on expiry");
 }
 // Lore paging: Confirm advances, timer holds, display <=170.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.world.walkers[0]={0.f,7.f}; // unclaimed spot: paging press
  s.ambientText=lore; s.ambientTextTicks=ajitamaLoreDwellTicks(lore);
  s.ambientPageSource=lore; s.ambientPage=0;
  require(s.ambientPaging(),"lore banner paging");
  require(s.ambientBannerText(1).size()<=170+9,"display page within budget plus heading");
  auto in=idle();
  for(int t=0;t<400;t++) s.step(in,1); // past the 6 s page dwell
  require(s.ambientTextTicks>0,"player-paced lore holds while pages remain");
  require(s.ambientPage==0,"no auto page turn");
  // A pet that wandered up beside the player takes the press (Confirm
  // pets it); keep them across the hall so the press is unclaimed.
  for(auto& p:s.streetPets.pets) { p.x=-5.f; p.z=-6.f; p.vx=0.f; p.vz=0.f; p.waitTicks=400; }
  in[0].interact=true; s.step(in,1);
  require(s.ambientPage==1,"Confirm advances page");
  in[0].interact=false; s.step(in,1);
  in[0].interact=true; s.step(in,1);
  require(s.ambientPage>=2,"second Confirm advances again");
 }
 // XP pop-up suppression + deferral vs live banner.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.ambientText="Quest complete: Solo Bowl"; s.ambientTextTicks=300;
  s.awardXp(1,25,false,"First cook");
  require(s.xpPopupText().empty(),"XP pop-up suppressed under live banner");
  auto in=idle();
  for(int t=0;t<10;t++) s.step(in,1);
  require(s.xpPopupText().empty(),"still suppressed while banner lives");
  s.ambientText.clear(); s.ambientTextTicks=0;
  require(!s.xpPopupText().empty(),"XP pop-up shows after banner clears, award not lost");
 }
 // TTS decoupling: page turn and banner expiry do not stop speech.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.progress.defeats=1;
  const std::string line="VALERIE: "+std::string(300,'x')+".";
  s.ambientText=line; s.ambientTextTicks=ajitamaLoreDwellTicks(line);
  s.markNpcDialogue(line);
  announceVoiceFrame(s,1);
  const auto seq1=s.voice.sequence;
  require(seq1>0,"dialogue announced");
  // Page turn: display changes, speakable whole, no re-announce.
  s.ambientPage=1; s.ambientPageSource=line;
  announceVoiceFrame(s,1);
  require(s.voice.sequence==seq1,"page turn does not restart speech");
  // Banner expires long before estimated speech ends: hold keeps it.
  s.ambientText.clear(); s.ambientTextTicks=0;
  s.sessionTick+=120; // 2 s in; estimate is about 27 s for 310 chars
  announceVoiceFrame(s,1);
  require(s.voice.sequence==seq1,"banner expiry does not stop speech mid-sentence");
  require(s.voice.stopSequence==0,"no stop issued during hold");
  // After the estimate, speech releases.
  s.sessionTick+=bannerSpeechTicks(line)+60;
  announceVoiceFrame(s,1);
  require(s.voiceHoldText.empty(),"hold releases after estimated speech");
 }
 std::cout<<"living_worcester_phase_e2 checks="<<checks<<" PASS\n";
}

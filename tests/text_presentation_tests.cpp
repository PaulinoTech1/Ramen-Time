// Text presentation refinement (autonomous run 2026-12-09): banner
// dwell is length-based so long lines can be read at human speed,
// routine ambient lines never overwrite a banner the player is still
// reading, and player-facing strings carry no em dashes (Boss rule:
// never; TTS already converts them to pauses, the screen now matches).
#include <array>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/text_presentation.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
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
 // Dwell formula: floor respected, reading time scales, cap holds.
 require(bannerDwellTicks("Short.",240)==240,"floor respected for short text");
 require(bannerDwellTicks(std::string(120,'x'),240)==450,"120 chars get 450 ticks (7.5 s, 16 chars/sec with glance)");
 require(bannerDwellTicks(std::string(120,'x'),240)>240,"long line outlives the old fixed 240");
 require(bannerDwellTicks(std::string(400,'x'),240)==600,"dwell capped at 600 ticks");
 require(bannerDwellTicks("line one\nline two",90)==90+3*16,"newlines do not count as visible characters");
 require(bannerDwellTicks("",180)==180,"empty text keeps the floor");
 // Longer prompts (accessibility depth 5): off byte-identical, on
 // stretches floor, reading budget, and cap by half again.
 require(bannerDwellTicks(std::string(120,'x'),240,false)==450,"longer off is byte-identical");
 require(bannerDwellTicks("Short.",240,true)==360,"longer floor is half again");
 require(bannerDwellTicks(std::string(120,'x'),240,true)==135+5*120,"longer reading budget is 5 ticks per char");
 require(bannerDwellTicks(std::string(400,'x'),240,true)==900,"longer dwell capped at 900 ticks");
 require(bannerDwellTicks(std::string(120,'x'),240,true)>bannerDwellTicks(std::string(120,'x'),240),"longer strictly extends a long line");
 // Every literal-length class reads at or under 20 chars/sec effective.
 for(std::size_t n=40;n<=200;n+=20) {
  const int ticks=bannerDwellTicks(std::string(n,'x'),240);
  require(static_cast<double>(n)/(ticks/60.0)<=20.0,"effective reading speed at or under 20 chars/sec");
 }
 // Priority: a routine Stuggle line must not overwrite a live banner.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare);
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  s.stuggle.currentDialogue=0; s.stuggle.dialogueTicks=180;
  s.ambientText="SEAL CLAIMED. Victory banner the player is still reading.";
  s.ambientTextTicks=320;
  for(int t=0;t<10;t++) s.step(in,15);
  require(s.ambientText.find("SEAL CLAIMED")==0,"routine ambient line yields to a live banner");
  require(s.ambientTextTicks==310,"live banner decays normally, not reset by routine line");
  // Once the banner clears, the routine line may show.
  s.ambientText.clear(); s.ambientTextTicks=0;
  s.stuggle.currentDialogue=0; s.stuggle.dialogueTicks=180;
  for(int t=0;t<3;t++) s.step(in,15);
  require(s.ambientText.find("STUGGLE BROTHER")==0,"routine line shows when the surface is free");
 }
 // Guide head: actionable first line stays short in every area.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  for(int a=0;a<12;a++) {
   s.world.area=static_cast<AreaId>(a);
   const auto guide=s.explorationGuideText(15);
   const auto head=guide.substr(0,guide.find('\n'));
   require(!head.empty(),"guide head never empty");
   require(head.size()<=160,"guide head within length budget");
   require(head.find("\xE2\x80\x94")==std::string::npos,"guide head carries no em dash");
  }
 }
 std::cout<<"text_presentation checks="<<checks<<" PASS\n";
}

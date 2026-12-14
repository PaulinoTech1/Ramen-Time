// Text presentation depth pass 4: dwell, merge discipline, corrupt text.
// Named depth 4 because text depth 3 landed as PR #163.
// Gaps fixed: corrupt dwell floors pinned the banner past its cap;
// the lore talk dwell and the three fight merge helpers ignored
// Longer prompts and ran long lines at 26-45 chars/sec on fixed
// ticks; mastery/co-op appends kept the old dwell or overwrote a
// live banner whole; a corrupt crew-callout count indexed the line
// table out of bounds (UBSan on base).
#include <array>
#include <climits>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 // Corrupt dwell inputs fail closed; authored values unchanged.
 require(bannerDwellTicks("x",10000)==360,"corrupt floor cannot pin past the cap");
 require(bannerDwellTicks("x",10000,true)==540,"longer corrupt floor caps at 900");
 require(bannerDwellTicks("",INT_MAX)==360,"INT_MAX floor saturates, no overflow");
 require(bannerDwellTicks("",INT_MAX,true)==540,"INT_MAX longer floor saturates, no overflow");
 require(bannerDwellTicks("",-500)==90,"negative floor keeps the glance allowance");
 require(bannerDwellTicks(std::string(100000,'x'),240)==360,"huge text caps");
 require(bannerDwellTicks(std::string(120,'x'),240)==360,"authored budget unchanged");
 require(bannerDwellTicks("Short.",240,true)==360,"longer floor unchanged");

 // Lore dwell: Longer prompts reaches the talk banner; off identical.
 require(ajitamaLoreDwellTicks(std::string(200,'x'))==360,"Phase E2 lore dwell is per page, 6 s ceiling");
 require(ajitamaLoreDwellTicks(std::string(200,'x'),false)==360,"lore longer off byte-identical");
 require(ajitamaLoreDwellTicks(std::string(200,'x'),true)==540,"Phase E2 lore longer per-page ceiling 9 s");
 require(ajitamaLoreDwellTicks("hi",true)==360,"lore longer floor");
 require(ajitamaLoreDwellTicks(std::string(100000,'x'),true)==540,"Phase E2 lore longer corrupt text caps per page");
 require(ajitamaLoreDwellTicks(std::string(100000,'x'))==360,"Phase E2 lore corrupt text caps per page");
 int loreLines=0;
 for(const auto& e:kAjitamaLore) {
  const std::string full=std::string(e.line)+" "+e.settled;
  require(ajitamaLoreDwellTicks(full,true)>=ajitamaLoreDwellTicks(full),"every lore line dwells at least as long with Longer prompts");
  ++loreLines;
 }
 require(loreLines==24,"24 lore speakers audited");

 // Merge helpers dwell on the reading budget and honor Longer.
 int callouts=0;
 for(int i=0;i<kBossCount;++i) {
  const auto id=static_cast<BossId>(i);
  const auto* def=bossDef(id);
  for(int ord=0;ord<def->attackCount;++ord) {
   const std::string text=telegraphCallout(id,ord);
   if(text.empty()) continue;
   ++callouts;
   const auto merged=mergeTelegraphCallout("",0,text);
   require(merged.second==bannerDwellTicks(text,150),"every telegraph callout dwells on budget");
   require(mergeTelegraphCallout("",0,text,true).second>merged.second,"longer extends every telegraph callout");
   const auto under=mergeTelegraphCallout("intro banner",600,text);
   require(under.second>=600,"callout merge never cuts a longer banner");
  }
 }
 require(callouts==51,"51 telegraph callouts audited");
 for(const char* wing:{"WING SWEEP! The wing knocks you flying, then a shock ring spreads.\nHit by the wing? DODGE to break the suck-back.",
                       "BLACK HOLE! It pulls everyone in.\nWalk out from the rim; DODGE out near the core.",
                       "LOUD CLUCK! The boom shakes the whole arena.\nDODGE as it lands."}) {
  const auto merged=mergePressureCallout("",0,wing);
  require(merged.second==bannerDwellTicks(wing,150),"pressure callout dwells on budget");
  require(mergePressureCallout("",0,wing,true).second>merged.second,"longer extends pressure callout");
 }
 int phaseLines=0;
 for(int phase=2;phase<=5;++phase)
  for(BossId id:{BossId::GoldenChicken,BossId::SusanoChicken}) {
   const std::string line=bossPhaseLine(id,phase);
   if(line.empty()) continue;
   ++phaseLines;
   const auto merged=mergeFightAnnouncement("intro",600,line);
   require(merged.second==bannerDwellTicks(line,240),"phase announcement dwells on budget");
   require(mergeFightAnnouncement("intro",600,line,true).second>merged.second,"longer extends phase announcement");
  }
 require(phaseLines==6,"6 phase/stage lines audited");
 {
  const std::string both=bossPhaseLine(BossId::GoldenChicken,3)+"\n"+bossEnrageLine(BossId::GoldenChicken);
  require(mergeFightAnnouncement("intro",600,both).second==bannerDwellTicks(both,240),"phase+enrage dwells on budget, not fixed 240");
 }

 // Mastery append extends the live banner instead of fading with it.
 {
  HEAP_SESSION(s);
  s.ambientText="Live banner."; s.ambientTextTicks=10;
  s.announceMasteryTierUp(0,0);
  require(s.ambientText.find("mastery:")!=std::string::npos,"mastery line rides the banner");
  require(s.ambientTextTicks==bannerDwellTicks(s.ambientText,240),"mastery append extends dwell to budget");
  HEAP_SESSION(s2);
  s2.longerPrompts=true;
  s2.announceMasteryTierUp(0,0);
  require(s2.ambientTextTicks==bannerDwellTicks(s2.ambientText,240,true),"mastery alone honors Longer prompts");
 }

 // Co-op beat banners ride a live banner instead of overwriting it.
 {
  HEAP_SESSION(s);
  s.enableLiveCoopActions=true;
  s.ambientText="Boss intro the player is still reading."; s.ambientTextTicks=500;
  s.coop.brothFlowMeter=65; // the share below tips Broth Flow on
  Arena arena; arena.setPresence(3);
  arena.players[0].present=true; arena.players[0].connected=true; arena.players[0].health=100; arena.players[0].inventory=2;
  arena.players[1].present=true; arena.players[1].connected=true; arena.players[1].health=100; arena.players[1].inventory=0;
  arena.players[1].x=arena.players[0].x+0.5f; arena.players[1].z=arena.players[0].z;
  std::array<Input,12> in{}; in[0].connected=true; in[0].guard=true; in[0].interact=true; in[1].connected=true;
  s.stepLiveCoopActions(arena,in,3);
  require(s.ambientText.find("Boss intro")!=std::string::npos,"shared-egg banner does not overwrite the intro");
  require(s.ambientText.find("shared an egg")!=std::string::npos,"shared-egg line rides the banner");
  require(s.ambientText.find("BROTH FLOW")!=std::string::npos,"broth-flow line rides the banner");
  require(s.ambientTextTicks>=500,"co-op merge never cuts the live dwell");
 }

 // Corrupt crew-callout count wraps instead of indexing out of bounds.
 {
  CompanionState c; c.mask=0b110; c.crewEnabled=true;
  c.pendingCallout=CompanionState::CrewCallout::Victory; c.calloutCount=-1;
  const std::string line=c.takeCallout();
  require(!line.empty() && line.find(": ")!=std::string::npos,"corrupt callout count still names a speaker");
  c.pendingCallout=CompanionState::CrewCallout::Victory; c.calloutCooldownTicks=0; c.calloutCount=INT_MAX;
  require(!c.takeCallout().empty(),"INT_MAX callout count wraps without overflow");
 }
 std::cout<<"text_depth4 checks="<<checks<<" PASS\n";
 return 0;
}

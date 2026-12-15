// Chef Geno (Pixel feedback, Boss 2026-11-08): losing the opening fight
// forces the player outside the Market, where Chef Geno greets them
// (title "Tenka Manmen no Hasha · Ajitama Musō no Shinsen") with an
// errand: finish the tour at Miss Ramen on Southbridge Street (Boss
// 2026-11-15: world building, not another boss fight). The roster line
// still names the real leveling path (Feel Alive A30: bosses, cooking,
// quests; no unvisitable shop). The first greeting is saved;
// later defeats still force the player outside and repeat the guidance. The
// retry stays available later, from the Market counter.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
// Drive a session into the opening fight.
static void startOpening(Session& s,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
}
// Lose the opening fight (all present players down) and step until the
// Defeat is observed, the player is forced outside, and the greeting fired.
static void loseFight(Session& s) {
 for(int i=0;i<4;i++) if(s.arena.players[i].present) s.arena.players[i].health=0;
 auto in=idle();
 for(int t=0;t<15 && !s.genoScene.active;t++) s.step(in,1);
 for(int t=0;t<390;t++)s.step(in,1);
 auto confirm=in;confirm[0].interact=true;s.step(confirm,1);s.step(in,1);
}
int main() {
 // Geno is a roster NPC in the Market with the exact title.
 {
  const auto& def=npcDef(NpcId::Geno);
  require(std::string(def.title)=="Tenka Manmen no Hasha · Ajitama Musō no Shinsen","Geno carries the exact title");
  require(def.area==AreaId::Market,"Geno stands outside the Market");
  require(std::string(def.lines[1]).find("Kuru Kuru")!=std::string::npos,"Geno's guidance names Kuru Kuru");
  // A30: the leveling path is the real one (bosses, cooking, quests).
  // None of the flavor-only shop names may appear as visitable goals.
  {
   const std::string line=def.lines[1];
   require(line.find("bosses")!=std::string::npos && line.find("quests")!=std::string::npos,"Geno's guidance names the real leveling path");
   for(const char* shop:{"BirchTree","George's","Bay State","Armsby","Polar","Union"})
    require(line.find(shop)==std::string::npos,"Geno's guidance names no unvisitable shop");
  }
  require(kNpcCount==9,"nine authored NPCs");
 }
 // Losing the opening fight forces the player outside (Market, exploring).
 {
  Session s; startOpening(s);
  loseFight(s);
  require(s.progress.result==RunResult::Defeat,"the opening fight is lost");
  require(s.world.exploring,"losing the opening fight forces the player outside");
  require(s.world.area==AreaId::Market,"the player is outside in the Market");
  require(s.progress.genoGreeted,"the greeting fired");
  require(s.ambientText.find("Chef Geno")!=std::string::npos,"the greeting names Chef Geno");
  require(s.ambientText.starts_with("You're cooked\n"),"defeat message precedes Geno's guidance");
  require(s.ambientText.find("Southbridge Street")!=std::string::npos && s.ambientText.find("sovereignty over the Sacred Ajitama")!=std::string::npos,"Geno explains the errand, the route, and the Sacred Ajitama");
  require(s.ambientText.find("Tenka Manmen no Hasha")!=std::string::npos,"the greeting shows Geno's title");
  require(s.ambientText.find("west gate")!=std::string::npos,"the greeting gives a concrete next step");
  require(s.ambientText.find("Miss Ramen")!=std::string::npos && s.ambientText.find("#812")!=std::string::npos,"the greeting names the shop and the bowl to fetch");
 }
 // Talking to Geno in the Market shows his full title, not just his name.
 {
  Session s; startOpening(s);
  loseFight(s);
  require(s.world.exploring && s.world.area==AreaId::Market,"outside in the Market after the defeat");
  s.ambientText.clear(); s.ambientTextTicks=0;
  s.world.walkers[0].x=-3.f; s.world.walkers[0].z=3.5f; // stand by Geno (-3,4)
  s.step(idle(),1); // release tick
  auto talk=idle(); talk[0].interact=true; s.step(talk,1);
  require(s.ambientText.find("Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen)")!=std::string::npos,"talking to Geno shows his full title");
  require(s.ambientText.find("the chicken beat you")!=std::string::npos,"F4: Geno still talks as himself during Recovery");
  require(s.ambientText.find("When you want the errand")!=std::string::npos && s.ambientText.find("west gate")!=std::string::npos,"F4: the errand is encouragement after his own line");
 }
 // Every game line that names Geno carries his full title.
 {
  const std::string title="Tenka Manmen no Hasha · Ajitama Musō no Shinsen";
  int mentions=0;
  for(const auto& def:kNpcDefs) for(const auto* line:def.lines) {
   if(std::string(line).find("Geno")!=std::string::npos) { mentions++; require(std::string(line).find(title)!=std::string::npos,"a roster line naming Geno carries his full title"); }
  }
  for(const auto& lines:kChatLines) for(const auto* line:lines) {
   if(std::string(line).find("Geno")!=std::string::npos) { mentions++; require(std::string(line).find(title)!=std::string::npos,"a chat line naming Geno carries his full title"); }
  }
  require(mentions>0,"at least one game line names Geno, so the title scan is not vacuous");
  // Geno's own verdict stands: Kuru Kuru settled first place, and his
  // lines speak his title rather than letting anyone else define him.
  require(std::string(npcDef(NpcId::Geno).lines[2]).find("Kuru Kuru settled first place")!=std::string::npos,"Geno's verdict is that Kuru Kuru settled first place");
  require(std::string(npcDef(NpcId::Geno).lines[3]).find("Tenka Manmen no Hasha")!=std::string::npos && std::string(npcDef(NpcId::Geno).lines[3]).find("Ajitama Musō no Shinsen")!=std::string::npos,"Geno speaks his own title");
 }
 // Exploration is usable immediately, even with a counter story queued.
 {
  Session s; startOpening(s);
  s.story.emit(StoryEvent::CounterVisit);
  const int visits=s.story.visits;
  loseFight(s);
  require(s.world.exploring && !s.meal.counterOpen,"defeat handoff cannot be blocked at the counter");
  require(s.story.visits==visits,"defeat does not consume a queued customer story");
  const float before=s.world.walkers[0].x;
  auto in=idle(); in[0].x=1; s.step(in,1);
  require(s.world.walkers[0].x>before,"a downed combat player can walk in Worcester after defeat");
  s.world.walkers[0]={kAreas[static_cast<std::size_t>(AreaId::Market)].eastGateX,0};
  s.world.gateCooldown=0; s.step(idle(),1);
  in=idle(); in[0].interact=true; s.step(in,1);
  require(s.world.area!=AreaId::Market,"the defeated party can travel to the rest of Worcester");
  CampaignProgress restored;
  require(loadProgress(saveProgress(s.progress),restored) && restored.genoGreeted,"Geno acknowledgement persists without changing the save format");
 }
 // An older exploration save that missed the greeting receives it on Continue.
 {
  Session s; startOpening(s); s.progress.result=RunResult::Defeat; s.progress.defeats=1;
  s.world.enter(1); s.step(idle(),1);
  require(s.genoScene.active && !s.progress.genoGreeted && s.ambientText.starts_with("You're cooked\n"),"recover an owed greeting from a restored defeat");
 }
 // Defeat guidance remains available on a second attempt.
 {
  Session s; startOpening(s);
  loseFight(s);
  require(s.progress.genoGreeted,"first greeting fired");
  s.ambientText.clear(); s.ambientTextTicks=0;
  s.world.returnMarket();
  startOpening(s);
  loseFight(s);
  require(s.world.exploring,"the second defeat still forces the player outside");
  require(s.ambientText.find("Chef Geno")!=std::string::npos,"Geno repeats the guidance after another loss");
 }
 // A22: the full lesson plays once; repeats skip the forced wait but
 // keep the neutral gate, so a held button cannot mash through.
 {
  Session s; startOpening(s);
  loseFight(s);
  require(s.progress.genoGreeted && s.genoScene.shownBefore,"the first lesson completes and marks itself shown");
  s.ambientText.clear(); s.ambientTextTicks=0;
  s.world.returnMarket();
  startOpening(s);
  for(auto& player:s.arena.players) player.health=0;
  auto in=idle();
  for(int t=0;t<15 && !s.genoScene.active;t++) s.step(in,1);
  require(s.genoScene.active,"the second defeat fires the guidance again");
  for(int t=0;t<40;t++) s.step(in,1);
  auto confirm=idle(); confirm[0].interact=true; s.step(confirm,1);
  require(!s.genoScene.active && s.progress.genoGreeted,"a repeat lesson dismisses after the short neutral gate");
 }
 {
  Session s; startOpening(s);
  for(auto& player:s.arena.players) player.health=0;
  auto in=idle();
  for(int t=0;t<15 && !s.genoScene.active;t++) s.step(in,1);
  require(s.genoScene.active,"the first defeat fires the guidance");
  for(int t=0;t<100;t++) s.step(in,1);
  auto confirm=idle(); confirm[0].interact=true; s.step(confirm,1);
  require(s.genoScene.active,"a press during the first forced wait does not dismiss the lesson");
  for(int t=0;t<400;t++) s.step(confirm,1);
  require(s.genoScene.active,"holding Confirm never dismisses the lesson");
  for(int t=0;t<40;t++) s.step(in,1);
  s.step(confirm,1);
  require(!s.genoScene.active && s.progress.genoGreeted,"releasing, waiting out the neutral gate, and pressing dismisses the first lesson");
 }
 // Existing saves and retries must not require a new campaign to use the handoff.
 for(const auto kind:{RunKind::Legacy,RunKind::Rematch}) {
  Session s; startOpening(s); s.progress.kind=kind; s.progress.genoGreeted=true;
  for(auto& player:s.arena.players) player.health=0;
  s.step(idle(),1);
  require(s.world.exploring && s.ambientText.starts_with("You're cooked\n"),"unfinished legacy and retry fights enter Worcester on defeat");
  require(s.ambientText.find("Sacred Ajitama")!=std::string::npos,"existing saves receive updated Geno guidance");
 }
 // The retry stays available later, from the Market counter.
 {
  Session s; startOpening(s);
  loseFight(s);
  require(s.world.exploring,"outside after the defeat");
  s.world.returnMarket();
  require(s.openCounter(),"the counter opens after returning to the Market");
  require(s.meal.counterOpen,"the counter is open for a retry");
 }
 std::cout<<"geno: "<<checks<<" checks passed\n";
 return 0;
}

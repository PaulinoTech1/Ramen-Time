// Chef Geno (Pixel feedback, Boss 2026-11-08): losing the opening fight
// forces the player outside the Market, where Chef Geno greets them
// (title "Tenka Manmen no Hasha · Ajitama Musō no Shinsen") and tells them
// to get good by visiting the other ramen shops. The greeting fires once;
// later defeats still force the player outside but do not repeat it. The
// retry stays available later, from the Market counter.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,4>;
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
 for(int t=0;t<15 && !(s.progress.result==RunResult::Defeat && s.world.exploring && s.progress.genoGreeted);t++) s.step(in,1);
}
int main() {
 // Geno is a roster NPC in the Market with the exact title.
 {
  const auto& def=npcDef(NpcId::Geno);
  require(std::string(def.title)=="Tenka Manmen no Hasha · Ajitama Musō no Shinsen","Geno carries the exact title");
  require(def.area==AreaId::Market,"Geno stands outside the Market");
  require(std::string(def.lines[1]).find("Kuru Kuru")!=std::string::npos,"Geno's guidance names the other ramen shops");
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
  require(s.ambientText.find("Tenka Manmen no Hasha")!=std::string::npos,"the greeting shows Geno's title");
  require(s.ambientText.find("Get good")!=std::string::npos,"the greeting tells the player to get good");
 }
 // The greeting fires once: a second opening defeat does not repeat it.
 {
  Session s; startOpening(s);
  loseFight(s);
  require(s.progress.genoGreeted,"first greeting fired");
  s.ambientText.clear(); s.ambientTextTicks=0;
  s.world.returnMarket();
  startOpening(s);
  loseFight(s);
  require(s.world.exploring,"the second defeat still forces the player outside");
  require(s.ambientText.find("Chef Geno")==std::string::npos,"the greeting does not repeat on a second defeat");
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

// Interiors depth (autonomous run 2026-12-09): inside places read as
// places. Pins the gaps this batch fixed:
//  - Hurricane Betty's interior press advances the beat like Miss
//    Ramen's (it silently refreshed the same beat for 240 ticks).
//  - Miss Ramen and Hurricane Betty's doors carry a per-player prompt
//    naming what Confirm does there, state-aware (examine the car,
//    step inside for the tour, open the ordering menu), mirroring the
//    routing guards. Technocopia doors already had this; the two
//    Southbridge interiors did not.
//  - The Technocopia lobby bulletin board is examinable and rotates
//    the authored signage (kTechnocopiaSignage was data with no
//    production reader). Prompt and press agree; no talk prompt lies.
//  - The guide footer inside Technocopia names doors and the elevator
//    instead of street gates, and the scooter tip stays outdoors.
// Audited clean, pinned where cheap: Technocopia door prompts and
// arrival lines (44 Portland Street), Miss Ramen 1948 lunch car
// identity in guide and ordering text, interior exit legibility.
// No em dashes in this file by convention.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/scenes/technocopia_scene.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.defeats=1; s.progress.result=RunResult::Defeat; s.progress.openingVictory=false; s.progress.genoGreeted=true;
 s.world.enter(presence);
 s.world.area=area;
 s.refreshGateGuards(); s.world.gateCooldown=0;
}
static void pressConfirm(Session& s,unsigned presence=1,unsigned player=0) {
 // Release tick first: entering an area sets requireRelease, and a
 // held Confirm from the previous press must not fire twice.
 auto rel=idle(); s.step(rel,presence);
 s.world.gateCooldown=0;
 auto in=idle(); in[player].interact=true; s.step(in,presence);
}
int main() {
 // --- Betty's beat advance parity with Miss Ramen ---
 {
  HurricaneBettysInterior b;
  require(b.interact(0,1,1),"bettys first press accepted");
  require(b.step==0 && b.interactionsThisVisit==1,"bettys first beat is step 0");
  require(b.interact(0,1,1),"bettys press during an active beat advances, not silently refreshes");
  require(b.step==1 && b.interactionsThisVisit==2,"bettys second press shows the second beat");
  require(b.interact(0,1,1) && b.interact(0,1,1) && b.interact(0,1,1),"bettys beats advance to the end");
  require(b.sequenceComplete,"bettys tour completes on the final beat");
  require(!b.interact(-1,1,1) && !b.interact(12,1,1),"bettys invalid player still refused");
 }
 // --- Miss Ramen door prompt, three states ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  s.world.walkers[0]={kMissRamenX+1.5f,kMissRamenZ};
  require(has(s.doorPromptLines(1),"Press Confirm to step inside Miss Ramen."),"miss door prompt names stepping inside from the first visit (PR4, no examine gate)");
  s.missRamen.sequenceComplete=true;
  require(has(s.doorPromptLines(1),"Press Confirm to step inside Miss Ramen."),"miss door prompt names stepping inside once the door stands open");
  s.missInterior.sequenceComplete=true;
  require(has(s.doorPromptLines(1),"Press Confirm to step inside Miss Ramen."),"miss door prompt still names stepping inside after the tour (ordering is at the counter inside)");
  // The prompt and the press agree: the door opens into the diner.
  pressConfirm(s);
  require(s.shopVisit.active && s.shopVisit.isMiss(),"miss press at the prompted door steps inside the diner");
 }
 // --- Hurricane Betty's door prompt, two states ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  s.world.walkers[0]={kHurricaneBettysX-0.7f,kHurricaneBettysZ+0.4f}; // at the sign feature
  require(has(s.doorPromptLines(1),"Press Confirm to inspect the sign on the west post at Hurricane Betty's."),"bettys prompt names the next inspection feature");
  s.bettysExterior.sequenceComplete=true;
  require(has(s.doorPromptLines(1),"Press Confirm to step inside Hurricane Betty's."),"bettys door prompt names stepping inside");
  pressConfirm(s);
  require(s.bettysInterior.active && s.bettysInterior.step==0,"bettys press at the prompted door steps inside");
  // Confirm where you pressed reads the rest of the banner first.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) pressConfirm(s);
  require(s.bettysInterior.step==0,"bettys page turns do not advance the beat");
  pressConfirm(s);
  require(s.bettysInterior.step==1,"bettys second press in production routing advances the beat");
 }
 // --- Door prompts respect the gate rule: at a gate, travel wins ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  s.world.walkers[0]={-6.f,-0.5f}; // inside both the west gate and diner radii
  require(s.world.nearGate(0),"overlap spot is at the gate");
  if(s.stayInAreaReason().empty())
   require(!has(s.doorPromptLines(1),"Miss Ramen"),"no miss door prompt where the gate would win the press");
 }
 // --- Technocopia bulletin board: prompt, press, signage rotation ---
 {
  require(kTechnocopiaBulletinX==kTechnocopiaBulletinPlacement.x && kTechnocopiaBulletinZ==kTechnocopiaBulletinPlacement.z,"bulletin trigger centre matches the drawn board");
  HEAP_SESSION(s); exploreIn(s,AreaId::TechnocopiaLobby);
  s.world.walkers[0]={kTechnocopiaBulletinX,kTechnocopiaBulletinZ-1.5f};
  require(has(s.doorPromptLines(1),"Press Confirm to read the bulletin board."),"bulletin prompt names the board");
  require(!has(s.walkupPromptLines(1),"bulletin"),"no walk-up prompt claims the bulletin press");
  std::string seen;
  for(int k=0;k<7;k++) {
   pressConfirm(s);
   require(has(s.ambientText,"Bulletin board:"),"bulletin press shows a sign");
   require(has(s.ambientText,kTechnocopiaSignage[static_cast<std::size_t>(k)]),"signage rotates in authored order");
   seen+=s.ambientText;
  }
  pressConfirm(s);
  require(has(s.ambientText,kTechnocopiaSignage[0]),"signage rotation wraps after the seventh sign");
  // Away from the board, no bulletin prompt.
  s.world.walkers[0]={0.f,0.f};
  require(!has(s.doorPromptLines(1),"bulletin"),"no bulletin prompt away from the board");
 }
 // --- Interior guide footer and scooter tip ---
 for(AreaId a:{AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch}) {
  HEAP_SESSION(s); exploreIn(s,a);
  s.world.walkers[0]={0.f,5.f};
  const std::string guide=s.explorationGuideText(1);
  require(!has(guide,"Stand at a gate"),"technocopia guide does not teach street gates indoors");
  require(has(guide,"Doors and the elevator open with Confirm"),"technocopia guide names doors and the elevator");
  require(has(guide,"Scooters stay outside"),"technocopia guide states the scooter rule indoors");
  require(!has(guide,"Tip: Dodge mounts your scooter"),"scooter tip stays outdoors");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.world.walkers[0]={0.f,5.f};
  const std::string guide=s.explorationGuideText(1);
  require(has(guide,"Stand at a gate"),"outdoor guide keeps the gate line");
 }
 // --- Audited identity anchors stay put ---
 require(has(areaArrivalLine(AreaId::TechnocopiaLobby,false),"44 Portland Street") || has(std::string(kAreas[static_cast<std::size_t>(AreaId::TechnocopiaLobby)].name),"44 Portland Street"),"technocopia lobby names 44 Portland Street");
 require(has(areaArrivalLine(AreaId::SouthbridgeStreet,true),"1948 lunch car"),"miss ramen arrival names the 1948 lunch car");
 require(has(areaArrivalLine(AreaId::TechnocopiaResearch,false),"Elevator (right) returns to the lobby"),"floor 6 arrival names the way back down");
 require(has(areaArrivalLine(AreaId::TechnocopiaLobby,false),"Exit to Portland Street (left)"),"lobby arrival names the exit");
 std::cout<<checks<<" interiors depth checks passed\n";
 return 0;
}

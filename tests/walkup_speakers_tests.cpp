// Walk-up speakers (Feel Alive A11): the 38 authored speakers are
// wired: unified access, positions pinned against the LIVE trigger
// code (not copied constants), name collisions guarded, looks distinct
// per district, transient line rotation, routing-branch priority, and
// the pedestrian keep-out extension. Placement: every spot is more
// than 2.0 from every boss trigger, landmark, plaque, egg, gate,
// roster NPC, Southbridge local, and chat spot in its area, more than
// 2.0 from every other speaker in its area, clear of the Market
// counter and Technocopia furniture, and more than 2.0 from the
// pedestrian last-resort spawn.
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/character_profiles.h"
#include "gameplay/scenes/technocopia_scene.h"
// Session is 16680 bytes; heap-allocate every test Session (C9-2).
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void press(Session& s,unsigned player,unsigned presence) {
 // D18: Confirm on a paged line turns the page; these talks test the next line, so the last one has run out.
 if(s.ambientPaging()) { s.ambientText.clear(); s.ambientTextTicks=0; }
 auto go=idle(); go[player].interact=true; s.step(go,presence);
}
static void releaseTick(Session& s,unsigned presence) { s.step(idle(),presence); }
// Two idle steps after exploreIn: the first steps settle the session
// (roster stepping, release holds) before a press can route. Matches
// the Batch B exploration-guide pattern.
static void settle(Session& s,unsigned presence) { s.step(idle(),presence); s.step(idle(),presence); }
static bool isWordChar(char c) { return std::isalnum(static_cast<unsigned char>(c))!=0 || c=='_'; }
static bool containsWord(const std::string& text,const std::string& word) {
 std::string low;
 for(char c:text) low+=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
 std::string w;
 for(char c:word) w+=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
 std::size_t pos=0;
 while((pos=low.find(w,pos))!=std::string::npos) {
  const bool leftOk=pos==0 || !isWordChar(low[pos-1]);
  const std::size_t end=pos+w.size();
  const bool rightOk=end>=low.size() || !isWordChar(low[end]);
  if(leftOk && rightOk) return true;
  pos++;
 }
 return false;
}
static std::vector<std::string> splitWords(const std::string& text) {
 std::vector<std::string> out; std::string cur;
 for(char c:text) {
  if(std::isspace(static_cast<unsigned char>(c)) || c=='(' || c==')' || c==',' || c=='.' || c=='-') { if(!cur.empty()) { out.push_back(cur); cur.clear(); } }
  else cur+=c;
 }
 if(!cur.empty()) out.push_back(cur);
 return out;
}
static float d2(float ax,float az,float bx,float bz) { const float dx=ax-bx,dz=az-bz; return dx*dx+dz*dz; }
int main() {
 // --- Structure and unified access. ---
 require(kWalkupSpeakerCount==38,"38 walk-up speakers wired (21 b03 + 17 more)");
 require(kAreaSpeakerCount+kAreaSpeakerMoreCount==kWalkupSpeakerCount,"the two authored tables sum to the wired count");
 require(validAreaDialogue(),"b03 structural check still holds after the renames");
 require(validAreaDialogueMore(),"more structural check still holds after the Vera rename");
 require(validWalkupSpeakers(),"spot table and dialogue tables agree on every speaker");
 const int perArea[10]={1,1,1,5,5,5,5,5,5,5};
 for(int a=0;a<10;a++) {
  const auto area=static_cast<AreaId>(a);
  int n=0;
  for(int i=0;i<kWalkupSpeakerCount;i++) if(walkupArea(i)==area) n++;
  require(n==perArea[a],"every area has its authored speaker count (5 per walk-up area, 1 per roster area)");
 }
 require(std::string(walkupName(0))=="Ruth","index 0 is Ruth (b03 order)");
 require(std::string(walkupName(20))=="Molly","index 20 is Molly (last b03 speaker)");
 require(std::string(walkupName(21))=="Iris","index 21 is Iris (first more speaker)");
 require(std::string(walkupName(35))=="Vera","index 35 is Vera (Market walk-up)");
 require(std::string(walkupName(37))=="Otis","index 37 is Otis (last speaker)");
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  require(walkupLineCount(i)>=2 && walkupLineCount(i)<=3,"every speaker has 2 or 3 lines through the unified accessor");
  for(int l=0;l<walkupLineCount(i);l++) require(walkupLine(i,l)!=nullptr && *walkupLine(i,l),"every line is non-empty through the unified accessor");
 }
 // Out-of-range access degrades to silence, never past a table.
 require(std::string(walkupName(-1)).empty() && std::string(walkupName(38)).empty(),"walkupName rejects bad indices");
 require(walkupLineCount(-1)==0 && walkupLineCount(99)==0,"walkupLineCount rejects bad indices");
 require(std::string(walkupLine(0,-1)).empty() && std::string(walkupLine(0,3)).empty() && std::string(walkupLine(-1,0)).empty(),"walkupLine rejects bad indices");
 require(walkupArea(-1)==AreaId::Count && walkupArea(38)==AreaId::Count,"walkupArea rejects bad indices");
 // --- Feel Alive D1: liberation lines. One per speaker, non-empty,
 // distinct from the speaker's rotation lines, no boss names (C2),
 // no cars, bad indices silent. ---
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const std::string lib=walkupLiberatedLine(i);
  require(!lib.empty(),"every speaker has a liberation line");
  for(int l=0;l<walkupLineCount(i);l++) require(lib!=walkupLine(i,l),"the liberation line is distinct from the rotation lines");
  for(const auto& def:kBossDefs) require(lib.find(def.displayName)==std::string::npos,"no liberation line names a boss");
  require(lib.find("Susano")==std::string::npos && lib.find("Golden")==std::string::npos,"no liberation line names the secret or opening boss either");
  require(lib.find(" car ")==std::string::npos && lib.find(" cars ")==std::string::npos && lib.find("drive")==std::string::npos,"no liberation line has cars");
 }
 require(std::string(walkupLiberatedLine(-1)).empty() && std::string(walkupLiberatedLine(38)).empty(),"walkupLiberatedLine rejects bad indices");
 // --- Feel Alive D1: the liberation derivation. Market turns on the
 // opening victory, Technocopia on the repaired controller, every
 // other area on ALL of its trigger bosses defeated. The mapping is
 // pinned boss by boss, so a moved trigger breaks this test. ---
 {
  auto maskFor=[](std::initializer_list<BossId> ids){
   std::array<bool,static_cast<std::size_t>(kBossCount)> m{};
   for(auto id:ids) m[static_cast<std::size_t>(id)]=true;
   return m;
  };
  const auto none=maskFor({});
  for(int a=0;a<10;a++) require(!walkupAreaLiberated(static_cast<AreaId>(a),none,false,0),"nothing is liberated at a fresh start");
  require(!walkupAreaLiberated(AreaId::Market,maskFor({BossId::BrothBroker,BossId::GoldenChicken}),false,0),"defeating the Market bosses without the opening victory does not liberate the Market");
  require(walkupAreaLiberated(AreaId::Market,none,true,0),"the opening victory liberates the Market");
  require(!walkupAreaLiberated(AreaId::TechnocopiaLobby,none,false,2),"stage 2 does not liberate the lobby");
  require(walkupAreaLiberated(AreaId::TechnocopiaLobby,none,false,3),"the repaired controller liberates the lobby");
  require(walkupAreaLiberated(AreaId::TechnocopiaResearch,none,false,3),"the repaired controller liberates the research floor");
  const auto all=maskFor({BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,BossId::RailConductor,BossId::BrineMatriarch,BossId::ChalkComb,BossId::LatticeBantam,BossId::BlizzardBroody,BossId::OrchardHen,BossId::ChimneyRooster,BossId::Bellringer,BossId::ArchivistChick,BossId::BrothBroker,BossId::LanternFowl,BossId::GoldenChicken,BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant,BossId::SusanoChicken});
  require(!walkupAreaLiberated(AreaId::TechnocopiaLobby,all,false,0),"defeating every boss does not liberate Technocopia without the repair");
  require(!walkupAreaLiberated(AreaId::Canal,maskFor({BossId::KettleWarden}),false,0),"the Kettle Warden alone does not liberate the Canal");
  require(!walkupAreaLiberated(AreaId::Canal,maskFor({BossId::TonkotsuTitan}),false,0),"the Tonkotsu Titan alone does not liberate the Canal");
  require(walkupAreaLiberated(AreaId::Canal,maskFor({BossId::KettleWarden,BossId::TonkotsuTitan}),false,0),"both Canal bosses liberate the Canal");
  require(!walkupAreaLiberated(AreaId::PortlandStreet,maskFor({BossId::CensusHen,BossId::RailConductor}),false,0),"two of three Portland bosses do not liberate the street");
  require(walkupAreaLiberated(AreaId::PortlandStreet,maskFor({BossId::CensusHen,BossId::RailConductor,BossId::LanternFowl}),false,0),"all three Portland bosses liberate the street");
  require(!walkupAreaLiberated(AreaId::QuinsigamondLake,maskFor({BossId::BrineMatriarch}),false,0),"one Lake boss does not liberate the Lake");
  require(walkupAreaLiberated(AreaId::QuinsigamondLake,maskFor({BossId::BrineMatriarch,BossId::OrchardHen}),false,0),"both Lake bosses liberate the Lake");
  require(!walkupAreaLiberated(AreaId::WorcesterCommon,maskFor({BossId::ChalkComb,BossId::BlizzardBroody,BossId::Bellringer,BossId::Glassbeak}),false,0),"four of five Common bosses do not liberate the Common");
  require(walkupAreaLiberated(AreaId::WorcesterCommon,maskFor({BossId::ChalkComb,BossId::BlizzardBroody,BossId::Bellringer,BossId::Glassbeak,BossId::TruffleTyrant}),false,0),"all five Common bosses liberate the Common");
  require(walkupAreaLiberated(AreaId::NorwichStreet,maskFor({BossId::LatticeBantam}),false,0),"the Norwich boss liberates Norwich");
  require(walkupAreaLiberated(AreaId::SouthbridgeStreet,maskFor({BossId::ChimneyRooster}),false,0),"the Southbridge boss liberates Southbridge");
  require(!walkupAreaLiberated(AreaId::KelleySquare,maskFor({BossId::ArchivistChick}),false,0),"one Kelley boss does not liberate the Square");
  require(walkupAreaLiberated(AreaId::KelleySquare,maskFor({BossId::ArchivistChick,BossId::ChashuEmperor}),false,0),"both Kelley bosses liberate the Square");
  require(!walkupAreaLiberated(AreaId::Count,all,true,9),"no area is liberated for a bad area id");
  for(int a=0;a<10;a++) {
   const auto area=static_cast<AreaId>(a);
   if(area==AreaId::Market || area==AreaId::TechnocopiaLobby || area==AreaId::TechnocopiaResearch) continue;
   require(!walkupAreaLiberated(area,maskFor({BossId::SusanoChicken}),false,0),"Susano alone liberates no district");
  }
 }
 // --- Names: unique, and colliding with nobody. ---
 for(int i=0;i<kWalkupSpeakerCount;i++) for(int j=i+1;j<kWalkupSpeakerCount;j++)
  require(std::string(walkupName(i))!=walkupName(j),"speaker names are unique across all 38");
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const std::string name=walkupName(i);
  for(int t=0;t<kCharacterTemplateCount;t++)
   require(name!=kCharacterTemplates[static_cast<std::size_t>(t)].name,"no speaker reuses a player template name");
  for(int r=0;r<kNpcCount;r++) {
   const std::string head=std::string(npcDef(static_cast<NpcId>(r)).name);
   for(const auto& tok:splitWords(head.substr(0,head.find(" (")))) {
    if(tok=="Chef" || tok=="Mr" || tok=="and") continue;
    require(name!=tok,"no speaker reuses a roster NPC name token");
   }
  }
  for(const auto& def:kSouthbridgeNpcDefs) {
   const std::string head=std::string(def.name);
   for(const auto& tok:splitWords(head.substr(0,head.find(" (")))) require(name!=tok,"no speaker reuses a Southbridge local name");
  }
  require(name!="Mira" && name!="Eli" && name!="Tess" && name!="Bram","no speaker reuses a chat speaker name (kChatNames)");
  require(name!="Della" && name!="Ilya" && name!="Anselm","no speaker reuses a World.md first-slice name (Boss-picked 2026-11-09)");
  for(int l=0;l<walkupLineCount(i);l++) {
   const std::string line=walkupLine(i,l);
   require(!containsWord(line,"car") && !containsWord(line,"cars"),"no walk-up line mentions cars (canon: the game has no cars)");
  }
 }
 // The five renames landed: the old colliding names are gone from both tables.
 for(const auto& s:kAreaSpeakers) require(std::string(s.name)!="June" && std::string(s.name)!="Eddie" && std::string(s.name)!="Rosa" && std::string(s.name)!="Theo","the b03 collisions are renamed (Fern, Marco, Selma, Kit)");
 for(const auto& s:kAreaSpeakersMore) require(std::string(s.name)!="Tess","the Market walk-up is Vera, not Tess (the chat speaker keeps Tess)");
 // --- Looks: valid, and distinct within each district. ---
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const auto look=walkupLook(i);
  require(look.r>=0.f && look.r<=1.f && look.g>=0.f && look.g<=1.f && look.b>=0.f && look.b<=1.f,"look body colour is in range");
  require(look.sr>=0.f && look.sr<=1.f && look.sg>=0.f && look.sg<=1.f && look.sb>=0.f && look.sb<=1.f,"look secondary colour is in range");
  require(look.hr>=0.f && look.hr<=1.f && look.hg>=0.f && look.hg<=1.f && look.hb>=0.f && look.hb<=1.f,"look hair colour is in range");
  require(look.height>=0.9f && look.height<=1.1f,"look height is in the roster range");
  const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
  const Model m=buildNpcModel(spot.x,spot.z,look,10);
  require(!m.parts.empty(),"every speaker builds a non-empty model");
  for(const auto& part:m.parts) {
   require(validMesh(part.mesh),"every speaker model part is a valid mesh");
   require(part.r>=0.f && part.r<=1.f && part.g>=0.f && part.g<=1.f && part.b>=0.f && part.b<=1.f,"every speaker model part colour is in range");
  }
  const auto bounds=modelBounds(m);
  require(bounds.minX>=spot.x-0.5f && bounds.maxX<=spot.x+0.5f && bounds.minZ>=spot.z-0.5f && bounds.maxZ<=spot.z+0.5f,"every speaker model stays within 0.5 of its spot (a compact figure, no runaway geometry)");
  require(bounds.maxY<=2.f,"every speaker model stays below the player marker height");
  std::size_t speakerVerts=0;
  for(const auto& part:m.parts) speakerVerts+=part.mesh.vertices.size();
  require(speakerVerts<=4000,"every speaker model fits the 4000-vertex NPC budget");
  require(npcFigureValid(m),"every speaker model passes fallback validation");
 }
 for(int i=0;i<kWalkupSpeakerCount;i++) for(int j=i+1;j<kWalkupSpeakerCount;j++) {
  if(walkupArea(i)!=walkupArea(j)) continue;
  const auto a=walkupLook(i),b=walkupLook(j);
  require(a.headwear!=b.headwear || a.front!=b.front || a.back!=b.back,"same-area speakers differ in the (headwear, front, back) silhouette triple");
 }
 { const auto bad=walkupLook(-1); require(bad.height==1.f && bad.headwear==NpcHeadwear::None,"walkupLook rejects a bad index with a default look"); }
 // --- Nearest speaker: spots, misses, NaN, tie-break, wrong area. ---
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
  require(nearestWalkupSpeaker(spot.area,spot.x,spot.z)==i,"standing at a spot finds that speaker");
 }
 require(nearestWalkupSpeaker(AreaId::Market,0.f,0.f)==-1,"an empty point finds no speaker");
 require(nearestWalkupSpeaker(AreaId::WorcesterCommon,std::numeric_limits<float>::quiet_NaN(),0.f)==-1,"a NaN position finds no speaker");
 require(nearestWalkupSpeaker(AreaId::Market,3.5f,-0.5f)==-1,"a speaker in another area is not found");
 { // Tie-break mirrors NpcRoster::nearestNpc (<=): the later entry wins.
  // Farah (-6,-2) is index 15, Gus (-3,-2) is index 16; the midpoint is equidistant.
  require(nearestWalkupSpeaker(AreaId::TechnocopiaResearch,-4.5f,-2.f)==16,"an exact tie goes to the later table entry, like roster talk");
 }
 // --- Transient rotation: cycles, per-speaker, bad indices inert. ---
 {
  WalkupState st;
  require(validWalkupState(st),"a fresh rotation state is valid");
  const char* first=walkupLine(0,0);
  require(std::string(st.talk(0))==first,"the first talk returns the first line");
  require(std::string(st.talk(0))==walkupLine(0,1),"the second talk returns the second line");
  require(std::string(st.talk(0))==walkupLine(0,2),"the third talk returns the third line");
  // Named NPC depth (2026-12-09): the return talk after the full
  // rotation cycles back to the first line and appends recognition.
  require(std::string(st.talk(0))==std::string(first)+" "+walkupRecognitionLine(0),"the fourth talk cycles back with recognition");
  require(std::string(st.talk(1))==walkupLine(1,0),"another speaker starts at its own first line");
  require(validWalkupState(st),"rotation stays valid after talks");
  require(std::string(st.talk(-1)).empty() && std::string(st.talk(38)).empty(),"talking to a bad index returns silence");
  require(std::string(st.talk(0))==walkupLine(0,1),"a bad-index talk mutates nothing");
  require(validWalkupState(st),"rotation stays valid after bad-index talks");
 }
 // --- Feel Alive D1: the liberation line fires once per session and
 // does not advance the rotation. ---
 {
  WalkupState st;
  require(std::string(st.talk(0,true))==walkupLiberatedLine(0),"the first liberated talk shows the liberation line");
  require(std::string(st.talk(0,true))==walkupLine(0,0),"the second liberated talk resumes the rotation at the first line");
  require(std::string(st.talk(0))==walkupLine(0,1),"the rotation advances normally after the liberation line");
  require(std::string(st.talk(1))==walkupLine(1,0),"another speaker starts its own rotation");
  require(std::string(st.talk(1,true))==walkupLiberatedLine(1),"the liberation line can fire after the rotation started");
  require(std::string(st.talk(1))==walkupLine(1,1),"the liberation line does not advance that rotation either");
  require(std::string(st.talk(-1,true)).empty() && std::string(st.talk(38,true)).empty(),"a bad-index liberated talk returns silence");
  require(std::string(st.talk(0))==walkupLine(0,2),"a bad-index liberated talk mutates nothing");
  require(validWalkupState(st),"rotation stays valid after liberation talks");
  WalkupState fresh;
  require(std::string(fresh.talk(0,true))==walkupLiberatedLine(0),"a fresh state re-arms the liberation line, like a Continue");
 }
 // --- Placement against the LIVE trigger code. ---
 {
  DistrictWorld w;
  HistoricalEasterEggs eggs;
  NpcChats chats;
  TurtleBoy turtle;
  WorcesterCommon common;
  MissRamenExterior missRamen;
  TotalityWall totalityWall;
  HurricaneBettysExterior bettys;
  for(int i=0;i<kWalkupSpeakerCount;i++) {
   const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
   w.enter(15); w.area=spot.area; w.walkers[0]={spot.x,spot.z};
   require(!w.nearPressureHouse(0) && !w.nearLedgerOffice(0) && !w.nearGlassGarden(0) && !w.nearPorkHouse(0),"no speaker stands in a boss trigger (1)");
   require(!w.nearBrothLab(0) && !w.nearTruffleHouse(0) && !w.nearGoldenRematch(0) && !w.nearRailPlatform(0),"no speaker stands in a boss trigger (2)");
   require(!w.nearLakeShallows(0) && !w.nearGeometryHall(0) && !w.nearMachineShop(0) && !w.nearElmPark(0),"no speaker stands in a boss trigger (3)");
   require(!w.nearOrchard(0) && !w.nearChimneyworks(0) && !w.nearBellTower(0) && !w.nearLanternHouse(0),"no speaker stands in a boss trigger (4)");
   require(!w.nearTradingFloor(0) && !w.nearLibraryStacks(0),"no speaker stands in a boss trigger (5)");
   require(!w.nearConvergenceCircle(0) && !w.nearUnionStation(0) && !w.nearMechanicsHall(0) && !w.nearBlackstoneCanal(0),"no speaker stands in a landmark trigger (1)");
   require(!w.nearBancroftTower(0) && !w.nearGreenHillPark(0) && !w.nearAntiquarianSociety(0),"no speaker stands in a landmark trigger (2)");
   require(!w.nearTechnocopiaEntrance(0) && !w.nearTechnocopiaExit(0) && !w.nearTechnocopiaElevator(0),"no speaker stands in a Technocopia door or elevator trigger");
   // The landmark structs carry no area check (routing guards them by
   // area), so the test mirrors the routing guards: coordinates from
   // another area cannot collide with a landmark.
   if(spot.area==AreaId::WorcesterCommon) require(!turtle.nearStatue(w.walkers,0) && !common.nearCommon(w.walkers,0),"no Common speaker stands in a Common landmark trigger");
   if(spot.area==AreaId::SouthbridgeStreet) require(!missRamen.nearDiner(w.walkers,0) && !totalityWall.nearWall(w.walkers,0) && !bettys.nearBettys(w.walkers,0),"no Southbridge speaker stands in a Southbridge landmark trigger");
   require(eggs.nearestEgg(spot.x,spot.z,spot.area)<0,"no speaker stands in an Easter egg trigger");
   require(!w.nearGate(0) && w.gateSide(0)==0,"no speaker stands in a gate trigger");
   require(chats.nearby(w,0,false)<0 && chats.nearby(w,0,true)<0,"no speaker stands in a chat spot (either romance state)");
   for(int r=0;r<kNpcCount;r++) {
    const auto& def=npcDef(static_cast<NpcId>(r));
    if(def.area!=spot.area) continue;
    require(d2(spot.x,spot.z,def.x,def.z)>4.f,"every speaker is more than 2.0 from every roster NPC in its area");
   }
   if(spot.area==AreaId::SouthbridgeStreet) for(const auto& def:kSouthbridgeNpcDefs) require(d2(spot.x,spot.z,def.x,def.z)>4.f,"every Southbridge speaker is more than 2.0 from every Southbridge local");
   for(int j=0;j<kWalkupSpeakerCount;j++) {
    if(j==i || walkupArea(j)!=spot.area) continue;
    const auto& other=kWalkupSpots[static_cast<std::size_t>(j)];
    require(d2(spot.x,spot.z,other.x,other.z)>4.f,"every speaker is more than 2.0 from every other speaker in its area");
   }
   if(spot.area==AreaId::Market) require(!(std::abs(spot.x)<2.95f && spot.z<-5.2f),"the Market speaker stands clear of the counter");
   const bool outdoor=spot.area!=AreaId::TechnocopiaLobby && spot.area!=AreaId::TechnocopiaResearch;
   if(outdoor) require(d2(spot.x,spot.z,-2.5f,-2.5f)>4.f,"every outdoor speaker is more than 2.0 from the pedestrian last-resort spawn");
  }
 }
 // --- Technocopia furniture clearance, against the live placement arrays. ---
 {
  auto boxClear=[&](const TechnocopiaPlacement& p,float x,float z) {
   const float dx=std::max(std::abs(x-p.x)-p.halfX,0.f),dz=std::max(std::abs(z-p.z)-p.halfZ,0.f);
   return std::sqrt(dx*dx+dz*dz)>=0.6f;
  };
  for(int i=0;i<kWalkupSpeakerCount;i++) {
   const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
   if(spot.area==AreaId::TechnocopiaLobby) {
    for(const auto& p:kTechnocopiaLobbyPlacements) require(boxClear(p,spot.x,spot.z),"every lobby speaker clears every lobby placement by 0.6");
    require(boxClear(kTechnocopiaBulletinPlacement,spot.x,spot.z),"every lobby speaker clears the bulletin board by 0.6");
   }
   if(spot.area==AreaId::TechnocopiaResearch) {
    for(const auto& p:kTechnocopiaFloor6Placements) require(boxClear(p,spot.x,spot.z),"every research speaker clears every bench and column by 0.6");
   }
  }
 }
 // --- Pedestrian keep-outs: speakers are talk spots pedestrians avoid. ---
 {
  for(int i=0;i<kWalkupSpeakerCount;i++) {
   const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
   const bool outdoor=spot.area!=AreaId::TechnocopiaLobby && spot.area!=AreaId::TechnocopiaResearch;
   if(outdoor) require(!pedestrianClear(spot.area,spot.x,spot.z),"a speaker spot is not pedestrian-clear");
  }
  for(int a=0;a<10;a++) {
   const auto area=static_cast<AreaId>(a);
   for(int day=1;day<=3;day++) {
    auto c=makePedestrianCrowd(area,day);
    require(validPedestrianCrowd(c),"crowds stay valid with the speaker keep-outs (all areas, days 1-3)");
   }
  }
  auto c=makePedestrianCrowd(AreaId::Market,1);
  for(int t=0;t<600;t++) {
   stepPedestrianCrowd(c);
   for(int p=0;p<c.count;p++) {
    const auto& ped=c.pedestrians[static_cast<std::size_t>(p)];
    require(pedestrianClear(c.area,ped.x,ped.z),"a walking crowd never enters a keep-out over 600 ticks");
    for(int i=0;i<kWalkupSpeakerCount;i++) {
     const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
     if(spot.area==c.area) require(d2(ped.x,ped.z,spot.x,spot.z)>=4.f,"a walking pedestrian stays at least 2.0 from every speaker");
    }
   }
  }
 }
 // --- Session routing: talk, rotation, prompts, presence. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,1);
  s.world.walkers[0]={3.5f,-0.5f}; // Ruth
  settle(s,1);
  require(s.walkupBranchIndex(0)==0,"Ruth is the branch speaker at her spot");
  require(s.walkupWinsForPlayer(0),"no higher branch claims the press at Ruth's spot");
  const auto guide=s.explorationGuideText(1);
  require(guide.find("Press Confirm to talk to Ruth.")!=std::string::npos,"the guide prompts the Ruth talk");
  press(s,0,1);
  require(s.ambientText==std::string("Ruth: ")+walkupLine(0,0),"the first press talks Ruth's first line");
  require(s.ambientTextTicks==ajitamaLoreDwellTicks(s.ambientText),"a walk-up line dwell follows its length (240 floor)");
  releaseTick(s,1); press(s,0,1);
  require(s.ambientText==std::string("Ruth: ")+walkupLine(0,1),"the second press rotates to the second line");
  releaseTick(s,1); press(s,0,1);
  require(s.ambientText==std::string("Ruth: ")+walkupLine(0,2)+"\n"+worcesterRemarkAt(AreaId::WorcesterCommon,0),"the third press rotates to the third line (with the Common's first lived-in remark)");
  releaseTick(s,1); press(s,0,1);
  require(s.ambientText==std::string("Ruth: ")+walkupLine(0,0)+" "+walkupRecognitionLine(0),"the fourth press cycles back with recognition");
  s.world.walkers[0]={0.f,0.f}; // the statue: far from every speaker
  require(s.walkupBranchIndex(0)<0,"no speaker is near the statue");
  require(s.explorationGuideText(1).find("talk to Ruth.")==std::string::npos,"the Ruth prompt clears when the player leaves");
 }
 // --- Two players, two speakers, presence mask, shared rotation. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,3);
  s.world.walkers[0]={3.5f,-0.5f}; // Ruth
  s.world.walkers[1]={-6.5f,3.5f}; // Marcus
  const auto guide=s.explorationGuideText(3);
  require(guide.find(playerLabel(0)+": Press Confirm to talk to Ruth.")!=std::string::npos,"player 0 gets the Ruth prompt");
  require(guide.find(playerLabel(1)+": Press Confirm to talk to Marcus.")!=std::string::npos,"player 1 gets the Marcus prompt");
  const auto solo=s.explorationGuideText(1);
  require(solo.find("talk to Marcus.")==std::string::npos,"an absent player's speaker shows no prompt");
  settle(s,3);
  press(s,0,3);
  require(s.ambientText==std::string("Ruth: ")+walkupLine(0,0),"player 0 talks Ruth's first line");
  releaseTick(s,3);
  s.world.walkers[1]={3.5f,-0.5f}; // player 1 joins Ruth
  press(s,1,3);
  require(s.ambientText==std::string("Ruth: ")+walkupLine(0,1),"rotation is per speaker, not per player: player 1 hears the second line");
 }
 // --- Priority: roster talk wins the lens during Silas's hours, Vera wins after. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Market,1);
  s.world.walkers[0]={5.5f,-1.5f}; // within 2 of Silas (5,0) and Vera (6,-3)
  s.clock.minuteOfDay=720; // 12:00, inside Silas's 10-16 window
  settle(s,1);
  press(s,0,1);
  require(s.ambientText.rfind("Silas (Recipe Broker):",0)==0,"roster talk wins the lens during the roster NPC's hours");
  require(s.explorationGuideText(1).find("talk to Vera.")==std::string::npos,"no Vera prompt while the roster branch wins");
  HEAP_SESSION(t);
  exploreIn(t,AreaId::Market,1);
  t.world.walkers[0]={5.5f,-1.5f};
  t.clock.minuteOfDay=1200; // 20:00, outside Silas's hours
  settle(t,1);
  press(t,0,1);
  require(t.ambientText.rfind("Vera:",0)==0,"the walk-up wins the same lens when the roster NPC is off schedule");
  require(t.explorationGuideText(1).find("Press Confirm to talk to Vera.")!=std::string::npos,"the Vera prompt shows when the roster NPC is off schedule");
 }
 // --- Priority: a boss trigger wins the lens over a speaker. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::WorcesterCommon,1);
  s.world.walkers[0]={4.25f,0.75f}; // within 2 of Ruth (3.5,-0.5) and Glassbeak (5,2)
  require(s.bossSpotAt(0)==BossId::Glassbeak,"the lens point is a Glassbeak spot");
  require(!s.walkupWinsForPlayer(0),"the boss branch claims the lens press");
  require(s.explorationGuideText(1).find("talk to Ruth.")==std::string::npos,"no Ruth prompt inside the boss lens");
  settle(s,1);
  press(s,0,1);
  require(!s.regionalActive() && s.shopVisit.active,"the first press steps inside the Glassbeak shop, not a talk");
  require(s.ambientText.rfind("Ruth:",0)!=0,"the entry press shows no Ruth line");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  settle(s,1);
  press(s,0,1);
  settle(s,1);
  press(s,0,1);
  require(s.regionalActive(),"ordering at the counter starts the Glassbeak fight, not a talk");
  require(s.ambientText.rfind("Ruth:",0)!=0,"the fight press shows no Ruth line");
 }
 // --- Priority: the walk-up wins over the Stuggle Brother; the control fires him. ---
 {
  // 14:00: the Stuggle Brother is on schedule (12:00-17:00, plus or
  // minus 30 minutes of day variation) and Ana and Ben are too
  // (12-18), so separation is by distance, not clock: Otis's spot is
  // 3.5 from the couple, outside roster range.
  HEAP_SESSION(s);
  exploreIn(s,AreaId::KelleySquare,3);
  s.clock.minuteOfDay=840;
  s.stuggle.present=true; s.stuggle.x=0.f; s.stuggle.z=0.f;
  s.world.walkers[0]={0.f,3.5f}; // Otis
  s.world.walkers[1]={1.f,0.f}; // within 2 of the Stuggle Brother
  settle(s,3);
  // Pin him on walker 1 with the waypoint under his feet: the
  // press-step wander then takes the arrival branch and cannot move
  // him out of range, so the Stuggle branch is provably live.
  s.stuggle.x=1.f; s.stuggle.z=0.f; s.stuggle.waypointX=1.f; s.stuggle.waypointZ=0.f;
  require(s.stuggle.present && s.stuggle.nearestPlayerDistance(s.world.walkers,3)<=2.f,"the Stuggle branch is live for the other player");
  require(s.walkupWinsForPlayer(0),"the walk-up wins the press even with the Stuggle Brother near another player");
  press(s,0,3);
  require(s.ambientText.rfind("Otis:",0)==0,"the speaker is the more specific interaction for this player's press");
  HEAP_SESSION(t);
  exploreIn(t,AreaId::KelleySquare,3);
  t.clock.minuteOfDay=840;
  t.stuggle.present=true; t.stuggle.x=0.f; t.stuggle.z=0.f;
  t.world.walkers[0]={2.5f,0.f}; // more than 2 from the couple (0,0), Otis, every trigger and chat spot
  t.world.walkers[1]={1.f,0.f};
  settle(t,3);
  t.stuggle.x=1.f; t.stuggle.z=0.f; t.stuggle.waypointX=1.f; t.stuggle.waypointZ=0.f;
  require(!t.walkupWinsForPlayer(0),"no walk-up wins away from every speaker");
  require(t.stuggle.present && t.stuggle.nearestPlayerDistance(t.world.walkers,3)<=2.f,"the Stuggle Brother is in range for the control press");
  // The settle steps fired the vibe check; clear its state so the
  // press result proves the Stuggle branch itself fired.
  t.ambientText.clear(); t.ambientTextTicks=0;
  t.stuggle.encounterActive=false; t.stuggle.currentDialogue=-1;
  press(t,0,3);
  require(t.ambientText.rfind("STUGGLE BROTHER:",0)==0,"the control press reaches the Stuggle Brother instead");
 }
 // --- The chat clause: a chat spot claims the press over any walk-up. ---
 // The only chat/walk-up lens in the game (Ruth/Bram in the Common) is
 // fully covered by higher branches (the Turtle plaque egg and the
 // Glassbeak trigger), so no live press can reach the chat-vs-walk-up
 // decision; the predicate itself is pinned at a clean chat spot.
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::SouthbridgeStreet,1);
  s.clock.minuteOfDay=1200; // 20:00: Tomas (11-14) and Rosa (10-18) off schedule; Eddie (12-20) is 1.41 away but locals route after chats
  s.world.walkers[0]={3.f,2.f}; // Bram's spot
  require(s.chatBranchId(0)==4,"Bram's spot resolves to the Bram chat");
  require(!s.interactClaimedAboveChats(0),"no higher branch claims Bram's spot");
  require(s.interactClaimedAboveWalkups(0),"the chat clause claims the press above the walk-up branch");
  require(!s.walkupWinsForPlayer(0),"no walk-up wins at a chat spot");
  settle(s,1);
  press(s,0,1);
  require(s.chats.active(),"the press opens the chat");
 }
 // --- Feel Alive D1: Session routes. First visit vs revisit through
 // the real routing branch, with pre-set defeated flags (the
 // established convention for state-derived text; boss-defeat
 // reachability is proven by the fight suites). ---
 {
  // Canal: Irene shows her rotation until both Canal bosses fall.
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal,1);
  s.world.walkers[0]={2.f,-3.5f}; // Irene
  settle(s,1);
  require(s.walkupBranchIndex(0)==36,"Irene is the branch speaker at her spot");
  require(s.walkupWinsForPlayer(0),"no higher branch claims the press at Irene's spot");
  press(s,0,1);
  require(s.ambientText==std::string("Irene: ")+walkupLine(36,0),"the first visit shows Irene's first rotation line");
  releaseTick(s,1);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  press(s,0,1);
  require(s.ambientText==std::string("Irene: ")+walkupLine(36,1),"one defeated boss does not liberate the Canal");
  releaseTick(s,1);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].defeated=true;
  press(s,0,1);
  require(s.ambientText==std::string("Irene: ")+walkupLiberatedLine(36),"the revisit after both defeats shows the liberation line");
  releaseTick(s,1); press(s,0,1);
  require(s.ambientText==std::string("Irene: ")+walkupLine(36,2)+"\n"+worcesterRemarkAt(AreaId::Canal,0),"the next talk resumes the rotation (third counted talk carries the Canal's first remark; the liberation talk is not counted)");
 }
 {
  // Market: Vera shows her rotation until the opening victory.
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Market,1);
  s.clock.minuteOfDay=1200; // 20:00, outside Silas's hours
  s.progress.openingVictory=false;
  s.world.walkers[0]={6.f,-3.f}; // Vera
  settle(s,1);
  require(s.walkupBranchIndex(0)==35,"Vera is the branch speaker at her spot");
  require(s.walkupWinsForPlayer(0),"no higher branch claims the press at Vera's spot");
  press(s,0,1);
  require(s.ambientText==std::string("Vera: ")+walkupLine(35,0),"the first visit shows Vera's first rotation line");
  releaseTick(s,1);
  s.progress.openingVictory=true;
  press(s,0,1);
  require(s.ambientText==std::string("Vera: ")+walkupLiberatedLine(35),"the revisit after the opening victory shows the liberation line");
  releaseTick(s,1); press(s,0,1);
  require(s.ambientText==std::string("Vera: ")+walkupLine(35,1),"the next talk resumes the rotation");
 }
 {
  // Technocopia lobby: Sam shows his rotation until the controller is fixed.
  HEAP_SESSION(s);
  exploreIn(s,AreaId::TechnocopiaLobby,1);
  s.technocopia.ramenExeStage=0;
  s.world.walkers[0]={0.f,-1.5f}; // Sam
  settle(s,1);
  require(s.walkupBranchIndex(0)==12,"Sam is the branch speaker at his spot");
  require(s.walkupWinsForPlayer(0),"no higher branch claims the press at Sam's spot");
  press(s,0,1);
  require(s.ambientText==std::string("Sam: ")+walkupLine(12,0),"the first visit shows Sam's first rotation line");
  releaseTick(s,1);
  s.technocopia.ramenExeStage=3;
  press(s,0,1);
  require(s.ambientText==std::string("Sam: ")+walkupLiberatedLine(12),"the revisit after the repair shows the liberation line");
  releaseTick(s,1); press(s,0,1);
  require(s.ambientText==std::string("Sam: ")+walkupLine(12,1),"the next talk resumes the rotation");
 }
 std::cout<<"walkup_speakers checks="<<checks<<" PASS\n";
 return 0;
}

// Batch H fix tests (finishability drive, Boss rulings 2026-11-21):
// H-F1 journal reward gating, D7-4 unvisited gate names, H-F2 plaque
// discovery gating, H-F3 winter between-moments generalization, H-F4
// full Geno title composed from the roster, H-F7 site-line discovery
// gating, H-F8 landmark-list cut, H-F9 Southbridge Vance clause cut,
// H-F11 winter hunger-block note, H-FH-1 tutorial re-offer, H-L1 defeat
// errand clause, H-F13 counter-Leave surface trace, and the H-R1
// rumor-deferral check (no surface offers a rumor prompt). No save,
// JNI, combat, or canon change. H-F6 (gold map marker visited gate)
// is renderer-only; it is pinned by a code-level grep in the gate log,
// not here. The H-FH-L1 leveling chain (errand 50 + first Chintan cook
// 25 + first Mabel service 25 = 100 XP = level 2) is pinned host-side
// by tests/errand_xp_tests.cpp and is not re-driven here.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/quest_views.h"
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#include "gameplay/worcester_npcs.h"
// Session is 16680 bytes; heap-allocate every test Session (C9-2).
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static bool has(const std::string& s,const std::string& f) { return s.find(f)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& f) { return s.find(f)==std::string::npos; }
static Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
struct Bundle {
 QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world;
 BossProgress bosses; CampaignProgress progress; std::array<PlayerLoadout,12> loadouts;
 QuestDerivationInputs inputs() { return QuestDerivationInputs{log,narrative,hospital,fortune,winter,world}; }
 QuestJournalContext ctx() { return QuestJournalContext{inputs(),&bosses,&progress,&loadouts}; }
 std::string journal() { return questJournalText(ctx()); }
};
// worldText with every flag at its default, the discovery mask 0 (fails
// closed), and the plaque mask supplied: 13 flags, eggsFound, 13 flags,
// mask. (The exploration_guide_tests guideWithMask pattern.)
static std::string guide(AreaId area,unsigned visited,unsigned eggs=0) {
 DistrictWorld w; w.enter(15); w.area=area; w.visited=visited;
 return worldText(w,15,
  false,false,false,false,false,false,false,false,false,false,false,false,false,
  eggs,
  false,false,false,false,false,false,false,false,false,false,false,false,false,
  0);
}
static unsigned areaBit(AreaId a) { return 1u<<static_cast<unsigned>(a); }
static unsigned bossBit(BossId id) { return 1u<<static_cast<unsigned>(id); }
static DistrictWorld canal(int serial=1) { DistrictWorld w; w.exploring=true; w.area=AreaId::Canal; w.visited=3; w.visits[1]=serial; w.walkers[0]={-3.f,2.4f}; w.refresh(); return w; }
static void observeWinter(WinterRomance& r,const DistrictWorld& world) {
 require(r.open(world,1),"winter: nearby eligible moment opens via existing Narrative");
 for(int t=0;t<kCounterMinTicks;t++) r.step(idle(),1,world);
 auto in=idle(); in[0].interact=true; r.step(in,1,world);
 require(!r.progress.active && validWinter(r),"winter: existing acknowledgement closes valid modular moment");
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
static void startOpening(Session& s,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
}
static void loseFight(Session& s) {
 for(int i=0;i<4;i++) if(s.arena.players[i].present) s.arena.players[i].health=0;
 auto in=idle();
 for(int t=0;t<15 && !s.genoScene.active;t++) s.step(in,1);
 for(int t=0;t<390;t++) s.step(in,1);
 auto confirm=in; confirm[0].interact=true; s.step(confirm,1); s.step(in,1);
}
static const char* kGenoTitle="Tenka Manmen no Hasha · Ajitama Musō no Shinsen";
int main() {
 // --- H-F1: ungranted parts do not render; a branch quest shows no
 // reward before its choice, the chosen option's reward after it. ---
 { Bundle b; b.log.stages[6]=2; // quest 6 active, no choice recorded
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(6),questStageView(6,in),b.ctx()).empty(),"H-F1: an active branch quest shows no reward before its choice");
   require(lacks(b.journal(),"Clear Table Shoyu"),"H-F1: the journal shows no Clear Table Shoyu before the quest 6 choice"); }
 { Bundle b; b.log.stages[6]=2; b.log.choices[6]=1; // option 1: Clear Table Shoyu
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(6),questStageView(6,in),b.ctx())=="Reward: Clear Table Shoyu (pending)","H-F1: after the choice the chosen option's reward shows, pending");
   require(has(b.journal(),"Clear Table Shoyu (pending)"),"H-F1: the journal shows the chosen reward pending"); }
 { Bundle b; b.log.stages[6]=2; b.log.choices[6]=1;
   b.progress.owned[0]|=1u<<static_cast<unsigned>(Soy::Dialectic);
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(6),questStageView(6,in),b.ctx())=="Reward: Clear Table Shoyu (granted)","H-F1: an owned soy reads granted, not pending"); }
 { Bundle b; b.log.stages[6]=3; b.log.endings[6]=1; b.log.choices[6]=1; // completed, chosen
   const QuestDerivationInputs in=b.inputs();
   require(has(questRewardDisplay(*questRecord(6),questStageView(6,in),b.ctx()),"Clear Table Shoyu (pending)"),"H-F1: a completed branch quest still shows its chosen reward"); }
 { Bundle b; b.log.stages[8]=2; // quest 8 active, no choice recorded
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(8),questStageView(8,in),b.ctx()).empty(),"H-F1: an active quest 8 shows no prospective record reward");
   require(lacks(b.journal(),"Artisan Ramen Bowl"),"H-F1: the journal shows no Artisan Bowl for an active unchosen quest 8"); }
 { Bundle b; b.log.stages[8]=3; b.log.endings[8]=1; b.log.choices[8]=0; // unchosen completion: fallback unchanged
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(8),questStageView(8,in),b.ctx())=="Reward: Supplier's Shoyu (pending), Artisan Ramen Bowl (pending), Black Garlic Mayu ingredient (pending)","H-F1: an unchosen quest 8 completion still falls back to the record reward"); }
 { Bundle b; b.log.stages[0]=3; b.log.endings[0]=1; b.log.choices[0]=1; // quest 0 completed: granted achievement keeps showing
   require(has(b.journal(),"Solo Bowl"),"H-F1: a completed quest 0 still shows its granted Solo Bowl achievement"); }
 { Bundle b; b.log.stages[0]=1; // quest 0 discovered, non-branch: the determined reward shows pending (C8)
   const QuestDerivationInputs in=b.inputs();
   require(questRewardDisplay(*questRecord(0),questStageView(0,in),b.ctx())=="Reward: Solo Bowl achievement (pending)","H-F1: a discovered non-branch quest shows its determined reward pending"); }
 { Bundle b; b.log.stages[2]=3; b.log.endings[2]=1; b.log.choices[2]=1; // journal depth 3: production mirrors grant quests 2/3 achievements, so reward lines show
   require(has(b.journal(),"Reward: Quiet Kindness achievement (pending)"),"H-F1: quest 2 shows its determined reward");
   Bundle c; c.log.stages[3]=3; c.log.endings[3]=1; c.log.choices[3]=1;
   require(has(c.journal(),"Reward: Warmth for Two achievement (pending)"),"H-F1: quest 3 shows its determined reward"); }
 // --- D7-4: guide gate lines name "???" for unvisited destinations,
 // the direction is always named. ---
 { const auto g=guide(AreaId::Market,areaBit(AreaId::Market));
   require(has(g,"West gate (left, stone arch): ???.\n"),"D7-4: the unvisited west gate names ???");
   require(has(g,"East gate (right, stone arch): ???.\n"),"D7-4: the unvisited east gate names ???");
   require(lacks(g,"West gate (left, stone arch): Portland Street"),"D7-4: the unvisited west gate never names its destination");
   require(lacks(g,"East gate (right, stone arch): Canal"),"D7-4: the unvisited east gate never names its destination");
   const auto visited=guide(AreaId::Market,areaBit(AreaId::Market)|areaBit(AreaId::PortlandStreet)|areaBit(AreaId::Canal));
   require(has(visited,"West gate (left, stone arch): Portland Street - Union Station link, Technocopia.\n"),"D7-4: a visited destination is named");
   require(has(visited,"East gate (right, stone arch): Canal District - Green / Harding link.\n"),"D7-4: a visited east destination is named");
   const auto south=guide(AreaId::PortlandStreet,areaBit(AreaId::PortlandStreet));
   require(has(south,"South gate (bottom, stone arch): ??? via Green Street and Franklin Street.\n"),"D7-4: the unvisited south gate names ??? but keeps its street");
   require(lacks(south,"South gate (bottom, stone arch): Southbridge Street"),"D7-4: the unvisited south gate never names its destination");
   const auto southVisited=guide(AreaId::PortlandStreet,areaBit(AreaId::PortlandStreet)|areaBit(AreaId::SouthbridgeStreet));
   require(has(southVisited,"South gate (bottom, stone arch): Southbridge Street - Miss Ramen and Hurricane Betty's via Green Street and Franklin Street.\n"),"D7-4: a visited south destination is named with its street"); }
 // --- H-F8: the landmark list is cut from the guide; the schematic
 // sentence stays. ---
 { const auto g=guide(AreaId::Market,areaBit(AreaId::Market));
   require(lacks(g,"Landmarks:"),"H-F8: the guide carries no landmark list");
   for(const auto& lm:kWorldLandmarks) require(lacks(g,lm.name),"H-F8: no landmark name appears in the guide");
   require(has(g,"Hand-authored schematic:"),"H-F8: the hand-authored schematic sentence stays"); }
 // --- H-F2: plaque fact lines gate on the corresponding discovery;
 // until then the guide shows only a generic marker line. ---
 { const auto none=guide(AreaId::Market,areaBit(AreaId::Market),0);
   require(has(none,"Smiley plaque (center): a marker stands here. Press Confirm to read it.\n"),"H-F2: the undiscovered smiley plaque shows only the generic marker line");
   require(has(none,"Valentine plaque (east): a marker stands here. Press Confirm to read it.\n"),"H-F2: the undiscovered valentine plaque shows only the generic marker line");
   require(lacks(none,"Harvey Ball") && lacks(none,"1963"),"H-F2: the smiley fact stays hidden until discovered");
   require(lacks(none,"valentine") || has(none,"Valentine plaque (east): a marker stands here."),"H-F2: the valentine fact stays hidden until discovered");
   const auto both=guide(AreaId::Market,areaBit(AreaId::Market),3u);
   require(has(both,"Plaques: the smiley and the valentine are in the field guide.\n"),"H-F2: discovered plaques point at the field guide, not the fact");
   require(lacks(both,"Harvey Ball"),"H-F2: the discovered smiley fact is not repeated in the guide");
   const auto canalNone=guide(AreaId::Canal,areaBit(AreaId::Canal)|areaBit(AreaId::Market),0);
   require(has(canalNone,"Blackstone Canal marker: a marker stands here. Press Confirm to read it.\n"),"H-F2: the undiscovered canal marker shows only the generic marker line");
   require(lacks(canalNone,"45 miles") && lacks(canalNone,"49 locks"),"H-F2: the canal facts stay hidden until discovered");
   const auto canalFound=guide(AreaId::Canal,areaBit(AreaId::Canal)|areaBit(AreaId::Market),32u);
   require(has(canalFound,"Plaques: the canal marker is in the field guide.\n"),"H-F2: the discovered canal marker points at the field guide"); }
 // --- H-F9: the Southbridge branch drops the Vance-kitchen clause and
 // keeps the four names as presence facts. ---
 { const auto g=guide(AreaId::SouthbridgeStreet,areaBit(AreaId::SouthbridgeStreet)|areaBit(AreaId::Market));
   require(has(g,"June cooks at Miss Ramen, Rosa and Tomas are here, Eddie holds court at Betty's."),"H-F9: the Southbridge line keeps the four names as presence facts");
   require(lacks(g,"Vance"),"H-F9: the Vance-kitchen clause is gone"); }
 // --- H-F3: the winter between-moments line names only the season
 // condition, never the adoption or the epilogue. ---
 { WinterRomance r; for(int serial=1;serial<=4;serial++) r.arrive(serial); // visits 4: Spring, stage 0, first arc
   const auto text=winterText(r,canal(4),1);
   require(has(text,"Return in Winter for the next moment."),"H-F3: the first-arc between-moments line names the season condition");
   require(lacks(text,"adoption") && lacks(text,"epilogue"),"H-F3: the first-arc line names no adoption and no epilogue");
   // Drive the first arc to completion, then check the Year Two line.
   WinterRomance y; auto world=canal();
   y.arrive(1); if(y.eligible()) observeWinter(y,world);
   for(int serial=2;serial<=13;serial++) {
    world=canal(serial); y.arrive(serial);
    const int before=y.progress.stage;
    if(y.eligible()) observeWinter(y,world); else require(!y.open(world,1),"H-F3: wrong season blocks a Year Two-arc moment");
    require(y.progress.stage<=before+1 && validWinter(y),"H-F3: one gradual moment maximum per distinct visit");
   }
   require(y.progress.complete(),"H-F3: the first arc completes on the drive");
   y.arrive(14); // Winter: Year Two needs Summer
   const auto yearTwo=winterText(y,canal(14),1);
   require(has(yearTwo,"Return in Summer for the next Year Two moment."),"H-F3: the Year Two between-moments line names the season condition");
   require(lacks(yearTwo,"adoption") && lacks(yearTwo,"epilogue"),"H-F3: the Year Two line names no adoption and no epilogue"); }
 // --- H-F11: when feeding is unavailable (Pip full), the winter modal
 // says so; the trust arithmetic is untouched. ---
 { WinterRomance r; auto world=canal();
   r.arrive(1); if(r.eligible()) observeWinter(r,world);
   for(int serial=2;serial<=3;serial++) { world=canal(serial); r.arrive(serial); if(r.eligible()) observeWinter(r,world); }
   require(r.progress.stage==3,"H-F11: the drive reaches stage 3");
   r.stray.hunger=10; // feed returns Full below 20
   require(has(winterText(r,canal(3),1),"Pip is full for now, so feeding adds no trust."),"H-F11: a full Pip shows the hunger-block note");
   r.stray.hunger=50;
   require(lacks(winterText(r,canal(3),1),"Pip is full for now"),"H-F11: a hungry Pip shows no hunger-block note");
   WinterRomance early; for(int serial=1;serial<=4;serial++) early.arrive(serial); early.stray.hunger=10; // stage 0, out of season
   require(lacks(winterText(early,canal(4),1),"Pip is full for now"),"H-F11: the note appears only once the household stage is reached"); }
 // --- H-F7: site lines gate on discovery; an undiscovered boss door
 // returns no line at all, the rematch door only while available. ---
 { for(const auto& site:kSites) {
   if(site.boss==BossId::Count) {
    require(siteLineAt(site.area,site.x,site.z)!=nullptr && std::string(siteLineAt(site.area,site.x,site.z))==site.line,"H-F7: a venue or landmark door answers ungated");
   } else if(site.boss==BossId::GoldenChicken) {
    require(siteLineAt(site.area,site.x,site.z)==nullptr,"H-F7: the rematch door is silent while the rematch is unavailable");
    require(siteLineAt(site.area,site.x,site.z,0,true)!=nullptr && std::string(siteLineAt(site.area,site.x,site.z,0,true))==site.line,"H-F7: the rematch door answers while the rematch is available");
   } else {
    require(siteLineAt(site.area,site.x,site.z)==nullptr,"H-F7: an undiscovered boss door returns no line at all");
    const char* found=siteLineAt(site.area,site.x,site.z,bossBit(site.boss));
    require(found!=nullptr && std::string(found)==site.line,"H-F7: a discovered boss door names its boss");
   }
  }
  DistrictWorld canalW; canalW.area=AreaId::Canal; canalW.exploring=true;
  canalW.walkers[0]={kPressureHouseX,kPressureHouseZ};
  require(canalW.siteLine(0)==nullptr,"H-F7: the wrapper fails closed with no mask");
  const char* pressure=canalW.siteLine(0,bossBit(BossId::KettleWarden));
  require(pressure!=nullptr && has(pressure,"Kettle Warden"),"H-F7: the wrapper names the boss with the mask");
  require(canalW.siteLine(12)==nullptr,"H-F7: the wrapper answers null for an out-of-range slot"); }
 // --- H-F4: every Geno header carries the full title, composed from
 // the roster def; no "GENO'S" display string survives. ---
 { require(genoTitledName()=="Chef Geno ("+std::string(kGenoTitle)+")","H-F4: the titled name composes from the roster def");
   require(genoSceneHeader(false)=="Chef Geno ("+std::string(kGenoTitle)+"): Lesson","H-F4: the lesson header carries the full title");
   require(genoSceneHeader(true)=="Chef Geno ("+std::string(kGenoTitle)+"): Domain","H-F4: the domain header carries the full title");
   require(has(genoPausedLine(),kGenoTitle) && has(genoPausedLine(),"Controls are paused."),"H-F4: the paused line carries the full title");
   require(lacks(genoSceneHeader(false),"GENO'S") && lacks(genoSceneHeader(true),"GENO'S"),"H-F4: no GENO'S display string survives in the headers");
   HEAP_SESSION(s);
   exploreIn(s,AreaId::Market,15);
   s.ambientText="GENO: Listen."; s.ambientTextTicks=240;
   s.genoScene.active=true; s.genoScene.ticks=0; s.genoScene.armed=false;
   require(speakableTextAllSurfaces(s,15)=="Chef Geno ("+std::string(kGenoTitle)+"): Lesson\nGENO: Listen.\nListen to Chef Geno ("+std::string(kGenoTitle)+"). Controls are paused.","H-F4: the lesson speaks with the full title throughout"); }
 // --- H-FH-1: the tutorial offer is re-offered on every arrival page
 // until the opening fight starts, and never after. ---
 { HEAP_SESSION(s);
   s.opening=MarketOpening::newGame();
   require(s.tutorialOfferDue(),"H-FH-1: the offer is due on arrival page 0");
   s.opening.arrivalPage=1;
   require(s.tutorialOfferDue(),"H-FH-1: the offer is re-offered on arrival page 1");
   s.opening.arrivalPage=2;
   require(s.tutorialOfferDue(),"H-FH-1: the offer is re-offered on arrival page 2");
   s.opening.stage=OpeningStage::Fight;
   require(!s.tutorialOfferDue(),"H-FH-1: the offer ends when the opening fight starts");
   s.opening=MarketOpening::newGame(); s.tutorial.decided=true;
   require(!s.tutorialOfferDue(),"H-FH-1: an answered offer is not re-offered"); }
 // --- H-L1: the defeat guidance names the Miss Ramen errand path. ---
 { HEAP_SESSION(s);
   s.openingDefeatGuidance();
   require(has(s.ambientText,"The errand, your first cook and serving Mabel pay 100 XP, enough for Level 2."),"H-L1/F4: the defeat line names the full Level 2 path, not the errand alone"); }
 { HEAP_SESSION(s); // second defeat, errand done (F4): the lesson names no route back
   s.missInterior.sequenceComplete=true;
   s.openingDefeatGuidance();
   require(lacks(s.ambientText,"The errand, your first cook"),"H-L1/F4: the second-defeat lesson does not re-send the party to Miss Ramen once the errand is done");
   s.levels[0].xp=50; s.openingDefeatGuidance();
   require(has(s.ambientText,"The errand paid 50 XP. Your first cook and serving Mabel pay the other 50, enough for Level 2."),"H-L1/F4: mid-path (errand paid, still Level 1) the lesson names the remaining 50 XP");
   require(has(s.ambientText,"That chicken can wait. The errand is done."),"H-L1/F4: the second-defeat lesson names the done errand"); }
 // --- H-F13: counter-Leave surface trace. After Leave from the
 // post-victory counter (not exploring), the guide names the Explore
 // action and Explore re-enters the world: no trap. After a defeat,
 // Leave re-enters exploration automatically. ---
 { HEAP_SESSION(s); // post-victory screen: fight won, world not entered
   s.opening.stage=OpeningStage::Fight;
   s.progress.beginRun(RunKind::Opening);
   s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
   s.meal.beginFight();
   s.progress.result=RunResult::Victory; s.progress.openingVictory=true;
   require(!s.world.exploring,"H-F13: the post-victory screen is not exploring");
   require(s.openCounter(),"H-F13: the counter opens from the post-victory screen");
   require(s.meal.counterOpen,"H-F13: the counter is open");
   s.meal.diners[0].cursor=kActionLeave;
   for(int t=0;t<25;t++) s.step(idle(),1);
   auto leave=idle(); leave[0].interact=true; s.step(leave,1);
   for(int t=0;t<60;t++) s.step(idle(),1);
   require(!s.meal.counterOpen,"H-F13: Leave closes the counter");
   require(!s.world.exploring,"H-F13: Leave leaves the player outside the world");
   const auto surface=s.explorationGuideText(1);
   require(has(surface,"EXPLORE DISTRICT"),"H-F13: the post-Leave surface names the Explore action");
   require(s.beginExploration(1),"H-F13: Explore is available after Leave");
   require(s.world.exploring,"H-F13: Explore re-enters the world");
   require(has(s.explorationGuideText(1),"Worcester Public Market"),"H-F13: the guide returns after Explore"); }
 { HEAP_SESSION(s); // defeat leg: Leave re-enters exploration by itself
   startOpening(s); loseFight(s);
   require(s.progress.result==RunResult::Defeat,"H-F13: the opening fight is lost");
   require(s.openCounter(),"H-F13: the counter opens after the defeat cutscene");
   s.meal.diners[0].cursor=kActionLeave;
   for(int t=0;t<25;t++) s.step(idle(),1);
   auto leave=idle(); leave[0].interact=true; s.step(leave,1);
   for(int t=0;t<60;t++) s.step(idle(),1);
   require(!s.meal.counterOpen,"H-F13: Leave closes the counter after a defeat");
   for(int t=0;t<30 && !s.world.exploring;t++) s.step(idle(),1);
   require(s.world.exploring,"H-F13: Leave after a defeat re-enters exploration automatically"); }
 // --- H-R1 rumor deferral: no surface offers a rumor prompt. ---
 { for(int a=0;a<10;a++) {
    const auto area=static_cast<AreaId>(a);
    const auto g=guide(area,0x3FFu);
    require(lacks(g,"rumor") && lacks(g,"Rumor"),"H-R1: no guide offers a rumor prompt");
   }
   Bundle b; for(int q=0;q<kQuestCount;q++) b.log.stages[static_cast<std::size_t>(q)]=1;
   require(lacks(b.journal(),"rumor") && lacks(b.journal(),"Rumor"),"H-R1: no journal entry offers a rumor prompt"); }
 std::cout<<"h_batch checks="<<checks<<" PASS\n";
}

// The Pressure Suit (player gear, 2026-12-14): the first wearable gear
// slot. Pinned here: the table and the gauge, placement against the LIVE
// guide and Confirm routing (Marguerite on floor 6, three scraps in three
// districts, day and night, dry and rain, bosses alive and defeated),
// earning the suit through real presses (scraps, the talk, the sewing,
// the pressure test with a miss and three holds), the build effect in the
// arena and the Bowl Builder (stun down, health up, the boss untouched),
// taking it off and on, a late player getting their own, the test ending
// on leaving the floor, and the RTGEAR 1 record: round trip, corrupt and
// non-canonical rejection, and OLD SAVES: a save from before the suit
// (no RTGEAR, no "gear" key) loads with nothing found and nothing owned.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/save_slots.h"
#include "gameplay/save_separation.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.setCompleteGameMode(true);
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void press(Session& s,unsigned player,unsigned presence) { auto go=idle(); go[player].interact=true; s.step(go,presence); }
static void releaseTick(Session& s,unsigned presence) { s.step(idle(),presence); }
static void place(Session& s,unsigned p,float x,float z) { s.world.walkers[p]={x,z}; }
static void tap(Session& s,unsigned p,unsigned presence) { press(s,p,presence); releaseTick(s,presence); }
static bool contains(const std::string& h,const std::string& n) { return h.find(n)!=std::string::npos; }
static void atBench(Session& s,unsigned p,unsigned presence) {
 s.world.area=AreaId::TechnocopiaResearch;
 place(s,p,kGearMargueriteX,kGearMargueriteZ); releaseTick(s,presence); releaseTick(s,presence);
}
static void pickScrap(Session& s,int g,unsigned presence) {
 const auto& sc=kGearScraps[static_cast<std::size_t>(g)];
 s.world.area=sc.area; place(s,0,sc.x,sc.z); releaseTick(s,presence); releaseTick(s,presence);
 tap(s,0,presence);
}
// Waits (real ticks) until the needle is in the band, then presses.
static void holdInGreen(Session& s,unsigned p,unsigned presence) {
 for(int t=0;t<kGearGaugePeriod*2 && !s.gearTest.inBand();t++) releaseTick(s,presence);
 require(s.gearTest.inBand(),"the needle reaches the green within two sweeps");
 tap(s,p,presence);
}
static void outOfGreenPress(Session& s,unsigned p,unsigned presence) {
 for(int t=0;t<kGearGaugePeriod*2 && s.gearTest.inBand();t++) releaseTick(s,presence);
 // The press itself takes one more tick before it lands: step until the
 // needle will still be out of the band after one tick.
 for(int t=0;t<kGearGaugePeriod*2;t++) {
  GearTest probe=s.gearTest; probe.tick();
  if(!probe.inBand() && !s.gearTest.inBand()) break;
  releaseTick(s,presence);
 }
 tap(s,p,presence);
}
int main() {
 // --- The table and the gauge. ---
 require(validPressureSuit(),"the suit table is valid (bands in range and wide enough, one scrap per district)");
 require(!gearOpen(17) && gearOpen(18) && gearOpen(22) && !gearOpen(23),"Marguerite is in 6 to 11 PM");
 require(gearNeedle(0)==0 && gearNeedle(kGearGaugePeriod/2)==100 && gearNeedle(kGearGaugePeriod)==0,"the needle sweeps 0 to 100 and back");
 for(const auto& b:kGearBands) {
  int inside=0; for(int t=0;t<kGearGaugePeriod;t++) { const int n=gearNeedle(t); if(n>=b.lo && n<=b.hi) inside++; }
  require(inside>=24,"each band is lit for at least 0.4 s per sweep (two crossings)");
 }
 {
  GearTest t; t.start();
  require(gearGaugeText(t).size()==23 && gearGaugeText(t).front()=='[' && contains(gearGaugeText(t),"="),"the text gauge is 21 cells with the green band shown");
 }
 for(const auto& sc:kGearScraps) {
  require(sc.area!=AreaId::TechnocopiaResearch && sc.area!=AreaId::TechnocopiaLobby,"scraps lie outdoors");
  for(const auto& c:kPropColliders) if(c.area==sc.area) { const float dx=sc.x-c.x,dz=sc.z-c.z; require(dx*dx+dz*dz>(c.r+0.6f)*(c.r+0.6f),"a scrap stands clear of prop colliders: "+std::string(sc.id)); }
  for(const auto& t:kRecipeTraces) if(t.area==sc.area) { const float dx=sc.x-t.x,dz=sc.z-t.z; require(dx*dx+dz*dz>kRecipeTraceRadius2+kGearScrapReach2,"a scrap stands clear of a recipe trace: "+std::string(sc.id)); }
  for(const auto& v:kPantryVendors) if(v.area==sc.area) { const float dx=sc.x-v.x,dz=sc.z-v.z; require(dx*dx+dz*dz>kPantryTalkRadius2+kGearScrapReach2,"a scrap stands clear of a pantry cart: "+std::string(sc.id)); }
  for(const auto& st:kStormDistrictSpots) if(st.area==sc.area) { const float dx=sc.x-st.x,dz=sc.z-st.z; require(dx*dx+dz*dz>kStormDropRadius*kStormDropRadius+kGearScrapReach2,"a scrap stands clear of the storm drop: "+std::string(sc.id)); }
 }
 for(const auto& c:kPropColliders) if(c.area==AreaId::TechnocopiaResearch) {
  const float dx=kGearMargueriteX-c.x,dz=kGearMargueriteZ-c.z; require(dx*dx+dz*dz>(c.r+0.9f)*(c.r+0.9f),"Marguerite's spot stands clear of floor 6 colliders");
 }
 {
  const std::string all=std::string(kGearMeetText)+kGearSewText+kGearPassedText+kGearClosedText;
  require(contains(all,"1940") && contains(all,"football bladder") && contains(all,"girdle") && contains(all,"2,800"),"Marguerite tells the verified history (1940 bladder in a girdle, 2,800 pieces)");
  require(contains(all,"can't make the fight easier"),"the suit builds the player up; the fight stays as hard");
 }
 // --- Placement against the live routing. ---
 for(int variant=0;variant<8;variant++) {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::TechnocopiaResearch,1);
  if(variant&1) for(auto& b:s.bossProgress.bosses) b.defeated=true;
  if(variant&2) { s.weather.phase=WeatherPhase::Rain; s.weather.phaseTicks=0; }
  s.clock.minuteOfDay=(variant&4)?20*60:12*60;
  const std::string v=" (variant "+std::to_string(variant)+")";
  atBench(s,0,1);
  require(std::fabs(s.world.walkers[0].x-kGearMargueriteX)<0.05f && std::fabs(s.world.walkers[0].z-kGearMargueriteZ)<0.05f,"Marguerite's spot is open floor"+v);
  require(!s.world.nearGate(0),"Marguerite's spot is clear of the elevator and gates"+v);
  const auto guide=s.explorationGuideText(1);
  if(variant&4) require(contains(guide,"Press Confirm to talk to Marguerite at her sewing bench."),"the guide prompts Marguerite in the evening"+v+" got: "+guide);
  else require(contains(guide,"Press Confirm to read the card on the sewing bench."),"the guide prompts the bench card by day"+v+" got: "+guide);
  tap(s,0,1);
  if(variant&4) require(s.gear.met && s.ambientText.find(kGearMeetText)==0,"a press at the bench reaches Marguerite (nothing claims it first)"+v+" got: "+s.ambientText);
  else require(!s.gear.met && s.ambientText==kGearClosedText,"by day a press reads the card and meets nobody"+v+" got: "+s.ambientText);
  for(int g=0;g<kGearScrapCount;g++) {
   const auto& sc=kGearScraps[static_cast<std::size_t>(g)];
   s.world.area=sc.area; place(s,0,sc.x,sc.z); releaseTick(s,1); releaseTick(s,1);
   require(std::fabs(s.world.walkers[0].x-sc.x)<0.05f && std::fabs(s.world.walkers[0].z-sc.z)<0.05f,"a scrap lies on open ground: "+std::string(sc.id)+v);
   require(!s.world.nearGate(0),"a scrap lies clear of the gates: "+std::string(sc.id)+v);
   const auto sg=s.explorationGuideText(1);
   require(contains(sg,std::string("Press Confirm to pick up ")+sc.name+"."),"the guide prompts the scrap: "+std::string(sc.id)+v+" got: "+sg);
   tap(s,0,1);
   require(s.gear.scrapFound(g) && s.ambientText.find(sc.found)==0,"a press picks the scrap up (nothing claims it first): "+std::string(sc.id)+v+" got: "+s.ambientText);
   releaseTick(s,1);
   require(!contains(s.explorationGuideText(1),"Press Confirm to pick up "),"a picked-up scrap is no longer prompted: "+std::string(sc.id)+v);
  }
 }
 // --- Scraps before Marguerite: junk worth picking up on its own. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::ElmPark,1);
  const int rev=s.progress.revision;
  pickScrap(s,0,1);
  require(s.gear.scrapFound(0) && !s.gear.met,"a scrap can be found before meeting anyone");
  require(contains(s.ambientText,"Somebody who sews might want this.") && contains(s.ambientText,"Found 1 of 3"),"the find says what it is and how many, with no marker");
  require(s.progress.revision!=rev,"a find marks progress for saving");
  tap(s,0,1);
  require(s.gear.scrapCount()==1,"a second press there finds nothing new");
 }
 // --- The whole suit, earned through real presses; two players present, one absent. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::TechnocopiaResearch,3);
  s.clock.minuteOfDay=19*60;
  const auto before0=s.arena.build[0];
  const auto before2=s.arena.build[2];
  place(s,1,kGearMargueriteX+0.6f,kGearMargueriteZ-1.4f);
  atBench(s,0,3);
  tap(s,0,3);
  require(s.gear.met && contains(s.ambientText,"MARGUERITE: A bladder out of an old football.") && contains(s.ambientText,"Shrewsbury")==false,"the first talk tells the story and hints every scrap by the city, not by name or marker");
  // Confirm where you pressed reads the rest of the banner first.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) tap(s,0,3);
  require(!s.gear.sewn,"reading the story sews nothing");
  tap(s,0,3);
  require(!s.gear.sewn && contains(s.ambientText,"Still short. 0 of 3"),"with no scraps she says what is still missing");
  for(int g=0;g<kGearScrapCount;g++) pickScrap(s,g,3);
  require(s.gear.allScraps() && contains(s.ambientText,"Marguerite's bench on the sixth floor"),"the last find points back to her once she has been met");
  atBench(s,0,3);
  require(contains(s.explorationGuideText(3),"Press Confirm to give Marguerite the scraps."),"the bench prompt offers the scraps");
  tap(s,0,3);
  require(s.gear.sewn && s.gearTest.active && s.ambientText.find(kGearSewText)==0,"handing the scraps over sews the suit and starts the pressure test");
  require(s.explorationGoal().find("Next: Press Confirm when the needle is in the green.")==0,"the test owns the goal line, gauge and count included");
  require(contains(s.explorationGuideText(3),"Press Confirm when the needle is in the green."),"the bench prompt follows the test");
  outOfGreenPress(s,0,3);
  require(s.gearTest.active && s.gearTest.hits==0 && s.gearTest.misses==1 && s.ambientText.find("MARGUERITE: Not yet.")==0,"a press out of the green is a free miss: got "+s.ambientText);
  holdInGreen(s,0,3);
  require(s.gearTest.hits==1 && s.ambientText.find("MARGUERITE: Held.")==0,"a press in the green holds");
  tap(s,1,3);
  require(s.gearTest.hits==1,"a press away from the bench does not count");
  place(s,1,kGearMargueriteX+0.3f,kGearMargueriteZ-0.3f); releaseTick(s,3);
  holdInGreen(s,1,3);
  require(s.gearTest.hits==2,"any present player at the bench can hold the needle");
  require(!s.gear.owns(0),"no suit before the test passes");
  holdInGreen(s,0,3);
  require(!s.gearTest.active && s.ambientText.find(kGearPassedText)==0,"three holds pass the test");
  require(s.gear.owns(0) && s.gear.owns(1) && s.gear.wears(0) && s.gear.wears(1) && !s.gear.owns(2),"present players get a worn suit; the absent player does not");
  require(contains(s.ambientText,"Pressure suit worn: stun taken -20%, +15 max health ("+playerLabel(0)) && contains(s.ambientText,playerLabel(1)+").") && !contains(s.ambientText,playerLabel(2)),"the pay line names who got it: got "+s.ambientText);
  // The effect, as the arena gets it.
  require(s.arena.build[0].maxHealth==std::min(400,before0.maxHealth+15),"the worn suit adds 15 max health");
  require(s.arena.build[0].stunPercent==std::max(40,before0.stunPercent*80/100),"the worn suit cuts stun taken by a fifth");
  require(s.arena.build[0].eggDamagePercent==before0.eggDamagePercent && s.arena.build[0].bossDamagePercent==before0.bossDamagePercent,"nothing else in the build moves");
  require(s.arena.build[2].maxHealth==before2.maxHealth && s.arena.build[2].stunPercent==before2.stunPercent,"the absent player's build is untouched");
  require(validBuild(s.arena.build[0]),"the suited build is a valid build");
  // The Bowl Builder shows the same numbers and the slot.
  {
   BowlBuilder b; b.open=true;
   const auto text=bowlBuilderText(b,s.levels,s.loadouts,1u,&s.mastery,s.gear.wornMask,s.gear.ownedMask);
   require(contains(text,"| Gear: pressure suit"),"the Bowl Builder lists the worn suit");
   require(contains(text,"HP "+std::to_string(s.arena.build[0].maxHealth)+" "),"the Bowl Builder HP matches the arena's");
   const auto none=bowlBuilderText(b,s.levels,s.loadouts,4u,&s.mastery,s.gear.wornMask,s.gear.ownedMask);
   require(!contains(none,"Gear:"),"a player without a suit shows no gear");
   const auto hung=bowlBuilderText(b,s.levels,s.loadouts,1u,&s.mastery,0u,s.gear.ownedMask);
   require(contains(hung,"| Gear: suit hung up"),"an owned suit that is off says so");
  }
  // Off and on again.
  atBench(s,0,3);
  require(contains(s.explorationGuideText(3),"Press Confirm to take off your pressure suit."),"the bench offers taking it off");
  for(int pg=0;pg<8 && s.ambientPaging();pg++) tap(s,0,3); // Confirm where you pressed reads the rest of the banner first
  tap(s,0,3);
  require(s.gear.owns(0) && !s.gear.wears(0) && s.arena.build[0].maxHealth==before0.maxHealth && s.arena.build[0].stunPercent==before0.stunPercent,"taking it off restores the plain build");
  require(s.gear.wears(1),"taking one suit off leaves the other worn");
  for(int pg=0;pg<8 && s.ambientPaging();pg++) tap(s,0,3); // read the rest first
  tap(s,0,3);
  require(s.gear.wears(0) && s.arena.build[0].maxHealth==std::min(400,before0.maxHealth+15),"putting it back on brings the effect back");
  // A late player runs their own test.
  {
   const unsigned all=7u;
   releaseTick(s,all); releaseTick(s,all); // player 3 joins the party
   place(s,2,kGearMargueriteX,kGearMargueriteZ); releaseTick(s,all); releaseTick(s,all);
   require(contains(s.explorationGuideText(all),"Press Confirm to run the pressure test for your suit."),"a player without a suit is offered the test: got "+s.explorationGuideText(all));
   tap(s,2,all);
   require(s.gearTest.active,"the late player's press starts the test");
   for(int h=0;h<kGearTestHits;h++) holdInGreen(s,2,all);
   require(s.gear.owns(2) && s.gear.wears(2) && s.gear.wears(0) && s.gear.wears(1),"the late player gets theirs; nobody else's changes");
  }
  // Leaving the floor ends a test with nothing lost.
  place(s,2,0.f,0.f);
  s.gear.ownedMask=static_cast<std::uint16_t>(s.gear.ownedMask&~(1u<<3)); // player 4 has none
  releaseTick(s,15u); releaseTick(s,15u); // player 4 joins
  place(s,3,kGearMargueriteX,kGearMargueriteZ); releaseTick(s,15u); releaseTick(s,15u);
  tap(s,3,15u);
  require(s.gearTest.active,"a fourth player's test starts");
  s.world.area=AreaId::TechnocopiaLobby; releaseTick(s,15u);
  require(!s.gearTest.active && s.gear.sewn && s.gear.owns(0),"leaving floor 6 ends the test; the suits stay");
 }
 // --- By day the bench is closed whatever the state. ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::TechnocopiaResearch,1);
  s.clock.minuteOfDay=9*60;
  for(int g=0;g<kGearScrapCount;g++) s.gear.findScrap(g);
  atBench(s,0,1); tap(s,0,1);
  require(!s.gear.met && !s.gear.sewn && !s.gearTest.active && s.ambientText==kGearClosedText,"by day the card answers; nothing is sewn");
 }
 // --- RTGEAR 1. ---
 {
  GearState g;
  require(saveGear(g)=="RTGEAR 1 "+std::to_string(mealHash("0 0 0 0 0"))+"\n0 0 0 0 0","an empty record");
  g.findScrap(0); g.findScrap(1); g.findScrap(2); g.met=true; g.sewn=true; g.grant(0x5u); g.toggleWorn(2);
  GearState r;
  require(loadGear(saveGear(g),r) && r.scrapMask==g.scrapMask && r.met && r.sewn && r.ownedMask==0x5u && r.wornMask==0x1u,"a round trip keeps everything");
  require(saveGear(r)==saveGear(g),"the round trip is canonical");
  GearState untouched; untouched.findScrap(1);
  const GearState keep=untouched;
  auto bad=[&](const std::string& text,const std::string& what) { GearState d=keep; require(!loadGear(text,d) && d.scrapMask==keep.scrapMask && d.ownedMask==keep.ownedMask,what+" is rejected and leaves the destination alone"); };
  const auto rec=[](const std::string& payload) { return "RTGEAR 1 "+std::to_string(mealHash(payload))+"\n"+payload; };
  auto text=saveGear(g); text.back()='9';
  bad(text,"a bad hash");
  bad("RTGEAR 2 "+std::to_string(mealHash("0 0 0 0 0"))+"\n0 0 0 0 0","a future version");
  bad("RTGEARS 1 "+std::to_string(mealHash("0 0 0 0 0"))+"\n0 0 0 0 0","a wrong magic");
  bad(rec("8 0 0 0 0"),"an unknown scrap bit");
  bad(rec("7 1 1 5 7"),"worn without owning");
  bad(rec("3 1 1 1 1"),"sewn without all scraps");
  bad(rec("7 0 1 1 1"),"sewn without meeting her");
  bad(rec("7 1 0 1 1"),"owned without sewing");
  bad(rec("7 1 1 4096 0"),"an owner past slot 12");
  bad(rec("0 0 0 0 0 0"),"a trailing field");
  bad(rec("00 0 0 0 0"),"a non-canonical number");
  bad(rec("-1 0 0 0 0"),"a negative mask");
  bad(rec("0 0 0"),"a short record");
  bad(std::string(2000,'x'),"an oversize record");
  bad("RTGEAR 1 0","a record with no payload line");
 }
 // --- Old saves: a save from before the suit. ---
 {
  require(recordOwner("RTGEAR")==SaveRecordOwner::Campaign,"RTGEAR is a campaign record");
  require(slotBundleKeyMagic("gear")!=nullptr && std::string(slotBundleKeyMagic("gear"))=="RTGEAR","the slot bundle key gear carries RTGEAR");
  // A live session's records, minus gear, round-trip the way an old save does.
  HEAP_SESSION(old);
  exploreIn(old,AreaId::Market,1);
  old.gear.findScrap(0); old.gear.met=true; // state that must NOT survive a restore of a save without gear
  old.beginGearRestore();
  require(old.gear.scrapMask==0 && !old.gear.met && !old.gear.sewn && old.gear.ownedMask==0 && !old.gearTest.active,"restoring a save with no gear record leaves the slot empty");
  require(!old.gear.wears(0),"nobody wears a suit after an old save");
  // An old slot bundle (no "gear" key) is still a valid bundle, and the
  // same bundle with a gear record is too; a gear key carrying another
  // record fails closed.
  std::map<std::string,std::string> bundle;
  BossProgress bp;
  SaveSlotMeta meta; meta.slot=1; meta.occupied=true; meta.seals=sealCount(bp); meta.checkpointBoss=checkpointBossFor(bp); meta.day=1;
  bundle["slot"]=saveSlotMeta(meta);
  bundle["boss"]=saveBossProgress(bp);
  bundle["historicalNpcs"]=saveHistoricalNpcs(old.historicalNpcs);
  require(validSlotBundle(bundle,1),"an old bundle without a gear key validates");
  bundle["gear"]=saveGear(old.gear);
  require(validSlotBundle(bundle,1),"a bundle with a gear record validates");
  bundle["gear"]=saveHistoricalNpcs(old.historicalNpcs);
  require(!validSlotBundle(bundle,1),"a gear key carrying another record fails the bundle closed");
  // A suited session restored from its own record keeps the effect.
  HEAP_SESSION(a);
  exploreIn(a,AreaId::Market,1);
  for(int gi=0;gi<kGearScrapCount;gi++) a.gear.findScrap(gi);
  a.gear.met=true; a.gear.sewn=true; a.gear.grant(1u); a.applyBuilds();
  const auto suited=a.arena.build[0];
  HEAP_SESSION(b);
  exploreIn(b,AreaId::Market,1);
  b.beginGearRestore();
  require(b.restoreGear(saveGear(a.gear)),"a saved suit restores");
  require(b.gear.wears(0) && b.arena.build[0].maxHealth==suited.maxHealth && b.arena.build[0].stunPercent==suited.stunPercent,"a restored suit is in the build at once");
  require(!b.restoreGear("RTGEAR 1 0\n0 0 0 0 0") && b.gear.wears(0),"a rejected record leaves the restored state alone");
 }
 std::cout<<"pressure suit: "<<checks<<" checks passed\n";
 return 0;
}

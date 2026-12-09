// Venue-name agreement (Batch P2, A4 part 1): every surface that names
// a boss venue reads the single home, the venue table in the registry
// (bossVenue / bossVenueHeading), through the R1 target resolver or
// directly. This suite pins DERIVATION, not values: the fourteen venue
// strings themselves are pinned by guidance_fixes_tests. Expectations
// here are computed FROM bossVenue, so a table edit that keeps the
// surfaces derived still passes, and a surface that re-literals a venue
// fails the moment the table moves.
//
// Surfaces covered: the R1 resolver (exhaustive: every boss, every
// discovery/visit/directed combination), the guide body (every seal),
// the objective (remote + in-area, discovered + undiscovered), the
// journal where-line (composed from the resolved target), and the map
// (C2: no undiscovered boss named).
//
// Deliberate shapes this suite pins as UNCHANGED: the remote objective
// line names the DISTRICT, not the venue (the F2/F15 sentence shapes
// are resolver-driven and were already repointed by R1 M4; deleting
// the guide-body copy does not change them). The pigs keep their three
// guide-body literals: they have no venue entry by design, the
// resolver falls back to the district for them, and extending the
// table would flip hasVenue/place composition for pig targets. That
// gap is pinned here and reported, not papered over.
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/boss_registry.h"
#include "gameplay/pause_menu.h"
#include "gameplay/quest_targets.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"

namespace {
using namespace ramen;
int checks=0;
void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
std::vector<BossId> sealOrder() {
 std::vector<BossId> seals;
 for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") seals.push_back(def.id);
 return seals;
}
// worldText with every liberation flag at its default and the discovery
// mask supplied (the exploration_guide_tests shape: 13 flags, eggsFound,
// 13 flags, mask). The trailing susanoRetryLive flag keeps its default.
std::string guideWithMask(const DistrictWorld& w,unsigned presence,unsigned mask) {
 return worldText(w,presence,
  false,false,false,false,false,false,false,false,false,false,false,false,false,
  0,
  false,false,false,false,false,false,false,false,false,false,false,false,false,
  mask);
}
std::string guideLineFor(const std::string& guide,const std::string& heading) {
 const std::size_t at=guide.find(heading);
 if(at==std::string::npos) return "";
 const std::size_t end=guide.find('\n',at);
 return guide.substr(at,end==std::string::npos?std::string::npos:end-at);
}
bool namesAnyBoss(const std::string& s) {
 for(const auto& def:kBossDefs) {
  if(has(s,def.displayName)) return true;
  const char* shortName=bossShortNameCStr(def.id);
  if(shortName!=nullptr && *shortName!=0 && has(s,shortName)) return true;
 }
 return false;
}
// The name as guide prose writes it: the display name without the
// leading "The " ("the Broth Broker sells...", "Glassbeak refracts...").
std::string proseName(const BossDef& def) {
 std::string name=def.displayName;
 if(name.rfind("The ",0)==0) name=name.substr(4);
 return name;
}
} // namespace

int main() {
 const std::vector<BossId> seals=sealOrder();
 require(seals.size()==14u,"a4: fourteen seal holders in registry order");
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)=="regional") require(bossVenue(def.id)!=nullptr,"a4: every seal has a venue entry");
 }
 // The pigs, the Golden Chicken, and Susano have no venue entry by
 // pinned R1 design; the resolver falls back to the district for them.
 for(BossId id:{BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant,BossId::GoldenChicken,BossId::SusanoChicken})
  require(bossVenue(id)==nullptr,"a4: pigs, Golden, and Susano have no venue entry");

 // --- The resolver, exhaustively: every boss, every combination. ---
 for(const auto& def:kBossDefs) {
  const BossId id=def.id;
  const AreaId area=bossMapArea(id);
  for(int discovered=0;discovered<2;discovered++) for(int visited=0;visited<2;visited++) for(int directed=0;directed<2;directed++) {
   DistrictWorld w;
   // Assign, never just set: a fresh world already marks the Market
   // visited, so the unvisited case must clear the default.
   w.visited=(visited!=0 && area!=AreaId::Count)?(1u<<static_cast<unsigned>(area)):0u;
   BossProgress p;
   if(discovered!=0) {
    p.bosses[static_cast<std::size_t>(id)].discovered=true;
    if(id==BossId::SusanoChicken) p.susanoDiscovered=true;
   }
   const QuestTargetContext ctx{&w,&p,AreaId::Count,directed!=0};
   const ResolvedTarget r=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(id),0,nullptr},ctx);
   const std::string what="a4 resolver: "+std::string(def.displayName)+" discovered="+std::to_string(discovered)+" visited="+std::to_string(visited)+" directed="+std::to_string(directed);
   require(r.resolved,(what+" resolves").c_str());
   require(r.area==area,(what+" area").c_str());
   if(discovered!=0) {
    require(r.name==def.displayName,(what+" name is the display name").c_str());
   } else {
    require(r.name==undiscoveredBossName(def),(what+" name is the generic form").c_str());
    require(lacks(r.name,def.displayName),(what+" generic name leaks nothing").c_str());
    require(r.gated,(what+" undiscovered is gated").c_str());
   }
   if(area==AreaId::Count) {
    // Susano: no map area, so no place at all.
    require(id==BossId::SusanoChicken,(what+" only Susano has no map area").c_str());
    require(r.place.empty() && r.venue.empty() && !r.hasVenue && !r.hasPosition,(what+" Susano resolves with no place").c_str());
    require(questJournalWhereLine(r)==r.name,(what+" Susano journal line is the name alone").c_str());
    continue;
   }
   if(visited!=0 || directed!=0) {
    const char* venue=bossVenue(id);
    require(r.district==def.district,(what+" district").c_str());
    require(r.districtIsAreaName==(std::string(def.district)==guidanceAreaName(area)),(what+" F2 dedup verdict").c_str());
    require(r.hasVenue==(venue!=nullptr),(what+" hasVenue reads the table").c_str());
    require(r.venue==(venue!=nullptr?venue:def.district),(what+" venue or district fallback").c_str());
    require(r.areaName==areaShortName(area) && r.areaPhrase==areaShortPhrase(area),(what+" area names").c_str());
    std::string expectedPlace;
    if(venue!=nullptr) expectedPlace=std::string("at the ")+venue+", "+areaShortPhrase(area);
    else if(std::string(def.district).empty() || r.districtIsAreaName) expectedPlace=areaShortPhrase(area);
    else expectedPlace=std::string("at ")+def.district+", "+areaShortPhrase(area);
    require(r.place==expectedPlace,(what+" place composes from the table").c_str());
    float x=0.f,z=0.f;
    const bool spot=bossSpotPosition(id,x,z);
    if(visited!=0 && discovered!=0 && spot) {
     require(r.hasPosition && r.x==x && r.z==z,(what+" position").c_str());
    } else {
     require(!r.hasPosition,(what+" position stays gated").c_str());
    }
    // C2: place prose never names a boss, discovered or not.
    require(!namesAnyBoss(r.venue) && !namesAnyBoss(r.district) && !namesAnyBoss(r.place),(what+" place prose names no boss").c_str());
    require(questJournalWhereLine(r)==r.name+", "+r.place,(what+" journal line composes from the resolved target").c_str());
   } else {
    require(r.place=="???" && r.areaName=="???" && r.areaPhrase=="???",(what+" unvisited and undirected gates the place").c_str());
    require(r.venue.empty() && !r.hasVenue && !r.hasPosition,(what+" unvisited and undirected sets no venue").c_str());
    require(r.gated,(what+" unvisited and undirected is gated").c_str());
    require(questJournalWhereLine(r)==r.name+", ???",(what+" gated journal line").c_str());
   }
   if(discovered==0) require(!namesAnyBoss(r.name) && !namesAnyBoss(r.venue) && !namesAnyBoss(r.district) && !namesAnyBoss(r.place),(what+" undiscovered names no boss anywhere").c_str());
  }
 }

 // --- The guide body: every seal heading and mid-sentence venue. ---
 struct GuideCase { BossId boss; AreaId area; const char* direction; const char* mid; };
 static constexpr GuideCase kGuideCases[14]={
  {BossId::BrothBroker,AreaId::ShrewsburyStreet,"south-east","on the "},
  {BossId::KettleWarden,AreaId::Canal,"east",""},
  {BossId::CensusHen,AreaId::PortlandStreet,"west",""},
  {BossId::RailConductor,AreaId::PortlandStreet,"east south",""},
  {BossId::LanternFowl,AreaId::PortlandStreet,"west","in the "},
  {BossId::ArchivistChick,AreaId::KelleySquare,"north-east","in the "},
  {BossId::Glassbeak,AreaId::WorcesterCommon,"east",""},
  {BossId::ChalkComb,AreaId::WorcesterCommon,"south","in the "},
  {BossId::BlizzardBroody,AreaId::ElmPark,"north","in the "},
  {BossId::Bellringer,AreaId::WorcesterCommon,"south-west","from the "},
  {BossId::ChimneyRooster,AreaId::SouthbridgeStreet,"south","in the "},
  {BossId::LatticeBantam,AreaId::NorwichStreet,"south-east","in the "},
  {BossId::BrineMatriarch,AreaId::QuinsigamondLake,"east",""},
  {BossId::OrchardHen,AreaId::QuinsigamondLake,"north","in the "},
 };
 for(const auto& c:kGuideCases) {
  const BossDef* def=bossDef(c.boss);
  const std::string venue=bossVenue(c.boss);
  const std::string heading=bossVenueHeading(c.boss);
  const std::string what="a4 guide: "+std::string(def->displayName);
  DistrictWorld w; w.exploring=true; w.area=c.area; w.visited=1u<<static_cast<unsigned>(c.area);
  const std::string guide=guideWithMask(w,1,1u<<static_cast<unsigned>(c.boss));
  const std::string line=guideLineFor(guide,heading+" (");
  require(!line.empty(),(what+" challenge line present").c_str());
  require(line.rfind(heading+" ("+c.direction+"): ",0)==0,(what+" heading derives from the table").c_str());
  require(has(line,proseName(*def)),(what+" discovered line names the boss").c_str());
  if(*c.mid!=0) {
   require(has(line,std::string(c.mid)+venue+" here"),(what+" mid-sentence venue derives from the table").c_str());
  } else {
   require(lacks(line,"in the "+venue+" here") && lacks(line,"from the "+venue+" here") && lacks(line,"on the "+venue+" here"),(what+" no mid-sentence venue where the prose names none").c_str());
  }
  // Undiscovered: no line, no heading, no name.
  const std::string hidden=guideWithMask(w,1,0);
  require(lacks(hidden,heading),(what+" undiscovered shows no heading").c_str());
  require(lacks(hidden,def->displayName) && lacks(hidden,proseName(*def)),(what+" undiscovered names no boss").c_str());
 }
 // Quiet lines derive the same heading (three representatives: the
 // first flag, a late flag, and the fixed Blizzard line).
 {
  DistrictWorld w; w.exploring=true; w.area=AreaId::Canal;
  const std::string quiet=worldText(w,1,true);
  require(has(quiet,bossVenueHeading(BossId::KettleWarden)+" (east): quiet now"),"a4 guide: Kettle quiet line derives its heading");
 }
 {
  DistrictWorld w; w.exploring=true; w.area=AreaId::PortlandStreet;
  const std::string quiet=worldText(w,1,
   false,false,false,false,false,false,false,false,false,false,false,false,false,0,
   false,false,false,false,false,false,false,false,false,false,false,false,true);
  require(has(quiet,bossVenueHeading(BossId::LanternFowl)+" (west): quiet now"),"a4 guide: Lantern quiet line derives its heading");
 }
 {
  DistrictWorld w; w.exploring=true; w.area=AreaId::ElmPark;
  const std::string quiet=worldText(w,1,
   false,false,false,false,false,false,false,false,false,false,false,false,false,0,
   false,false,false,false,false,false,true);
  require(has(quiet,bossVenueHeading(BossId::BlizzardBroody)+" (north): quiet now"),"a4 guide: Blizzard quiet line derives its heading");
  require(has(quiet,"this snowfield is liberated"),"a4 guide: Blizzard quiet demonstrative untouched");
 }
 // The pigs keep their three guide-body literals (the reported gap):
 // the headings exist, and the table has no entry for them.
 {
  struct PigCase { BossId boss; AreaId area; const char* heading; };
  static constexpr PigCase kPigs[3]={
   {BossId::ChashuEmperor,AreaId::KelleySquare,"Pork house (west):"},
   {BossId::TonkotsuTitan,AreaId::Canal,"Broth lab (west):"},
   {BossId::TruffleTyrant,AreaId::WorcesterCommon,"Truffle house (west):"},
  };
  for(const auto& p:kPigs) {
   DistrictWorld w; w.exploring=true; w.area=p.area;
   const std::string guide=guideWithMask(w,1,1u<<static_cast<unsigned>(p.boss));
   require(has(guide,p.heading),("a4 pigs: "+std::string(p.heading)+" line present").c_str());
   require(bossVenue(p.boss)==nullptr,("a4 pigs: "+std::string(p.heading)+" has no table entry").c_str());
  }
 }

 // --- The objective: remote names the district, in-area names the venue. ---
 for(std::size_t i=0;i<seals.size();i++) {
  const BossId seal=seals[i];
  const BossDef* def=bossDef(seal);
  const AreaId area=bossMapArea(seal);
  const std::string venue=bossVenue(seal);
  for(int discovered=0;discovered<2;discovered++) {
   { auto h=std::make_unique<Session>();
     h->progress.openingVictory=true; h->progress.victories=1;
     for(std::size_t j=0;j<i;j++) defeatRecord(*h,seals[j]);
     if(discovered!=0) h->bossProgress.bosses[static_cast<std::size_t>(seal)].discovered=true;
     h->world.area=area==AreaId::PortlandStreet?AreaId::Market:AreaId::PortlandStreet;
     const auto o=h->objectiveState();
     const std::string what="a4 objective remote: "+std::string(def->displayName);
     require(o.phase==Session::ObjectivePhase::NextSeal && o.seal==seal,(what+" targets the seal").c_str());
     const std::string line=h->explorationGoal();
     // The F2/F15 shape, unchanged: remote lines name the district,
     // never the venue.
     require(lacks(line,venue),(what+" remote line names no venue").c_str());
     if(discovered!=0) require(has(line,def->displayName),(what+" discovered names the boss").c_str());
     else require(!namesAnyBoss(line),(what+" undiscovered names no boss").c_str());
   }
   { auto h=std::make_unique<Session>();
     h->progress.openingVictory=true; h->progress.victories=1;
     for(std::size_t j=0;j<i;j++) defeatRecord(*h,seals[j]);
     if(discovered!=0) h->bossProgress.bosses[static_cast<std::size_t>(seal)].discovered=true;
     h->world.area=area; h->world.visited|=1u<<static_cast<unsigned>(area);
     const std::string line=h->explorationGoal();
     const std::string what="a4 objective in-area: "+std::string(def->displayName);
     require(has(line,"at the "+venue),(what+" in-area line names the venue").c_str());
     require(has(line,"Walk to the "+venue) || has(line,"Step inside "),(what+" in-area direction names the venue or its shop").c_str());
     if(discovered!=0) require(has(line,def->displayName),(what+" discovered names the boss").c_str());
     else {
      require(!namesAnyBoss(line),(what+" undiscovered names no boss").c_str());
      require(has(line,"A seal holder"),(what+" undiscovered uses the generic name").c_str());
     }
   }
  }
 }

 // --- The map: no undiscovered boss named anywhere. ---
 {
  DistrictWorld w;
  for(unsigned a=0;a<static_cast<unsigned>(AreaId::Count);a++) w.visited|=1u<<a;
  w.area=AreaId::Market;
  BossProgress p;
  const std::string hidden=mapText(w,p);
  // The static header names the Golden Chicken rematch (the standing
  // goal, pinned by the M4 fresh-map literal); it is the only Golden
  // mention, and no other boss is named while undiscovered.
  std::size_t goldenMentions=0;
  for(std::size_t at=hidden.find("Golden Chicken");at!=std::string::npos;at=hidden.find("Golden Chicken",at+1)) goldenMentions++;
  require(goldenMentions==1,"a4 map: the header is the only Golden Chicken mention on an undiscovered map");
  for(const auto& def:kBossDefs) {
   if(def.id==BossId::GoldenChicken) continue;
   require(lacks(hidden,def.displayName),("a4 map: undiscovered "+std::string(def.displayName)+" unnamed").c_str());
   const char* shortName=bossShortNameCStr(def.id);
   if(shortName!=nullptr && *shortName!=0) require(lacks(hidden,shortName),("a4 map: undiscovered short name "+std::string(shortName)+" unnamed").c_str());
  }
  p.bosses[static_cast<std::size_t>(BossId::CensusHen)].discovered=true;
  require(has(mapText(w,p),"The Census Hen (challenge)"),"a4 map: a discovered boss names itself");
 }

 std::cout<<"venue_name_agreement: "<<checks<<" checks passed\n";
 return 0;
}

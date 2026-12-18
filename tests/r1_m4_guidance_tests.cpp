// R1 M4 Change 1: guidance re-pointed through the target resolver.
// Guidance sentences (the NextSeal seal lines and the Recovery
// errand place name) now compose from resolveQuestTarget output.
// Output must match the M0 pins byte for byte: no literal in this
// file is a re-baseline. Seal expectations are computed in-test
// from the old tables (the equivalence oracle), so any resolver
// drift for any seal fails here. The M0 file
// (tests/r1_guidance_map_tests.cpp) keeps pinning the full campaign
// phase matrix, the direction matrix, and the map states; this file
// adds the per-seal sweep, the Travel-to forms, the errand variants
// the M0 matrix does not cover, and the directed-mode resolver
// extension pins. Map place display needed no code change in
// Change 1: mapText reads no forbidden table (verified by grep;
// only session.h did, and only in explorationGoal). The fresh map
// pin below is repeated here so Change 1 map evidence is
// self-contained; it is the M0 literal, unchanged.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/quest_targets.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool lacks(const std::string& s,const char* frag) { return s.find(frag)==std::string::npos; }
static void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static std::vector<BossId> sealOrder() {
 std::vector<BossId> seals;
 for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") seals.push_back(def.id);
 return seals;
}
// The equivalence oracle: the remote seal line composed from the old
// tables exactly as explorationGoal did before M4. Direction comes
// from firstGateDirection (routing, unchanged), so this oracle
// isolates the resolver composition: name, district, dedup, phrase.
static std::string expectedRemote(const Session& s,BossId seal,bool discovered,int seals) {
 const auto* bdef=bossDef(seal);
 const AreaId area=bossMapArea(seal);
 const std::string district=bdef?bdef->district:"Worcester";
 const std::string name=discovered&&bdef!=nullptr?bdef->displayName:"A seal holder";
 const bool dedup=district==guidanceAreaName(area);
 std::string line="Next: "+name;
 if(dedup) { line+=discovered?" holds a seal ":" waits "; line+=areaShortPhrase(area); }
 else { line+=discovered?" holds a seal at ":" waits at "; line+=district; line+=", "; line+=areaShortPhrase(area); }
 line+=".";
 // Midgame pacing: halfway milestone clause after the count.
 line+=" Seals "+std::to_string(seals)+"/"+std::to_string(kSealCount)+"."+sealMilestoneClause(seals)+" ";
 // Guidance hardening (2026-12-09): directionClause names the
 // Technocopia exit step; Travel remains the routeless fallback.
 const auto dir=s.directionClause(area);
 if(dir.empty()) { line+="Travel to "; if(dedup) line+=areaPhraseObject(areaShortPhrase(area)); else { line+=district; line+=", "; line+=areaShortPhrase(area); } line+="."; }
 else line+=dir;
 // Midgame pacing: legs of three or more districts name length, stops, and visited districts.
 line+=longRouteClause(objectiveRoute(s.world.area,area,s.bossProgress).path,s.world.visited);
 return line;
}
static std::string expectedInArea(BossId seal,bool discovered,int seals) {
 const auto* bdef=bossDef(seal);
 const AreaId area=bossMapArea(seal);
 const std::string district=bdef?bdef->district:"Worcester";
 const std::string name=discovered&&bdef!=nullptr?bdef->displayName:"A seal holder";
 const char* venue=bossVenue(seal);
 const std::string sealsText="Seals "+std::to_string(seals)+"/"+std::to_string(kSealCount)+"."+sealMilestoneClause(seals)+" ";
 if(venue==nullptr) return std::string("Next: ")+name+(discovered?" holds a seal in ":" waits in ")+district+". "+sealsText+"It is here in "+district+". Press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order.";
 if(discovered) { const auto& shop=bossShopSpec(seal); return std::string("Next: ")+name+" holds a seal at the "+venue+", here "+areaShortPhrase(area)+". "+sealsText+"Walk to the "+venue+" and press Confirm (X) at the door of "+shop.shopName+" to step inside, then walk to the counter and order the "+shop.signatureBowl+"."; }
 return std::string("Next: ")+name+" waits at the "+venue+", here "+areaShortPhrase(area)+". "+sealsText+"Walk to the "+venue+" and press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order.";
}
static void requireNoBossName(const std::string& text,const char* what) {
 for(const auto& def:kBossDefs) {
  require(lacks(text,def.displayName),what);
  const char* shortName=bossShortNameCStr(def.id);
  if(shortName!=nullptr && *shortName!=0) require(lacks(text,shortName),what);
 }
}
int main() {
 const std::vector<BossId> seals=sealOrder();
 require(seals.size()==14u,"m4: fourteen seal holders in registry order");
 // Per-seal sweep, remote and in-area, discovered and undiscovered.
 for(std::size_t i=0;i<seals.size();i++) {
  const BossId seal=seals[i];
  const AreaId area=bossMapArea(seal);
  require(area!=AreaId::Count,"m4: every seal has a map area");
  for(int discovered=0;discovered<2;discovered++) {
   { auto h=std::make_unique<Session>();
     h->progress.openingVictory=true; h->progress.victories=1;
     for(std::size_t j=0;j<i;j++) defeatRecord(*h,seals[j]);
     if(discovered!=0) h->bossProgress.bosses[static_cast<std::size_t>(seal)].discovered=true;
     h->world.area=area==AreaId::PortlandStreet?AreaId::Market:AreaId::PortlandStreet;
     const auto o=h->objectiveState();
     require(o.phase==Session::ObjectivePhase::NextSeal,"m4 sweep: remote phase is NextSeal");
     require(o.seal==seal,"m4 sweep: remote seal is the next undefeated regional");
     require(o.area==area,"m4 sweep: remote area is the seal map area");
     require(h->explorationGoal()==expectedRemote(*h,seal,discovered!=0,static_cast<int>(i)),"m4 sweep: remote line matches the old-table oracle");
     if(discovered==0) requireNoBossName(h->explorationGoal(),"m4 sweep: undiscovered remote line names no boss");
   }
   { auto h=std::make_unique<Session>();
     h->progress.openingVictory=true; h->progress.victories=1;
     for(std::size_t j=0;j<i;j++) defeatRecord(*h,seals[j]);
     if(discovered!=0) h->bossProgress.bosses[static_cast<std::size_t>(seal)].discovered=true;
     h->world.area=area; h->world.visited|=1u<<static_cast<unsigned>(area);
     require(h->explorationGoal()==expectedInArea(seal,discovered!=0,static_cast<int>(i)),"m4 sweep: in-area line matches the old-table oracle");
     if(discovered==0) requireNoBossName(h->explorationGoal(),"m4 sweep: undiscovered in-area line names no boss");
   }
  }
 }
 // Interior forms: from the Technocopia interiors the first gate
 // direction is empty; guidance hardening (2026-12-09) ends the
 // line with the exit step instead of a bare Travel-to clause.
 // Midgame depth 4: the long-leg count skips the two interior rooms.
 { auto h=std::make_unique<Session>(); h->progress.openingVictory=true; h->progress.victories=1; h->world.area=AreaId::TechnocopiaResearch;
   require(h->firstGateDirection(AreaId::Canal).empty(),"m4: no first gate from the research floor");
   require(h->explorationGoal()==expectedRemote(*h,seals[0],false,0),"m4: exit-step line for the first seal from Technocopia");
   require(h->explorationGoal()=="Next: A seal holder waits in the Canal District. Seals 0/14. Take the elevator down to the lobby. Exit to Portland Street, then take the south gate via Green Street and Franklin Street. Four districts away. The Market counter is on the way: rest, eat, and spend tickets there before the next seal.","m4: exit-step literal, dedup district (plus the midgame pacing long-route clause)"); }
 { auto h=std::make_unique<Session>(); h->progress.openingVictory=true; h->progress.victories=1; defeatRecord(*h,seals[0]); h->world.area=AreaId::TechnocopiaLobby;
   require(h->explorationGoal()==expectedRemote(*h,seals[1],false,1),"m4: exit-step line for the second seal from the lobby");
   require(h->explorationGoal()=="Next: A seal holder waits on Portland Street. Seals 1/14. Exit to Portland Street.","m4: exit-step literal, district plus phrase"); }
 // Recovery errand variants the M0 matrix does not cover. Literals
 // are the old code's sentences: the resolver composes the same
 // place name ("Miss Ramen on Southbridge Street").
 { auto h=std::make_unique<Session>(); h->progress.defeats=1; h->world.area=AreaId::TechnocopiaResearch;
   require(h->explorationGoal()=="Next: The errand: cook the #812 at Miss Ramen on Southbridge Street. Exit to Portland Street, then take the south gate.","m4: recovery errand from the research floor"); }
 { auto h=std::make_unique<Session>(); h->progress.defeats=1; h->world.area=AreaId::TechnocopiaLobby;
   require(h->explorationGoal()=="Next: The errand: cook the #812 at Miss Ramen on Southbridge Street. Exit to Portland Street, then take the south gate.","m4: recovery errand from the lobby"); }
 { auto h=std::make_unique<Session>(); h->progress.defeats=1; h->world.area=AreaId::QuinsigamondLake;
   require(h->explorationGoal()=="Next: The errand: cook the #812 at Miss Ramen on Southbridge Street. Take the west gate.","m4: recovery errand from the lake"); }
 { auto h=std::make_unique<Session>(); h->progress.defeats=1; h->world.area=AreaId::PortlandStreet;
   require(h->explorationGoal()=="Next: The errand: cook the #812 at Miss Ramen on Southbridge Street. Take the south gate via Green Street and Franklin Street.","m4: recovery errand from Portland Street"); }
 { auto h=std::make_unique<Session>(); h->progress.defeats=1; h->world.area=AreaId::NorwichStreet;
   require(h->explorationGoal()=="Next: The errand: cook the #812 at Miss Ramen on Southbridge Street. Take the east gate.","m4: recovery errand from Norwich Street (union: cook-the-#812 wording, east gate on the flat grid)"); }
 { auto h=std::make_unique<Session>(); h->progress.defeats=1; defeatRecord(*h,BossId::KettleWarden);
   requireNoBossName(h->explorationGoal(),"m4: recovery line with an early seal names no boss"); }
 // Direction pins (the M0 matrix pins all eight; these two anchor
 // the guarded and plain forms beside the re-pointed guidance).
 { auto h=std::make_unique<Session>(); h->world.area=AreaId::Canal;
   require(h->firstGateDirection(AreaId::KelleySquare)=="A boss guards the east gate here in the Canal District. Defeat it first, then take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave","m4: guarded direction carries the arrival warning"); }
 { auto h=std::make_unique<Session>(); h->world.area=AreaId::Canal; defeatRecord(*h,BossId::KettleWarden);
   require(h->firstGateDirection(AreaId::KelleySquare)=="Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave","m4: plain direction carries the arrival warning"); }
 // Map: the M0 literal for a fresh world, unchanged by Change 1.
 { DistrictWorld w; BossProgress p;
   require(mapText(w,p)=="WORLD MAP (no fast travel; walk or scooter)\nSeals: 0/14. Defeat the seal holders to open the final Golden Chicken rematch.\nExplored: 1/12 areas; ??? rows are still to find.\nLegend: > you are here. (destination) mark. [ACTIVE] pick. [door] restaurant entrance.\nBosses: (seal) counts to 14; (optional) no seal; (rematch) final.\nSchematic: cube you; frame destination; spike challenge; slab beaten; post site.\nOwner D-pad left/right: pick visited destination. Owner Map/Dodge: close.\n  ??? (unvisited)\n  ??? (unvisited)\n> Worcester Public Market - Green Street food hall\n    [door] Kuru Kuru Ramen Counter - Foundational ramen counter, centre stall, north wall.\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n","m4: fresh map unchanged");
   require(lacks(mapText(w,p),"Kettle Warden"),"m4: fresh map names no boss"); }
 // Directed-mode resolver pins: names show for unvisited areas,
 // boss names stay gated, positions stay visit-gated.
 { DistrictWorld w; w.visited=0; BossProgress p;
   const QuestTargetContext ctx{&w,&p,AreaId::Count,true};
   const ResolvedTarget r=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(BossId::KettleWarden),0,nullptr},ctx);
   require(r.resolved && r.name=="A seal holder","m4 directed: undiscovered seal holder stays generic");
   require(r.district==std::string(bossDef(BossId::KettleWarden)->district),"m4 directed: district shows unvisited");
   require(r.districtIsAreaName==(r.district==guidanceAreaName(bossMapArea(BossId::KettleWarden))),"m4 directed: dedup verdict matches the tables");
   require(r.hasVenue==(bossVenue(BossId::KettleWarden)!=nullptr),"m4 directed: venue presence matches the tables");
   require(r.areaPhrase==areaShortPhrase(bossMapArea(BossId::KettleWarden)),"m4 directed: area phrase shows unvisited");
   require(r.venue==std::string(bossVenue(BossId::KettleWarden)),"m4 directed: venue shows unvisited");
   require(r.gated,"m4 directed: undiscovered boss still counts as gated");
   require(!r.hasPosition,"m4 directed: position stays gated on visited");
   const QuestTargetContext plain{&w,&p,AreaId::Count,false};
   const ResolvedTarget g=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(BossId::KettleWarden),0,nullptr},plain);
   require(g.place=="???" && g.district.empty() && !g.hasVenue && !g.districtIsAreaName,"m4 non-directed: unvisited seal target stays suppressed");
 }
 { DistrictWorld w; w.visited=0; BossProgress p; p.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
   const QuestTargetContext ctx{&w,&p,AreaId::Count,true};
   const ResolvedTarget r=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(BossId::KettleWarden),0,nullptr},ctx);
   require(r.name==std::string(bossDef(BossId::KettleWarden)->displayName),"m4 directed: discovered boss is named");
   require(!r.gated,"m4 directed: discovered boss in unvisited area is not gated on names");
   require(!r.hasPosition,"m4 directed: discovered boss position still needs a visit");
 }
 { DistrictWorld w; w.visited=0x3FFu; BossProgress p; p.bosses[static_cast<std::size_t>(BossId::CensusHen)].discovered=true;
   const QuestTargetContext directed{&w,&p,AreaId::Count,true};
   const QuestTargetContext plain{&w,&p,AreaId::Count,false};
   const QuestTarget t{TargetKind::BossGate,0,static_cast<int>(BossId::CensusHen),0,nullptr};
   const ResolvedTarget a=resolveQuestTarget(t,directed),b=resolveQuestTarget(t,plain);
   require(a.name==b.name && a.venue==b.venue && a.place==b.place && a.areaName==b.areaName && a.areaPhrase==b.areaPhrase && a.district==b.district && a.districtIsAreaName==b.districtIsAreaName && a.hasVenue==b.hasVenue && std::string(a.marker)==b.marker && a.hasPosition==b.hasPosition && a.x==b.x && a.z==b.z,"m4 directed: visited and discovered resolution equals non-directed");
 }
 // Seal composition fields sweep over every boss with a map area.
 { DistrictWorld w; w.visited=0x3FFu; BossProgress p;
   const QuestTargetContext ctx{&w,&p,AreaId::Count,true};
   for(const auto& def:kBossDefs) {
    const ResolvedTarget r=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(def.id),0,nullptr},ctx);
    require(r.resolved,"m4 sweep: every boss target resolves");
    if(bossMapArea(def.id)==AreaId::Count) { require(r.district.empty(),"m4 sweep: area-less boss carries no district"); continue; }
    require(r.district==std::string(def.district),"m4 sweep: district equals the registry string");
    require(r.districtIsAreaName==(std::string(def.district)==guidanceAreaName(bossMapArea(def.id))),"m4 sweep: dedup verdict equals the table comparison");
    require(r.hasVenue==(bossVenue(def.id)!=nullptr),"m4 sweep: venue presence equals the venue table");
   }
 }
 // Directed Circle: the errand door names itself before any visit.
 { DistrictWorld w; w.visited=1u; BossProgress p;
   const QuestTargetContext ctx{&w,&p,AreaId::Count,true};
   const ResolvedTarget r=resolveQuestTarget(QuestTarget{TargetKind::Circle,0,1,0,nullptr},ctx);
   require(r.name=="Miss Ramen" && r.areaName=="Southbridge Street" && r.areaPhrase=="on Southbridge Street","m4 directed: errand circle names the door and the street unvisited");
   require(!r.hasPosition && !r.gated && std::string(r.marker)=="[circle]","m4 directed: errand circle position stays gated, marker kept");
   const QuestTargetContext plain{&w,&p,AreaId::Count,false};
   require(resolveQuestTarget(QuestTarget{TargetKind::Circle,0,1,0,nullptr},plain).name=="???","m4 non-directed: errand circle stays suppressed");
   const ResolvedTarget c=resolveQuestTarget(QuestTarget{TargetKind::Circle,0,0,0,nullptr},ctx);
   require(c.name=="convergence circle" && c.areaPhrase=="on Worcester Common","m4 directed: convergence circle names itself unvisited");
 }
 // Directed Npc, Venue, Place: names show, positions stay gated.
 { DistrictWorld w; w.visited=0; BossProgress p;
   const QuestTargetContext ctx{&w,&p,AreaId::Count,true};
   const QuestTargetContext plain{&w,&p,AreaId::Count,false};
   for(int i=0;i<kNpcCount;i++) {
    const auto& def=kNpcDefs[static_cast<std::size_t>(i)];
    const ResolvedTarget r=resolveQuestTarget(QuestTarget{TargetKind::Npc,0,i,0,nullptr},ctx);
    std::string expected=def.name;
    if(def.title!=nullptr && *def.title!=0) { expected+=" ("; expected+=def.title; expected+=")"; }
    require(r.resolved && r.name==expected,"m4 directed: roster name shows unvisited");
    require(r.areaName==areaShortName(def.area),"m4 directed: roster area name shows unvisited");
    require(!r.hasPosition,"m4 directed: roster position stays gated on visited");
    require(resolveQuestTarget(QuestTarget{TargetKind::Npc,0,i,0,nullptr},plain).areaName=="???","m4 non-directed: roster area stays suppressed");
   }
   const ResolvedTarget v=resolveQuestTarget(QuestTarget{TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"kuru_kuru_counter"},ctx);
   require(v.name=="Kuru Kuru counter" && v.areaName==areaShortName(AreaId::Market) && !v.hasPosition,"m4 directed: venue label shows unvisited without a position");
   require(resolveQuestTarget(QuestTarget{TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"kuru_kuru_counter"},plain).name=="???","m4 non-directed: venue stays suppressed");
   const ResolvedTarget pl=resolveQuestTarget(QuestTarget{TargetKind::Place,0,static_cast<int>(AreaId::Canal),0,nullptr},ctx);
   require(pl.name==areaShortName(AreaId::Canal) && std::string(pl.marker)=="[area]","m4 directed: place name shows unvisited");
   require(resolveQuestTarget(QuestTarget{TargetKind::Place,0,static_cast<int>(AreaId::Canal),0,nullptr},plain).name=="???","m4 non-directed: place stays suppressed");
 }
 // Susano through the directed resolver: no area, no district, and
 // the name stays gated on the secret-gate flag exactly as before.
 { DistrictWorld w; BossProgress p;
   const QuestTargetContext ctx{&w,&p,AreaId::Count,true};
   const ResolvedTarget r=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(BossId::SusanoChicken),0,nullptr},ctx);
   require(r.resolved && r.name=="A boss" && r.area==AreaId::Count && r.district.empty() && r.gated,"m4 directed: undiscovered Susano stays generic with no place");
   p.susanoDiscovered=true;
   require(resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(BossId::SusanoChicken),0,nullptr},ctx).name=="The Susano Chicken","m4 directed: discovered Susano is named");
 }
 std::cout<<"r1_m4_guidance: "<<checks<<" checks passed\n";
 return 0;
}

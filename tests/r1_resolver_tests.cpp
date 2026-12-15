// R1 M3 Change 1 resolver tests: the one target resolver in
// gameplay/quest_targets.h. Every target kind is swept over
// discovered/undiscovered and visited/unvisited, gating is verified
// at the resolver (never in a surface), venue resolution is checked
// as one lookup keyed by (area, venue key), and the C2 scrub is
// probed with boss-naming inputs. No save, JNI, or replay state is
// touched: the resolver is pure display derivation.
#include <iostream>
#include <string>
#include "gameplay/quest_targets.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static DistrictWorld worldWith(unsigned visited) { DistrictWorld w; w.visited=visited; return w; }
static DistrictWorld allVisited() { return worldWith((1u<<kWorldAreas)-1u); }
static DistrictWorld noneVisited() { return worldWith(0u); }
static BossProgress bossesWith(int discoveredBoss=-1,bool susanoGate=false) {
 BossProgress p;
 if(discoveredBoss>=0) p.bosses[static_cast<std::size_t>(discoveredBoss)].discovered=true;
 if(susanoGate) p.susanoDiscovered=true;
 return p;
}
static QuestTarget target(TargetKind kind,int table,int ref,int side=0,const char* key=nullptr) {
 return QuestTarget{kind,table,ref,side,key};
}
static bool namesAnyBoss(const std::string& s) {
 for(const auto& def:kBossDefs) {
  if(def.displayName!=nullptr && has(s,def.displayName)) return true;
  const char* shortName=bossShortNameCStr(def.id);
  if(shortName!=nullptr && *shortName!=0 && has(s,shortName)) return true;
 }
 return false;
}
int main() {
 require(validQuestRecords(),"record table valid");
 const DistrictWorld all=allVisited(), none=noneVisited();
 // --- None: unresolved, no marker, no position. ---
 { const QuestTargetContext ctx{&all,nullptr};
   const auto r=resolveQuestTarget(kNoTarget,ctx);
   require(!r.resolved && r.marker[0]==0 && !r.hasPosition && r.area==AreaId::Count,"None: unresolved"); }
 // --- Npc table 0 (roster): every entry, visited and unvisited. ---
 for(int i=0;i<kNpcCount;i++) {
  const auto& def=kNpcDefs[static_cast<std::size_t>(i)];
  DistrictWorld vis=worldWith(1u<<static_cast<unsigned>(def.area));
  const QuestTargetContext ctxV{&vis,nullptr}, ctxU{&none,nullptr};
  const auto v=resolveQuestTarget(target(TargetKind::Npc,0,i),ctxV);
  const auto u=resolveQuestTarget(target(TargetKind::Npc,0,i),ctxU);
  require(v.resolved && v.area==def.area && v.hasPosition && v.x==def.x && v.z==def.z,"roster: visited resolves with the table position");
  require(std::string(v.marker)=="[person]" && !v.gated,"roster: visited marker and gating flag");
  require(has(v.name,def.name) && has(v.areaPhrase,areaShortPhrase(def.area)),"roster: name and place from the owning tables");
  require(u.resolved && has(u.name,def.name) && u.areaName=="???" && u.place=="???" && !u.hasPosition && u.gated,"roster: unvisited keeps the name, suppresses area and position");
  require(!namesAnyBoss(v.name) && !namesAnyBoss(u.name),"roster: no boss name in any resolved name");
 }
 // Geno carries the full title in the resolved name, same composition
 // as the guide and the defeat lesson.
 { const QuestTargetContext ctx{&all,nullptr};
   const auto g=resolveQuestTarget(target(TargetKind::Npc,0,static_cast<int>(NpcId::Geno)),ctx);
   require(g.name=="Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen)","roster: Geno resolved name carries the full title"); }
 // --- Npc table 1 (chat): every speaker, name from kChatNames, area
 // from the profile-home mapping, never a position. ---
 for(int i=0;i<kChatSpeakers;i++) {
  const QuestTargetContext ctx{&all,nullptr};
  const auto r=resolveQuestTarget(target(TargetKind::Npc,1,i),ctx);
  require(r.resolved && r.name==kChatNames[static_cast<std::size_t>(i)] && r.area==chatSpeakerArea(i) && !r.hasPosition,"chat: name and mapped area, no position");
  require(std::string(r.marker)=="[person]","chat: person marker");
 }
 require(chatSpeakerArea(0)==AreaId::Market && chatSpeakerArea(1)==AreaId::Canal && chatSpeakerArea(2)==AreaId::Canal && chatSpeakerArea(3)==AreaId::Market && chatSpeakerArea(4)==AreaId::Canal && chatSpeakerArea(5)==AreaId::Market,"chat: area mapping pinned");
 // --- Npc table 2 (walk-up): every speaker, name and spot agree. ---
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
  DistrictWorld vis=worldWith(1u<<static_cast<unsigned>(spot.area));
  const QuestTargetContext ctxV{&vis,nullptr}, ctxU{&none,nullptr};
  const auto v=resolveQuestTarget(target(TargetKind::Npc,2,i),ctxV);
  const auto u=resolveQuestTarget(target(TargetKind::Npc,2,i),ctxU);
  require(v.resolved && v.name==walkupName(i) && v.area==spot.area && v.hasPosition && v.x==spot.x && v.z==spot.z,"walk-up: visited resolves with the spot position");
  require(u.resolved && u.name==walkupName(i) && !u.hasPosition && u.gated,"walk-up: unvisited keeps the name, suppresses position");
 }
 // --- Npc table 3 (Southbridge): every local, all on Southbridge. ---
 for(int i=0;i<kSouthbridgeNpcCount;i++) {
  const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)];
  DistrictWorld vis=worldWith(1u<<static_cast<unsigned>(AreaId::SouthbridgeStreet));
  const QuestTargetContext ctx{&vis,nullptr};
  const auto r=resolveQuestTarget(target(TargetKind::Npc,3,i),ctx);
  require(r.resolved && r.name==def.name && r.area==AreaId::SouthbridgeStreet && r.hasPosition && r.x==def.x && r.z==def.z,"southbridge: name, area, and position from the def table");
 }
 // --- Npc table 4 (legacy): the key is the name; the area comes from
 // the caller-supplied trigger area; no position ever. ---
 { DistrictWorld vis=worldWith(1u<<static_cast<unsigned>(AreaId::Market));
   const QuestTargetContext ctx{&vis,nullptr,AreaId::Market};
   const auto r=resolveQuestTarget(target(TargetKind::Npc,4,-1,0,"The engineers"),ctx);
   require(r.resolved && r.name=="The engineers" && r.area==AreaId::Market && r.place=="in the Market" && !r.hasPosition,"legacy: key plus trigger area, no position"); }
 { const QuestTargetContext ctx{&all,nullptr,AreaId::Count};
   const auto r=resolveQuestTarget(target(TargetKind::Npc,4,-1,0,"The engineers"),ctx);
   require(r.resolved && r.name=="The engineers" && r.area==AreaId::Count && r.place.empty(),"legacy: no trigger area means no place clause"); }
 { const QuestTargetContext ctx{&none,nullptr,AreaId::Market};
   const auto r=resolveQuestTarget(target(TargetKind::Npc,4,-1,0,"The engineers"),ctx);
   require(r.resolved && r.name=="The engineers" && r.place=="???" && r.gated,"legacy: unvisited trigger area suppresses the place"); }
 // The C2 scrub: a legacy key naming a boss degrades to "Someone".
 { const QuestTargetContext ctx{&all,nullptr,AreaId::Market};
   require(resolveQuestTarget(target(TargetKind::Npc,4,-1,0,"The Kettle Warden"),ctx).name=="Someone","scrub: legacy key naming a boss by display name degrades");
   require(resolveQuestTarget(target(TargetKind::Npc,4,-1,0,"Golden Chicken"),ctx).name=="Someone","scrub: legacy key naming a boss by short name degrades");
   require(resolveQuestTarget(target(TargetKind::Npc,4,-1,0,"The Kettle Warden"),ctx).gated,"scrub: the scrub marks the target gated"); }
 // --- Venue: the three quest venues, visited and unvisited. ---
 { const QuestTargetContext ctx{&all,nullptr};
   const auto c=resolveQuestTarget(target(TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"kuru_kuru_counter"),ctx);
   require(c.resolved && c.name=="Kuru Kuru counter" && c.place=="in the Market" && !c.hasPosition && std::string(c.marker)=="[place]","venue: counter label and place, no position constant exists");
   const auto e=resolveQuestTarget(target(TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"market_entrance"),ctx);
   require(e.resolved && e.name=="Worcester Public Market entrance" && !e.hasPosition,"venue: entrance label, no position constant exists");
   const auto t=resolveQuestTarget(target(TargetKind::Venue,0,static_cast<int>(AreaId::Canal),0,"copper_spoon_canal_table"),ctx);
   require(t.resolved && t.name=="Copper Spoon Ramen table" && t.place=="in the Canal District" && t.hasPosition && t.x==-3.f && t.z==2.4f,"venue: Canal table label, place, and stated position"); }
 { const QuestTargetContext ctx{&none,nullptr};
   const auto c=resolveQuestTarget(target(TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"kuru_kuru_counter"),ctx);
   require(c.resolved && c.name=="???" && c.place=="???" && !c.hasPosition && std::string(c.marker)=="[?]" && c.gated,"venue: unvisited suppresses name and position"); }
 // Venue keys are area-scoped: the same key in the wrong area, an
 // unknown key, and a null key do not resolve.
 { const QuestTargetContext ctx{&all,nullptr};
   require(!resolveQuestTarget(target(TargetKind::Venue,0,static_cast<int>(AreaId::Canal),0,"kuru_kuru_counter"),ctx).resolved,"venue: key in the wrong area does not resolve");
   require(!resolveQuestTarget(target(TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"no_such_venue"),ctx).resolved,"venue: unknown key does not resolve");
   require(!resolveQuestTarget(target(TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,nullptr),ctx).resolved,"venue: null key does not resolve"); }
 // --- Venue arena join: every BossDef arenaId resolves in its map
 // area with the bossVenue label or the district fallback, except
 // Susano, whose arena has no map area and never resolves as a venue.
 for(const auto& def:kBossDefs) {
  const auto area=bossMapArea(def.id);
  const QuestTargetContext ctx{&all,nullptr};
  if(area==AreaId::Count) {
   for(int a=0;a<kWorldAreas;a++) require(!resolveQuestTarget(target(TargetKind::Venue,0,a,0,def.arenaId),ctx).resolved,"venue: the hidden arena never resolves as a venue");
   continue;
  }
  std::string label; bool hasPos=false; float x=0.f,z=0.f;
  require(resolveVenueLabel(area,def.arenaId,label,hasPos,x,z),"venue: every arenaId joins in its map area");
  const char* venue=bossVenue(def.id);
  require(label==(venue!=nullptr?venue:def.district),"venue: label is the venue or the district fallback");
  float sx=0.f,sz=0.f;
  require(hasPos==bossSpotPosition(def.id,sx,sz) && (!hasPos || (x==sx && z==sz)),"venue: arena position is the boss spot position");
  require(!namesAnyBoss(label),"venue: no arena label names a boss");
  // The same arenaId in any other area does not resolve.
  for(int a=0;a<kWorldAreas;a++) if(a!=static_cast<int>(area)) require(!resolveVenueLabel(static_cast<AreaId>(a),def.arenaId,label,hasPos,x,z),"venue: arenaId in the wrong area does not join");
 }
 // --- BossGate: all 19 bosses over discovered x visited, both gate
 // sides, plus the no-gate form. ---
 for(int b=0;b<kBossCount;b++) {
  const auto id=static_cast<BossId>(b);
  const BossDef* def=bossDef(id);
  const auto area=bossMapArea(id);
  for(int disc=0;disc<2;disc++) for(int vis=0;vis<2;vis++) for(int side:{0,-1,1}) {
   BossProgress bp;
   if(disc!=0) { bp.bosses[static_cast<std::size_t>(b)].discovered=true; if(id==BossId::SusanoChicken) bp.susanoDiscovered=true; }
   DistrictWorld w=vis!=0?allVisited():noneVisited();
   const QuestTargetContext ctx{&w,&bp};
   const auto r=resolveQuestTarget(target(TargetKind::BossGate,0,b,side),ctx);
   require(r.resolved && r.area==area && r.gateSide==side,"boss gate: resolves for every boss, discovery, visit, and side");
   require(std::string(r.marker)==(side!=0?"[gate]":"[boss]"),"boss gate: gate marker only with a guarded side");
   if(disc!=0) require(r.name==def->displayName,"boss gate: discovered shows the registry name");
   else {
    require(r.name==undiscoveredBossName(*def) && !namesAnyBoss(r.name),"boss gate: undiscovered shows only the generic form");
    require(r.gated,"boss gate: undiscovered is gated");
   }
   if(area==AreaId::Count) {
    require(r.place.empty() && !r.hasPosition && r.venue.empty(),"boss gate: the hidden arena has no place, venue, or position");
    continue;
   }
   if(vis!=0) {
    require(!r.place.empty() && r.place!="???" && has(r.place,r.areaPhrase),"boss gate: visited shows the composed place clause");
    float sx=0.f,sz=0.f;
    const bool spot=bossSpotPosition(id,sx,sz);
    require(r.hasPosition==(disc!=0 && spot) && (!r.hasPosition || (r.x==sx && r.z==sz)),"boss gate: position only when discovered");
    if(bossVenue(id)!=nullptr) require(r.venue==bossVenue(id) && has(r.place,r.venue),"boss gate: venue label rides the place clause");
    else require(r.venue==def->district,"boss gate: venue-less bosses fall back to the district string");
   } else {
    require(r.place=="???" && r.venue.empty() && !r.hasPosition && r.gated,"boss gate: unvisited suppresses venue, district, and position");
   }
  }
 }
 // Susano discovery: either flag names the boss; neither keeps the
 // generic form. The gate flag alone (no per-boss flag) is the
 // guidance path, so it must name the boss too.
 { BossProgress gateOnlyBosses=bossesWith(-1,true); // only the gate flag set
   const QuestTargetContext gateOnly{&all,&gateOnlyBosses};
   const auto r=resolveQuestTarget(target(TargetKind::BossGate,0,static_cast<int>(BossId::SusanoChicken)),gateOnly);
   require(r.name=="The Susano Chicken","susano: the gate flag alone names the boss"); }
 { BossProgress perBoss; perBoss.bosses[static_cast<std::size_t>(BossId::SusanoChicken)].discovered=true;
   const QuestTargetContext ctx{&all,&perBoss};
   require(resolveQuestTarget(target(TargetKind::BossGate,0,static_cast<int>(BossId::SusanoChicken)),ctx).name=="The Susano Chicken","susano: the per-boss flag alone names the boss"); }
 { const QuestTargetContext ctx{&all,nullptr};
   require(resolveQuestTarget(target(TargetKind::BossGate,0,static_cast<int>(BossId::SusanoChicken)),ctx).name=="A boss","susano: no flag keeps the generic form"); }
 // The F2 dedup branch (district equals the guidance area name). Since
 // the pig bosses moved into the 12-area world, exactly one venue-less
 // boss uses it: the Chashu Emperor, district "Kelley Square" in the
 // Kelley Square area. Pin that set so a registry edit that changes it
 // breaks loudly, and check the branch's output: the place clause is the
 // area phrase alone, never "at Kelley Square, Kelley Square".
 { int dedupBosses=0;
   for(const auto& def:kBossDefs) {
    if(bossVenue(def.id)!=nullptr || bossMapArea(def.id)==AreaId::Count) continue;
    const bool same=std::string(def.district)==guidanceAreaName(bossMapArea(def.id));
    BossProgress seen; seen.bosses[static_cast<std::size_t>(def.id)].discovered=true;
    const auto r=resolveQuestTarget(target(TargetKind::BossGate,0,static_cast<int>(def.id)),QuestTargetContext{&all,&seen});
    require(r.districtIsAreaName==same,"boss gate: the resolver's dedup verdict matches the registry");
    if(same) {
     ++dedupBosses;
     require(def.id==BossId::ChashuEmperor || def.id==BossId::TonkotsuTitan || def.id==BossId::TruffleTyrant,"boss gate: only the pigs' districts are their area names (registry geography)");
     require(r.place==r.areaPhrase,"boss gate: a district that is the area name is not repeated in the place clause");
    } else require(r.place==std::string("at ")+def.district+", "+r.areaPhrase,"boss gate: a distinct district leads the place clause");
   }
   require(dedupBosses==3,"boss gate: the three venue-less pigs take the F2 dedup branch"); }
 // Golden discovered in a visited Market: district fallback place
 // clause, rematch spot position.
 { BossProgress bp=bossesWith(static_cast<int>(BossId::GoldenChicken));
   const QuestTargetContext ctx{&all,&bp};
   const auto r=resolveQuestTarget(target(TargetKind::BossGate,0,static_cast<int>(BossId::GoldenChicken)),ctx);
   require(r.name=="The Golden Chicken" && r.venue=="Worcester Public Market" && r.place=="at Worcester Public Market, in the Market","golden: district fallback place clause");
   require(r.hasPosition && r.x==kGoldenRematchX && r.z==kGoldenRematchZ,"golden: rematch spot position"); }
 // --- Place: all 10 areas, visited and unvisited. ---
 for(int a=0;a<kWorldAreas;a++) {
  const auto area=static_cast<AreaId>(a);
  DistrictWorld vis=worldWith(1u<<static_cast<unsigned>(a));
  const QuestTargetContext ctxV{&vis,nullptr}, ctxU{&none,nullptr};
  const auto v=resolveQuestTarget(target(TargetKind::Place,0,a),ctxV);
  const auto u=resolveQuestTarget(target(TargetKind::Place,0,a),ctxU);
  require(v.resolved && v.name==areaShortName(area) && v.areaName==v.name && std::string(v.marker)=="[area]" && !v.hasPosition,"place: visited names the area from kAreas, no position");
  require(u.resolved && u.name=="???" && std::string(u.marker)=="[?]" && u.gated,"place: unvisited shows ???");
 }
 // Canal naming agreement, pinned (Living Worcester PR3 restored
 // the real name): kAreas, guidance, and phrase vocabulary all say
 // "Canal District". The Technocopia areas differ in case only
 // ("Lobby" vs "lobby"), which the check below pins as the extent.
 require(std::string(areaShortName(AreaId::Canal))=="Canal District" && std::string(guidanceAreaName(AreaId::Canal))=="Canal District" && std::string(areaShortPhrase(AreaId::Canal))=="in the Canal District","canal: all naming tables agree on Canal District");
 require(std::string(areaShortPhrase(AreaId::TechnocopiaLobby))=="in the Technocopia lobby" && std::string(areaShortPhrase(AreaId::TechnocopiaResearch))=="on the Technocopia research floor","canal: the Technocopia case-only differences are pinned");
 auto lowerOf=[](const std::string& s) { std::string out=s; for(char& c:out) if(c>='A' && c<='Z') c=static_cast<char>(c-'A'+'a'); return out; };
 for(int a=0;a<kWorldAreas;a++) {
  const auto area=static_cast<AreaId>(a);
  require(has(lowerOf(areaShortPhrase(area)),lowerOf(guidanceAreaName(area))),"canal: every area agrees across the naming tables, ignoring case");
 }
 // --- Circle: both refs, visited and unvisited, plus bad refs. ---
 { const QuestTargetContext ctx{&all,nullptr};
   const auto c0=resolveQuestTarget(target(TargetKind::Circle,0,0),ctx);
   require(c0.resolved && c0.name=="convergence circle" && c0.area==AreaId::WorcesterCommon && c0.hasPosition && c0.x==kConvergenceX && c0.z==kConvergenceZ && std::string(c0.marker)=="[circle]","circle: convergence circle resolves with the world position");
   const auto c1=resolveQuestTarget(target(TargetKind::Circle,0,1),ctx);
   require(c1.resolved && c1.name=="Miss Ramen" && c1.area==AreaId::SouthbridgeStreet && c1.hasPosition && c1.x==kMissRamenX && c1.z==kMissRamenZ,"circle: Miss Ramen door resolves with the world position"); }
 { const QuestTargetContext ctx{&none,nullptr};
   const auto c=resolveQuestTarget(target(TargetKind::Circle,0,0),ctx);
   require(c.resolved && c.name=="???" && c.place=="???" && !c.hasPosition && c.gated,"circle: unvisited suppresses name and position"); }
 { const QuestTargetContext ctx{&all,nullptr};
   require(!resolveQuestTarget(target(TargetKind::Circle,0,-1),ctx).resolved && !resolveQuestTarget(target(TargetKind::Circle,0,2),ctx).resolved,"circle: unknown refs do not resolve"); }
 // --- Out-of-range refs never resolve, in any kind. ---
 { const QuestTargetContext ctx{&all,nullptr};
   require(!resolveQuestTarget(target(TargetKind::Npc,0,kNpcCount),ctx).resolved,"range: roster ref past the end");
   require(!resolveQuestTarget(target(TargetKind::Npc,0,-1),ctx).resolved,"range: negative roster ref");
   require(!resolveQuestTarget(target(TargetKind::Npc,1,kChatSpeakers),ctx).resolved,"range: chat ref past the end");
   require(!resolveQuestTarget(target(TargetKind::Npc,2,kWalkupSpeakerCount),ctx).resolved,"range: walk-up ref past the end");
   require(!resolveQuestTarget(target(TargetKind::Npc,3,kSouthbridgeNpcCount),ctx).resolved,"range: southbridge ref past the end");
   require(!resolveQuestTarget(target(TargetKind::Npc,5,0),ctx).resolved,"range: unknown NPC table");
   require(!resolveQuestTarget(target(TargetKind::Npc,4,-1,0,nullptr),ctx).resolved,"range: legacy key with no key");
   require(!resolveQuestTarget(target(TargetKind::Venue,0,kWorldAreas,0,"kuru_kuru_counter"),ctx).resolved,"range: venue area past the end");
   require(!resolveQuestTarget(target(TargetKind::BossGate,0,kBossCount),ctx).resolved,"range: boss ref past the end");
   require(!resolveQuestTarget(target(TargetKind::BossGate,0,-1),ctx).resolved,"range: negative boss ref");
   require(!resolveQuestTarget(target(TargetKind::Place,0,kWorldAreas),ctx).resolved,"range: place area past the end");
   require(!resolveQuestTarget(target(TargetKind::Place,0,-1),ctx).resolved,"range: negative place area"); }
 // --- Null context fails closed: nothing visited, nothing discovered. ---
 { const QuestTargetContext ctx{nullptr,nullptr,AreaId::Market};
   require(resolveQuestTarget(target(TargetKind::Venue,0,0,0,"kuru_kuru_counter"),ctx).name=="???","null context: venue suppressed");
   require(resolveQuestTarget(target(TargetKind::BossGate,0,0),ctx).name=="A seal holder","null context: boss generic");
   const auto n=resolveQuestTarget(target(TargetKind::Npc,4,-1,0,"The engineers"),ctx);
   require(n.name=="The engineers" && n.place=="???","null context: person named, place suppressed"); }
 // --- Every shipped record target resolves under full knowledge, and
 // no resolved name, venue, or place names a boss. ---
 { const QuestTargetContext ctx{&all,nullptr,AreaId::Market};
   for(int q=0;q<kQuestCount;q++) {
    const auto* rec=questRecord(q);
    const auto r=resolveQuestTarget(rec->defaultTarget,ctx);
    require(r.resolved,"shipped: every record default target resolves");
    require(!namesAnyBoss(r.name) && !namesAnyBoss(r.venue) && !namesAnyBoss(r.place),"shipped: no resolved display names a boss");
   }
 }
 std::cout<<"r1_resolver: "<<checks<<" checks passed\n";
 return 0;
}

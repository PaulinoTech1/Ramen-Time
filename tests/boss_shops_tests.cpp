// Boss ramen shops (Boss design batch, 2026-12-08 23:40 EST): every
// boss fight takes place inside an actual ramen shop, ordering a
// bowl initiates it, and each arena carries a named differential
// from its boss's name and theme. The PR #21 two-press protection
// and PR #27 companion guard hold in order form: first Confirm
// steps inside and reads the menu, second confirms the order;
// companions never order; one press never starts a fight.
#include <algorithm>
#include <bit>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/boss_shops.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
static void press(Session& s,unsigned slot,unsigned presence=1) {
 auto in=idle(); in[slot].interact=true; s.step(in,presence);
}
// Walk to the counter inside, open the menu, order the signature bowl.
static void orderAtCounter(Session& s,unsigned presence=1) {
 for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++) {
  auto in=idle(); in[0].z=-1.f; in[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f); s.step(in,presence);
 }
 press(s,0,presence); s.step(idle(),presence); press(s,0,presence);
}
int main() {
 // 1. Every boss has a shop: unique shop, chef, signature bowl,
 //    menu line, and named differential. No two bosses share a
 //    differential pattern, so no two fight spaces are the same
 //    layout with a palette swap.
 {
  std::set<std::string> shops,bowls,differentials;
  std::set<int> patterns;
  for(int i=0;i<kBossCount;i++) {
   const auto& s=kBossShopSpecs[static_cast<std::size_t>(i)];
   require(s.id==static_cast<BossId>(i),"shop spec order matches boss registry");
   require(s.shopName&&s.shopName[0]&&s.chefName&&s.chefName[0],"shop and chef named");
   require(s.signatureBowl&&s.signatureBowl[0]&&s.menuLine&&s.menuLine[0],"signature bowl and menu line present");
   require(s.differentialName&&s.differentialName[0]&&s.differentialNote&&s.differentialNote[0],"differential named and explained");
   shops.insert(s.shopName); bowls.insert(s.signatureBowl);
   differentials.insert(s.differentialName);
   patterns.insert(static_cast<int>(s.pattern));
  }
  require(static_cast<int>(shops.size())==kBossCount,"every boss shop is distinct");
  require(static_cast<int>(bowls.size())==kBossCount,"every signature bowl is distinct");
  require(static_cast<int>(differentials.size())==kBossCount,"every arena differential is distinct");
  require(static_cast<int>(patterns.size())==kBossCount,"every differential layout pattern is distinct");
 }
 // 2. The interior reads as a ramen shop for every boss: counter,
 //    menu board, noren, stools, steam pots, shopkeeper behind the
 //    counter. Differential prop geometry differs boss to boss.
 {
  std::set<std::string> geometries;
  for(int i=0;i<kBossCount;i++) {
   const auto id=static_cast<BossId>(i);
   const auto interior=bossShopInterior(id);
   std::set<int> kinds;
   for(const auto& b:interior) kinds.insert(static_cast<int>(b.kind));
   for(auto k:{ShopInteriorKind::Counter,ShopInteriorKind::MenuBoard,ShopInteriorKind::Noren,
               ShopInteriorKind::Stool,ShopInteriorKind::SteamPot,ShopInteriorKind::Shopkeeper,
               ShopInteriorKind::Table,ShopInteriorKind::Lantern})
    require(kinds.count(static_cast<int>(k))==1,"shop interior carries counter, menu, noren, stools, pots, shopkeeper, tables, lanterns");
   const auto props=bossShopDifferentialProps(id);
   std::string key;
   for(const auto& p:props) key+=std::to_string(int(p.x*10))+","+std::to_string(int(p.z*10))+","+std::to_string(int(p.hx*10))+","+std::to_string(int(p.hz*10))+";";
   geometries.insert(key);
  }
  require(static_cast<int>(geometries.size())==kBossCount,"differential prop geometry differs for every boss");
 }
 // 3. Order flow at a regional shop (Glassbeak, Worcester Common):
 //    prompt names the shop and the bowl; first Confirm steps
 //    inside and reads the menu without starting anything; second
 //    Confirm confirms the order and the fight begins inside.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].discovered=true;
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  const std::string prompt=s.bossPromptLines(1);
  require(has(prompt,"The Conservatory"),"prompt names the ramen shop");
  require(has(prompt,"order the 1669 Common Shio Classic"),"prompt names the bowl to order");
  press(s,0);
  require(!s.regionalActive(),"first Confirm (step inside, read menu) does not start the fight");
  require(has(s.ambientText,"Chef Hannah"),"first Confirm meets the chef at the counter");
  require(s.shopVisit.active && has(s.ambientText,"Walk to the counter"),"first Confirm steps inside and teaches walk-to-counter");
  orderAtCounter(s);
  require(s.regionalActive()&&s.regional->id()==BossId::Glassbeak,"ordering at the counter starts the Glassbeak fight");
 }
 // 4. Undiscovered boss: the shop is discoverable, the boss and
 //    bowl stay hidden until the order is confirmed (C2).
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.world.walkers[0]={kPressureHouseX,kPressureHouseZ};
  const std::string prompt=s.bossPromptLines(1);
  require(has(prompt,"ramen shop"),"undiscovered prompt still reads as a ramen shop");
  require(!has(prompt,"Kettle")&&!has(prompt,"Miso"),"undiscovered prompt hides boss and bowl");
  press(s,0);
  require(!s.regionalActive(),"one press inside an undiscovered shop starts nothing");
  require(!has(s.ambientText,"Kettle"),"menu reading hides the undiscovered boss");
  orderAtCounter(s);
  require(s.regionalActive()&&s.regional->id()==BossId::KettleWarden,"ordering at the counter starts the Kettle Warden fight");
 }
 // 5. A companion can never order: companion-slot Confirm at a shop
 //    arms nothing and starts nothing (PR #27 guard, order form).
 {
  HEAP_SESSION(s); s.setSoloOptions(true,false);
  exploreIn(s,AreaId::WorcesterCommon);
  require(s.companions.mask!=0u,"crew companions are active");
  const unsigned comp=static_cast<unsigned>(std::countr_zero(s.companions.mask));
  s.world.walkers[0]={-6.f,-6.f};
  s.world.walkers[comp]={kTruffleHouseX,kTruffleHouseZ};
  press(s,comp); s.step(idle(),1); press(s,comp); s.step(idle(),1); press(s,comp);
  require(!s.regionalActive(),"companion-slot Confirm never orders a fight");
  require(!s.shopVisit.active,"companion-slot Confirm never enters the shop");
 }
 // 6. Truffle Tyrant and Rail Conductor order flows: the named
 //    differentials from Boss's examples carry their own shops.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)].discovered=true;
  s.world.walkers[0]={kTruffleHouseX,kTruffleHouseZ};
  require(has(s.bossPromptLines(1),"The Gilded Ladle"),"Truffle prompt names its tasting room shop");
  press(s,0); require(!s.regionalActive() && s.shopVisit.active,"Truffle first press steps inside");
  orderAtCounter(s);
  require(s.regionalActive()&&s.regional->id()==BossId::TruffleTyrant,"Truffle order confirmation starts the fight");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered=true;
  s.world.walkers[0]={kRailPlatformX,kRailPlatformZ};
  require(has(s.bossPromptLines(1),"Track Two"),"Rail prompt names its station ramen counter");
  press(s,0); require(!s.regionalActive() && s.shopVisit.active,"Rail first press steps inside");
  orderAtCounter(s);
  require(s.regionalActive()&&s.regional->id()==BossId::RailConductor,"Rail order confirmation starts the fight");
 }
 // 7. Golden Chicken rematch prompt orders the four-ajitama bowl
 //    again at the Kuru Kuru counter; Susano's shop spec orders
 //    THE FIFTH BOWL (the ending encounter itself is unchanged).
 {
  const std::string golden=bossShopPromptLine(BossId::GoldenChicken,true);
  require(has(golden,"Kuru Kuru Ramen Counter"),"Golden rematch happens at the Kuru Kuru counter");
  require(has(golden,"Four-Ajitama"),"Golden rematch order is the four-ajitama bowl");
  const auto& susano=bossShopSpec(BossId::SusanoChicken);
  require(std::string(susano.signatureBowl)=="THE FIFTH BOWL","Susano order is THE FIFTH BOWL");
  require(has(bossShopOrderAcceptedLine(BossId::Glassbeak,true),"Shell Shock"),"accepted order carries the Shell Shock weight");
  require(!has(bossShopOrderAcceptedLine(BossId::Glassbeak,false),"Shell Shock"),"accepted order claims no Shell Shock before the loss");
 }
 // Living Worcester PR3: The Harding Kettle name agreement and C2.
 {
  const auto& spec=bossShopSpec(BossId::KettleWarden);
  require(std::string(spec.shopName)=="The Harding Kettle","boss shop spec names The Harding Kettle");
  require(has(bossShopPromptLine(BossId::KettleWarden,true),"Step inside The Harding Kettle"),"discovered prompt names The Harding Kettle");
  const std::string hidden=bossShopPromptLine(BossId::KettleWarden,false);
  require(!has(hidden,"Harding") && !has(hidden,"Marco") && !has(hidden,"Canal Miso"),"undiscovered prompt leaks no name, chef, or bowl (C2)");
  bool district=false;
  for(const auto& shop:kDistrictRamenShops) if(shop.requiredBoss==BossId::KettleWarden) {
   district=true;
   require(std::string(shop.shopName)=="The Harding Kettle","liberated district shop agrees on the name");
   require(has(districtShopPrompt(shop),"Press Confirm to eat at The Harding Kettle"),"liberated eat prompt names The Harding Kettle");
  }
  require(district,"the Canal district shop exists");
  // Interior arrangement differs from the shared Golden geometry
  // while counter/shopkeeper stay in their readable places.
  ShopInteriorVisit v; v.kind=ShopVisitKind::BossShop; v.boss=BossId::KettleWarden; v.active=true;
  const auto kettle=shopVisitInteriorBoxes(v);
  const auto golden=bossShopInterior(BossId::GoldenChicken);
  int differ=0; bool keeper=false,counter=false,bigVessel=false;
  for(std::size_t i=0;i<kettle.size();i++) {
   const auto& a=kettle[i]; const auto& b=golden[i];
   if(a.x!=b.x||a.y!=b.y||a.z!=b.z||a.hx!=b.hx||a.hy!=b.hy) ++differ;
   keeper|=a.kind==ShopInteriorKind::Shopkeeper && a.z<-4.6f;
   counter|=a.kind==ShopInteriorKind::Counter && a.x==b.x && a.z==b.z;
   bigVessel|=a.kind==ShopInteriorKind::SteamPot && a.hx>0.6f;
  }
  require(differ>=8 && keeper && counter && bigVessel,"kettle interior: industrial arrangement, Marco and counter readable");
 }

 // Living Worcester Phase C: the venue identity registry is the
 // single home for venue names. Every boss venue's registry name
 // equals its boss-shop name and (where one exists) its liberated
 // district-shop name, so Priya/Hannah/Dev cannot rename on
 // liberation and no two venues share a name (the Union Express
 // collision). Entrance centres are the real boss triggers, and
 // district-shop indices are the existing save indices, unmoved.
 {
  require(kVenueRegistry.size()==22,"registry covers 19 boss venues plus Miss Ramen, Betty's, and the Tasting Hall");
  std::set<std::string> names,ids;
  for(const auto& v:kVenueRegistry) {
   require(names.insert(v.name).second,"no two venues share a player-facing name");
   require(ids.insert(v.id).second,"venue ids are unique");
   require(v.descriptor && v.descriptor[0] && v.mapWhere && v.mapWhere[0],"every venue carries a separate descriptor and map position");
   if(v.boss!=BossId::Count) {
    require(std::string(bossShopSpec(v.boss).shopName)==v.name,"boss-shop name equals registry name");
    require(venueForBoss(v.boss)==&v,"boss lookup returns its venue");
    float sx=0,sz=0;
    if(bossSpotPosition(v.boss,sx,sz)) {
     require(v.entranceX==sx && v.entranceZ==sz,"registry entrance is the real boss trigger");
     require(v.area==bossMapArea(v.boss),"registry district is the boss map district");
    } else {
     require(v.boss==BossId::SusanoChicken && v.area==AreaId::Count,"only the hidden counter has no street entrance");
    }
   }
   if(v.districtShop>=0) {
    const auto& shop=kDistrictRamenShops[static_cast<std::size_t>(v.districtShop)];
    require(std::string(shop.shopName)==v.name,"liberated district-shop name equals registry name");
    require(shop.area==v.area,"district shop stands in the registry district");
    require(venueForDistrictShop(v.districtShop)==&v,"district-shop lookup returns its venue");
    if(v.boss!=BossId::Count) require(shop.requiredBoss==v.boss || shop.requiredBoss==BossId::Count,"district shop liberation boss is the venue boss, or always open at the boss venue (Footbridge)");
   }
  }
  for(int b=0;b<kBossCount;b++) require(venueForBoss(static_cast<BossId>(b))!=nullptr,"every boss has exactly one venue");
  for(int i=0;i<kDistrictShopCount;i++) require(venueForDistrictShop(i)!=nullptr,"every district shop belongs to a venue");
  // Save compatibility pins: district-shop order is the tasted-mask
  // order in old saves; Phase C renames strings only.
  require(kDistrictShopCount==18,"district shop count 18 after Boss 2026-12-15 liberated-service append (indices 0-11 unmoved, 12-17 appended)");
  require(kDistrictRamenShops[2].requiredBoss==BossId::CensusHen && std::string(kDistrictRamenShops[2].shopName)=="Ledger & Ladle","Priya keeps Ledger & Ladle after liberation, index 2 unmoved");
  require(kDistrictRamenShops[3].requiredBoss==BossId::Glassbeak && std::string(kDistrictRamenShops[3].shopName)=="The Conservatory","Hannah keeps The Conservatory after liberation, index 3 unmoved");
  require(kDistrictRamenShops[6].requiredBoss==BossId::LatticeBantam && std::string(kDistrictRamenShops[6].shopName)=="Dead City Midnight Broth Stand","Dev keeps the Dead City stand name, index 6 unmoved");
  require(std::string(bossShopSpec(BossId::LatticeBantam).signatureBowl)==std::string(kDistrictRamenShops[6].signatureBowl),"Dev serves one bowl in both states");
  require(std::string(bossShopSpec(BossId::RailConductor).shopName)=="Track Two","the rail venue alone owns Track Two");
 }

 // Living Worcester Phase D discoverability (D1 Portland/Common,
 // D2 citywide): every frame venue has a visible
 // entrance frame at its functional trigger in the actual registry
 // scene data: posts flank a clear approach lane, sign over the
 // lintel, menu board beside the approach inside the trigger disc,
 // threshold at the centre, accent silhouette present, and posts/menu visual dressing (traversal contract). The approach point south of
 // the frame is inside the trigger and outside every collider, so
 // a player walking to the visible door receives the prompt.
 {
  const char* d1[]={"ledger_and_ladle","track_two","the_lantern_house",
   "the_conservatory","the_proof_kitchen","the_bell_chamber","the_gilded_ladle",
   "vessel_nine","the_peanut","the_reading_room","dead_city_midnight_broth_stand",
   "vernon_hill_wok_hei","regatta_point_brine_shack","the_orchard_shed",
   "the_footbridge","shrewsbury_exchange_noodle_bar","restaurant_row_tasting_hall"};
  for(const char* id:d1) {
   const auto* v=venueById(id);
   require(v!=nullptr,"frame venue in registry");
   const auto frame=venueEntranceBoxes(*v);
   require(frame.count>=9,"entrance frame carries posts, lintel, sign, menu, threshold, accent");
   int posts=0,accents=0; bool sign=false,menu=false,threshold=false;
   for(int i=0;i<frame.count;i++) {
    const auto& b=frame.boxes[static_cast<std::size_t>(i)];
    if(b.kind==VenueEntranceBoxKind::Post) {
     posts++;
     // Posts are visual dressing (see living_worcester.h): the
     // traversal contract outranks imposing thin frame posts.
     require(std::fabs(std::fabs(b.x-v->entranceX)-0.99f)<0.01f,"posts flank the approach lane");
    }
    if(b.kind==VenueEntranceBoxKind::Accent) accents++;
    if(b.kind==VenueEntranceBoxKind::Sign) sign=b.y>2.3f;
    if(b.kind==VenueEntranceBoxKind::MenuBoard && b.hy>0.2f) {
     menu=true;
     const float dx=b.x-v->entranceX,dz=b.z-v->entranceZ;
     require(dx*dx+dz*dz<=4.f,"menu board stands inside the trigger disc");
     // Menu board likewise visual dressing beside the lane.
    }
    if(b.kind==VenueEntranceBoxKind::Threshold)
     threshold=std::fabs(b.x-v->entranceX)<0.01f && std::fabs(b.z-v->entranceZ)<0.01f;
   }
   require(posts==2 && accents>=1 && sign && menu && threshold,"door, sign, menu, threshold, and accent all present");
   // Approach: at least one standable point inside the disc on
   // the lane centreline or its shoulders (counter venues like
   // the Footbridge kiosk and Tasting Hall are approached from
   // the side of their own counter).
   bool approach=false;
   for(float off:{0.9f,-0.9f}) for(float side:{0.f,0.8f,-0.8f}) {
    const float ax=v->entranceX+side,az=v->entranceZ+off;
    bool clear=true;
    for(const auto& c:kPropColliders) if(c.area==v->area) {
     const float cx=ax-c.x,cz=az-c.z,rr=c.r+0.32f;
     if(cx*cx+cz*cz<=rr*rr) clear=false;
    }
    if(clear) approach=true;
   }
   require(approach,"a clear approach point exists inside the interaction disc");
   // Interior identity differs from the shared Golden geometry
   // (boss venues; the Tasting Hall is an open eat counter).
   if(v->boss==BossId::Count) continue;
   ShopInteriorVisit visit; visit.kind=ShopVisitKind::BossShop; visit.boss=v->boss; visit.active=true;
   const auto boxes=shopVisitInteriorBoxes(visit);
   const auto golden=bossShopInterior(BossId::GoldenChicken);
   int differ=0;
   for(std::size_t i=0;i<boxes.size();i++)
    if(boxes[i].x!=golden[i].x||boxes[i].y!=golden[i].y||boxes[i].z!=golden[i].z||
       boxes[i].hx!=golden[i].hx||boxes[i].hy!=golden[i].hy||boxes[i].hz!=golden[i].hz) differ++;
   require(differ>=3,"interior dressing differs by venue family");
  }
  const auto* bell=venueById("the_bell_chamber");
  require(bell && std::fabs(bell->entranceX)<=kWalkBoundX && std::fabs(bell->entranceZ)<=kWalkBoundZ,
   "Bell Chamber trigger centre is standable inside the walk bounds");
 }
 // Living Worcester remaining-items: registry geography and chef
 // identity. The district string names the district the trigger
 // stands in (guidanceAreaName form), never a thematic home
 // institution elsewhere in the city; Union Station and the
 // Worcester Public Market are the two honest exceptions (the
 // landmark itself stands at the trigger). Chef names are unique
 // per venue except Geno, Tenka Manmen no Hasha · Ajitama Musō no
 // Shinsen, who cooks at his two counters; June cooks only at
 // Miss Ramen.
 {
  std::set<std::string> chefs;
  for(int b=0;b<kBossCount;b++) {
   const auto id=static_cast<BossId>(b);
   const auto* def=bossDef(id);
   require(def!=nullptr,"boss def present");
   if(id!=BossId::SusanoChicken && id!=BossId::RailConductor && id!=BossId::GoldenChicken)
    require(std::string(def->district)==guidanceAreaName(bossMapArea(id)),
     "registry district is the district the trigger stands in");
   const std::string chef=bossShopSpec(id).chefName;
   if(id!=BossId::SusanoChicken)
    require(chefs.insert(chef).second,"no chef cooks at two venues (June duplication closed)");
  }
  require(std::string(bossShopSpec(BossId::OrchardHen).chefName)=="Chef Hazel",
   "the Orchard Shed chef is Hazel, not Miss Ramen June");
 }
 std::cout<<"boss_shops: "<<checks<<" checks passed\n";
 return 0;
}

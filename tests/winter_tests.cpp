#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool value,const char* message) { ++checks; if(!value) { std::cerr<<"winter assertion failed: "<<message<<'\n'; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
ramen::DistrictWorld canal(int serial=1) { ramen::DistrictWorld w; w.exploring=true; w.area=ramen::AreaId::Canal; w.visited=3; w.visits[1]=serial; w.walkers[0]={-3.f,2.4f}; w.refresh(); return w; }
ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; return s; }
void observe(ramen::WinterRomance& r,const ramen::DistrictWorld& world) {
 require(r.open(world,1),"nearby eligible moment opens via existing Narrative");
 for(int t=0;t<ramen::kCounterMinTicks;t++) r.step(idle(),1,world);
 auto in=idle(); in[0].interact=true; r.step(in,1,world);
 require(!r.progress.active && ramen::validWinter(r),"existing acknowledgement closes valid modular moment");
}
void reject(const std::string& text) { ramen::WinterRomance r; const auto old=ramen::saveWinter(r); require(!ramen::loadWinter(text,r),"corrupt/future/semantic story record rejected"); require(ramen::saveWinter(r)==old,"reject is transactional"); }
std::string signedPayload(const std::string& p) { return "RTWINTER 1 "+std::to_string(ramen::mealHash(p))+"\n"+p; }
std::array<std::string,8> records(const ramen::Session& s) { return {{ramen::saveArenaState(s.arena),ramen::saveOpeningState(s.opening),ramen::saveMealState(s.meal),ramen::saveNarrative(s.story),ramen::saveCat(s.cat),ramen::saveWeather(s.weather),ramen::saveWorld(s.world),ramen::saveWinter(s.winter)}}; }
}
int main() {
 using namespace ramen;
 { // Empty RTWINTER1 records precede the player's first Canal visit.
  WinterRomance legacyFresh; std::ostringstream oldPayload; oldPayload.imbue(std::locale::classic());
  oldPayload<<legacyFresh.lastCanalVisit<<' '<<0;
  for(int date:legacyFresh.moments) oldPayload<<' '<<date;
  oldPayload<<' '<<std::quoted(saveNarrative(legacyFresh.progress))<<' '<<std::quoted(saveCat(legacyFresh.stray));
  WinterRomance migratedFresh;
  require(loadWinter(signedPayload(oldPayload.str()),migratedFresh),"empty RTWINTER1 migrates before first Canal visit");
  require(validWinter(migratedFresh) && migratedFresh.progress.visits==0 && !migratedFresh.continuation.ready,"migration cannot mark an unvisited Year Two story ready");
 }

 require(validateStoryDefinitions(kWinterStory,kCustomerTransitions),"module reuses existing six-node Narrative protocol");
 WinterRomance autumn;
 WinterRomance r; require(validWinter(r) && RomanceCat::id!=MarketCat::id && r.stray.adopter==-1,"old-save module defaults and distinct NPC stray identity");
 DistrictWorld market; market.enter(1); require(!r.open(market,1) && !r.open(canal(),0),"Market and absent players cannot encounter romance");
 auto world=canal(); r.arrive(1); const auto visit=saveWinter(r); r.arrive(1); require(saveWinter(r)==visit,"repeat ticks/restore serial cannot farm calendar or care");
 world.walkers[0]={5,0}; require(!r.open(world,1),"distance condition enforced"); world=canal();
 auto disconnected=idle(); disconnected[0].connected=false; disconnected[0].collect=true; r.step(idle(),1,world); r.step(disconnected,1,world); require(!r.progress.active,"disconnected Square cannot start moment");
 disconnected[0].connected=true; disconnected[0].cancel=true; r.step(disconnected,1,world); require(!r.progress.active,"cancelled player cannot start moment");
 // Exercise real Square edge and held-confirm guards, not a new engine's acknowledgement.
 r.step(idle(),1,world); auto square=idle(); square[0].collect=true; r.step(square,1,world); require(r.progress.active,"Square near Canal table opens narrative");
 auto held=idle(); held[0].interact=true; for(int t=0;t<60;t++) r.step(held,1,world); require(r.progress.stage==0,"held confirmation at entry cannot skip moment");
 r.step(idle(),1,world); r.step(held,1,world); require(r.progress.stage==1 && r.moments[0]==1,"release/confirm acknowledges first winter meeting");
 observe(r,world); require(r.progress.stage==1,"reread cannot advance twice on same visit");
 for(int serial=2;serial<=13;serial++) {
  world=canal(serial); r.arrive(serial);
  const int before=r.progress.stage;
  if(r.eligible()) observe(r,world); else require(!r.open(world,1),"wrong season or insufficient household bond blocks new scene");
  require(r.progress.stage<=before+1 && validWinter(r),"one gradual moment maximum per distinct visit");
  WinterRomance copy; require(loadWinter(saveWinter(r),copy) && saveWinter(copy)==saveWinter(r),"each seasonal stage and NPC cat persist/restore exactly");
  if(serial==4) require(r.progress.stage==4 && romanceSeason(serial)==RomanceSeason::Spring,"spring shared-home moment follows three winter meetings");
  if(serial==6) require(r.stray.relationships[0].trust>0 && !r.householdAdopted,"offscreen shared-cat care progresses in summer without player dialogue");
  if(serial==10) {
   require(r.progress.stage==5 && r.householdAdopted && r.stray.befriended(0),"autumn adoption belongs to NPC household, not player/Market cat");
   r.progress.talk(); const auto text=winterText(r,world,1);
   require(text.find(kCatSafetyNotice)!=std::string::npos && text.find("cat-safe ramen")!=std::string::npos && text.find("never their human broth")!=std::string::npos,"adoption scene displays exact safety notice and safe fictional bowl");
   r.progress.close(); autumn=r;
  }
 }
 require(r.progress.complete() && r.householdAdopted && r.moments[5]==13 && romanceYear(r.moments[5])>romanceYear(r.moments[4]),"positive following-winter epilogue completes all six moments");
 require(std::string(kWinterStory[5].text).find("positive ending")!=std::string::npos,"complete story does not force tragedy");
 // Phase D: a second story year appends six more moments on the same shared
 // calendar (Summer, Autumn, Winter, Spring, Autumn, Winter). The first arc
 // is byte-identical; Year Two starts only after it completes.
 {
  auto observeYearTwo=[&](ramen::WinterRomance& w,const ramen::DistrictWorld& world) {
   require(w.open(world,1),"nearby eligible Year Two moment opens via existing Narrative");
   for(int t=0;t<ramen::kCounterMinTicks;t++) w.step(idle(),1,world);
   auto in=idle(); in[0].interact=true; w.step(in,1,world);
   require(!w.continuation.active && ramen::validWinter(w),"Year Two acknowledgement closes valid modular moment");
  };
  require(r.continuation.stage==0 && r.moments2==std::array<int,6>{},"Year Two starts empty when the first arc completes");
  require(!r.eligibleYearTwo(),"Year Two is not eligible in the epilogue's winter (it needs summer)");
  for(int serial=14;serial<=37;serial++) {
   world=canal(serial); r.arrive(serial);
   const int before=r.continuation.stage;
   if(r.eligibleYearTwo()) observeYearTwo(r,world);
   else {
    // Wrong season: opening shows the first arc's epilogue reread, not a Year Two moment.
    require(r.open(world,1),"epilogue reread still opens when Year Two is not eligible");
    require(r.progress.active && !r.continuation.active,"the reread is the first arc's epilogue, not Year Two");
    require(r.continuation.stage==before,"no Year Two moment advances out of season");
    r.progress.close();
   }
   require(r.continuation.stage<=before+1 && validWinter(r),"one gradual Year Two moment maximum per distinct visit");
   WinterRomance copy; require(loadWinter(saveWinter(r),copy) && saveWinter(copy)==saveWinter(r),"each Year Two stage persists/restores exactly");
   if(serial==19) require(r.continuation.stage==1 && romanceSeason(serial)==RomanceSeason::Summer,"second summer opens Year Two after the epilogue");
   if(serial==22) require(r.continuation.stage==2 && romanceSeason(serial)==RomanceSeason::Autumn,"the shelf, again, follows in autumn");
   if(serial==25) require(r.continuation.stage==3 && romanceSeason(serial)==RomanceSeason::Winter,"a quiet anniversary follows in winter");
   if(serial==28) require(r.continuation.stage==4 && romanceSeason(serial)==RomanceSeason::Spring,"spring, again, follows in the third year");
   if(serial==34) require(r.continuation.stage==5 && romanceSeason(serial)==RomanceSeason::Autumn,"Pip's second home follows in autumn");
  }
  require(r.continuation.complete() && r.moments2[5]==37 && romanceYear(r.moments2[5])>romanceYear(r.moments2[4]),"another winter's bowls completes Year Two in a later winter");
  require(std::string(kWinterYearTwo[5].text).find("positive ending")!=std::string::npos,"Year Two ends ordinary and positive, not tragic");
  const auto yearTwoSave=saveWinter(r);
  WinterRomance restored2; require(loadWinter(yearTwoSave,restored2) && restored2.continuation.complete() && restored2.moments2==r.moments2,"completed Year Two survives reload");
  // RTWINTER 1 migration: an old record loads with an empty Year Two arc
  // on the shared calendar.
  {
   std::ostringstream old; old.imbue(std::locale::classic()); old<<r.lastCanalVisit<<' '<<(r.householdAdopted?1:0);
   for(int date:r.moments) old<<' '<<date;
   WinterRomance base; base.arrive(1); // a first-arc-only record to migrate from
   // Build a genuine v1 payload from the first arc's own state.
   WinterRomance v1; for(int s2=1;s2<=13;s2++) { world=canal(s2); v1.arrive(s2); if(v1.eligible()) observe(v1,world); }
   const std::string v1payload=[&]{
    std::ostringstream o; o.imbue(std::locale::classic()); o<<v1.lastCanalVisit<<' '<<(v1.householdAdopted?1:0);
    for(int date:v1.moments) o<<' '<<date;
    Narrative durable=v1.progress; durable.close();
    o<<' '<<std::quoted(saveNarrative(durable))<<' '<<std::quoted(saveCat(v1.stray));
    return o.str();
   }();
   const std::string v1record="RTWINTER 1 "+std::to_string(mealHash(v1payload))+"\n"+v1payload;
   WinterRomance migrated; require(loadWinter(v1record,migrated) && migrated.progress.complete() && migrated.continuation.stage==0 && migrated.continuation.visits==migrated.progress.visits && migrated.moments2==std::array<int,6>{},"RTWINTER 1 migrates: first arc intact, Year Two empty on the shared calendar");
   require(saveWinter(migrated).rfind("RTWINTER 2 ",0)==0,"a migrated record re-saves as RTWINTER 2");
  }
  // The Year Two epilogue can be reread after completion, like the first.
  r.continuation.talk(); const auto y2text=winterText(r,world,1);
  require(y2text.find("Another winter's bowls")!=std::string::npos && y2text.find("Year Two")!=std::string::npos,"Year Two epilogue rereads with its own header");
  r.continuation.close();
  // Rejects: a Year Two ledger that claims a moment before the first arc ends, or out of season.
  {
   auto bad=r; bad.moments2[0]=5; require(![&]{ WinterRomance c; return loadWinter(saveWinter(bad),c); }(),"Year Two moment dated before the first arc ends is rejected");
   bad=r; bad.moments2[0]=16; require(![&]{ WinterRomance c; return loadWinter(saveWinter(bad),c); }(),"Year Two moment in the wrong season is rejected");
   bad=r; bad.continuation.visits=1; require(![&]{ WinterRomance c; return loadWinter(saveWinter(bad),c); }(),"Year Two visit count diverging from the shared calendar is rejected");
  }
 }
 const auto adopted=saveWinter(r); WinterRomance restored; require(loadWinter(adopted,restored) && restored.householdAdopted && restored.progress.complete(),"completed household/adoption survives reload");
 const auto safeBefore=saveCat(r.stray); require(r.offerFood(CatFood::OrdinaryRamen)==CatResult::Unsafe && saveCat(r.stray)==safeBefore,"ordinary human ramen impossible even through story cat API");
 WinterRomance food; food.arrive(1); food.stray.hunger=55; require(food.offerFood(CatFood::FictionalSafe)==CatResult::Fed && food.stray.hunger==25,"NPC bowl uses existing safe-only cat feed behavior");
 require(winterText(r,market,1).empty(),"romance presentation stays in Canal District");
 for(std::size_t i=0;i<adopted.size();i++) { auto bad=adopted; bad[i]=bad[i]=='8'?'7':'8'; reject(bad); }
 reject(""); reject(std::string(4097,'x')); reject("RTWINTER 2 0\n0"); reject(adopted.substr(0,adopted.size()-1));
 auto payload=adopted.substr(adopted.find('\n')+1); reject(signedPayload(payload+" trailing"));
 auto bad=r; bad.householdAdopted=false; reject(saveWinter(bad)); bad=r; bad.moments[4]=9; reject(saveWinter(bad)); bad=r; bad.moments[5]=12; reject(saveWinter(bad)); bad=r; bad.moments[1]=bad.moments[0]; reject(saveWinter(bad)); bad=r; bad.stray.adopter=0; reject(saveWinter(bad)); bad=r; bad.stray.customerShared=true; reject(saveWinter(bad)); bad=r; bad.stray.relationships[1].trust=3; reject(saveWinter(bad)); bad=r; bad.stray.relationships[0].trust=59; reject(saveWinter(bad)); bad=r; bad.lastCanalVisit=100001; reject(saveWinter(bad)); bad=r; bad.progress.events=0; reject(saveWinter(bad));
 bad=autumn; bad.progress.ready=true; reject(saveWinter(bad)); bad=autumn; bad.arrive(11); bad.progress.ready=false; reject(saveWinter(bad));
 // Open dialogue is deliberately ephemeral on restore; held input still cannot acknowledge.
 WinterRomance modal; modal.arrive(1); world=canal(); require(modal.open(world,1),"modal fixture"); require(loadWinter(saveWinter(modal),restored) && !restored.progress.active && restored.progress.ready,"restore closes modal but keeps unread moment"); require(restored.open(world,1),"unread moment can reopen"); for(int t=0;t<60;t++) restored.step(held,1,world); require(restored.progress.stage==0,"restored hold never skips");
 Session fresh; require(!fresh.openWinter(1),"opening cannot be bypassed with story button"); fresh.opening=MarketOpening::afterOrder(); fresh.world=canal(); require(!fresh.openWinter(1),"live fight cannot be bypassed");
 Session session=ready(); session.world=canal(); session.winter=r; session.winter.progress.close(); const auto oldCat=saveCat(session.cat),oldStory=saveNarrative(session.story),oldMeal=saveMealState(session.meal),oldArena=saveArenaState(session.arena);
 require(session.openWinter(1),"completed Canal module can reread epilogue"); const auto walkers=saveWorld(session.world); Weather expected=session.weather;
 for(int t=0;t<60;t++) { auto in=held; in[0].x=1; session.step(in,1); expected.step(); }
 require(saveWorld(session.world)==walkers && saveWeather(session.weather)==saveWeather(expected),"dialogue freezes walking/gates but not weather"); session.winter.progress.close();
 require(saveCat(session.cat)==oldCat && saveNarrative(session.story)==oldStory && saveMealState(session.meal)==oldMeal && saveArenaState(session.arena)==oldArena,"romance and NPC adoption never mutate original Market systems/economy/checkpoint");
 const auto romanceSave=saveWinter(session.winter); session.world.unload(); require(saveWinter(session.winter)==romanceSave,"world detail eviction cannot drop household/adoption/story"); session.world.refresh(); session.restartFight(1); require(!session.winter.progress.active && session.winter.householdAdopted && !session.world.exploring,"rematch closes modal, preserves relationship/home");
 // Full Session gate routing creates one arrival; reloading the same world does not create another.
 Session travel=ready(); require(travel.beginExploration(1),"postfight exploration"); travel.world.walkers[0]={6.5f,0}; travel.world.gateCooldown=0; travel.step(idle(),1); auto cross=idle(); cross[0].interact=true; travel.step(cross,1);
 require(travel.world.area==AreaId::Canal && travel.winter.progress.visits==1,"actual connected-world travel drives story visit");
 Session resumed=ready(); require(resumed.restoreWorldState(saveWorld(travel.world)) && loadWinter(saveWinter(travel.winter),resumed.winter),"world and module restored alongside old records"); resumed.step(idle(),1); require(resumed.winter.progress.visits==1,"restored Canal serial does not advance season");
 travel.world.walkers[0]={-3,2.4f}; travel.step(idle(),1); travel.step(square,1); require(travel.winter.progress.active,"Session Square routes to Canal narrative"); travel.winter.progress.close();
 // Long profiled/unprofiled streaming replay keeps all eight records identical, including new module.
 Session a=ready(); a.beginExploration(15); a.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].defeated=true; a.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true; // gate guards and ambushes: the soak oscillates Market/Canal through the Canal west gate, which the Titan guards, and open-gate ambushes pick the destination's undefeated boss (the Kettle Warden for the Canal). Its random input never confirms or dodges an ambush, so the Canal's bosses are beaten in setup: the soak measures record identity and winter visits, not gate blocks or ambushes (the copy below inherits it)
 Session b=a; Profiler profiler; profiler.enabled=true;
 std::uint32_t seed=531;
 for(int t=0;t<20000;t++) {
  auto in=idle(); seed=seed*1664525u+1013904223u;
  for(unsigned i=0;i<4;i++) { in[i].x=(seed&(1u<<i))?1.f:-1.f; in[i].z=(seed&(16u<<i))?.7f:-.7f; }
  if(t%700==0) { for(auto* s:{&a,&b}) { const auto& def=kAreas[static_cast<std::size_t>(s->world.area)]; const bool goEast=s->world.area==AreaId::Market || s->world.area==AreaId::PortlandStreet || s->world.area==AreaId::WorcesterCommon || s->world.area==AreaId::NorwichStreet; const float gx=goEast?(def.east!=AreaId::Count?def.eastGateX:def.westGateX):(def.west!=AreaId::Count?def.westGateX:def.eastGateX); s->world.walkers[0]={gx,0}; s->world.gateCooldown=0; } in[0].x=in[0].z=0; in[0].interact=true; } // direction by area (same endpoint trap as the world soak: always-east strands the party in a Kelley/Southbridge loop and Canal visits stall)
  a.step(in,15,&profiler); b.step(in,15);
  require(validWinter(a.winter) && validWorld(a.world),"soak stays bounded/corrupt-rejectable");
  if(t%100==0) { require(records(a)==records(b),"profiling cannot affect any of eight gameplay records"); const auto before=saveWinter(a.winter); a.world.unload(); require(saveWinter(a.winter)==before,"soak residency eviction preserves module"); a.world.refresh(15); WinterRomance copy; require(loadWinter(before,copy) && saveWinter(copy)==before,"soak module exact roundtrip"); }
 }
 require(a.winter.progress.visits>5 && a.winter.progress.stage==0,"seasons advance across visits even without watching; no forced plot acknowledgement");
 require(!Profiler{}.enabled,"profiler stays opt-in/default OFF");
 std::cout<<"winter checks="<<checks<<" PASS; six existing-engine moments plus six Year Two moments, seasonal Canal conditions, NPC household cat-safe adoption, RTWINTER2 persistence/corrupt rejection with RTWINTER1 migration; no device tests\n";
}
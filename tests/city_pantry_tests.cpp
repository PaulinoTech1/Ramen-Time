// City Pantry (exploration 2026-12-13): eight district vendors with
// their own hours hand a level-gated noodle or broth to present
// players who lack it. Pinned here: the table (one vendor per
// district, distinct ingredients that leveling still grants, every
// hour of the day covered), placement against the LIVE routing and
// guide prompt (shops closed and open), the gift (present players
// only, once, then rotating lines), the closed-stall sign, the rain
// vendor, and the level fallback.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/session.h"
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
static void settle(Session& s,unsigned presence) { s.step(idle(),presence); s.step(idle(),presence); }
static bool owns(const PlayerLoadout& l,const char* id) { const int i=ingredientIndex(id); return i>=0 && (l.ownedIngredients&(1u<<static_cast<unsigned>(i)))!=0; }
// A minute of day inside the vendor's window (the middle hour).
static int openMinute(const PantryVendorDef& v) {
 if(v.hours==PantryHours::RainOnly) return 12*60;
 const int len=(v.closeHour-v.openHour+24)%24;
 return ((v.openHour+len/2)%24)*60+10;
}
static int closedMinute(const PantryVendorDef& v) {
 if(v.hours==PantryHours::RainOnly) return 12*60;
 return ((v.closeHour+1)%24)*60+10;
}
static void setRain(Session& s,bool rain) { s.weather.phase=rain?WeatherPhase::Rain:WeatherPhase::Clear; s.weather.phaseTicks=0; }
static void prepare(Session& s,int v,bool liberated,bool open,unsigned presence) {
 const auto& def=kPantryVendors[static_cast<std::size_t>(v)];
 exploreIn(s,def.area,presence);
 if(liberated) for(auto& b:s.bossProgress.bosses) b.defeated=true;
 s.clock.minuteOfDay=open?openMinute(def):closedMinute(def);
 setRain(s,def.hours==PantryHours::RainOnly && open);
 for(unsigned p=0;p<12;p++) if((presence&(1u<<p))!=0) s.world.walkers[p]={def.x,def.z};
 settle(s,presence);
}
int main() {
 // --- The table. ---
 const char* levelGated[8]={"thin_alkaline_noodles","paitan_broth","thick_wavy_noodles","tonkotsu_broth","high_hydration_noodles","chicken_broth","firm_low_hydration_noodles","vegetable_broth"};
 std::set<std::string> ids; std::set<int> areas; std::set<std::string> names;
 for(int v=0;v<kPantryVendorCount;v++) {
  const auto& d=kPantryVendors[static_cast<std::size_t>(v)];
  require(pantryIngredientIndex(v)>=0,std::string(d.name)+" holds a catalog ingredient");
  bool gated=false; for(const char* g:levelGated) if(std::string(g)==d.ingredientId) gated=true;
  require(gated,std::string(d.name)+"'s ingredient is one leveling also grants (nobody is locked out)");
  ids.insert(d.ingredientId); areas.insert(static_cast<int>(d.area)); names.insert(d.name);
  require(d.area!=AreaId::TechnocopiaLobby && d.area!=AreaId::TechnocopiaResearch,"vendors stand outdoors, where rain and hours mean something");
  require(std::abs(d.x)<kWalkBoundX && std::abs(d.z)<kWalkBoundZ,std::string(d.name)+" stands inside the walk bounds");
  for(const auto& c:kPropColliders) if(c.area==d.area) { const float dx=d.x-c.x,dz=d.z-c.z; require(dx*dx+dz*dz>(c.r+0.6f)*(c.r+0.6f),std::string(d.name)+" stands clear of prop colliders"); }
  require(std::string(d.lines[2]).find(kPantryVendors[static_cast<std::size_t>((v+1)%kPantryVendorCount)].name)!=std::string::npos,std::string(d.name)+"'s rumor names the next vendor in the ring");
  require(std::string(d.closedLine).find(d.name)!=std::string::npos,std::string(d.name)+"'s closed sign names them");
 }
 require(ids.size()==8 && areas.size()==8 && names.size()==8,"eight vendors, eight districts, eight distinct ingredients");
 for(int h=0;h<24;h++) {
  bool any=false;
  for(const auto& d:kPantryVendors) if(pantryVendorOpen(d,h,false)) any=true;
  require(any,"some vendor is open at hour "+std::to_string(h)+" in dry weather");
 }
 require(pantryVendorOpen(kPantryVendors[7],22,false) && pantryVendorOpen(kPantryVendors[7],2,false) && !pantryVendorOpen(kPantryVendors[7],3,false) && !pantryVendorOpen(kPantryVendors[7],12,false),"Abe's window wraps past midnight, 9 PM to 3 AM");
 require(pantryVendorOpen(kPantryVendors[4],12,true) && !pantryVendorOpen(kPantryVendors[4],12,false),"Hollis opens in felt rain only");
 require(pantryHoursPhrase(kPantryVendors[0])=="6 AM to 11 AM" && pantryHoursPhrase(kPantryVendors[7])=="9 PM to 3 AM" && pantryHoursPhrase(kPantryVendors[4])=="in the rain","hours read in 12-hour time");
 // --- Placement against the live routing, shops closed and open. ---
 for(int v=0;v<kPantryVendorCount;v++) for(int lib=0;lib<2;lib++) for(int open=0;open<2;open++) {
  const auto& d=kPantryVendors[static_cast<std::size_t>(v)];
  const std::string tag=std::string(d.name)+(lib?" (liberated)":" (occupied)")+(open?" open":" closed");
  const float offs[9][2]={{0,0},{1.2f,0},{-1.2f,0},{0,1.2f},{0,-1.2f},{0.85f,0.85f},{-0.85f,0.85f},{0.85f,-0.85f},{-0.85f,-0.85f}};
  for(const auto& o:offs) {
   HEAP_SESSION(s);
   prepare(s,v,lib,open,1);
   s.world.walkers[0]={d.x+o[0],d.z+o[1]};
   require(s.pantryOpen(v)==(open!=0),tag+": the clock and weather open the stall as authored");
   const auto guide=s.explorationGuideText(1);
   require(guide.find(playerLabel(0)+": "+pantryPrompt(v,open!=0))!=std::string::npos,tag+": the guide prompts the vendor at offset ("+std::to_string(o[0])+","+std::to_string(o[1])+")\n"+guide);
   press(s,0,1);
   if(open) require(s.ambientText.rfind(d.giveLine,0)==0,tag+": the press reaches the vendor and the gift at ("+std::to_string(o[0])+","+std::to_string(o[1])+"), got: "+s.ambientText.substr(0,120));
   else require(s.ambientText==d.closedLine,tag+": the press reads the closed sign, got: "+s.ambientText);
   require(owns(s.loadouts[0],d.ingredientId)==(open!=0),tag+": only an open stall grants");
  }
 }
 // --- The gift: present players who lack it, once; then rotating lines. ---
 {
  HEAP_SESSION(s);
  prepare(s,0,false,true,7); // Auntie Lan, P1-P3 present
  grantIngredient(s.loadouts[1],"thin_alkaline_noodles"); // P2 already has it
  require(!owns(s.loadouts[3],"thin_alkaline_noodles"),"P4 starts without it");
  press(s,0,7);
  require(owns(s.loadouts[0],"thin_alkaline_noodles") && owns(s.loadouts[2],"thin_alkaline_noodles"),"present players who lacked it receive it");
  require(!owns(s.loadouts[3],"thin_alkaline_noodles"),"an absent player receives nothing");
  require(s.ambientText.find("New in the Bowl Builder for "+playerLabel(0)+", "+playerLabel(2)+": Thin Alkaline Noodles")!=std::string::npos,"the banner names exactly who got it:\n"+s.ambientText);
  require(s.ambientText.find(kPantryVendors[0].lines[2])!=std::string::npos,"the gift carries the rumor about the next vendor");
  // The gift runs past one screen: Confirm at the cart reads it through
  // (the ingredient note and the rumor) before the next line.
  { const std::string gift=s.ambientText; int turns=0;
    for(int k=0;k<8;k++) { releaseTick(s,7); if(!s.ambientPaging()) break; const int page=s.ambientPage; press(s,0,7); require(s.ambientText==gift && s.ambientPage==page+1,"Confirm at the cart shows the rest of the gift"); ++turns; }
    require(turns>0,"the gift line pages"); }
  press(s,0,7);
  require(s.ambientText==kPantryVendors[0].lines[0],"once everyone present owns it, the vendor talks: first line");
  releaseTick(s,7); press(s,0,7);
  require(s.ambientText==kPantryVendors[0].lines[1],"second line");
  releaseTick(s,7); press(s,0,7);
  require(s.ambientText==kPantryVendors[0].lines[2],"third line is the rumor");
  releaseTick(s,7); press(s,0,7);
  require(s.ambientText==kPantryVendors[0].lines[0],"rotation wraps");
  require(s.ambientTextTicks==ajitamaLoreDwellTicks(s.ambientText,s.longerPrompts),"dwell follows the line length");
 }
 // --- The prompt names the gift before the press, and drops it once
 // everyone present owns the ingredient. Closed stalls never promise one.
 {
  HEAP_SESSION(s);
  prepare(s,0,false,true,1); // Auntie Lan open, P1 present
  s.world.walkers[0]={kPantryVendors[0].x,kPantryVendors[0].z};
  const std::string gift=" Gift here: Thin Alkaline Noodles for the Bowl Builder.";
  auto guide=s.explorationGuideText(1);
  require(guide.find(playerLabel(0)+": "+pantryPrompt(0,true)+gift)!=std::string::npos,"an open stall names its gift before the press:\n"+guide);
  press(s,0,1);
  require(owns(s.loadouts[0],"thin_alkaline_noodles"),"the press grants the named gift");
  releaseTick(s,1);
  guide=s.explorationGuideText(1);
  require(guide.find(pantryPrompt(0,true))!=std::string::npos && guide.find("Gift here:")==std::string::npos,"once owned, the prompt promises nothing:\n"+guide);
  // A second present player who lacks it brings the note back.
  guide=s.explorationGuideText(3);
  require(guide.find("Gift here: Thin Alkaline Noodles")!=std::string::npos,"a present player who lacks it restores the note:\n"+guide);
 }
 {
  HEAP_SESSION(s);
  prepare(s,0,false,false,1); // Auntie Lan closed
  s.world.walkers[0]={kPantryVendors[0].x,kPantryVendors[0].z};
  const auto guide=s.explorationGuideText(1);
  require(guide.find(pantryPrompt(0,false))!=std::string::npos && guide.find("Gift here:")==std::string::npos,"a closed stall promises no gift:\n"+guide);
 }
 // --- The rain vendor: tarped when dry, cooking in the rain. ---
 {
  HEAP_SESSION(s);
  prepare(s,4,false,false,1);
  press(s,0,1);
  require(s.ambientText==kPantryVendors[4].closedLine && !owns(s.loadouts[0],"tonkotsu_broth"),"Hollis is tarped in dry weather");
  releaseTick(s,1);
  setRain(s,true); settle(s,1);
  press(s,0,1);
  require(owns(s.loadouts[0],"tonkotsu_broth"),"Hollis gives tonkotsu in the rain");
 }
 // --- Fallback: leveling still grants every pantry ingredient. ---
 {
  HEAP_SESSION(s);
  s.loadouts[0]=startingLoadout();
  s.grantLevelRewards(0,25);
  for(const auto& d:kPantryVendors) require(owns(s.loadouts[0],d.ingredientId),std::string("level 25 still grants ")+d.ingredientId);
  // A vendor gift before the level does not break the later grant.
  HEAP_SESSION(t);
  t.loadouts[0]=startingLoadout(); grantIngredient(t.loadouts[0],"firm_low_hydration_noodles");
  t.grantLevelRewards(0,25);
  require(owns(t.loadouts[0],"firm_low_hydration_noodles") && validLoadout(t.levels[0],t.loadouts[0]),"an early gift stays a valid loadout through the level grant");
 }
 std::cout<<"city_pantry: "<<checks<<" checks passed\n";
 return 0;
}

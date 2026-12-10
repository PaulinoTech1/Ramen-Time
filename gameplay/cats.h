#pragma once
#include "narrative.h"
namespace ramen {
// The SAME stray from THE RIGHT RAMEN, stable ID 1, not a second spawned cat.
// Slot relationships follow the existing twelve local player save slots, not USB device IDs.
enum class CatTemperament { Cautious, Social };
enum class CatWeather { Calm, Inclement }; // input hook only: no weather simulation in Phase 11
// Only FictionalSafe may be consumed. No restaurant tray item converts to this type.
enum class CatFood { FictionalSafe, OrdinaryRamen };
enum class CatActivity { Wander, Rest, Shelter, Company };
enum class CatResult { None, Petted, Fed, Wait, Full, NoTicket, Unsafe, NotReady, Adopted, AlreadyHome };
inline constexpr int kCatPetCooldown=180,kCatFeedCooldown=180,kCatHungerTicks=600;
struct CatRelationship { int trust{},petCooldown{},feedCooldown{}; };
struct MarketCat {
 static constexpr int id=1;
 CatTemperament temperament{CatTemperament::Cautious};
 int hunger{55},hungerTicks{},clock{},adopter{-1};
 bool customerShared{};
 std::array<CatRelationship,12> relationships{};
 // Ephemeral UI: never persisted. Restoration closes menu and requires neutral inputs.
 bool menuOpen{};
 int menuTicks{};
 std::array<int,12> cursor{};
 std::array<CatResult,12> result{};
 std::array<bool,12> confirmHeld{},navHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 void close() { menuOpen=false; requireRelease(); }
 bool recognized(int player) const { return player>=0 && player<12 && relationships[static_cast<std::size_t>(player)].trust>=10; }
 bool befriended(int player) const { return player>=0 && player<12 && relationships[static_cast<std::size_t>(player)].trust>=40; }
 void observeStory(const Narrative& story) {
  // The customer's portion remains a narrative-owned event, never a player tray item.
  // Applied once even when an old completed RTSTORY is loaded with no RTCAT record.
  if(story.stage>=5 && !customerShared) { hunger=std::max(0,std::min(100,hunger)-30); customerShared=true; }
 }
 void tick(const Narrative& story) {
  observeStory(story);
  if(!story.catPresent()) return;
  tickCompanion();
 }
 // Shared bounded cat clock, without importing THE RIGHT RAMEN's customer event into other actors.
 void tickCompanion() {
  // Corrupt state repairs into the valid ranges validCat enforces
  // (cats depth 6): a negative clock stayed negative forever, a
  // hungerTicks at INT_MAX overflowed on increment, and huge
  // cooldowns pinned interactions effectively forever.
  clock=((clock%7200)+7200)%7200;
  clock=(clock+1)%7200;
  hunger=std::clamp(hunger,0,100);
  hungerTicks=std::clamp(hungerTicks,0,kCatHungerTicks-1);
  if(++hungerTicks>=kCatHungerTicks) { hungerTicks=0; hunger=std::min(100,hunger+1); }
  for(auto& r:relationships) {
   r.trust=std::clamp(r.trust,0,100);
   r.petCooldown=std::max(0,std::min(kCatPetCooldown,r.petCooldown)-1);
   r.feedCooldown=std::max(0,std::min(kCatFeedCooldown,r.feedCooldown)-1);
  }
 }
 CatActivity activity(CatWeather weather=CatWeather::Calm,bool storyActive=false) const {
  if(storyActive) return CatActivity::Company; // keep all customer beats beside his stool
  if(weather==CatWeather::Inclement) return CatActivity::Shelter;
  return ((clock%7200)+7200)%7200>=5400?CatActivity::Rest:CatActivity::Wander;
 }
 // Tiny triangular patrol around the familiar warm tile; no navmesh/world streaming.
 float offsetX(CatWeather weather=CatWeather::Calm,bool storyActive=false) const {
  if(activity(weather,storyActive)!=CatActivity::Wander) return 0.f;
  const int t=((clock%7200)+7200)%7200%1200; return static_cast<float>(t<600?t:1200-t)/750.f-.4f;
 }
 float offsetZ(CatWeather weather=CatWeather::Calm,bool storyActive=false) const {
  return activity(weather,storyActive)==CatActivity::Shelter?-.25f:0.f;
 }
 CatResult pet(int player) {
  if(player<0 || player>=12) return CatResult::NotReady;
  auto& r=relationships[static_cast<std::size_t>(player)];
  r.petCooldown=std::clamp(r.petCooldown,0,kCatPetCooldown);
  if(r.petCooldown>0) return CatResult::Wait;
  // Corrupt trust repairs before the gain; a corrupt temperament
  // earns the cautious gain, never the social one (depth 6).
  r.trust=std::min(100,std::clamp(r.trust,0,100)+(temperament==CatTemperament::Social?7:5));
  r.petCooldown=kCatPetCooldown; return CatResult::Petted;
 }
 CatResult feed(int player,CatFood food,Restaurant& meal) {
  if(food!=CatFood::FictionalSafe) return CatResult::Unsafe; // explicit rejection, no mutation
  if(player<0 || player>=12) return CatResult::NotReady;
  auto& r=relationships[static_cast<std::size_t>(player)]; auto& d=meal.diners[static_cast<std::size_t>(player)];
  r.feedCooldown=std::clamp(r.feedCooldown,0,kCatFeedCooldown);
  if(r.feedCooldown>0) return CatResult::Wait;
  hunger=std::clamp(hunger,0,100);
  if(hunger<20) return CatResult::Full;
  if(d.tickets<1) return CatResult::NoTicket;
  // Fictional cook prepares a separate portion, 1 noodle ticket, no human food.
  --d.tickets; hunger=std::max(0,hunger-30); hungerTicks=0;
  r.trust=std::min(100,std::clamp(r.trust,0,100)+10); r.feedCooldown=kCatFeedCooldown; return CatResult::Fed;
 }
 CatResult adopt(int player,const Narrative& story) {
  // A corrupt adopter outside -1..11 fails closed instead of reading
  // as already-home forever or being silently overwritten (depth 6).
  if(adopter<-1 || adopter>11) return CatResult::NotReady;
  if(adopter>=0) return CatResult::AlreadyHome;
  if(player<0 || player>=12 || !story.complete() || relationships[static_cast<std::size_t>(player)].trust<60) return CatResult::NotReady;
  adopter=player; return CatResult::Adopted;
 }
 bool open(const Narrative& story) {
  if(story.active || !story.catPresent()) return false;
  menuOpen=true; menuTicks=0; cursor.fill(0); result.fill(CatResult::None); requireRelease(); return true;
 }
 void stepMenu(const std::array<Input,12>& in,unsigned presence,const Narrative& story,Restaurant& meal) {
  if(!menuOpen) return;
  menuTicks=std::min(100000,std::clamp(menuTicks,0,100000)+1);
  for(unsigned i=0;i<12;i++) {
   cursor[i]=((cursor[i]%4)+4)%4; // corrupt cursor never indexes the action table
   const bool active=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   // Joiner rule (cats depth 6): a slot that cannot act this tick
   // latches Confirm and nav held, so joining (or reconnecting)
   // holding Confirm/stick does not act unread on its first tick.
   // Release-then-press acts, as for every other menu.
   if(!active) { confirmHeld[i]=true; navHeld[i]=true; continue; }
   const bool down=active && (in[i].interact || in[i].fire),edge=down && !confirmHeld[i]; confirmHeld[i]=down;
   const float z=active?Arena::safe(in[i].z):0.f; const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction && !navHeld[i]) cursor[i]=(cursor[i]+direction+4)%4;
   navHeld[i]=std::abs(z)>.3f;
   if(!edge || menuTicks<kCounterMinTicks) continue;
   switch(cursor[i]) {
    case 0: result[i]=pet(static_cast<int>(i)); break;
    case 1: result[i]=feed(static_cast<int>(i),CatFood::FictionalSafe,meal); break;
    case 2: result[i]=adopt(static_cast<int>(i),story); break;
    default: close(); return;
   }
  }
 }
};
inline const char* catResultText(CatResult result) {
 switch(result) {
  case CatResult::Petted:return "You offer a hand; the cat leans in. Trust grows.";
  case CatResult::Fed:return "The cook's separate cat-safe ramen is eaten. No human food used.";
  case CatResult::Wait:return "Give the cat some space before repeating that interaction.";
  case CatResult::Full:return "The cat is not hungry. No bowl prepared or ticket spent.";
  case CatResult::NoTicket:return "A separate cat-safe bowl needs 1 noodle ticket.";
  case CatResult::Unsafe:return "BLOCKED: ordinary human ramen must never be fed to cats.";
  case CatResult::NotReady:return "Adoption needs 60 trust and THE RIGHT RAMEN completed. Let the friendship grow.";
  case CatResult::Adopted:return "A shared market companion! The warm tile remains its home; the customer still has company.";
  case CatResult::AlreadyHome:return "Already adopted here. It keeps visiting its familiar warm tile.";
  default:return "";
 }
}
inline std::string catText(const MarketCat& cat,const Narrative& story,unsigned presence,CatWeather weather=CatWeather::Calm) {
 if(!cat.menuOpen) return story.catPresent()?"MARKET CAT: meet the customer's stray cat":"The market cat has not arrived yet. Observe the customer first.";
 const auto state=cat.activity(weather,story.active);
 const char* activity=state==CatActivity::Shelter?"sheltering at familiar warm tile":state==CatActivity::Company?"beside customer":state==CatActivity::Rest?"resting":"wandering";
 std::string text="MARKET CAT | same stray from THE RIGHT RAMEN\nFamiliar place: Kuru Kuru warm tile. Temperament: ";
 text+=cat.temperament==CatTemperament::Social?"social":"cautious";
 text+=" | Activity: "+std::string(activity)+" | Hunger "+std::to_string(std::clamp(cat.hunger,0,100))+"/100";
 int presentCount=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++presentCount;
 const bool adopted=cat.adopter>=0 && cat.adopter<12;
 text+=adopted?(presentCount<=1?"\nAdopted by P"+std::to_string(cat.adopter+1)+"; remains a market companion.":"\nAdopted by P"+std::to_string(cat.adopter+1)+" / local party; remains a market companion."):"\nNot adopted; adoption waits until the customer's six encounters are complete.";
 text+="\nOrdinary human ramen feeding is BLOCKED. A separate cat-safe bowl costs 1 noodle ticket; it never uses your tray.\n";
 text+=kCatSafetyNotice;
 constexpr const char* actions[]={"Pet gently","Feed separate cat-safe ramen (1 ticket)","Adopt as market companion (60 trust + completed quest)","Return to restaurant menu"};
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
  const int trust=std::clamp(cat.relationships[i].trust,0,100);
  text+="\nP"+std::to_string(i+1)+" Trust "+std::to_string(trust)+(cat.befriended(static_cast<int>(i))?" FRIEND":cat.recognized(static_cast<int>(i))?" RECOGNIZED":" NEW FACE");
  text+="\n > "+std::string(actions[std::clamp(cat.cursor[i],0,3)])+"\n"+catResultText(cat.result[i]);
  if(cat.result[i]==CatResult::Fed) text+=" (1 ticket spent; trust "+std::to_string(trust)+", hunger "+std::to_string(std::clamp(cat.hunger,0,100))+")";
 }
 text+="\nLeft stick up/down: choose | Cross/R1 or right-half tap: act. Return exits; Square still observes customer afterward.";
 return text;
}
inline bool validCat(const MarketCat& c) {
 if((c.temperament!=CatTemperament::Cautious && c.temperament!=CatTemperament::Social) || c.hunger<0 || c.hunger>100 || c.hungerTicks<0 || c.hungerTicks>=kCatHungerTicks || c.clock<0 || c.clock>=7200 || c.adopter< -1 || c.adopter>11) return false;
 for(const auto& r:c.relationships) if(r.trust<0 || r.trust>100 || r.petCooldown<0 || r.petCooldown>kCatPetCooldown || r.feedCooldown<0 || r.feedCooldown>kCatFeedCooldown) return false;
 return c.adopter<0 || c.relationships[static_cast<std::size_t>(c.adopter)].trust>=60;
}
// Independent bounded versioned record: existing save schemas and Domain stay untouched.
inline std::string saveCat(const MarketCat& cat) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<static_cast<int>(cat.temperament)<<' '<<cat.hunger<<' '<<cat.hungerTicks<<' '<<cat.clock<<' '<<cat.adopter<<' '<<(cat.customerShared?1:0);
 for(const auto& r:cat.relationships) s<<' '<<r.trust<<' '<<r.petCooldown<<' '<<r.feedCooldown;
 const auto payload=s.str(); return "RTCAT 2 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadCat(const std::string& text,MarketCat& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTCAT" || (version!=1 && version!=2)) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 MarketCat c; int temperament{-1},shared{-1};
 if(!(s>>temperament>>c.hunger>>c.hungerTicks>>c.clock>>c.adopter>>shared) || temperament<0 || temperament>1 || shared<0 || shared>1) return false;
 c.temperament=static_cast<CatTemperament>(temperament); c.customerShared=shared==1;
 for(int i=0;i<(version==2?12:4);i++) { auto& r=c.relationships[static_cast<std::size_t>(i)]; if(!(s>>r.trust>>r.petCooldown>>r.feedCooldown)) return false; }
 s>>std::ws; if(!s.eof() || !validCat(c)) return false;
 // Canonicality, like RTCLOCK/RTWEATHER (cats depth 6): a matching
 // hash does not bless leading zeros, plus signs, or stray spaces.
 // v2 must re-save byte-identically; the legacy v1 shape is its 18
 // tokens each followed by one space, as v1 writers emitted it.
 if(version==2) { if(saveCat(c)!=text) return false; }
 else {
  std::ostringstream p; p.imbue(std::locale::classic());
  p<<temperament<<' '<<c.hunger<<' '<<c.hungerTicks<<' '<<c.clock<<' '<<c.adopter<<' '<<shared<<' ';
  for(int i=0;i<4;i++) { const auto& r=c.relationships[static_cast<std::size_t>(i)]; p<<r.trust<<' '<<r.petCooldown<<' '<<r.feedCooldown<<' '; }
  const auto legacy=p.str();
  if(text!="RTCAT 1 "+std::to_string(mealHash(legacy))+"\n"+legacy) return false;
 }
 c.requireRelease(); destination=c; return true;
}
}
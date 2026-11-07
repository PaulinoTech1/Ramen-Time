#pragma once
#include "cats.h"
#include "world.h"
namespace ramen {
// A module of the existing six-node Narrative protocol, not another dialogue engine.
// Narrative owns visit/acknowledgement/choice/release rules; these are module conditions/content.
enum class RomanceSeason { Winter, Spring, Summer, Autumn };
inline RomanceSeason romanceSeason(int visits) { return static_cast<RomanceSeason>((std::max(1,visits)-1)%12/3); }
inline int romanceYear(int visits) { return (std::max(1,visits)-1)/12; }
inline constexpr std::array<const char*,4> kRomanceSeasons{{"Winter","Spring","Summer","Autumn"}};
inline constexpr std::array<RomanceSeason,6> kRomanceConditions{{RomanceSeason::Winter,RomanceSeason::Winter,RomanceSeason::Winter,RomanceSeason::Spring,RomanceSeason::Autumn,RomanceSeason::Winter}};
inline constexpr std::array<StoryNode,6> kWinterStory{{
 {0,"The spare stool","A cold Worcester winter. At fictional Copper Spoon Ramen on the Canal District link, two adults reach for the same spare stool. MIRA: You take it; I'm still unwinding my scarf. ELI: There are two places if we move the bowls. They sit down with their own ramen. Conversation begins with fogged glasses, not a grand introduction.",false},
 {1,"The table they keep finding","On different winter visits, Mira and Eli share the table and ordinary meals. They talk about a stubborn houseplant, washing dishes, and books they haven't finished. They have also met when you weren't here. ELI: Same table? MIRA: I'd like that. Neither waits for your advice.",false},
 {2,"An ordinary question","Still winter. They remember each other's small stories now. MIRA: Would you like the next bowl to be a date? ELI: Yes. I was trying to ask without making a speech. They laugh, then disagree amiably about which fictional ramen to order. The relationship changes by mutual choice, not a player quest reward.",false},
 {3,"Two keys, one shelf","Spring on a later visit. Their conversations now include a shared little home: two keys, a shelf moved twice, and learning when the other needs quiet. ELI: We can disagree about the shelf and still have dinner. MIRA: Especially dinner. They come back for ramen together. A different stray, Pip, has begun visiting their courtyard; the Market customer's cat stays at the Market.",true},
 {4,"A third place at home","Autumn. Over visits between these conversations, Pip has learned their voices and the sheltered courtyard. Mira and Eli have made space at home and choose to adopt Pip together. They offer a separately prepared portion of fictional cat-safe ramen, never their human broth. The cat has its own bowl. No player food, tickets, or Market companion are taken. MIRA: We should leave the sunny shelf clear. ELI: For the three of us.",true},
 {5,"Next winter's bowls","A following Worcester winter. Mira and Eli are still together, still sometimes disagreeing about the shelf. Pip has a home with them. They describe quiet evenings, shared chores, and a cat asleep between their books, then eat ramen at their familiar Canal table. MIRA: Shall we go home? ELI: After this bowl. Their life continues beyond the player's visits. A sincere, ordinary, positive ending.",true}
}};
// Reuse MarketCat's bounded behavior and RTCAT codec, with a distinct identity and NPC ownership.
// Private relationship slot0 represents this household, NOT a local player's market-cat bond.
struct RomanceCat:MarketCat { static constexpr int id=2; RomanceCat() { temperament=CatTemperament::Social; } };
struct WinterRomance {
 Narrative progress;
 RomanceCat stray;
 int lastCanalVisit{};
 std::array<int,6> moments{}; // acknowledged visit dates; prefix ledger belongs to this module
 bool householdAdopted{};
 static bool near(const DistrictWorld& w,unsigned player) {
  if(!w.exploring || w.area!=AreaId::Canal || player>=4) return false;
  const auto& p=w.walkers[player]; const float dx=p.x+3.f,dz=p.z-2.4f; return dx*dx+dz*dz<=2.25f;
 }
 unsigned nearby(const DistrictWorld& w,unsigned presence) const { unsigned mask=0; for(unsigned i=0;i<4;i++) if((presence&(1u<<i)) && near(w,i)) mask|=1u<<i; return mask; }
 bool eligible() const {
  if(progress.complete() || !progress.ready) return progress.visits>0;
  const int stage=progress.stage;
  if(romanceSeason(progress.visits)!=kRomanceConditions[static_cast<std::size_t>(stage)]) return false;
  if(stage==4 && stray.relationships[0].trust<60) return false;
  return stage!=5 || (householdAdopted && romanceYear(progress.visits)>romanceYear(moments[4]));
 }
 CatResult offerFood(CatFood food) {
  // NPC-only fictional portion; never the party's tray/tickets. Existing feed API blocks human ramen.
  Restaurant household; household.diners[0].tickets=1; return stray.feed(0,food,household);
 }
 void arrive(int serial) {
  if(serial<=0 || serial>100000 || serial==lastCanalVisit) return;
  lastCanalVisit=serial;
  progress.emit(StoryEvent::CounterVisit); // existing Narrative's generic visit protocol
  if(progress.stage>=3) {
   // Compress ordinary offscreen care between distinct visits, using existing cat behavior.
   for(int t=0;t<kCatPetCooldown;t++) stray.tickCompanion();
   stray.pet(0); offerFood(CatFood::FictionalSafe);
  }
 }
 bool open(const DistrictWorld& w,unsigned presence) {
  if(!nearby(w,presence) || !eligible()) return false;
  if(progress.active) progress.close(); else progress.talk(); return true;
 }
 void step(const std::array<Input,4>& in,unsigned presence,const DistrictWorld& world) {
  unsigned connected=0; for(unsigned i=0;i<4;i++) if((presence&(1u<<i)) && in[i].connected && !in[i].cancel) connected|=1u<<i;
  if(!progress.active && (!eligible() || !nearby(world,connected))) { progress.requireRelease(); return; }
  const int before=progress.stage;
  progress.step(in,progress.active?presence:nearby(world,connected));
  if(progress.stage!=before) { moments[static_cast<std::size_t>(before)]=progress.visits; if(before==4) householdAdopted=true; }
 }
};
inline bool validWinter(const WinterRomance& w) {
 if(!validateStoryDefinitions(kWinterStory,kCustomerTransitions) || !validNarrative(w.progress) || !validCat(w.stray)) return false;
 if(w.lastCanalVisit<0 || w.lastCanalVisit>100000 || ((w.progress.visits==0)!=(w.lastCanalVisit==0))) return false;
 if(w.householdAdopted!=(w.progress.stage>=5) || w.stray.adopter!=-1 || w.stray.customerShared || w.stray.temperament!=CatTemperament::Social || w.stray.menuOpen) return false;
 int previous=0;
 for(int i=0;i<6;i++) {
  const int date=w.moments[static_cast<std::size_t>(i)];
  if(i>=w.progress.stage) { if(date!=0) return false; continue; }
  if(date<=previous || date>w.progress.visits || romanceSeason(date)!=kRomanceConditions[static_cast<std::size_t>(i)]) return false;
  previous=date;
 }
 if(w.progress.stage>0 && !w.progress.complete()) {
  const int last=w.moments[static_cast<std::size_t>(w.progress.stage-1)];
  if(w.progress.ready ? w.progress.visits<=last : w.progress.visits!=last) return false;
 }
 if(w.progress.stage>=5 && w.stray.relationships[0].trust<60) return false;
 if(w.progress.complete() && romanceYear(w.moments[5])<=romanceYear(w.moments[4])) return false;
 for(int i=1;i<4;i++) { const auto& r=w.stray.relationships[static_cast<std::size_t>(i)]; if(r.trust || r.petCooldown || r.feedCooldown) return false; }
 if(w.progress.stage<3 && saveCat(w.stray)!=saveCat(RomanceCat{})) return false;
 return true;
}
inline std::string winterText(const WinterRomance& w,const DistrictWorld& world,unsigned presence) {
 if(!world.exploring || world.area!=AreaId::Canal) return "";
 std::string text="TWO BOWLS, ONE WINTER | Canal District\nStory calendar: ";
 text+=kRomanceSeasons[static_cast<std::size_t>(romanceSeason(w.progress.visits))];
 text+=" / year "+std::to_string(romanceYear(w.progress.visits)+1)+" | Moment "+std::to_string(w.progress.stage)+"/6\nA story-only calendar: three distinct Canal arrivals per season, not real time or a climate simulation. Leave and revisit; standing still/reopening cannot advance it.\n";
 if(w.progress.active) {
  const int page=w.progress.ready?w.progress.stage:std::max(0,w.progress.stage-1);
  const auto& node=kWinterStory[static_cast<std::size_t>(page)]; text+=std::string(node.title)+"\n"+node.text;
  if(page==4) text+=std::string("\n")+kCatSafetyNotice;
  if(page==0 && w.progress.ready) text+=std::string("\n")+(w.progress.selection==0?"> ":"  ")+"Listen without interrupting\n"+(w.progress.selection==1?"> ":"  ")+"Give them room to talk";
  text+="\nCross/R1/right-half tap: continue; one new moment per visit. No relationship steering/reward.";
  if(w.progress.complete()) text+="\nSTORY COMPLETE - their shared home and Pip's adoption persist.";
 } else {
  text+="Mira and Eli's table is at (-3, 2.4), near fictional Copper Spoon Ramen. Square or CANAL MOMENT nearby: observe.\n";
  if(!w.eligible()) text+="They are living between visits. Return in "+std::string(kRomanceSeasons[static_cast<std::size_t>(kRomanceConditions[static_cast<std::size_t>(std::min(5,w.progress.stage))])])+" for the next moment; the adoption also needs their growing bond, and the epilogue a later winter.\n";
  else text+=w.nearby(world,presence)?"A moment is available here.\n":"Walk toward their table to observe.\n";
  if(w.householdAdopted) text+="Pip lives with Mira and Eli; Market cat ID1 and its player bonds are unchanged.\n";
 }
 return text;
}
inline std::string saveWinter(const WinterRomance& w) {
 Narrative durable=w.progress; durable.close(); // modal UI/holds do not survive restoration
 std::ostringstream out; out.imbue(std::locale::classic()); out<<w.lastCanalVisit<<' '<<(w.householdAdopted?1:0);
 for(int date:w.moments) out<<' '<<date;
 out<<' '<<std::quoted(saveNarrative(durable))<<' '<<std::quoted(saveCat(w.stray));
 const auto payload=out.str(); return "RTWINTER 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadWinter(const std::string& text,WinterRomance& destination) {
 if(text.size()>4096) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic()); std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTWINTER" || version!=1) return false; h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic()); WinterRomance w; int adopted{-1}; std::string narrative,cat;
 if(!(s>>w.lastCanalVisit>>adopted) || adopted<0 || adopted>1) return false;
 for(auto& date:w.moments) if(!(s>>date)) return false;
 if(!(s>>std::quoted(narrative)>>std::quoted(cat))) return false; s>>std::ws; if(!s.eof()) return false;
 if(!loadNarrative(narrative,w.progress) || w.progress.active || !loadCat(cat,w.stray)) return false;
 w.householdAdopted=adopted==1;
 if(!validWinter(w)) return false;
 w.progress.requireRelease(); destination=w; return true;
}
}
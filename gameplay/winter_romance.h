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
// Phase D (Living Worcester): a second story year for Mira and Eli, told
// after the first arc completes. The first six moments are byte-identical;
// this continuation appends six more (Summer, Autumn, Winter, Spring,
// Autumn, Winter) on the same shared story calendar. It reuses the existing
// Narrative protocol (a second six-node instance), not a new dialogue
// engine, and no moment steers the couple or grants a reward.
inline constexpr std::array<RomanceSeason,6> kYearTwoConditions{{RomanceSeason::Summer,RomanceSeason::Autumn,RomanceSeason::Winter,RomanceSeason::Spring,RomanceSeason::Autumn,RomanceSeason::Winter}};
inline constexpr std::array<StoryNode,6> kWinterYearTwo{{
 {0,"A second summer","A warm Worcester summer. Mira and Eli are at their Canal table with iced ramen, a small luxury they have agreed to enjoy without debating. Pip is asleep in the shade of the table, a cat who has learned that summer is for napping. MIRA: Same table? ELI: Same table. Some things are worth keeping.",false},
 {1,"The shelf, again","Autumn. They are disagreeing about the shelf again, amiably, a year later. The shelf has been moved twice since the spring, and neither of them can remember which position was the compromise. ELI: We can move it again. MIRA: We can. It is our shelf. They order ramen and let the shelf wait.",false},
 {2,"A quiet anniversary","Winter. They have been together a year now, and they mark it simply: a bowl of ramen at their familiar table, no speech, no fuss. MIRA: A year. ELI: A good one. They eat, and the winter outside the window is only weather.",false},
 {3,"Spring, again","Spring. A new spring, and the home is more settled now: the books are shelved, the plant is thriving, and Pip has a favorite sunny spot. MIRA: The plant survived the winter. ELI: We all did. They come back for ramen together, as they have learned to do.",false},
 {4,"Pip's second home","Autumn. Pip has fully settled into the household now, a cat with a home and a sunny shelf and two people who know her habits. Mira and Eli have made a second place for her, a small bed by the books. MIRA: She runs the house. ELI: She always did. We just gave her the keys.",true},
 {5,"Another winter's bowls","Another Worcester winter. Mira and Eli are still together, still sometimes disagreeing about the shelf, and Pip is asleep between their books. They describe quiet evenings, shared chores, and a life that has grown around their ramen. MIRA: Shall we go home? ELI: After this bowl. Their life continues, ordinary and good, beyond the player's visits. A sincere, ordinary, positive ending, again.",true}
}};
inline constexpr std::array<StoryNode,6> kWinterStory{{
 {0,"The spare stool","A cold Worcester winter. At Copper Spoon Ramen on the Canal District link, two adults reach for the same spare stool. MIRA: You take it; I'm still unwinding my scarf. ELI: There are two places if we move the bowls. They sit down with their own ramen. Conversation begins with fogged glasses, not a grand introduction.",false},
 {1,"The table they keep finding","On different winter visits, Mira and Eli share the table and ordinary meals. They talk about a stubborn houseplant, washing dishes, and books they haven't finished. They have also met when you weren't here. ELI: Same table? MIRA: I'd like that. Neither waits for your advice.",false},
 {2,"An ordinary question","Still winter. They remember each other's small stories now. MIRA: Would you like the next bowl to be a date? ELI: Yes. I was trying to ask without making a speech. They laugh, then disagree amiably about which ramen to order. The relationship changes by mutual choice, not a player quest reward.",false},
 {3,"Two keys, one shelf","Spring on a later visit. Their conversations now include a shared little home: two keys, a shelf moved twice, and learning when the other needs quiet. ELI: We can disagree about the shelf and still have dinner. MIRA: Especially dinner. They come back for ramen together. A different stray, Pip, has begun visiting their courtyard; the Market customer's cat stays at the Market.",true},
 {4,"A third place at home","Autumn. Over visits between these conversations, Pip has learned their voices and the sheltered courtyard. Mira and Eli have made space at home and choose to adopt Pip together. They offer a separately prepared portion of cat-safe ramen, never their human broth. The cat has its own bowl. No player food, tickets, or Market companion are taken. MIRA: We should leave the sunny shelf clear. ELI: For the three of us.",true},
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
 // Phase D: the second story year. A second six-node Narrative, reusing the
 // existing protocol, with its own moments ledger on the same shared story
 // calendar (both Narratives receive every Canal arrival, so their visit
 // counts stay equal). The first arc must complete before Year Two begins.
 Narrative continuation;
 std::array<int,6> moments2{}; // Year Two acknowledged visit dates
 static bool near(const DistrictWorld& w,unsigned player) {
  if(!w.exploring || w.area!=AreaId::Canal || player>=12) return false;
  const auto& p=w.walkers[player]; const float dx=p.x+3.f,dz=p.z-2.4f; return dx*dx+dz*dz<=2.25f;
 }
 unsigned nearby(const DistrictWorld& w,unsigned presence) const { unsigned mask=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i)) && near(w,i)) mask|=1u<<i; return mask; }
 // Either arc's modal (first arc or Year Two) is open.
 bool modalActive() const { return progress.active || continuation.active; }
 bool eligible() const {
  if(progress.complete() || !progress.ready) return progress.visits>0;
  const int stage=progress.stage;
  if(romanceSeason(progress.visits)!=kRomanceConditions[static_cast<std::size_t>(stage)]) return false;
  if(stage==4 && stray.relationships[0].trust<60) return false;
  return stage!=5 || (householdAdopted && romanceYear(progress.visits)>romanceYear(moments[4]));
 }
 // Year Two eligibility: the first arc must be complete, the season must
 // match the Year Two condition for the current stage, and the final
 // epilogue needs a later winter than the Year Two adoption (moment 4).
 bool eligibleYearTwo() const {
  if(!progress.complete()) return false;
  if(continuation.complete() || !continuation.ready) return continuation.visits>0;
  const int stage=continuation.stage;
  if(romanceSeason(continuation.visits)!=kYearTwoConditions[static_cast<std::size_t>(stage)]) return false;
  return stage!=5 || romanceYear(continuation.visits)>romanceYear(moments2[4]);
 }
 CatResult offerFood(CatFood food) {
  // NPC-only fictional portion; never the party's tray/tickets. Existing feed API blocks human ramen.
  Restaurant household; household.diners[0].tickets=1; return stray.feed(0,food,household);
 }
 void arrive(int serial) {
  if(serial<=0 || serial>100000 || serial==lastCanalVisit) return;
  lastCanalVisit=serial;
  progress.emit(StoryEvent::CounterVisit); // existing Narrative's generic visit protocol
  continuation.emit(StoryEvent::CounterVisit); // Year Two shares the story calendar
  if(progress.stage>=3) {
   // Compress ordinary offscreen care between distinct visits, using existing cat behavior.
   for(int t=0;t<kCatPetCooldown;t++) stray.tickCompanion();
   stray.pet(0); offerFood(CatFood::FictionalSafe);
  }
 }
 bool open(const DistrictWorld& w,unsigned presence) {
  if(!nearby(w,presence)) return false;
  // Close whichever modal is open.
  if(continuation.active) { continuation.close(); return true; }
  if(progress.active) { progress.close(); return true; }
  // Year Two takes precedence when it is eligible; otherwise the first
  // arc's epilogue can still be reread after completion.
  if(progress.complete() && eligibleYearTwo()) { continuation.talk(); return true; }
  if(!progress.complete() && !eligible()) return false;
  progress.talk(); return true;
 }
 bool openContinuation(const DistrictWorld& w,unsigned presence) {
  if(!nearby(w,presence) || !eligibleYearTwo()) return false;
  if(continuation.active) continuation.close(); else continuation.talk(); return true;
 }
 void step(const std::array<Input,12>& in,unsigned presence,const DistrictWorld& world) {
  unsigned connected=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i)) && in[i].connected && !in[i].cancel) connected|=1u<<i;
  // A reread of the first arc's epilogue (opened after completion) steps
  // its own Narrative; acknowledging a complete arc closes the modal.
  if(progress.active) {
   const int before=progress.stage;
   progress.step(in,presence);
   if(progress.stage!=before) { moments[static_cast<std::size_t>(before)]=progress.visits; if(before==4) householdAdopted=true; }
   return;
  }
  if(progress.complete()) { stepContinuation(in,presence,world); return; }
  if(!eligible() || !nearby(world,connected)) { progress.requireRelease(); return; }
  const int before=progress.stage;
  progress.step(in,nearby(world,connected));
  if(progress.stage!=before) { moments[static_cast<std::size_t>(before)]=progress.visits; if(before==4) householdAdopted=true; }
 }
 void stepContinuation(const std::array<Input,12>& in,unsigned presence,const DistrictWorld& world) {
  unsigned connected=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i)) && in[i].connected && !in[i].cancel) connected|=1u<<i;
  if(!continuation.active && (!eligibleYearTwo() || !nearby(world,connected))) { continuation.requireRelease(); return; }
  const int before=continuation.stage;
  continuation.step(in,continuation.active?presence:nearby(world,connected));
  if(continuation.stage!=before) moments2[static_cast<std::size_t>(before)]=continuation.visits;
 }
};
inline bool validWinter(const WinterRomance& w) {
 if(!validateStoryDefinitions(kWinterStory,kCustomerTransitions) || !validNarrative(w.progress) || !validCat(w.stray)) return false;
 if(!validateStoryDefinitions(kWinterYearTwo,kCustomerTransitions) || !validNarrative(w.continuation)) return false;
 if(w.lastCanalVisit<0 || w.lastCanalVisit>100000 || ((w.progress.visits==0)!=(w.lastCanalVisit==0))) return false;
 if(w.continuation.visits!=w.progress.visits) return false; // Year Two shares the story calendar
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
 // Year Two ledger: same prefix rule, on the shared calendar, with the
 // Year Two seasonal conditions. It must be empty until the first arc ends.
 int previous2=0;
 for(int i=0;i<6;i++) {
  const int date=w.moments2[static_cast<std::size_t>(i)];
  if(i>=w.continuation.stage) { if(date!=0) return false; continue; }
  if(!w.progress.complete()) return false;
  if(date<=previous2 || date>w.continuation.visits || romanceSeason(date)!=kYearTwoConditions[static_cast<std::size_t>(i)]) return false;
  previous2=date;
 }
 if(w.continuation.stage>0 && !w.continuation.complete()) {
  const int last=w.moments2[static_cast<std::size_t>(w.continuation.stage-1)];
  if(w.continuation.ready ? w.continuation.visits<=last : w.continuation.visits!=last) return false;
 }
 if(w.continuation.complete() && romanceYear(w.moments2[5])<=romanceYear(w.moments2[4])) return false;
 for(int i=1;i<12;i++) { const auto& r=w.stray.relationships[static_cast<std::size_t>(i)]; if(r.trust || r.petCooldown || r.feedCooldown) return false; }
 if(w.progress.stage<3 && saveCat(w.stray)!=saveCat(RomanceCat{})) return false;
 return true;
}
inline std::string winterText(const WinterRomance& w,const DistrictWorld& world,unsigned presence) {
 if(!world.exploring || world.area!=AreaId::Canal) return "";
 // A reread of the first arc's epilogue shows the first arc even after
 // completion; otherwise the Year Two arc takes over once the first ends.
 const bool yearTwo=w.progress.complete() && !w.progress.active;
 const Narrative& arc=yearTwo?w.continuation:w.progress;
 const int stage=arc.stage;
 const auto& story=yearTwo?kWinterYearTwo:kWinterStory;
 std::string text=yearTwo?"TWO BOWLS, ANOTHER WINTER | Canal District\nStory calendar: ":"TWO BOWLS, ONE WINTER | Canal District\nStory calendar: ";
 text+=kRomanceSeasons[static_cast<std::size_t>(romanceSeason(arc.visits))];
 text+=" / year "+std::to_string(romanceYear(arc.visits)+1)+" | Moment "+std::to_string(stage)+"/6"+(yearTwo?" (Year Two)":"")+"\nA story-only calendar: three distinct Canal arrivals per season, not real time or a climate simulation. Leave and revisit; standing still/reopening cannot advance it.\n";
 if(arc.active) {
  const int page=arc.ready?stage:std::max(0,stage-1);
  const auto& node=story[static_cast<std::size_t>(page)]; text+=std::string(node.title)+"\n"+node.text;
  if(page==4) text+=std::string("\n")+kCatSafetyNotice;
  if(!yearTwo && page==0 && arc.ready) text+=std::string("\n")+(arc.selection==0?"> ":"  ")+"Listen without interrupting\n"+(arc.selection==1?"> ":"  ")+"Give them room to talk";
  text+="\nCross/R1/right-half tap: continue; one new moment per visit. No relationship steering/reward.";
  if(arc.complete()) text+=yearTwo?"\nSTORY COMPLETE - their second year, shared home, and Pip's adoption persist.":"\nSTORY COMPLETE - their shared home and Pip's adoption persist.";
 } else {
  text+="Mira and Eli's table is at (-3, 2.4), near Copper Spoon Ramen. Square or CANAL MOMENT nearby: observe.\n";
  // H-F3: the between-moments line names only the season condition,
  // never the adoption or the epilogue, until the corresponding moment
  // is reached. The "Leave and revisit" rule text above is untouched.
  if(yearTwo) {
   if(!w.eligibleYearTwo()) text+="They are living between visits. Return in "+std::string(kRomanceSeasons[static_cast<std::size_t>(kYearTwoConditions[static_cast<std::size_t>(std::min(5,stage))])])+" for the next Year Two moment.\n";
   else text+=w.nearby(world,presence)?"A Year Two moment is available here.\n":"Walk toward their table to observe.\n";
  } else if(!w.eligible()) text+="They are living between visits. Return in "+std::string(kRomanceSeasons[static_cast<std::size_t>(kRomanceConditions[static_cast<std::size_t>(std::min(5,stage))])])+" for the next moment.\n";
  else text+=w.nearby(world,presence)?"A moment is available here.\n":"Walk toward their table to observe.\n";
  // H-F11: when feeding is unavailable (Pip is full, hunger below 20),
  // say so: the feed stall was silent, and petting alone still builds
  // trust. Only once feeding is in play (stage 3+). Trust arithmetic
  // is unchanged.
  if(w.progress.stage>=3 && w.stray.hunger<20) text+="Pip is full for now, so feeding adds no trust.\n";
  if(w.householdAdopted) text+="Pip lives with Mira and Eli; Market cat ID1 and its player bonds are unchanged.\n";
 }
 return text;
}
inline std::string saveWinter(const WinterRomance& w) {
 Narrative durable=w.progress; durable.close(); // modal UI/holds do not survive restoration
 Narrative durable2=w.continuation; durable2.close();
 std::ostringstream out; out.imbue(std::locale::classic()); out<<w.lastCanalVisit<<' '<<(w.householdAdopted?1:0);
 for(int date:w.moments) out<<' '<<date;
 for(int date:w.moments2) out<<' '<<date;
 out<<' '<<std::quoted(saveNarrative(durable))<<' '<<std::quoted(saveCat(w.stray))<<' '<<std::quoted(saveNarrative(durable2));
 const auto payload=out.str(); return "RTWINTER 2 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadWinter(const std::string& text,WinterRomance& destination) {
 if(text.size()>8192) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic()); std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTWINTER" || version<1 || version>2) return false; h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic()); WinterRomance w; int adopted{-1}; std::string narrative,cat;
 if(!(s>>w.lastCanalVisit>>adopted) || adopted<0 || adopted>1) return false;
 for(auto& date:w.moments) if(!(s>>date)) return false;
 if(version==2) {
  for(auto& date:w.moments2) if(!(s>>date)) return false;
  std::string narrative2;
  if(!(s>>std::quoted(narrative)>>std::quoted(cat)>>std::quoted(narrative2))) return false;
  s>>std::ws; if(!s.eof()) return false;
  if(!loadNarrative(narrative,w.progress) || w.progress.active || !loadCat(cat,w.stray)) return false;
  if(!loadNarrative(narrative2,w.continuation) || w.continuation.active) return false;
 } else {
  // RTWINTER 1: no Year Two arc. The continuation starts fresh on the
  // shared calendar (its visit count matches the first arc's).
  if(!(s>>std::quoted(narrative)>>std::quoted(cat))) return false; s>>std::ws; if(!s.eof()) return false;
  if(!loadNarrative(narrative,w.progress) || w.progress.active || !loadCat(cat,w.stray)) return false;
  w.continuation.visits=w.progress.visits;
  w.continuation.ready=w.continuation.visits>0 && !w.continuation.complete();
 }
 w.householdAdopted=adopted==1;
 if(!validWinter(w)) return false;
 w.progress.requireRelease(); w.continuation.requireRelease(); destination=w; return true;
}
}

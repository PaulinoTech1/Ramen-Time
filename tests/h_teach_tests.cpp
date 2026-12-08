// Teach batch (H-FH-2 + D9-5 + D9-6 + ricochet-434), folded into the
// Batch H tree. Host pins for the parts the other suites do not own:
// the §2 text changes (Cook label, second-defeat lesson), the named
// Kettle counterplay card in the guide head (§2d), the M7 next-step
// pointer in the journal and the counter view, byte-identical (§3),
// the D9-5 journal behavior for completed hand-built quests (§8d),
// and the ricochet-434 save/load round trip (§8f). The tutorial
// lessons themselves are pinned in moves_tutorial_tests.cpp; the
// D9-5 mirror math in r1_mirror_tests.cpp; the D9-6 torn restore in
// h_torn_commit_tests.cpp. Plain `require` harness, same shape as
// h_batch_tests.cpp.
#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/arena.h"
#include "../gameplay/checkpoint.h"
#include "../gameplay/pause_menu.h"
#include "../gameplay/quest_markers.h"
#include "../gameplay/restaurant.h"
#include "../gameplay/session.h"
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"h-teach assertion failed: "<<why<<'\n'; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle(unsigned mask) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(mask&(1u<<i))!=0; return in; }
bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
bool lacks(const std::string& text,const char* needle) { return text.find(needle)==std::string::npos; }
std::size_t countOccurrences(const std::string& text,const char* needle) {
 std::size_t count=0,at=0;
 while((at=text.find(needle,at))!=std::string::npos) { ++count; at+=std::string(needle).size(); }
 return count;
}
#define HEAP_SESSION(name) auto name=std::make_unique<Session>()
std::string journalFor(Session& s) {
 QuestJournalContext ctx{QuestDerivationInputs{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world},&s.bossProgress,&s.progress,&s.loadouts};
 return questJournalText(ctx);
}
void stepN(Arena& a,const Inputs& in,int n) { for(int t=0;t<n;t++) a.step(in); }
void place(Arena& a,int slot,float x,float z) { a.players[static_cast<std::size_t>(slot)].x=x; a.players[static_cast<std::size_t>(slot)].z=z; }
Arena combat(unsigned mask) { Arena a(true); a.setPresence(mask); a.stackEnabled=true; for(int i=0;i<12;i++) a.players[static_cast<std::size_t>(i)].inventory=12; a.targetHealth=1000; a.phaseMaxHealth=1000; return a; }
const ArenaEgg* eggFor(const Arena& a,int owner) { for(const auto& e:a.eggs) if(e.active && e.owner==owner) return &e; return nullptr; }
// The maxed level-50 build from the charge-stack trace: a solo maxed
// egg leaves at 362; ricochet x1.2 would store 434 without the clamp.
BuildModifiers maxedBuild() { BuildModifiers b{}; b.eggDamagePercent=176; b.tareReduction=true; b.masteryChargedDamage=20; b.darkTare=true; b.grandEmulsion=true; b.heavyNoodle=true; b.heavyMiso=true; b.pressureDouble=true; return b; }
// A manual egg placed ON the boss (combat arena): it hits on the first
// stepped tick. Returns the health delta.
int manualHit(Arena& a,int dmg,bool stacked) {
 ArenaEgg e{}; e.x=0; e.z=-2; e.vx=0; e.vz=-1; e.age=0; e.owner=0; e.active=true; e.damage=dmg; e.stacked=stacked; e.fullCharge=false; e.targetHeight=.65f; e.travelTime=1;
 for(auto& s:a.eggs) if(!s.active) { s=e; break; }
 const int before=a.targetHealth; a.step(idle(15)); return before-a.targetHealth;
}

// --- §2 text pins ----------------------------------------------------
void textPins() {
 {
  Restaurant r;
  const auto label=actionLabel(r.diners[0],kActionCook);
  require(has(label,"learn the recipe"),"§2b: the Cook label names the purpose (learn the recipe)");
  require(has(label,"earn XP"),"§2b: the Cook label names the XP reward");
 }
 {
  HEAP_SESSION(s);
  s->missInterior.sequenceComplete=true;
  s->openingDefeatGuidance();
  require(has(s->ambientText,"Bowl Builder"),"§2a: the second-defeat lesson names the Bowl Builder");
  require(has(s->ambientText,"Eat well at the counter"),"§2a: the second-defeat lesson names eating at the counter");
  require(has(s->ambientText,"Sacred Ajitama"),"§2a: the second-defeat lesson keeps the Sacred Ajitama");
  require(lacks(s->ambientText,"Miss Ramen"),"§2a: the second-defeat lesson no longer re-sends the party to Miss Ramen");
  require(has(s->ambientText,"Geno (Tenka Manmen no Hasha"),"canon: Geno carries the full title in the defeat lesson header");
 }
}

// --- §2d named Kettle counterplay card -------------------------------
void kettleAt(Session& s,AreaId area,float x,float z) {
 s.world.enter(1); s.world.area=area; s.world.visited=(1u<<0)|(1u<<1);
 s.world.walkers[0]={x,z}; s.world.refresh();
}
void kettleCard() {
 // Discovered + at the trigger + undefeated: the card reads exactly
 // once in the guide head, with the 20 and 25 damage figures.
 {
  HEAP_SESSION(s);
  s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  kettleAt(*s,AreaId::Canal,kPressureHouseX,kPressureHouseZ);
  const auto card=s->bossCounterplayCard(1);
  require(has(card,"The Kettle Warden seals the vents"),"§2d: the card opens on the vent seal");
  require(has(card,"Marked floor panels burst for 20 damage"),"§2d: the card names the vent burst (20)");
  require(has(card,"vessel breaks on the third strike for 25 damage"),"§2d: the card names the rupture (25)");
  const auto guide=s->explorationGuideText(1);
  require(countOccurrences(guide,"Marked floor panels burst for 20 damage")==1,"§2d: the card reads exactly once per guide");
  require(has(guide,"Press Confirm twice to challenge the Kettle Warden"),"§2d: the discovered boss prompt names the Kettle Warden");
 }
 // Undiscovered: no card, the generic prompt, and no Kettle name
 // anywhere in the guide (C2: the boss is not yet discovered).
 {
  HEAP_SESSION(s);
  kettleAt(*s,AreaId::Canal,kPressureHouseX,kPressureHouseZ);
  require(s->bossCounterplayCard(1).empty(),"§2d: no card while the Kettle Warden is undiscovered");
  const auto guide=s->explorationGuideText(1);
  require(lacks(guide,"Marked floor panels"),"§2d: no card text while undiscovered");
  require(lacks(guide,"Kettle Warden"),"§2d: no Kettle Warden name anywhere in the guide while undiscovered");
  require(has(guide,"Press Confirm twice to challenge the boss here"),"§2d: the undiscovered prompt stays generic");
 }
 // Defeated: no card and no challenge prompt (the body line about the
 // liberated restaurant still names the boss, so the assertion is
 // scoped to the card and the prompt, not the whole guide).
 {
  HEAP_SESSION(s);
  auto& boss=s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  boss.discovered=true; boss.defeated=true;
  kettleAt(*s,AreaId::Canal,kPressureHouseX,kPressureHouseZ);
  require(s->bossCounterplayCard(1).empty(),"§2d: no card once the Kettle Warden is defeated");
  const auto guide=s->explorationGuideText(1);
  require(lacks(guide,"Marked floor panels"),"§2d: no card text once defeated");
  require(lacks(guide,"Press Confirm twice to challenge the Kettle Warden"),"§2d: no challenge prompt once defeated");
 }
 // Another boss trigger (Census Hen's ledger office) with the Kettle
 // discovered: no Kettle card.
 {
  HEAP_SESSION(s);
  s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  kettleAt(*s,AreaId::PortlandStreet,kLedgerOfficeX,kLedgerOfficeZ);
  require(s->bossCounterplayCard(1).empty(),"§2d: no Kettle card at another boss trigger");
  require(lacks(s->explorationGuideText(1),"Marked floor panels"),"§2d: no card text at another boss trigger");
 }
}

// --- §3 M7 next-step pointer -----------------------------------------
// Mid-arc: Q1 Active at narrative stage 2, Q2 Active at fortune page
// 2, Q3 Active at winter stage 3; Market + Canal visited so every
// target resolves.
void midArc(Session& s) {
 s.quests.stages[1]=2; s.story.stage=2; s.story.visits=3; s.story.events=3; s.story.flags=kAskedSpecials;
 s.quests.stages[2]=2; s.fortune=FortuneEncounter::mainStory(); s.fortune.page=2;
 s.quests.stages[3]=2; s.winter.progress.stage=3; s.winter.progress.visits=4;
 s.world.enter(1); s.world.visited=(1u<<0)|(1u<<1);
}
void m7Pointer() {
 // Journal and counter view render the same three lines, byte
 // identical; the journal prefixes each with "Next: ".
 {
  HEAP_SESSION(s);
  midArc(*s);
  const auto counter=s->counterQuestHandoffText();
  require(has(counter,"The Right Ramen: Kuru Kuru counter is where the customer compares portions. Keep coming back and watch the cat find its place."),"§3: the Q1 pointer resolves to the Kuru Kuru counter");
  require(has(counter,"The Soft Soul: Worcester Public Market entrance is where the reading happens. Hear the prediction and let it stand unexplained."),"§3: the Q2 pointer resolves to the Market entrance");
  require(has(counter,"Two Bowls in Winter: Copper Spoon Ramen table is where the story unfolds across the seasons. Keep returning and follow the moments as they come."),"§3: the Q3 pointer resolves to the Copper Spoon table");
  require(lacks(counter,"???"),"§3: no placeholder name in a resolved counter view");
  const auto journal=journalFor(*s);
  // Split the counter view into its lines and require each one in the
  // journal with the "Next: " prefix: byte-identical, one helper.
  std::size_t at=0;
  while(at<=counter.size()) {
   const auto nl=counter.find('\n',at);
   const auto line=counter.substr(at,nl==std::string::npos?std::string::npos:nl-at);
   require(!line.empty() && has(journal,("    Next: "+line).c_str()),"§3: the journal carries the same pointer line, byte-identical, under the Active entry");
   if(nl==std::string::npos) break;
   at=nl+1;
  }
  require(countOccurrences(journal,"    Next: ")==3,"§3: exactly three pointers, one per Active hand-built quest");
 }
 // Fallback: Canal unvisited, so the Q3 target does not resolve. The
 // pointer still renders, as the stage objective text with no place
 // and no invented name; the resolved Q1/Q2 lines are unchanged.
 {
  HEAP_SESSION(s);
  midArc(*s);
  s->world.visited=(1u<<0); // Market only; the Canal table is gated
  const auto counter=s->counterQuestHandoffText();
  require(has(counter,"Two Bowls in Winter: is where the story unfolds across the seasons. Keep returning and follow the moments as they come."),"§3: the gated Q3 pointer falls back to the stage objective text with no place");
  require(lacks(counter,"???"),"§3: the fallback invents no placeholder name");
  require(lacks(counter,"Copper Spoon"),"§3: the fallback does not name the gated venue");
  const auto journal=journalFor(*s);
  require(has(journal,"    Next: Two Bowls in Winter: is where the story unfolds across the seasons. Keep returning and follow the moments as they come."),"§3: the journal fallback matches the counter fallback, byte-identical");
  require(lacks(journal,"    Next: Two Bowls in Winter: Copper Spoon"),"§3: the journal fallback does not name the gated venue");
 }
 // Completed Q1-3 (D9-5): no pointer for any of them, in either view.
 {
  HEAP_SESSION(s);
  s->quests.stages[1]=3; s->quests.endings[1]=1; s->story.stage=6; s->story.visits=9; s->story.events=9; s->story.flags=kAskedSpecials;
  s->quests.stages[2]=3; s->quests.endings[2]=3; s->fortune=FortuneEncounter::mainStory(); s->fortune.page=3;
  s->quests.stages[3]=3; s->quests.endings[3]=5; s->winter.progress.stage=6; s->winter.progress.visits=9;
  s->world.enter(1); s->world.visited=(1u<<0)|(1u<<1);
  require(s->counterQuestHandoffText().empty(),"§3: no pointer once all three hand-built quests complete");
  const auto journal=journalFor(*s);
  require(lacks(journal,"Next: The Right Ramen:"),"§3: no pointer under a completed Q1 entry");
  require(lacks(journal,"Next: The Soft Soul:"),"§3: no pointer under a completed Q2 entry");
  require(lacks(journal,"Next: Two Bowls in Winter:"),"§3: no pointer under a completed Q3 entry");
 }
 // Story quests 4-23 get no pointer, even when Active.
 {
  HEAP_SESSION(s);
  midArc(*s);
  s->quests.stages[4]=2;
  const auto journal=journalFor(*s);
  require(lacks(journal,"Next: The Topology of Rain:"),"§3: story quests 4-23 are excluded from the pointer");
 }
}

// --- §8d D9-5 journal behavior ---------------------------------------
void d95Journal() {
 HEAP_SESSION(s);
 s->quests.stages[1]=3; s->quests.endings[1]=1; s->quests.achievements=0;
 s->story.stage=6; s->story.visits=9; s->story.events=9; s->story.flags=kAskedSpecials;
 s->quests.stages[2]=3; s->quests.endings[2]=3; s->quests.unlockAchievement(6);
 s->fortune=FortuneEncounter::mainStory(); s->fortune.page=3;
 s->quests.stages[3]=3; s->quests.endings[3]=5; s->quests.unlockAchievement(1);
 s->winter.progress.stage=6; s->winter.progress.visits=9;
 s->world.enter(1); s->world.visited=(1u<<0)|(1u<<1);
 const auto journal=journalFor(*s);
 require(has(journal,"The Right Ramen (complete)"),"§8d: Q1 shows complete");
 require(has(journal,"Ending: Happy"),"§8d: Q1 shows ending 1 (Happy)");
 require(has(journal,"The Soft Soul (complete)"),"§8d: Q2 shows complete");
 require(has(journal,"Ending: Ambiguous"),"§8d: Q2 shows ending 3 (Ambiguous)");
 require(has(journal,"Two Bowls in Winter (complete)"),"§8d: Q3 shows complete");
 require(has(journal,"Ending: Romantic"),"§8d: Q3 shows ending 5 (Romantic)");
 require(has(journal,"The stray settles by his stool without being called"),"§8d: Q1 shows the terminal-stage result text");
 require(lacks(journal,"Next: The Right Ramen:"),"§8d: a completed Q1 has no next-step pointer");
 require(lacks(journal,"Next: The Soft Soul:"),"§8d: a completed Q2 has no next-step pointer");
 require(lacks(journal,"Next: Two Bowls in Winter:"),"§8d: a completed Q3 has no next-step pointer");
 // Q3 completes at the first-arc end though Year Two continues: the
 // continuation driver keeps moving, and the journal stays complete
 // with no false pointer and no crash.
 s->winter.continuation.stage=2; s->winter.continuation.visits=10;
 const auto again=journalFor(*s);
 require(has(again,"Two Bowls in Winter (complete)"),"§8d: Q3 stays complete while the Year Two driver continues");
 require(lacks(again,"Next: Two Bowls in Winter:"),"§8d: no false pointer while Year Two continues");
}

// --- §8f ricochet-434 save/load --------------------------------------
void ricochetSaveLoad() {
 // A maxed stacked egg ricochets to 400 (clamped), and a save with
 // that egg in flight loads successfully: the stored damage never
 // exceeds kMaxEggDamage, so validState accepts it.
 Arena a=combat(3); a.build[0]=maxedBuild(); a.build[0].ricochet=true; a.build[0].masteryRicochetDamage=20; a.soy[0]=Soy::Aged; place(a,0,0,0); place(a,1,0.8f,0);
 Inputs charge=idle(3); for(unsigned i=0;i<2;i++) { charge[i].charge=true; charge[i].aimX=1; charge[i].aimZ=0; }
 stepN(a,charge,60);
 Inputs rel=idle(3); rel[0].aimX=1; rel[1].aimX=1; a.step(rel);
 const ArenaEgg* e=eggFor(a,0);
 require(e!=nullptr && e->damage==362 && e->stacked,"§8f: the maxed stacked egg leaves at 362");
 stepN(a,idle(1),40);
 e=eggFor(a,0);
 require(e!=nullptr && e->bounced && e->damage==400 && e->stacked,"§8f: the maxed stacked egg ricochets to 400 (clamped) and stays stacked");
 require(validState(a),"§8f: an arena with a clamped bounced egg is a valid save state");
 const auto saved=saveArenaState(a);
 Arena b=combat(3);
 require(loadArenaState(saved,b),"§8f: a save with a clamped ricochet egg in flight loads successfully");
 const ArenaEgg* re=eggFor(b,0);
 require(re!=nullptr && re->bounced && re->damage==400,"§8f: the reloaded egg keeps its bounce and its clamped 400 damage");
 // Control: a hand-set 434 egg is rejected by the same validation,
 // which is why the clamp matters (a 434 egg in flight would break
 // the NEXT load of that save).
 Arena c=combat(1);
 ArenaEgg bad{}; bad.x=0; bad.z=0; bad.vx=1; bad.vz=0; bad.age=0; bad.owner=0; bad.active=true; bad.damage=434; bad.targetHeight=.65f; bad.travelTime=1;
 for(auto& s:c.eggs) if(!s.active) { s=bad; break; }
 require(!validState(c),"§8f: an arena with a 434 egg fails validation (the pre-clamp failure mode)");
 // No hit-site cap: the stacked clamped egg still hits for 600.
 Arena d=combat(1);
 require(manualHit(d,400,true)==600,"§8f: a stacked egg at 400 hits for 600 (hit-time 1.5x untouched)");
 // A plain egg without ricochet is unchanged by the clamp.
 Arena f=combat(1); f.build[0]=maxedBuild(); f.soy[0]=Soy::Aged; place(f,0,0,0);
 Inputs fc=idle(1); fc[0].charge=true; fc[0].aimX=1; fc[0].aimZ=0; stepN(f,fc,60);
 Inputs fr=idle(1); fr[0].aimX=1; f.step(fr);
 const ArenaEgg* fe=eggFor(f,0);
 require(fe!=nullptr && fe->damage==362 && !fe->bounced,"§8f: without ricochet the maxed egg stores 362 and does not bounce early");
}
}
int main() {
 textPins();
 kettleCard();
 m7Pointer();
 d95Journal();
 ricochetSaveLoad();
 std::cout<<"h_teach_tests: "<<checks<<" checks passed\n";
 return 0;
}

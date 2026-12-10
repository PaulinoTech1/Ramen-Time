// Named NPC depth pass 4: residents fail closed and settled talk
// does not repeat itself. Pins: invalid roster/Southbridge ids talk
// to nobody and mutate nothing (walk-up/Wave 2 already guard),
// corrupt lineIndex/familiarity normalize instead of reading past
// the line table, familiarity recognition fires once even when a
// SharedMeal (or an old save) jumps past the crossing, Wave 2
// settled talk supersedes the liberated line and the session banner
// carries the settled coda once (not again inside the lore append),
// and an absent NPC's away line prints once for the party, not once
// per player standing at the spot.
#include <cstdio>
#include <memory>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int checks=0,fails=0;
#define CHECK(c) do{++checks; if(!(c)){++fails; std::printf("FAIL %d: %s\n",__LINE__,#c);}}while(0)
static int occurrences(const std::string& text,const std::string& needle){
 int n=0; std::size_t pos=0;
 while((pos=text.find(needle,pos))!=std::string::npos){ n++; pos+=needle.size(); }
 return n;
}
int main(){
 CHECK(kNpcCount==9); CHECK(kSouthbridgeNpcCount==4);
 CHECK(kWave2ResidentCount==8); CHECK(kWalkupSpeakerCount==38);
 // Invalid ids fail closed, mutate nothing.
 {
  NpcRoster r; SouthbridgeNpcs sb;
  CHECK(!r.present(NpcId::Count));
  CHECK(!r.present(static_cast<NpcId>(-1)));
  CHECK(r.talk(NpcId::Count).empty());
  CHECK(r.talk(static_cast<NpcId>(-1)).empty());
  r.recordEvent(NpcId::Count,NpcEvent::Helped);
  CHECK(!r.knows(NpcId::Count,NpcEvent::Helped));
  CHECK(!sb.present(SouthbridgeNpcId::Count));
  CHECK(sb.talk(SouthbridgeNpcId::Count).empty());
  CHECK(sb.talk(static_cast<SouthbridgeNpcId>(-1)).empty());
  int fam=0; for(const auto& st:r.npcs) fam+=st.rel.familiarity;
  for(const auto& st:sb.npcs) fam+=st.familiarity;
  CHECK(fam==0);
 }
 // Corrupt rotation/familiarity normalize.
 {
  NpcRoster r; r.npcs[0].lineIndex=-1; r.npcs[0].rel.familiarity=-3;
  CHECK(!r.talk(NpcId::KindEmployee).empty());
  CHECK(r.npcs[0].lineIndex>=0 && r.npcs[0].lineIndex<4);
  CHECK(r.npcs[0].rel.familiarity>=0 && r.npcs[0].rel.familiarity<=10);
  SouthbridgeNpcs sb; sb.npcs[0].lineIndex=99; sb.npcs[0].familiarity=99;
  CHECK(!sb.talk(SouthbridgeNpcId::JuneCook).empty());
  CHECK(sb.npcs[0].lineIndex>=0 && sb.npcs[0].lineIndex<4);
  CHECK(sb.npcs[0].familiarity<=10);
 }
 // Recognition survives a familiarity jump and fires once, saved.
 {
  NpcRoster r; r.npcs[0].rel.familiarity=4;
  r.recordEvent(NpcId::KindEmployee,NpcEvent::SharedMeal);
  const std::string first=r.talk(NpcId::KindEmployee);
  CHECK(first.find("regular now")!=std::string::npos);
  const std::string second=r.talk(NpcId::KindEmployee);
  CHECK(second.find("regular now")==std::string::npos);
  NpcRoster loaded;
  CHECK(loadNpcRoster(saveNpcRoster(r),loaded));
  CHECK(loaded.talk(NpcId::KindEmployee).find("regular now")==std::string::npos);
 }
 // Ordinary crossing still recognizes exactly once.
 {
  NpcRoster r; std::string all;
  for(int i=0;i<7;i++) all+=r.talk(NpcId::KindEmployee)+"\n";
  CHECK(occurrences(all,"regular now")==1);
 }
 // Wave 2 settled supersedes liberated for every resident.
 for(int i=0;i<kWave2ResidentCount;i++){
  Wave2ResidentsState s;
  CHECK(s.talk(i,true,true)==kWave2Residents[static_cast<std::size_t>(i)].settledLine);
  CHECK(s.talk(i,true,true)!=kWave2Residents[static_cast<std::size_t>(i)].liberatedLine);
 }
 // Session: Maeve settled banner carries her settled coda once.
 {
  auto s=std::make_unique<Session>();
  s->opening.stage=OpeningStage::Fight; s->progress.beginRun(RunKind::Opening);
  s->arena=makeOpeningFight(); s->applyBuilds(); s->arena.setPresence(15);
  s->meal.beginFight(); s->progress.result=RunResult::Victory; s->world.enter(15);
  s->world.area=AreaId::ElmPark; s->world.walkers[0].x=-4.8f; s->world.walkers[0].z=-3.2f;
  s->clock.minuteOfDay=12*60; s->progress.defeats=1; s->bossProgress.susanoDefeated=true;
  s->bossProgress.bosses[static_cast<std::size_t>(BossId::BlizzardBroody)].defeated=true;
  std::array<Input,12> in{}; for(auto&i:in) i.connected=true;
  s->step(in,15); s->step(in,15);
  in[0].interact=true; s->step(in,15);
  CHECK(occurrences(s->ambientText,"I drew the footbridge without shadows")==1);
 }
 // Away line once for the party at Priya's spot before her window.
 {
  auto s=std::make_unique<Session>();
  s->opening.stage=OpeningStage::Fight; s->progress.beginRun(RunKind::Opening);
  s->arena=makeOpeningFight(); s->applyBuilds(); s->arena.setPresence(4095);
  s->meal.beginFight(); s->progress.result=RunResult::Victory; s->world.enter(4095);
  s->world.area=AreaId::Canal; s->clock.minuteOfDay=9*60;
  std::array<Input,12> in{}; for(auto&i:in) i.connected=true;
  s->step(in,4095); s->step(in,4095);
  for(int i=0;i<12;i++){ s->world.walkers[static_cast<std::size_t>(i)].x=0.f; s->world.walkers[static_cast<std::size_t>(i)].z=2.f; }
  const std::string prompt=s->npcPromptLines(4095);
  CHECK(occurrences(prompt,"is not here now")==1);
  CHECK(prompt.find("Priya (Conditional Friend) is not here now. Back at 11:00.")!=std::string::npos);
 }
 std::printf("npc_depth4: %d checks, %d fails\n",checks,fails);
 return fails?1:0;
}

// Exploration guide text (Feel Alive Batch B): C2 spoiler gating, A5
// tether feedback, A10 chat routing/prompts, A13 clock, A14 NPC
// prompts, A25 retreat line, A33 guide collapse. The guide is derived
// live from Session state; these tests pin the derivations, including
// the discovery single source (BossRecord.discovered, the map's rule).
#include <iostream>
#include <string>
#include <memory>
#include "gameplay/session.h"
// Session is 16680 bytes; heap-allocate every test Session (C9-2).
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void discover(Session& s,BossId id) { s.bossProgress.bosses[static_cast<std::size_t>(id)].discovered=true; }
static void defeat(Session& s,BossId id) { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)]; r.discovered=true; r.encountered=true; r.bestPhase=1; r.defeated=true; }
static unsigned bit(BossId id) { return 1u<<static_cast<unsigned>(id); }
// worldText with every liberation flag at its default and the discovery
// mask supplied: 13 flags, eggsFound, 13 flags, mask. The per-bit tests
// below self-verify the positions (a misplaced mask shows no lines).
static std::string guideWithMask(const DistrictWorld& w,unsigned presence,unsigned mask) {
 return worldText(w,presence,
  false,false,false,false,false,false,false,false,false,false,false,false,false,
  0,
  false,false,false,false,false,false,false,false,false,false,false,false,false,
  mask);
}
int main() {
 // --- C2: all 17 challenge lines gate on discovery. ---
 struct BossCase { AreaId area; BossId boss; const char* phrase; };
 static constexpr BossCase kCases[17]={
  {AreaId::ShrewsburyStreet,BossId::BrothBroker,"Broth Broker sells broth futures"},
  {AreaId::Canal,BossId::KettleWarden,"Kettle Warden enforces the three-ajitama rule"},
  {AreaId::Canal,BossId::TonkotsuTitan,"Tonkotsu Titan stirs the underground laboratory"},
  {AreaId::PortlandStreet,BossId::CensusHen,"Census Hen audits every bowl"},
  {AreaId::PortlandStreet,BossId::RailConductor,"Rail Conductor runs the timetable"},
  {AreaId::PortlandStreet,BossId::LanternFowl,"Lantern Fowl opens its eye"},
  {AreaId::KelleySquare,BossId::ChashuEmperor,"Chashu Emperor rules the pork house"},
  {AreaId::KelleySquare,BossId::ArchivistChick,"Archivist Chick reads the record"},
  {AreaId::WorcesterCommon,BossId::Glassbeak,"Glassbeak refracts the Common"},
  {AreaId::WorcesterCommon,BossId::TruffleTyrant,"Truffle Tyrant holds court"},
  {AreaId::WorcesterCommon,BossId::ChalkComb,"Chalk Comb divides by zero"},
  {AreaId::ElmPark,BossId::BlizzardBroody,"Blizzard Broody brings the whiteout"},
  {AreaId::WorcesterCommon,BossId::Bellringer,"Bellringer returns every echo"},
  {AreaId::SouthbridgeStreet,BossId::ChimneyRooster,"Chimney Rooster fans the soot"},
  {AreaId::NorwichStreet,BossId::LatticeBantam,"Lattice Bantam checks the load path"},
  {AreaId::QuinsigamondLake,BossId::BrineMatriarch,"Brine Matriarch tests every bowl"},
  {AreaId::QuinsigamondLake,BossId::OrchardHen,"Orchard Hen keeps the ledger"},
 };
 const unsigned allMask=(1u<<static_cast<unsigned>(BossId::Count))-1;
 for(const auto& c:kCases) {
  DistrictWorld w; w.enter(15); w.area=c.area;
  const auto hidden=worldText(w,15); // default mask 0 fails closed
  require(hidden.find(c.phrase)==std::string::npos,"an undiscovered boss shows no challenge line");
  const auto shown=guideWithMask(w,15,allMask);
  require(shown.find(c.phrase)!=std::string::npos,"a discovered boss shows its challenge line");
 }
 // Per-bit: one bit shows exactly one boss's line.
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Canal;
  const auto kettleOnly=guideWithMask(w,15,bit(BossId::KettleWarden));
  require(kettleOnly.find("Kettle Warden enforces")!=std::string::npos && kettleOnly.find("Tonkotsu Titan") ==std::string::npos,"the Kettle bit shows only the Kettle line");
  const auto titanOnly=guideWithMask(w,15,bit(BossId::TonkotsuTitan));
  require(titanOnly.find("Tonkotsu Titan stirs")!=std::string::npos && titanOnly.find("Kettle Warden")==std::string::npos,"the Titan bit shows only the Titan line");
  DistrictWorld c; c.enter(15); c.area=AreaId::WorcesterCommon;
  const auto glassOnly=guideWithMask(c,15,bit(BossId::Glassbeak));
  require(glassOnly.find("Glassbeak refracts")!=std::string::npos && glassOnly.find("Truffle Tyrant")==std::string::npos && glassOnly.find("Chalk Comb")==std::string::npos && glassOnly.find("Blizzard Broody")==std::string::npos && glassOnly.find("Bellringer")==std::string::npos,"the Glassbeak bit shows only the Glassbeak line");
 }
 // Beaten quiet lines ignore the mask (defeat implies discovery).
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Canal;
  const auto quiet=worldText(w,15,true); // canalLiberated, mask 0
  require(quiet.find("quiet now. The Kettle Warden is beaten")!=std::string::npos,"a beaten Warden goes quiet even with mask 0");
  DistrictWorld c; c.enter(15); c.area=AreaId::WorcesterCommon;
  const auto cQuiet=worldText(c,15,false,false,true); // commonLiberated, mask 0
  require(cQuiet.find("quiet now. Glassbeak is beaten")!=std::string::npos,"a beaten Glassbeak goes quiet even with mask 0");
 }
 // Golden and Susano lines are not discovery-gated: the Golden lines
 // key on defeat/rematch availability (story knowledge), the Susano
 // gate/convergence lines name no boss, and the fallen-Susano line
 // keys on defeat.
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Market;
  const auto rematch=worldText(w,15,false,false,false,false,false,false,false,false,true); // goldenRematchAvailable, mask 0
  require(rematch.find("The Golden Chicken has returned to the Market")!=std::string::npos,"the Golden rematch line shows without discovery");
  DistrictWorld c; c.enter(15); c.area=AreaId::WorcesterCommon;
  const auto gate=worldText(c,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,true); // susanoGateOpen, mask 0
  require(gate.find("the secret gate stands open where no gate was")!=std::string::npos && gate.find("Susano")==std::string::npos,"the open-gate line names no boss");
  const auto fallen=worldText(c,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,true); // susanoDefeated, mask 0
  require(fallen.find("the Susano Chicken has fallen")!=std::string::npos,"the fallen-Susano line shows on defeat");
 }
 // The Lake arrival line gates the Matriarch sentence on Brine discovery.
 {
  const auto hidden=areaArrivalLine(AreaId::QuinsigamondLake,false,0);
  require(hidden.find("Matriarch")==std::string::npos && hidden.find("Regatta Point")!=std::string::npos,"the undiscovered Lake line ends at Regatta Point");
  const auto shown=areaArrivalLine(AreaId::QuinsigamondLake,false,bit(BossId::BrineMatriarch));
  require(shown.find("The shallows are the Matriarch's broth-testing platform")!=std::string::npos,"the discovered Lake line names the Matriarch platform");
  require(areaArrivalLine(AreaId::QuinsigamondLake,false).find("Matriarch")==std::string::npos,"the default Lake line fails closed");
 }
 // --- C2 through the Session: the mask derives from bossProgress. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  require(s.discoveredBossMask()==0,"a fresh session discovers nothing");
  require(s.explorationGuideText(1).find("Kettle Warden")==std::string::npos,"a fresh Canal guide names no boss");
  discover(s,BossId::KettleWarden); discover(s,BossId::Glassbeak);
  require(s.discoveredBossMask()==(bit(BossId::KettleWarden)|bit(BossId::Glassbeak)),"the mask carries exactly the discovered bits");
  require(s.explorationGuideText(1).find("Kettle Warden enforces")!=std::string::npos && s.explorationGuideText(1).find("Tonkotsu Titan")==std::string::npos,"the guide shows the discovered challenge only");
  // Discovery persists: a Continue restores the naming.
  const auto saved=saveBossProgress(s.bossProgress);
  HEAP_SESSION(r); exploreIn(r,AreaId::Canal,1);
  require(r.restoreBossProgress(saved),"the boss record restores");
  require(r.explorationGuideText(1).find("Kettle Warden enforces")!=std::string::npos,"a restored session keeps the discovered naming");
 }
 // --- C2: boss prompts stay generic until discovery. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.world.walkers[0]={5.f,-2.f}; // pressure house
  require(s.bossSpotAt(0)==BossId::KettleWarden,"the spot is the Warden either way");
  const auto generic=s.explorationGuideText(1);
  require(generic.find("A ramen shop waits here. Press Confirm to step inside.")!=std::string::npos && generic.find("Kettle Warden")==std::string::npos,"an undiscovered boss prompts generically");
  discover(s,BossId::KettleWarden);
  require(s.explorationGuideText(1).find("Step inside The Harding Kettle. Press Confirm to enter, walk to the counter, and order the Canal Miso-Tonkotsu.")!=std::string::npos,"a discovered boss prompts by name");
 }
 // --- C2: guard prompts stay generic until discovery. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.world.walkers[0]={6.5f,0.f}; // the guarded east gate
  s.step(idle(),1); // refreshes the guard state
  require(s.explorationGuideText(1).find("AT GATE - A boss guards the ")!=std::string::npos,"an undiscovered guard prompts generically");
  discover(s,BossId::KettleWarden);
  s.step(idle(),1);
  require(s.explorationGuideText(1).find("AT GATE - The Kettle Warden guards the ")!=std::string::npos,"a discovered guard prompts by name");
 }
 // --- C2: the objective gates the NextSeal and SusanoGate names; the
 // Recovery objective names no boss at all (Boss 2026-11-15: Geno's
 // errand at Miss Ramen, not another boss fight). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.progress.defeats=1; s.world.visits[static_cast<int>(AreaId::Canal)]=1;
  require(s.explorationGoal().find("The errand")!=std::string::npos && s.explorationGoal().find("Miss Ramen")!=std::string::npos && s.explorationGoal().find("Southbridge Street")!=std::string::npos,"the Recovery objective names the errand at Miss Ramen");
  require(s.explorationGoal().find("Kettle Warden")==std::string::npos && s.explorationGoal().find("guardian of the pressure house")==std::string::npos && s.explorationGoal().find("pressure house")==std::string::npos,"the Recovery objective never funnels the party into the Warden fight");
  discover(s,BossId::KettleWarden);
  require(s.explorationGoal().find("Miss Ramen")!=std::string::npos && s.explorationGoal().find("Kettle Warden")==std::string::npos,"the Recovery objective keeps the errand even once the Warden is discovered");
  HEAP_SESSION(v); exploreIn(v,AreaId::Market,1); v.progress.openingVictory=true;
  require(v.explorationGoal().find("A seal holder waits in the Canal District.")!=std::string::npos && v.explorationGoal().find("Seals 0/14")!=std::string::npos && v.explorationGoal().find("Kettle Warden")==std::string::npos,"the NextSeal objective names the district only until discovery");
  discover(v,BossId::KettleWarden);
  require(v.explorationGoal().find("The Kettle Warden holds a seal in the Canal District.")!=std::string::npos,"the NextSeal objective names the seal holder once discovered");
  HEAP_SESSION(r); exploreIn(r,AreaId::WorcesterCommon,1); r.progress.openingVictory=true;
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") defeat(r,def.id);
  { auto& gld=r.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)]; gld.defeated=true; gld.encountered=true; gld.bestPhase=3; }
  r.domain.domainUnlocked=true; r.domain.domainActivatedOnFinalGolden=true; r.domain.domainLastSpentDay=1;
  require(r.explorationGoal().find("face what waits beyond it.")!=std::string::npos && r.explorationGoal().find("Susano")==std::string::npos,"the SusanoGate objective hides the name until the offer was shown");
  r.bossProgress.susanoDiscovered=true;
  require(r.explorationGoal().find("face the Susano Chicken.")!=std::string::npos,"the SusanoGate objective names Susano once discovered");
 }
 // --- A5: the tether clamp surfaces, solo parties hear nothing. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.world.walkers[0]={-7.f,0.f};
  s.step(idle(),1);
  require(s.world.tetherClampTicks==0,"a solo party never clamps");
  require(s.explorationGuideText(1).find("Stay together")==std::string::npos,"a solo guide carries no stay-together line");
  HEAP_SESSION(p); exploreIn(p,AreaId::Market,7);
  require(p.explorationGuideText(7).find("Stay together: the party travels as one.")!=std::string::npos,"a co-op guide states the stay-together rule");
  { auto pin=idle(); pin[0].x=-1.f; pin[1].x=1.f; pin[2].x=-1.f; p.step(pin,7); } // all three players participate, so all anchor the tether
  // Three players, not two: at the 8.0 radius a two-player spread can
  // reach at most 7.0 from its centroid and never clamps, so the clamp
  // observation needs a third player to stretch the spread past 8.0.
  p.world.walkers[0]={-7.f,0.f}; p.world.walkers[1]={7.f,0.f}; p.world.walkers[2]={-7.f,0.f};
  p.step(idle(),7);
  require(p.world.tetherClampTicks==240 && p.world.lastTetherClampPlayer==1,"a spread party clamps and the observation records the last mover held");
  require(p.explorationGuideText(7).find("Stay together: P2 (Theo) was held at the party edge.")!=std::string::npos,"the clamp names the player who was held");
  p.world.walkers[0]={-1.8f,1.5f}; p.world.walkers[1]={-0.6f,1.5f}; p.world.walkers[2]={-1.2f,1.5f};
  for(int t=0;t<240;t++) p.step(idle(),7);
  require(p.world.tetherClampTicks==0,"the clamp notice expires after 240 ticks");
  require(p.explorationGuideText(7).find("Stay together: the party travels as one.")!=std::string::npos && p.explorationGuideText(7).find("was held")==std::string::npos,"the notice falls back to the standing rule");
  p.world.walkers[2]={6.5f,1.5f};
  require(p.explorationGuideText(7).find("Hold Guard and Dodge to regroup. The picture stays with the players near the lead.")!=std::string::npos,"a cook past the picture is told how to regroup");
  // The observation is transient: it never reaches the save record.
  DistrictWorld w; w.enter(15); w.tetherClampTicks=240; w.lastTetherClampPlayer=1;
  DistrictWorld plain; plain.enter(15);
  require(saveWorld(w)==saveWorld(plain),"the clamp observation changes no save byte");
  DistrictWorld restored; require(loadWorld(saveWorld(w),restored),"the record round-trips");
  require(restored.tetherClampTicks==0 && restored.lastTetherClampPlayer==-1,"a load starts with no clamp notice");
  require(validWorld(w),"the observation fields keep the world valid");
 }
 // --- A13: the clock line rides the guide head. ---
 {
  WorldClock c;
  require(clockText(c)=="Day 1, 08:00","a fresh clock reads Day 1, 08:00");
  for(int t=0;t<60;t++) c.step();
  require(clockText(c)=="Day 1, 08:01","sixty ticks advance one game minute");
  c.minuteOfDay=0; c.day=2; require(clockText(c)=="Day 2, 00:00","midnight zero-pads");
  c.minuteOfDay=1439; require(clockText(c)=="Day 2, 23:59","the last minute of the day reads 23:59");
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  const auto guide=s.explorationGuideText(1);
  require(guide.find("Day 1, 08:00")!=std::string::npos,"the guide carries the clock line");
  require(guide.find("Tip: Dodge mounts")<guide.find("Day 1, 08:00") && guide.find("Day 1, 08:00")<guide.find("WALKING |"),"the clock sits after the hints and before the area detail");
  for(int t=0;t<60;t++) s.step(idle(),1);
  require(s.explorationGuideText(1).find("Day 1, 08:01")!=std::string::npos,"the guide clock advances with play");
  s.scooterMountedThisSession=true; s.mapOpenedThisSession=true;
  require(s.explorationGuideText(1).find("Day 1, 08:01")!=std::string::npos,"the clock line survives cleared hints");
 }
 // --- A14: NPC talk prompts mirror the routing guards. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.step(idle(),1); // steps the roster: 08:00 puts Mara, Abernathy, and Geno on shift
  require(s.npcs.present(NpcId::KindEmployee),"Mara is present at 08:00 in the Market");
  s.world.walkers[0]={0.f,-0.5f}; // Mara, in the ring outside the cook chat disc (A10: the chat wins inside its disc)
  require(s.explorationGuideText(1).find("P1 (June): Press Confirm to talk to Mara (Kind Employee).")!=std::string::npos,"the guide prompts Mara by name");
  s.world.walkers[0]={-3.f,4.f}; // Geno
  require(s.explorationGuideText(1).find("Press Confirm to talk to Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen).")!=std::string::npos,"the Geno prompt carries his full title");
  // The prompt is the routing: a press at Mara talks to Mara.
  s.world.walkers[0]={0.f,-0.5f};
  s.step(idle(),1); s.step(idle(),1); // clear the release hold
  auto go=idle(); go[0].interact=true; s.step(go,1);
  require(s.ambientText.find("Mara (Kind Employee):")!=std::string::npos,"a press at the prompted NPC talks to her");
  // The gate guard: Silas stands by the east gate, but a player at the
  // gate travels; the gate is not a chat spot.
  s.world.walkers[0]={6.5f,0.f};
  require(s.explorationGuideText(1).find("talk to Silas")==std::string::npos,"no talk prompt inside a gate trigger");
  // Out of schedule: nobody is prompted after closing.
  s.clock.minuteOfDay=1200; // 20:00
  s.step(idle(),1);
  s.world.walkers[0]={0.f,-2.f};
  require(s.explorationGuideText(1).find("talk to Mara")==std::string::npos,"no talk prompt when Mara is off shift");
  // Southbridge locals prompt the same way, and the press talks.
  HEAP_SESSION(b); exploreIn(b,AreaId::SouthbridgeStreet,1);
  b.step(idle(),1);
  require(b.southbridgeNpcs.present(SouthbridgeNpcId::JuneCook),"June is present at 08:00 in Southbridge");
  b.world.walkers[0]={-2.5f,-2.f}; // June
  require(b.explorationGuideText(1).find("Press Confirm to talk to June (Miss Ramen cook).")!=std::string::npos,"the guide prompts June by name");
  b.step(idle(),1); b.step(idle(),1);
  auto talk=idle(); talk[0].interact=true; b.step(talk,1);
  require(b.ambientText.find("June (Miss Ramen cook):")!=std::string::npos,"a press at the prompted local talks to her");
 }
 // --- A25: the retreat line shows away from the Market only. ---
 {
  HEAP_SESSION(m); exploreIn(m,AreaId::Market,1);
  require(m.explorationGuideText(1).find("Press Square (Collect) to return to the Market.")==std::string::npos,"no retreat line in the Market");
  HEAP_SESSION(c); exploreIn(c,AreaId::Canal,1);
  require(c.explorationGuideText(1).find("Press Square (Collect) to return to the Market.")!=std::string::npos,"the Canal guide names the retreat");
  HEAP_SESSION(t); exploreIn(t,AreaId::TechnocopiaLobby,1);
  require(t.explorationGuideText(1).find("Press Square (Collect) to return to the Market.")==std::string::npos,"no retreat line in the Technocopia lobby");
  HEAP_SESSION(u);
  require(u.explorationGuideText(1).find("Press Square (Collect) to return to the Market.")==std::string::npos,"no retreat line outside exploration");
 }
 // --- A33: the static block collapses after the first visit. ---
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::Canal; w.visits[1]=1;
  const auto first=worldText(w,15);
  // H-F8: the landmark list is cut from the guide, so the first visit
  // shows the schematic sentence and the Woostah line but no landmark
  // name or blurb.
  require(first.find("Hand-authored schematic")!=std::string::npos && first.find("the valley neighborhood")==std::string::npos && first.find("Woostah, the city of 7 Bowls")!=std::string::npos,"H-F8: the first visit shows the schematic and Woostah, no landmark blurb");
  w.visits[1]=2; w.visited|=(1u<<1);
  const auto revisit=guideWithMask(w,15,bit(BossId::KettleWarden));
  require(revisit.find("Hand-authored schematic")==std::string::npos && revisit.find("the valley neighborhood")==std::string::npos && revisit.find("Woostah, the city of 7 Bowls")==std::string::npos,"a revisit drops the schematic, blurbs, and Woostah line");
  require(revisit.find("Landmarks:")==std::string::npos,"H-F8: a revisit keeps no landmark-list line");
  require(revisit.find("East gate (right, stone arch)")!=std::string::npos && revisit.find("Kettle Warden enforces")!=std::string::npos,"a revisit keeps gates and boss lines");
  // The collapse follows real travel: the second Canal arrival is
  // short. The route runs Canal -> Kelley -> Canal (both guards
  // defeated above), never revisiting the Market: the second Market
  // visit fires a story beat that consumes the frame until the player
  // advances it, which would starve an idle-stepping route.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  // Every gate guard defeated (regionals and pigs), so the crossings
  // run unblocked. Susano guards no gate and stays unbeaten: its
  // record has validity coupling a bare defeat would break.
  for(int b=0;b<static_cast<int>(BossId::Count);b++) { const auto id=static_cast<BossId>(b); if(id!=BossId::SusanoChicken) defeat(s,id); }
  s.world.walkers[0]={0.f,0.f}; s.step(idle(),1);
  { auto go=idle(); go[0].interact=true; s.world.walkers[0]={6.5f,0.f}; s.world.gateCooldown=0; s.step(go,1); }
  require(s.world.area==AreaId::Canal && s.world.visits[1]==1,"the first crossing reaches the Canal");
  require(s.explorationGuideText(1).find("Hand-authored schematic")!=std::string::npos,"the first Canal arrival shows the full block");
  s.world.walkers[0]={0.f,0.f}; s.step(idle(),1);
  { auto go=idle(); go[0].interact=true; s.world.walkers[0]={6.5f,0.f}; s.world.gateCooldown=0; s.step(go,1); }
  require(s.world.area==AreaId::KelleySquare,"the east crossing reaches Kelley Square");
  s.world.walkers[0]={0.f,0.f}; s.step(idle(),1);
  { auto go=idle(); go[0].interact=true; s.world.walkers[0]={-6.5f,0.f}; s.world.gateCooldown=0; s.step(go,1); }
  require(s.world.area==AreaId::Canal && s.world.visits[1]==2,"the return crossing reaches the Canal again");
  require(s.explorationGuideText(1).find("Hand-authored schematic")==std::string::npos && s.explorationGuideText(1).find("Landmarks:")==std::string::npos,"H-F8: the second Canal arrival shows the collapsed block, no landmark list");
 }
 // --- A10: Dodge and Collect are never hijacked by chats. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.step(idle(),1);
  s.world.walkers[0]={0.f,-2.4f}; // the cook spot, where players spawn/return
  auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
  require(!s.chats.active() && s.world.scooters[0].riding,"Dodge at the cook spot mounts the scooter instead of opening a chat");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.step(idle(),1);
  s.world.walkers[0]={0.f,-2.4f};
  auto collect=idle(); collect[0].collect=true; s.step(collect,1);
  require(!s.chats.active() && s.meal.counterOpen,"Collect at the cook spot opens the counter instead of opening a chat");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.step(idle(),1);
  s.world.walkers[0]={3.f,2.f}; // Bram's spot
  auto collect=idle(); collect[0].collect=true; s.step(collect,1);
  require(!s.chats.active() && s.world.area==AreaId::Market,"Collect at a chat spot outside the Market retreats instead of opening a chat");
 }
 // --- A10: Confirm opens chats through routing, and the guide prompts it. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.step(idle(),1); // roster steps: Mara is on shift at 08:00
  s.world.walkers[0]={0.f,-2.4f}; // the cook spot, 0.4 from Mara
  const auto guide=s.explorationGuideText(1);
  require(guide.find("Nearby: Kuru Kuru cook | Kuru Kuru counter")!=std::string::npos,"the guide names the nearby cook");
  // Selection (Batch 2): two candidates here (the cook chat and
  // Mara), so the single-chat prompt is replaced by the selection
  // line; the default pick is the chat, as before.
  require(guide.find("[1/2] Kuru Kuru cook")!=std::string::npos,"the guide shows the cook as the default pick");
  require(guide.find("Flick the right stick to choose, Confirm to talk.")!=std::string::npos,"the guide explains choosing");
  require(guide.find("talk to Mara")==std::string::npos,"no Mara prompt where the chat wins the press");
  s.step(idle(),1); s.step(idle(),1);
  auto go=idle(); go[0].interact=true; s.step(go,1);
  require(s.chats.active() && s.chats.speaker==0 && s.chats.initiator==0,"Confirm at the cook spot opens the cook chat");
 }
 {
  // Wave 2 moved the Broker to the Shrewsbury trading floor; Tess
  // keeps her Market corner. The boss prompt wins at the floor while
  // the Broker is unbeaten, and Tess chats in the Market either way.
  HEAP_SESSION(s); exploreIn(s,AreaId::ShrewsburyStreet,1);
  discover(s,BossId::BrothBroker);
  s.step(idle(),1);
  s.world.walkers[0]={kTradingFloorX,kTradingFloorZ};
  require(s.explorationGuideText(1).find("Step inside Shrewsbury Exchange Noodle Bar. Press Confirm to enter, walk to the counter, and order the Golden Tare Exchange Bowl.")!=std::string::npos,"the boss prompt wins at the trading floor while the Broker is unbeaten");
  require(s.explorationGuideText(1).find("chat with Tess")==std::string::npos,"no Tess chat prompt at the Shrewsbury trading floor");
  s.step(idle(),1); s.step(idle(),1);
  auto go=idle(); go[0].interact=true; s.step(go,1); // step inside the noodle bar
  require(s.shopVisit.active && !s.regionalActive(),"Confirm at the trading floor steps inside");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,1);}
  s.step(idle(),1); s.step(go,1); s.step(idle(),1); s.step(go,1); // menu, order
  require(s.regionalActive() && s.regional->id()==BossId::BrothBroker,"ordering at the counter starts the Broker fight");
  HEAP_SESSION(t); exploreIn(t,AreaId::Market,1);
  defeat(t,BossId::BrothBroker);
  t.step(idle(),1);
  t.world.walkers[0]={5.f,2.f};
  require(t.explorationGuideText(1).find("Press Confirm to chat with Tess - bowl runner.")!=std::string::npos,"the Tess chat prompt shows in the Market");
  t.step(idle(),1); t.step(idle(),1);
  auto talk=idle(); talk[0].interact=true; t.step(talk,1);
  require(t.chats.active() && t.chats.speaker==3,"Confirm at Tess opens her chat");
 }
 {
  // The panel needs the fortune read first.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.step(idle(),1);
  s.world.walkers[0]={-5.f,2.f};
  require(s.explorationGuideText(1).find("clean floor panel")==std::string::npos,"no panel discovery before the fortune read");
  require(s.explorationGuideText(1).find("chat with The clean floor panel")==std::string::npos,"no panel prompt before the fortune read");
  s.step(idle(),1); s.step(idle(),1);
  auto go=idle(); go[0].interact=true; s.step(go,1);
  require(!s.chats.active(),"Confirm at the panel does nothing before the fortune read");
  s.fortune.page=3;
  require(s.explorationGuideText(1).find("Nearby: The clean floor panel")!=std::string::npos,"the panel is discovered after the fortune read");
  // Selection (Batch 2): two candidates here (the panel chat and
  // Abernathy, 1.0 away), so the single-chat prompt is replaced by
  // the selection line; the default pick is the panel, as before.
  require(s.explorationGuideText(1).find("[1/2] The clean floor panel")!=std::string::npos,"the panel prompt appears after the fortune read");
  require(s.explorationGuideText(1).find("Flick the right stick to choose, Confirm to talk.")!=std::string::npos,"the guide explains choosing at the panel");
  s.step(idle(),1); s.step(idle(),1);
  auto talk=idle(); talk[0].interact=true; s.step(talk,1);
  require(s.chats.active() && s.chats.speaker==5,"Confirm at the panel opens the observation after the fortune read");
 }
 {
  // Bram, and the couple's alternation.
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.step(idle(),1);
  s.world.walkers[0]={3.f,2.f};
  require(s.explorationGuideText(1).find("Press Confirm to chat with Bram - noodle porter.")!=std::string::npos,"the guide prompts Bram");
  s.step(idle(),1); s.step(idle(),1);
  auto go=idle(); go[0].interact=true; s.step(go,1);
  require(s.chats.active() && s.chats.speaker==4,"Confirm at Bram opens his chat");
  HEAP_SESSION(c); exploreIn(c,AreaId::Canal,1);
  c.winter.progress.stage=1; // the couple is met
  c.step(idle(),1);
  c.world.walkers[0]={-3.f,2.4f};
  require(c.explorationGuideText(1).find("Press Confirm to chat with Mira.")!=std::string::npos,"the guide prompts Mira first");
  c.step(idle(),1); c.step(idle(),1);
  auto talk=idle(); talk[0].interact=true; c.step(talk,1);
  require(c.chats.active() && c.chats.speaker==1,"Confirm at the table opens Mira's chat");
  c.chats.close();
  c.step(idle(),1); c.step(idle(),1);
  require(c.explorationGuideText(1).find("Press Confirm to chat with Eli.")!=std::string::npos,"the guide prompts Eli second");
  c.step(talk,1);
  require(c.chats.active() && c.chats.speaker==2,"Confirm at the table opens Eli's chat next");
  // No prompt at a gate: a player standing at a gate travels.
  c.chats.close();
  c.world.walkers[0]={6.5f,0.f};
  require(c.chatPromptLines(1).empty(),"no chat prompt inside a gate trigger");
 }
 // --- A10: the prompt mirror, swept. ---
 {
  // At every grid point in every area, the chat prompt shows exactly
  // when a Confirm press opens a chat, in both the undefeated state
  // (boss triggers claim their discs) and the all-defeated state
  // (the triggers fall through). States diverted before routing (the
  // winter modal) are skipped, not failed: the mirror is about the
  // routing loop, and those states never reach it.
  int swept=0, skipped=0;
  for(int defeatedState=0;defeatedState<2;defeatedState++) for(int a=0;a<10;a++) {
   const auto area=static_cast<AreaId>(a);
   for(float x=-6.f;x<=6.f;x+=1.f) for(float z=-4.f;z<=4.f;z+=1.f) {
    HEAP_SESSION(s); exploreIn(s,area,1);
    if(defeatedState==1) for(int b=0;b<static_cast<int>(BossId::Count);b++) { const auto id=static_cast<BossId>(b); if(id!=BossId::SusanoChicken) defeat(s,id); }
    s.step(idle(),1);
    s.world.walkers[0]={x,z};
    // Selection (Batch 2): with 2+ candidates the chat prompt is
    // replaced by the selection line, which names the current pick.
    // No flick ever reaches these fresh sessions, so the resolved
    // pick is always candidates[0]; the mirror counts the selection
    // line as the prompt exactly when it names a chat.
    const auto cands=s.talkCandidates(0);
    const bool selectionShowsChat=s.talkPromptSuppressedBySelection(0) && !cands.empty() &&
      cands[0].kind==TalkCandidateKind::Chat;
    const bool promptShown=!s.chatPromptLines(1).empty() || selectionShowsChat;
    const int idBefore=s.chatBranchId(0);
    auto go=idle(); go[0].interact=true; s.step(go,1);
    if(s.winter.modalActive()) { skipped++; continue; }
    swept++;
    require(s.chats.active()==promptShown,"prompt/routing agreement at the swept point");
    if(s.chats.active()) require(s.chats.speaker==idBefore,"the opened speaker is the prompted one");
   }
  }
  require(swept>2000 && skipped<swept,"the sweep covered the grid in both states");
 }
 // --- Technocopia doors name their Confirm action (fix batch 0606). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1);
  s.world.walkers[0]={2.f,-9.f};
  require(s.explorationGuideText(1).find("Press Confirm to enter Technocopia.")!=std::string::npos,"the guide names the Technocopia entrance at its trigger");
  s.world.walkers[0]={0.f,0.f};
  require(s.explorationGuideText(1).find("Press Confirm to enter Technocopia.")==std::string::npos,"the entrance prompt clears away from the trigger");
  s.world.area=AreaId::TechnocopiaLobby; s.world.walkers[0]={-3.f,0.f};
  require(s.explorationGuideText(1).find("Press Confirm to leave Technocopia.")!=std::string::npos,"the guide names the lobby exit at its trigger");
  s.world.walkers[0]={3.f,0.f};
  require(s.explorationGuideText(1).find("Press Confirm to ride the elevator to floor 6.")!=std::string::npos,"the guide names the lobby elevator at its trigger");
  s.world.area=AreaId::TechnocopiaResearch; s.world.walkers[0]={3.f,0.f};
  require(s.explorationGuideText(1).find("Press Confirm to ride the elevator to the lobby.")!=std::string::npos,"the guide names the floor 6 elevator at its trigger");
 }
 // --- Scooter points to the objective (Boss 2026-12-08). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.progress.openingVictory=true; // next seal: Kettle Warden, Canal (east)
  require(s.scooterObjectiveLine(1).empty(),"no scooter line while parked");
  require(s.explorationGuideText(1).find("Scooter ->")==std::string::npos,"the guide carries no scooter line while parked");
  s.world.scooters[0].mount(true);
  require(s.objectiveGateSide()==1,"the objective gate side from the Market is east");
  const auto line=s.scooterObjectiveLine(1);
  require(line.find("Scooter -> objective: EAST")!=std::string::npos,"the scooter points east toward the objective");
  require(line.find("east gate")!=std::string::npos,"the scooter line names the gate to take");
  require(s.explorationGuideText(1).find("Scooter -> objective: EAST")!=std::string::npos,"the guide carries the scooter line while riding");
  s.world.area=AreaId::Canal;
  require(s.objectiveGateSide()==0,"no gate side when the objective is here");
  // Same-district pointer (traversal refinement 2026-12-09): the line
  // now names the direction to the objective point instead of a bare
  // "objective is here"; that wording remains only at the point itself
  // (pinned in scooter_traversal_tests).
  require(s.scooterObjectiveLine(1).find("Scooter -> objective:")!=std::string::npos,"the scooter line points within the district");
  s.world.scooters[0].dismount();
  require(s.scooterObjectiveLine(1).empty(),"the scooter line clears on dismount");
  // Southbound: the Geno errand from Portland Street to Miss Ramen
  // on Southbridge Street takes the south gate.
  HEAP_SESSION(w); exploreIn(w,AreaId::PortlandStreet,1);
  w.progress.defeats=1; // Recovery: errand to Southbridge Street
  w.world.scooters[0].mount(true);
  require(w.objectiveGateSide()==-2,"the objective gate side from Portland to Southbridge is south");
  require(w.scooterObjectiveLine(1).find("SOUTH")!=std::string::npos,"the scooter points south toward the objective");
 }
 std::cout<<"exploration guide checks passed: "<<checks<<"\n";
 return 0;
}

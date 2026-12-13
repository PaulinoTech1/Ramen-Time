// Susano M5: the Census Hen is reachable from Portland Street and
// Glassbeak from Worcester Common. The ledger office and the glass
// garden trigger their fights from exploration; victory records defeat +
// restaurant liberation + the Ledger/Prism Seal in BossProgress (RTBOSS
// roundtrips it); a party wipe ends the fight with no progress lost.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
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
static const BossRecord& census(const Session& s) { return s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)]; }
static const BossRecord& glass(const Session& s) { return s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)]; }
// Start a regional fight by interacting at the spot; the caller positions
// the walker first. Returns true when the fight started.
static bool interactAt(Session& s,float x,float z,unsigned presence) {
 auto in=idle(); s.step(in,presence); // clear the post-enter hold
 s.world.walkers[0].x=x; s.world.walkers[0].z=z;
 auto press=idle(); press[0].interact=true;
 s.step(press,presence); // step inside the shop
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,presence);}
  s.step(idle(),presence); s.step(press,presence); s.step(idle(),presence); s.step(press,presence); // counter menu, order
 return s.regionalActive();
}
// Weaken the active boss to one egg and pin it in front of player 0.
// Resolve the regional entrance cinematic the way a player would: wait
// for the prompt, dodge, wait for the QTE to finish. The encounter is
// frozen until the intro resolves.
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
static void weakenAndPin(Session& s) {
 resolveIntro(s,1); // the entrance cinematic runs before combat: the killing egg must wait for it
 s.regional->setBossHealth(5);
 auto& p0=s.regional->arena().players[0];
 p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
 s.regional->setBossPos(0,-2);
}
// Fire the killing egg and step until the fight ends (or 60 ticks pass).
static void killWithEgg(Session& s,unsigned presence) {
 auto fire=idle(); fire[0].fire=true;
 s.step(fire,presence);
 for(int i=0;i<60 && s.regionalActive();i++) s.step(idle(),presence);
}
int main() {
 // --- The ledger office is on Portland Street; the glass garden on the Common ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet);
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f;
  require(s.world.nearLedgerOffice(0),"the ledger office is at (-5,2) on Portland Street");
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  require(!s.world.nearLedgerOffice(0),"the street center is not the ledger office");
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=2.f;
  require(!s.world.nearLedgerOffice(0),"the ledger office trigger is Portland-only");
  s.world.area=AreaId::WorcesterCommon;
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=2.f;
  require(s.world.nearGlassGarden(0),"the glass garden is at (5,2) on Worcester Common");
  s.world.walkers[0].x=0; s.world.walkers[0].z=0;
  require(!s.world.nearGlassGarden(0),"the Turtle Boy statue is not the glass garden");
  s.world.area=AreaId::Market;
  s.world.walkers[0].x=5.f; s.world.walkers[0].z=2.f;
  require(!s.world.nearGlassGarden(0),"the glass garden trigger is Common-only");
 }
 // --- worldText names both challenges until liberation, then the quiet spots ---
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::PortlandStreet;
  const unsigned portland=(1u<<static_cast<unsigned>(BossId::CensusHen))|(1u<<static_cast<unsigned>(BossId::RailConductor))|(1u<<static_cast<unsigned>(BossId::LanternFowl)); // C2: discovered, so the challenge lines show
  const auto before=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,portland);
  require(before.find("Census Hen")!=std::string::npos,"Portland Street names the Census Hen challenge");
  require(before.find("press Confirm to step inside, walk to the counter, and order")!=std::string::npos,"Portland Street tells the player how to challenge it");
  const auto after=worldText(w,15,false,true,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,portland);
  require(after.find("liberated")!=std::string::npos,"a liberated Portland Street says so");
  // Liberating the Census Hen removes only the ledger challenge. Portland
  // Street also holds the Rail Conductor (Fourteen Seals M1, a separate
  // unliberated challenge), so the street still offers a challenge until
  // that is beaten too.
  require(after.find("Census Hen audits every bowl here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")==std::string::npos,"a liberated Portland Street offers no ledger challenge");
  require(after.find("Rail Conductor runs the timetable here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")!=std::string::npos,"the Rail Conductor challenge remains until it is liberated");
  // Both liberated: no challenge remains on Portland Street. (Positional:
  // canal, portland, common, titan, truffle, kelley, brothWalker,
  // missRamen, goldenRematch, goldenDefeated, convergenceAvailable,
  // convergenceComplete, bettys, eggsFound, susanoGate, susanoDefeated,
  // railLiberated.)
  const auto both=worldText(w,15,false,true,false,false,false,false,false,false,false,false,false,false,false,0,false,false,true,false,false,false,false,false,false,false,false,false,true);
  require(both.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fully liberated Portland Street offers no challenge");
  w.area=AreaId::WorcesterCommon;
  const unsigned common=(1u<<static_cast<unsigned>(BossId::Glassbeak))|(1u<<static_cast<unsigned>(BossId::TruffleTyrant))|(1u<<static_cast<unsigned>(BossId::ChalkComb))|(1u<<static_cast<unsigned>(BossId::BlizzardBroody))|(1u<<static_cast<unsigned>(BossId::Bellringer)); // C2: discovered, so the challenge lines show
  const auto cBefore=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,common);
  require(cBefore.find("Glassbeak")!=std::string::npos,"the Common names the Glassbeak challenge");
  require(cBefore.find("press Confirm to step inside, walk to the counter, and order")!=std::string::npos,"the Common tells the player how to challenge it");
  const auto cAfter=worldText(w,15,false,false,true,false,false,false,false,false,false,false,false,false,false,0,false,false,false,false,false,false,false,false,false,false,false,false,false,common);
  require(cAfter.find("liberated")!=std::string::npos,"a liberated Common says so");
  // Liberating Glassbeak removes only the Glassbeak challenge. The Common
  // also holds the Truffle Tyrant (Susano M6, a separate unliberated
  // challenge), so the area still offers a challenge until that is beaten.
  require(cAfter.find("Glassbeak refracts the Common here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")==std::string::npos,"a liberated Common offers no Glassbeak challenge");
  require(cAfter.find("Truffle Tyrant holds court in the truffle house here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")!=std::string::npos,"the Truffle Tyrant challenge remains until it is liberated");
  // A fully liberated Common also has the Chalk Comb beaten (M3) and the
  // Blizzard Broody beaten (M5), or the geometry hall / snowfield still
  // offers its challenge.
  const auto cBoth=worldText(w,15,false,false,true,false,true,false,false,false,false,false,false,false,false,0,false,false,false,false,true,false,true,false,false,true);
  require(cBoth.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fully liberated Common offers no challenge");
 }
 // --- Interact at the ledger office starts the Census Hen fight (solo) ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  require(interactAt(s,-5.f,2.f,1),"interact at the ledger office starts the Census Hen fight");
  require(s.regional->bossHealth()==600,"solo Census Hen has 600 HP");
  require(s.regional->id()==BossId::CensusHen,"the active fight is the Census Hen");
  require(census(s).discovered && census(s).encountered,"the Hen is discovered and encountered on fight start");
  require(!census(s).defeated,"the Hen is not defeated on fight start");
  require(s.ambientText.find("Census Hen")!=std::string::npos,"the fight start announces the Hen");
  require(s.world.area==AreaId::PortlandStreet,"the fight stays on Portland Street");
 }
 // --- Interact at the glass garden starts the Glassbeak fight (solo) ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon,1);
  require(interactAt(s,5.f,2.f,1),"interact at the glass garden starts the Glassbeak fight");
  require(s.regional->bossHealth()==500,"solo Glassbeak has 500 HP");
  require(s.regional->id()==BossId::Glassbeak,"the active fight is Glassbeak");
  require(glass(s).discovered && glass(s).encountered,"Glassbeak is discovered and encountered on fight start");
  require(!glass(s).defeated,"Glassbeak is not defeated on fight start");
  require(s.ambientText.find("Glassbeak")!=std::string::npos,"the fight start announces Glassbeak");
  require(s.world.area==AreaId::WorcesterCommon,"the fight stays on the Common");
 }
 // --- Interact elsewhere on either street starts no fight ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  require(!interactAt(s,0,0,1),"interact away from the ledger office starts no fight");
  Session t; exploreIn(t,AreaId::WorcesterCommon,1);
  require(!interactAt(t,0,0,1),"interact at the Turtle Boy statue starts no boss fight");
 }
 // --- Landing the killing egg on the Hen records victory, liberation, the seal ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  require(interactAt(s,-5.f,2.f,1),"the fight starts");
  weakenAndPin(s);
  killWithEgg(s,1);
  require(!s.regionalActive(),"the fight ends on victory");
  require(census(s).defeated && census(s).restaurantLiberated && census(s).rewardClaimed,"victory records defeat, liberation, and the reward claim");
  require(census(s).victoryCount==1 && census(s).bestPhase==1,"victory counts once at phase 1");
  require(sealCount(s.bossProgress)==1,"one seal: the Ledger Seal");
  require(s.levels[0].level==2,"the victory grants 100 XP: level 1 becomes level 2");
  BossProgress reloaded;
  require(loadBossProgress(saveBossProgress(s.bossProgress),reloaded),"RTBOSS saves after the victory");
  require(reloaded.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated && reloaded.bosses[static_cast<std::size_t>(BossId::CensusHen)].restaurantLiberated,"RTBOSS restores defeat and liberation");
  require(sealCount(reloaded)==1,"the reloaded progress still counts one seal");
  require(validBossProgress(reloaded),"the reloaded progress is valid");
 }
 // --- Both new bosses defeated in one session: two seals ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  require(interactAt(s,-5.f,2.f,1),"the Hen fight starts");
  weakenAndPin(s);
  killWithEgg(s,1);
  require(census(s).defeated,"the Hen is defeated");
  require(sealCount(s.bossProgress)==1,"one seal after the Hen");
  // Walk to the Common and challenge Glassbeak.
  s.world.area=AreaId::WorcesterCommon;
  require(interactAt(s,5.f,2.f,1),"the Glassbeak fight starts");
  weakenAndPin(s);
  killWithEgg(s,1);
  require(glass(s).defeated,"Glassbeak is defeated");
  require(sealCount(s.bossProgress)==2,"two seals: Ledger and Prism");
 }
 // --- A defeated boss cannot be challenged again ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet,1);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  require(!interactAt(s,-5.f,2.f,1),"a defeated Hen cannot be challenged again");
  Session t; exploreIn(t,AreaId::WorcesterCommon,1);
  auto& g=t.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)];
  g.discovered=true; g.encountered=true; g.defeated=true; g.restaurantLiberated=true; g.rewardClaimed=true; g.bestPhase=1; g.victoryCount=1;
  require(!interactAt(t,5.f,2.f,1),"a defeated Glassbeak cannot be challenged again");
 }
 // --- A party wipe ends the fight with no progress lost ---
 {
  Session s; exploreIn(s,AreaId::PortlandStreet);
  require(interactAt(s,-5.f,2.f,15),"the fight starts");
  resolveIntro(s,15); // the entrance cinematic runs before combat
  for(unsigned i=0;i<4;i++) s.regional->arena().players[i].health=0;
  s.step(idle(),15);
  require(!s.regionalActive(),"the fight ends on a party wipe");
  require(!census(s).defeated && census(s).victoryCount==0,"a wipe records no defeat and no victory");
  require(census(s).encountered,"the wipe still counts as an encounter");
  // Batch P2, A8: the wipe return offers the two-press retry, so the
  // first press arms and the second rebuilds the fight.
  { auto in=idle(); s.step(in,15); s.world.walkers[0]={-5.f,2.f}; auto press=idle(); press[0].interact=true; s.step(press,15); }
  require(!s.regionalActive(),"the first press after a wipe arms the retry");
  require(s.regionalWipeRetryArmed,"the retry is armed");
  { auto press=idle(); press[0].interact=true; s.step(idle(),15); s.step(press,15); }
  require(s.regionalActive(),"the Hen can be challenged again after a wipe");
 }
 std::cout<<"census-glassbeak-world tests: "<<checks<<" checks passed\n";
 return 0;
}

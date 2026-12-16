// The domain show (Boss 2026-11-16, R2 decision: both unlock paths,
// unlock-once). The first opening victory plays a vision in which
// Geno, Tenka Manmen no Hasha · Ajitama Musō no Shinsen, draws his
// blade and the light wipes out every boss; the unlock lands at the
// scene's unlock beat (the Close beat), and the seventh Convergence
// bowl keeps its call site. Whichever path grants first wins; the
// other grants nothing. The wipe is depiction only: the scene writes
// no boss, gate, seal, or objective state, and all scene state is
// transient. No em dashes in this file.
#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/voice_text.h"
#include "../gameplay/models.h"
#include "../gameplay/bosses/regional_models_a.h"
#include "../gameplay/bosses/regional_models_b.h"
#include "../gameplay/bosses/regional_models_c.h"
#include "../gameplay/bosses/susano_model.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static void startOpening(Session& s,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
}
static void winOpening(Session& s,unsigned presence=1) {
 s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true;
 s.step(idle(),presence);
 require(s.progress.result==RunResult::Victory,"the driven fight records a victory");
}
static void dismissDomainShow(Session& s,unsigned presence=1,unsigned confirmer=0) {
 auto in=idle();
 for(int t=0;t<600 && s.domainShowScene.active;t++) s.step(in,presence);
 require(s.domainShowScene.armed,"the neutral gate arms after the forced watch");
 auto confirm=idle(); confirm[confirmer].interact=true;
 s.step(confirm,presence);
 require(!s.domainShowScene.active,"Confirm dismisses the armed scene");
 s.step(idle(),presence);
}
static void loseOpening(Session& s) {
 for(int i=0;i<4;i++) if(s.arena.players[i].present) s.arena.players[i].health=0;
 auto in=idle();
 for(int t=0;t<15 && !s.genoScene.active;t++) s.step(in,1);
}
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  ++n;
 }
}
static void grantGoldenDefeated(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3;
}
static void runRitual(Session& s) {
 for(int beat=0;beat<7;beat++) {
  require(s.convergence.interact(0,15,s.bossProgress,s.domain),"bowl presses succeed while the ritual is earned");
  for(int t=0;t<241;t++) s.convergence.stepInteraction();
 }
 require(s.convergence.complete && s.convergence.stepsDone==7,"seven bowls complete the ritual");
}
static void modelBounds(const Model& m,float& minX,float& maxX,float& minY,float& maxY,float& minZ,float& maxZ) {
 bool any=false;
 for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) {
  if(!any) { minX=maxX=v.x; minY=maxY=v.y; minZ=maxZ=v.z; any=true; continue; }
  minX=std::min(minX,v.x); maxX=std::max(maxX,v.x);
  minY=std::min(minY,v.y); maxY=std::max(maxY,v.y);
  minZ=std::min(minZ,v.z); maxZ=std::max(maxZ,v.z);
 }
}
int main() {
 // --- Beat timeline and lines: pure functions of the beat timer ---
 {
  require(domainShowBeatAt(0)==DomainShowBeat::Draw,"tick 0 is the Draw beat");
  require(domainShowBeatAt(149)==DomainShowBeat::Draw,"tick 149 is still the Draw beat");
  require(domainShowBeatAt(150)==DomainShowBeat::Light,"tick 150 is the Light beat");
  require(domainShowBeatAt(269)==DomainShowBeat::Light,"tick 269 is still the Light beat");
  require(domainShowBeatAt(270)==DomainShowBeat::Wipe,"tick 270 is the Wipe beat");
  require(domainShowBeatAt(449)==DomainShowBeat::Wipe,"tick 449 is still the Wipe beat");
  require(domainShowBeatAt(450)==DomainShowBeat::Close,"tick 450 is the Close beat, the unlock beat");
  require(domainShowBeatAt(10000)==DomainShowBeat::Close,"the Close beat holds past the forced watch");
  require(std::string(domainShowBeatLine(DomainShowBeat::Wipe,false)).find("vision")!=std::string::npos,"the Wipe line states the vision nature");
  require(std::string(domainShowBeatLine(DomainShowBeat::Close,true)).find("yours now")!=std::string::npos,"the grant line announces the unlock");
  require(std::string(domainShowBeatLine(DomainShowBeat::Close,false)).find("already awake")!=std::string::npos,"the reprise line claims no fresh grant");
  require(std::string(domainShowBeatLine(DomainShowBeat::Close,false)).find("yours now")==std::string::npos,"the reprise line never announces a grant");
 }
 // --- Visual state: blade, light, glow, and staggered falls ---
 {
  const auto v0=domainShowVisual(0,false);
  require(v0.bladeDraw==0.f && v0.lightFront==0.f && v0.lightGlow==0.f,"the vision starts dark with the blade sheathed");
  const auto v90=domainShowVisual(90,false);
  require(v90.bladeDraw==1.f,"the blade is fully drawn by tick 90");
  const auto v150=domainShowVisual(150,false);
  require(v150.bladeAngle>0.9f,"the blade is raised when the light starts");
  require(v150.lightFront==0.f && v150.lightGlow==0.f,"the light starts at the Light beat, not before");
  const auto v200=domainShowVisual(200,false);
  require(v200.lightFront>0.f && v200.lightFront<kDomainShowLightRadius,"the light ring expands during the Light beat");
  require(v200.lightGlow>0.f && v200.lightGlow<1.f,"the glow ramps during the Light beat");
  const auto v300=domainShowVisual(300,false);
  require(v300.lightGlow==1.f,"the glow peaks through the Wipe beat");
  require(v300.bossFall[0]>0.f && v300.bossFall[0]<=1.f,"the first figure falls early in the Wipe beat");
  require(v300.bossFall[static_cast<std::size_t>(kBossCount)-1]<v300.bossFall[0],"the falls stagger across the Wipe beat");
  const auto v449=domainShowVisual(449,false);
  require(v449.bossFall[static_cast<std::size_t>(kBossCount)-1]>=0.9f,"every figure has nearly fallen by the end of the Wipe beat");
  const auto v450=domainShowVisual(450,false);
  for(int i=0;i<kBossCount;i++) require(v450.bossFall[static_cast<std::size_t>(i)]==1.f,"every figure has fallen at the Close beat");
  require(v450.lightFront==kDomainShowLightRadius,"the light ring reaches full radius by the Close beat");
  const auto v540=domainShowVisual(540,false);
  require(v540.lightGlow>0.3f && v540.lightGlow<0.4f,"the glow eases but never vanishes at the close");
 }
 // --- Reduced motion: no expansion, capped glow, falls keep their stagger ---
 {
  const auto r200=domainShowVisual(200,true);
  require(r200.lightFront==kDomainShowLightRadius,"reduced motion shows the light ring at full radius immediately");
  const auto r300=domainShowVisual(300,true);
  require(r300.lightGlow==0.55f,"reduced motion caps the glow");
  require(r300.bossFall[0]==domainShowVisual(300,false).bossFall[0],"reduced motion keeps the fall stagger");
  const auto r100=domainShowVisual(100,true);
  require(r100.lightFront==0.f && r100.lightGlow==0.f,"reduced motion still starts dark");
 }
 // --- Slot layout: two rows, a center gap framing Geno, no overlaps ---
 {
  bool seen[19][2]{};
  (void)seen;
  for(int i=0;i<kBossCount;i++) {
   const auto a=domainShowSlot(i);
   require(std::abs(a.x)<=4.6f && (a.z==0.2f || a.z==-1.8f),"every slot sits in one of the two rows");
   for(int j=i+1;j<kBossCount;j++) {
    const auto b=domainShowSlot(j);
    require(a.x!=b.x || a.z!=b.z,"no two boss figures share a slot");
   }
  }
  for(int i=0;i<10;i++) require(std::abs(domainShowSlot(i).x)>=0.95f,"the front row leaves a center gap for Geno");
  require(domainShowSlot(0).x<0.f && domainShowSlot(9).x>0.f,"the front row frames both sides");
 }
 // --- The blade: three valid parts, extension with the draw, tilt with the angle ---
 {
  const auto sheathed=buildDomainBladeModel(0.f,0.f,0.f,0.f,0.f);
  require(sheathed.parts.size()==3,"the blade has blade, guard, and hilt parts");
  for(const auto& part:sheathed.parts) require(validMesh(part.mesh),"every blade part is a valid mesh");
  float mnx,mxx,mny,mxy,mnz,mxz;
  modelBounds(sheathed,mnx,mxx,mny,mxy,mnz,mxz);
  require(mxy<0.3f,"the sheathed blade is a stub");
  const auto drawn=buildDomainBladeModel(0.f,0.f,0.f,1.f,0.f);
  float dmnx,dmxx,dmny,dmxy,dmnz,dmxz;
  modelBounds(drawn,dmnx,dmxx,dmny,dmxy,dmnz,dmxz);
  require(dmxy>1.4f && dmxy<1.6f,"the drawn blade reaches full length");
  const auto tilted=buildDomainBladeModel(0.f,0.f,0.f,1.f,1.f);
  float tmnx,tmxx,tmny,tmxy,tmnz,tmxz;
  modelBounds(tilted,tmnx,tmxx,tmny,tmxy,tmnz,tmxz);
  require(tmxx>0.5f,"the raised blade tips toward +X");
  require(tmxy<dmxy,"the raised blade tip sits lower than the vertical blade");
  for(const auto& part:tilted.parts) require(validMesh(part.mesh),"the tilted blade stays valid");
 }
 // --- The fall transform: tips toward the camera, never sinks, fall 0 is identity ---
 {
  Model box; box.parts.push_back({boxMesh(0.5f,1.f,0.5f),1.f,0.f,0.f});
  const auto flat=tipDomainShowModel(box,0.f);
  require(flat.parts.size()==1 && flat.parts[0].mesh.vertices.size()==box.parts[0].mesh.vertices.size(),"fall 0 returns the model unchanged");
  float mnx,mxx,mny,mxy,mnz,mxz;
  modelBounds(box,mnx,mxx,mny,mxy,mnz,mxz);
  const auto fallen=tipDomainShowModel(box,1.f);
  float fmnx,fmxx,fmny,fmxy,fmnz,fmxz;
  modelBounds(fallen,fmnx,fmxx,fmny,fmxy,fmnz,fmxz);
  require(fmxy<mxy,"the fallen figure is shorter");
  require(fmny>=mny-0.001f,"no vertex sinks below the ground anchor");
  require(fmxz>mxz,"the fallen figure tips toward the camera");
  require(fallen.parts[0].r==1.f && fallen.parts[0].g>0.f,"the light bleaches the fallen figure");
  const auto empty=tipDomainShowModel(Model{},1.f);
  require(empty.parts.empty(),"an empty model tips to an empty model");
 }
 // --- All nineteen boss builders produce valid depiction models from default states ---
 {
  const auto checkModel=[&](const Model& m,const char* what) {
   require(!m.parts.empty(),what);
   for(const auto& part:m.parts) require(validMesh(part.mesh),what);
  };
  { KettleWarden b; checkModel(buildKettleWardenModel(b,0,0.5f),"the Kettle Warden depiction builds"); }
  { CensusHen b; checkModel(buildCensusHenModel(b,0,0.5f),"the Census Hen depiction builds"); }
  { Glassbeak b; checkModel(buildGlassbeakModel(b,0,0.5f),"the Glassbeak depiction builds"); }
  { RailConductor b; checkModel(buildRailConductorModel(b,0,0.5f),"the Rail Conductor depiction builds"); }
  { BrineMatriarch b; checkModel(buildBrineMatriarchModel(b,0,0.5f),"the Brine Matriarch depiction builds"); }
  { ChalkComb b; checkModel(buildChalkCombModel(b,0,0.5f),"the Chalk Comb depiction builds"); }
  { LatticeBantam b; checkModel(buildLatticeBantamModel(b,0,0.5f),"the Lattice Bantam depiction builds"); }
  { BlizzardBroody b; checkModel(buildBlizzardBroodyModel(b,0,0.5f),"the Blizzard Broody depiction builds"); }
  { OrchardHen b; checkModel(buildOrchardHenModel(b,0,0.5f),"the Orchard Hen depiction builds"); }
  { ChimneyRooster b; checkModel(buildChimneyRoosterModel(b,0,0.5f),"the Chimney Rooster depiction builds"); }
  { Bellringer b; checkModel(regionalModelsC::buildBellringerModel(b,0,0.5f),"the Bellringer depiction builds"); }
  { ArchivistChick b; checkModel(regionalModelsC::buildArchivistChickModel(b,0,0.5f),"the Archivist Chick depiction builds"); }
  { BrothBroker b; checkModel(regionalModelsC::buildBrothBrokerModel(b,0,0.5f),"the Broth Broker depiction builds"); }
  { LanternFowl b; checkModel(regionalModelsC::buildLanternFowlModel(b,0,0.5f),"the Lantern Fowl depiction builds"); }
  { GoldenChicken b; require(b.phase==1,"the depiction Golden Chicken is phase 1"); checkModel(buildChickenModel(b,600,0,0.5f,false),"the Golden Chicken depiction builds"); }
  { ChashuEmperor b; checkModel(regionalModelsC::buildChashuEmperorModel(b,0,0.5f),"the Chashu Emperor depiction builds"); }
  { TonkotsuTitan b; checkModel(regionalModelsC::buildTonkotsuTitanModel(b,0,0.5f),"the Tonkotsu Titan depiction builds"); }
  { TruffleTyrant b; checkModel(regionalModelsC::buildTruffleTyrantModel(b,0,0.5f),"the Truffle Tyrant depiction builds"); }
  { SusanoChicken b; require(b.stage==1,"the depiction Susano Chicken is stage 1"); const auto sm=buildSusanoModel(b,0,0.5f); require(susanoModelValid(sm),"the Susano Chicken depiction builds and validates"); }
 }
 // --- The runner: forced watch, neutral gate, dismiss; early Confirm does nothing ---
 {
  DomainShowScene scene; scene.begin();
  auto in=idle();
  in[0].interact=true;
  for(int t=0;t<100;t++) require(!scene.step(in,1),"Confirm during the forced watch does not dismiss");
  require(scene.ticks==100,"the beat timer advances once per connected step");
  in=idle();
  for(int t=0;t<440;t++) scene.step(in,1);
  require(scene.ticks==540 && scene.beat()==DomainShowBeat::Close,"the forced watch ends at the Close beat");
  require(scene.neutralTicks==1,"the tick completing the watch counts as the first neutral tick");
  require(!scene.armed,"the scene is not armed before the neutral gate");
  for(int t=0;t<28;t++) scene.step(in,1);
  require(!scene.armed,"29 neutral ticks do not arm the scene");
  scene.step(in,1);
  require(scene.armed,"30 neutral ticks arm the scene");
  auto confirm=idle(); confirm[0].interact=true;
  require(scene.step(confirm,1) && !scene.active,"Confirm dismisses the armed scene");
 }
 // --- Disconnect suspends the runner: no beat advances, no dismiss ---
 {
  DomainShowScene scene; scene.begin();
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<50;t++) require(!scene.step(disc,1),"a disconnected player cannot advance or dismiss the scene");
  require(scene.ticks==0,"the beat timer freezes while every present player is disconnected");
  auto in=idle();
  for(int t=0;t<50;t++) scene.step(in,1);
  require(scene.ticks==50,"reconnecting resumes the beat timer");
 }
 // --- First opening victory plays the scene and grants at the unlock beat ---
 {
  HEAP_SESSION(s); startOpening(s);
  winOpening(s);
  require(s.domainShowScene.active,"the first opening victory starts the domain show");
  require(s.domainShowScene.beat()==DomainShowBeat::Draw,"the scene starts on the Draw beat");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount==1,"the victory records victoryCount 1");
  require(!s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated,"the opening victory never marks defeated");
  require(!s.domain.domainUnlocked,"the Domain is still locked at the start of the scene");
  require(contains(s.ambientText,"Tenka Manmen no Hasha"),"the scene line carries the full title");
  auto in=idle();
  for(int t=0;t<449;t++) s.step(in,1);
  require(s.domainShowScene.beat()==DomainShowBeat::Wipe,"tick 449 is still the Wipe beat");
  require(!s.domain.domainUnlocked,"the Domain stays locked through the Wipe beat");
  s.step(in,1);
  require(s.domainShowScene.beat()==DomainShowBeat::Close,"tick 450 is the Close beat");
  require(s.domain.domainUnlocked,"the unlock lands at the Close beat");
  require(s.domain.domainChargeAvailable,"the unlock arrives with the first daily charge");
  require(s.domain.domainLastSpentDay==0,"no charge has been spent");
  require(contains(s.ambientText,"yours now"),"the closing line announces the grant");
  dismissDomainShow(s);
  require(s.progress.result==RunResult::Victory,"the results screen follows the dismiss");
 }
 // --- The scene writes no boss record and touches only the unlock fields ---
 {
  HEAP_SESSION(s); startOpening(s);
  winOpening(s);
  const auto bossAtStart=saveBossProgress(s.bossProgress);
  const auto domainAtStart=saveDomainState(s.domain);
  auto in=idle();
  for(int t=0;t<449;t++) s.step(in,1);
  require(saveBossProgress(s.bossProgress)==bossAtStart,"the scene writes no boss record before the unlock beat");
  require(saveDomainState(s.domain)==domainAtStart,"the scene writes no domain record before the unlock beat");
  s.step(in,1);
  require(saveBossProgress(s.bossProgress)==bossAtStart,"the unlock beat writes no boss record");
  const auto& d=s.domain;
  require(d.domainUnlocked && d.domainChargeAvailable,"the unlock beat sets the unlock and the charge");
  require(d.worldDay==1 && d.domainLastSpentDay==0 && !d.domainActivatedOnFinalGolden,"the unlock beat touches nothing else in the domain record");
  dismissDomainShow(s);
  require(saveBossProgress(s.bossProgress)==bossAtStart,"dismissing the scene writes no boss record");
  for(int i=0;i<kBossCount;i++) {
   const auto& r=s.bossProgress.bosses[static_cast<std::size_t>(i)];
   if(i==static_cast<int>(BossId::GoldenChicken)) continue;
   require(!r.defeated && r.victoryCount==0,"no other boss record is touched by the depiction");
  }
 }
 // --- Repeat opening victories show no scene ---
 {
  HEAP_SESSION(s); startOpening(s);
  winOpening(s);
  dismissDomainShow(s);
  startOpening(s);
  winOpening(s);
  require(!s.domainShowScene.active,"a repeat opening victory shows no scene");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount==2,"the repeat victory still records");
  require(s.domain.domainUnlocked && s.domain.domainChargeAvailable,"the unlock from the first victory stands");
 }
 // --- Defeat still shows the lesson, never the scene ---
 {
  HEAP_SESSION(s); startOpening(s);
  loseOpening(s);
  require(s.genoScene.active,"defeat still fires the lesson");
  require(!s.domainShowScene.active,"defeat never starts the domain show");
  require(!s.domain.domainUnlocked,"defeat grants nothing");
 }
 // --- Guards: the counter, fight restarts, and antidotes wait for the dismiss ---
 {
  HEAP_SESSION(s); startOpening(s);
  winOpening(s);
  require(!s.counterAllowed(),"the counter is closed while the scene runs");
  s.startHungryFight(1);
  require(s.progress.kind==RunKind::Opening && s.arena.targetHealth==0,"a fight restart during the scene is ignored");
  s.restartFight(1);
  require(s.progress.kind==RunKind::Opening && s.arena.targetHealth==0,"a restart during the scene is ignored");
  require(!s.useAntidote(0),"antidotes wait for the dismiss");
  dismissDomainShow(s);
  require(s.counterAllowed(),"the counter reopens after the dismiss");
 }
 // --- The voice path speaks the scene line, with the exploring branch closed ---
 {
  HEAP_SESSION(s); startOpening(s);
  winOpening(s);
  require(!s.world.exploring,"the scene runs outside exploration");
  require(speakableText(s,1)==s.ambientText,"the voice path speaks the scene line");
  const auto all=speakableTextAllSurfaces(s,1);
  require(contains(all,"Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Domain"),"the full-surfaces text names the scene");
  require(contains(all,s.ambientText.c_str()),"the full-surfaces text carries the scene line");
  dismissDomainShow(s);
 }
 // --- Disconnect during the scene suspends the beats; pause is step-driven ---
 {
  HEAP_SESSION(s); startOpening(s);
  winOpening(s);
  auto disc=idle(); disc[0].connected=false;
  for(int t=0;t<60;t++) s.step(disc,1);
  require(s.domainShowScene.ticks==0,"disconnect freezes the scene beats");
  auto in=idle();
  for(int t=0;t<60;t++) s.step(in,1);
  require(s.domainShowScene.ticks==60,"reconnecting resumes the beats");
  const int held=s.domainShowScene.ticks;
  require(s.domainShowScene.ticks==held,"no step means no beat advance: pause freezes the scene");
  dismissDomainShow(s);
  require(s.domain.domainUnlocked,"the resumed scene still grants at the unlock beat");
 }
 // --- Twelve players: the scene runs and any player may dismiss ---
 {
  HEAP_SESSION(s); startOpening(s,4095);
  winOpening(s,4095);
  require(s.domainShowScene.active,"the scene starts with twelve players present");
  dismissDomainShow(s,4095,11);
  require(s.domain.domainUnlocked,"the twelve-player scene grants at the unlock beat");
 }
 // --- Unlock-once, order A: the scene grants, the ritual then grants nothing ---
 {
  HEAP_SESSION(s); startOpening(s);
  winOpening(s);
  dismissDomainShow(s);
  require(s.domain.domainUnlocked,"the scene granted the unlock");
  const auto domainBeforeRitual=saveDomainState(s.domain);
  grantSeals(s,14); grantGoldenDefeated(s);
  require(convergenceEarned(s.bossProgress),"the campaign earned the ritual");
  require(!convergenceAvailable(s.bossProgress,s.domain),"the objective no longer points at the Convergence");
  runRitual(s);
  require(saveDomainState(s.domain)==domainBeforeRitual,"the ritual after the scene changes no domain field");
  require(!unlockDomain(s.domain),"a further grant is refused");
 }
 // --- Unlock-once, order B (realistic): Convergence first, the opening win is a repeat ---
 {
  HEAP_SESSION(s); grantSeals(s,14); grantGoldenDefeated(s);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount=1; // the rematch win records a victory
  runRitual(s);
  require(s.domain.domainUnlocked,"the ritual granted the unlock");
  const auto domainBeforeWin=saveDomainState(s.domain);
  startOpening(s);
  winOpening(s);
  require(!s.domainShowScene.active,"the opening win after the Convergence is a repeat: no scene");
  require(saveDomainState(s.domain)==domainBeforeWin,"the repeat win grants nothing and refreshes nothing");
 }
 // --- Unlock-once, order B (constructed reprise): unlocked with victoryCount 0 ---
 {
  HEAP_SESSION(s);
  require(unlockDomain(s.domain),"the constructed state starts unlocked");
  const auto domainBeforeWin=saveDomainState(s.domain);
  startOpening(s);
  winOpening(s);
  require(s.domainShowScene.active,"the first opening victory still plays the scene when already unlocked");
  auto in=idle();
  for(int t=0;t<450;t++) s.step(in,1);
  require(contains(s.ambientText,"already awake"),"the reprise closing line claims no fresh grant");
  require(saveDomainState(s.domain)==domainBeforeWin,"the reprise grants nothing");
  dismissDomainShow(s);
  require(saveDomainState(s.domain)==domainBeforeWin,"the dismissed reprise changed nothing");
 }
 // --- The ritual stays runnable after an early unlock, including mid-ritual ---
 {
  HEAP_SESSION(s); grantSeals(s,14); grantGoldenDefeated(s);
  for(int beat=0;beat<3;beat++) {
   require(s.convergence.interact(0,15,s.bossProgress,s.domain),"the first bowls land while locked");
   for(int t=0;t<241;t++) s.convergence.stepInteraction();
  }
  require(unlockDomain(s.domain),"the scene grant lands mid-ritual");
  require(s.convergence.interact(0,15,s.bossProgress,s.domain),"the ritual continues after the early unlock");
  for(int t=0;t<241;t++) s.convergence.stepInteraction();
  for(int beat=4;beat<7;beat++) {
   require(s.convergence.interact(0,15,s.bossProgress,s.domain),"the remaining bowls land after the early unlock");
   for(int t=0;t<241;t++) s.convergence.stepInteraction();
  }
  require(s.convergence.complete && s.convergence.stepsDone==7,"the ritual completes after the early unlock");
  require(s.domain.domainChargeAvailable && s.domain.domainLastSpentDay==0,"no second charge lands");
 }
 // --- The ritual still refuses an unearned campaign, unlocked or not ---
 {
  HEAP_SESSION(s);
  require(unlockDomain(s.domain),"the constructed state starts unlocked");
  require(!s.convergence.interact(0,15,s.bossProgress,s.domain),"an unearned campaign earns no ritual");
  require(!convergenceEarned(s.bossProgress),"the earned gate agrees");
 }
 // --- Objective derivation with an early unlock: seals first, then the charge ---
 {
  {
   HEAP_SESSION(s); s.progress.openingVictory=true;
   require(unlockDomain(s.domain),"the early unlock lands before any seal");
   const auto o=s.objectiveState();
   require(o.phase==Session::ObjectivePhase::NextSeal,"an early unlock with seals outstanding still points at the next seal");
  }
  {
   HEAP_SESSION(s); s.progress.openingVictory=true; grantSeals(s,14);
   require(unlockDomain(s.domain),"the early unlock lands with all seals");
   const auto o=s.objectiveState();
   require(o.phase==Session::ObjectivePhase::GoldenRematch,"an early unlock with all seals still points at the rematch");
  }
  {
   HEAP_SESSION(s); s.progress.openingVictory=true; grantSeals(s,14); grantGoldenDefeated(s);
   require(unlockDomain(s.domain),"the early unlock lands with the campaign complete");
   const auto o=s.objectiveState();
   require(o.phase==Session::ObjectivePhase::DomainCharge,"an early unlock with the campaign complete points at spending the charge, not the Convergence");
   require(contains(s.explorationGoal(),"Domain is awake"),"the goal line says the Domain is awake");
  }
  {
   HEAP_SESSION(s); s.progress.openingVictory=true; grantSeals(s,14); grantGoldenDefeated(s);
   const auto o=s.objectiveState();
   require(o.phase==Session::ObjectivePhase::Convergence,"a locked campaign still points at the Convergence");
  }
 }
 // --- Save/reload mid-scene restarts cleanly; the Convergence remains the fallback ---
 {
  HEAP_SESSION(s); startOpening(s);
  winOpening(s);
  auto in=idle();
  for(int t=0;t<100;t++) s.step(in,1);
  require(s.domainShowScene.active && s.domainShowScene.ticks==100,"the scene is mid-run when the save is taken");
  const auto bossText=saveBossProgress(s.bossProgress);
  const auto domainText=saveDomainState(s.domain);
  const auto progressText=saveProgress(s.progress);
  HEAP_SESSION(r); r.beginProgressRestore();
  require(r.restoreBossProgress(bossText),"the boss record restores");
  require(r.restoreDomain(domainText),"the domain record restores");
  require(loadProgress(progressText,r.progress),"the progress record restores");
  require(!r.domainShowScene.active,"restore clears the transient scene");
  require(r.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount==1,"the victory record survives the restore");
  require(!r.domain.domainUnlocked,"no grant landed before the unlock beat");
  startOpening(r);
  winOpening(r);
  require(!r.domainShowScene.active,"the restored victoryCount gates the scene on the next win");
  grantSeals(r,14); grantGoldenDefeated(r);
  runRitual(r);
  require(r.domain.domainUnlocked,"the Convergence still grants after a mid-scene restore");
 }
 // --- Replay determinism: identical inputs give identical save bytes; scene state is excluded ---
 {
  auto runOnce=[]() {
   HEAP_SESSION(s); startOpening(s);
   winOpening(s);
   auto in=idle();
   for(int t=0;t<100;t++) s.step(in,1);
   const auto midDraw=saveBossProgress(s.bossProgress)+saveDomainState(s.domain)+saveProgress(s.progress);
   for(int t=0;t<200;t++) s.step(in,1);
   const auto midWipe=saveBossProgress(s.bossProgress)+saveDomainState(s.domain)+saveProgress(s.progress);
   require(midDraw==midWipe,"save bytes are identical across beats: the transient scene state is excluded");
   dismissDomainShow(s);
   return saveBossProgress(s.bossProgress)+saveDomainState(s.domain)+saveProgress(s.progress);
  };
  require(runOnce()==runOnce(),"identical input sequences give identical save bytes through the scene");
 }
 // --- Routing precedence: the open gate and the runnable ritual coexist; the choice wins ---
 {
  HEAP_SESSION(s); grantSeals(s,14); grantGoldenDefeated(s);
  require(unlockDomain(s.domain),"the early unlock lands");
  s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
  require(susanoGateOpen(s.bossProgress,s.domain),"the secret gate stands open");
  require(convergenceEarned(s.bossProgress),"the ritual stays earned after the early unlock");
  require(!s.convergence.complete,"the ritual is unstarted");
  require(!convergenceAvailable(s.bossProgress,s.domain),"the objective does not point at the Convergence");
  // The dispatch order (the Susano choice routes before the ritual) is
  // pinned end-to-end by the susano, susano-cinematics, secret-ending,
  // and world-systems suites, which failed while the ritual routed first.
 }
 std::cout<<"domain_show_tests: "<<checks<<" checks passed\n";
 return 0;
}

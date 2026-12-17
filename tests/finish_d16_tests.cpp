// D16 (HW-0 2026-12-17, P3): the red "GATE LOCKED - Defeat the boss
// guarding this gate to open the east gate" banner stayed up inside the
// Kettle Warden's ramen shop, on top of the shop's own text. The street
// walkers stay put while the party is inside (shop_interior_visit.h), so
// the pressure house's walker still stood 2.24 from the guarded east
// gate and gatePromptLines kept feeding [LOCKED GATE] into the banner
// and the guide. Inside a shop the street gate is out of view: no
// locked-gate line. Walking back out brings it back.
#include "gameplay/session.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
using namespace ramen;
static int checks;
static void check(bool ok,const char* what){ ++checks; if(!ok){ std::fprintf(stderr,"finish_d16 check %d failed: %s\n",checks,what); std::exit(1);} }
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
static void press(Session& s) { auto in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1); }
int main(){
 auto storage=std::make_unique<Session>(); Session& s=*storage;
 exploreIn(s,AreaId::Canal);
 s.world.walkers[0]={kPressureHouseX,kPressureHouseZ}; // the HW-0 repro spot, next to the guarded east gate
 s.step(idle(),1);
 check(s.streetGateGuard(AreaId::Canal,1)==BossId::KettleWarden,"the Kettle Warden guards the Canal east gate");
 s.ambientText="Now entering Canal District."; s.ambientTextTicks=200;
 check(has(s.ambientBannerText(1),"[LOCKED GATE]"),"outside: the locked east gate is named in the banner");
 check(has(s.explorationGuideText(1,true),"[LOCKED GATE]"),"outside: the locked east gate is named in the guide");
 press(s);
 check(s.shopVisit.isBoss() && s.shopVisit.boss==BossId::KettleWarden && !s.regionalActive(),"Confirm at the pressure house steps inside the Kettle Warden's shop");
 check(s.ambientTextTicks>0,"the shop's own text is the live banner");
 check(!has(s.ambientBannerText(1),"[LOCKED GATE]"),"inside the shop: no GATE LOCKED line in the banner");
 check(!has(s.explorationGuideText(1,true),"[LOCKED GATE]"),"inside the shop: no GATE LOCKED line in the guide");
 for(int t=0;t<300 && s.shopVisit.active;t++) { auto in=idle(); in[0].z=1.f; s.step(in,1); }
 check(!s.shopVisit.active && !s.regionalActive(),"walking out the south door leaves the shop without a fight");
 s.ambientText="Back on the street."; s.ambientTextTicks=200;
 check(has(s.ambientBannerText(1),"[LOCKED GATE]"),"back outside: the locked east gate is named in the banner again");
 std::printf("finish_d16: %d checks passed\n",checks); return 0; }

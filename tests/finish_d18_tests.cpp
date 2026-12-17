// Finish plan D18 (HW-1, 2026-12-17): "Confirm: more (n/m)" on an NPC
// line or a shop-door line must turn the page. On the device, Confirm
// beside Sal re-talked (a new line, still 1/2) and Confirm at Chef
// Hannah's Conservatory door ate again (still 1/3): the talk and shop
// claims beat the page turn. On the last page Confirm still talks to
// the NPC or orders at the shop.
#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
using namespace ramen;
static int checks;
static void check(bool ok,const char* what){ ++checks; if(!ok){ std::fprintf(stderr,"finish_d18 check %d failed: %s\n",checks,what); std::exit(1);} }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static std::array<Input,12> idle() { std::array<Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
static void confirm(Session& s,unsigned player=0,unsigned presence=1) { auto in=idle(); in[player].interact=true; s.step(in,presence); in[player].interact=false; s.step(in,presence); }
int main(){
 // Sal on Portland Street: an NPC line that runs two pages.
 {
  auto store=std::make_unique<Session>(); Session& s=*store; exploreIn(s,AreaId::PortlandStreet);
  s.world.walkers[0].x=-3.f; s.world.walkers[0].z=0.f;
  check(!s.talkCandidates(0).empty(),"Sal is a talk candidate at her spot");
  bool paged=false;
  for(int n=0;n<12 && !paged;n++) { confirm(s); paged=s.ambientText.rfind("Sal: ",0)==0 && s.ambientPageCount()>1; }
  check(paged,"one of Sal's lines runs over one page");
  const std::string line=s.ambientText; const int pages=s.ambientPageCount();
  check(s.ambientPage==0,"Sal's line opens on page 1");
  for(int p=1;p<pages;p++) {
   confirm(s);
   check(s.ambientText==line,"Confirm on a paged Sal line keeps her line (no re-talk)");
   check(s.ambientPage==p,"Confirm on a paged Sal line turns to the next page");
  }
  check(s.ambientBannerText(1).find("Confirm: more")==std::string::npos,"Sal's last page has no more prompt");
  const int slot=s.walkups.lineIndex[3];
  confirm(s);
  check(s.walkups.lineIndex[3]!=slot && s.ambientText!=line && s.ambientPage==0,"Confirm on Sal's last page talks to her again");
 }
 // Another player beside a different speaker still talks to them: the
 // page turn belongs to the paged line's own speaker.
 {
  auto store=std::make_unique<Session>(); Session& s=*store; exploreIn(s,AreaId::PortlandStreet,3u);
  s.world.walkers[0].x=-3.f; s.world.walkers[0].z=0.f;
  s.world.walkers[1].x=0.f; s.world.walkers[1].z=-3.f;
  bool paged=false;
  for(int n=0;n<12 && !paged;n++) { confirm(s,0,3u); paged=s.ambientText.rfind("Sal: ",0)==0 && s.ambientPageCount()>1; }
  check(paged,"two players: one of Sal's lines runs over one page");
  confirm(s,1,3u);
  check(s.ambientText.rfind("Denise: ",0)==0,"P2 beside Denise talks to Denise, not Sal's page turn");
 }
 // Chef Hannah's Conservatory door (Glassbeak beaten): the shop line pages.
 {
  auto store=std::make_unique<Session>(); Session& s=*store; exploreIn(s,AreaId::WorcesterCommon);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].defeated=true;
  s.world.walkers[0].x=4.5f; s.world.walkers[0].z=3.f; // clear of the east gate, Ruth and Owen, whose talk routes before the shop
  check(openShopAt(s.world.area,s.world.walkers[0].x,s.world.walkers[0].z,s.bossProgress)!=nullptr,"standing at the Conservatory door");
  check(s.talkCandidates(0).empty(),"no walk-up speaker claims the door press");
  for(int n=0;n<3 && s.ambientText.rfind("Chef Hannah: ",0)!=0;n++) confirm(s); // the first press after entering is swallowed
  check(s.ambientText.rfind("Chef Hannah: ",0)==0,"Confirm at the door orders Chef Hannah's bowl");
  check(s.ambientPageCount()>1,"Chef Hannah's line runs over one page");
  const std::string line=s.ambientText; const int pages=s.ambientPageCount();
  s.arena.players[0].health=1;
  for(int p=1;p<pages;p++) {
   confirm(s);
   check(s.ambientText==line,"Confirm on Chef Hannah's paged line keeps her line (no second bowl)");
   check(s.ambientPage==p,"Confirm on Chef Hannah's paged line turns to the next page");
   check(s.arena.players[0].health==1,"a page turn does not eat another bowl");
  }
  confirm(s);
  check(s.arena.players[0].health>1,"Confirm on the last page orders at the shop again");
 }
 std::printf("finish_d18: %d checks passed\n",checks); return 0; }

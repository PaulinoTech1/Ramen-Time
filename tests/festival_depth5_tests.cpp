// Festival depth pass 5: joiner rule, competition nav+confirm, corrupt
// state fail-closed, judging bounds, stated actuals. A slot joining
// holding Confirm/Dodge acted on its first tick in both modals (the
// debate/endgame/scooter joiner rule had not reached these siblings).
// The competition modal confirmed a line scrolled unread on the same
// tick and its close() left hasPending set. Corrupt selection resolved
// option 99 / chickenChoice 99, corrupt stage fell into the result /
// branch-resolve paths, judge scores ran past 100, and festival text
// stated a party of 99 with 99 of 8 still to taste.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& t,const char* n) { return t.find(n)!=std::string::npos; }
static std::array<ramen::Input,12> inputs() { std::array<ramen::Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
int main() {
 using namespace ramen;
 // Festival joiner holding Confirm/Dodge must release first.
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  auto in=inputs(); f.step(in,1); in[1].interact=true;
  require(f.step(in,3)==FestivalOutcome::Open && f.stage==FestivalStage::Hub,
          "festival joiner confirm does not act unread");
  in=inputs(); f.step(in,3); in[1].interact=true;
  require(f.step(in,3)==FestivalOutcome::Open && f.stage==FestivalStage::Competition,
          "fresh confirm after release acts on the shown line");
 }
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  auto in=inputs(); f.step(in,1); in[1].dodge=true;
  require(f.step(in,3)==FestivalOutcome::Open && f.open(),
          "festival joiner dodge does not leave unread");
 }
 // Competition joiner + nav+confirm + leave clears pending.
 {
  CompetitionModal c; QuestLog log; c.begin(CompetitionStage::Register);
  auto in=inputs(); c.step(in,1,1,log); in[1].interact=true;
  require(c.step(in,3,1,log)==CompetitionOutcome::Open && c.stage==CompetitionStage::Register && log.marks[23]==0,
          "competition joiner confirm does not register unread");
 }
 {
  CompetitionModal c; QuestLog log; c.begin(CompetitionStage::Register);
  auto in=inputs(); c.step(in,3,1,log); in[0].z=1.f; in[1].interact=true;
  require(c.step(in,3,1,log)==CompetitionOutcome::Open && c.selection==1 && c.open() && c.deferredAt==-1,
          "competition nav+confirm same tick moves only");
  in=inputs(); c.step(in,3,1,log); in[1].interact=true;
  require(c.step(in,3,1,log)==CompetitionOutcome::Closed && c.deferredAt==1,
          "fresh confirm acts on the shown competition line");
 }
 {
  CompetitionModal c; c.begin(CompetitionStage::Judged); c.hasPending=true; c.close();
  require(!c.open() && !c.hasPending,"competition leave clears pending judging");
 }
 // Corrupt selection/stage/choice fail closed or wrap to shown lines.
 {
  FestivalModal f; f.begin(FestivalStage::Chicken); f.selection=99;
  auto in=inputs(); f.step(in,1); in[0].interact=true; f.step(in,1);
  require(f.chickenChoice>=0 && f.chickenChoice<=2,"corrupt festival selection wraps to a shown choice");
  f.chickenChoice=99;
  require(has(f.text(),"Side with the chicken"),"corrupt chicken choice re-asks instead of reading as the director");
  f.stage=static_cast<FestivalStage>(99);
  require(f.text().empty(),"corrupt festival stage renders nothing");
  require(f.step(inputs(),1)==FestivalOutcome::Closed && !f.open(),"corrupt festival stage closes, never cooks");
 }
 {
  CompetitionModal c; QuestLog log; c.begin(CompetitionStage::Branch); c.selection=99;
  auto in=inputs(); c.step(in,1,1,log); in[0].interact=true;
  require(c.step(in,1,1,log)==CompetitionOutcome::Open && c.option==-1,
          "corrupt competition selection never resolves an unshown option");
  c.stage=static_cast<CompetitionStage>(99);
  const std::array<const char*,4> beats{{"a","b","c","d"}};
  const std::array<const char*,5> options{{"1","2","3","4","5"}};
  require(c.text(beats,options,false).empty(),"corrupt competition stage renders nothing");
  require(c.step(inputs(),1,1,log)==CompetitionOutcome::Closed && c.option==-1,
          "corrupt competition stage closes, never resolves");
 }
 // Judging clamps corrupt evaluation fields to the judged range.
 {
  BowlEvaluation e; e.texture=e.balance=e.temperature=e.composition=e.technique=1000000;
  const auto j=judgeCompetitionBowl(e);
  require(j.overall==100 && j.remember,"judge score caps at 100");
  e.texture=e.balance=e.temperature=e.composition=e.technique=-50;
  require(judgeCompetitionBowl(e).overall==0,"judge score floors at 0");
 }
 // Stated actuals clamp corrupt context/board numbers.
 {
  FestivalModal f; f.begin(FestivalStage::Hub); f.contextParty=99; f.tastingPoolLeft=99;
  require(has(f.text(),"party of 12") && has(f.text(),"8 of 8 still to taste"),
          "festival text clamps party and tasting pool to real bounds");
  BossProgress bp; KaedamaState k; bp.bosses[0].defeated=true;
  require(has(formatDailyChalkboard(3,bp,k,true,-5),"+0 XP each"),
          "daily board never promises negative broth XP");
 }
 std::cout<<"festival_depth5 checks="<<checks<<" PASS\n"; return 0;
}

// Festival depth pass 4: leave means leave, nav+confirm, board actuals,
// stage texture completion. Circle at CompetitionResult closed the modal
// but left hasPending set, so Session reopened the result next frame and
// the stated leave never left. A nav edge and a confirm edge on the same
// tick confirmed the newly scrolled line unread. The daily board promised
// nominal XP and a flat 3 tickets while grants pay buffed XP each and
// cap-limited tickets. Hub completion hid rain/night; the chicken stage
// read neither. A competition win never stated the every-loadout grant
// the tasting result states.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& t,const char* n) { return t.find(n)!=std::string::npos; }
static std::array<ramen::Input,12> inputs() { std::array<ramen::Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
int main() {
 using namespace ramen;
 // Circle leaves the competition result for good.
 {
  FestivalModal f; f.begin(FestivalStage::CompetitionResult); f.hasPending=true;
  f.pending.overall=80; f.pending.remember=true;
  auto in=inputs(); f.step(in,1); in[0].dodge=true;
  require(f.step(in,1)==FestivalOutcome::Closed,"circle closes the result");
  require(!f.open() && !f.hasPending,"leave clears pending so session cannot reopen the result");
 }
 // Same-tick nav+confirm moves only; a fresh press confirms what is shown.
 {
  FestivalModal f; f.begin(FestivalStage::Hub);
  auto in=inputs(); f.step(in,3); in[0].z=1.f; in[1].interact=true;
  require(f.step(in,3)==FestivalOutcome::Open && f.stage==FestivalStage::Hub && f.selection==1,
          "nav+confirm same tick scrolls without confirming the unread line");
  in=inputs(); f.step(in,3); in[1].interact=true;
  require(f.step(in,3)==FestivalOutcome::Tasted,"fresh confirm acts on the shown line");
 }
 // Hub completion still reads rain and night; chicken reads both too.
 {
  FestivalModal f; f.begin(FestivalStage::Hub); f.contextComplete=true; f.contextRaining=true;
  require(has(f.text(),"settled") && has(f.text(),"Rain"),"settled hub still names the rain");
  f.contextRaining=false; f.contextHour=3;
  require(has(f.text(),"lantern"),"settled hub still names the night");
  f.stage=FestivalStage::Chicken; f.contextHour=12; f.contextRaining=true;
  require(has(f.text(),"Rain drips"),"chicken dispute reads the rain");
  f.contextRaining=false; f.contextHour=3;
  require(has(f.text(),"lantern"),"chicken dispute reads the night");
 }
 // Competition win states the every-loadout grant.
 {
  FestivalModal f; f.begin(FestivalStage::CompetitionResult);
  f.pending.overall=90; f.pending.remember=true;
  f.lastReward="menma"; f.lastRewardName="Menma";
  require(has(f.text(),"every loadout"),"competition win states grant lands on every loadout");
 }
 // Daily board states effective XP each and cap-honest tickets.
 {
  BossProgress bp; KaedamaState k;
  bp.bosses[0].defeated=true;
  const std::string board=formatDailyChalkboard(3,bp,k,true,16,120);
  require(has(board,"+16 XP each"),"board broth XP is the effective grant, each");
  require(has(board,"+120 XP each"),"board bounty XP is the effective grant, each");
  require(has(board,"up to 3 Tickets"),"board tickets are cap-honest, not a flat promise");
 }
 // Session board wires the Bonus XP buff into the stated numbers.
 {
  Session s; s.completeGameMode=true;
  s.activeShopBuff=ShopBuffKind::BonusXp; s.activeShopBuffTicks=1000;
  const std::string board=s.dailyChalkboardText();
  require(has(board,"+16 XP each") || has(board,"[SERVED]") || has(board,"not in your kitchen"),
          "session board never promises nominal broth XP under the buff");
  require(!has(board,"+13 XP"),"nominal 13 XP promise gone under Bonus XP");
 }
 std::cout<<"festival_depth4 checks="<<checks<<" PASS\n"; return 0;
}

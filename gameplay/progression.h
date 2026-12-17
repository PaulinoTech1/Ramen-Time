#pragma once
#include "restaurant.h"
namespace ramen {
enum class RunKind { Opening,Rematch,Legacy };
enum class RunResult { Active,Defeat,Victory };
struct CampaignProgress {
 std::array<unsigned,12> owned{{1,1,1,1,1,1,1,1,1,1,1,1}};
 std::array<Soy,12> equipped{};
 RunKind kind{RunKind::Opening}; RunResult result{RunResult::Active};
 int victories{},defeats{}; bool openingVictory{}; bool genoGreeted{}; // Chef Geno's post-defeat greeting has fired (once)
 int revision{}; void changed() { revision=(revision+1)%1000000; }
 bool shopOpen{}; std::array<int,12> cursor{},notice{},lastPaid{}; std::array<bool,12> confirmHeld{},navHeld{};
 bool retryArmed{}; // Feel Alive A28: the post-fight retry is armed by a first Confirm edge and fired by a second. Transient, never saved: leaving the post-fight screen (counter, exploration, a new run) disarms via requireRelease.
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); retryArmed=false; }
 void close() { shopOpen=false; requireRelease(); }
 void beginRun(RunKind next) { kind=next; result=RunResult::Active; close(); changed(); }
 bool observe(const Arena& a,unsigned presence) {
  if(result!=RunResult::Active || !a.combat) return false;
  if(a.poltriumphDefeated && a.boss.phase==3 && a.targetHealth==0) { result=RunResult::Victory; victories=std::min(100000,victories+1); if(kind==RunKind::Opening) openingVictory=true; requireRelease(); changed(); return true; }
  // F4 (G-070): a present-but-disconnected slot is not living on its own
  // (same rule as fightOver). Both production call sites run after
  // Arena::step, so players[i].connected is fresh this tick; a reserved
  // slot's health stays above 0 forever (no damage path touches a
  // disconnected player), so the old health-only reading stalled the
  // defeat handoff indefinitely. A wipe also needs an actual loss: a party
  // with nobody down is PAUSED, not wiped (D1: a lone disconnected player
  // is not a defeat). A never-stepped arena (ticks==0) keeps the old
  // health-only reading: connected is still its default there, so a direct
  // caller on a fresh arena sees exactly the old behavior.
  const bool unstepped=a.ticks==0;
  bool any=false,down=false,connectedAlive=false;
  for(unsigned i=0;i<12;i++) if(presence&(1u<<i)) { any=true; down=down||a.players[i].health<=0; connectedAlive=connectedAlive||(a.players[i].health>0 && (unstepped || a.players[i].connected)); }
  if(any && down && !connectedAlive) { result=RunResult::Defeat; defeats=std::min(100000,defeats+1); requireRelease(); changed(); return true; }
  return false;
 }
 Soy combatSoy(unsigned player) const { return player<12 && kind!=RunKind::Opening?equipped[player]:Soy::None; }
 bool select(unsigned player,int selection,Restaurant& meal) {
  if(player>=12 || selection<0 || selection>=18) return false;
  const unsigned bit=1u<<selection; auto& diner=meal.diners[player];
  if(!(owned[player]&bit)) { if(kSoy[static_cast<std::size_t>(selection)].quest[0]!=0) { notice[player]=3; return false; } int cost=kSoy[static_cast<std::size_t>(selection)].price; if(diner.tickets<cost) { notice[player]=1; return false; } diner.tickets-=cost; owned[player]|=bit; equipped[player]=static_cast<Soy>(selection); notice[player]=4; lastPaid[player]=cost; changed(); return true; }
  equipped[player]=static_cast<Soy>(selection); notice[player]=2; changed(); return true;
 }
 void grantSoy(Soy s) { if(!validSoy(s) || s==Soy::None) return; for(auto& o:owned) o|=1u<<static_cast<unsigned>(s); changed(); }
 void grantAllSoy(unsigned presence=4095) { for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) owned[i]=(1u<<kSoy.size())-1u; changed(); }
 void open() { shopOpen=true; requireRelease(); notice.fill(0); for(unsigned i=0;i<12;i++) cursor[i]=static_cast<int>(equipped[i]); }
 void stepShop(const std::array<Input,12>& in,unsigned presence,Restaurant& meal) {
  for(unsigned i=0;i<12;i++) {
   bool active=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(active && in[i].dodge) { close(); return; }
   bool down=active&&(in[i].interact||in[i].fire),edge=down&&!confirmHeld[i]; confirmHeld[i]=down;
   float z=active?Arena::safe(in[i].z):0; int direction=z<-.5f?-1:z>.5f?1:0;
   cursor[i]=((cursor[i]%18)+18)%18; // corrupt cursor normalizes, never stays negative
   // A notice describes the last press on the item it was pressed on;
   // moving to another sauce clears it, so "Not enough tickets" or
   // "Equipped" never sits beside a different item.
   if(direction && !navHeld[i]) { cursor[i]=(cursor[i]+direction+18)%18; notice[i]=0; }
   navHeld[i]=std::abs(z)>.3f;
   if(edge) select(i,cursor[i],meal);
  }
 }
};
inline bool validProgress(const CampaignProgress& p) {
 if(p.victories<0 || p.victories>100000 || p.defeats<0 || p.defeats>100000 || (p.openingVictory && p.victories==0)) return false;
 if(static_cast<int>(p.kind)<0 || static_cast<int>(p.kind)>2 || static_cast<int>(p.result)<0 || static_cast<int>(p.result)>2) return false;
 if(p.result==RunResult::Victory && p.victories==0) return false;
 if(p.result==RunResult::Defeat && p.defeats==0) return false;
 for(unsigned i=0;i<12;i++) if(!validSoy(p.equipped[i]) || !(p.owned[i]&1u) || p.owned[i]>262143u || !(p.owned[i]&(1u<<static_cast<unsigned>(p.equipped[i])))) return false;
 return true;
}
inline std::string saveProgress(const CampaignProgress& p) {
 std::ostringstream s; s.imbue(std::locale::classic()); s<<static_cast<int>(p.kind)<<' '<<static_cast<int>(p.result)<<' '<<p.victories<<' '<<p.defeats<<' '<<p.openingVictory<<' '<<(p.genoGreeted?1:0);
 for(unsigned i=0;i<12;i++) s<<' '<<p.owned[i]<<' '<<static_cast<int>(p.equipped[i]);
 const auto text=s.str(); return "RTPROGRESS 4 "+std::to_string(mealHash(text))+"\n"+text;
}
inline bool loadProgress(const std::string& text,CampaignProgress& destination) {
 if(text.size()>512) return false; auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream header(text.substr(0,nl)); header.imbue(std::locale::classic()); std::string magic; int version{}; unsigned hash{};
 if(!(header>>magic>>version>>hash) || magic!="RTPROGRESS" || version<1 || version>4) return false; header>>std::ws; if(!header.eof()) return false;
 auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 CampaignProgress candidate; int kind{},result{},opening{},geno{}; std::istringstream s(payload); s.imbue(std::locale::classic());
 if(!(s>>kind>>result>>candidate.victories>>candidate.defeats>>opening) || kind<0 || kind>2 || result<0 || result>2 || opening<0 || opening>1) return false;
 if(version>=3) { if(!(s>>geno) || geno<0 || geno>1) return false; }
 candidate.kind=static_cast<RunKind>(kind); candidate.result=static_cast<RunResult>(result); candidate.openingVictory=opening!=0; candidate.genoGreeted=geno!=0;
 for(unsigned i=0;i<(version==4?12:4);i++) { int equipped{}; if(!(s>>candidate.owned[i]>>equipped) || equipped<0 || equipped>=(version==1?7:18) || (version==1 && candidate.owned[i]>127u)) return false; candidate.equipped[i]=static_cast<Soy>(equipped); }
 s>>std::ws; if(!s.eof() || !validProgress(candidate)) return false; candidate.close(); destination=candidate; return true;
}
inline std::string progressText(const CampaignProgress& p,const Restaurant& meal,unsigned presence) {
 std::string text=p.shopOpen?"SOY SAUCE CASE | Left stick: choose | Confirm: buy/equip | Circle: close\n":"";
 if(p.shopOpen) for(unsigned i=0;i<12;i++) if(presence&(1u<<i)) {
  const int cursor=((p.cursor[i]%18)+18)%18; // corrupt cursor/equipped fail closed in text
  const Soy equipped=validSoy(p.equipped[i])?p.equipped[i]:Soy::None;
  const auto& item=kSoy[static_cast<std::size_t>(cursor)]; text+=playerLabel(i)+" | Tickets "+std::to_string(std::max(0,meal.diners[i].tickets))+" | "+item.name+" | "+item.effect;
  if(p.owned[i]&(1u<<cursor)) text+=static_cast<int>(equipped)==cursor?" | Owned, equipped now":" | Owned (equip free)";
  else if(item.quest[0]!=0) text+=std::string(" | Earned by completing ")+item.quest;
  else { text+=" | Cost "+std::to_string(item.price); if(meal.diners[i].tickets<item.price) text+=" (need "+std::to_string(item.price-meal.diners[i].tickets)+" more)"; }
  text+=" | Equipped: "+std::string(kSoy[static_cast<std::size_t>(equipped)].name);
  if(p.notice[i]==1) text+=" | Not enough tickets"; if(p.notice[i]==2) text+=" | Equipped"; if(p.notice[i]==3 && item.quest[0]==0) text+=" | Earned by completing a quest, not bought"; /* a quest item already names its quest above */ if(p.notice[i]==4) text+=" | Bought for "+std::to_string(p.lastPaid[i])+" tickets ("+std::to_string(meal.diners[i].tickets)+" left), equipped"; text+='\n';
 }
 if(!p.shopOpen) {
  if(p.result==RunResult::Victory) text+=p.openingVictory&&p.kind==RunKind::Opening?"SECRET OPENING VICTORY | You won. Your victory is saved.\n":"VICTORY RECORDED | The chicken leaves.\n";
  else if(p.result==RunResult::Defeat) text+="DEFEAT RECORDED | Progress is kept. Eat and equip soy before a rematch.\n";
  if(p.result!=RunResult::Active) text+=p.retryArmed?"Cross: retry the fight (press again to confirm) | Square: ramen counter | L2: explore\n":"Cross: retry | Square: ramen counter | L2: explore\n";
 }
 return text;
}
}

// Economy depth pass 3: district shop buffs must do what their labels say.
// On main only BonusXp had a consumer; DodgeSnap, ChargedThrow,
// ReviveSpeed, and GuardShield were dead labels. These checks pin each
// buff's mechanical effect, the remaining-time honesty, and the cat bowl
// transaction numbers.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/rail_conductor.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static Arena fightArena(int buffKind) {
 Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
 a.players[0].connected=true; a.players[0].present=true;
 a.players[0].x=0; a.players[0].z=0; a.players[0].health=100; a.players[0].inventory=12;
 a.shopBuffKind=buffKind;
 return a;
}
int main() {
 // --- DodgeSnap: dodge cooldown 15% shorter, walk 15% faster ---
 {
  auto plain=fightArena(0); auto in=idle(); in[0].dodge=true; in[0].x=1;
  plain.step(in);
  auto buffed=fightArena(static_cast<int>(ShopBuffKind::DodgeSnap));
  buffed.step(in);
  require(plain.players[0].dodgeCooldown>0.6f,"baseline dodge cooldown is 0.65s");
  require(std::abs(buffed.players[0].dodgeCooldown-plain.players[0].dodgeCooldown*0.85f)<0.001f,
          "DodgeSnap shortens the dodge cooldown by 15%");
  auto walkPlain=fightArena(0); auto walk=idle(); walk[0].x=1;
  const float x0=walkPlain.players[0].x; walkPlain.step(walk);
  auto walkBuffed=fightArena(static_cast<int>(ShopBuffKind::DodgeSnap));
  const float x1=walkBuffed.players[0].x; walkBuffed.step(walk);
  require(walkBuffed.players[0].x-x1>(walkPlain.players[0].x-x0)*1.14f,
          "DodgeSnap walks 15% faster");
 }
 // --- ChargedThrow: charged egg damage +15%, tap throw unchanged ---
 {
  auto eggDamageAfterCharge=[&](int buffKind,int chargeTicks){
   auto a=fightArena(buffKind);
   auto in=idle(); in[0].charge=true; in[0].aimZ=-1;
   for(int t=0;t<chargeTicks;t++) a.step(in);
   in[0].charge=false; a.step(in);
   for(const auto& e:a.eggs) if(e.active) return e.damage;
   return -1;
  };
  const int plainFull=eggDamageAfterCharge(0,70);
  const int buffedFull=eggDamageAfterCharge(static_cast<int>(ShopBuffKind::ChargedThrow),70);
  require(plainFull==30,"baseline full-charge egg deals 30");
  require(buffedFull==plainFull*115/100,"ChargedThrow adds 15% to a charged egg");
  auto tap=[&](int buffKind){
   auto a=fightArena(buffKind); auto in=idle(); in[0].fire=true; in[0].aimZ=-1; a.step(in);
   for(const auto& e:a.eggs) if(e.active) return e.damage;
   return -1;
  };
  require(tap(static_cast<int>(ShopBuffKind::ChargedThrow))==tap(0),
          "ChargedThrow does not raise an uncharged tap throw");
 }
 // --- ReviveSpeed: channel completes in 75 ticks, not 90 ---
 {
  auto reviveTicksNeeded=[&](int buffKind){
   Arena a{true}; a.setPresence(3); a.targetHealth=600; a.phaseMaxHealth=600;
   a.shopBuffKind=buffKind;
   for(int p=0;p<2;p++) { a.players[p].connected=true; a.players[p].present=true; }
   a.players[0].x=0; a.players[0].z=0; a.players[0].health=100;
   a.players[1].x=0.5f; a.players[1].z=0; a.players[1].health=0;
   auto in=idle(); in[0].interact=true;
   for(int t=1;t<=120;t++) { a.step(in); if(a.players[1].health>0) return t; }
   return -1;
  };
  require(reviveTicksNeeded(0)==90,"baseline revive channel is 90 ticks");
  require(reviveTicksNeeded(static_cast<int>(ShopBuffKind::ReviveSpeed))==75,
          "ReviveSpeed channels 20% faster (75 ticks)");
 }
 // --- GuardShield: guarded hits take 25% less after halving, both paths ---
 {
  auto cluck=[&](int buffKind){
   auto a=fightArena(buffKind);
   a.players[0].z=-2;
   a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Cluck;
   a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=true;
   auto in=idle(); in[0].guard=true; a.step(in);
   return 100-a.players[0].health;
  };
  require(cluck(0)==20,"baseline guarded Cluck deals 20");
  require(cluck(static_cast<int>(ShopBuffKind::GuardShield))==15,
          "GuardShield cuts the guarded Cluck to 15 (25% less after halving)");
  RailConductorEncounter g{BossId::RailConductor,550,350,1};
  auto& w=g.boss; auto& q0=g.arena.players[0];
  w.state=BossState::Execute; w.attack=RailAttack::DepartureWindow;
  w.timer=10; w.elapsed=59; w.hitMask=0; w.impact=false;
  w.laneX[0]=-3.f; w.laneX[1]=0; w.laneX[2]=3.f;
  q0.x=0; q0.z=3.5f;
  g.arena.shopBuffKind=static_cast<int>(ShopBuffKind::GuardShield);
  auto guard=idle(); guard[0].guard=true;
  g.step(guard);
  require(q0.health==93,"regional guarded lane hit deals 7 with GuardShield (20 halved to 10, then 25% less)");
  require(std::string(shopBuffLabel(ShopBuffKind::GuardShield)).find("25%")!=std::string::npos,
          "GuardShield label states its number");
 }
 // --- Session sync + duration: buff ticks during a fight, not only exploring ---
 {
  Session s;
  s.activeShopBuff=ShopBuffKind::GuardShield;
  s.activeShopBuffTicks=120;
  auto in=idle();
  s.step(in,1u);
  require(s.activeShopBuffTicks==119,"buff duration ticks on a session step");
  require(s.arena.shopBuffKind==static_cast<int>(ShopBuffKind::GuardShield),
          "session syncs the active buff into the arena");
  s.activeShopBuffTicks=1;
  s.step(in,1u);
  require(s.activeShopBuff==ShopBuffKind::None && s.arena.shopBuffKind==0,
          "expired buff clears from session and arena together");
 }
 // --- Remaining time is stated wherever the active buff is named ---
 {
  require(shopBuffRemainingText(18000)=="5 min left","full buff reads 5 min left");
  require(shopBuffRemainingText(3600)=="1 min left","one minute reads plainly");
  require(shopBuffRemainingText(3540)=="59 s left","under a minute reads in seconds");
  require(shopBuffRemainingText(61)=="2 s left","seconds round up, never 0 while active");
  Session s;
  s.activeShopBuff=ShopBuffKind::BonusXp;
  s.activeShopBuffTicks=7200;
  require(s.worcesterLedgerText().find("+20% XP Gain (2 min left)")!=std::string::npos,
          "ledger names the buff with its remaining time");
 }
 // --- Cat bowl: the transaction states what was spent and gained ---
 {
  MarketCat cat; Narrative story; Restaurant meal;
  story.stage=5; // cat present (customer shared)
  cat.hunger=80;
  const int ticketsBefore=meal.diners[0].tickets;
  require(cat.feed(0,CatFood::FictionalSafe,meal)==CatResult::Fed,"cat bowl feeds");
  require(meal.diners[0].tickets==ticketsBefore-1,"cat bowl spends exactly 1 ticket");
  cat.menuOpen=true; cat.result[0]=CatResult::Fed;
  const std::string text=catText(cat,story,1u);
  require(text.find("1 ticket spent")!=std::string::npos,"cat result states the ticket spent");
  require(text.find("trust 10")!=std::string::npos,"cat result states the trust gained");
  require(text.find("hunger 50")!=std::string::npos,"cat result states the new hunger");
 }
 // --- Shop census pins: every district shop grants a real buff kind ---
 {
  int guardShops=0;
  for(int i=0;i<kDistrictShopCount;i++) {
   require(shopBuffFor(i)!=ShopBuffKind::None,"every district shop grants a buff");
   if(shopBuffFor(i)==ShopBuffKind::GuardShield) guardShops++;
  }
  require(guardShops==kDistrictShopCount-4,"every shop outside the four named buffs grants GuardShield (the default)");
 }
 std::cout<<"economy_depth3: "<<checks<<" checks passed\n";
 return 0;
}

#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <locale>
#include <sstream>
#include <string>
#include "arena.h"
#include "players.h"
namespace ramen {
// Phase 9: first restaurant loop at a fictional market ramen counter.
// Menu -> order into a per-player tray (inventory) -> eat to raise fullness (ramen hunger) ->
// hunger tier sets starting HP/eggs of the next fight. Prices are in invented "noodle tickets";
// nothing here is a real shop, real price, real menu or real business hours.
inline constexpr int kFoodCount=5;
inline constexpr int kTrayCapacity=6;        // total food items one player can hold
inline constexpr int kMaxTickets=99;         // hard cap: rewards never overflow
inline constexpr int kStartTickets=8;
inline constexpr int kStartFullness=40;      // Peckish: the next fight is exactly the standard fight
inline constexpr int kMaxFullness=100;
inline constexpr int kTooFullToEat=90;       // at Full tier you cannot eat more
inline constexpr int kHungerDecayTicks=600;  // legacy: validates old saves' decayTicks; nothing ticks it
inline constexpr int kHungerPerEncounter=15; // fullness lost by each present diner per boss encounter
inline constexpr int kWinTickets=6;          // per present player, once per won fight
inline constexpr int kCounterMinTicks=20;    // held/mashed buttons cannot act the instant the counter opens
inline constexpr int kCounterDodgeMinTicks=60; // dodge closes the counter only after 1 s; the fuzz loop needs time to order and eat before a random dodge edge closes it
struct FoodItem { const char* name; const char* blurb; int cost; int fullness; };
inline constexpr std::array<FoodItem,kFoodCount> kMenu{{
 {"Ajitama","soft marinated egg, jammy yolk",1,8},
 {"Shoyu Ramen","soy broth, wavy noodles, scallion",4,35},
 {"Miso Ramen","rich miso broth, corn, thick noodles",4,40},
 {"Shio Cup","small clear salt-broth bowl",2,18},
 {"Barley Tea","cold roasted barley tea",1,3},
}};
inline constexpr const char* kCounterName="KURU KURU RAMEN COUNTER"; // Kuru Kuru Ramen counter: name + logo used with the workers' and owner's permission; menu, prices, hours stay invented game details
// Miss Ramen (302 Southbridge Street, diner #812, Day 2 task 8): a real
// 3-bowl menu that shares the Diner's tickets and fullness. Bowls go on the
// Diner's missTray (separate from the Kuru Kuru tray) and are eaten for
// fullness. The diner is a sit-down counter: order, receive the bowl, eat it
// there. Prices match the Kuru Kuru range; the Showroom Special is the
// premium bowl. The bowls are game fiction (the car itself is the verified fact).
inline constexpr int kMissMenuCount=3;
inline constexpr std::array<FoodItem,kMissMenuCount> kMissMenu{{
 {"#812","house shoyu, named for the number on the car",4,35},
 {"Showroom Special","the premium bowl, showroom diner style",5,42},
 {"Blue Pillar","lighter bowl, named for the blue pillar",3,25},
}};
// Cursor actions per player: 0..4 order/eat item, 5..7 eat a carried Miss Ramen bowl (kActionEatMissBase..kActionEatMissBase+kMissMenuCount-1), 8 fight again, 9 leave, 10 cook a bowl, 11 talk to Mabel (Phase 3), 12 festival (Phase 9), 13 antidote, 14 rest until morning; 15 is kActionKaedama (kCounterActions, offered only after Susano falls). The eat-Miss actions follow the menu so a bowl carried back from Miss Ramen can be eaten at this counter (hardware finding F1, 2026-11-26: eatMiss was reachable only inside Miss Ramen, stranding the party PECKISH with uneaten bowls). Cursor values are UI only and never persisted, so the special actions shifting by kMissMenuCount is save-safe.
inline constexpr int kActionEatMissBase=kFoodCount;
inline constexpr int kCounterActions=kActionEatMissBase+kMissMenuCount+7;
inline constexpr int kActionFightAgain=kActionEatMissBase+kMissMenuCount,kActionLeave=kActionFightAgain+1,kActionCook=kActionFightAgain+2,kActionTalk=kActionFightAgain+3,kActionFestival=kActionFightAgain+4,kActionAntidote=kActionFightAgain+5,kActionRest=kActionFightAgain+6;
// Kaedama (Second Helping / NG+) sits one past the base list and is
// offered only after Susano falls (Session sets kaedamaOffered), so the
// counter never leaks the secret cycle before the epilogue names it.
// Cursor values are UI only and never persisted.
inline constexpr int kActionKaedama=kCounterActions;
enum class MealResult { None, Ordered, NoTickets, TrayFull, Ate, TooFull, NothingToEat, BadItem };
enum class CounterAction { None, Leave, FightAgain, Cook, Talk, Festival, Rest, Kaedama };
enum class HungerTier { Starving, Peckish, Satisfied, Full };
struct FightStart { int health; int eggs; };

struct Diner {
 int antidotes{}; // Dedicated consumable; never a food or cat bowl.
 int fullness{kStartFullness},tickets{kStartTickets},decayTicks{};
 bool kuruHealthBuff{false}; // +10% max HP for 1 boss fight (non-stackable)
 std::array<int,kFoodCount> tray{};
 std::array<int,kMissMenuCount> missTray{}; // Miss Ramen bowls (#812, Showroom Special, Blue Pillar); shares tickets/fullness with the Kuru Kuru tray
 int cursor{}; MealResult last{MealResult::None}; int lastItem{-1}; // UI only, not persisted
 // Economy depth 6: corrupt counts saturate instead of overflowing
 // the sum (UBSan) or reading negative; valid trays are unchanged.
 int trayCount() const { int n=0; for(int c:tray) n+=std::clamp(c,0,kTrayCapacity); return n; }
 int missTrayCount() const { int n=0; for(int c:missTray) n+=std::clamp(c,0,kTrayCapacity); return n; }
};
inline HungerTier tierOf(int fullness) { return fullness<20?HungerTier::Starving:fullness<60?HungerTier::Peckish:fullness<kTooFullToEat?HungerTier::Satisfied:HungerTier::Full; }
inline const char* tierName(HungerTier t) { switch(t) { case HungerTier::Starving: return "STARVING"; case HungerTier::Peckish: return "PECKISH"; case HungerTier::Satisfied: return "SATISFIED"; default: return "FULL"; } }
// Gentle effect: starving costs 10 HP and 3 eggs; eating well adds 2 or 4 eggs. Peckish = standard fight.
inline FightStart fightStartFor(HungerTier t) { switch(t) { case HungerTier::Starving: return {90,9}; case HungerTier::Peckish: return {100,12}; case HungerTier::Satisfied: return {100,14}; default: return {100,16}; } }

inline MealResult order(Diner& d,int item) {
 if(item<0 || item>=kFoodCount) return MealResult::BadItem;
 const auto& f=kMenu[static_cast<std::size_t>(item)];
 d.fullness=std::clamp(d.fullness,0,kMaxFullness);
 if(d.fullness>=kTooFullToEat) return MealResult::TooFull;
 if(d.tickets<f.cost) return MealResult::NoTickets;
 d.tickets-=f.cost;
 d.fullness=std::min(kMaxFullness,d.fullness+f.fullness);
 d.decayTicks=0;
 d.kuruHealthBuff=true; // Kuru Kuru item: +10% HP for 1 boss fight (non-stackable)
 return MealResult::Ate;
}
inline MealResult eat(Diner& d,int item) {
 if(item<0 || item>=kFoodCount) return MealResult::BadItem;
 auto& count=d.tray[static_cast<std::size_t>(item)];
 if(count<=0) return MealResult::NothingToEat;
 d.fullness=std::clamp(d.fullness,0,kMaxFullness); // corrupt fullness repairs, never stays negative
 if(d.fullness>=kTooFullToEat) return MealResult::TooFull; // item stays in the tray
 --count; d.fullness=std::min(kMaxFullness,d.fullness+kMenu[static_cast<std::size_t>(item)].fullness); d.decayTicks=0; return MealResult::Ate;
}
// Miss Ramen ordering (Day 2 task 8): mirrors order/eat on the Miss Ramen
// menu and the Diner's missTray. Tickets and fullness are the shared Diner
// state; the combined tray (Kuru Kuru + Miss Ramen) is capped at
// kTrayCapacity so one player cannot carry more than 6 bowls total. These
// do NOT touch d.last/d.lastItem (those describe the Kuru Kuru menu);
// the caller keeps the Miss Ramen result text.
inline MealResult orderMiss(Diner& d,int item) {
 if(item<0 || item>=kMissMenuCount) return MealResult::BadItem;
 const auto& f=kMissMenu[static_cast<std::size_t>(item)];
 d.fullness=std::clamp(d.fullness,0,kMaxFullness);
 if(d.fullness>=kTooFullToEat) return MealResult::TooFull;
 if(d.tickets<f.cost) return MealResult::NoTickets;
 d.tickets-=f.cost;
 d.fullness=std::min(kMaxFullness,d.fullness+f.fullness);
 d.decayTicks=0;
 return MealResult::Ate;
}
inline MealResult eatMiss(Diner& d,int item) {
 if(item<0 || item>=kMissMenuCount) return MealResult::BadItem;
 auto& count=d.missTray[static_cast<std::size_t>(item)];
 if(count<=0) return MealResult::NothingToEat;
 d.fullness=std::clamp(d.fullness,0,kMaxFullness);
 if(d.fullness>=kTooFullToEat) return MealResult::TooFull; // item stays on the tray
 --count; d.fullness=std::min(kMaxFullness,d.fullness+kMissMenu[static_cast<std::size_t>(item)].fullness); d.decayTicks=0; return MealResult::Ate;
}

struct Restaurant {
 std::array<Diner,12> diners{};
 bool counterOpen{},fightRewarded{};
 int openTicks{};
 int lastActor{-1}; // UI only, not persisted: slot of the player whose confirm fired the last counter action (Phase 2: the Cook opener becomes the cooking head cook)
 bool tabNavEnabled{false}; // Complete-Game Phase 3: Left/Right jumps across 4 Counter Hub Tabs (default false so restaurant_tests fuzz stays bit-identical)
 // Kaedama offer state (transient, never saved): Session derives these
 // from BossProgress/KaedamaState; the counter only renders and arms.
 bool kaedamaOffered{false};
 int kaedamaNextTier{1},kaedamaNextHpPercent{125},kaedamaNextDamagePercent{115};
 std::string kaedamaNextTitle{"Second Helping"};
 bool kaedamaArmed{false};
 int kaedamaArmedBy{-1};
 // Talk row label once Mabel's own bowl is served (transient, never
 // saved): Session names who waits down the counter today, so the row
 // no longer reads "she wants the old way" after she has had it.
 std::string talkLabel{};
 // Fight Again row once the final Golden Chicken rematch is open
 // (transient): this row is the opening-strength practice fight, and
 // the final is ordered through the Kuru Kuru Ramen Counter's door.
 std::string fightAgainLabel{};
 int actionCount() const { return kCounterActions+(kaedamaOffered?1:0); }
 std::string labelFor(const Diner& d,int action) const; // defined after actionLabel below
 void disarmKaedama() { kaedamaArmed=false; kaedamaArmedBy=-1; }
 std::array<bool,12> confirmHeld{},navHeld{},navXHeld{},dodgeHeld{};
 unsigned seenMask{}; // depth 6: slots seen since the counter opened
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); navXHeld.fill(true); dodgeHeld.fill(true); }
 void open() { counterOpen=true; openTicks=0; lastActor=-1; seenMask=0; disarmKaedama(); requireRelease(); for(auto& d:diners) { d.cursor=0; d.last=MealResult::None; d.lastItem=-1; } }
 void beginFight() { counterOpen=false; fightRewarded=false; }
 // Called once when a boss encounter ends: -15 fullness for each diner in mask (floored at 0).
 // Returns the mask of diners whose tier dropped.
 unsigned encounterEnded(unsigned mask) {
  unsigned dropped=0;
  for(unsigned i=0;i<12;i++) { if((mask&(1u<<i))==0) continue; auto& d=diners[i];
   const auto before=tierOf(d.fullness); d.fullness=std::max(0,std::clamp(d.fullness,0,kMaxFullness)-kHungerPerEncounter);
   if(tierOf(d.fullness)!=before) dropped|=1u<<i; }
  return dropped;
 }
 // Returns the smallest actual grant among present diners (cap-honest:
 // a diner at kMaxTickets gains 0, and the banner must not claim +6).
 int reward(unsigned presence) {
  if(fightRewarded) return 0; fightRewarded=true;
  int actual=kWinTickets; bool any=false;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { any=true; const int before=std::max(0,diners[i].tickets); diners[i].tickets=before; if(before<kMaxTickets) diners[i].tickets=std::min(kMaxTickets,before+kWinTickets); actual=std::min(actual,diners[i].tickets-before); }
  return any?actual:0;
 }
 // Applies hunger to a freshly built fight. The fight-start health scales
 // with the player's build maxHealth (100 at level 1, up to 400 leveled);
 // Starving starts at 90% of max, the other tiers at full max. Values stay
 // inside checkpoint validation (HP<=400, eggs<=24).
 void applyHunger(Arena& a) {
  for(std::size_t i=0;i<12;i++) {
   if(diners[i].kuruHealthBuff && a.players[i].present) {
    a.build[i].maxHealth=std::min(440,a.build[i].maxHealth*110/100);
    diners[i].kuruHealthBuff=false;
   }
   const auto s=fightStartFor(tierOf(diners[i].fullness));
   a.players[i].health=s.health*a.build[i].maxHealth/100;
   a.players[i].inventory=s.eggs;
  }
 }
 MealResult act(int player,int action,CounterAction& out) {
  // Interiors depth 4: bounds fail closed; a stale cursor or slot
  // must never index past the diners or the menu.
  if(player<0 || player>=12 || action<0 || (action>=kCounterActions && action!=kActionKaedama)) return MealResult::BadItem; // the Kaedama order sits at kCounterActions
  auto& d=diners[static_cast<std::size_t>(player)];
  if(action==kActionFightAgain) { out=CounterAction::FightAgain; return MealResult::None; }
  if(action==kActionLeave) { out=CounterAction::Leave; return MealResult::None; }
  if(action==kActionCook) { out=CounterAction::Cook; return MealResult::None; }
  if(action==kActionTalk) { out=CounterAction::Talk; return MealResult::None; }
  if(action==kActionFestival) { out=CounterAction::Festival; return MealResult::None; }
  if(action==kActionAntidote) {
   d.lastItem=-2;
   if(d.antidotes<0) d.antidotes=0; // corrupt stock repairs before the sale
   if(d.antidotes>=6) return d.last=MealResult::TrayFull;
   if(d.tickets<2) return d.last=MealResult::NoTickets;
   d.tickets-=2;++d.antidotes;return d.last=MealResult::Ordered;
  }
  if(action==kActionRest) { out=CounterAction::Rest; return MealResult::None; }
  if(action==kActionKaedama) {
   // Two-press arm (the boss-order pattern): the first Confirm only
   // arms, because beginning a cycle resets seals and story quests.
   // A press from any player confirms; the arm is party-visible in the
   // label and hint, and cursor movement or leaving disarms it.
   if(!kaedamaOffered) return MealResult::None;
   if(!kaedamaArmed) { kaedamaArmed=true; kaedamaArmedBy=player; return MealResult::None; }
   disarmKaedama(); out=CounterAction::Kaedama; return MealResult::None;
  }
  if(action>=kActionEatMissBase && action<kActionEatMissBase+kMissMenuCount) { const int item=action-kActionEatMissBase; d.lastItem=kFoodCount+item; d.last=eatMiss(d,item); return d.last; }
  const int item=action; d.lastItem=item;
  d.last=order(d,item); return d.last;
 }
 // One 60 Hz tick while the counter is open. Each present+connected player has their own cursor.
 CounterAction step(const std::array<Input,12>& in,unsigned presence) {
  if(!counterOpen) return CounterAction::None;
  // Co-op depth 4: the Kaedama arm ends when the arming player
  // leaves the party (the label already promises move or leave
  // cancels). Party confirm while the armer stays is by design; a
  // departed armer left a live arm a remaining player's single
  // press confirmed into a cycle reset. Corrupt armer disarms too.
  if(kaedamaArmed && (kaedamaArmedBy<0 || kaedamaArmedBy>=12 || (presence&(1u<<static_cast<unsigned>(kaedamaArmedBy)))==0u)) disarmKaedama();
  if(openTicks<100000) ++openTicks;
  CounterAction result=CounterAction::None;
  for(unsigned i=0;i<12;i++) {
   const bool active=(presence&(1u<<i))!=0 && in[i].connected;
   // Interiors depth 6: joiner rule. A slot never seen since the
   // counter opened latches Confirm/Dodge held while absent, so
   // joining holding either spends the press joining instead of
   // ordering or closing the counter for everyone unread. A slot
   // already seen this visit keeps the old edge tracking (the
   // presence-flicker fuzz eat path depends on it). Nav is
   // uncommitted cursor motion and is not latched.
   if(!active) { const bool unseen=(seenMask&(1u<<i))==0; confirmHeld[i]=dodgeHeld[i]=unseen; navHeld[i]=navXHeld[i]=false; continue; }
   seenMask|=1u<<i;
   // Dodge closes the counter (same as Leave): no dialog traps the player.
   // Edge-triggered: a single dodge press closes the counter; holding dodge
   // does not repeatedly close it. This keeps the fuzz loop exercisable
   // (random dodge levels do not close the counter on every tick).
   const bool dodgePressed=active && in[i].dodge;
   const bool dodgeEdge=dodgePressed && !dodgeHeld[i];
   dodgeHeld[i]=dodgePressed;
   if(dodgeEdge && openTicks>=kCounterDodgeMinTicks) { counterOpen=false; disarmKaedama(); requireRelease(); return CounterAction::Leave; }
   const bool pressed=active && !in[i].cancel && (in[i].interact || in[i].fire);
   const bool edge=pressed && !confirmHeld[i]; confirmHeld[i]=pressed;
   const float z=active?Arena::safe(in[i].z):0.f;
   const int direction=z< -.5f?-1:z>.5f?1:0;
   auto& d=diners[i];
   // Interiors depth 5: a corrupt cursor normalizes into range;
   // the old wrap kept a negative cursor negative forever.
   d.cursor=((d.cursor%actionCount())+actionCount())%actionCount();
   if(direction!=0 && !navHeld[i]) { d.cursor=(d.cursor+direction+actionCount())%actionCount(); if(static_cast<int>(i)==kaedamaArmedBy) disarmKaedama(); }
   navHeld[i]=std::abs(z)>.3f;
   if(tabNavEnabled) {
    const float x=active?Arena::safe(in[i].x):0.f;
    const int xDir=x<-.5f?-1:(x>.5f?1:0);
    if(xDir!=0 && !navXHeld[i] && std::abs(z)<=.3f) {
     const int curTab=(d.cursor<kFoodCount || d.cursor==kActionAntidote)?0:((d.cursor<kActionFightAgain)?1:((d.cursor==kActionCook || d.cursor==kActionTalk)?2:3));
     const int nextTab=(curTab+xDir+4)%4;
     static constexpr std::array<int,4> kTabStarts{{0,kFoodCount,kActionCook,kActionLeave}};
     d.cursor=kTabStarts[static_cast<std::size_t>(nextTab)];
     if(static_cast<int>(i)==kaedamaArmedBy) disarmKaedama(); // tab move cancels like cursor move
    }
    navXHeld[i]=std::abs(x)>.3f;
   }
   if(edge && openTicks>=kCounterMinTicks && result==CounterAction::None) { CounterAction a=CounterAction::None; act(static_cast<int>(i),d.cursor,a); result=a; lastActor=static_cast<int>(i); }
  }
  // Leave and Fight Again close the counter. Cook and Festival do not:
  // the cooking modal and the festival hub sit on top of the open counter,
  // like the customer story and the cat menu, and the counter is still
  // there when they close.
  if(result==CounterAction::Leave || result==CounterAction::FightAgain || result==CounterAction::Kaedama) { counterOpen=false; disarmKaedama(); }
  return result;
 }
};

inline std::string actionLabel(const Diner& d,int action) {
 if(action==kActionKaedama) return "Order Kaedama (Second Helping)";
 if(action<0 || action>=kCounterActions) return "No action";
 if(action==kActionAntidote) { std::string label="Buy Antidote - 2 tickets (have "+std::to_string(std::clamp(d.antidotes,0,6))+"/6; cures poison)"; if(d.antidotes>=6) label+=" (full)"; else if(d.tickets<2) label+=" (need "+std::to_string(2-d.tickets)+" more)"; return label; }
 if(action==kActionFightAgain) return "Challenge the Golden Chicken again (hunger sets your start)";
 if(action==kActionLeave) return "Leave the counter";
 if(action==kActionCook) return "Cook a bowl at the counter to learn the recipe and earn XP (the cook shows you how)";
 if(action==kActionTalk) return "Talk to Mabel, the morning regular (she wants the old way)";
 if(action==kActionFestival) return "Super Bowl Ramen Festival (competition, tasting, and a chicken)";
 if(action==kActionRest) return "Rest until morning (a new day begins at 08:00)";
 if(action>=kActionEatMissBase && action<kActionEatMissBase+kMissMenuCount) { const int item=action-kActionEatMissBase; const auto& mf=kMissMenu[static_cast<std::size_t>(item)]; const int have=d.missTray[static_cast<std::size_t>(item)]; if(have<=0) return std::string("Eat ")+mf.name+" (none on your tray; order one at Miss Ramen first)"; if(d.fullness>=kTooFullToEat) return std::string("Eat ")+mf.name+" (too full to eat now; have "+std::to_string(have)+")"; return std::string("Eat ")+mf.name+", +"+std::to_string(std::min(mf.fullness,kMaxFullness-std::clamp(d.fullness,0,kMaxFullness)))+" fullness (have "+std::to_string(have)+")"; }
 const auto& f=kMenu[static_cast<std::size_t>(action%kFoodCount)];
 std::string label=std::string("Order & Eat ")+f.name+" - "+std::to_string(f.cost)+" ticket"+(f.cost==1?"":"s")+", +"+std::to_string(f.fullness)+" fullness, +10% HP next boss ("+f.blurb+")";
 if(d.fullness>=kTooFullToEat) label+=" (too full)";
 else if(d.tickets<f.cost) label+=" (need "+std::to_string(f.cost-d.tickets)+" more)";
 return label;
}
inline std::string Restaurant::labelFor(const Diner& d,int action) const {
 if(action==kActionTalk && !talkLabel.empty()) return talkLabel;
 if(action==kActionFightAgain && !fightAgainLabel.empty()) return fightAgainLabel;
 if(action!=kActionKaedama) return actionLabel(d,action);
 // The order states its terms before commitment: what resets, what
 // carries over, and the Heat the next cycle fights at.
 std::string out="Order Kaedama: "+kaedamaNextTitle+" (NG+ tier "+std::to_string(kaedamaNextTier)+
  ", boss HP "+std::to_string(kaedamaNextHpPercent)+"%, boss damage "+std::to_string(kaedamaNextDamagePercent)+
  "%; seals and story quests reset, levels, bowls, soy and Field Guide carry over)";
 if(kaedamaArmed) out+=" - press Confirm again to begin the cycle, move or leave to cancel";
 return out;
}
inline std::string resultText(const Diner& d) {
 const char* item=d.lastItem==-2?"Antidote":d.lastItem>=0 && d.lastItem<kFoodCount?kMenu[static_cast<std::size_t>(d.lastItem)].name:d.lastItem>=kFoodCount && d.lastItem<kFoodCount+kMissMenuCount?kMissMenu[static_cast<std::size_t>(d.lastItem-kFoodCount)].name:"";
 const int cost=d.lastItem==-2?2:d.lastItem>=0 && d.lastItem<kFoodCount?kMenu[static_cast<std::size_t>(d.lastItem)].cost:d.lastItem>=kFoodCount && d.lastItem<kFoodCount+kMissMenuCount?kMissMenu[static_cast<std::size_t>(d.lastItem-kFoodCount)].cost:0;
 switch(d.last) {
  case MealResult::Ordered: return std::string("Ordered ")+item+" for "+std::to_string(cost)+" ticket"+(cost==1?"":"s")+" ("+std::to_string(std::clamp(d.tickets,0,kMaxTickets))+" left).";
  case MealResult::NoTickets: return std::string("Not enough noodle tickets for ")+item+": need "+std::to_string(std::max(0,cost-std::clamp(d.tickets,0,kMaxTickets)))+" more (have "+std::to_string(std::clamp(d.tickets,0,kMaxTickets))+"). Earn tickets by winning fights or serving the day's counter regular (once a day, after Mabel); your first cook (+2) and first Mabel bowl (+3) pay once.";
  case MealResult::TrayFull: return d.lastItem==-2?"You already carry 6 antidotes, the most you can hold.":"Your tray is full (6 items). Eat something first.";
  case MealResult::Ate: { const auto tier=tierOf(d.fullness); const auto start=fightStartFor(tier);
   return std::string("Ate ")+item+". Fullness "+std::to_string(std::clamp(d.fullness,0,kMaxFullness))+" "+tierName(tier)+(d.kuruHealthBuff?" (+10% max HP for next boss!)":"")+": fights start at "+std::to_string(start.health)+"% HP, "+std::to_string(start.eggs)+" eggs."; }
  case MealResult::TooFull: return std::string("Already full! Save your tickets.");
  case MealResult::NothingToEat: return std::string("No ")+item+" on your tray. Order one first.";
  default: return "";
 }
}
// Build-up tip (2026-12-12, the user's rule: keep the bosses hard and build
// the player up instead). Rides the fourteen-seal cook line, which is the
// counter greeting right before the Golden rematch is ordered and stays up
// until Susano is beaten. The host audit's Golden rematch and Susano mix
// fire, electric and scream stuns; the three shop sauces below each cut one
// of those, and Endurance shortens stuns. Names, effects and prices must
// match kSoy and the on-screen SOY SAUCES and BOWL BUILDER buttons
// (soy_rematch_tip_tests pins them).
inline constexpr const char* kSoyRematchTip = "Before you order: Dark Shoyu cuts fire damage, Tamari cuts electric damage, and White Shoyu shortens the scream stun. All three sell for 5 or 6 tickets in the SOY SAUCES case here. Endurance points in the BOWL BUILDER shorten stuns too.";
inline std::string cookGreeting(const Restaurant& r,unsigned presence,bool openingVictory=false,int seals=0,bool complete=false) {
 bool starving=false,allFull=true,any=false;
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { any=true; const auto t=tierOf(r.diners[i].fullness); starving=starving||t==HungerTier::Starving; allFull=allFull&&t==HungerTier::Full; }
 if(any && starving) return "COUNTER COOK: You look starving. Nobody fights a chicken on an empty stomach in Woostah. Eat something.";
 // Interiors depth 3: the room remembers the campaign. After Susano
 // the cook stops retelling the opening fight and names the settled
 // city; at seven seals the halfway mark is noticed. Hunger above
 // still dominates both.
 if(any && complete) return allFull?"COUNTER COOK: Nobody's hungry? Good. The city is settled and the counter is quiet. You earned both.":"COUNTER COOK: Back again! The city is settled, the regulars eat in peace, and the 508 special is still on. Sit down.";
 // D21 (hardware test 2026-12-11): a 14/14 save still heard the
 // halfway line. All fourteen seals before Susano get their own line.
 if(any && seals>=14) return std::string("COUNTER COOK: All fourteen seals. The whole city is watching this counter now. Order the Four-Ajitama Bowl when you are ready; the Golden Chicken is waiting. ")+kSoyRematchTip;
 if(any && seals>=7) return "COUNTER COOK: Seven seals. Halfway there, and the regulars have started keeping count. Eat well; the second half is hungrier. The 508 special is on today.";
 // Feel Alive D3: after the opening victory the cook remembers. The
 // starving branch is unchanged (hunger dominates); the other two
 // branches stop telling a victorious party to go fight a chicken
 // they already beat. The victory default keeps the menu-board and
 // 508-special content of the ordinary greeting.
 if(any && allFull) return openingVictory?"COUNTER COOK: Nobody's hungry? Good. You earned a quiet minute after that chicken.":"COUNTER COOK: Nobody's hungry? Then go settle things with that chicken.";
 if(any && openingVictory) return "COUNTER COOK: Back again! The regulars are still talking about that fight. Look at the menu board and tell me what you want. The 508 special is on today.";
 return "COUNTER COOK: Back again! Look at the menu board and tell me what you want. The 508 special is on today.";
}
inline std::string restaurantText(const Restaurant& r,unsigned presence,bool openingVictory=false,int seals=0,bool complete=false) {
 std::string text=std::string(kCounterName)+" - prices in noodle tickets | Woostah, MA 01610 | 508-555-RAMN\n"+cookGreeting(r,presence,openingVictory,seals,complete)+"\nMENU:";
 for(const auto& f:kMenu) text+=std::string(" ")+f.name+" "+std::to_string(f.cost)+"t +"+std::to_string(f.fullness)+" |";
 // Interiors depth 4: the counter states its controls, like the
 // Miss Ramen menu; Dodge leaves and was named nowhere here.
 text+=" Stick up/down: choose. Confirm: act. Dodge: leave the counter.";
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue; const auto& d=r.diners[i];
  // Interiors depth 6: stated actuals clamp; corrupt state never
  // reads as Fullness 999, Tickets -4, or a tray of 99.
  text+="\n"+playerLabel(i)+" Fullness "+std::to_string(std::clamp(d.fullness,0,kMaxFullness))+" "+tierName(tierOf(d.fullness))+" | Tickets "+std::to_string(std::clamp(d.tickets,0,kMaxTickets))+" | Tray "+std::to_string(std::min(kTrayCapacity,d.trayCount()+d.missTrayCount()))+"/"+std::to_string(kTrayCapacity)+":";
  bool empty=true; for(int k=0;k<kFoodCount;k++) if(d.tray[static_cast<std::size_t>(k)]>0) { empty=false; text+=std::string(" ")+kMenu[static_cast<std::size_t>(k)].name+" x"+std::to_string(std::min(kTrayCapacity,d.tray[static_cast<std::size_t>(k)])); }
  for(int k=0;k<kMissMenuCount;k++) if(d.missTray[static_cast<std::size_t>(k)]>0) { empty=false; text+=std::string(" ")+kMissMenu[static_cast<std::size_t>(k)].name+" x"+std::to_string(std::min(kTrayCapacity,d.missTray[static_cast<std::size_t>(k)])); }
  if(empty) text+=" empty";
  // Feel Alive A26: one line per player (status + tray + cursor +
  // result), so the counter text stays short at 12 players. No
  // information is dropped: every field from the old 2-3 line block
  // rides the single line.
  text+=" | > "+r.labelFor(d,d.cursor);
  const auto result=resultText(d); if(!result.empty()) text+=" | "+result;
 }
 return text;
}

// Separate small versioned record (RTMEAL 4): neither RTARENA 2 nor RTOPEN 1 changes.
// v3 adds the Miss Ramen tray (missTray[3] per diner); v1/v2 records load with an empty missTray.
// v4 writes 12 diners; v1-v3 payloads (4 diners) still load, slots 4-11 fresh.
inline std::uint32_t mealHash(const std::string& text) { std::uint32_t hash=2166136261u; for(unsigned char c:text) { hash^=c; hash*=16777619u; } return hash; }
inline bool validDiner(const Diner& d) {
 if(d.antidotes<0 || d.antidotes>6) return false;
 if(d.fullness<0 || d.fullness>kMaxFullness || d.tickets<0 || d.tickets>kMaxTickets || d.decayTicks<0 || d.decayTicks>=kHungerDecayTicks) return false;
 for(int c:d.tray) if(c<0 || c>kTrayCapacity) return false;
 for(int c:d.missTray) if(c<0 || c>kTrayCapacity) return false;
 return d.trayCount()+d.missTrayCount()<=kTrayCapacity;
}
inline std::string saveMealState(const Restaurant& r) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<(r.counterOpen?1:0)<<' '<<(r.fightRewarded?1:0);
 for(const auto& d:r.diners) { s<<' '<<d.fullness<<' '<<d.tickets<<' '<<d.decayTicks; for(int c:d.tray) s<<' '<<c; }
 for(const auto& d:r.diners) s<<' '<<d.antidotes;
 for(const auto& d:r.diners) { for(int c:d.missTray) s<<' '<<c; }
 for(const auto& d:r.diners) s<<' '<<(d.kuruHealthBuff?1:0);
 const auto payload=s.str();
 return "RTMEAL 5 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadMealState(const std::string& text,Restaurant& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream header(text.substr(0,newline)); header.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(header>>magic>>version>>hash) || magic!="RTMEAL" || (version<1 || version>5)) return false;
 header>>std::ws; if(!header.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 Restaurant candidate; const int mealDiners=version>=4?12:4; int open{-1},rewarded{-1};
 if(!(s>>open>>rewarded) || (open!=0 && open!=1) || (rewarded!=0 && rewarded!=1)) return false;
 for(int di=0;di<mealDiners;di++) { auto& d=candidate.diners[static_cast<std::size_t>(di)]; if(!(s>>d.fullness>>d.tickets>>d.decayTicks)) return false; for(int& c:d.tray) if(!(s>>c)) return false; if(!validDiner(d)) return false; }
 if(version>=2) for(int di=0;di<mealDiners;di++) { auto& d=candidate.diners[static_cast<std::size_t>(di)]; if(!(s>>d.antidotes) || !validDiner(d)) return false; }
 if(version>=3) for(int di=0;di<mealDiners;di++) { auto& d=candidate.diners[static_cast<std::size_t>(di)]; for(int& c:d.missTray) if(!(s>>c)) return false; if(!validDiner(d)) return false; }
 if(version>=5) for(int di=0;di<mealDiners;di++) { int kb=0; if(!(s>>kb) || (kb!=0 && kb!=1)) return false; candidate.diners[static_cast<std::size_t>(di)].kuruHealthBuff=(kb==1); }
 s>>std::ws; if(!s.eof()) return false;
 candidate.fightRewarded=rewarded==1;
 if(open==1) candidate.open(); // cursors reset, held buttons must be released after a restore
 destination=candidate; return true;
}
}

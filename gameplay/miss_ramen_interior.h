// MISS RAMEN INTERIOR (Historical Worcester M4). The inside of the 1948
// Worcester Lunch Car Company diner #812 at 302 Southbridge Street, in-game
// as Miss Ramen. An environmental interaction, not an enemy, not a boss, not
// required for the campaign: Square near the diner, once the exterior
// sequence is complete (the door stands open), steps inside for one
// interior beat per press during a visit. No achievement, no quest.
// Batch F, leveling option A (Boss decision 2026-11-20): completing
// the tour pays 50 XP (kMissRamenErrandXp, granted by Session at the
// sequenceComplete transition), so errand + first Chintan cook + Mabel
// first service total 100 XP = level 2 before the rematch. The interior is GAME FICTION: the counter, the stools, the menu
// board, the cook, and the house bowls are invented for the game; only the
// car itself (1948, Lunch Car #812, showroom diner, National Register
// 2003) is a verified fact, and it is recorded as such in the historical
// registry (gameplay/historical_landmarks.h), which lists the interior
// among the fictional changes. Nothing here asserts a current operating
// status. Entry is gated on the exterior sequence (M3): the door opens
// only after the outside has told everything it can. The gate lives in
// Session, not here; this module is the interior state machine.
#pragma once
#include "restaurant.h"
#include "world.h"
namespace ramen {
// Batch F, leveling option A: the Miss Ramen errand grant, 50 XP, paid
// once on tour completion (see Session). Sized so errand 50 + first
// Chintan cook 25 (kCookingFirstBowlXp) + Mabel first service 25
// (kCustomerFirstServiceXp) = 100 XP = level 2 (xpForLevel(1)).
inline constexpr int kMissRamenErrandXp=50;
struct MissRamenInterior {
 // The diner stands on the west side of Southbridge Street.
 float x{kMissRamenX},z{kMissRamenZ};
 int interactionsThisVisit{};
 int totalInteractions{};
 bool sequenceComplete{};
 int lastVisit{-1};
 // Transient interaction state (not persisted; a save mid-interaction
 // cancels it cleanly on load).
 bool active{};
 int activePlayer{-1};
 int step{};
 int dialogueTicks{};
 // Miss Ramen ordering (Day 2 task 8): once the interior sequence is
 // complete, a returning player orders from a real 3-bowl menu instead of
 // replaying the tour beats. The menu is modal: nav with z, confirm with
 // interact/fire, leave with the Leave cursor or dodge. Tickets and
 // fullness are the shared Diner state; bowls go on the Diner's missTray.
 // The cursor is shared by the party (one menu board); the bowl goes on
 // the tray of the player who confirms. Ordering state is transient (not
 // persisted); a save mid-order loads with the menu closed and the
 // tray/tickets/fullness intact.
 bool ordering{};
 int orderPlayer{-1};
 int orderCursor{};
 int orderTicks{};
 std::array<bool,12> orderConfirmHeld{},orderNavHeld{},orderDodgeHeld{};
 unsigned orderSeenMask{}; // depth 6: slots seen since the menu opened
 std::string lastOrderResult{};
 // The interior sequence, one beat per press during a visit.
 static int stepCount() { return 5; }
 static const char* interiorBeat(int step) {
  switch(step) {
   case 0: return "step inside, counter and stools";
   case 1: return "the menu board";
   case 2: return "take a stool at the counter";
   case 3: return "order the house bowl";
   default: return "finish the bowl, step back outside";
  }
 }
 bool nearDiner(const std::array<WorldWalker,12>& walkers,unsigned player) const {
  if(player>=12) return false;
  const float dx=walkers[player].x-x,dz=walkers[player].z-z;
  return dx*dx+dz*dz<=4.f;
 }
 // Begin an interior beat. The step is the interaction count this visit,
 // capped at the final step. A press during an active beat advances to the
 // next beat immediately (no forced 4 s wait); the 240-tick timeout remains
 // as a fallback for a player who never presses. Returns false only for an
 // invalid player slot.
 bool interact(int player,int visit,unsigned presence) {
  // Interiors depth 6: the beat belongs to a present player; an
  // absent slot or empty party starts nothing and mutates nothing.
  // Corrupt counts repair/saturate into the valid range instead of
  // rendering the final beat or overflowing.
  if(player<0 || player>=12 || (presence&(1u<<static_cast<unsigned>(player)))==0) return false;
  if(visit<0 || visit>100000) return false;
  if(visit!=lastVisit) { lastVisit=visit; interactionsThisVisit=0; }
  interactionsThisVisit=std::clamp(interactionsThisVisit,0,100000);
  totalInteractions=std::clamp(totalInteractions,0,100000);
  active=true; activePlayer=player;
  step=std::min(interactionsThisVisit,stepCount()-1);
  interactionsThisVisit=std::min(100000,interactionsThisVisit+1);
  totalInteractions=std::min(100000,totalInteractions+1);
  if(step==stepCount()-1) sequenceComplete=true;
  dialogueTicks=240;
  return true;
 }
 void stepInteraction() {
  if(!active) return;
  dialogueTicks=std::clamp(dialogueTicks,0,100000);
  if(--dialogueTicks<=0) { active=false; activePlayer=-1; }
 }
 // End the active beat at once: ordering and retreat interrupt it
 // instead of waiting out its timeout. The beat text was already shown
 // on the press that started it, so ending the display tail skips no
 // content; the per-visit count and sequenceComplete are untouched.
 void endBeat() { active=false; activePlayer=-1; dialogueTicks=0; }
 // Cursor actions: 0..2 order a bowl, 3..5 eat a bowl, 6 leave.
 static int missActionCount() { return 2*kMissMenuCount+1; }
 static int missLeaveAction() { return 2*kMissMenuCount; }
 void requireOrderRelease() { orderConfirmHeld.fill(true); orderNavHeld.fill(true); orderDodgeHeld.fill(true); }
 // Enter the ordering menu. Returns false if the menu is already open or
 // the player slot is invalid. An active tour beat ends: the menu
 // interrupts the beat instead of refusing silently until it expires.
 bool beginOrder(int player) {
  if(ordering || player<0 || player>=12) return false;
  endBeat();
  ordering=true; orderPlayer=player; orderCursor=0; orderTicks=0; orderSeenMask=0; lastOrderResult.clear();
  requireOrderRelease();
  return true;
 }
 void closeOrder() { ordering=false; orderPlayer=-1; }
 static std::string missResultText(MealResult r,int item,const Diner& d) {
  // Interiors depth 5: a corrupt item fails closed instead of
  // indexing the menu out of bounds (ASan/UBSan confirmed).
  if(item<0 || item>=kMissMenuCount) return "";
  const auto& f=kMissMenu[static_cast<std::size_t>(item)];
  switch(r) {
   case MealResult::Ordered: return std::string("Ordered ")+f.name+" for "+std::to_string(f.cost)+" ticket"+(f.cost==1?"":"s")+" ("+std::to_string(d.tickets)+" left).";
   case MealResult::NoTickets: return std::string("Not enough noodle tickets for ")+f.name+": need "+std::to_string(std::max(0,f.cost-d.tickets))+" more (have "+std::to_string(d.tickets)+"). Win fights to earn tickets.";
   case MealResult::TrayFull: return "Your tray is full (6 bowls). Eat something first.";
   case MealResult::Ate: return std::string("Ate ")+f.name+". Fullness "+std::to_string(d.fullness)+".";
   case MealResult::TooFull: return std::string("Too full to eat the ")+f.name+". It stays on your tray.";
   case MealResult::NothingToEat: return std::string("No ")+f.name+" on your tray. Order one first.";
   default: return "";
  }
 }
 static std::string missActionLabel(const Diner& d,int action,bool claimState=true) {
  if(action==missLeaveAction()) return "Step back outside";
  // Interiors depth 5: a corrupt action fails closed; the order
  // label claims tray/ticket state only when the ordering player is
  // the sole possible confirmer (claimState), because any present
  // player confirms on their own tickets and tray. Depth 4 fixed
  // the eat label; the order label still claimed both.
  if(action<0 || action>missLeaveAction()) return "No action";
  const int item=action%kMissMenuCount;
  const auto& f=kMissMenu[static_cast<std::size_t>(item)];
  if(action<kMissMenuCount) { std::string label=std::string("Order ")+f.name+" - "+std::to_string(f.cost)+" ticket"+(f.cost==1?"":"s")+", +"+std::to_string(f.fullness)+" fullness ("+f.blurb+")"; if(claimState && d.trayCount()+d.missTrayCount()>=kTrayCapacity) label+=" (tray full)"; else if(claimState && d.tickets<f.cost) label+=" (need "+std::to_string(f.cost-d.tickets)+" more)"; return label; }
  // Interiors depth 4: any present player confirms on their own
  // tray, so the shared cursor label claims no count; the per-player
  // tray lines above carry the counts.
  return std::string("Eat ")+f.name+" from your tray";
 }
 enum class MissOrderResult { None, Leave };
 // One 60 Hz tick while the ordering menu is open. Mirrors the counter's
 // input handling: nav edges on z, confirm edges on interact/fire, dodge
 // edges leave (same 60-tick minimum as the counter). The bowl goes on the
 // tray of the player who confirms.
 MissOrderResult stepOrder(const std::array<Input,12>& in,unsigned presence,Restaurant& meal) {
  if(!ordering) return MissOrderResult::None;
  // Interiors depth 5: a corrupt shared cursor normalizes instead
  // of indexing the menu out of bounds on confirm.
  orderCursor=((orderCursor%missActionCount())+missActionCount())%missActionCount();
  if(orderTicks<100000) ++orderTicks;
  MissOrderResult result=MissOrderResult::None;
  for(unsigned i=0;i<12;i++) {
   const bool present=(presence&(1u<<i))!=0 && in[i].connected;
   // Interiors depth 6: joiner rule, same as the counter. A slot
   // never seen since the menu opened latches Confirm/Dodge held
   // while absent; joining holding either spends the press joining.
   if(!present) { const bool unseen=(orderSeenMask&(1u<<i))==0; orderConfirmHeld[i]=orderDodgeHeld[i]=unseen; orderNavHeld[i]=false; continue; }
   orderSeenMask|=1u<<i;
   // Dodge leaves the diner (same as the counter): no dialog traps the player.
   const bool dodgePressed=present && in[i].dodge;
   const bool dodgeEdge=dodgePressed && !orderDodgeHeld[i];
   orderDodgeHeld[i]=dodgePressed;
   if(dodgeEdge && orderTicks>=kCounterDodgeMinTicks) { closeOrder(); return MissOrderResult::Leave; }
   const bool pressed=present && !in[i].cancel && (in[i].interact || in[i].fire);
   const bool edge=pressed && !orderConfirmHeld[i]; orderConfirmHeld[i]=pressed;
   const float z=present?Arena::safe(in[i].z):0.f;
   const int direction=z< -.5f?-1:z>.5f?1:0;
   if(direction!=0 && !orderNavHeld[i]) orderCursor=(orderCursor+direction+missActionCount())%missActionCount();
   orderNavHeld[i]=std::abs(z)>.3f;
   if(edge && orderTicks>=kCounterMinTicks && result==MissOrderResult::None) {
    auto& d=meal.diners[i];
    if(orderCursor==missLeaveAction()) { result=MissOrderResult::Leave; }
    else if(orderCursor<kMissMenuCount) lastOrderResult=missResultText(orderMiss(d,orderCursor),orderCursor,d);
    else lastOrderResult=missResultText(eatMiss(d,orderCursor-kMissMenuCount),orderCursor-kMissMenuCount,d);
   }
  }
  if(result==MissOrderResult::Leave) closeOrder();
  return result;
 }
 // The ordering menu text. The cursor label uses the ordering player's tray.
 // Interiors depth 3: June notices the room's state. Completion outranks
 // weather and hour; rain and the late hour outrank the halfway mark.
 std::string orderText(const Restaurant& meal,unsigned presence,int hour=12,bool raining=false,int seals=0,bool complete=false) const {
  if(!ordering) return "";
  const char* june=complete?"Sit down. The city is settled and the car still serves. Three bowls."
   :raining?"Sit down, shake off the rain. The board is the menu. Three bowls."
   :(hour>=22||hour<6)?"Sit down. Late as it is, the board is the menu. Three bowls."
   :seals>=14?"Sit down. All fourteen seals, and the whole city knows it. The board is the menu. Three bowls."
   :seals>=7?"Sit down. Seven seals, halfway there. The board is the menu. Three bowls."
   :"Sit down. The board is the menu. Three bowls.";
  std::string text="MISS RAMEN - 302 Southbridge Street, diner #812 | prices in noodle tickets\nJUNE (the cook): \""+std::string(june)+"\"\nMENU:";
  for(const auto& f:kMissMenu) text+=std::string(" ")+f.name+" "+std::to_string(f.cost)+"t +"+std::to_string(f.fullness)+" |";
  for(unsigned i=0;i<12;i++) {
   if((presence&(1u<<i))==0) continue; const auto& d=meal.diners[i];
   text+="\n"+playerLabel(i)+" Fullness "+std::to_string(std::clamp(d.fullness,0,kMaxFullness))+" "+tierName(tierOf(d.fullness))+" | Tickets "+std::to_string(std::clamp(d.tickets,0,kMaxTickets))+" | Tray "+std::to_string(std::min(kTrayCapacity,d.trayCount()+d.missTrayCount()))+"/"+std::to_string(kTrayCapacity)+":";
   bool empty=true;
   for(int k=0;k<kFoodCount;k++) if(d.tray[static_cast<std::size_t>(k)]>0) { empty=false; text+=std::string(" ")+kMenu[static_cast<std::size_t>(k)].name+" x"+std::to_string(std::min(kTrayCapacity,d.tray[static_cast<std::size_t>(k)])); }
   for(int k=0;k<kMissMenuCount;k++) if(d.missTray[static_cast<std::size_t>(k)]>0) { empty=false; text+=std::string(" ")+kMissMenu[static_cast<std::size_t>(k)].name+" x"+std::to_string(std::min(kTrayCapacity,d.missTray[static_cast<std::size_t>(k)])); }
   if(empty) text+=" empty";
  }
  const int labelPlayer=orderPlayer>=0 && orderPlayer<12?orderPlayer:0;
  // Interiors depth 5: tray/ticket claims ride only when the
  // ordering player is the sole present confirmer.
  int presentCount=0; for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) ++presentCount;
  const bool claimState=presentCount==1 && (presence&(1u<<static_cast<unsigned>(labelPlayer)))!=0;
  text+="\n  > "+missActionLabel(meal.diners[static_cast<std::size_t>(labelPlayer)],orderCursor,claimState);
  if(!lastOrderResult.empty()) text+="\n  "+lastOrderResult;
  // Interiors depth 2: the menu states its own controls. Dodge leaves
  // (stepOrder), the Leave cursor is not the only exit, and neither was
  // named anywhere in the menu text.
  text+="\nStick up/down: choose. Confirm: order or eat. Dodge: step back outside.";
  return text;
 }
 // The current dialogue text. The initiating player is PLAYER N; a second
 // present player supplies the companion line at step 2.
 std::string text(unsigned presence) const {
  // Interiors depth 5: no active player, no beat; the shift below
  // must never see a negative or oversize slot.
  if(!active || activePlayer<0 || activePlayer>=12) return "";
  if(step<0 || step>=stepCount()) return ""; // depth 6: corrupt step is no beat, not the finale
  const std::string p="PLAYER "+std::to_string(activePlayer+1);
  const bool multiplayer=(presence&~ (1u<<static_cast<unsigned>(activePlayer)))!=0;
  const std::string second=companionLabel(presence,activePlayer);
  switch(step) {
   case 0: return p+": \"Smells like broth in here. And old wood.\"\nThe door closes behind you. The counter runs the length of the car, stools in a row, every one of them worn smooth where a thousand elbows rested.";
   case 1: return p+": \"The board lists three bowls. The #812, the Showroom Special, the Blue Pillar.\"\nThe menu board hangs over the counter, chalked in the cook's hand. The #812 is the house shoyu, named for the number on the car.";
   case 2:
    if(multiplayer) return p+": \"Stool's mine. Counter seat, best view of the grill.\"\n"+second+": \"Take the next one. The cook watches everybody from here.\"";
    return p+": \"Stool's mine. Counter seat, best view of the grill.\"\n(You take the middle stool. The cook nods like you have been coming here for years.)";
   case 3: return p+": \"One #812, please.\"\nThe cook slides the bowl across the counter without a word. Steam fogs the window. The first spoonful tastes like the car has been serving it for decades.";
   default: {
    const std::string base=p+": \"Empty bowl. Clean spoon. That is the whole review.\"\nThe bowl is empty. The counter waits for the next visit.";
    return multiplayer?base+"\n"+second+": \"Same stool next time. It is ours now.\"":base+"\n(Same stool next time. It is yours now.)";
   }
  }
 }
};
inline bool validMissRamenInterior(const MissRamenInterior& m) {
 if(!std::isfinite(m.x) || !std::isfinite(m.z) || std::abs(m.x)>7.f || std::abs(m.z)>9.28f) return false;
 if(m.interactionsThisVisit<0 || m.interactionsThisVisit>100000 || m.totalInteractions<0 || m.totalInteractions>100000) return false;
 if(m.lastVisit<-1 || m.lastVisit>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.step<0 || m.step>=MissRamenInterior::stepCount() || m.dialogueTicks<0) return false;
 if(m.orderPlayer<-1 || m.orderPlayer>11) return false;
 if(m.orderCursor<0 || m.orderCursor>=MissRamenInterior::missActionCount()) return false;
 if(m.orderTicks<0) return false;
 return true;
}
inline std::string saveMissRamenInterior(const MissRamenInterior& m) {
 const auto payload=std::to_string(m.x)+" "+std::to_string(m.z)+" "+std::to_string(m.interactionsThisVisit)+" "+std::to_string(m.totalInteractions)+" "+std::to_string(m.sequenceComplete?1:0)+" "+std::to_string(m.lastVisit);
 return "RTMISSIN 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadMissRamenInterior(const std::string& text,MissRamenInterior& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTMISSIN" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 MissRamenInterior m; int seq{-1};
 if(!(s>>m.x>>m.z>>m.interactionsThisVisit>>m.totalInteractions>>seq>>m.lastVisit)) return false;
 if(seq<0 || seq>1) return false;
 m.sequenceComplete=seq==1;
 s>>std::ws; if(!s.eof() || !validMissRamenInterior(m)) return false;
 destination=m; return true;
}
} // namespace ramen

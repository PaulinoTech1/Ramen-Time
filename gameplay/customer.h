#pragma once
#include "arena.h"
#include "ingredients.h"
#include "restaurant.h"
namespace ramen {
// PHASE 3: FIRST CUSTOMER QUEST. Mabel, the morning regular, sits on the
// third stool every morning and wants the old way: clear broth, salt tare.
// She is a counter customer, not a rewrite of the Right Ramen man (his six
// scenes stay dialogue-only, and his answer stays the little cat bowl).
// The quest is one complete loop: talk, take the order, optionally clarify
// it, cook it, serve it from the cooking Done screen, hear her verdict.
// The order is solvable from the first bowl: Chintan comes from the house
// lesson and Shio from the first counter visit's Tasting. The match is
// broth + tare only; noodles, oil, and topping are the cook's free choice
// and shape the bowl's grade, not the match. A served bowl that matches
// and grades Solid (60) or better satisfies her; anything else leaves the
// order open for another try. Only the first satisfied service pays XP.
// The order persists in RTCUST 1. The talk modal itself is never saved:
// an interrupted conversation restarts safely, and the order state is
// what matters.
inline constexpr const char* kCustomerName="Mabel";
inline constexpr int kCustomerBroth=22; // chintan_broth
inline constexpr int kCustomerTare=1; // shio_tare
inline constexpr int kCustomerMinOverall=60; // "Solid bowl" or better satisfies her
inline constexpr int kCustomerFirstServiceXp=25; // one-time, first satisfied service only
enum class CustomerOrder { None=0, Vague=1, Clarified=2, Satisfied=3 };
struct CustomerVerdict { bool match{}; bool satisfied{}; std::string line; };
inline CustomerVerdict evaluateServe(int broth,int tare,int overall,bool clarified) {
 CustomerVerdict v;
 v.match=(broth==kCustomerBroth && tare==kCustomerTare);
 v.satisfied=v.match && overall>=kCustomerMinOverall;
 if(v.match && overall>=90) v.line="MABEL: That's the old way. That's exactly it. Clear, salty, just enough. Thank you.";
 else if(v.match && overall>=60) v.line="MABEL: That's the old way. A little rough around the edges, but the taste is right. Thank you.";
 else if(v.match) v.line="MABEL: Right idea, but the bowl needs work. The taste is there; the cooking isn't. Try again, when you're ready. (This bowl scored "+std::to_string(overall)+" overall; a Solid bowl, "+std::to_string(kCustomerMinOverall)+" or better, satisfies her.)";
 else if(clarified) {
  const char* b=broth>=0 && broth<static_cast<int>(kIngredients.size())?kIngredients[static_cast<std::size_t>(broth)].name:"nothing";
  const char* t=tare>=0 && tare<static_cast<int>(kIngredients.size())?kIngredients[static_cast<std::size_t>(tare)].name:"nothing";
  v.line=std::string("MABEL: That's not what I asked for. I wanted Chintan and shio. You served ")+b+" and "+t+".";
 } else v.line="MABEL: That's not what I asked for. That was rich and dark; I wanted clear and salty.";
 return v;
}
struct Customer {
 bool open{};
 int orderState{}; // 0 none, 1 vague, 2 clarified, 3 satisfied
 int served{}; // bowls served, cap 100000
 int lastRegularDay{}; // LIVING-WORCESTER-2 Phase 3 (RTCUST 2): last in-game day a rotating regular was satisfied
 int regularsServed{}; // LIVING-WORCESTER-2 Phase 3 (RTCUST 2): total rotating counter regulars satisfied (cap 100000)
 int selection{}; // talk choice 0/1 (only before the order is taken)
 std::string verdict{}; // transient verdict text shown once after serving (not persisted)
 bool showVerdict{};
 std::string verdictTitle{}; // header over a regular's verdict; empty means Mabel (transient)
 std::string nextRegular{}; // after her order is done: who waits down the counter today (set by the Session at Talk; transient)
 std::array<bool,12> confirmHeld{}, navHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
 void openTalk() { open=true; selection=0; requireRelease(); }
 void close() { open=false; verdict.clear(); showVerdict=false; verdictTitle.clear(); requireRelease(); }
 bool orderActive() const { return orderState==1 || orderState==2; }
 const char* orderHint() const {
  if(orderState==2) return "Mabel asked for: clear broth, salt tare (Chintan + Shio)";
  if(orderState==1) return "Mabel asked for: something clear and salty, the old way";
  return "";
 }
 // Step the talk modal. Any player can talk, navigate, and confirm; the
 // first edge wins the tick. Dodge steps away without taking or changing
 // the order. Confirm on "Ask what she means" clarifies the order and
 // leaves the modal open on the explicit order; confirm on "I'll cook it"
 // takes the order and closes. After the order is taken, confirm closes.
 // After a serve, the modal opens on the verdict; confirm clears it.
 void step(const std::array<Input,12>& in,unsigned presence) {
  if(!open) return;
  bool confirm=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool active=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(active && in[i].dodge) { close(); return; }
   const bool down=active && (in[i].interact || in[i].fire);
   confirm=confirm || (down && !confirmHeld[i]); confirmHeld[i]=down;
   const float z=active?Arena::safe(in[i].z):0.f;
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(showVerdict) { if(confirm) { verdict.clear(); showVerdict=false; close(); } return; }
  if(nav!=0 && orderState==0) selection=(selection+nav+2)%2;
  if(confirm) {
   if(orderState==0) {
    if(selection==0) { orderState=2; selection=0; } // asked what she means: the order is now explicit, read it, then confirm again
    else { orderState=1; close(); } // just cook from the vague request
   } else close(); // order taken or satisfied: confirm closes
  }
 }
};
inline std::string customerText(const Customer& c) {
 if(!c.open) return "";
 if(c.showVerdict) return (c.verdictTitle.empty()?std::string("MABEL, THE MORNING REGULAR"):c.verdictTitle)+" | "+c.verdict+"\nCross/R1: back to the counter";
 std::string text="MABEL, THE MORNING REGULAR | She has sat on the third stool every morning for twelve years.\n";
 if(c.orderState==0) {
  text+="MABEL: I want the old way. Clear. Salty. Not heavy. The way it was before all the rich broths took over.\n";
  text+=std::string(c.selection==0?"> ":"  ")+"Ask what she means by the old way\n";
  text+=std::string(c.selection==1?"> ":"  ")+"I'll cook it\n";
  text+="Cross/R1: choose | Circle: step away";
 } else if(c.orderState==1) {
  text+="MABEL: Clear and salty, the old way. You remember.\n> I'll cook it\nCross/R1: back to the counter | Circle: step away";
 } else if(c.orderState==2) {
  text+="MABEL: Clear broth. The salt one, not the soy one. Chintan and shio, if the cook still teaches it.\n> I'll cook it\nCross/R1: back to the counter | Circle: step away";
 } else {
  text+="MABEL: That was the old way. That's exactly it. Thank you.\n";
  if(!c.nextRegular.empty()) text+=c.nextRegular+"\n";
  text+="> Come back anytime\nCross/R1: back to the counter | Circle: step away";
 }
 return text;
}
// Separate, bounded, transactional RTCUST 1 record. The modal state
// (open, selection, verdict) is never persisted: only the order state and
// the served count matter across sessions.
inline bool validCustomer(const Customer& c) {
 return c.orderState>=0 && c.orderState<=3 && c.served>=0 && c.served<=100000 &&
        c.lastRegularDay>=0 && c.lastRegularDay<=100000 && c.regularsServed>=0 && c.regularsServed<=100000;
}
inline std::string saveCustomer(const Customer& c) {
 if(c.lastRegularDay==0 && c.regularsServed==0) {
  const auto payload=std::to_string(c.orderState)+" "+std::to_string(c.served);
  return "RTCUST 1 "+std::to_string(mealHash(payload))+"\n"+payload;
 }
 const auto payload=std::to_string(c.orderState)+" "+std::to_string(c.served)+" "+std::to_string(c.lastRegularDay)+" "+std::to_string(c.regularsServed);
 return "RTCUST 2 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadCustomer(const std::string& text,Customer& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTCUST" || (version!=1 && version!=2)) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 Customer c; int orderState{-1};
 if(!(s>>orderState>>c.served)) return false;
 if(version==2) {
  if(!(s>>c.lastRegularDay>>c.regularsServed)) return false;
 }
 s>>std::ws; if(!s.eof()) return false;
 c.orderState=orderState;
 if(!validCustomer(c)) return false;
 c.requireRelease(); destination=c; return true;
}
}

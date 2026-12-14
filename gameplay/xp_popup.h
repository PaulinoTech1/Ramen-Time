#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
namespace ramen {
// XP pop-up (Boss 2026-12-13): experience won gets a celebratory
// pop-up with slot-machine energy, rolling count-up numbers, a burst,
// anticipation and payoff, and level-up gets the biggest version.
// Not literal slot reels or gambling imagery: stars, a framed card,
// and numbers that climb and land. Presentation only: this queue is
// transient, never saved, never in the snapshot, and its animation is
// a pure function of session ticks (no wall clock, no RNG), so it
// cannot move gameplay state or the bench checksum.
//
// One entry per awardXp call: every present player banks the same
// amount, so the entry names the recipients and any level-ups, which
// keeps 12-player attribution exact without twelve stacked cards.
// Entries show one at a time in award order; a plain XP award that
// lands while an earlier plain XP card for the same recipients is
// still counting up coalesces into it (amounts add, count restarts
// from the shown value) so rapid awards are never lost and never
// queue a parade. Level-up cards never coalesce away: each award
// that levels someone gets its own big card, exactly once, with a
// multi-level jump stated as levels and points gained.
//
// The card rides the existing text surfaces inside a marker block
// ([[XP_POPUP]] ... [[/XP_POPUP]]); the Java HUD extracts the block
// and renders it as a separate pop-up view, stripping it from the
// passive panel. No new JNI or snapshot field.
inline constexpr int kXpPopupCountTicks=60;    // 1 s count-up
inline constexpr int kXpPopupDwellTicks=150;   // 2.5 s on screen
inline constexpr int kLevelPopupCountTicks=90; // 1.5 s climb
inline constexpr int kLevelPopupDwellTicks=240;// 4 s on screen
inline constexpr std::size_t kXpPopupQueueCap=8;
struct XpPopupLevelUp { std::string label; int fromLevel{1}; int toLevel{1}; };
struct XpPopup {
 int amount{0};                 // XP banked per recipient (effective)
 std::string source;            // e.g. "First cook"; may be empty
 std::string recipients;        // e.g. "P1" or "P1, P2"; "each" implied
 std::vector<XpPopupLevelUp> levelUps;
 std::string detail;            // unlocks/title lines, code-derived
 long long startTick{0};
 int shownFrom{0};              // count-up starts here (coalescing)
 bool levelUp() const { return !levelUps.empty(); }
 int countTicks() const { return levelUp()?kLevelPopupCountTicks:kXpPopupCountTicks; }
 int dwellTicks() const { return levelUp()?kLevelPopupDwellTicks:kXpPopupDwellTicks; }
 long long endTick() const { return startTick+dwellTicks(); }
 // Rolling count: eased climb that lands exactly on the banked
 // amount at countTicks and holds. Integer-only, deterministic.
 int shownAmount(long long nowTick) const {
  const long long age=nowTick-startTick;
  if(age<=0) return shownFrom;
  if(age>=countTicks()) return amount;
  // Ease-out cubic in fixed point: fast spin, settling landing.
  const long long t=age*1024/countTicks();
  const long long eased=1024-(1024-t)*(1024-t)*(1024-t)/(1024*1024);
  return shownFrom+static_cast<int>((static_cast<long long>(amount-shownFrom)*eased)/1024);
 }
 bool counting(long long nowTick) const {
  const long long age=nowTick-startTick;
  return age>=0 && age<countTicks();
 }
};
struct XpPopupQueue {
 std::vector<XpPopup> entries;
 // Queue one award. Returns true when a new card was created, false
 // when it coalesced into the live card or was a no-op.
 bool enqueue(XpPopup popup,long long nowTick) {
  if(popup.amount<=0 && !popup.levelUp()) return false;
  prune(nowTick);
  if(!popup.levelUp() && !entries.empty()) {
   XpPopup& live=entries.back();
   if(!live.levelUp() && live.recipients==popup.recipients && live.counting(nowTick)) {
    live.shownFrom=live.shownAmount(nowTick);
    live.amount+=popup.amount;
    if(live.source!=popup.source) live.source=live.source.empty()?popup.source:(popup.source.empty()?live.source:live.source+" + "+popup.source);
    live.startTick=nowTick; // restart the climb from the shown value
    return false;
   }
  }
  if(entries.size()>=kXpPopupQueueCap) {
   // Never drop an award: fold overflow into the last card.
   XpPopup& last=entries.back();
   last.amount+=popup.amount;
   for(auto& up:popup.levelUps) last.levelUps.push_back(up);
   if(!popup.detail.empty()) { if(!last.detail.empty()) last.detail+="\n"; last.detail+=popup.detail; }
   return false;
  }
  long long start=nowTick;
  if(!entries.empty()) start=std::max(start,entries.back().endTick());
  popup.startTick=start;
  entries.push_back(std::move(popup));
  return true;
 }
 void prune(long long nowTick) {
  entries.erase(std::remove_if(entries.begin(),entries.end(),
   [&](const XpPopup& e){ return nowTick>=e.endTick(); }),entries.end());
 }
 void clear() { entries.clear(); }
 bool empty(long long nowTick) { prune(nowTick); return entries.empty(); }
 // The card on screen at nowTick, or nullptr between cards.
 const XpPopup* active(long long nowTick) {
  prune(nowTick);
  for(const auto& e:entries) if(nowTick>=e.startTick && nowTick<e.endTick()) return &e;
  return nullptr;
 }
};
// Burst frame: stars multiply as the count climbs and settle into a
// full frame on landing. Shape and symbol carry the celebration,
// never color alone. Deterministic in age.
inline std::string xpPopupBurst(const XpPopup& p,long long nowTick) {
 const long long age=std::max<long long>(0,nowTick-p.startTick);
 const int stars=p.levelUp()?9:5;
 int lit=stars;
 if(p.counting(nowTick)) lit=1+static_cast<int>(age*(stars-1)/std::max(1,p.countTicks()));
 std::string out;
 for(int i=0;i<stars;i++) { if(i) out+=' '; out+=i<lit?"\xE2\x98\x85":"\xE2\x98\x86"; } // ★ / ☆
 return out;
}
// The marker block the Java HUD lifts into the pop-up view. Empty
// when no card is live. Level-up text contains "reached level" so
// the existing LEVEL_UP audio cue edge fires unchanged.
inline std::string xpPopupBlock(XpPopupQueue& queue,long long nowTick) {
 const XpPopup* p=queue.active(nowTick);
 if(!p) return "";
 const int shown=p->shownAmount(nowTick);
 std::string out="[[XP_POPUP]]\n";
 out+=xpPopupBurst(*p,nowTick)+"\n";
 if(p->levelUp()) {
  out+="LEVEL UP!\n";
  out+="+"+std::to_string(shown)+" XP";
  if(!p->source.empty()) out+=" - "+p->source;
  out+="\n";
  for(const auto& up:p->levelUps) {
   // The new level rolls up with the count: fromLevel while the
   // numbers spin, landing on toLevel with the XP total.
   const int shownLevel=p->counting(nowTick)?up.fromLevel:up.toLevel;
   out+=up.label+" reached level "+std::to_string(shownLevel);
   const int points=up.toLevel-up.fromLevel;
   out+=" (+"+std::to_string(points)+" attribute point"+(points==1?"":"s")+" to spend in the Bowl Builder)\n";
  }
  if(!p->detail.empty()) out+=p->detail+"\n";
 } else {
  out+="+"+std::to_string(shown)+" XP";
  if(!p->source.empty()) out+=" - "+p->source;
  out+="\n";
  if(!p->recipients.empty()) out+=p->recipients+"\n";
  if(!p->detail.empty()) out+=p->detail+"\n";
 }
 out+=xpPopupBurst(*p,nowTick)+"\n";
 out+="[[/XP_POPUP]]\n";
 return out;
}
}

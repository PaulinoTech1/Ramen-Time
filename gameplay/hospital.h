#pragma once
#include <array>
#include <string>
#include "restaurant.h" // mealHash, kCounterMinTicks
namespace ramen {
// QUEST 01: Solo Bowl (Sad, Ambiguous, Long). A young man visits the counter
// near the hospital every day and orders two bowls to go: "Hospital ramen is
// no good." Someone he loves is receiving treatment; the game never names the
// person or the outcome. After the player has observed the two-bowl routine
// three times, the next visit he says "Just one today." No explanation.
// Weeks later he sits alone, eating one bowl quietly. His life continues.
// Rules, from the directive: do not announce that anyone died; do not let the
// player investigate hospital records; do not reward witnessing grief with
// combat power. The achievement is restrained: the words SOLO BOWL and
// nothing else. No music, no large reward, no soy sauce.
// Counter visits are the story's clock: the game has no day counter, and
// visits are the established time unit (as in the winter romance).
enum class HospitalStage : std::uint8_t { Unseen=0, Routine=1, Changed=2, Epilogue=3 };
struct HospitalVisitor {
 int observations{}; // two-bowl orders witnessed
 HospitalStage stage{HospitalStage::Unseen};
 int visitsSinceChange{};
 // The scene at the counter. Transient: a save mid-scene loads with it closed.
 bool watching{};
 int lineTicks{};
 std::array<bool,12> confirmHeld{}, talkHeld{};
 void seedTalk(const std::array<Input,12>* in,unsigned presence) {
  watching=false; lineTicks=0; confirmHeld.fill(true);
  for(unsigned i=0;i<12;i++) {
   if(in==nullptr) { talkHeld[i]=true; continue; }
   const bool can= (presence&(1u<<i))!=0 && (*in)[i].connected && !(*in)[i].cancel;
   talkHeld[i]=!can || (*in)[i].collect;
  }
 }
 // One beat of his scene. True only on the visit the order changes.
 bool watchBeat(const std::array<Input,12>& in,unsigned presence) {
  if(lineTicks<100000) ++lineTicks;
  bool confirm=false;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   const bool down=connected && (in[i].interact || in[i].fire);
   confirm=confirm || (down && !confirmHeld[i]); confirmHeld[i]=down;
   if(connected && in[i].dodge) { watching=false; confirmHeld.fill(true); return false; }
  }
  if(!confirm || lineTicks<kCounterMinTicks || stage==HospitalStage::Epilogue) return false;
  const bool changed=observeCounterVisit();
  lineTicks=0; confirmHeld.fill(true);
  if(stage==HospitalStage::Epilogue) watching=false;
  return changed;
 }
 // Called on each counter visit. Returns true exactly once, on the visit the
 // order changes (the achievement moment, witnessed by the player).
 bool observeCounterVisit() {
  if(stage==HospitalStage::Epilogue) return false;
  if(stage==HospitalStage::Changed) {
   visitsSinceChange=std::min(100000,visitsSinceChange+1);
   if(visitsSinceChange>=2) stage=HospitalStage::Epilogue;
   return false;
  }
  if(stage==HospitalStage::Routine) { stage=HospitalStage::Changed; visitsSinceChange=0; return true; }
  observations=std::min(100000,observations+1);
  if(observations>=3) stage=HospitalStage::Routine;
  return false;
 }
 bool routineKnown() const { return stage!=HospitalStage::Unseen; }
};
inline std::string hospitalText(const HospitalVisitor& h) {
 std::string text;
 switch(h.stage) {
  case HospitalStage::Unseen:
   text="A young man orders two bowls to go. \"Hospital ramen is no good.\""; break;
  case HospitalStage::Routine:
   text="The same young man orders two bowls to go, like always. \"Hospital ramen is no good.\""; break;
  case HospitalStage::Changed:
   if(h.visitsSinceChange==0) text="SOLO BOWL\nThe young man looks sad. \"Just one today.\" He pays and leaves. No explanation follows.";
   else text="The young man orders one bowl to go. He looks tired.";
   break;
  case HospitalStage::Epilogue:
   text="The young man sits alone, eating one bowl quietly. His life continues."; break;
 }
 if(h.stage!=HospitalStage::Epilogue && !h.watching && !text.empty()) text+="\nSquare: his scene.";
 return text;
}
// The scene owns the counter while he is being watched.
inline std::string hospitalSceneText(const HospitalVisitor& h) {
 std::string text=std::string("SOLO BOWL\n")+hospitalText(h);
 if(h.stage==HospitalStage::Epilogue) text+="\nCross/R1: return to the counter";
 else text+="\nCross/R1: the scene continues";
 return text;
}
inline bool validHospital(const HospitalVisitor& h) {
 if(h.observations<0 || h.observations>100000 || h.visitsSinceChange<0 || h.visitsSinceChange>100000) return false;
 const auto s=static_cast<int>(h.stage); if(s<0 || s>3) return false;
 if(h.stage==HospitalStage::Unseen && h.observations>=3) return false;
 if(h.stage!=HospitalStage::Unseen && h.observations<3) return false;
 if(h.stage!=HospitalStage::Changed && h.stage!=HospitalStage::Epilogue && h.visitsSinceChange!=0) return false;
 return true;
}
inline std::string saveHospital(const HospitalVisitor& h) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s<<h.observations<<' '<<static_cast<int>(h.stage)<<' '<<h.visitsSinceChange;
 const auto payload=s.str(); return "RTSOLO 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadHospital(const std::string& text,HospitalVisitor& destination) {
 if(text.size()>256) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTSOLO" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 HospitalVisitor v; int stage{};
 if(!(s>>v.observations>>stage>>v.visitsSinceChange) || stage<0 || stage>3) return false;
 v.stage=static_cast<HospitalStage>(stage);
 s>>std::ws; if(!s.eof() || !validHospital(v)) return false;
 destination=v; return true;
}
}

#pragma once
// The Recipe of Someone Who Is Gone (story quest 20), made playable.
// The chef's notebook is gone and the dish lives only in her memory.
// She remembers four things about where it came from, and gives them
// to the player as she remembers them: a place, never a marker. Each
// is a trace the dish left in the city, in a district that held one
// of the kitchens it passed through. Finding one means walking there
// and pressing Confirm at the object. Each trace shows what one pair
// of hands changed.
//
// The ending follows from what the player brought back, never from a
// menu pick:
//  - all four traces: "A new recipe" (option 1). There was never one
//    recipe, only hands.
//  - two or three: "An approximation" (option 0).
//  - none or one: "The original is gone" (option 2).
// The player chooses when to stop looking. The debrief at the counter
// says how many traces were found and offers to tell her or to keep
// looking.
//
// Theme strand (docs/narrative/ramen_society.md): home cooking, a
// recipe passed down, and the town history that rides on it. The
// traces are fiction set in real districts and assert no real fact.
//
// Chain state lives in QuestLog.marks[20] (the per-quest scratch byte,
// persisted in RTQUEST): the branch stage advanceParam (3) masks the
// step (1 = searching), and bits 4..7 hold the traces found. The
// result stage carries 0. The choice flows through storyChoose, which
// guards against a second grant.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "arena.h"
#include "quest_records.h"
#include "quests.h"
#include "world.h"
namespace ramen {
inline constexpr int kRecipeQuest=20;
inline constexpr int kRecipeTraceCount=4;
inline constexpr int kRecipeTraceShift=4;
inline constexpr int kRecipeTraceMask=0xF0;
inline constexpr float kRecipeTraceRadius2=2.25f; // 1.5 units, the pantry's reach
struct RecipeTraceDef {
 AreaId area; float x,z;
 const char* name;     // what it is, for the debrief list
 const char* memory;   // how the chef remembered it, in the brief
 const char* found;    // what the player sees when they find it
 float r,g,b;          // the object's colour in the world
};
inline constexpr std::array<RecipeTraceDef,kRecipeTraceCount> kRecipeTraces{{
 {AreaId::Canal,-6.0f,-6.0f,"the stamped ladle",
  "a ladle hung under a bridge, where the boats used to tie up",
  "A ladle hangs on a nail under the footbridge, green with age. The handle is stamped M.R. The first bowls went to the men who worked the boats, with more salt than anyone uses now. They sweated it out by noon.",
  0.42f,0.55f,0.45f},
 {AreaId::KelleySquare,5.0f,-6.5f,"the painted-over menu board",
  "a price on a board, in the square where too many streets meet",
  "An old menu board leans in a doorway, painted over. The letters still show through: SHOYU 5c. Below it, in another hand, someone chalked + EGG and never rubbed it out.",
  0.30f,0.32f,0.36f},
 {AreaId::WorcesterCommon,5.0f,-7.0f,"the church supper page",
  "a page from a church supper book, on the green",
  "Behind the noticeboard glass, a typed page from a church supper book. The recipe is hers, or close to it. One line is crossed out in pencil: pork bones. Beside it, in the same pencil: chicken, Fridays.",
  0.86f,0.82f,0.68f},
 {AreaId::SouthbridgeStreet,3.0f,-6.0f,"the ticket stubs in the booth",
  "two tickets to a late picture, near the diner car",
  "Wedged in the seam of an old diner booth set out on the sidewalk: two stubs for a late picture, and a grease ring where a bowl sat. She made it after the pictures, with whatever was left. The chef said that was when it got good.",
  0.62f,0.20f,0.22f},
}};
// Chain encoding (QuestLog.marks[20]), read from the record's branch
// stage advanceParam. A missing record reads step 0.
inline int recipeStepMask() {
 const QuestRecord* rec=questRecord(kRecipeQuest);
 if(rec==nullptr) return 0;
 const QuestStageDef* stage=questStage(*rec,rec->dialogueHooks.branchStage);
 return stage!=nullptr?stage->advanceParam:0;
}
inline bool recipeSearching(const QuestLog& log) { return (static_cast<int>(log.marks[kRecipeQuest]) & recipeStepMask())==1; }
inline int recipeTraceBits(const QuestLog& log) { return (static_cast<int>(log.marks[kRecipeQuest]) & kRecipeTraceMask)>>kRecipeTraceShift; }
inline bool recipeTraceFound(const QuestLog& log,int t) { return t>=0 && t<kRecipeTraceCount && (recipeTraceBits(log)&(1<<t))!=0; }
inline int recipeTracesFound(const QuestLog& log) { int n=0; for(int t=0;t<kRecipeTraceCount;t++) if(recipeTraceFound(log,t)) ++n; return n; }
inline void recipeStartSearch(QuestLog& log) {
 log.marks[kRecipeQuest]=static_cast<std::uint8_t>((static_cast<int>(log.marks[kRecipeQuest]) & kRecipeTraceMask) | (1 & recipeStepMask()));
}
inline void recipeMarkTrace(QuestLog& log,int t) {
 if(t<0 || t>=kRecipeTraceCount) return;
 log.marks[kRecipeQuest]=static_cast<std::uint8_t>(static_cast<int>(log.marks[kRecipeQuest]) | (1<<(t+kRecipeTraceShift)));
}
// The option the traces earn, in the record's option order:
// 0 "An approximation", 1 "A new recipe", 2 "The original is gone".
inline int recipeEarnedOption(int found) { return found>=kRecipeTraceCount?1:found>=2?0:2; }
inline bool recipeQuestLive(const QuestLog& log) {
 return log.stages[static_cast<std::size_t>(kRecipeQuest)]==2 && log.choices[static_cast<std::size_t>(kRecipeQuest)]==0 && recipeSearching(log);
}
// The unfound trace in this area within reach of (x,z), or -1. Only
// while the search is on; found traces are gone from the world.
inline int nearestRecipeTrace(const QuestLog& log,AreaId area,float x,float z) {
 if(!recipeQuestLive(log)) return -1;
 int best=-1; float bestD=kRecipeTraceRadius2;
 for(int t=0;t<kRecipeTraceCount;t++) {
  const auto& d=kRecipeTraces[static_cast<std::size_t>(t)];
  if(d.area!=area || recipeTraceFound(log,t)) continue;
  const float dx=x-d.x,dz=z-d.z,d2=dx*dx+dz*dz;
  if(d2<=bestD) { bestD=d2; best=t; }
 }
 return best;
}
inline std::string recipeTracePrompt(int t) {
 if(t<0 || t>=kRecipeTraceCount) return "";
 return std::string("Press Confirm to look at ")+kRecipeTraces[static_cast<std::size_t>(t)].name+".";
}
inline std::string recipeTraceFoundText(const QuestLog& log,int t) {
 if(t<0 || t>=kRecipeTraceCount) return "";
 const int n=recipeTracesFound(log);
 std::string out=kRecipeTraces[static_cast<std::size_t>(t)].found;
 out+="\nThe Recipe: "+std::to_string(n)+" of 4 traces found. ";
 out+=n>=kRecipeTraceCount?"That is all of them. The chef is at the counter.":"Tell the chef at the counter when you are ready, or keep looking.";
 return out;
}
inline bool validRecipeTrail() {
 if(recipeStepMask()!=3 || (recipeStepMask()&kRecipeTraceMask)!=0) return false;
 const QuestRecord* rec=questRecord(kRecipeQuest);
 const QuestStageDef* branch=rec!=nullptr?questStage(*rec,rec->dialogueHooks.branchStage):nullptr;
 if(branch==nullptr || branch->optionCount!=3) return false;
 QuestLog log; recipeStartSearch(log);
 if(!recipeSearching(log) || recipeTracesFound(log)!=0) return false;
 for(int t=0;t<kRecipeTraceCount;t++) { recipeMarkTrace(log,t); if(!recipeTraceFound(log,t) || recipeTracesFound(log)!=t+1 || !recipeSearching(log)) return false; }
 for(int a=0;a<kRecipeTraceCount;a++) for(int b=a+1;b<kRecipeTraceCount;b++) if(kRecipeTraces[static_cast<std::size_t>(a)].area==kRecipeTraces[static_cast<std::size_t>(b)].area) return false;
 return recipeEarnedOption(4)==1 && recipeEarnedOption(3)==0 && recipeEarnedOption(2)==0 && recipeEarnedOption(1)==2 && recipeEarnedOption(0)==2;
}
inline const char* recipeDebriefLine(int found) {
 if(found>=kRecipeTraceCount) return "You tell her about the ladle, the board, the church page and the stubs. She is quiet a long time. 'Four kitchens,' she says. 'Four pairs of hands. There was never one recipe.'";
 if(found>=2) return "You tell her what you found. She works the pieces into her version. It gets closer. It is not the same, and she says that is all right.";
 if(found==1) return "You bring back one piece. She turns it over, then sets it aside. 'Then the rest went with her.'";
 return "You come back with nothing. She nods as if she expected it. 'Then it went with her.'";
}
enum class RecipeStage { Closed, Brief, Debrief };
enum class RecipeOutcome { Open, SearchStarted, Resolved, Closed };
// The counter modal: the brief (go looking / not now) and the debrief
// (tell her / keep looking).
struct RecipeModal {
 RecipeStage stage{RecipeStage::Closed};
 int selection{}; int option{-1}; int deferredAt{-1};
 std::array<bool,12> confirmHeld{}, navHeld{}, backHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); backHeld.fill(true); }
 bool open() const { return stage!=RecipeStage::Closed; }
 void begin(RecipeStage s) { stage=s; selection=0; option=-1; requireRelease(); }
 void close() { stage=RecipeStage::Closed; requireRelease(); }
 int count() const { return 2; }
 RecipeOutcome step(const std::array<Input,12>& in,unsigned presence,int clock,QuestLog& log,int hostSlot=-1) {
  bool confirm=false,back=false; int nav=0;
  for(unsigned i=0;i<12;i++) {
   const bool connected=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(!connected) { confirmHeld[i]=true; navHeld[i]=true; backHeld[i]=true; continue; } // joiner rule
   back=back || (in[i].dodge && !backHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); backHeld[i]=in[i].dodge;
   const bool down=in[i].interact || in[i].fire;
   confirm=confirm || (down && !confirmHeld[i] && (hostSlot<0 || static_cast<int>(i)==hostSlot)); confirmHeld[i]=down;
   const float z=Arena::safe(in[i].z);
   const int direction=z<-.5f?-1:z>.5f?1:0;
   if(direction!=0 && !navHeld[i] && nav==0) nav=direction;
   navHeld[i]=std::abs(z)>.3f;
  }
  if(!open()) return RecipeOutcome::Closed;
  selection=((selection%2)+2)%2;
  if(back) { close(); deferredAt=clock; return RecipeOutcome::Closed; }
  if(nav!=0) { selection=(selection+nav+2)%2; return RecipeOutcome::Open; } // never decide a line scrolled to unread
  if(!confirm) return RecipeOutcome::Open;
  if(selection==0) {
   if(stage==RecipeStage::Brief) { recipeStartSearch(log); close(); deferredAt=clock; return RecipeOutcome::SearchStarted; }
   option=recipeEarnedOption(recipeTracesFound(log)); return RecipeOutcome::Resolved;
  }
  close(); deferredAt=clock; return RecipeOutcome::Closed;
 }
 std::string text(const std::array<const char*,2>& beats,const QuestLog& log) const {
  std::string out="[The Recipe of Someone Who Is Gone] ";
  if(stage==RecipeStage::Debrief) {
   const int n=recipeTracesFound(log);
   out+="The chef looks up from the stove. You have found "+std::to_string(n)+" of the 4 traces";
   if(n>0) {
    out+=":";
    bool first=true;
    for(int t=0;t<kRecipeTraceCount;t++) if(recipeTraceFound(log,t)) { out+=(first?" ":", ")+std::string(kRecipeTraces[static_cast<std::size_t>(t)].name); first=false; }
   }
   out+=".\n";
   if(n<kRecipeTraceCount) {
    out+="Still out there:";
    for(int t=0;t<kRecipeTraceCount;t++) if(!recipeTraceFound(log,t)) out+="\n - "+std::string(kRecipeTraces[static_cast<std::size_t>(t)].memory);
    out+="\n";
   }
   out+=std::string(selection==0?"> ":"  ")+"Tell her what you found\n";
   out+=std::string(selection==1?"> ":"  ")+"Keep looking\n";
   out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
   return out;
  }
  out+=std::string(beats[1])+"\n";
  out+="She remembers four things about where it came from:";
  for(const auto& d:kRecipeTraces) out+="\n - "+std::string(d.memory);
  out+="\nGo and look. What you bring back is what she will have to work with.\n";
  out+=std::string(selection==0?"> ":"  ")+"Go looking\n";
  out+=std::string(selection==1?"> ":"  ")+"Not now\n";
  out+="Left stick up/down: choose | Cross/R1: decide | Circle: back.";
  return out;
 }
};
} // namespace ramen

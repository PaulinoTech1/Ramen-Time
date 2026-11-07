#pragma once
#include "opening.h"
#include "narrative.h"
namespace ramen {
inline constexpr const char* kFortunePrediction="You will find a soft soul. One you should befriend.";
inline constexpr std::array<StoryNode,3> kFortuneScene{{
 {0,"Ramen divination","At the Worcester Public Market entrance, a fictional woman throws ramen onto a washable floor panel. She practices ramen divination, studying the arrangement of noodles.",false},
 {1,"FORTUNE TELLER",kFortunePrediction,false},
 {2,"A quiet departure","She gathers her bowl and walks away, without explaining the words.",false}
}};
// A bounded one-shot main-story gate, not an optional fortune engine or prediction tracker.
// Standalone Session fixtures remain unarmed; Android ALWAYS arms this after restoring old records.
struct FortuneEncounter {
 bool campaign{};
 int page{},lineTicks{};
 std::array<bool,4> confirmHeld{};
 static FortuneEncounter mainStory() { FortuneEncounter f; f.campaign=true; f.requireRelease(); return f; }
 void requireRelease() { confirmHeld.fill(true); }
 bool complete() const { return page==3; }
 bool blocking() const { return campaign && !complete(); }
 bool step(const std::array<Input,4>& in,unsigned presence) {
  if(!blocking()) return false;
  lineTicks=std::min(100000,lineTicks+1); bool confirm=false;
  for(unsigned i=0;i<4;i++) {
   const bool pressed=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel && (in[i].interact || in[i].fire);
   confirm=confirm || (pressed && !confirmHeld[i]); confirmHeld[i]=pressed;
  }
  if(!confirm || lineTicks<kOpeningMinLineTicks) return false;
  ++page; lineTicks=0; requireRelease(); return complete();
 }
};
inline bool validFortune(const FortuneEncounter& f) { return f.page>=0 && f.page<=3 && f.lineTicks>=0 && f.lineTicks<=100000; }
inline std::string fortuneText(const FortuneEncounter& f) {
 if(!f.blocking()) return "";
 const auto& node=kFortuneScene[static_cast<std::size_t>(f.page)];
 return std::string("A RAMEN READING | ")+node.title+"\n"+node.text+"\nCross/R1 or right-half tap: continue.";
}
// Persist the acknowledged-page ledger only. Physical holds/timing are ephemeral.
// campaign cannot be switched off by a record: every accepted restore arms the main-story gate.
inline std::string saveFortune(const FortuneEncounter& f) {
 const auto payload=std::to_string(f.page); return "RTFORTUNE 1 "+std::to_string(openingHash(payload))+"\n"+payload;
}
inline bool loadFortune(const std::string& text,FortuneEncounter& destination) {
 if(text.size()>128) return false;
 const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic()); std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTFORTUNE" || version!=1) return false; h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(nl+1); if(openingHash(payload)!=hash) return false;
 auto f=FortuneEncounter::mainStory(); std::istringstream s(payload); s.imbue(std::locale::classic());
 if(!(s>>f.page)) return false; s>>std::ws; if(!s.eof() || !validFortune(f)) return false;
 destination=f; return true;
}
// A stale Activity Bundle must never overwrite a completed private-preference ledger.
inline bool mergeFortune(const std::string& a,const std::string& b,FortuneEncounter& destination) {
 FortuneEncounter first,second; const bool one=loadFortune(a,first),two=loadFortune(b,second);
 if(!one && !two) return false;
 destination=one && (!two || first.page>=second.page)?first:second; return true;
}}
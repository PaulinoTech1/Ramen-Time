#pragma once
#include "arena.h"
#include <string>
#include <utility>
namespace ramen {
// Transient: an unacknowledged defeat restarts this scene after Continue.
struct GenoScene {
 std::string dialogue;
 bool active{},armed{}; int ticks{},neutralTicks{}; std::array<bool,12> confirmHeld{};
 bool shownBefore{}; // A22: the full lesson plays once per session; repeats skip the forced wait (the 30-tick neutral gate still applies, so a held button cannot mash through). Transient: no save record, so a Continue replays the full lesson once.
 void begin(std::string line={}) {
  dialogue=std::move(line);
  active=true;armed=false;ticks=shownBefore?360:0;neutralTicks=0;confirmHeld.fill(true);
 }
 bool step(const std::array<Input,12>& input,unsigned presence) {
  if(!active)return false;
  if(ticks<360)++ticks;
  bool neutral=true,confirm=false;
  for(unsigned i=0;i<12;i++) {
   if(!((presence&(1u<<i)) && input[i].connected)) { confirmHeld[i]=true; continue; } // a joiner holding Confirm must release first
   const auto& p=input[i];
   neutral=neutral && !p.fire&&!p.interact&&!p.collect&&!p.charge&&!p.dodge&&!p.guard&&!p.cancel && std::abs(p.x)<.2f && std::abs(p.z)<.2f;
   const bool pressed=!p.cancel && (p.interact||p.fire);
   confirm=confirm || (pressed && !confirmHeld[i]); confirmHeld[i]=pressed;
  }
  if(ticks<360) { neutralTicks=0; return false; }
  if(!armed) { neutralTicks=neutral?neutralTicks+1:0; if(neutralTicks>=30)armed=true;return false; }
  if(confirm) {active=false;shownBefore=true;return true;}
  return false;
 }
};
}

#pragma once
#include "arena.h"
namespace ramen {
// Transient: an unacknowledged defeat restarts this scene after Continue.
struct GenoScene {
 bool active{},armed{}; int ticks{},neutralTicks{};
 void begin() { active=true;armed=false;ticks=neutralTicks=0; }
 bool step(const std::array<Input,12>& input,unsigned presence) {
  if(!active)return false;
  if(ticks<360)++ticks;
  bool neutral=true,confirm=false;
  for(unsigned i=0;i<12;i++)if((presence&(1u<<i)) && input[i].connected) {
   const auto& p=input[i];
   neutral=neutral && !p.fire&&!p.interact&&!p.collect&&!p.charge&&!p.dodge&&!p.guard&&!p.cancel && std::abs(p.x)<.2f && std::abs(p.z)<.2f;
   confirm=confirm || (!p.cancel && (p.interact||p.fire));
  }
  if(ticks<360) { neutralTicks=0; return false; }
  if(!armed) { neutralTicks=neutral?neutralTicks+1:0; if(neutralTicks>=30)armed=true;return false; }
  if(confirm) {active=false;return true;}
  return false;
 }
};
}

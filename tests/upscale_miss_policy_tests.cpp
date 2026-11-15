#include "gameplay/upscale/miss_policy.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"upscale miss policy assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen::upscale;
} // namespace
int main() {
 MissPolicy p({.window=10,.missThreshold=3,.cooldownFrames=5});
 require(p.modelEnabled() && p.cooldownRemaining()==0,"starts enabled");
 for(int i=0;i<1000;i++) p.frame(FrameResult::Hit);
 require(p.modelEnabled() && p.misses()==0,"hits alone never disable the model");
 p.frame(FrameResult::Miss); p.frame(FrameResult::Miss);
 require(p.modelEnabled(),"below the threshold the model stays on");
 for(int i=0;i<10;i++) p.frame(FrameResult::Hit);
 p.frame(FrameResult::Miss); p.frame(FrameResult::Miss);
 require(p.modelEnabled(),"misses that left the window no longer count");
 p.frame(FrameResult::Miss);
 require(!p.modelEnabled() && p.cooldowns()==1 && p.cooldownRemaining()==5,"the threshold within one window starts a cool-down");
 for(int i=0;i<4;i++) p.frame(FrameResult::NotAttempted);
 require(!p.modelEnabled() && p.cooldownRemaining()==1,"cool-down counts frames, not attempts");
 p.frame(FrameResult::NotAttempted);
 require(p.modelEnabled() && p.cooldownRemaining()==0,"the model is retried after the cool-down");
 p.frame(FrameResult::Miss); p.frame(FrameResult::Miss);
 require(p.modelEnabled(),"the window is empty after a cool-down");
 require(p.misses()==7,"lifetime misses are counted");
 {
  MissPolicy idle({.window=10,.missThreshold=3,.cooldownFrames=5});
  for(int i=0;i<100;i++) idle.frame(FrameResult::NotAttempted);
  idle.frame(FrameResult::Miss); idle.frame(FrameResult::Miss);
  require(idle.modelEnabled(),"unattempted frames do not fill the window");
  idle.frame(FrameResult::NotAttempted); idle.frame(FrameResult::Miss);
  require(!idle.modelEnabled(),"unattempted frames do not push misses out of the window");
 }
 {
  MissPolicy bad({.window=0,.missThreshold=50,.cooldownFrames=-1});
  for(int i=0;i<11;i++) bad.frame(FrameResult::Miss);
  require(bad.modelEnabled(),"an invalid config falls back to the defaults (threshold 12)");
  bad.frame(FrameResult::Miss);
  require(!bad.modelEnabled() && bad.cooldownRemaining()==600,"default threshold and cool-down apply");
 }
 {
  MissPolicy defaults;
  for(int i=0;i<12;i++) defaults.frame(FrameResult::Miss);
  require(!defaults.modelEnabled() && defaults.cooldownRemaining()==600,"a default-constructed policy uses the defaults");
  MissPolicy inverted({.window=5,.missThreshold=6,.cooldownFrames=5});
  for(int i=0;i<6;i++) inverted.frame(FrameResult::Miss);
  require(inverted.modelEnabled(),"a threshold above the window is an invalid config");
  MissPolicy huge({.window=100000,.missThreshold=2,.cooldownFrames=0});
  huge.frame(FrameResult::Miss); huge.frame(FrameResult::Miss);
  require(huge.modelEnabled() && huge.cooldowns()==1 && huge.cooldownRemaining()==0,"an oversized window is clamped and a zero cool-down re-enables at once");
 }
 {
  MissPolicy immediate({.window=1,.missThreshold=1,.cooldownFrames=2});
  immediate.frame(FrameResult::Miss);
  require(!immediate.modelEnabled(),"window 1 threshold 1 disables on the first miss");
  immediate.frame(FrameResult::Hit); immediate.frame(FrameResult::Hit);
  require(immediate.modelEnabled() && immediate.misses()==1,"results reported during a cool-down are not counted as attempts");
 }
 p.frame(FrameResult::Miss);
 require(!p.modelEnabled(),"the policy can cool down more than once");
 p.reset();
 require(p.modelEnabled() && p.cooldownRemaining()==0 && p.misses()==8 && p.cooldowns()==2,"reset clears the cool-down and keeps lifetime counters");
 p.frame(FrameResult::Miss); p.frame(FrameResult::Miss);
 require(p.modelEnabled(),"reset clears the window");
 std::cout<<"upscale miss policy tests passed: "<<checks<<" checks\n";
 return 0;
}

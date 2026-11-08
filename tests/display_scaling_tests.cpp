// Render scaling (Operation Big Screen D10 / DM-06): the internal
// render resolution for a window size and a quality preset. Performance
// caps the render height at 720, Balanced at 1080, Automatic is Balanced
// until DM-15 device measurements exist. The target never exceeds the
// window (a small window renders at its own size, so no FBO pass runs
// for no gain), and the aspect is the window aspect.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "../gameplay/display_scaling.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 // --- Presets: Performance 720, Balanced 1080, Automatic == Balanced ---
 {
  const auto p=renderTargetSize(2243,933,0);
  require(p.w==1731 && p.h==720,"Performance on the Pixel surface is 1731x720");
  const auto b=renderTargetSize(2243,933,1);
  require(b.w==2243 && b.h==933,"Balanced on the Pixel surface is the window itself (no FBO pass)");
  const auto a=renderTargetSize(2243,933,2);
  require(a.w==b.w && a.h==b.h,"Automatic matches Balanced until DM-15 measurements exist");
  const auto k4=renderTargetSize(3840,2160,1);
  require(k4.w==1920 && k4.h==1080,"Balanced on a 4K monitor is 1920x1080");
  const auto k4p=renderTargetSize(3840,2160,0);
  require(k4p.w==1280 && k4p.h==720,"Performance on a 4K monitor is 1280x720");
  require(renderTargetSize(800,600,3).h==600,"an out-of-range quality falls back to the Balanced cap");
 }
 // --- Small windows render at their own size; aspect is preserved ---
 {
  const auto s=renderTargetSize(800,600,0);
  require(s.w==800 && s.h==600,"a window under the cap renders at its own size");
  const auto t=renderTargetSize(2243,933,0);
  require(std::abs(t.w*933-t.h*2243)<=933,"the target keeps the window aspect within a pixel");
  const auto wide=renderTargetSize(2560,1080,1);
  require(wide.w==2560 && wide.h==1080,"a 2560x1080 desktop window renders at its own size under Balanced");
 }
 // --- Non-positive windows are rejected, never a negative target ---
 {
  const auto z=renderTargetSize(0,0,1);
  require(z.w==0 && z.h==0,"a zero window yields a zero target");
  const auto n=renderTargetSize(-800,600,1);
  require(n.w==0 && n.h==0,"a negative width yields a zero target");
  const auto n2=renderTargetSize(800,0,0);
  require(n2.w==0 && n2.h==0,"a zero height yields a zero target");
  const auto n3=renderTargetSize(1,1,0);
  require(n3.w==1 && n3.h==1,"a 1x1 window yields a 1x1 target, never zero");
 }
 std::cout<<"display-scaling: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}

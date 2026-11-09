// Render scaling (Operation Big Screen D10 / DM-06): the internal
// render resolution for a window size and a quality preset. The game
// renders the scene into an offscreen framebuffer at this size and
// blits it to the window; when the target equals the window size the
// framebuffer is skipped and the scene renders directly (no extra
// pass for no gain). Performance caps the render height at 720,
// Balanced at 1080; Automatic is Balanced until DM-15 device
// measurements exist to drive a dynamic choice. The target never
// exceeds the window (a small window renders at its own size), and
// the aspect is the window aspect, so the blit never stretches the
// image. Pure function, host-tested in tests/display_scaling_tests.cpp.
#pragma once
namespace ramen {
struct RenderTarget { int w{}; int h{}; };
inline RenderTarget renderTargetSize(int windowW,int windowH,int quality,int budgetCap=1080) {
 if(windowW<=0 || windowH<=0) return {0,0};
 const int preset=quality==0?720:1080;
 const int capH=budgetCap>0 && budgetCap<preset?budgetCap:preset; // Automatic (2) is Balanced for now
 const int h=windowH<capH?windowH:capH;
 int w=static_cast<int>(static_cast<float>(h)*static_cast<float>(windowW)/static_cast<float>(windowH)+0.5f);
 if(w<=0) w=1;
 return {w,h};
}
} // namespace ramen

#pragma once
// Renders the scene to an offscreen target at an internal resolution and
// presents a GPU base upscale to the default framebuffer. All methods that
// touch GL must run on the GL thread with a current context. Callers guard
// the object with the same mutex as the rest of the native session.
#include "backend.h"
#include "gameplay/upscale/frame_bundle.h"
#include "gameplay/upscale/miss_policy.h"
#include "gameplay/upscale/thermal_policy.h"
#include <GLES3/gl3.h>
#include <cstdint>
#include <string>
namespace ramen::upscale {
class GlUpscaler {
public:
 // Call after context creation. Every GL object is rebuilt; the mode is kept.
 bool initialize();
 // Reallocates the scene target for the current mode.
 void resize(Size surface);
 void setMode(Mode mode);
 Mode mode() const { return mode_; }
 // Forwards one thermal sample (about once a second) to the thermal policy.
 void setThermal(ThermalSample sample) { thermal_.update(sample); }
 // True when the scene is drawn straight to the default framebuffer.
 bool bypassed() const { return bypassed_; }
 Size internal() const { return internal_; }
 // Binds the scene target (or framebuffer 0) and sets the viewport.
 void beginScene();
 // Base upscale to framebuffer 0. Draws nothing when bypassed.
 void present();
 // One HUD line. No GL calls.
 std::string text() const;
private:
 void rebuild();
 void destroyTarget();
 NullBackend nullBackend_;
 Backend* backend_{&nullBackend_};
 Mode mode_{Mode::Off};
 Size surface_{},internal_{};
 int model_{-1};
 bool bypassed_{true},initialized_{false};
 GLuint framebuffer_{},colour_{},depth_{},program_{},vao_{};
 MissPolicy misses_;
 ThermalPolicy thermal_;
 std::uint64_t frameIndex_{};
};
}

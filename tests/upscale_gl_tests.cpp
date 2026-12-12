// Host integration test for the GL upscaler (milestone 1). Compiles the
// production app/src/main/cpp/upscale/gl_upscaler.cpp against the fake GLES
// headers in tests/fake and drives GlUpscaler through the same sequence
// native.cpp uses: initialize, resize, setMode, beginScene, present. The
// stubs below record bindings, viewports and draws, and let each scenario
// inject framebuffer incompleteness, GL errors, shader failures and context
// loss. What this cannot cover: the JNI mode mapping in native.cpp (native.cpp
// is never host-compiled) and the TPU submit/collect path (the backend seam
// has no host-visible setter; NullBackend never submits). Both are recorded
// as device evidence in docs/tpu.md and DECISIONS.md.
#include <GLES3/gl3.h>
#include <cstdlib>
#include <iostream>
#include <string>
#include "app/src/main/cpp/upscale/gl_upscaler.h"

// --- Recording GL stubs (global scope: gl_upscaler.cpp links against them) ---
static GLuint nextName = 1;
static GLuint boundFramebuffer = 0;
static GLuint boundTexture = 0;
static GLuint boundProgram = 0;
static GLuint boundVao = 0;
static GLint viewportX = -1, viewportY = -1, viewportW = -1, viewportH = -1;
static bool depthEnabled = false;
static unsigned depthDiscards = 0;
static GLuint depthDiscardFramebuffer = 0;
static unsigned drawCalls = 0;
static GLuint drawTexture = 0, drawProgram = 0, drawVao = 0;
static bool drawDepthEnabled = true;
static bool framebufferComplete = true;
static bool shaderCompileOk = true;
static bool programLinkOk = true;
static int errorCall = -1, errorCalls = 0;
static unsigned texturesCreated = 0, framebuffersCreated = 0, renderbuffersCreated = 0;
static unsigned textureDeletes = 0, framebufferDeletes = 0, renderbufferDeletes = 0;
static GLuint lastTexture = 0, lastFramebuffer = 0, lastTexStorageW = 0, lastTexStorageH = 0;
static GLenum lastTexStorageFormat = 0;
static GLsizei lastDepthW = 0, lastDepthH = 0;
static GLint lastMinFilter = -1, lastMagFilter = -1, lastWrapS = -1, lastWrapT = -1;

static void resetGl() {
  boundFramebuffer = 0; boundTexture = 0; boundProgram = 0; boundVao = 0;
  viewportX = -1; viewportY = -1; viewportW = -1; viewportH = -1;
  depthEnabled = false; depthDiscards = 0; depthDiscardFramebuffer = 0; drawCalls = 0; drawTexture = 0; drawProgram = 0; drawVao = 0;
  drawDepthEnabled = true; framebufferComplete = true; shaderCompileOk = true;
  programLinkOk = true; errorCall = -1; errorCalls = 0;
  texturesCreated = 0; framebuffersCreated = 0; renderbuffersCreated = 0;
  textureDeletes = 0; framebufferDeletes = 0; renderbufferDeletes = 0;
  lastTexture = 0; lastFramebuffer = 0; lastTexStorageW = 0; lastTexStorageH = 0;
  lastTexStorageFormat = 0; lastDepthW = 0; lastDepthH = 0;
  lastMinFilter = -1; lastMagFilter = -1; lastWrapS = -1; lastWrapT = -1;
}

GLuint glCreateShader(GLenum) { return nextName++; }
void glShaderSource(GLuint, GLsizei, const GLchar *const *, const GLint *) {}
void glCompileShader(GLuint) {}
void glGetShaderiv(GLuint, GLenum pname, GLint *params) {
  if (params != nullptr && pname == GL_COMPILE_STATUS) *params = shaderCompileOk ? 1 : 0;
}
void glGetShaderInfoLog(GLuint, GLsizei bufSize, GLsizei *length, GLchar *infoLog) {
  if (length != nullptr) *length = 0;
  if (bufSize > 0 && infoLog != nullptr) infoLog[0] = '\0';
}
void glDeleteShader(GLuint) {}
GLuint glCreateProgram() { return nextName++; }
void glAttachShader(GLuint, GLuint) {}
void glLinkProgram(GLuint) {}
void glDeleteProgram(GLuint) {}
void glGetProgramiv(GLuint, GLenum pname, GLint *params) {
  if (params != nullptr && pname == GL_LINK_STATUS) *params = programLinkOk ? 1 : 0;
}
void glUseProgram(GLuint program) { boundProgram = program; }
GLint glGetUniformLocation(GLuint, const GLchar *) { return 0; }
void glUniform1i(GLint, GLint) {}
void glGenVertexArrays(GLsizei n, GLuint *arrays) {
  for (GLsizei i = 0; i < n; ++i) arrays[i] = nextName++;
}
void glBindVertexArray(GLuint array) { boundVao = array; }
void glGenTextures(GLsizei n, GLuint *textures) {
  for (GLsizei i = 0; i < n; ++i) { textures[i] = nextName++; lastTexture = textures[i]; }
  texturesCreated += static_cast<unsigned>(n);
}
void glDeleteTextures(GLsizei n, const GLuint *) { textureDeletes += static_cast<unsigned>(n); }
void glBindTexture(GLenum, GLuint texture) { boundTexture = texture; }
void glTexStorage2D(GLenum, GLsizei, GLenum format, GLsizei w, GLsizei h) {
  lastTexStorageFormat = format; lastTexStorageW = static_cast<GLuint>(w); lastTexStorageH = static_cast<GLuint>(h);
}
void glTexParameteri(GLenum, GLenum pname, GLint param) {
  if (pname == GL_TEXTURE_MIN_FILTER) lastMinFilter = param;
  if (pname == GL_TEXTURE_MAG_FILTER) lastMagFilter = param;
  if (pname == GL_TEXTURE_WRAP_S) lastWrapS = param;
  if (pname == GL_TEXTURE_WRAP_T) lastWrapT = param;
}
void glGenRenderbuffers(GLsizei n, GLuint *buffers) {
  for (GLsizei i = 0; i < n; ++i) buffers[i] = nextName++;
  renderbuffersCreated += static_cast<unsigned>(n);
}
void glBindRenderbuffer(GLenum, GLuint) {}
void glRenderbufferStorage(GLenum, GLenum, GLsizei w, GLsizei h) {
  lastDepthW = w; lastDepthH = h;
}
void glDeleteRenderbuffers(GLsizei n, const GLuint *) { renderbufferDeletes += static_cast<unsigned>(n); }
void glGenFramebuffers(GLsizei n, GLuint *framebuffers) {
  for (GLsizei i = 0; i < n; ++i) { framebuffers[i] = nextName++; lastFramebuffer = framebuffers[i]; }
  framebuffersCreated += static_cast<unsigned>(n);
}
void glDeleteFramebuffers(GLsizei n, const GLuint *) { framebufferDeletes += static_cast<unsigned>(n); }
void glBindFramebuffer(GLenum, GLuint framebuffer) { boundFramebuffer = framebuffer; }
void glInvalidateFramebuffer(GLenum, GLsizei n, const GLenum *attachments) {
  for (GLsizei i = 0; i < n; ++i)
    if (attachments[i] == GL_DEPTH_ATTACHMENT) { ++depthDiscards; depthDiscardFramebuffer = boundFramebuffer; }
}
void glFramebufferTexture2D(GLenum, GLenum, GLenum, GLuint, GLint) {}
void glFramebufferRenderbuffer(GLenum, GLenum, GLenum, GLuint) {}
GLenum glCheckFramebufferStatus(GLenum) {
  return framebufferComplete ? GL_FRAMEBUFFER_COMPLETE : GL_FRAMEBUFFER_COMPLETE + 1;
}
GLenum glGetError() {
  ++errorCalls;
  if (errorCalls == errorCall) return 0x0500u; // GL_INVALID_OPERATION, injected once
  return GL_NO_ERROR;
}
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) {
  viewportX = x; viewportY = y; viewportW = w; viewportH = h;
}
void glDisable(GLenum cap) { if (cap == GL_DEPTH_TEST) depthEnabled = false; }
void glEnable(GLenum cap) { if (cap == GL_DEPTH_TEST) depthEnabled = true; }
void glActiveTexture(GLenum) {}
void glDrawArrays(GLenum, GLint, GLsizei) {
  ++drawCalls; drawTexture = boundTexture; drawProgram = boundProgram; drawVao = boundVao;
  drawDepthEnabled = depthEnabled;
}

namespace {
long checks = 0;
void require(bool v, const char *what) {
  ++checks;
  if (!v) { std::cerr << "upscale gl assertion failed: " << what << "\n"; std::exit(1); }
}
using namespace ramen::upscale;
} // namespace

int main() {
  // --- A fresh upscaler, before any GL context exists ---
  {
    resetGl();
    GlUpscaler up;
    require(up.mode() == Mode::Off, "a fresh upscaler starts off");
    require(up.bypassed(), "a fresh upscaler is bypassed");
    require(up.internal() == Size{0, 0}, "a fresh upscaler has no internal size");
    require(up.text() == "UPSCALE off | internal 0x0 -> 0x0 | bypassed | model none | misses 0 cooldowns 0 | thermal nominal",
            "the HUD line reports the uninitialised state");
    up.beginScene();
    require(boundFramebuffer == 0u, "beginScene before initialise binds the default framebuffer");
    require(viewportW == -1, "beginScene before initialise sets no viewport without a surface");
    up.present();
    require(drawCalls == 0u, "present before initialise draws nothing");
  }

  // --- Initialise + Off mode: byte-for-byte the old direct path ---
  GlUpscaler up;
  resetGl();
  require(up.initialize(), "initialise succeeds");
  require(texturesCreated == 0u && framebuffersCreated == 0u, "initialise alone allocates no scene target");
  up.resize({2243, 1080});
  require(up.bypassed(), "Off mode stays bypassed after resize");
  require(up.internal() == Size{2243, 1080}, "Off mode renders at surface size");
  require(texturesCreated == 0u, "Off mode allocates no scene target");
  up.beginScene();
  require(boundFramebuffer == 0u && viewportW == 2243 && viewportH == 1080, "Off beginScene binds the default framebuffer at surface size");
  up.present();
  require(drawCalls == 0u, "Off present draws nothing");
  require(depthDiscards == 0u, "Off present leaves the window depth alone");

  // --- GPU mode: scene target, present pass, exact HUD line ---
  resetGl();
  up.setMode(Mode::GpuOnly);
  require(!up.bypassed(), "GPU mode activates the scene target");
  require(up.internal() == Size{1122, 540}, "GPU mode halves the 2243x1080 surface, rounding up");
  require(texturesCreated == 1u && framebuffersCreated == 1u && renderbuffersCreated == 1u, "GPU mode allocates one colour texture, depth buffer and framebuffer");
  require(lastTexStorageFormat == GL_RGBA8 && lastTexStorageW == 1122u && lastTexStorageH == 540u, "the colour texture is RGBA8 at the internal size");
  require(lastDepthW == 1122 && lastDepthH == 540, "the depth buffer matches the internal size");
  require(lastMinFilter == static_cast<GLint>(GL_LINEAR) && lastMagFilter == static_cast<GLint>(GL_LINEAR), "the colour texture filters bilinear");
  require(lastWrapS == static_cast<GLint>(GL_CLAMP_TO_EDGE) && lastWrapT == static_cast<GLint>(GL_CLAMP_TO_EDGE), "the colour texture clamps to the edge");
  const GLuint sceneFbo = lastFramebuffer, sceneTexture = lastTexture;
  require(sceneFbo != 0u && sceneTexture != 0u, "the scene target has real GL names");
  up.beginScene();
  require(boundFramebuffer == sceneFbo, "beginScene binds the scene target");
  require(viewportX == 0 && viewportY == 0 && viewportW == 1122 && viewportH == 540, "beginScene sets the viewport to the internal size");
  up.present();
  require(drawCalls == 1u, "present draws exactly one full-screen triangle");
  require(depthDiscards == 1u && depthDiscardFramebuffer == sceneFbo, "present discards the scene depth while the scene target is still bound");
  require(boundFramebuffer == 0u, "present returns to the default framebuffer");
  require(viewportW == 2243 && viewportH == 1080, "present restores the surface viewport");
  require(drawTexture == sceneTexture, "present samples the scene colour texture");
  require(drawProgram != 0u && drawVao != 0u, "present draws with its own program and VAO");
  require(!drawDepthEnabled, "present draws with the depth test disabled");
  require(depthEnabled, "present re-enables the depth test afterwards");
  require(boundTexture == 0u && boundVao == 0u, "present unbinds the texture and VAO afterwards");
  require(up.text() == "UPSCALE gpu | internal 1122x540 -> 2243x1080 | active | model none | misses 0 cooldowns 0 | thermal nominal",
            "the HUD line reports GPU mode exactly");

  // --- A second frame reuses the target ---
  resetGl();
  up.beginScene();
  up.present();
  require(drawCalls == 1u && texturesCreated == 0u, "a steady frame reallocates nothing");
  require(depthDiscards == 1u, "every steady frame discards the scene depth once");
  require(boundFramebuffer == 0u, "the second present still ends on the default framebuffer");

  // --- GPU+model with the null backend behaves as native resolution ---
  resetGl();
  up.setMode(Mode::GpuPlusModel);
  require(up.bypassed(), "model mode without a backend is bypassed");
  require(up.internal() == Size{2243, 1080}, "model mode without a backend renders at surface size");
  require(textureDeletes == 1u && framebufferDeletes == 1u && renderbufferDeletes == 1u, "leaving GPU mode destroys the scene target");
  up.beginScene();
  require(boundFramebuffer == 0u && viewportW == 2243, "model-mode beginScene draws straight to the surface");
  for (int i = 0; i < 10; ++i) up.present();
  require(drawCalls == 0u, "model-mode present draws nothing with the null backend");
  require(up.text() == "UPSCALE gpu+model | internal 2243x1080 -> 2243x1080 | bypassed | model none | misses 0 cooldowns 0 | thermal nominal",
            "the HUD line reports model mode with no misses recorded");

  // --- Odd and degenerate surfaces ---
  up.setMode(Mode::GpuOnly);
  up.resize({1345, 2993});
  require(up.internal() == Size{673, 1497}, "odd surfaces round the internal size up");
  require(!up.bypassed(), "an odd surface still activates");
  up.resize({0, 0});
  require(up.bypassed(), "a zero-size surface bypasses");
  require(up.internal() == Size{1, 1}, "a degenerate surface never yields a zero internal size");
  up.beginScene();
  require(boundFramebuffer == 0u, "a degenerate surface binds the default framebuffer");
  up.resize({2243, 1080});
  require(!up.bypassed() && up.internal() == Size{1122, 540}, "a valid resize reactivates the target");

  // --- Framebuffer failure falls back to native resolution, then recovers ---
  resetGl();
  framebufferComplete = false;
  up.resize({800, 600});
  require(up.bypassed(), "an incomplete framebuffer bypasses");
  require(up.internal() == Size{800, 600}, "an incomplete framebuffer renders at surface size");
  up.beginScene();
  require(boundFramebuffer == 0u, "a failed target draws straight to the surface");
  up.present();
  require(drawCalls == 0u, "a failed target presents nothing");
  require(depthDiscards == 0u, "a failed target discards nothing");
  framebufferComplete = true;
  up.resize({800, 600});
  require(!up.bypassed() && up.internal() == Size{400, 300}, "the next resize retries the target");

  // --- A GL error during allocation falls back the same way ---
  resetGl();
  errorCalls = 0; errorCall = 2; // the post-allocation glGetError in rebuild()
  up.resize({800, 600});
  require(up.bypassed(), "a GL error during allocation bypasses");
  errorCall = -1;
  up.resize({800, 600});
  require(!up.bypassed(), "the next resize retries after a GL error");

  // --- Context loss: initialise rebuilds everything, the mode survives ---
  up.beginScene();
  const GLuint beforeFbo = boundFramebuffer;
  require(beforeFbo != 0u, "the scene target is bound before context loss");
  const unsigned deletesBefore = textureDeletes + framebufferDeletes + renderbufferDeletes;
  const unsigned createsBefore = texturesCreated + framebuffersCreated + renderbuffersCreated;
  const unsigned drawsBefore = drawCalls;
  require(up.initialize(), "re-initialise after context loss succeeds");
  require(up.mode() == Mode::GpuOnly, "the mode survives context loss");
  require(!up.bypassed() && up.internal() == Size{400, 300}, "re-initialise rebuilds the target for the kept mode");
  require(textureDeletes + framebufferDeletes + renderbufferDeletes == deletesBefore, "re-initialise never deletes the dead context's names");
  require(texturesCreated + framebuffersCreated + renderbuffersCreated == createsBefore + 3u, "re-initialise allocates a fresh target");
  up.beginScene();
  require(boundFramebuffer != 0u && boundFramebuffer != beforeFbo, "re-initialise binds a fresh scene target");
  up.present();
  require(drawCalls == drawsBefore + 1u, "rendering resumes after context loss");

  // --- Setting the same mode reallocates nothing ---
  resetGl();
  up.setMode(Mode::GpuOnly);
  require(texturesCreated == 0u && framebuffersCreated == 0u, "re-setting the current mode is a no-op");

  // --- Thermal samples reach the HUD line; critical never raises the resolution ---
  up.setThermal({4, -1.f});
  require(up.text().find("thermal critical") != std::string::npos, "a critical sample raises the tier at once");
  require(up.internal() == Size{400, 300}, "critical keeps the reduced internal resolution");
  up.setThermal({0, -1.f});
  up.setThermal({0, -1.f});
  require(up.text().find("thermal critical") != std::string::npos, "cooler readings must hold before the tier falls");
  up.setThermal({0, -1.f});
  require(up.text().find("thermal hot") != std::string::npos, "the tier falls one step at a time");
  up.setThermal({99, -1.f});
  require(up.text().find("thermal hot") != std::string::npos, "an out-of-range status is ignored");
  up.setThermal({0, 5.f});
  require(up.text().find("thermal hot") != std::string::npos, "headroom alone never yields critical");
  require(up.text().find("thermal nominal") == std::string::npos, "the tier only falls after the hold");

  // --- Shader and program failure: initialise fails cleanly and retries ---
  {
    resetGl();
    shaderCompileOk = false;
    GlUpscaler broken;
    require(!broken.initialize(), "a shader compile failure fails initialise");
    require(broken.bypassed(), "a failed initialise stays bypassed");
    shaderCompileOk = true;
    require(broken.initialize(), "initialise succeeds once the shader compiles");
    broken.resize({640, 480});
    require(broken.bypassed(), "a recovered upscaler still starts in Off mode");
  }
  {
    resetGl();
    programLinkOk = false;
    GlUpscaler broken;
    require(!broken.initialize(), "a program link failure fails initialise");
    programLinkOk = true;
    require(broken.initialize(), "initialise succeeds once the program links");
  }

  std::cout << "upscale gl tests passed: " << checks << " checks\n";
  return 0;
}

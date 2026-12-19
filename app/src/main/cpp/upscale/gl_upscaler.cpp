#include "gl_upscaler.h"
#include <android/log.h>
namespace ramen::upscale {
namespace {
constexpr const char* kTag="RamenTime";
// One full-screen triangle from gl_VertexID; no vertex buffer.
constexpr const char* kVertex="#version 300 es\nout highp vec2 uv; void main(){ vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); uv=p; gl_Position=vec4(p*2.0-1.0,0.0,1.0); }";
// The base upscale is the texture's own GL_LINEAR / GL_CLAMP_TO_EDGE filter,
// which is what gameplay/upscale/base_filter.h defines.
constexpr const char* kFragment="#version 300 es\nprecision mediump float; uniform sampler2D scene; in highp vec2 uv; out vec4 color; void main(){ color=vec4(texture(scene,uv).rgb,1.0); }";
GLuint compile(GLenum type,const char* source) {
 const GLuint s=glCreateShader(type); glShaderSource(s,1,&source,nullptr); glCompileShader(s);
 GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok) { char message[512]{}; glGetShaderInfoLog(s,sizeof(message),nullptr,message); __android_log_print(ANDROID_LOG_ERROR,kTag,"upscale shader: %s",message); glDeleteShader(s); return 0; }
 return s;
}
const char* modeName(Mode mode) {
 switch(mode) { case Mode::GpuOnly: return "gpu"; case Mode::GpuPlusModel: return "gpu+model"; case Mode::Off: break; }
 return "off";
}
}
bool GlUpscaler::initialize() {
 // The previous context's objects died with it: forget the names, do not delete them.
 framebuffer_=colour_=depth_=program_=vao_=0; bypassed_=true; initialized_=false;
 const GLuint v=compile(GL_VERTEX_SHADER,kVertex),f=compile(GL_FRAGMENT_SHADER,kFragment);
 if(!v || !f) { if(v) glDeleteShader(v); if(f) glDeleteShader(f); return false; }
 program_=glCreateProgram(); glAttachShader(program_,v); glAttachShader(program_,f); glLinkProgram(program_); glDeleteShader(v); glDeleteShader(f);
 GLint ok=0; glGetProgramiv(program_,GL_LINK_STATUS,&ok);
 if(!ok) { __android_log_print(ANDROID_LOG_ERROR,kTag,"upscale program failed to link"); glDeleteProgram(program_); program_=0; return false; }
 glUseProgram(program_); glUniform1i(glGetUniformLocation(program_,"scene"),0); glUseProgram(0);
 glGenVertexArrays(1,&vao_);
 initialized_=true;
 rebuild();
 return true;
}
void GlUpscaler::resize(Size surface) { surface_=surface; rebuild(); }
void GlUpscaler::setMode(Mode mode) {
 if(mode==mode_) return;
 mode_=mode; misses_.reset(); rebuild();
}
void GlUpscaler::destroyTarget() {
 if(framebuffer_) glDeleteFramebuffers(1,&framebuffer_);
 if(colour_) glDeleteTextures(1,&colour_);
 if(depth_) glDeleteRenderbuffers(1,&depth_);
 framebuffer_=colour_=depth_=0;
}
void GlUpscaler::rebuild() {
 if(!initialized_) return;
 destroyTarget();
 bypassed_=true;
 const auto models=backend_->models();
 // Depth exists only as a renderbuffer, not a texture a model could read, so only colour counts as filled.
 model_=selectModel(models,surface_,slotBit(Slot::Colour));
 const Manifest* matched=model_>=0?&models[static_cast<std::size_t>(model_)]:nullptr;
 // Thermal state deliberately does not enter here: a hot device keeps the
 // reduced internal resolution and only loses the model.
 internal_=internalSize(mode_,surface_,matched,backend_->ready());
 if(surface_.width<1 || surface_.height<1 || internal_.width<1 || internal_.height<1 || internal_==surface_) return;
 while(glGetError()!=GL_NO_ERROR) {}
 glGenTextures(1,&colour_); glBindTexture(GL_TEXTURE_2D,colour_);
 glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,internal_.width,internal_.height);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glBindTexture(GL_TEXTURE_2D,0);
 glGenRenderbuffers(1,&depth_); glBindRenderbuffer(GL_RENDERBUFFER,depth_);
 glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,internal_.width,internal_.height);
 glBindRenderbuffer(GL_RENDERBUFFER,0);
 glGenFramebuffers(1,&framebuffer_); glBindFramebuffer(GL_FRAMEBUFFER,framebuffer_);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,colour_,0);
 glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth_);
 const GLenum status=glCheckFramebufferStatus(GL_FRAMEBUFFER);
 glBindFramebuffer(GL_FRAMEBUFFER,0);
 const GLenum error=glGetError();
 if(status!=GL_FRAMEBUFFER_COMPLETE || error!=GL_NO_ERROR) {
  // Logged once per rebuild; the game keeps rendering at native resolution.
  __android_log_print(ANDROID_LOG_ERROR,kTag,"upscale target %dx%d unavailable (status 0x%x, error 0x%x); rendering at native resolution",internal_.width,internal_.height,status,error);
  destroyTarget(); internal_=surface_; return;
 }
 bypassed_=false;
}
void GlUpscaler::beginScene() {
 if(bypassed_) {
  glBindFramebuffer(GL_FRAMEBUFFER,0);
  if(surface_.width>0 && surface_.height>0) glViewport(0,0,surface_.width,surface_.height);
  return;
 }
 glBindFramebuffer(GL_FRAMEBUFFER,framebuffer_); glViewport(0,0,internal_.width,internal_.height);
}
void GlUpscaler::present() {
 ++frameIndex_;
 FrameResult result=FrameResult::NotAttempted;
 if(!bypassed_ && mode_==Mode::GpuPlusModel && model_>=0 && backend_->ready() && misses_.modelEnabled() && thermal_.modelAllowed()) {
  FrameBundle bundle;
  bundle.filled=slotBit(Slot::Colour);
  bundle.textures[static_cast<std::size_t>(Slot::Colour)]=colour_;
  bundle.frameIndex=frameIndex_; bundle.internal=internal_; bundle.output=surface_;
  backend_->submit(bundle,model_);
  std::uint32_t correction=0;
  // Compositing the correction is the TPU milestone's work; here only the outcome is recorded.
  result=backend_->collect(frameIndex_,correction)?FrameResult::Hit:FrameResult::Miss;
 }
 misses_.frame(result);
 if(bypassed_) return;
 // Nothing reads the scene depth after this point, and the next frame clears
 // it, so tell the tile-based GPU not to write it back to memory (the same
 // discard the D10 path in native.cpp already makes before its blit).
 const GLenum discardDepth=GL_DEPTH_ATTACHMENT; glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&discardDepth);
 glBindFramebuffer(GL_FRAMEBUFFER,0); glViewport(0,0,surface_.width,surface_.height);
 glDisable(GL_DEPTH_TEST);
 glUseProgram(program_); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,colour_);
 glBindVertexArray(vao_); glDrawArrays(GL_TRIANGLES,0,3);
 glBindVertexArray(0); glBindTexture(GL_TEXTURE_2D,0);
 glEnable(GL_DEPTH_TEST);
}
std::string GlUpscaler::text() const {
 std::string out="UPSCALE "; out+=modeName(mode_);
 out+=" | internal "+std::to_string(internal_.width)+"x"+std::to_string(internal_.height)+" -> "+std::to_string(surface_.width)+"x"+std::to_string(surface_.height);
 out+=bypassed_?" | bypassed":" | active";
 out+=" | model ";
 const auto models=backend_->models();
 out+=model_>=0 && static_cast<std::size_t>(model_)<models.size()?models[static_cast<std::size_t>(model_)].name:std::string("none");
 out+=" | misses "+std::to_string(misses_.misses())+" cooldowns "+std::to_string(misses_.cooldowns());
 out+=" | thermal "; out+=thermalTierName(thermal_.tier());
 return out;
}
}

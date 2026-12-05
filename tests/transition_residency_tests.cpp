// Transition residency (fix batch 0606, loading): the prefetch
// decision logic, arrival stub simulation, chunk arithmetic, and
// the GpuScene chunked-upload accounting behind near-seamless
// area transitions. The GL side runs the REAL GpuScene against
// recording stubs (the mathadv_baseline precedent): counts and
// bytes are asserted, no GPU time is measured or claimed. The
// Southbridge classification pin rides here too: the scene holds
// no plaza-spanning ground stripe, so the 0606 horizontal tone
// boundary stays the generic wet-overlay edge, not geometry.
#include <GLES3/gl3.h>
#include <android/log.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// ---- recording GL stubs. Defined BEFORE gl_stats.h: its trailing #defines
// rename glDrawArrays etc. to counted wrappers, so definitions must precede
// that include. The counted wrappers call ::gl* and land here. Uniform and
// vertex-attrib calls are NOT counted by glStats, so the stub log is the
// source of truth for per-draw uniform/attrib churn. ----
namespace rec {
struct Counters {
  unsigned long long draws{}, drawVerts{}, instancedDraws{}, instancedVerts{}, instancedCount{};
  unsigned long long elemDraws{}, elemInstances{};
  unsigned long long bufferDataCalls{}, bufferDataBytes{}, bufferSubDataCalls{}, bufferSubDataBytes{};
  unsigned long long streamSubDataCalls{}, streamSubDataBytes{};
  unsigned long long useProgram{}, bindVao{}, bindBuffer{}, bindTexture{}, bindFramebuffer{};
  unsigned long long uniform1f{}, uniform1i{}, uniform2f{}, uniform3f{}, uniform4f{}, uniformMatrix{};
  unsigned long long attribPointer{}, enableAttrib{}, attribDivisor{};
  unsigned long long activeTexture{}, blendFunc{}, depthMask{}, enableCalls{}, disableCalls{};
  unsigned long long legacyDraws{};
  std::uint64_t uploadHash{1469598103934665603ull};
  bool operator==(const Counters& o) const {
    return draws == o.draws && drawVerts == o.drawVerts && instancedDraws == o.instancedDraws &&
        instancedVerts == o.instancedVerts && instancedCount == o.instancedCount &&
        elemDraws == o.elemDraws && elemInstances == o.elemInstances &&
        bufferDataCalls == o.bufferDataCalls && bufferDataBytes == o.bufferDataBytes &&
        bufferSubDataCalls == o.bufferSubDataCalls && bufferSubDataBytes == o.bufferSubDataBytes &&
        streamSubDataCalls == o.streamSubDataCalls && streamSubDataBytes == o.streamSubDataBytes &&
        useProgram == o.useProgram && bindVao == o.bindVao && bindBuffer == o.bindBuffer &&
        bindTexture == o.bindTexture && bindFramebuffer == o.bindFramebuffer &&
        uniform1f == o.uniform1f && uniform1i == o.uniform1i && uniform2f == o.uniform2f &&
        uniform3f == o.uniform3f && uniform4f == o.uniform4f && uniformMatrix == o.uniformMatrix &&
        attribPointer == o.attribPointer && enableAttrib == o.enableAttrib &&
        attribDivisor == o.attribDivisor && activeTexture == o.activeTexture &&
        blendFunc == o.blendFunc && depthMask == o.depthMask && enableCalls == o.enableCalls &&
        disableCalls == o.disableCalls && legacyDraws == o.legacyDraws && uploadHash == o.uploadHash;
  }
};
Counters total;
unsigned nextId = 1;
unsigned boundBuffer = 0;
unsigned streamIds[3] = {0, 0, 0};
void hashBytes(const void* data, std::size_t n) {
  const auto* p = static_cast<const unsigned char*>(data);
  for (std::size_t i = 0; i < n; i++) {
    total.uploadHash ^= p[i];
    total.uploadHash *= 1099511628211ull;
  }
}
bool isStreamBuffer(unsigned id) { return id == streamIds[0] || id == streamIds[1] || id == streamIds[2]; }
void clear() { total = Counters{}; }
}  // namespace rec

static FakeSync syncPool[64];
static unsigned syncAt = 0;
static unsigned uniformLocNext = 100;
static unsigned programNext = 500;

void glGenBuffers(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenVertexArrays(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenTextures(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenFramebuffers(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenRenderbuffers(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glDeleteTextures(GLsizei, const GLuint*) {}
void glDeleteFramebuffers(GLsizei, const GLuint*) {}
void glDeleteRenderbuffers(GLsizei, const GLuint*) {}
void glBindBuffer(GLenum, GLuint b) {
  rec::boundBuffer = b;
  ++rec::total.bindBuffer;
}
void glBindVertexArray(GLuint) { ++rec::total.bindVao; }
void glBindTexture(GLenum, GLuint) { ++rec::total.bindTexture; }
void glBindFramebuffer(GLenum, GLuint) { ++rec::total.bindFramebuffer; }
void glBindRenderbuffer(GLenum, GLuint) {}
void glBufferData(GLenum, GLsizeiptr size, const void* data, GLenum) {
  ++rec::total.bufferDataCalls;
  rec::total.bufferDataBytes += static_cast<unsigned long long>(size);
  if (data != nullptr) rec::hashBytes(data, static_cast<std::size_t>(size));
}
void glBufferSubData(GLenum, GLintptr, GLsizeiptr size, const void* data) {
  ++rec::total.bufferSubDataCalls;
  rec::total.bufferSubDataBytes += static_cast<unsigned long long>(size);
  if (rec::isStreamBuffer(rec::boundBuffer)) {
    ++rec::total.streamSubDataCalls;
    rec::total.streamSubDataBytes += static_cast<unsigned long long>(size);
  }
  if (data != nullptr) rec::hashBytes(data, static_cast<std::size_t>(size));
}
GLenum glClientWaitSync(GLsync, GLbitfield, GLuint64) { return GL_ALREADY_SIGNALED; }
void glDeleteSync(GLsync) {}
GLsync glFenceSync(GLenum, GLbitfield) { return &syncPool[syncAt++ % 64]; }
void glDrawArrays(GLenum, GLint, GLsizei count) {
  ++rec::total.draws;
  rec::total.drawVerts += static_cast<unsigned long long>(count);
}
void glDrawArraysInstanced(GLenum, GLint, GLsizei count, GLsizei instances) {
  ++rec::total.instancedDraws;
  rec::total.instancedVerts += static_cast<unsigned long long>(count);
  rec::total.instancedCount += static_cast<unsigned long long>(instances);
}
void glDrawElementsInstanced(GLenum, GLsizei, GLenum, const void*, GLsizei instances) {
  ++rec::total.elemDraws;
  rec::total.elemInstances += static_cast<unsigned long long>(instances);
}
void glUseProgram(GLuint) { ++rec::total.useProgram; }
void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) {
  ++rec::total.attribPointer;
}
void glEnableVertexAttribArray(GLuint) { ++rec::total.enableAttrib; }
void glDisableVertexAttribArray(GLuint) {}
void glVertexAttribDivisor(GLuint, GLuint) { ++rec::total.attribDivisor; }
GLenum glGetError() { return GL_NO_ERROR; }
void glUniform1f(GLint, GLfloat) { ++rec::total.uniform1f; }
void glUniform1i(GLint, GLint) { ++rec::total.uniform1i; }
void glUniform2f(GLint, GLfloat, GLfloat) { ++rec::total.uniform2f; }
void glUniform3f(GLint, GLfloat, GLfloat, GLfloat) { ++rec::total.uniform3f; }
void glUniform4f(GLint, GLfloat, GLfloat, GLfloat, GLfloat) { ++rec::total.uniform4f; }
void glUniformMatrix4fv(GLint, GLsizei, GLboolean, const GLfloat*) { ++rec::total.uniformMatrix; }
GLint glGetUniformLocation(GLuint, const GLchar*) { return static_cast<GLint>(uniformLocNext++); }
void glActiveTexture(GLenum) { ++rec::total.activeTexture; }
void glTexParameteri(GLenum, GLenum, GLint) {}
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*) {}
void glGenerateMipmap(GLenum) {}
void glFramebufferTexture2D(GLenum, GLenum, GLenum, GLuint, GLint) {}
void glDrawBuffers(GLsizei, const GLenum*) {}
void glReadBuffer(GLenum) {}
GLenum glCheckFramebufferStatus(GLenum) { return GL_FRAMEBUFFER_COMPLETE; }
void glGetIntegerv(GLenum, GLint* v) { *v = 0; }
GLboolean glIsEnabled(GLenum) { return GL_TRUE; }
void glViewport(GLint, GLint, GLsizei, GLsizei) {}
void glDisable(GLenum) { ++rec::total.disableCalls; }
void glEnable(GLenum) { ++rec::total.enableCalls; }
void glDepthMask(GLboolean) { ++rec::total.depthMask; }
void glColorMask(GLboolean, GLboolean, GLboolean, GLboolean) {}
void glDeleteBuffers(GLsizei, const GLuint*) {}
void glBlendFunc(GLenum, GLenum) { ++rec::total.blendFunc; }
void glFinish() {}
GLuint glCreateProgram() { return programNext++; }
void glAttachShader(GLuint, GLuint) {}
void glLinkProgram(GLuint) {}
void glDeleteShader(GLuint) {}
void glDeleteProgram(GLuint) {}
void glGetProgramiv(GLuint, GLenum, GLint* v) { *v = 1; }
void glGetProgramInfoLog(GLuint, GLsizei, GLsizei*, GLchar*) {}
GLuint glCreateShader(GLenum) { return programNext++; }
void glShaderSource(GLuint, GLsizei, const GLchar* const*, const GLint*) {}
void glCompileShader(GLuint) {}
void glGetShaderiv(GLuint, GLenum, GLint* v) { *v = 1; }
void glGetShaderInfoLog(GLuint, GLsizei, GLsizei*, GLchar*) {}
void glTexStorage2D(GLenum, GLsizei, GLenum, GLsizei, GLsizei) {}
void glRenderbufferStorage(GLenum, GLenum, GLsizei, GLsizei) {}
void glFramebufferRenderbuffer(GLenum, GLenum, GLenum, GLuint) {}


// ---- renderer headers under test ----
#include "app/src/main/cpp/gl_stats.h"
#include "app/src/main/cpp/gfx.h"

// ---- gameplay headers under test ----
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/transition_residency.h"

namespace {
using namespace ramen;
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }

Model boxModel(int verts) {
 Model m;
 ModelPart part;
 part.mesh.vertices.assign(static_cast<std::size_t>(verts),MeshVertex{});
 m.parts.push_back(part);
 return m;
}
int modelVerts(const Model& m) {
 int n=0;
 for(const auto& part:m.parts) n+=static_cast<int>(part.mesh.vertices.size());
 return n;
}
} // namespace

int main() {
 // --- Chunk arithmetic: the upload bound is exact. ---
 require(prefetchChunkCount(10104,kTransitionPrefetchChunkVerts)==4,"Canal covers in 4 chunks");
 require(prefetchChunkSize(10104,0,kTransitionPrefetchChunkVerts)==3072,"chunk 0 is full");
 require(prefetchChunkSize(10104,3,kTransitionPrefetchChunkVerts)==888,"the last chunk is the remainder");
 require(prefetchChunkCount(0,kTransitionPrefetchChunkVerts)==0,"an empty model needs no chunks");
 require(kTransitionPrefetchChunkVerts*60==184320,"one chunk is 184320 bytes at 60 bytes per vertex");

 // --- Prefetch decision: gates, guards, doors. ---
 {
  DistrictWorld w; w.enter(1);
  BossProgress fresh;
  w.walkers[0]={-4.f,0.f}; // 2.0 from the Market west gate (-6,0 after batch 5; approach radius covers either)
  auto target=transitionPrefetchTarget(w,1,fresh);
  require(target.area==AreaId::PortlandStreet && target.side==-1,"the west gate approach targets Portland Street");
  w.walkers[0]={4.f,0.f}; // Market east is origin-unguarded; Canal is a pocket after entry, but the crossing itself can happen.
  target=transitionPrefetchTarget(w,1,fresh);
  require(target.area==AreaId::Canal && target.side==1,"an origin-unguarded gate into a pocket still prefetches");
  w.area=AreaId::Canal; w.walkers[0]={4.f,0.f}; // Canal east gate is guarded by the Kettle Warden
  target=transitionPrefetchTarget(w,1,fresh);
  require(target.area==AreaId::Count,"a guarded gate yields no prefetch target");
  w.area=AreaId::PortlandStreet; w.walkers[0]={0.f,7.f};
  target=transitionPrefetchTarget(w,1,fresh);
  require(target.area==AreaId::SouthbridgeStreet && target.side==-2,"the south gate approach targets Southbridge Street");
  w.walkers[0]={2.f,-8.f};
  target=transitionPrefetchTarget(w,1,fresh);
  require(target.area==AreaId::TechnocopiaLobby && target.side==0,"the entrance approach targets the lobby");
  w.area=AreaId::TechnocopiaLobby; w.walkers[0]={3.f,0.f};
  target=transitionPrefetchTarget(w,1,fresh);
  require(target.area==AreaId::TechnocopiaResearch,"the elevator approach targets the research floor");
  w.walkers[0]={-3.f,0.f};
  target=transitionPrefetchTarget(w,1,fresh);
  require(target.area==AreaId::PortlandStreet,"the exit approach targets Portland Street");
  w.area=AreaId::Market; w.walkers[0]={0.f,0.f};
  target=transitionPrefetchTarget(w,1,fresh);
  require(target.area==AreaId::Count,"no approach, no target");
 }

 // --- Arrival stub simulation matches the real arrival step. ---
 {
  const auto split=splitForCutaway(buildPortlandSceneModel());
  CutawayState state; state.reset(split.groups.size());
  const auto simulated=arrivalStubbed(split,state,-1,kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)],1);
  const auto formation=DistrictWorld::arrivalFormation(-1,kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)]);
  std::array<float,12> xs{},zs{}; std::array<bool,12> present{};
  for(unsigned i=0;i<12;i++) { xs[i]=formation[i].x; zs[i]=formation[i].z; present[i]=i==0; }
  CutawayState real; real.reset(split.groups.size());
  real.step(split.groups,xs.data(),zs.data(),present.data(),12);
  require(stubMask(simulated)==stubMask(real.stubbed),"the simulated arrival mask equals the real arrival mask");
 }

 // --- GpuScene chunked prefetch accounting. ---
 {
  auto gpuHeap=std::make_unique<GpuScene>(); GpuScene& gpu=*gpuHeap;
  const unsigned slot=districtCacheIndex(static_cast<unsigned>(AreaId::Canal));
  const Model canal=boxModel(10104);
  rec::clear();
  int calls=0;
  while(!gpu.cachedPrefetch(canal,slot,7,kTransitionPrefetchChunkVerts)) {
   calls++;
   require(calls<=4,"prefetch completes within the chunk plan");
   require(rec::total.bufferSubDataBytes<=static_cast<unsigned long long>(calls)*184320ull,"subdata bytes stay within the per-frame chunk bound");
  }
  require(rec::total.bufferSubDataBytes==10104ull*32ull,"prefetch uploads the whole model exactly once"); // CompactLitVertex stride
  require(gpu.cacheCurrent(slot,7),"the slot holds the prefetched revision");
  const auto dataCalls=rec::total.bufferDataCalls;
  const auto subBytes=rec::total.bufferSubDataBytes;
  gpu.cached(canal,slot,7,0.f,0.f);
  require(rec::total.bufferDataCalls==dataCalls && rec::total.bufferSubDataBytes==subBytes,"a prefetched crossing uploads nothing");
  // An immediate upload supersedes a pending prefetch.
  const Model other=boxModel(6000);
  require(!gpu.cachedPrefetch(other,slot,8,kTransitionPrefetchChunkVerts),"the first chunk of a new revision is partial");
  gpu.cached(other,slot,9,0.f,0.f);
  require(gpu.cacheCurrent(slot,9),"the immediate upload lands its revision");
  require(gpu.cachedPrefetch(other,slot,8,kTransitionPrefetchChunkVerts)==false,"a stale pending revision never swaps over the immediate upload");
  require(gpu.cacheCurrent(slot,9),"the slot still holds the immediate revision");
 }

 // --- Dry hall prefetch completes and hall() then uploads nothing. ---
 {
  auto gpuHeap=std::make_unique<GpuScene>(); GpuScene& gpu=*gpuHeap;
  gpu.hallVao=52; gpu.hallVbo=53;
  const Model hall=boxModel(9000);
  rec::clear();
  int calls=0;
  while(!gpu.prefetchHall(hall,kTransitionPrefetchChunkVerts)) { calls++; require(calls<=3,"hall prefetch completes within the chunk plan"); }
  require(gpu.hallCount==9000,"the hall swap lands the full count");
  const auto dataCalls=rec::total.bufferDataCalls;
  gpu.hall(hall);
  require(rec::total.bufferDataCalls==dataCalls,"hall() after prefetch uploads nothing");
 }

 // --- Southbridge classification pin: no plaza ground stripe. ---
 {
  const Model scene=buildSouthbridgeScene();
  bool stripe=false;
  for(const auto& part:scene.parts) {
   float minX=1e9f,maxX=-1e9f,minY=1e9f,maxY=-1e9f,minZ=1e9f,maxZ=-1e9f;
   for(const auto& v:part.mesh.vertices) {
    minX=std::min(minX,v.x); maxX=std::max(maxX,v.x);
    minY=std::min(minY,v.y); maxY=std::max(maxY,v.y);
    minZ=std::min(minZ,v.z); maxZ=std::max(maxZ,v.z);
   }
   const float cz=(minZ+maxZ)*0.5f;
   if(maxY<0.05f && cz>-9.f && cz<9.f && (maxX-minX)>2.f) stripe=true;
  }
  require(!stripe,"the Southbridge scene holds no plaza-spanning ground stripe");
  require(modelVerts(scene)>0,"the Southbridge scene builds geometry");
 }

 std::cout<<"transition_residency: "<<checks<<" checks passed\n";
 return 0;
}

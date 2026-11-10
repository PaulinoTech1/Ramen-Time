#pragma once
#include <GLES3/gl3.h>
#include <android/log.h>
#include <array>
#include <limits>
#include <string>
#include "gameplay/visuals.h"
#include "stream.h"
#include "gameplay/actor_pose.h"
#include "gameplay/camera.h"
#include "gameplay/egg_scatter.h"
namespace ramen {
// ES 3.0 core only. No compute/NN dependency, shadow map or screen-space pass.
struct GpuScene {
 static constexpr std::size_t capacity=8190; // whole triangles, ~320 KiB
 VertexStream* stream{};bool residentActors{};
 GLuint lit{},eggs{},vao{},vbo{},hallVao{},hallVbo{},eggVao{},eggMeshVbo{},eggInstances{};
 struct Locations { GLint cam,projection,indoor,shadow,actor,facing; };
 Locations locations[2]{};
 GLsizei hallCount{},eggCount{};
 float lastEggProgress=std::numeric_limits<float>::quiet_NaN();
 std::array<LitVertex,capacity> scratch{};
 std::size_t draws{},uploadBytes{};
 struct StaticSlot {GLuint vao{},vbo{};GLsizei count{};unsigned long long revision{};bool valid{},queued{};};
 std::array<StaticSlot,6> caches{};bool eggQueued{};
 void beginFrame() {for(auto& cache:caches) cache.queued=false;eggQueued=false;}
 CameraFrame camera{}; float aspect{1},halfHeight{6.4f}; bool indoor{};
 using Compiler=GLuint(*)(GLenum,const char*);
 static void attributes() {
  for(GLuint i=0;i<4;i++) {
   glVertexAttribPointer(i,i==3?1:3,GL_FLOAT,GL_FALSE,sizeof(LitVertex),reinterpret_cast<const void*>((i==3?9:i*3)*sizeof(float)));
   glEnableVertexAttribArray(i);
  }
 }
 bool initialize(Compiler shader) {
  // Handles are context-owned; a fresh context never reuses old numeric IDs.
  caches={};
  hallCount=0; lastEggProgress=std::numeric_limits<float>::quiet_NaN();
  const std::string body=R"GLSL(
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
layout(location=2) in vec3 base;
layout(location=3) in float shade;
#ifdef EGGS
layout(location=4) in vec3 instancePosition;
#endif
uniform vec4 cam; // pan x/z, tilt y/z
uniform vec3 projection; // offset y, reciprocal half width/height
uniform float indoor;
uniform float shadow;
#ifdef RESIDENT_ACTORS
uniform vec3 actor;
uniform vec2 facing;
#endif
out vec3 litColor;
out vec3 world;
out float floorMask;
out float alpha;
void main() {
 vec3 pos=p, normal=n, albedo=base;
 #ifdef RESIDENT_ACTORS
 pos.xz+=actor.xy;
 if(shade<=-1. && shade>=-2.) pos.y+=actor.z;
 if(shade<=-3.) pos.xz+=facing*.6;
 float materialShade = shade <= -3.0 ? -shade - 3.0 : (shade <= -1.0 ? -shade - 1.0 : shade);
 #else
 float materialShade=shade;
 #endif
#ifdef EGGS
 pos=p*vec3(.075,.11,.075)+instancePosition;
 normal=normalize(n/vec3(.075,.11,.075));
 albedo=vec3(.98,.91,.74);
#endif
 world=pos;
 gl_Position=vec4((pos.x-cam.x)*projection.y,
  (pos.y*cam.z-(pos.z-cam.y)*cam.w+projection.x)*projection.z,
  (-(pos.z-cam.y)*cam.z-pos.y*cam.w)/20.,1.);
 vec3 light=mix(vec3(.28,.32,.40),vec3(.34,.28,.24),indoor);
 float ndl=max(0.,dot(normal,normalize(vec3(.35,1.,.65))));
 float band=ndl>.62?1.:ndl>.30?.68:.42;
 light+=vec3(.82,.68,.46)*band;
 // Three broad vertex-lit warm pools approximate the existing lanterns.
 for(int i=0;i<3;i++) {
  vec3 d=pos-vec3(float(i-1)*6.,2.8,-4.8);
  float pool=max(0.,1.-dot(d,d)/24.);
  light+=vec3(.19,.095,.025)*pool*pool*indoor;
 }
 float rim=1.-max(0.,dot(normal,normalize(vec3(0.,.55,.85))));
 light+=vec3(.09,.07,.05)*rim*rim;
 litColor=albedo*light*materialShade;
 floorMask=step(.9,normal.y)*step(-.05,pos.y)*step(pos.y,.06);
 alpha=1.;
 if(shadow>.5) { litColor=vec3(.045,.035,.03); alpha=shade; floorMask=0.; }
})GLSL";
  const char* fs=R"GLSL(#version 300 es
precision mediump float;
in vec3 litColor; in vec3 world; in float floorMask; in float alpha;
out vec4 color;
void main() {
 vec2 tile=world.xz*.5;
 vec2 edge=abs(fract(tile+.5)-.5);
 vec2 aa=max(fwidth(tile),vec2(.001));
 vec2 seams=smoothstep(vec2(.485)-aa,vec2(.495),edge);
 float grout=max(seams.x,seams.y)*floorMask;
 color=vec4(clamp(litColor*(1.-.16*grout),0.,1.),alpha);
})GLSL";
  for(int kind=0;kind<2;kind++) {
   std::string vs="#version 300 es\n"; if(kind) vs+="#define EGGS\n"; if(residentActors) vs+="#define RESIDENT_ACTORS\n"; vs+=body;
   GLuint v=shader(GL_VERTEX_SHADER,vs.c_str()),f=shader(GL_FRAGMENT_SHADER,fs);
   if(!v || !f) { if(v) glDeleteShader(v); if(f) glDeleteShader(f); return false; }
   GLuint prog=glCreateProgram(); glAttachShader(prog,v); glAttachShader(prog,f); glLinkProgram(prog); glDeleteShader(v); glDeleteShader(f);
   GLint ok=0; glGetProgramiv(prog,GL_LINK_STATUS,&ok);
   if(!ok) { char msg[1024]; glGetProgramInfoLog(prog,1024,nullptr,msg); __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","%s",msg); glDeleteProgram(prog); return false; }
   if(kind) eggs=prog; else lit=prog;
   locations[kind]={glGetUniformLocation(prog,"cam"),glGetUniformLocation(prog,"projection"),glGetUniformLocation(prog,"indoor"),glGetUniformLocation(prog,"shadow"),glGetUniformLocation(prog,"actor"),glGetUniformLocation(prog,"facing")};
  }
  glGenVertexArrays(1,&vao); glBindVertexArray(vao); glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
  glBufferData(GL_ARRAY_BUFFER,sizeof(scratch),nullptr,GL_DYNAMIC_DRAW); attributes();
  glGenVertexArrays(1,&hallVao); glGenBuffers(1,&hallVbo);
  glGenVertexArrays(1,&eggVao); glBindVertexArray(eggVao); glGenBuffers(1,&eggMeshVbo); glBindBuffer(GL_ARRAY_BUFFER,eggMeshVbo);
  const auto mesh=sphereMesh(1,4,8); eggCount=static_cast<GLsizei>(mesh.vertices.size());
  std::vector<LitVertex> packed; packed.reserve(mesh.vertices.size());
  for(const auto& v:mesh.vertices) packed.push_back(litVertex(v,1,1,1));
  glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(packed.size()*sizeof(LitVertex)),packed.data(),GL_STATIC_DRAW); attributes();
  glGenBuffers(1,&eggInstances); glBindBuffer(GL_ARRAY_BUFFER,eggInstances);
  glBufferData(GL_ARRAY_BUFFER,kDecorativeEggs*3*sizeof(float),nullptr,GL_DYNAMIC_DRAW);
  glVertexAttribPointer(4,3,GL_FLOAT,GL_FALSE,3*sizeof(float),nullptr); glEnableVertexAttribArray(4); glVertexAttribDivisor(4,1);
  // Some mobile drivers defer pipeline preparation until the first draw.
  // Warm all three paths before gameplay starts, on one backbuffer pixel.
  // This is the sole explicit finish; the live frame path never waits on it.
  GLint viewport[4]; glGetIntegerv(GL_VIEWPORT,viewport);
  const bool depth=glIsEnabled(GL_DEPTH_TEST)==GL_TRUE;
  glViewport(0,0,1,1); glDisable(GL_DEPTH_TEST);
  scratch[0]={-20,-20,0,0,1,0,1,1,1,1};
  scratch[1]={20,-20,0,0,1,0,1,1,1,1};
  scratch[2]={0,20,0,0,1,0,1,1,1,1};
  auto savedStream=stream;stream=nullptr;dynamicDraw(3);dynamicDraw(3,true);stream=savedStream;
  const float origin[3]={0,0,0}; uniforms(eggs);
  glBindVertexArray(eggVao); glBindBuffer(GL_ARRAY_BUFFER,eggInstances);
  glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(origin),origin);
  glDrawArraysInstanced(GL_TRIANGLES,0,eggCount,1); glFinish();
  glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
  if(depth) glEnable(GL_DEPTH_TEST);
  draws=uploadBytes=0;
  return glGetError()==GL_NO_ERROR;
 }
 void uniforms(GLuint prog,bool shadow=false) {
  glUseProgram(prog); const auto& loc=locations[prog==eggs?1:0];
  glUniform4f(loc.cam,camera.panX,camera.panZ,camera.tiltY,camera.tiltZ);
  glUniform3f(loc.projection,camera.offsetY,1.f/(halfHeight*aspect),1.f/halfHeight);
  glUniform1f(loc.indoor,indoor?1.f:0.f);
  glUniform1f(loc.shadow,shadow?1.f:0.f);
  glUniform3f(loc.actor,0,0,0);glUniform2f(loc.facing,0,0);
 }
 void dynamicDraw(std::size_t count,bool shadow=false) {
  if(!count) return;
  glStats.group=shadow?Shadows:Models;
  if(!stream) {uniforms(lit,shadow); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);}
  if(stream) {
   auto offset=stream->upload(scratch.data(),static_cast<GLsizeiptr>(count*sizeof(LitVertex)));
   stream->queue(issue,this,offset,static_cast<GLsizei>(count),shadow?1:0);++draws;uploadBytes+=count*sizeof(LitVertex);return;
  } else glBufferSubData(GL_ARRAY_BUFFER,0,static_cast<GLsizeiptr>(count*sizeof(LitVertex)),scratch.data());
  glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(count)); ++draws; uploadBytes+=count*sizeof(LitVertex);
 }
 void model(const Model& m) {
  std::size_t at=0;
  for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) {
   scratch[at++]=litVertex(v,part.r,part.g,part.b);
   if(at==capacity) { dynamicDraw(at); at=0; }
  }
  dynamicDraw(at);
 }
 void hall(const Model& m) {
  if(!hallCount) {
   std::vector<LitVertex> packed;
   for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) packed.push_back(litVertex(v,part.r,part.g,part.b));
   glBindVertexArray(hallVao); glBindBuffer(GL_ARRAY_BUFFER,hallVbo);
   glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(packed.size()*sizeof(LitVertex)),packed.data(),GL_STATIC_DRAW); attributes();
   hallCount=static_cast<GLsizei>(packed.size()); uploadBytes+=packed.size()*sizeof(LitVertex);
  }
  glStats.group=StaticWorld;
  if(stream) stream->queue(issue,this,0,hallCount,2); else {uniforms(lit); glBindVertexArray(hallVao); glDrawArrays(GL_TRIANGLES,0,hallCount);} ++draws;
 }
 void cached(const Model& m,unsigned index,unsigned long long revision,float x=0,float z=0,float bob=0,float fx=0,float fz=0,bool living=false) {
  auto& cache=caches.at(index);
  if(!cache.valid || cache.revision!=revision) {
   if(stream&&cache.queued) stream->drain();cache.queued=false;
   std::vector<LitVertex> packed;
   for(size_t pi=0;pi<m.parts.size();pi++) {const auto& part=m.parts[pi];for(const auto& v:part.mesh.vertices) {
    if(packed.size()>=65536) throw std::runtime_error("Static model exceeds bounded cache");
    auto vertex=litVertex(v,part.r,part.g,part.b);if(index>=2) {int tag=actorPartTag(pi,living);vertex.shade=actorShade(vertex.shade,tag);} packed.push_back(vertex);
   }}
   if(!cache.vao) {glGenVertexArrays(1,&cache.vao);glGenBuffers(1,&cache.vbo);}
   glBindVertexArray(cache.vao);glBindBuffer(GL_ARRAY_BUFFER,cache.vbo);
   glBufferData(GL_ARRAY_BUFFER,packed.size()*sizeof(LitVertex),packed.data(),GL_STATIC_DRAW);attributes();
   if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Static GPU model upload failed");
   cache.count=static_cast<GLsizei>(packed.size());cache.revision=revision;cache.valid=true;
   uploadBytes+=packed.size()*sizeof(LitVertex);
  }
  glStats.group=index<2?StaticWorld:Models;
  if(stream) {stream->queue(issue,this,0,cache.count,3+int(index),x,z,bob,fx,fz);cache.queued=true;}else {uniforms(lit);glBindVertexArray(cache.vao);glDrawArrays(GL_TRIANGLES,0,cache.count);} ++draws;
 }
 void scatter(float progress) {
  uniforms(eggs); glBindVertexArray(eggVao);
  if(progress!=lastEggProgress) {
   if(stream&&eggQueued) stream->drain();eggQueued=false;
   std::array<float,kDecorativeEggs*3> positions{};
   for(int i=0;i<kDecorativeEggs;i++) { const auto p=scatterEgg(i,progress); positions[i*3]=p.x; positions[i*3+1]=p.y; positions[i*3+2]=p.z; }
   glBindBuffer(GL_ARRAY_BUFFER,eggInstances); glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(positions),positions.data());
   uploadBytes+=sizeof(positions); lastEggProgress=progress;
  }
  glStats.group=Eggs;
  if(stream) {stream->queue(issue,this,0,eggCount,9);eggQueued=true;}else glDrawArraysInstanced(GL_TRIANGLES,0,eggCount,kDecorativeEggs); ++draws;
 }
 static void issue(void* owner,const VertexStream::Command& c) {
  auto& g=*static_cast<GpuScene*>(owner);
  glStats.group=c.kind==9?Eggs:c.kind==1?Shadows:c.kind>=2&&c.kind<=4?StaticWorld:Models;
  glDisable(GL_BLEND);glDepthMask(GL_TRUE);
  if(c.kind==9) {g.uniforms(g.eggs);glBindVertexArray(g.eggVao);glDrawArraysInstanced(GL_TRIANGLES,0,c.count,kDecorativeEggs);return;}
  g.uniforms(g.lit,c.kind==1);
  if(c.kind>=5&&c.kind<=8) {glUniform3f(g.locations[0].actor,c.r,c.g,c.b);glUniform2f(g.locations[0].facing,c.a,c.d);}
  if(c.kind==0||c.kind==1) {
   glBindVertexArray(g.vao);glBindBuffer(GL_ARRAY_BUFFER,g.stream->buffers[g.stream->current]);
   for(GLuint i=0;i<4;i++) glVertexAttribPointer(i,i==3?1:3,GL_FLOAT,GL_FALSE,sizeof(LitVertex),reinterpret_cast<void*>(c.offset+(i==3?9:i*3)*sizeof(float)));
   if(c.kind==1) {glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);}
  } else glBindVertexArray(c.kind==2?g.hallVao:g.caches[size_t(c.kind-3)].vao);
  glDrawArrays(GL_TRIANGLES,0,c.count);glDepthMask(GL_TRUE);glDisable(GL_BLEND);
 }
 void shadow(float x,float z,float rx,float rz,float opacity=.22f) {
  constexpr int segments=20;
  for(int i=0;i<segments;i++) {
   const float a=float(i)*6.2831853f/segments,b=float(i+1)*6.2831853f/segments;
   scratch[i*3]={x,.035f,z,0,1,0,1,1,1,opacity};
   scratch[i*3+1]={x+std::cos(a)*rx,.035f,z+std::sin(a)*rz,0,1,0,1,1,1,0};
   scratch[i*3+2]={x+std::cos(b)*rx,.035f,z+std::sin(b)*rz,0,1,0,1,1,1,0};
  }
  if(!stream) {glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);}
  dynamicDraw(segments*3,true);
  if(!stream) {glDepthMask(GL_TRUE); glDisable(GL_BLEND);}
 }
};
} // namespace ramen

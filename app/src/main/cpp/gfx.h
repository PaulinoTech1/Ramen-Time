#pragma once
#include <GLES3/gl3.h>
#include <android/log.h>
#include <array>
#include <limits>
#include <string>
#include "gameplay/visuals.h"
#include "gameplay/camera.h"
#include "gameplay/egg_scatter.h"
namespace ramen {
// ES 3.0 core only. No compute/NN dependency, shadow map or screen-space pass.
struct GpuScene {
 static constexpr std::size_t capacity=8190; // whole triangles, ~320 KiB
 GLuint lit{},eggs{},vao{},vbo{},hallVao{},hallVbo{},eggVao{},eggMeshVbo{},eggInstances{};
 struct Locations { GLint cam,projection,indoor,shadow; };
 Locations locations[2]{};
 GLsizei hallCount{},eggCount{};
 float lastEggProgress=std::numeric_limits<float>::quiet_NaN();
 std::array<LitVertex,capacity> scratch{};
 std::size_t draws{},uploadBytes{};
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
out vec3 litColor;
out vec3 world;
out float floorMask;
out float alpha;
void main() {
 vec3 pos=p, normal=n, albedo=base;
#ifdef EGGS
 pos=p*vec3(.075,.11,.075)+instancePosition;
 normal=normalize(n/vec3(.075,.11,.075));
 albedo=vec3(.98,.91,.74);
#endif
 world=pos;
 gl_Position=vec4((pos.x-cam.x)*projection.y,
  (pos.y*cam.z-(pos.z-cam.y)*cam.w+projection.x)*projection.z,
  (-(pos.z-cam.y)*cam.z-pos.y*cam.w)/20.,1.);
 vec3 light=mix(vec3(.30,.35,.43),vec3(.36,.32,.29),indoor);
 light+=vec3(.73,.64,.48)*max(0.,dot(normal,normalize(vec3(.35,1.,.65))));
 // Three broad vertex-lit warm pools approximate the existing lanterns.
 for(int i=0;i<3;i++) {
  vec3 d=pos-vec3(float(i-1)*6.,2.8,-4.8);
  float pool=max(0.,1.-dot(d,d)/24.);
  light+=vec3(.19,.095,.025)*pool*pool*indoor;
 }
 float rim=1.-max(0.,dot(normal,normalize(vec3(0.,.6,.8))));
 light+=vec3(.035,.045,.065)*rim*rim;
 litColor=albedo*light*shade;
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
   std::string vs="#version 300 es\n"; if(kind) vs+="#define EGGS\n"; vs+=body;
   GLuint v=shader(GL_VERTEX_SHADER,vs.c_str()),f=shader(GL_FRAGMENT_SHADER,fs);
   if(!v || !f) { if(v) glDeleteShader(v); if(f) glDeleteShader(f); return false; }
   GLuint prog=glCreateProgram(); glAttachShader(prog,v); glAttachShader(prog,f); glLinkProgram(prog); glDeleteShader(v); glDeleteShader(f);
   GLint ok=0; glGetProgramiv(prog,GL_LINK_STATUS,&ok);
   if(!ok) { char msg[1024]; glGetProgramInfoLog(prog,1024,nullptr,msg); __android_log_print(ANDROID_LOG_ERROR,"RamenGfx","%s",msg); glDeleteProgram(prog); return false; }
   if(kind) eggs=prog; else lit=prog;
   locations[kind]={glGetUniformLocation(prog,"cam"),glGetUniformLocation(prog,"projection"),glGetUniformLocation(prog,"indoor"),glGetUniformLocation(prog,"shadow")};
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
  dynamicDraw(3); dynamicDraw(3,true);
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
 }
 void dynamicDraw(std::size_t count,bool shadow=false) {
  if(!count) return;
  uniforms(lit,shadow); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
  glBufferSubData(GL_ARRAY_BUFFER,0,static_cast<GLsizeiptr>(count*sizeof(LitVertex)),scratch.data());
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
  uniforms(lit); glBindVertexArray(hallVao); glDrawArrays(GL_TRIANGLES,0,hallCount); ++draws;
 }
 void scatter(float progress) {
  uniforms(eggs); glBindVertexArray(eggVao);
  if(progress!=lastEggProgress) {
   std::array<float,kDecorativeEggs*3> positions{};
   for(int i=0;i<kDecorativeEggs;i++) { const auto p=scatterEgg(i,progress); positions[i*3]=p.x; positions[i*3+1]=p.y; positions[i*3+2]=p.z; }
   glBindBuffer(GL_ARRAY_BUFFER,eggInstances); glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(positions),positions.data());
   uploadBytes+=sizeof(positions); lastEggProgress=progress;
  }
  glDrawArraysInstanced(GL_TRIANGLES,0,eggCount,kDecorativeEggs); ++draws;
 }
 void shadow(float x,float z,float rx,float rz,float opacity=.22f) {
  constexpr int segments=20;
  for(int i=0;i<segments;i++) {
   const float a=float(i)*6.2831853f/segments,b=float(i+1)*6.2831853f/segments;
   scratch[i*3]={x,.035f,z,0,1,0,1,1,1,opacity};
   scratch[i*3+1]={x+std::cos(a)*rx,.035f,z+std::sin(a)*rz,0,1,0,1,1,1,0};
   scratch[i*3+2]={x+std::cos(b)*rx,.035f,z+std::sin(b)*rz,0,1,0,1,1,1,0};
  }
  glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
  dynamicDraw(segments*3,true);
  glDepthMask(GL_TRUE); glDisable(GL_BLEND);
 }
};
} // namespace ramen

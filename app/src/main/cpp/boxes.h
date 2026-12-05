#pragma once
#include <string>
#include "gameplay/box_instance.h"
#include "gameplay/shadow_map.h"
#include "gameplay/tensor_g5_engine.h"
#include "stream.h"
namespace ramen {
struct GpuBoxes {
  static constexpr size_t capacity = 512;
  std::array<BoxInstance, capacity> pending{};
  std::array<BoxInstance, g5::BoxCullSoA::kMaxBatch> intake{};
  size_t count{}, intakeCount{}, culled{};
  GLuint program{}, vao{}, mesh{}, indices{};
  GLint cameraLoc{}, projectionLoc{};
  // Directional shadow map (Phase 1A): boxes cast via depthProg and
  // receive via the shadow uniforms. The texture and matrix are
  // owned by GpuScene; the render hook copies them here per frame.
  GLuint depthProg{};
  GLint depthMatrixLoc{-1};
  GLint shadowMatrixLoc{-1}, shadowMapLoc{-1}, shadowOnLoc{-1};
  ShadowMatrix shadowMatrix = shadowIdentity();
  GLuint shadowTex{};
  bool shadowReady{};
  bool v5CvxBias{false}; // renderer V5: NaN-safe vertex-hoisted CVX-Bias (debug.ramen.v5_shadow_cvx)
  VertexStream *stream{};
  CameraFrame camera{};
  float aspect = 1, half = 6.4f;
  g5::BoxCullSoA cullSoa{};
  bool initialize(GLuint (*compile)(GLenum, const char *), VertexStream *source) {
    stream = source;
    count = intakeCount = culled = 0;
    shadowReady = false; shadowTex = 0; depthProg = 0;
    const std::string v5Def = v5CvxBias ? "#define V5_CVX_BIAS_HOIST\n" : "";
    const std::string vs = std::string("#version 300 es\n") + v5Def + shadowShaderDefines() + R"GLSL(
layout(location=0) in vec3 corner; layout(location=1) in float shade;
layout(location=2) in vec3 position; layout(location=3) in vec3 size;
layout(location=4) in vec3 tint;
uniform vec4 camera; uniform vec3 projection; uniform mat4 shadowMatrix; out vec3 color; out vec4 shadowCoord; out float shadowNdl;
#ifdef V5_CVX_BIAS_HOIST
out highp float vCvxBias;
#endif
void main() { vec3 p=position+corner*size;
 // Face normal from the face shade (kCubeShade order -z,+z,-y,+y,+x,-x),
 // so the fragment bias slopes like the model path instead of base-only.
 vec3 n=shade>.925?vec3(0.,1.,0.):shade>.8?vec3(0.,0.,1.):shade>.725?vec3(1.,0.,0.):shade>.675?vec3(0.,0.,-1.):shade>.625?vec3(-1.,0.,0.):vec3(0.,-1.,0.);
 float rawNdl=dot(n,normalize(SHADOW_SUN_DIR));
 shadowNdl=max(0.,rawNdl);
#ifdef V5_CVX_BIAS_HOIST
 highp float cvxT2=1.+SHADOW_BIAS_TAN_CAP*SHADOW_BIAS_TAN_CAP;
 highp float cvxCStar=inversesqrt(cvxT2);
 highp float cvxSlope=-(cvxT2/cvxCStar)/SHADOW_BIAS_TAN_CAP;
 highp float cvxC=clamp(rawNdl,-1.,1.);
 highp float cvxF=(cvxC<cvxCStar)?(SHADOW_BIAS_TAN_CAP+cvxSlope*(cvxC-cvxCStar)):(sqrt(max(0.,1.-cvxC*cvxC))/cvxC);
 vCvxBias=SHADOW_BIAS_BASE+SHADOW_BIAS_SLOPE*cvxF+0.00001;
#endif
 gl_Position=vec4((p.x-camera.x)*projection.y,(p.y*camera.z-(p.z-camera.y)*camera.w+projection.x)*projection.z,(-(p.z-camera.y)*camera.z-p.y*camera.w)/20.,1.);
 shadowCoord=shadowMatrix*vec4(p,1.);
 color=tint*shade; })GLSL";
    const std::string fs = std::string("#version 300 es\nprecision mediump float;\n") + v5Def + shadowShaderDefines() + R"GLSL(
in vec3 color; in highp vec4 shadowCoord; in float shadowNdl;
#ifdef V5_CVX_BIAS_HOIST
in highp float vCvxBias;
#endif
uniform sampler2D shadowMap; uniform float shadowOn; out vec4 pixel;
void main() {
 float shadowFactor=1.;
 if(shadowOn>.5) {
  highp vec3 sc=shadowCoord.xyz/shadowCoord.w*.5+.5;
  if(all(greaterThanEqual(sc,vec3(0.)))&&all(lessThanEqual(sc,vec3(1.)))) {
#ifdef V5_CVX_BIAS_HOIST
   highp float bMax=SHADOW_BIAS_BASE+SHADOW_BIAS_SLOPE*SHADOW_BIAS_TAN_CAP;
   highp float bias=clamp(vCvxBias,SHADOW_BIAS_BASE,bMax);
#else
   highp float bc=clamp(shadowNdl,0.,1.); highp float bias=SHADOW_BIAS_BASE+SHADOW_BIAS_SLOPE*min(sqrt(max(0.,1.-bc*bc))/max(bc,.001),SHADOW_BIAS_TAN_CAP);
#endif
   highp float o=SHADOW_TEXEL*SHADOW_PCF_RADIUS;
   float lit=0.;
   lit+=step(sc.z-bias,texture(shadowMap,sc.xy+vec2(-o,-o)).r);
   lit+=step(sc.z-bias,texture(shadowMap,sc.xy+vec2(o,-o)).r);
   lit+=step(sc.z-bias,texture(shadowMap,sc.xy+vec2(-o,o)).r);
   lit+=step(sc.z-bias,texture(shadowMap,sc.xy+vec2(o,o)).r);
   shadowFactor=mix(SHADOW_FLOOR,1.,lit*.25);
  }
 }
 pixel=vec4(color*shadowFactor,1.); })GLSL";
    GLuint v = compile(GL_VERTEX_SHADER, vs.c_str()), f = compile(GL_FRAGMENT_SHADER, fs.c_str());
    if (!v || !f) {
      if (v)
        glDeleteShader(v);
      if (f)
        glDeleteShader(f);
      return false;
    }
    program = glCreateProgram();
    glAttachShader(program, v);
    glAttachShader(program, f);
    glLinkProgram(program);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
      glDeleteProgram(program);
      program = 0;
      return false;
    }
    cameraLoc = glGetUniformLocation(program, "camera");
    projectionLoc = glGetUniformLocation(program, "projection");
    shadowMatrixLoc = glGetUniformLocation(program, "shadowMatrix");
    shadowMapLoc = glGetUniformLocation(program, "shadowMap");
    shadowOnLoc = glGetUniformLocation(program, "shadowOn");
    // Four unique vertices per face preserve face-specific shades. 36 byte indices.
    constexpr auto cube = indexedCube();
    const auto &vertices = cube.vertices;
    const auto &elements = cube.indices;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &mesh);
    glBindBuffer(GL_ARRAY_BUFFER, mesh);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          reinterpret_cast<void *>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glGenBuffers(1, &indices);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(elements), elements.data(), GL_STATIC_DRAW);
    for (GLuint a = 2; a < 5; a++) {
      glEnableVertexAttribArray(a);
      glVertexAttribDivisor(a, 1);
    }
    // Depth-only program for the shadow map. Failure disables box
    // shadows only; boxes keep rendering without them.
    {
      const char *dvs = "#version 300 es\n"
                        "layout(location=0) in vec3 corner; layout(location=1) in float shade;\n"
                        "layout(location=2) in vec3 position; layout(location=3) in vec3 size;\n"
                        "layout(location=4) in vec3 tint;\n"
                        "uniform mat4 shadowMatrix;\n"
                        "void main() { vec3 p=position+corner*size; gl_Position=shadowMatrix*vec4(p,1.); }\n";
      const char *dfs = "#version 300 es\nprecision mediump float;\nvoid main(){}\n";
      GLuint v = compile(GL_VERTEX_SHADER, dvs), f = compile(GL_FRAGMENT_SHADER, dfs);
      if (v && f) {
        GLuint prog = glCreateProgram();
        glAttachShader(prog, v);
        glAttachShader(prog, f);
        glLinkProgram(prog);
        glDeleteShader(v);
        glDeleteShader(f);
        GLint linked = 0;
        glGetProgramiv(prog, GL_LINK_STATUS, &linked);
        if (linked) {
          depthProg = prog;
          depthMatrixLoc = glGetUniformLocation(prog, "shadowMatrix");
        } else {
          glDeleteProgram(prog);
        }
      } else {
        if (v)
          glDeleteShader(v);
        if (f)
          glDeleteShader(f);
      }
    }
    // Pipeline warm: one masked instanced draw through each program,
    // so the first box draw of a gameplay frame never pays backend
    // preparation. State is restored; issue() re-sets the instance
    // attribute pointers on every draw.
    {
      GLint viewport[4];
      glGetIntegerv(GL_VIEWPORT, viewport);
      const bool depthWas = glIsEnabled(GL_DEPTH_TEST) == GL_TRUE;
      // The cube mesh buffer doubles as the warm instance source:
      // the masked draw reads one instance from it and writes
      // nothing, so no extra buffer is allocated.
      glBindBuffer(GL_ARRAY_BUFFER, mesh);
      glBindVertexArray(vao);
      for (GLuint a = 2; a < 5; a++)
        glVertexAttribPointer(a, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float),
                              reinterpret_cast<void *>((a - 2) * 3 * sizeof(float)));
      glViewport(0, 0, 1, 1);
      glDisable(GL_DEPTH_TEST);
      glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
      glDepthMask(GL_FALSE);
      glUseProgram(program);
      glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_BYTE, nullptr, 1);
      if (depthProg) {
        glUseProgram(depthProg);
        glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_BYTE, nullptr, 1);
      }
      glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
      glDepthMask(GL_TRUE);
      glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
      if (depthWas)
        glEnable(GL_DEPTH_TEST);
      glBindVertexArray(0);
    }
    return glGetError() == GL_NO_ERROR;
  }
  void flushPending() {
    if (!count)
      return;
    auto offset = stream->upload(pending.data(), count * sizeof(BoxInstance));
    stream->queue(issue, this, offset, static_cast<GLsizei>(count), 0);
    count = 0;
  }
  // Theorem 3: every live box, including single add() calls, is culled by the
  // 8-wide SoA kernel. Intake fills to one batch, then visible boxes land in
  // pending. flush() drains a partial batch first.
  void cullIntake() {
    if (!intakeCount)
      return;
    for (size_t i = 0; i < intakeCount; ++i) {
      const auto &b = intake[i];
      cullSoa.x[i] = b.x;
      cullSoa.y[i] = b.y;
      cullSoa.z[i] = b.z;
      cullSoa.sx[i] = b.sx;
      cullSoa.sy[i] = b.sy;
      cullSoa.sz[i] = b.sz;
    }
    std::array<std::uint8_t, g5::BoxCullSoA::kMaxBatch> vis{};
    const size_t kept = g5::cullBoxesSoA(cullSoa, intakeCount, camera, aspect, half, vis.data());
    culled += intakeCount - kept;
    for (size_t i = 0; i < intakeCount; ++i) {
      if (!vis[i])
        continue;
      if (count == capacity)
        flushPending();
      pending[count++] = intake[i];
    }
    intakeCount = 0;
  }
  void flush() {
    cullIntake();
    flushPending();
  }
  static void issue(void *owner, const VertexStream::Command &c) {
    auto &g = *static_cast<GpuBoxes *>(owner);
    glStats.group=Boxes;
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glUseProgram(g.program);
    glBindVertexArray(g.vao);
    glBindBuffer(GL_ARRAY_BUFFER, g.stream->buffers[g.stream->current]);
    for (GLuint a = 2; a < 5; a++)
      glVertexAttribPointer(a, 3, GL_FLOAT, GL_FALSE, sizeof(BoxInstance),
                            reinterpret_cast<void *>(c.offset + (a - 2) * 3 * sizeof(float)));

    glUniform4f(g.cameraLoc, g.camera.panX, g.camera.panZ, g.camera.tiltY, g.camera.tiltZ);
    glUniform3f(g.projectionLoc, g.camera.offsetY, 1.f / (g.half * g.aspect), 1.f / g.half);
    if (g.shadowMatrixLoc >= 0)
      glUniformMatrix4fv(g.shadowMatrixLoc, 1, GL_FALSE, g.shadowMatrix.m);
    if (g.shadowMapLoc >= 0) {
      glActiveTexture(GL_TEXTURE1);
      glBindTexture(GL_TEXTURE_2D, g.shadowReady ? g.shadowTex : 0);
      glUniform1i(g.shadowMapLoc, 1);
      glActiveTexture(GL_TEXTURE0);
    }
    if (g.shadowOnLoc >= 0)
      glUniform1f(g.shadowOnLoc, g.shadowReady ? 1.f : 0.f);
    glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_BYTE, nullptr, c.count);
  }
  // Depth-only twin of issue(): same instanced bindings, depth
  // program, no textures. Every queued box casts.
  static void issueDepth(void *owner, const VertexStream::Command &c) {
    auto &g = *static_cast<GpuBoxes *>(owner);
    if (!g.depthProg)
      return;
    glStats.group = ShadowDepth; // R0: depth draws count in their own group
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glUseProgram(g.depthProg);
    glBindVertexArray(g.vao);
    glBindBuffer(GL_ARRAY_BUFFER, g.stream->buffers[g.stream->current]);
    for (GLuint a = 2; a < 5; a++)
      glVertexAttribPointer(a, 3, GL_FLOAT, GL_FALSE, sizeof(BoxInstance),
                            reinterpret_cast<void *>(c.offset + (a - 2) * 3 * sizeof(float)));
    glUniformMatrix4fv(g.depthMatrixLoc, 1, GL_FALSE, g.shadowMatrix.m);
    glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_BYTE, nullptr, c.count);
  }
  void add(const BoxInstance &b) {
    intake[intakeCount++] = b;
    if (intakeCount == g5::BoxCullSoA::kMaxBatch)
      cullIntake();
  }
  void addBatch(const BoxInstance *boxes, size_t n) {
    for (size_t i = 0; i < n; ++i)
      add(boxes[i]);
  }
};
} // namespace ramen

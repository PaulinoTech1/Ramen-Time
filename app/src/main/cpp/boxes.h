#pragma once
#include "gameplay/box_instance.h"
#include "stream.h"
namespace ramen {
struct GpuBoxes {
  static constexpr size_t capacity = 512;
  std::array<BoxInstance, capacity> pending{};
  size_t count{}, culled{};
  GLuint program{}, vao{}, mesh{}, indices{};
  GLint cameraLoc{}, projectionLoc{};
  VertexStream *stream{};
  CameraFrame camera{};
  float aspect = 1, half = 6.4f;
  bool initialize(GLuint (*compile)(GLenum, const char *), VertexStream *source) {
    stream = source;
    count = culled = 0;
    const char *vs = R"GLSL(#version 300 es
layout(location=0) in vec3 corner; layout(location=1) in float shade;
layout(location=2) in vec3 position; layout(location=3) in vec3 size;
layout(location=4) in vec3 tint;
uniform vec4 camera; uniform vec3 projection; out vec3 color;
void main() { vec3 p=position+corner*size;
 gl_Position=vec4((p.x-camera.x)*projection.y,(p.y*camera.z-(p.z-camera.y)*camera.w+projection.x)*projection.z,(-(p.z-camera.y)*camera.z-p.y*camera.w)/20.,1.);
 color=tint*shade; })GLSL";
    const char *fs = "#version 300 es\nprecision mediump float; in vec3 color; out vec4 pixel; "
                     "void main(){pixel=vec4(color,1.);}";
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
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
    return glGetError() == GL_NO_ERROR;
  }
  void flush() {
    if (!count)
      return;
    auto offset = stream->upload(pending.data(), count * sizeof(BoxInstance));
    stream->queue(issue, this, offset, static_cast<GLsizei>(count), 0);
    count = 0;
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
    glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_BYTE, nullptr, c.count);
  }
  void add(const BoxInstance &b) {
    if (!boxVisible(b, camera, aspect, half)) {
      ++culled;
      return;
    }
    if (count == capacity)
      flush();
    pending[count++] = b;
  }
};
} // namespace ramen

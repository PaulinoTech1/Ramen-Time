#pragma once
#include <cstddef>
using GLenum = unsigned;
using GLuint = unsigned;
using GLbitfield = unsigned;
using GLsizei = int;
using GLint = int;
using GLintptr = std::ptrdiff_t;
using GLsizeiptr = std::ptrdiff_t;
using GLuint64 = unsigned long long;
using GLfloat = float;
using GLboolean = unsigned char;
using GLchar = char;
struct FakeSync {
  bool ready{};
};
using GLsync = FakeSync *;
inline constexpr GLenum GL_ARRAY_BUFFER = 1, GL_STREAM_DRAW = 2, GL_ALREADY_SIGNALED = 3,
                        GL_WAIT_FAILED = 4, GL_CONDITION_SATISFIED = 5, GL_TIMEOUT_EXPIRED = 6,
                        GL_SYNC_GPU_COMMANDS_COMPLETE = 7;
void glGenBuffers(GLsizei, GLuint *);
void glBindBuffer(GLenum, GLuint);
void glBufferData(GLenum, GLsizeiptr, const void *, GLenum);
void glBufferSubData(GLenum, GLintptr, GLsizeiptr, const void *);
GLenum glClientWaitSync(GLsync, GLbitfield, GLuint64);
void glDeleteSync(GLsync);
GLsync glFenceSync(GLenum, GLbitfield);
void glDrawArrays(GLenum, GLint, GLsizei);
void glDrawArraysInstanced(GLenum, GLint, GLsizei, GLsizei);
void glDrawElementsInstanced(GLenum, GLsizei, GLenum, const void *, GLsizei);
void glUseProgram(GLuint);
void glBindVertexArray(GLuint);
void glBindTexture(GLenum, GLuint);
void glBindFramebuffer(GLenum, GLuint);
void glInvalidateFramebuffer(GLenum, GLsizei, const GLenum *);
// Phase I extension: declarations for every other entry point the
// renderer headers reference, so gfx.h host-compiles against the fake
// headers. Values are arbitrary distinct tags; stubs decide behavior.
// Existing tests are unaffected: declarations alone add no link
// requirements, and no existing test defines these names.
inline constexpr GLenum GL_STATIC_DRAW = 8, GL_DYNAMIC_DRAW = 9, GL_FLOAT = 10, GL_FALSE = 0,
                        GL_TRUE = 1, GL_NO_ERROR = 0, GL_TRIANGLES = 11, GL_BLEND = 12,
                        GL_DEPTH_TEST = 13, GL_DEPTH_COMPONENT = 14, GL_DEPTH_COMPONENT16 = 15,
                        GL_DEPTH_ATTACHMENT = 16, GL_TEXTURE_2D = 17, GL_TEXTURE0 = 18,
                        GL_TEXTURE1 = 19, GL_TEXTURE_MIN_FILTER = 20, GL_TEXTURE_MAG_FILTER = 21,
                        GL_TEXTURE_WRAP_S = 22, GL_TEXTURE_WRAP_T = 23, GL_LINEAR = 24,
                        GL_LINEAR_MIPMAP_LINEAR = 25, GL_NEAREST = 26, GL_CLAMP_TO_EDGE = 27,
                        GL_REPEAT = 28, GL_RGBA = 29, GL_RGBA8 = 30, GL_UNSIGNED_BYTE = 31,
                        GL_UNSIGNED_SHORT = 32, GL_FRAMEBUFFER = 33, GL_FRAMEBUFFER_BINDING = 34,
                        GL_FRAMEBUFFER_COMPLETE = 35, GL_LINK_STATUS = 36, GL_NONE = 37,
                        GL_ONE_MINUS_SRC_ALPHA = 38, GL_SRC_ALPHA = 39, GL_VERTEX_SHADER = 40,
                        GL_FRAGMENT_SHADER = 41, GL_VIEWPORT = 42, GL_ELEMENT_ARRAY_BUFFER = 48,
                        GL_SHORT = 49, GL_BYTE = 50, GL_UNSIGNED_INT = 0x1405, GL_CULL_FACE = 2884;
void glGenVertexArrays(GLsizei, GLuint *);
void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
void glEnableVertexAttribArray(GLuint);
void glDisableVertexAttribArray(GLuint);
void glVertexAttribDivisor(GLuint, GLuint);
GLenum glGetError();
void glUniform1f(GLint, GLfloat);
void glUniform1i(GLint, GLint);
void glUniform2f(GLint, GLfloat, GLfloat);
void glUniform3f(GLint, GLfloat, GLfloat, GLfloat);
void glUniform4f(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
void glUniformMatrix4fv(GLint, GLsizei, GLboolean, const GLfloat *);
GLint glGetUniformLocation(GLuint, const GLchar *);
void glActiveTexture(GLenum);
void glTexParameteri(GLenum, GLenum, GLint);
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
void glGenerateMipmap(GLenum);
void glGenTextures(GLsizei, GLuint *);
void glDeleteTextures(GLsizei, const GLuint *);
void glGenFramebuffers(GLsizei, GLuint *);
void glDeleteFramebuffers(GLsizei, const GLuint *);
void glFramebufferTexture2D(GLenum, GLenum, GLenum, GLuint, GLint);
void glDrawBuffers(GLsizei, const GLenum *);
void glReadBuffer(GLenum);
GLenum glCheckFramebufferStatus(GLenum);
void glGetIntegerv(GLenum, GLint *);
GLboolean glIsEnabled(GLenum);
void glViewport(GLint, GLint, GLsizei, GLsizei);
void glDisable(GLenum);
void glEnable(GLenum);
void glDepthMask(GLboolean);
void glBlendFunc(GLenum, GLenum);
void glFinish();
GLuint glCreateProgram();
void glAttachShader(GLuint, GLuint);
void glLinkProgram(GLuint);
void glDeleteShader(GLuint);
void glDeleteProgram(GLuint);
void glGetProgramiv(GLuint, GLenum, GLint *);
void glGetProgramInfoLog(GLuint, GLsizei, GLsizei *, GLchar *);
// Upscaler milestone 1 extension: the entry points and constants
// app/src/main/cpp/upscale/gl_upscaler.cpp calls, so the GL upscaler
// host-compiles against the fake headers for tests/upscale_gl_tests.cpp.
// Same rule as above: declarations alone add no link requirements.
inline constexpr GLenum GL_COMPILE_STATUS = 43, GL_RENDERBUFFER = 44,
                        GL_DEPTH_COMPONENT24 = 45, GL_COLOR_ATTACHMENT0 = 46,
                        GL_TEXTURE2 = 47; // Kuru Kuru logo texture unit (gfx.h uniforms).
GLuint glCreateShader(GLenum);
void glShaderSource(GLuint, GLsizei, const GLchar *const *, const GLint *);
void glCompileShader(GLuint);
void glGetShaderiv(GLuint, GLenum, GLint *);
void glGetShaderInfoLog(GLuint, GLsizei, GLsizei *, GLchar *);
void glTexStorage2D(GLenum, GLsizei, GLenum, GLsizei, GLsizei);
void glGenRenderbuffers(GLsizei, GLuint *);
void glBindRenderbuffer(GLenum, GLuint);
void glRenderbufferStorage(GLenum, GLenum, GLsizei, GLsizei);
void glDeleteRenderbuffers(GLsizei, const GLuint *);
void glFramebufferRenderbuffer(GLenum, GLenum, GLenum, GLuint);

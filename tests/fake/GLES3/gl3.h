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

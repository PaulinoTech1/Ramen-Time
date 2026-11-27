#include <GLES3/gl3.h>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
static unsigned programs, vaos, buffers, checks;
// Renderer R1: every call that reaches the "driver" is logged, so the frame
// cache's contract can be checked call for call.
static std::vector<std::string> driver;
static void logCall(const std::string &s) { driver.push_back(s); }
void glUseProgram(GLuint p) { ++programs; logCall("UseProgram " + std::to_string(p)); }
void glBindVertexArray(GLuint) { ++vaos; }
void glBindBuffer(GLenum, GLuint) { ++buffers; }
void glUniform1f(GLint l, GLfloat x) { logCall("Uniform1f " + std::to_string(l) + " " + std::to_string(x)); }
void glUniform1i(GLint l, GLint x) { logCall("Uniform1i " + std::to_string(l) + " " + std::to_string(x)); }
void glUniform2f(GLint l, GLfloat, GLfloat) { logCall("Uniform2f " + std::to_string(l)); }
void glUniform3f(GLint l, GLfloat, GLfloat, GLfloat) { logCall("Uniform3f " + std::to_string(l)); }
void glUniform4f(GLint l, GLfloat, GLfloat, GLfloat, GLfloat) { logCall("Uniform4f " + std::to_string(l)); }
void glUniformMatrix4fv(GLint l, GLsizei n, GLboolean, const GLfloat *) { logCall("UniformMatrix4fv " + std::to_string(l) + " " + std::to_string(n)); }
void glActiveTexture(GLenum u) { logCall("ActiveTexture " + std::to_string(u)); }
void glBindTexture(GLenum, GLuint t) { logCall("BindTexture " + std::to_string(t)); }
void glDeleteTextures(GLsizei, const GLuint *) { logCall("DeleteTextures"); }
void glTexParameteri(GLenum, GLenum, GLint) { logCall("TexParameteri"); }
void glEnable(GLenum c) { logCall("Enable " + std::to_string(c)); }
void glDisable(GLenum c) { logCall("Disable " + std::to_string(c)); }
void glDepthMask(GLboolean m) { logCall("DepthMask " + std::to_string(m)); }
void glBlendFunc(GLenum, GLenum) { logCall("BlendFunc"); }
void glLinkProgram(GLuint) { logCall("LinkProgram"); }
#include "app/src/main/cpp/gl_stats.h"
static void require(bool b) {
  ++checks;
  if (!b)
    std::abort();
}
static std::size_t mark() { return driver.size(); }
static std::size_t since(std::size_t at) { return driver.size() - at; }
static bool lastIs(const std::string &s) { return !driver.empty() && driver.back() == s; }
// R1: the frame cache drops a call only when the driver already holds its value.
static void frameCacheContract() {
  const float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  ramen::glState.reset(true);
  require(ramen::glState.frameCache);
  glUseProgram(40);
  // Uniforms: same value skipped, other value sent, per program, bitwise.
  auto at = mark();
  glUniform1f(3, .5f);
  glUniform1f(3, .5f);
  require(since(at) == 1);
  glUniform1f(3, .25f);
  require(since(at) == 2);
  glUniform1f(3, 0.f);
  glUniform1f(3, -0.f); // bitwise compare: -0.0f is a different value
  require(since(at) == 4);
  glUniform3f(5, 1, 2, 3);
  glUniform3f(5, 1, 2, 3);
  glUniform3f(5, 1, 2, 4);
  require(since(at) == 6);
  glUniformMatrix4fv(7, 1, GL_FALSE, m);
  glUniformMatrix4fv(7, 1, GL_FALSE, m);
  require(since(at) == 7);
  glUniformMatrix4fv(7, 2, GL_FALSE, m); // an array upload: value no longer known
  glUniformMatrix4fv(7, 1, GL_FALSE, m);
  require(since(at) == 9);
  glUseProgram(41); // uniforms are per program: same location, other program
  glUniform1f(3, .25f);
  require(since(at) == 11 && lastIs("Uniform1f 3 0.250000"));
  glUseProgram(40); // back to 40: its value is still known
  glUniform1f(3, -0.f);
  require(since(at) == 12 && lastIs("UseProgram 40"));
  // Location -1: GL ignores it, so it never reaches the driver.
  at = mark();
  glUniform1f(-1, 1.f);
  glUniform4f(-1, 1, 2, 3, 4);
  require(since(at) == 0);
  // Texture units: binds deduplicated per unit; glActiveTexture deferred
  // until a call needs the unit.
  at = mark();
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, 9);
  require(since(at) == 2 && driver[at] == "ActiveTexture " + std::to_string(GL_TEXTURE0));
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, 10);
  glActiveTexture(GL_TEXTURE0);
  require(since(at) == 4 && lastIs("BindTexture 10")); // the return to unit 0 is still pending
  at = mark();
  for (int i = 0; i < 3; i++) { // uniforms()'s per-draw pattern: nothing reaches the driver
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 9);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 10);
    glActiveTexture(GL_TEXTURE0);
  }
  require(since(at) == 0);
  glBindTexture(GL_TEXTURE_2D, 11); // a real change on unit 0: the pending unit goes first
  require(since(at) == 2 && driver[at] == "ActiveTexture " + std::to_string(GL_TEXTURE0) && lastIs("BindTexture 11"));
  at = mark();
  glActiveTexture(GL_TEXTURE2);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // acts on the active unit: sync first
  require(since(at) == 2 && driver[at] == "ActiveTexture " + std::to_string(GL_TEXTURE2));
  const GLuint gone = 11;
  glActiveTexture(GL_TEXTURE0);
  glDeleteTextures(1, &gone); // GL unbinds a deleted texture: the next bind must reach the driver
  at = mark();
  glBindTexture(GL_TEXTURE_2D, 11);
  require(since(at) == 2 && lastIs("BindTexture 11"));
  // Fixed-function state.
  at = mark();
  glDisable(GL_BLEND);
  glDisable(GL_BLEND);
  glEnable(GL_BLEND);
  glEnable(GL_BLEND);
  glDepthMask(GL_TRUE);
  glDepthMask(GL_TRUE);
  glDepthMask(GL_FALSE);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_DEPTH_TEST);
  require(since(at) == 6);
  // A new frame trusts nothing it knew: every first call reaches the driver.
  ramen::glState.beginFrame();
  at = mark();
  glUseProgram(40);
  glUniform1f(3, -0.f);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, 11);
  glDisable(GL_BLEND);
  glDepthMask(GL_FALSE);
  require(since(at) == 6);
  // Linking resets a program's uniforms: forget the frame.
  glLinkProgram(40);
  at = mark();
  glUniform1f(3, -0.f);
  require(since(at) == 1);
  // The fallback: frame cache off is the previous call sequence, call for call.
  ramen::glState.reset(true);
  ramen::glState.frameCache = false;
  glUseProgram(40);
  at = mark();
  for (int i = 0; i < 2; i++) {
    glUniform1f(3, .5f);
    glUniform1f(-1, .5f);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 10);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
  }
  require(since(at) == 12);
  ramen::glState.beginFrame(); // a no-op with the cache off
  at = mark();
  glUseProgram(40); // program dedup (graphicsMode 2) predates R1 and still applies
  require(since(at) == 0);
  // Counters: a skipped call is counted, a sent uniform is counted.
  ramen::glStats = {};
  ramen::glState.reset(true);
  glUseProgram(42);
  glUniform1f(3, 1.f);
  glUniform1f(3, 1.f);
  glActiveTexture(GL_TEXTURE1);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, 12); // issues ActiveTexture(0): one deferred request was sent
  require(ramen::glStats.uniforms == 1 && ramen::glStats.stateSkips == 2);
  ramen::glState.reset(false);
}
int main() {
  ramen::glState.reset(true);
  for (int i = 0; i < 100; i++) {
    glUseProgram(5);
    glBindVertexArray(3);
    glBindBuffer(GL_ARRAY_BUFFER, 7);
  }
  require(programs == 1 && vaos == 1 && buffers == 1);
  glUseProgram(6);
  glBindVertexArray(4);
  glBindBuffer(GL_ARRAY_BUFFER, 8);
  require(programs == 2 && vaos == 2 && buffers == 2);
  // Non-array targets are not deduplicated because element bindings belong to VAOs.
  glBindBuffer(99, 8);
  glBindBuffer(99, 8);
  require(buffers == 4);
  ramen::glState.reset(true);
  glUseProgram(6);
  glBindVertexArray(4);
  glBindBuffer(GL_ARRAY_BUFFER, 8);
  require(programs == 3 && vaos == 3 && buffers == 5);
  ramen::glState.reset(false);
  for (int i = 0; i < 10; i++)
    glUseProgram(6);
  require(programs == 13);
  frameCacheContract();
  std::cout << checks << " GL state contract checks passed\n";
}

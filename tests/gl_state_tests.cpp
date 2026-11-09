#include <GLES3/gl3.h>
#include <cstdlib>
#include <iostream>
static unsigned programs, vaos, buffers, checks;
void glUseProgram(GLuint) { ++programs; }
void glBindVertexArray(GLuint) { ++vaos; }
void glBindBuffer(GLenum, GLuint) { ++buffers; }
#include "app/src/main/cpp/gl_stats.h"
static void require(bool b) {
  ++checks;
  if (!b)
    std::abort();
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
  std::cout << checks << " GL state contract checks passed\n";
}

#include "octree_tracer_opengl.hpp"

octree_tracer_opengl::~octree_tracer_opengl()
{
  if (m_vertex_array)
    glDeleteVertexArrays(1, &m_vertex_array);
}

void octree_tracer_opengl::initialize()
{
  glGenVertexArrays(1, &m_vertex_array);
}

void octree_tracer_opengl::render()
{
  glBindVertexArray(m_vertex_array);
  glDrawArrays(GL_TRIANGLES, 0, 3); // Fullscreen triangle
  glBindVertexArray(0);
}
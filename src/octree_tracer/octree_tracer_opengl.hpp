#include "octree_tracer_base.hpp"
using GLuint = uint32_t;

class octree_tracer_opengl : public octree_tracer_base 
{
public:
  octree_tracer_opengl() = default;
  ~octree_tracer_opengl();

  void initialize() override;
  void render() override;

private:
  GLuint m_vertex_array = 0;
};
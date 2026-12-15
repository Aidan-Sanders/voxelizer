#pragma once
#include "../octree_tracer/octree_tracer_opengl.hpp"
#include "../octree_tracer/octree_tracer_vulkan.hpp"
#include "glfw/glfw.hpp"

class ussvdag;

enum class backend_type 
{
  Vulkan,
  OpenGL
};

enum viewer_type_enum 
{
  VIEW_ITERATIONS = 0,
  VIEW_POSITION,
  VIEW_ATTRIBUTES,
  VIEW_NORMALS,
  VIEWER_TYPE_COUNT
};

static constexpr uint32_t k_frame_count = 3;

class renderer_backend
{
public:
  ussvdag m_ussvdag;
  uint32_t m_width, m_height;
  std::shared_ptr<camera_base> m_camera;
  std::shared_ptr<octree_tracer_base> m_octree_tracer;

  virtual ~renderer_backend() = default;
  virtual bool initialize(glfw::window& wnd) = 0;
  virtual void render(glfw::window& wnd, const float& delta) = 0;
};
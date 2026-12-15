#pragma once

#include "scene_loader.hpp"
#include "renderer_backend.hpp"
#include "renderer_opengl.hpp"
#include "renderer_vulkan.hpp"

// === Renderer Dispatcher ===
class renderer 
{
public:
  std::unique_ptr<renderer_backend> backend;
  backend_type m_type;

public:
  renderer() = default;

  backend_type current_type() const { return m_type; }

  bool initialize(const std::string& filename, glfw::window& wnd, backend_type type, int depth = 12, int step_level = 1);

  void render(glfw::window& wnd, const float& delta) 
  {
    backend->render(wnd, delta);
  }
};

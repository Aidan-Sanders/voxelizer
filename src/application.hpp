//#include "cam.hpp"
#include "renderer.hpp"

glfw::window create_window(int width, int height, std::string title, bool vulkan_supported = false)
{
  glfw::window_hints hints;

  if (vulkan_supported)
  {
    hints.cli_api = glfw::client_api::none;
    hints.apply();
    return glfw::window(width, height, title.c_str());
  }

#ifdef _WIN32
  // Windows compatibility
  hints.scale_to_monitor         = false;
  hints.samples                  = 4;
  hints.cli_api                  = glfw::client_api::opengl;
  hints.c_version_major          = 4;
  hints.c_version_minor          = 6;
  hints.gl_forward_compat        = true;
  hints.gl_debug_context         = true;
  hints.gl_profile               = glfw::opengl_profile::any;
#elif __APPLE__
  // Apple compatibility
  hints.scale_to_monitor         = false;
  hints.cli_api                  = glfw::client_api::opengl;
  hints.c_version_major          = 4;
  hints.c_version_minor          = 6;
  hints.gl_forward_compat        = true;
  hints.gl_debug_context         = true;
  hints.gl_profile               = glfw::opengl_profile::any;
  hints.cocoa_retina_framebuffer = false;
#elif __linux__
  // Linux compatibility
  hints.resizable                = true;
  hints.scale_to_monitor         = false;
  hints.samples                  = 0;
  hints.cli_api                  = glfw::client_api::opengl;
  hints.c_version_major          = 4;
  hints.c_version_minor          = 6;
  hints.gl_forward_compat        = true;
  hints.gl_debug_context         = true;
  hints.gl_profile               = glfw::opengl_profile::any;
  hints.cocoa_retina_framebuffer = false;
  hints.x11_class_name           = "";
  hints.x11_instance_name        = "";
#else
#error Unsupported operating system
#endif
  hints.apply();
  return glfw::window(width, height, title.c_str());
}

class application 
{
private:
  glfw::glfw_library m_library;
  glfw::window       m_window;
  renderer           m_renderer;
  int m_width,       m_height;
  backend_type       m_current_backend;

public:
  application(int width, int height)
  : m_width(width), m_height(height), m_library(glfw::init())
  {
    m_current_backend = glfw::vulkan_supported() ? backend_type::Vulkan : backend_type::OpenGL;
    m_current_backend = backend_type::OpenGL;
    m_window = create_window(m_width, m_height, "USSVDAG Viewer", m_current_backend == backend_type::Vulkan);
  }

  bool load_octree(const std::string& filename)
  {
    return m_renderer.initialize(filename, m_window, m_current_backend);
  }

  void run() 
  {
    while (!m_window.should_close())
    {
      m_renderer.render(m_window);
      glfw::poll_events();
    }
  }
};

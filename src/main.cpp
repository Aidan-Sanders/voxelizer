#include "oasis/octree.hpp"
#include "oasis/octree_node.hpp"
#include "oasis/octree_encodings.hpp"
#include "renderer/renderer.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>  // for std::strcmp
#include <cstdlib>  // for std::atoi

#include "app_info.hpp"
#include "file.hpp"

#include <vkpp/glfw_helper.hpp>
#include <vkpp/frame_manager.hpp>
#include <vkpp/imgui_helper.hpp>
#include <vkpp/imgui_renderer.hpp>
#include <vkpp/instance.hpp>
#include <vkpp/queue.hpp>

#include <memory>

glfw::window create_window(int width, int height, std::string title, bool vulkan_supported = false)
{
  glfw::window_hints hints;

  if (vulkan_supported)
  {
    hints.resizable                = true;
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


// === Example Application ===
class application 
{
private:
  glfw::glfw_library m_library;
  glfw::window m_window;
  renderer m_renderer;
  int m_width, m_height;
  backend_type m_current_backend;

public:
  application(int width, int height)
  : m_width(width), m_height(height), m_library(glfw::init())
  {
    m_current_backend = glfw::vulkan_supported() ? backend_type::Vulkan : backend_type::OpenGL;
    //m_current_backend = backend_type::OpenGL;
    m_window = create_window(m_width, m_height, "USSVDAG Viewer", m_current_backend == backend_type::Vulkan);
  }

  bool load_octree(const std::string& filename)
  {
    return m_renderer.initialize(filename, m_window, m_current_backend);
  }

  void run()
  {
    using clock = std::chrono::high_resolution_clock;
    constexpr double target_frame = 1.0 / 60.0;   // ~16.666 ms

    double last_time = glfw::get_time();
    double accumulator = 0.0;

    while (!m_window.should_close())
    {
      const double frame_start = glfw::get_time();
      const double delta_time  = frame_start - last_time;
      last_time = frame_start;

      glfw::poll_events();

      // --- Update & Render ---
      m_renderer.render(m_window, static_cast<float>(delta_time));

      // --- FPS Limiting ---
      const double frame_duration = glfw::get_time() - frame_start;
      const double sleep_time = target_frame - frame_duration;

      if (sleep_time > 0.0)
      {
        // sleep_for is not very precise, but works fine for 60 FPS
        std::this_thread::sleep_for(
          std::chrono::duration<double>(sleep_time)
        );
      }
    }
  }

};

// === Entry Point ===
int main() 
{
  try {
    nfdfilteritem_t filters[] = {
      { "Assimp Models", "fbx,obj,gltf,glb,dae,blend,ply,3ds,x,stl,ase,ifc,xgl,zgl,pbrt,q3o,q3s,md2,md3,md5mesh,md5anim,mdl,mesh.xml,bvh,dxf,lwo,lws,nff,off,ac,ms3d,csm" }
    };

    // Just select the file
    auto file = SelectFile(filters);
    if (!file)
      return -1;

    application app(800, 600);
    if (!app.load_octree(*file))
    //if (!app.load_octree("test.ussvdag"))
      return -1;

    app.run();

  } catch (const std::exception& e) {
    std::cerr << "[Fatal Error] " << e.what() << "\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
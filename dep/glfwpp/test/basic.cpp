//
// Copyright (c) 2023 REFUGE STUDIOS PTY LTD. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without modification,
// are not permitted without the express permission of Refuge Studios Pty Ltd.
//
// This software and associated documentation files (the "Software") may only be
// used in connection with products or services provided by Refuge Studios Pty Ltd.
// Unauthorized use, reproduction, or distribution of this Software, or any portion
// of it, may result in severe civil and criminal penalties and will be prosecuted
// to the maximum extent possible under law.
//
// THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
// PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDER
// OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT, OR OTHERWISE, ARISING FROM,
// OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
#include <GL/glew.h>
#include <cmath>
#include <glfw/glfw.hpp>

#ifdef BENCHMARCH
#include <iostream>
#include <chrono>
#endif 

int main()
{
  [[maybe_unused]] glfw::glfw_library library = glfw::init();

  glfw::window_hints hints;
#ifdef _WIN32
  // Windows compatibility
  hints.scale_to_monitor         = false;
  hints.samples                  = 4;
  hints.cli_api                  = glfw::client_api::opengl;
  hints.c_version_major          = 3;
  hints.c_version_minor          = 3;
  hints.gl_forward_compat        = true;
  hints.gl_debug_context         = true;
  hints.gl_profile               = glfw::opengl_profile::any;
#elif __APPLE__
  // Apple compatibility
  hints.scale_to_monitor         = false;
  hints.cli_api                  = glfw::client_api::opengl;
  hints.c_version_major          = 3;
  hints.c_version_minor          = 3;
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
  hints.c_version_minor          = 3;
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
  
  glfw::window wnd(800, 600, "GLFWPP basic example");

  glfw::make_context_current(wnd);
  if (glewInit() != GLEW_OK)
    throw std::runtime_error("Could not initialize GLEW");

#ifdef BENCHMARCH
  glfw::swap_interval(0);

  std::cout << "Benchmarch Test" << std::endl;
  constexpr int k_frames_to_render = 1000;
  auto start_time = std::chrono::high_resolution_clock::now();
  
  for (int frame = 0; frame < k_frames_to_render; ++frame)
  {
    double time = glfw::get_time();
    glClearColor((sin(time) + 1.0) / 2.0, (cos(time) + 1.0) / 2.0, (-sin(time) + 1.0) / 2.0, 0.0);
    glClear(GL_COLOR_BUFFER_BIT);
    glfw::poll_events();
    wnd.swap_buffers();
  }

  auto end_time = std::chrono::high_resolution_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
  double average_frame_time = static_cast<double>(duration) / k_frames_to_render;
  std::cout << "Average frame time: " << average_frame_time << " milliseconds\n";
  std::cout << "Frames per second: " << 1000.0 / average_frame_time << " FPS\n";
  return 0;
#endif

  while (!wnd.should_close())
  {
    double time = glfw::get_time();
    glClearColor((sin(time) + 1.0) / 2.0, (cos(time) + 1.0) / 2.0, (-sin(time) + 1.0) / 2.0, 0.0);
    glClear(GL_COLOR_BUFFER_BIT);

    glfw::poll_events();
    wnd.swap_buffers();
  }
  return 0;
}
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
  
  glfw::window wnd(800, 600, "GLFWPP events example");

  glfw::make_context_current(wnd);
  if (glewInit() != GLEW_OK)
    throw std::runtime_error("Could not initialize GLEW");

  wnd.framebuffer_size_event.set_callback([](glfw::window&, int width, int height) {
    glViewport(0, 0, width, height);
  });

  wnd.key_event.set_callback([](glfw::window&, glfw::key_code key_code, int, glfw::key_state, glfw::modifier_key_bit modifiers) {
    float val = 0.5;
    if (modifiers & glfw::modifier_key_bit::control)
      val += 0.25;
    
    if (modifiers & glfw::modifier_key_bit::shift)
      val -= 0.25;
    
    switch(key_code)
    {
    case glfw::key_code::r:
      glClearColor(val, 0.0, 0.0, val);
      break;
    case glfw::key_code::g:
      glClearColor(0.0, val, 0.0, val);
      break;
    case glfw::key_code::b:
      glClearColor(0.0, 0.0, val, val);
      break;
    case glfw::key_code::m:
      glClearColor(val, 0.0, val, val);
      break;
    case glfw::key_code::c:
      glClearColor(0.0, val, val, val);
      break;
    case glfw::key_code::y:
      glClearColor(val, val, 0.0, val);
      break;
    case glfw::key_code::k:
      glClearColor(0.0, 0.0, 0.0, val);
      break;
    default:
      break;
    }
  });

  while(!wnd.should_close())
  {
    glClear(GL_COLOR_BUFFER_BIT);

    glfw::poll_events();
    wnd.swap_buffers();
  }
}